import { createHash } from 'node:crypto';
import { existsSync, readFileSync, writeFileSync } from 'node:fs';
import { parseArgs } from 'node:util';

import {
  exportSettings, importSettings, makeCosmetics, makeRandomSettings, makeSettings,
  mergeSettings, Monitor, Random, resolveMmAgeRequirements,
} from '@ootmm/core';
import { logic, worldState } from '../src/pipeline';
import { logicPassPrice } from '../src/price';
import { logicPassSongEvents } from '../src/misc';
import { logicPassEntrances } from '../src/solver';
import { Pathfinder } from '../src/pathfind';
import { EntranceConnectivity, EntranceTrial } from '../src/solver/entrances';
import { resolveConfigs } from './configs';

const { values } = parseArgs({ options: {
  seed: { type: 'string' },
  settings: { type: 'string' },
  config: { type: 'string' },
  players: { type: 'string' },
  setup: { type: 'boolean' },
  entrances: { type: 'boolean' },
  attempts: { type: 'string' },
  out: { type: 'string' },
  compare: { type: 'string' },
} });

function positiveInt(name: string, raw?: string) {
  if (raw === undefined) return undefined;
  const n = Number(raw);
  if (!Number.isSafeInteger(n) || n < 1)
    throw new Error(`Invalid --${name} value '${raw}'`);
  return n;
}

function encode(value: unknown) {
  return JSON.stringify(value, (_, v) => {
    if (v instanceof Map) return { map: [...v] };
    if (v instanceof Set) return { set: [...v] };
    return v;
  });
}

const sha = (s: string) => createHash('sha256').update(s).digest('hex');

async function main() {
  const { seed, config, settings: file, out, compare } = values;
  if (!seed || (file !== undefined && config !== undefined))
    throw new Error('Use --seed NAME with either --settings FILE or --config PRESET');
  if (out && existsSync(out))
    throw new Error(`Output file already exists: ${out}`);
  const players = positiveInt('players', values.players);
  const limit = positiveInt('attempts', values.attempts);
  const entrances = values.entrances || limit !== undefined;
  if (values.setup && entrances)
    throw new Error('Use --setup by itself without --entrances or --attempts');
  let settings = file !== undefined
    ? importSettings(readFileSync(file, 'utf8').trim())
    : makeSettings(resolveConfigs([config ?? 'default'])[0][1]);
  if (players !== undefined) {
    settings = mergeSettings(settings, { mode: players === 1 ? 'single' : 'multi', players });
    if (settings.players !== players) throw new Error('Unsupported player count');
  }
  const input = { seed, settings: sha(exportSettings(settings)), players: settings.players, entrances, limit: limit ?? null, setup: values.setup || undefined };
  const reference = compare ? JSON.parse(readFileSync(compare, 'utf8')) : undefined;
  if (compare && encode(input) !== encode(reference?.input))
    throw new Error('Replay settings, seed or scope differ');
  await resolveMmAgeRequirements(settings, seed);
  const opts = { seed, settings, mode: 'create' as const, cosmetics: makeCosmetics({}), random: makeRandomSettings({}), mmModelReserve: 0 };

  const streams = new Map<Random, number>();
  const draws = createHash('sha256');
  const sample = Buffer.alloc(8);
  const next = Random.prototype.next;
  Random.prototype.next = function () {
    if (!streams.has(this)) streams.set(this, streams.size);
    const value = next.call(this);
    sample.writeUInt32LE(streams.get(this)!, 0);
    sample.writeUInt32LE(value, 4);
    draws.update(sample);
    return value;
  };

  const trials = createHash('sha256');
  const metrics = { connections: 0, connectivityMs: 0, starts: 0, startMs: 0, checks: 0, checkMs: 0 };
  const reused = { connections: 0, checks: 0 };
  const proofs = { calls: 0, searches: 0, ms: 0 };
  let searches = 0;
  const run = Pathfinder.prototype.run;
  Pathfinder.prototype.run = function (state, opts) {
    if (++searches % 128 === 0) progress();
    return run.call(this, state, opts);
  };
  const verify = Pathfinder.prototype.checkDoorProgression;
  Pathfinder.prototype.checkDoorProgression = function (items, assumed) {
    const t = performance.now();
    const before = searches;
    const result = verify.call(this, items, assumed);
    proofs.calls++;
    proofs.searches += searches - before;
    proofs.ms += performance.now() - t;
    return result;
  };
  const connect = EntranceConnectivity.prototype.connect;
  EntranceConnectivity.prototype.connect = function (src, dst) {
    trials.update(encode([src, dst]));
    return connect.call(this, src, dst);
  };
  const structural = EntranceTrial.prototype.structural;
  EntranceTrial.prototype.structural = function (evaluate) {
    let hit = true;
    const t = performance.now();
    const possible = structural.call(this, () => {
      hit = false;
      return evaluate();
    });
    metrics.connectivityMs += performance.now() - t;
    metrics.connections++;
    if (hit) reused.connections++;
    trials.update(possible ? '+' : '-');
    return possible;
  };
  const allItems = EntranceTrial.prototype.allItems;
  EntranceTrial.prototype.allItems = function (evaluate) {
    let hit = true;
    const result = allItems.call(this, () => {
      hit = false;
      return evaluate();
    });
    if (hit) {
      if (!result) throw new Error('Missing exact counts for a previously checked trial');
      reused.checks++;
      metrics.checks++;
      trials.update(encode([currentWorld, true, result.goal, result.locations]));
    }
    return result;
  };
  let currentWorld = 0;
  const check = Pathfinder.prototype.checkEntrances;
  Pathfinder.prototype.checkEntrances = function (world, items, mode) {
    if (items) return check.call(this, world, items, mode);
    currentWorld = world;
    const t = performance.now();
    const result = check.call(this, world, items, mode);
    metrics.startMs += performance.now() - t;
    metrics.starts++;
    trials.update(encode([world, false, result.goal, result.locations]));
    return result;
  };
  const pruning = { hits: 0, verificationMs: 0 };
  const layout = Pathfinder.prototype.checkEntranceLayout;
  Pathfinder.prototype.checkEntranceLayout = function (world, items, required) {
    currentWorld = world;
    const t = performance.now();
    let result = layout.call(this, world, items, required);
    metrics.checkMs += performance.now() - t;
    metrics.checks++;
    if (!result) {
      const start = performance.now();
      result = this.checkEntrances(world, items, 'counts');
      if (required === undefined || (result.goal && result.locations >= required))
        throw new Error('Rejected a reachable entrance layout');
      pruning.hits++;
      pruning.verificationMs += performance.now() - start;
    }
    trials.update(encode([world, true, result.goal, result.locations]));
    return result;
  };

  const trace: string[] = [];
  const checkpoint = (message: string) => {
    const row = encode([message, [...streams.keys()], draws.copy().digest('hex'), trials.copy().digest('hex')]);
    if (reference && reference.trace?.[trace.length] !== row)
      throw new Error(`Replay diverged at checkpoint ${trace.length + 1} (${message})`);
    trace.push(row);
  };

  const cutoff = new Error('Reached requested attempt count');
  let attempts = 0;
  let stage = 'Setup';
  const phases: Record<string, number> = {};
  const start = performance.now();
  let last = start;
  let reported = start;
  function progress() {
    const now = performance.now();
    if (now - reported >= 30000) {
      console.error(`${Math.round((now - start) / 1000)}s  ${stage}  ${attempts} entrance attempts  ${metrics.checks} reachability checks  ${searches} searches  ${proofs.calls} door proofs`);
      reported = now;
    }
  }
  function transition(name: string) {
    const now = performance.now();
    phases[stage] = (phases[stage] ?? 0) + now - last;
    last = now;
    stage = name;
    progress();
  }
  const monitor = new Monitor({
    onProgress: progress,
    onLog: message => {
      if (message.startsWith('Logic: Entrances (attempt ')) {
        if (attempts === limit) throw cutoff;
        attempts++;
        checkpoint(message);
        transition('Entrances');
      } else if (message.startsWith('Logic: Solver')) {
        transition('Solver');
      } else if (message.startsWith('Analysis - ') || message.startsWith('Logic: Probabilistic')) {
        transition(message.replace(/^Logic: /, ''));
      } else if (message === 'Logic: Hints') {
        transition('Hints');
      } else if (message.startsWith('Retrying ') || message.startsWith('Rerolling ')) {
        checkpoint(message);
      }
    },
  });
  monitor.debug = message => {
    if (message.startsWith('Logic') && message.includes('Error:'))
      checkpoint(message.split('\n', 1)[0]);
  };

  let result: unknown;
  let status = 'complete';
  try {
    if (values.setup) {
      const { worlds, startingItems, pool } = await worldState(monitor, opts);
      result = {
        startingItems, pool,
        worlds: worlds.map(w => ({
          flags: w.resolvedFlags, enemies: w.enemyPlan, locations: w.locations,
          items: w.checkItems, bosses: w.bossIds, regions: w.regions,
        })),
      };
    } else if (entrances) {
      const state = await worldState(monitor, opts);
      logicPassPrice(state);
      logicPassSongEvents(state);
      const { worlds } = logicPassEntrances(state);
      result = worlds.map(w => ({
        entrances: w.entranceOverrides, enemies: w.enemyPlan, bosses: w.bossIds,
        dungeons: w.dungeonsEntrances, regions: w.regions,
      }));
    } else {
      result = await logic(monitor, opts);
    }
  } catch (error) {
    if (error !== cutoff) throw error;
    status = 'prefix';
    result = null;
  }
  transition('Done');
  checkpoint(status);
  const output = encode(result);
  if (reference && (reference.trace.length !== trace.length || encode(reference.result) !== output))
    throw new Error('Replay diverged in final output or checkpoint count');
  const timings = { totalMs: last - start, phases, ...metrics, reused, searches, proofs, pruning };
  if (out) {
    const record = { input, status, trace, result, timings, node: process.version };
    writeFileSync(out, encode(record) + '\n', { flag: 'wx' });
  }
  console.log(JSON.stringify({ input, status, attempts, compared: !!reference, output: sha(output), timings }));
}

await main();
