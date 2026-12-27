import type { Settings } from '@ootmm/core';
import type { AnalysisPath, SphereEntry } from './types';
import type { ItemPlacement, Location } from '../types';
import type { World } from '../world';
import type { PlayerItem, PlayerItems, ItemProperties } from '../items';
import type { PathfinderState } from '../pathfind';

import { Monitor, Random, shuffle } from '@ootmm/core';
import { ItemHelpers } from '../items';
import { isLocationRenewable, makeLocation } from '../locations';
import { ANALYSIS_EVENTS } from './events';
import { PlaythroughTrace } from '../pathfind/trace';
import { Pathfinder } from '../pathfind';

type LogicPassAnalysisState = {
  settings: Settings;
  random: Random;
  worlds: World[];
  items: ItemPlacement;
  monitor: Monitor;
  startingItems: PlayerItems;
  itemProperties: ItemProperties;
};

class LogicPassAnalysis {
  private pathfinder: Pathfinder;
  private trace?: PlaythroughTrace[];
  private spheres: SphereEntry[][] = [];
  private requiredLocs = new Set<Location>();
  private requiredlocsByItem: Map<PlayerItem, Set<Location>> = new Map();
  private uselessLocs = new Set<Location>();
  private unreachableLocs = new Set<Location>();
  private locations: Location[];

  constructor(
    private readonly state: LogicPassAnalysisState,
  ){
    this.pathfinder = new Pathfinder(this.state.worlds, this.state.settings, this.state.startingItems);
    this.locations = this.state.worlds.map((x, i) => [...x.locations].map(l => makeLocation(l, i))).flat();
  }

  private makeSpheresRaw(restrictedLocations?: Set<Location>, restrictedAnalysisEvents?: Set<string>[], probe = false) {
    const spheres: SphereEntry[][] = [];
    const trace = !probe && restrictedLocations && this.state.settings.generateSpoilerLog
      ? this.state.worlds.map(() => new PlaythroughTrace()) : undefined;
    let pathfinderState: PathfinderState | null = null;
    let count = 0;

    do {
      if (!probe)
        this.progress(count++, 10);
      pathfinderState = this.pathfinder.run(pathfinderState, {
        items: this.state.items, stopAtGoal: true, restrictedLocations, restrictedAnalysisEvents, trace,
      });
      if (!pathfinderState.goal && !pathfinderState.newLocations.size && pathfinderState.ws.every(ws => !ws.newEvents.size))
        return null;
      if (probe)
        continue;
      const sphere: SphereEntry[] = [];
      const locs = Array.from(pathfinderState.newLocations).filter(x => this.state.itemProperties.important.has(this.state.items.get(x)!.item));
      for (const loc of locs) {
        sphere.push({ type: 'location', location: loc });
      }
      for (let i = 0; i < pathfinderState.ws.length; ++i) {
        const ws = pathfinderState.ws[i];
        const { newEvents } = ws;
        for (const event of newEvents) {
          if (ANALYSIS_EVENTS.has(event)) {
            sphere.push({ type: 'event', event, playerId: i });
          }
        }
      }
      if (sphere.length !== 0) {
        spheres.push(shuffle(this.state.random, sphere));
      }
    } while (!pathfinderState.goal);

    if (trace) this.trace = trace;
    return spheres;
  }

  private makeSpheres() {
    this.state.monitor.log('Analysis - Spheres (Raw)');

    const raw = this.makeSpheresRaw();
    if (!raw)
      throw new Error('Playthrough stalled before reaching the goal');
    const entries = raw.slice().reverse().flat();
    const restrictedLocations = new Set<Location>();
    const restrictedAnalysisEvents = this.state.worlds.map(() => new Set<string>());
    const restore = (entry: SphereEntry) => {
      if (entry.type === 'location')
        restrictedLocations.add(entry.location);
      else
        restrictedAnalysisEvents[entry.playerId].add(entry.event);
    };
    for (const entry of entries)
      restore(entry);

    this.state.monitor.log('Analysis - Spheres (Playthrough)');
    const prune = (candidates: SphereEntry[], start: number, end: number, valid: () => boolean, knownFailure = false): boolean => {
      if (!knownFailure) {
        for (let i = start; i < end; ++i) {
          const entry = candidates[i];
          if (entry.type === 'location')
            restrictedLocations.delete(entry.location);
          else
            restrictedAnalysisEvents[entry.playerId].delete(entry.event);
        }
        if (valid())
          return true;
        for (let i = start; i < end; ++i)
          restore(candidates[i]);
      }
      if (end - start > 1) {
        const mid = (start + end) >>> 1;
        const removedLeft = prune(candidates, start, mid, valid);
        prune(candidates, mid, end, valid, removedLeft);
      }
      return false;
    };
    const canReachGoal = () => this.pathfinder.run(null, {
      recursive: true, items: this.state.items, stopAtGoal: true, goalOnly: true, restrictedLocations, restrictedAnalysisEvents,
    }).goal;
    const outside: SphereEntry[] = [];
    for (const location of this.locations) {
      if (!restrictedLocations.has(location))
        outside.push({ type: 'location', location });
    }
    for (const [playerId, events] of restrictedAnalysisEvents.entries()) {
      for (const event of ANALYSIS_EVENTS.keys()) {
        if (!events.has(event))
          outside.push({ type: 'event', playerId, event });
      }
    }
    for (const entry of outside)
      restore(entry);
    prune(outside, 0, outside.length, canReachGoal);
    const batchSize = 16;
    for (let i = 0; i < entries.length; i += batchSize) {
      this.state.monitor.setProgress(i, entries.length);
      prune(entries, i, Math.min(entries.length, i + batchSize), canReachGoal);
    }

    this.state.monitor.log('Analysis - Spheres (Reorder)');
    const reordered = this.makeSpheresRaw(restrictedLocations, restrictedAnalysisEvents);
    if (reordered) {
      this.spheres = reordered;
      return;
    }
    this.state.monitor.log('Analysis - Rechecking playthrough spheres');
    const removed = outside.concat(entries).filter(entry => entry.type === 'location'
      ? !restrictedLocations.has(entry.location)
      : !restrictedAnalysisEvents[entry.playerId].has(entry.event));
    for (const entry of removed)
      restore(entry);
    const canReplay = () => this.makeSpheresRaw(restrictedLocations, restrictedAnalysisEvents, true) !== null;
    prune(removed, 0, removed.length, canReplay);
    const verified = this.makeSpheresRaw(restrictedLocations, restrictedAnalysisEvents);
    if (!verified)
      throw new Error('Unable to replay verified playthrough');
    this.spheres = verified;
  }

  private makeRequiredLocs() {
    this.state.monitor.log('Analysis - WotH');
    let count = 0;
    const locations = new Set(this.spheres.flat().filter(x => x.type === 'location').map(x => x.location));
    for (const loc of locations) {
      this.state.monitor.setProgress(count++, locations.size);
      const pathfinderState = this.pathfinder.run(null, { items: this.state.items, forbiddenLocations: new Set([loc]), recursive: true, stopAtGoal: true, goalOnly: true });
      if (!pathfinderState.goal) {
        this.requiredLocs.add(loc);
        const item = this.state.items.get(loc)!;
        if (!this.requiredlocsByItem.has(item)) {
          this.requiredlocsByItem.set(item, new Set());
        }
        this.requiredlocsByItem.get(item)!.add(loc);
      }
    }
  }

  private isLocUselessNonRenewable(loc: Location) {
    const pi = this.state.items.get(loc)!;
    return (ItemHelpers.isItemConsumable(pi.item) && !isLocationRenewable(loc) && !this.state.itemProperties.license.has(pi.item));
  }

  private makeUselessLocs() {
    for (const loc of this.locations) {
      if (this.requiredLocs.has(loc) || this.uselessLocs.has(loc) || this.unreachableLocs.has(loc)) {
        continue;
      }
      const item = this.state.items.get(loc)!;
      if (!this.state.itemProperties.important.has(item.item) || this.isLocUselessNonRenewable(loc)) {
        this.uselessLocs.add(loc);
      }
    }
  }

  private makeUnreachable() {
    const pathfinderState = this.pathfinder.run(null, { items: this.state.items, recursive: true });
    for (const loc of this.locations) {
      const item = this.state.items.get(loc)!;
      if (this.state.itemProperties.important.has(item.item) && !pathfinderState.locations.has(loc)) {
        this.state.monitor.debug(`Analysis - makeUnreachable: ${item.item.id}@${item.player}`);
        this.unreachableLocs.add(loc);
      }
    }
  }

  private progress(x: number, slope: number) {
    this.state.monitor.setProgress(x, x + slope);
  }

  run() {
    this.state.monitor.log('Logic: Analysis');
    if (this.state.settings.logic !== 'none') {
      this.makeSpheres();
      this.makeRequiredLocs();
    }
    if (this.state.settings.logic === 'beatable') {
      this.makeUnreachable();
    }
    this.makeUselessLocs();

    const analysis = {
      spheres: this.spheres,
      trace: this.trace?.map(t => t.steps),
      required: this.requiredLocs,
      useless: this.uselessLocs,
      unreachable: this.unreachableLocs,
      paths: [] as AnalysisPath[],
    }

    return { analysis };
  }
}

export function logicPassAnalysis(state: LogicPassAnalysisState) {
  return new LogicPassAnalysis(state).run();
}
