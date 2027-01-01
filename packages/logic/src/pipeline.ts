import type { EnemyRoomOptions, EnemyPlan, EnemyPlanCompatibility, EnemyDefinition, Options } from '@ootmm/core';
import type { Item, PlayerItem, PlayerItems } from './items';
import type { ItemPlacement } from './types';
import type { Hints } from './hints';
import type { Analysis } from './analysis';
import type { DungeonEntrance, ResolvedWorldFlags, World } from './world';
import type { Location } from './types';

import { mmModelEnemyReserve, Monitor, Random, enemyDefinition, enemyWeight, enemyPlacementLogicName, enemyLogicMacros } from '@ootmm/core';
import { physicalRoom } from './world/door-rooms';
import { physicalEntrances } from './world/doors';
import { DUNGEONS_BY_KEY } from './data/dungeons';
import { ENTRANCES, MACROS, REGIONS } from '@ootmm/data';
import { ExprParser, exprAnd, exprOr, exprTrue, type Expr } from './expr';
import { makeLocation } from './locations';
import { ItemGroups } from './items';
import { EnemyCompatibilityError, LogicError, LogicSeedError } from './error';
import { Pathfinder } from './pathfind';
import { logicPassConfig, logicPassFixer, logicPassHash, logicPassSongEvents } from './misc';
import { logicPassItemProperties } from './items/properties';
import { logicPassWorld, logicPassWorldTransform } from './world';
import { logicPassCloak, logicPassEntrances, logicPassMinimize, logicPassSolver, seedCapacity } from './solver';
import { logicPassAnalysis, logicPassAnalysisFoolish, logicPassAnalysisPaths } from './analysis';
import { logicPassHints } from './hints';
import { logicPassPrice } from './price';
import { dungeonControlProgram } from './dungeon-control-program';

type LogicPassFunc<State, Out> = (state: State) => Out;

class LogicPipeline<State> {
  constructor(private readonly state: State) {
  }

  apply<Out>(pass: LogicPassFunc<State, Out>): LogicPipeline<State & Out> {
    const newState = { ...this.state, ...pass(this.state) };
    return new LogicPipeline(newState);
  }

  exec(): State {
    return this.state;
  }
};

function entranceGraph(world: World) {
  return Object.fromEntries(Object.entries(world.areas).filter(([, a]) => !a.carrying).map(([id, a]) => [id, {
    parent: a.doorParent,
    physical: typeof a.doorRoom === 'number' ? a.doorRoom : undefined,
    dungeon: a.dungeon ?? undefined,
    region: a.region,
    exits: Object.keys(a.exits).filter(to => a.exits[to].type !== 'false' && !world.areas[to]?.carrying),
    locations: Object.keys(a.locations),
  }]));
}

export type LogicResultWorld = {
  entranceGraph?: ReturnType<typeof entranceGraph>;
  resolvedFlags: ResolvedWorldFlags;
  enemyPlan: EnemyPlan;
  prices: number[];
  bossPads?: Map<string, string>;
  doorHomes?: Map<string, string>;
  doorLocks?: Map<string, { id: number; key: string }>;
  entranceOverrides: Map<string, string>;
  bossIds: number[];
  songEventsOot: number[];
  songEventsMm: number[];
  dungeonsEntrances: Map<string, DungeonEntrance>;
  preCompleted: Set<string>;
  roomPresets?: World['roomPresets'];
  dungeonControls?: Uint8Array;
  checks: ReturnType<typeof worldChecks>;
  locations: Set<string>;
  regions: { [k: string]: string };
  dungeons: { [k: string]: Set<string> };
};

export function worldChecks(world: Pick<World, 'locations' | 'dungeons' | 'roomExchanges' | 'regions' | 'areas'>, player: number, fixed: Set<Location>) {
  const locations = new Map<string, { index: number; region: number; dungeon: number }>();
  const regions = new Array<number>(256).fill(0);
  const dungeons: Record<string, number> = {};
  const entranceRegions = new Map<string, number>();
  for (const id of world.locations) {
    if (fixed.has(makeLocation(id, player)))
      continue;
    const region = REGIONS[world.regions[id] as keyof typeof REGIONS] ?? 0;
    regions[region]++;
    locations.set(id, { index: locations.size + 1, region, dungeon: 0xff });
  }
  for (const [key, ids] of Object.entries(world.dungeons)) {
    const home = key === 'IST' && !world.roomExchanges ? 'ST' : key;
    const dungeon = DUNGEONS_BY_KEY.get(home)?.id ?? 0xff;
    dungeons[home] ??= 0;
    for (const id of ids) {
      const check = locations.get(id);
      if (check) {
        check.dungeon = dungeon;
        dungeons[home]++;
      }
    }
  }
  if (!world.roomExchanges)
    dungeons.IST = dungeons.ST ?? 0;
  for (const [name, entrance] of Object.entries(ENTRANCES)) {
    if (entrance.type === 'door')
      continue;
    const area = world.areas[entrance.type === 'grotto-exit' ? entrance.from : entrance.to];
    const region = REGIONS[area?.region as keyof typeof REGIONS];
    if (region && region < 0xfe)
      entranceRegions.set(name, region);
  }
  return { total: locations.size, dungeons, regions, locations, entranceRegions };
}

export type LogicResult = {
  worlds: LogicResultWorld[];
  startingItems: PlayerItems;
  plandoLocations: Map<Location, PlayerItem>;
  items: ItemPlacement;
  itemCloaks: Map<Location, Item>;
  analysis: Analysis;
  hints: Hints;
  hash: string;
};

type PlanningOptions = Options & Pick<EnemyRoomOptions, 'ootRoomObjects'> & { mmModelReserve?: number };

function pipeline<State>(state: State): LogicPipeline<State> {
  return new LogicPipeline(state);
}

async function buildWorldState(monitor: Monitor, opts: PlanningOptions, settingsListsOnly: boolean, compatibility: readonly EnemyPlanCompatibility[] = [],
  attempt = 0, resolvedWorldFlags?: readonly ResolvedWorldFlags[], preservedEnemyPlans?: readonly (EnemyPlan | undefined)[]) {
  const random = new Random();
  const seedKey = [opts.seed.length.toString(16), opts.seed, opts.settings.generateSpoilerLog ? '1' : '0'].join('\0');
  const attemptSeed = attempt ? seedKey + '\0enemy-compatibility-' + attempt : seedKey;
  await random.seed(attemptSeed);

  const { settings } = opts;
  let enemyRandom = random;
  if (!settingsListsOnly && (settings.players > 1 || settings.pondFishShuffle || settings.bottleContentShuffle)) {
    enemyRandom = new Random();
    await enemyRandom.seed(attemptSeed + '\0enemy-placement');
  }
  const state = { monitor, opts, settings, random };

  return pipeline(state)
    .apply(logicPassConfig)
    .apply(logicPassItemProperties)
    .apply(state => logicPassWorld({
      ...state, enemyRandom, settingsListsOnly, resolvedWorldFlags, preservedEnemyPlans,
      ootRoomObjects: opts.ootRoomObjects,
      mmModelReserve: opts.mmModelReserve ?? mmModelEnemyReserve(opts.cosmetics),
      enemyCompatibility: compatibility,
    }))
    .apply(logicPassFixer)
    .apply(logicPassWorldTransform)
    .exec();
}

export const worldState = (monitor: Monitor, opts: PlanningOptions, compatibility: readonly EnemyPlanCompatibility[] = [],
  attempt = 0, resolvedWorldFlags?: readonly ResolvedWorldFlags[]) =>
  buildWorldState(monitor, opts, false, compatibility, attempt, resolvedWorldFlags);

export async function settingsListData(monitor: Monitor, opts: PlanningOptions) {
  const state = await buildWorldState(monitor, opts, true);
  const { worlds, fixedLocations, pool, itemProperties } = state;
  const { locations, checkItems } = worlds[0];
  return { locations, checkItems, fixedLocations, pool, itemProperties, capacity: seedCapacity(state) };
}

function enemyCompatibilityRules(world: World, settings: Options['settings']) {
  const expressions = new Map<string, Expr>();
  return (name: string, allows: (candidate: Expr) => boolean) => {
    const row = world.enemyPlan.find(row => enemyPlacementLogicName(row) === name);
    if (!row)
      throw new Error('Missing incompatible enemy placement: ' + name);
    const host = enemyDefinition(row.source).game;
    const cache = new Map<string, boolean>();
    return (target: EnemyDefinition): boolean => {
      if (enemyWeight(settings, host, target) <= 0)
        return false;
      const key = host + '/' + target.key + '/' + target.spawnParams;
      let result = cache.get(key);
      if (result !== undefined)
        return result;
      let expr = expressions.get(key);
      if (!expr) {
        const probe = { source: row.source, target: target.key, kind: 'gold' as const };
        const macros = enemyLogicMacros({ ...MACROS.common, ...MACROS[host] }, [probe], host);
        const parser = new ExprParser(settings, world.resolvedFlags, host);
        for (const [signature, body] of Object.entries(macros)) {
          const [macro, ...args] = signature.replace(/[(),]/g, ' ').split(/\s+/).filter(Boolean);
          parser.addMacro(macro, args, body);
        }
        const assumeSoul = (value: Expr): Expr => {
          if (value.type === 'item' && ItemGroups.SOULS_ENEMY.has(value.item))
            return exprTrue();
          if (value.type === 'and')
            return exprAnd(value.exprs.map(assumeSoul));
          if (value.type === 'or')
            return exprOr(value.exprs.map(assumeSoul));
          return value;
        };
        expr = assumeSoul(parser.parse(enemyPlacementLogicName(probe)!));
        expressions.set(key, expr);
      }
      result = allows(expr);
      cache.set(key, result);
      return result;
    };
  };
}

export const solvedWorldState = async (monitor: Monitor, opts: PlanningOptions) => {
  const compatibility = Array.from({ length: opts.settings.players }, () => new Map<string, (target: EnemyDefinition) => boolean>());
  let resolvedWorldFlags: ResolvedWorldFlags[] | undefined;
  let retryWorlds: World[] | undefined;
  let preservedEnemyPlans: (EnemyPlan | undefined)[] | undefined;
  for (let attempt = 0; ; ++attempt) {
    const state = await buildWorldState(monitor, opts, false, compatibility, attempt, resolvedWorldFlags, preservedEnemyPlans);
    resolvedWorldFlags ??= state.worlds.map(world => world.resolvedFlags);
    try {
      return pipeline(state)
        .apply(logicPassPrice)
        .apply(logicPassSongEvents)
        .apply(state => {
          if (retryWorlds)
            state.worlds.forEach((world, i) => {
              world.prices = [...retryWorlds![i].prices];
              world.songEventsOot = [...retryWorlds![i].songEventsOot];
              world.songEventsMm = [...retryWorlds![i].songEventsMm];
            });
          const shuffleDoors = state.settings.erDoors !== 'none' && !retryWorlds;
          let entrances = logicPassEntrances({ ...state, enemyRetryWorlds: retryWorlds });
          const mixed = entrances.worlds.some(world => world.roomExchanges);
          let itemRetry = 0;
          for (let attempt = 0; ; ) {
            try {
              const solved = logicPassSolver({ ...state, ...entrances });
              const minimized = logicPassMinimize({ ...state, ...entrances, ...solved });
              if (state.settings.logic !== 'none') {
                const pathfinder = new Pathfinder(solved.worlds, state.settings, solved.startingItems);
                if (!pathfinder.checkDoorProgression(solved.items))
                  throw new LogicSeedError('Spending small keys could lock progression');
              }
              return { ...entrances, ...solved, ...minimized };
            } catch (error) {
              if (!(error instanceof LogicError) || attempt >= 9 || (!shuffleDoors && !(error instanceof LogicSeedError)))
                throw error;
              if (mixed && shuffleDoors && itemRetry < 2) {
                ++itemRetry;
                monitor.log('Retrying mixed dungeon item placement');
                continue;
              }
              itemRetry = 0;
              ++attempt;
              monitor.log(`Retrying ${shuffleDoors ? 'door layout' : 'item placement'} (${attempt + 1}/10)`);
              if (shuffleDoors)
                entrances = logicPassEntrances(state);
            }
          }
        })
        .exec();
    } catch (error) {
      if (!(error instanceof EnemyCompatibilityError) || opts.settings.logic !== 'allLocations')
        throw error;
      if (attempt >= 15)
        throw new Error('Could not find compatible enemy replacements after 16 attempts');
      retryWorlds = error.worlds;
      const failedWorlds = new Set(error.failures.map(failure => failure.world));
      preservedEnemyPlans = retryWorlds.map((world, i) => failedWorlds.has(i) ? undefined : world.enemyPlan);
      const rules = state.worlds.map(world => enemyCompatibilityRules(world, opts.settings));
      for (const failure of error.failures) {
        const previous = compatibility[failure.world].get(failure.name);
        const allowed = rules[failure.world](failure.name, failure.allows);
        compatibility[failure.world].set(failure.name, target => (!previous || previous(target)) && allowed(target));
      }
      const scope = opts.settings.players > 1 ? ` for ${failedWorlds.size} of ${opts.settings.players} worlds` : '';
      const count = error.failures.length;
      monitor.log(`Rerolling impossible enemy fights${scope} (${count} ${count === 1 ? 'check' : 'checks'}, attempt ${attempt + 2}/16)`);
    }
  }
};

export async function logic(monitor: Monitor, opts: PlanningOptions): Promise<LogicResult> {
  const state = await solvedWorldState(monitor, opts);

  const data = pipeline(state)
    .apply(logicPassCloak)
    .apply(logicPassAnalysis)
    .apply(logicPassAnalysisPaths)
    .apply(logicPassAnalysisFoolish)
    .apply(logicPassHints)
    .apply(logicPassHash)
    .exec();

    const worlds: LogicResultWorld[] = data.worlds.map((w, player) => ({
      checks: worldChecks(w, player, data.fixedLocations),
      resolvedFlags: w.resolvedFlags,
      enemyPlan: w.enemyPlan,
      prices: w.prices,
      bossPads: w.roomExchanges && new Map(w.roomExchanges.flatMap(([{ boss }]) =>
        boss?.startsWith('MM_') ? [[boss, w.entranceOverrides.get(boss) ?? boss] as const] : [])),
      doorHomes: w.roomExchanges && new Map([
        ...Object.entries(ENTRANCES).flatMap(([name, e]) => {
          const home = w.areas[e.from]?.dungeon;
          return home && e.type === 'door' && physicalRoom(e.id) !== undefined ? [[name, home] as const] : [];
        }),
        ...w.roomExchanges.flatMap(([room, home]) => room.doors.map(id => [id, home.dungeon] as const)),
        ...w.roomExchanges.flatMap(([room, home]) => room.boss ? [[room.boss, home.dungeon] as const] : []),
      ]),
      doorLocks: w.roomExchanges && new Map(Object.entries(w.areas).flatMap(([area, { doorLock }]) =>
        doorLock ? [[area, { id: doorLock.id, key: doorLock.key.id }] as const] : [])),
      entranceOverrides: physicalEntrances(w),
      entranceGraph: opts.settings.generateSpoilerLog && (w.entranceOverrides.size || w.enemyPlan.length || data.analysis.trace) ? entranceGraph(w) : undefined,
      bossIds: w.bossIds,
      songEventsOot: w.songEventsOot,
      songEventsMm: w.songEventsMm,
      dungeonsEntrances: w.dungeonsEntrances,
      preCompleted: w.preCompleted,
      roomPresets: w.roomPresets,
      dungeonControls: dungeonControlProgram(w),
      locations: w.locations,
      regions: w.regions,
      dungeons: w.dungeons,
    }));

    return {
      worlds,
      startingItems: data.startingItems,
      plandoLocations: data.plandoLocations,
      items: data.items,
      itemCloaks: data.itemCloaks,
      analysis: data.analysis,
      hints: data.hints,
      hash: data.hash,
    };
};
