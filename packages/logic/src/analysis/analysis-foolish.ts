import type { Settings } from '@ootmm/core';
import type { PathfinderState } from '../pathfind';
import type { World } from '../world';
import type { ItemPlacement, Location } from '../types';
import type { ItemProperties } from '../items/properties';
import type { Analysis } from './types';
import type { Item, PlayerItems } from '../items';

import { Monitor, Random, sample, shuffle } from '@ootmm/core';
import { isLocationRenewable, locationData, makeLocation } from '../locations';
import { Pathfinder } from '../pathfind';
import { ItemHelpers, Items } from '../items';

type ZigZagState = {
  allowed: Set<Location>;
  forbidden: Set<Location>;
}

type LogicPassAnalysisFoolishState = {
  monitor: Monitor;
  random: Random;
  worlds: World[];
  settings: Settings;
  items: ItemPlacement;
  analysis: Analysis;
  startingItems: PlayerItems;
  itemProperties: ItemProperties;
  fixedLocations: Set<Location>;
};

class LogicPassAnalysisFoolish {
  private pathfinder: Pathfinder;
  private conditionallyRequiredLocations: Set<string>;
  private zigZagCount: number = 0;

  constructor(
    private state: LogicPassAnalysisFoolishState,
  ) {
    this.pathfinder = new Pathfinder(this.state.worlds, this.state.settings, this.state.startingItems);
    this.conditionallyRequiredLocations = new Set();
  }

  private progress() {
    this.zigZagCount++;
    this.state.monitor.setProgress(this.zigZagCount, this.zigZagCount + 30);
  }

  private markAsSometimesRequired(loc: Location) {
    if (!this.conditionallyRequiredLocations.has(loc)) {
      const item = this.state.items.get(loc)!;
      this.state.monitor.debug(`Foolish Analysis - Sometimes Required: ${loc} (${item.item.id}@${item.player})`);
      this.conditionallyRequiredLocations.add(loc);
    }
  }

  private itemUses() {
    return this.state.worlds.map(() => new Set<Item>());
  }

  private affectsSearch(loc: Location, uses: Set<Item>[]) {
    const { item, player } = this.state.items.get(loc)!;
    if (item === Items.MM_MASK_ADULT || ItemHelpers.isTriforcePiece(item) || ItemHelpers.isNamedTriforce(item))
      return true;
    return player === 'all' ? uses.some(set => set.has(item)) : uses[player].has(item);
  }

  private canFinish(forbiddenLocations: Set<Location>) {
    return this.pathfinder.run(null, {
      items: this.state.items, forbiddenLocations, recursive: true, stopAtGoal: true,
    }).goal;
  }

  private monteCarloZigZagDown(zz: ZigZagState) {
    const locations = new Set(zz.allowed);
    const allowed = new Set(zz.allowed);
    const forbidden = new Set(zz.forbidden);
    let next: ZigZagState | null = null;
    let witness: PathfinderState | null = null;
    let witnessUses: Set<Item>[] | undefined;

    for (;;) {
      if (locations.size === 0) {
        break;
      }
      const loc = sample(this.state.random, locations);
      allowed.delete(loc);
      locations.delete(loc);
      forbidden.add(loc);

      if (witness && !witness.locations.has(loc)) {
        witnessUses = undefined;
        continue;
      }
      if (witnessUses && !this.affectsSearch(loc, witnessUses))
        continue;
      const itemUses = this.itemUses();
      const pathfinderState = this.pathfinder.run(null, {
        recursive: true, items: this.state.items, forbiddenLocations: forbidden, stopAtGoal: true, goalOnly: true, itemUses,
      });
      if (pathfinderState.goal) {
        witness = pathfinderState;
        witnessUses = itemUses;
      } else {
        forbidden.delete(loc);
        if (!this.conditionallyRequiredLocations.has(loc)) {
          if (!this.canFinish(forbidden))
            break;
          this.markAsSometimesRequired(loc);
          next = { allowed: new Set(allowed), forbidden: new Set(forbidden).add(loc) };
        }
        allowed.add(loc);
      }
    }

    return next;
  }

  private monteCarloZigZagUp(zz: ZigZagState) {
    const locations = new Set(zz.forbidden);
    const forbidden = new Set(zz.forbidden);
    const allowed = new Set(zz.allowed);
    let next: ZigZagState | null = null;
    let pathfinderState: PathfinderState | null = null;
    const reachable = new Set<Location>();
    const itemUses = this.itemUses();

    for (;;) {
      if (locations.size === 0) {
        break;
      }
      const loc = sample(this.state.random, locations);
      locations.delete(loc);
      forbidden.delete(loc);
      allowed.add(loc);
      if (pathfinderState && !reachable.has(loc))
        continue;
      const deferDoorChoices = !!pathfinderState && forbidden.size > 0 && !this.affectsSearch(loc, itemUses);
      pathfinderState = this.pathfinder.run(pathfinderState, {
        recursive: true, items: this.state.items, forbiddenLocations: forbidden, stopAtGoal: true,
        includeForbiddenReachable: reachable, itemUses, deferDoorChoices,
      });
      if (!pathfinderState.goal)
        continue;
      pathfinderState = null;
      reachable.clear();
      for (const uses of itemUses)
        uses.clear();
      if (!this.canFinish(forbidden))
        continue;
      if (!this.conditionallyRequiredLocations.has(loc)) {
        if (this.canFinish(new Set(forbidden).add(loc)))
          break;
        this.markAsSometimesRequired(loc);
        next = { allowed: new Set(allowed), forbidden: new Set(forbidden) };
      }
      allowed.delete(loc);
      forbidden.add(loc);
    }

    return next;
  }

  private monteCarloZigZag(locations: Set<Location>) {
    const allowed = new Set(locations);
    const forbidden = new Set<Location>();
    let zz: ZigZagState = { allowed, forbidden };
    let zzStack: ZigZagState[] = [];
    let result = false;
    zzStack.push(zz);

    for (;;) {
      const downStates = zzStack;
      zzStack = [];
      for (const zz of downStates) {
        for (;;) {
          const step = this.monteCarloZigZagDown(zz);
          this.progress();
          if (step) {
            result = true;
            zzStack.push(step);
          } else {
            break;
          }
        }
      }

      if (zzStack.length === 0) {
        break;
      }

      const upStates = zzStack;
      zzStack = [];
      for (const zz of upStates) {
        for (;;) {
          const step = this.monteCarloZigZagUp(zz);
          this.progress();
          if (step) {
            zzStack.push(step);
          } else {
            break;
          }
        }
      }

      if (zzStack.length === 0) {
        break;
      }
    }

    return result;
  }

  private removeGroups(order: Location[], forbidden: Set<Location>, canFinish: () => boolean) {
    const remove = (begin: number, end: number) => {
      if (begin === end)
        return;
      for (let i = begin; i < end; ++i)
        forbidden.add(order[i]);
      if (canFinish())
        return;
      for (let i = begin; i < end; ++i)
        forbidden.delete(order[i]);
      if (end - begin === 1)
        return;
      const mid = (begin + end) >>> 1;
      remove(begin, mid);
      remove(mid, end);
    };
    remove(0, order.length);
  }

  private findAlternateRoute(locations: Location[], results: Map<string, boolean>) {
    const known: Location[] = [];
    const candidates: Location[] = [];
    for (const loc of locations) {
      if (this.conditionallyRequiredLocations.has(loc))
        known.push(loc);
      else
        candidates.push(loc);
    }
    if (!candidates.length)
      return false;

    const forbidden = new Set<Location>();
    const canFinish = () => {
      const key = locations.map(loc => forbidden.has(loc) ? '1' : '0').join('');
      const cached = results.get(key);
      if (cached !== undefined)
        return cached;
      const { goal } = this.pathfinder.run(null, {
        recursive: true, items: this.state.items, forbiddenLocations: forbidden, stopAtGoal: true, goalOnly: true,
      });
      results.set(key, goal);
      return goal;
    };

    this.removeGroups(shuffle(this.state.random, known), forbidden, canFinish);
    this.progress();
    this.removeGroups(shuffle(this.state.random, candidates), forbidden, canFinish);
    this.progress();
    const needed = candidates.filter(loc => !forbidden.has(loc));
    for (const loc of needed)
      this.markAsSometimesRequired(loc);
    return needed.length > 0;
  }

  private verifyFoolish(useless: Set<Location>) {
    const { worlds, settings, startingItems, items } = this.state;
    const verifier = new Pathfinder(worlds, { ...settings, logic: 'beatable' }, startingItems);
    const canFinish = () => {
      const result = this.pathfinder.run(null, {
        recursive: true, items, forbiddenLocations: useless, stopAtGoal: true, goalOnly: true,
      });
      if (!result.goal)
        return false;
      const retained = new Map(items);
      for (const loc of useless)
        retained.delete(loc);
      return verifier.checkDoorProgression(retained);
    };
    if (canFinish())
      return;

    const keys = [...useless].filter(loc => {
      const { item } = items.get(loc)!;
      return ItemHelpers.isSmallKey(item) || ItemHelpers.isKeyRing(item) ||
        item === Items.OOT_SKELETON_KEY || item === Items.MM_SKELETON_KEY || item === Items.SHARED_SKELETON_KEY;
    });
    for (const loc of keys)
      useless.delete(loc);
    if (keys.length && canFinish())
      return;

    const remaining = [...useless].filter(loc => !this.state.analysis.useless.has(loc));
    for (const loc of remaining)
      useless.delete(loc);
    if (useless.size && !canFinish())
      useless.clear();
    this.removeGroups(remaining, useless, canFinish);
  }

  private uselessLocs() {
    const allLocs = this.state.worlds.map((x, i) => [...x.locations].map(y => makeLocation(y, i))).flat();
    const locs = new Set<Location>();
    for (const loc of allLocs) {
      if (this.state.fixedLocations.has(loc)) continue;
      if (this.state.analysis.unreachable.has(loc)) continue;
      if (this.state.analysis.required.has(loc)) continue;
      if (this.conditionallyRequiredLocations.has(loc)) continue;
      locs.add(loc);
    }

    return locs;
  }

  run() {
    if (!this.state.settings.probabilisticFoolish || this.state.settings.logic === 'none') {
      return { analysis: this.state.analysis };
    }

    this.state.monitor.log("Logic: Probabilistic Foolish Analysis");

    /* Mark playthrough locs as conditionally required */
    for (const sphere of this.state.analysis.spheres) {
      for (const entry of sphere) {
        if (entry.type === 'location') {
          if (!this.state.analysis.required.has(entry.location)) {
            this.conditionallyRequiredLocations.add(entry.location);
          }
        }
      }
    }

    /* Get all candidates */
    const allLocs = this.state.worlds.map((x, i) => [...x.locations].map(y => makeLocation(y, i))).flat();
    const locsSet = new Set<Location>();
    for (const loc of allLocs) {
      if (this.state.fixedLocations.has(loc)) continue;
      if (this.state.analysis.required.has(loc)) continue;
      if (this.state.analysis.unreachable.has(loc)) continue;
      if (this.state.analysis.useless.has(loc)) continue;
      const item = this.state.items.get(loc)!;
      const locD = locationData(loc);
      if (ItemHelpers.isItemConsumable(item.item) && !isLocationRenewable(loc) && !this.state.itemProperties.license.has(item.item)) continue;
      locsSet.add(loc);
    }

    const { settings, worlds } = this.state;
    const grouped = worlds.length > 1 || (settings.logic === 'allLocations' && settings.erMixedDoors);
    const candidates = grouped ? [...locsSet] : undefined;
    const results = new Map<string, boolean>();
    let failures = 0;
    for (;;) {
      const found = candidates ? this.findAlternateRoute(candidates, results) : this.monteCarloZigZag(locsSet);
      if (found) {
        failures = 0;
      } else {
        failures++;
      }
      if (failures >= 3)
        break;
    }

    const useless = this.uselessLocs();
    if (candidates)
      this.verifyFoolish(useless);
    for (const loc of useless) {
      if (!this.state.analysis.useless.has(loc))
        this.state.monitor.debug("Foolish Analysis - ZigZag Foolish: " + loc);
    }

    return { analysis: { ...this.state.analysis, useless } };
  }
}

export function logicPassAnalysisFoolish(state: LogicPassAnalysisFoolishState) {
  return new LogicPassAnalysisFoolish(state).run();
}
