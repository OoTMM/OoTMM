import type { PlaythroughTrace, TraceStep } from './trace';
import type { Settings } from '@ootmm/core';
import type { ItemPlacement, Location } from '../types';
import type { World, WorldArea } from '../world';
import type { Expr, AreaData, ExprDependencies, ExprResult, ExprEvalCache } from '../expr';
import type { Age } from '../age';
import type { Item, ItemsCount, PlayerItems } from '../items';

import { countMapAdd } from '@ootmm/core';
import { ItemHelpers, Items } from '../items';
import { exprEvent, exprEnemy, exprAnd, exprOr, MM_TIME_SLICES } from '../expr';
import { AGE_ADULT, AGE_CHILD, AGES } from '../age';
import { isLocationLicenseGranting, isLocationRenewable, locationData, makeLocation } from '../locations';
import { ANALYSIS_EVENTS } from '../analysis';
import {
  EntranceSearch, fixedRule, type EntranceRules,
  EVENT_TIME_TRAVEL, MASK_MM_TIME, MASK_MM_TIME2, ootTimeMask, waitUntilEnd, worldGoalReached,
} from './entrance-search';

type ExprResultWithDeps = {
  result: ExprResult;
  deps: ExprDependencies;
};

const ALWAYS: ExprResultWithDeps = { result: { result: true }, deps: { items: [], events: [] } };
const NEVER: ExprResultWithDeps = { result: { result: false }, deps: { items: [], events: [] } };

type PathfinderDependencyList = {
  locations?: Set<string>;
  events?: Set<string>;
  gossips?: Set<string>;
  exits?: Set<string>;
};

type PathfinderDependencySet<T> = Map<T, Map<string, PathfinderDependencyList>>;

type PathfinderDependencies = {
  items: PathfinderDependencySet<Item>;
  events: PathfinderDependencySet<string>;
  parent?: PathfinderDependencies;
};

type PathfinderAgeState = {
  areas: Map<string, AreaData>;
  dependencies: PathfinderDependencies;
};

type PathfinderWorldState = {
  openDoors: Set<number>;
  spentKeys: ItemsCount;
  pendingDoors: Map<Item, Map<number, { age: Age; area: string; exit: string }[]>>;
  ages: [PathfinderAgeState, PathfinderAgeState];
  uncollectedLocations: Set<string>;
  collectedLocations: Set<string>;
  items: ItemsCount;
  licenses: ItemsCount;
  renewables: ItemsCount;
  locations: Set<string>;
  forbiddenReachableLocations: Set<string>;
  events: Set<string>;
  newEvents: Set<string>;
  restrictedLocations?: Set<string>;
  forbiddenLocations?: Set<string>;
}

export type PathfinderState = {
  stopped: boolean;
  goal: boolean;
  ganonMajora: boolean;
  started: boolean;
  ws: PathfinderWorldState[];
  previousAssumedItems: PlayerItems;

  /* Output */
  locations: Set<Location>;
  newLocations: Set<Location>;
  gossips: Set<string>[];
}

function forkAge(age: PathfinderAgeState): PathfinderAgeState {
  return {
    areas: age.areas,
    dependencies: {
      items: new Map(age.dependencies.items),
      events: new Map(age.dependencies.events),
      parent: age.dependencies,
    },
  };
}

function forkDoorState(state: PathfinderState): PathfinderState {
  return {
    ...state,
    gossips: state.gossips.map(gossip => new Set(gossip)),
    ws: state.ws.map(ws => ({
      ...ws,
      openDoors: new Set(ws.openDoors),
      spentKeys: new Map(ws.spentKeys),
      pendingDoors: new Map(ws.pendingDoors),
      ages: [forkAge(ws.ages[0]), forkAge(ws.ages[1])],
    })),
  };
}

function copyDoorStart(parent: PathfinderState): PathfinderState {
  const copy = forkDoorState(parent);
  copy.locations = new Set(parent.locations);
  copy.newLocations = new Set();
  for (const ws of copy.ws) {
    for (const age of ws.ages)
      age.areas = new Map(age.areas);
    for (const [key, pending] of ws.pendingDoors)
      ws.pendingDoors.set(key, new Map(pending));
    ws.items = new Map(ws.items);
    ws.licenses = new Map(ws.licenses);
    ws.renewables = new Map(ws.renewables);
    ws.events = new Set(ws.events);
    ws.locations = new Set(ws.locations);
    ws.collectedLocations = new Set(ws.collectedLocations);
    ws.uncollectedLocations = new Set(ws.uncollectedLocations);
  }
  return copy;
}

const defaultAgeState = (): PathfinderAgeState => ({
  areas: new Map(),
  dependencies: {
    items: new Map(),
    events: new Map(),
  },
});

const defaultWorldState = (startingItems: ItemsCount): PathfinderWorldState => ({
  openDoors: new Set(),
  spentKeys: new Map(),
  pendingDoors: new Map(),
  ages: [defaultAgeState(), defaultAgeState()],
  uncollectedLocations: new Set(),
  collectedLocations: new Set(),
  items: new Map(startingItems),
  licenses: new Map(startingItems),
  renewables: new Map(),
  forbiddenReachableLocations: new Set(),
  events: new Set(),
  newEvents: new Set(),
  locations: new Set(),
});

const defaultWorldStates = (startingItems: PlayerItems, worldCount: number) => {
  const ws: PathfinderWorldState[] = [];

  for (let world = 0; world < worldCount; ++world) {
    const itemCount: ItemsCount = new Map;
    for (const [pi, count] of startingItems) {
      if (pi.player === world) {
        itemCount.set(pi.item, count);
      }
    }
    ws.push(defaultWorldState(itemCount));
  }

  return ws;
}

const defaultState = (startingItems: PlayerItems, worldCount: number): PathfinderState => {
  const gossips: Set<string>[] = [];

  for (let world = 0; world < worldCount; ++world) {
    gossips.push(new Set());
  }

  return {
    stopped: false,
    previousAssumedItems: new Map,
    goal: false,
    ganonMajora: false,
    started: false,
    ws: defaultWorldStates(startingItems, worldCount),
    locations: new Set(),
    newLocations: new Set(),
    gossips,
  };
};

const defaultAreaData = (): AreaData => ({
  ootTime: 0,
  mmTime: 0,
  mmTime2: 0,
  flagsOn: 0,
  flagsOff: 0,
});

const mergeAreaData = (a: AreaData, b: AreaData): AreaData => ({
  ootTime: (a.ootTime | b.ootTime) >>> 0,
  mmTime: (a.mmTime | b.mmTime) >>> 0,
  mmTime2: (a.mmTime2 | b.mmTime2) >>> 0,
  flagsOn: (a.flagsOn & b.flagsOn) >>> 0,
  flagsOff: (a.flagsOff & b.flagsOff) >>> 0,
});

const coveringAreaData = (a: AreaData, b: AreaData): boolean => {
  if (((a.ootTime | b.ootTime) >>> 0) !== a.ootTime) return false;
  if (((a.mmTime | b.mmTime) >>> 0) !== a.mmTime) return false;
  if (((a.mmTime2 | b.mmTime2) >>> 0) !== a.mmTime2) return false;
  if (((a.flagsOn & b.flagsOn) >>> 0) !== a.flagsOn) return false;
  if (((a.flagsOff & b.flagsOff) >>> 0) !== a.flagsOff) return false;
  return true;
}

const cloneAreaData = (a: AreaData): AreaData => ({
  ootTime: a.ootTime,
  mmTime: a.mmTime,
  mmTime2: a.mmTime2,
  flagsOn: a.flagsOn,
  flagsOff: a.flagsOff,
});

export type EnemyCompatibilityFailure = {
  world: number;
  name: string;
  target: string;
  allows: (candidate: Expr) => boolean;
};

type DoorCheck =
  | { type: 'placement'; world: number; key: Item }
  | { type: 'pending'; world: number; key: Item; doors: number[] };

type PathfinderOptions = {
  trace?: PlaythroughTrace[];
  deferDoorChoices?: boolean;
  stopAfterOpening?: Extract<DoorCheck, { type: 'pending' }>;
  canOpenDoor?: (world: number, key: Item, id: number, count: number) => boolean;
  ignoreEnemyCombat?: boolean;
  assumedItems?: PlayerItems;
  items?: ItemPlacement;
  recursive?: boolean;
  stopAtGoal?: boolean;
  goalOnly?: boolean;
  itemUses?: Set<Item>[];
  restrictedLocations?: Set<Location>;
  restrictedAnalysisEvents?: ReadonlySet<string>[];
  forbiddenLocations?: Set<Location>;
  includeForbiddenReachable?: boolean | Set<Location>;
  gossips?: boolean;
  singleWorld?: number;
};

type EntranceCheck = 'reachability' | 'counts';
type RunOptions = PathfinderOptions & { entranceCheck?: EntranceCheck; rules?: EntranceRules[] };
type AreaVisit = { worldId: number; age: Age; area: string; data: AreaData; from: string; step?: TraceStep };
type DoorTrial = { complete: boolean; opened: Set<number>[] };
type LocationInfo = { location: Location; renewable?: boolean; license?: boolean };

export class Pathfinder {
  private readonly pendingAreas: AreaVisit[] = [];
  private opts!: RunOptions;
  private state!: PathfinderState;
  private doorUndo?: (() => void)[];
  private doorProbe?: Pathfinder;
  private readonly evalCaches: [ExprEvalCache, ExprEvalCache][] = [];
  private doorPools?: Map<Item, Set<number>>[];
  private lastFailedOpening?: ReadonlySet<number>[];
  private readonly globalLocations: Map<string, LocationInfo>[] = [];
  private entranceSearch?: EntranceSearch | null;
  private readonly fixed?: { world: number; items: PlayerItems; rules: EntranceRules[] };

  constructor(
    private readonly worlds: World[],
    private readonly settings: Settings,
    private readonly startingItems: PlayerItems,
    fixedInventory?: { world: number; items: PlayerItems },
  ) {
    if (fixedInventory)
      this.fixed = { ...fixedInventory, rules: [[], []] };
    const cache = (): ExprEvalCache => ({ run: 0, successes: [] });
    for (const _ of worlds) {
      this.evalCaches.push([cache(), cache()]);
      this.globalLocations.push(new Map());
    }
  }

  private globalLocation(worldId: number, location: string): Location {
    return this.locationInfo(worldId, location).location;
  }

  private locationInfo(worldId: number, location: string) {
    const cache = this.globalLocations[worldId];
    let value = cache.get(location);
    if (value === undefined) {
      value = { location: makeLocation(location, worldId), renewable: undefined, license: undefined };
      cache.set(location, value);
    }
    return value;
  }

  checkEntranceLayout(worldId: number, items: PlayerItems, required?: number): { goal: boolean; locations: number } | false {
    const fixed = this.fixed;
    if (!fixed || fixed.world !== worldId || fixed.items !== items)
      return this.checkEntrances(worldId, items, 'counts');

    const world = this.worlds[worldId];
    if (this.entranceSearch) {
      const result = this.entranceSearch.run(world, required);
      if (result !== null) return result;
      this.entranceSearch = null;
    }

    const result = this.checkEntrances(worldId, items, 'counts');
    if (this.entranceSearch === undefined)
      this.entranceSearch = EntranceSearch.create(world, this.settings, this.state.ws[worldId], fixed.rules);
    return result;
  }

  checkEntrances(singleWorld: number, assumedItems?: PlayerItems, mode: EntranceCheck = 'reachability') {
    const state = this.runInternal(null, {
      singleWorld, assumedItems, recursive: true, ignoreEnemyCombat: this.settings.logic === 'allLocations',
      entranceCheck: mode,
      rules: this.fixed?.world === singleWorld && this.fixed.items === assumedItems ? this.fixed.rules : undefined,
    });
    const ws = state.ws[singleWorld];
    if (mode === 'counts' && this.settings.logic !== 'none') {
      const world = this.worlds[singleWorld];
      for (const age of AGES) {
        for (const area of ws.ages[age].areas.keys()) {
          const locations = world.areas[area].locations;
          for (const loc in locations) {
            if (!ws.locations.has(loc) && this.evalExpr(singleWorld, locations[loc], age, area).result.result)
              ws.locations.add(loc);
          }
        }
      }
    }
    return { goal: state.goal, locations: ws.locations.size, ages: ws.ages };
  }

  run(state: PathfinderState | null, opts?: PathfinderOptions) {
    return this.runInternal(state, opts);
  }

  private runInternal(state: PathfinderState | null, opts?: RunOptions) {
    for (const caches of this.evalCaches)
      for (const cache of caches)
        ++cache.run;
    this.opts = opts || {};
    this.state = state ?? defaultState(this.startingItems, this.worlds.length);

    /* Restricted locations */
    if (this.opts.restrictedLocations) {
      for (let world = 0; world < this.worlds.length; ++world) {
        this.state.ws[world].restrictedLocations = new Set();
      }

      for (const loc of this.opts.restrictedLocations) {
        const locD = locationData(loc);
        this.state.ws[locD.world as number].restrictedLocations!.add(locD.id);
      }
    } else {
      for (let world = 0; world < this.worlds.length; ++world) {
        this.state.ws[world].restrictedLocations = undefined;
      }
    }

    /* Forbidden locations */
    if (this.opts.forbiddenLocations) {
      for (let world = 0; world < this.worlds.length; ++world) {
        this.state.ws[world].forbiddenLocations = new Set();
      }

      for (const loc of this.opts.forbiddenLocations) {
        const locD = locationData(loc);
        this.state.ws[locD.world as number].forbiddenLocations!.add(locD.id);
      }
    } else {
      for (let world = 0; world < this.worlds.length; ++world) {
        this.state.ws[world].forbiddenLocations = undefined;
      }
    }

    /* Handle no logic */
    if (this.settings.logic === 'none') {
      this.state.goal = true;
      const locations: Location[][] = [];
      this.state.gossips = [];
      for (let worldId = 0; worldId < this.worlds.length; ++worldId) {
        const world = this.worlds[worldId];
        const worldGossips = new Set(Object.values(world.areas).map(x => Object.keys(x.gossip || {})).flat());
        this.state.gossips.push(worldGossips);
        const locs = [...world.locations].map(x => this.globalLocation(worldId, x));
        locations.push(locs);
      }
      this.state.locations = new Set(locations.flat());
    } else {
      this.pathfind();
    }
    return this.state;
  }

  /**
   * Explore an area, adding all locations and events to the queue
   */
  private explainStep(worldId: number, age: Age, area: string, expr: Expr, step: TraceStep) {
    const ws = this.state.ws[worldId];
    this.opts.trace![worldId].rule(step, expr, {
      settings: this.settings, world: this.worlds[worldId], areaData: ws.ages[age].areas.get(area)!,
      items: ws.items, licenses: ws.licenses, renewables: ws.renewables, events: ws.events, age,
    });
  }

  private exploreArea(worldId: number, age: Age, area: string, sourceAreaData: AreaData, fromArea: string, step?: TraceStep) {
    this.pendingAreas.push({ worldId, age, area, data: sourceAreaData, from: fromArea, step });
    if (this.pendingAreas.length > 1)
      return;
    try {
      for (const next of this.pendingAreas) {
        if (this.state.stopped)
          break;
        this.visitArea(next.worldId, next.age, next.area, next.data, next.from, next.step);
      }
    } finally {
      this.pendingAreas.length = 0;
    }
  }

  private visitArea(worldId: number, age: Age, area: string, sourceAreaData: AreaData, fromArea: string, step?: TraceStep) {
    const world = this.worlds[worldId];
    const ws = this.state.ws[worldId];
    const as = ws.ages[age];
    const previousAreaData = as.areas.get(area);
    const newAreaData = previousAreaData ? mergeAreaData(previousAreaData, sourceAreaData) : cloneAreaData(sourceAreaData);
    const worldArea = world.areas[area];

    const trace = this.opts.trace?.[worldId];
    if (trace && !step) {
      step = trace.step(area, age, sourceAreaData);
      if (area === 'OOT SPAWN') step.conditions.push('Spawn');
      else if (worldArea.game === 'mm')
        step.items.push({ id: Items.MM_MASK_ADULT.id, count: 1, kind: 'age change' });
      else this.explainStep(worldId, age, area, exprEvent(EVENT_TIME_TRAVEL), step);
    }

    if (worldArea.carrying === 'burning_stick') {
      if (worldArea.game === 'mm' && !newAreaData.mmTime && !newAreaData.mmTime2)
        return;
    } else if (worldArea.game === 'oot') {
      newAreaData.ootTime |= ootTimeMask(worldArea.time);
    } else {
      /* MM: Expand the time range */
      if (newAreaData.mmTime === 0 && newAreaData.mmTime2 === 0) {
        return;
      }

      if (worldArea.stay === null) {
        waitUntilEnd(newAreaData);
      } else if (newAreaData.mmTime !== MASK_MM_TIME || newAreaData.mmTime2 !== MASK_MM_TIME2) {
        /* We can wait but there are conditions */
        let waitMode = false;

        for (let i = 0; i < MM_TIME_SLICES.length; ++i) {
          const mask1 = (i < 32) ? (1 << i) >>> 0 : 0;
          const mask2 = (i < 32) ? 0 : (1 << ((i - 32) >>> 0)) >>> 0;
          if ((newAreaData.mmTime & mask1) || (newAreaData.mmTime2 & mask2)) {
            waitMode = true;
          } else if (waitMode) {
            const stayExpr = worldArea.stay![i];
            const result = this.evalExpr(worldId, stayExpr, age, area);
            if (result.result.result) {
              if (step) this.explainStep(worldId, age, area, stayExpr, step);
              waitMode = true;
              newAreaData.mmTime = (newAreaData.mmTime | mask1) >>> 0;
              newAreaData.mmTime2 = (newAreaData.mmTime2 | mask2) >>> 0;
            } else {
              /* We can't wait! */
              waitMode = false;
              if (area !== fromArea) {
                this.trackDependencies('exits', as.dependencies, area, fromArea, result);
              }
            }
          }
        }
      }
    }

    if (!worldArea.carrying && area !== fromArea && (worldArea.game === 'oot'
      ? worldArea.ageChange && ws.events.has(EVENT_TIME_TRAVEL)
      : this.settings.crossAge && ws.items.has(Items.MM_MASK_ADULT))) {
      const otherAge = age === AGE_CHILD ? AGE_ADULT : AGE_CHILD;
      const other = ws.ages[otherAge].areas.get(area);
      if (!other || !coveringAreaData(other, newAreaData) ||
          (worldArea.game === 'mm' && worldArea.stay !== null && (other.mmTime !== MASK_MM_TIME || other.mmTime2 !== MASK_MM_TIME2)))
        this.exploreArea(worldId, otherAge, area, newAreaData, area);
    }

    if (previousAreaData && coveringAreaData(previousAreaData, newAreaData)) {
      return;
    }
    this.doorUndo?.push(() => previousAreaData ? as.areas.set(area, previousAreaData) : as.areas.delete(area));
    as.areas.set(area, newAreaData);
    if (step) trace!.visit(step, newAreaData, previousAreaData && !coveringAreaData(sourceAreaData, previousAreaData) ? previousAreaData : undefined);

    /* Eval locations */
    if (this.opts.entranceCheck !== 'counts') {
      for (const l in worldArea.locations) {
        if (ws.restrictedLocations && !this.opts.includeForbiddenReachable && !ws.restrictedLocations.has(l)) {
          continue;
        }
        if (ws.forbiddenLocations && !this.opts.includeForbiddenReachable && ws.forbiddenLocations.has(l)) {
          continue;
        }
        this.evalLocation(worldId, age, area, l, worldArea.locations[l]);
      }
    }

    /* Eval events */
    for (const e in worldArea.events) {
      if (this.opts.restrictedAnalysisEvents && ANALYSIS_EVENTS.has(e) && !this.opts.restrictedAnalysisEvents[worldId].has(e))
        continue;
      this.evalEvent(worldId, age, area, e, worldArea.events[e]);
    }

    /* Eval exits */
    for (const e in worldArea.exits) {
      this.evalExit(worldId, age, area, e, worldArea, newAreaData);
    }

    /* Eval gossips */
    if (this.opts.gossips) {
      for (const g of Object.keys(worldArea.gossip)) {
        this.evalGossip(worldId, age, area, g);
      }
    }
  }

  private evalExpr(worldId: number, expr: Expr, age: Age, area: string, ignoredEnemies?: ReadonlySet<string>) {
    if (expr.type === 'true')
      return ALWAYS;
    if (expr.type === 'false')
      return NEVER;
    const rules = ignoredEnemies ? undefined : this.opts.rules?.[age];
    const cached = rules?.[expr.id];
    if (cached != null)
      return cached ? ALWAYS : NEVER;
    const world = this.worlds[worldId];
    const ws = this.state.ws[worldId];
    const as = ws.ages[age];
    const areaData = as.areas.get(area)!;
    const state = { settings: this.settings, world, areaData, items: ws.items, renewables: ws.renewables, licenses: ws.licenses, age, events: ws.events, itemUses: this.opts.itemUses?.[worldId], evalCache: ignoredEnemies ? undefined : this.evalCaches[worldId][age], ignoreEnemyCombat: ignoredEnemies ?? this.opts.ignoreEnemyCombat };

    if (rules && cached === undefined) {
      const value = fixedRule(rules, expr, state);
      if (value !== null)
        return value ? ALWAYS : NEVER;
    }

    const deps: ExprDependencies = {
      items: [],
      events: [],
    }
    const result = expr.eval(state, deps);
    return { result, deps };
  }

  enemyCompatibilityFailures(): EnemyCompatibilityFailure[] {
    if (this.settings.logic !== 'allLocations')
      return [];
    const failures: EnemyCompatibilityFailure[] = [];
    const empty = new Set<string>();
    let actual: PathfinderState | undefined;
    for (let world = 0; world < this.worlds.length; ++world) {
      const ws = this.state.ws[world];
      for (const [area, data] of Object.entries(this.worlds[world].areas)) {
        for (const section of ['locations', 'events', 'exits'] as const)
          for (const [key, rule] of Object.entries(data[section])) {
            const enemies = new Map<string, string>();
            const visit = (expr: Expr): void => {
              if (expr.type === 'enemy')
                enemies.set(expr.name, expr.target);
              else if (expr.type === 'and' || expr.type === 'or')
                expr.exprs.forEach(visit);
            };
            visit(rule);
            if (!enemies.size)
              continue;
            const ignored = new Set(enemies.keys());
            const ages = AGES.filter(age => ws.ages[age].areas.has(area) && this.evalExpr(world, rule, age, area, ignored).result.result);
            if (!ages.length)
              continue;
            const possible = (expr: Expr, relaxed: ReadonlySet<string>) => ages.some(age => this.evalExpr(world, expr, age, area, relaxed).result.result);
            if (possible(rule, empty))
              continue;
            if (section === 'locations' && ws.locations.has(key)) {
              actual ??= new Pathfinder(this.worlds, this.settings, this.startingItems).run(null, {
                assumedItems: this.opts.assumedItems, recursive: true,
              });
              if (actual.ws[world].locations.has(key))
                continue;
            }
            for (const name of enemies.keys()) {
              ignored.delete(name);
              if (!possible(rule, ignored))
                ignored.add(name);
            }
            for (const name of ignored) {
              const relaxed = new Set(ignored);
              relaxed.delete(name);
              const replace = (expr: Expr, candidate: Expr): Expr => {
                if (expr.type === 'enemy')
                  return expr.name === name ? exprEnemy(name, expr.target, candidate) : expr;
                if (expr.type === 'and')
                  return exprAnd(expr.exprs.map(child => replace(child, candidate)));
                if (expr.type === 'or')
                  return exprOr(expr.exprs.map(child => replace(child, candidate)));
                return expr;
              };
              failures.push({ world, name, target: enemies.get(name)!, allows: candidate => possible(replace(rule, candidate), relaxed) });
            }
          }
      }
    }
    return failures;
  }

  private addDependencies<T>(type: keyof PathfinderDependencyList, set: PathfinderDependencySet<T>, parent: PathfinderDependencySet<T> | undefined, id: string, area: string, dependents: T[]) {
    for (const dep of dependents) {
      let entries = set.get(dep);
      const shared = parent?.get(dep);
      if (!entries || entries === shared) {
        entries = entries ? new Map(entries) : new Map();
        set.set(dep, entries);
      }
      let data = entries.get(area);
      const original = shared?.get(area);
      if (!data || data === original) {
        data = data ? { ...data } : { locations: undefined, events: undefined, exits: undefined, gossips: undefined };
        entries.set(area, data);
      }
      if (!data[type] || data[type] === original?.[type])
        data[type] = data[type] ? new Set(data[type]) : new Set();
      data[type].add(id);
    }
  }

  private resultNeedsTracking(result: ExprResult) {
    return (result.result === false || result.restrictions);
  }

  private trackDependencies(type: 'exits' | 'locations' | 'events' | 'gossips', deps: PathfinderDependencies, id: string, area: string, result: ExprResultWithDeps) {
    if (!this.resultNeedsTracking(result.result)) {
      return;
    }

    if (!this.opts.entranceCheck && result.deps.items.length)
      this.addDependencies(type, deps.items, deps.parent?.items, id, area, result.deps.items);
    if (result.deps.events.length)
      this.addDependencies(type, deps.events, deps.parent?.events, id, area, result.deps.events);
  }

  private requeueItem(worldId: number, item: Item) {
    const ws = this.state.ws[worldId];
    for (const age of AGES) {
      const as = ws.ages[age];
      const deps = as.dependencies.items.get(item);
      if (deps) {
        as.dependencies.items.delete(item);
        for (const [area, d] of deps) {
          d.exits?.forEach(x => this.evalExit(worldId, age, area, x));
          d.events?.forEach(x => this.evalEvent(worldId, age, area, x));
          d.locations?.forEach(x => this.evalLocation(worldId, age, area, x));
          if (this.opts.gossips) {
            d.gossips?.forEach(x => this.evalGossip(worldId, age, area, x));
          }
        }
      }
    }

    /* If the item is MM adult mask & cross-age is enabled, re-explore every area */
    if (item === Items.MM_MASK_ADULT && this.settings.crossAge) {
      const world = this.worlds[worldId];
      for (const [area, areaData] of ws.ages[AGE_CHILD].areas) {
        const a = world.areas[area];
        if (a.game === 'mm' && !a.carrying)
          this.exploreArea(worldId, AGE_ADULT, area, areaData, area);
      }
      for (const [area, areaData] of ws.ages[AGE_ADULT].areas) {
        const a = world.areas[area];
        if (a.game === 'mm' && !a.carrying)
          this.exploreArea(worldId, AGE_CHILD, area, areaData, area);
      }
    }
  }

  private addLocationDelayed(worldId: number, loc: string) {
    if (this.opts.recursive) {
      this.addLocation(worldId, loc);
    } else {
      const ws = this.state.ws[worldId];
      const globalLoc = this.globalLocation(worldId, loc);
      this.state.locations.add(globalLoc);
      this.state.newLocations.add(globalLoc);
      ws.locations.add(loc);
      ws.uncollectedLocations.add(loc);
    }
  }

  private addItem(counts: ItemsCount, item: Item) {
    if (this.doorUndo) {
      const previous = counts.get(item);
      this.doorUndo.push(() => previous === undefined ? counts.delete(item) : counts.set(item, previous));
    }
    countMapAdd(counts, item);
  }

  private collectLocation(worldId: number, loc: string) {
    const ws = this.state.ws[worldId];
    if (ws.collectedLocations.has(loc)) {
      return;
    }
    const world = this.worlds[worldId];
    const info = this.locationInfo(worldId, loc);
    const globalLoc = info.location;
    const playerItem = this.opts.items?.get(globalLoc);
    if (playerItem) {
      const otherWss = playerItem.player === 'all' ? this.state.ws : [this.state.ws[playerItem.player]];
      if (!this.doorUndo) {
        ws.uncollectedLocations.delete(loc);
        ws.collectedLocations.add(loc);
      }
      for (const otherWs of otherWss)
        this.addItem(otherWs.items, playerItem.item);
      if (info.renewable ??= isLocationRenewable(globalLoc)) {
        for (const otherWs of otherWss) {
          this.addItem(otherWs.renewables, playerItem.item);
        }
      }
      if (info.license ??= isLocationLicenseGranting(world, globalLoc)) {
        for (const otherWs of otherWss) {
          this.addItem(otherWs.licenses, playerItem.item);
        }
      }

      if (this.opts.trace) {
        for (const [player, trace] of this.opts.trace.entries())
          if (playerItem.player === 'all' || player === playerItem.player)
            trace.collect(playerItem.item, globalLoc, !!info.renewable, !!info.license);
      }
      if (playerItem.player === 'all') {
        for (let i = 0; i < this.worlds.length; ++i) {
          this.requeueItem(i, playerItem.item);
        }
      } else {
        this.requeueItem(playerItem.player, playerItem.item);
      }

      if (ItemHelpers.isTriforcePiece(playerItem.item)) {
        this.updateGoalFlags();
      }
    } else if (!this.doorUndo) {
      ws.uncollectedLocations.add(loc);
    }
  }

  private addLocation(worldId: number, loc: string) {
    const ws = this.state.ws[worldId];
    if (this.opts.entranceCheck) {
      ws.locations.add(loc);
      return;
    }
    const globalLoc = this.globalLocation(worldId, loc);
    const locations = this.state.locations;
    this.doorUndo?.push(() => {
      locations.delete(globalLoc);
      ws.locations.delete(loc);
    });
    locations.add(globalLoc);
    ws.locations.add(loc);
    this.collectLocation(worldId, loc);
  }

  private addEvent(worldId: number, event: string) {
    const world = this.worlds[worldId];
    const ws = this.state.ws[worldId];
    this.doorUndo?.push(() => ws.events.delete(event));
    ws.events.add(event);
    if (event === 'OOT_GANON' || event === 'OOT_GANON_PRE_BOSS' || event === 'MM_MAJORA' || event === 'MM_MAJORA_PRE_BOSS') {
      this.updateGoalFlags();
    }

    for (const evAge of AGES) {
      const evAs = ws.ages[evAge];
      const deps = evAs.dependencies.events.get(event);
      if (deps) {
        evAs.dependencies.events.delete(event);
        for (const [area, d] of deps) {
          d.exits?.forEach(x => this.evalExit(worldId, evAge, area, x));
          d.events?.forEach(x => this.evalEvent(worldId, evAge, area, x));
          d.locations?.forEach(x => this.evalLocation(worldId, evAge, area, x));
          if (this.opts.gossips) {
            d.gossips?.forEach(x => this.evalGossip(worldId, evAge, area, x));
          }
        }
      }
    }

    /* If it's time travel at will, we need to re-explore everything */
    if (event === EVENT_TIME_TRAVEL) {
      for (const [area, areaData] of ws.ages[AGE_CHILD].areas) {
        const a = world.areas[area];
        if (a.game === 'oot' && a.ageChange)
          this.exploreArea(worldId, AGE_ADULT, area, areaData, area);
      }
      for (const [area, areaData] of ws.ages[AGE_ADULT].areas) {
        const a = world.areas[area];
        if (a.game === 'oot' && a.ageChange)
          this.exploreArea(worldId, AGE_CHILD, area, areaData, area);
      }
    }
  }

  private addEventDelayed(worldId: number, event: string) {
    if (this.opts.recursive || !ANALYSIS_EVENTS.has(event)) {
      this.addEvent(worldId, event);
    } else {
      const ws = this.state.ws[worldId];
      ws.newEvents.add(event);
    }
  }

  checkDoorProgression(items: ItemPlacement, assumedItems?: PlayerItems) {
    return this.verifyDoorChoices({ items, assumedItems });
  }

  checkKeyPlacement(items: ItemPlacement, assumedItems: PlayerItems, world: number, key: Item) {
    return this.verifyDoorChoices({ items, assumedItems }, { type: 'placement', world, key });
  }

  private getDoorProbe(): Pathfinder {
    return this.doorProbe ??= new Pathfinder(this.worlds, this.settings, this.startingItems);
  }

  private resumeDoorChoice<T>(parent: PathfinderState, opts: PathfinderOptions, inspect: (state: PathfinderState) => T, reverse = false): T {
    const previousUndo = this.doorUndo;
    const previousState = this.state;
    const previousOpts = this.opts;
    const undo: (() => void)[] = [];
    this.doorUndo = undo;
    try {
      this.opts = { ...opts, trace: undefined };
      this.state = forkDoorState(parent);
      if (reverse) {
        for (const ws of this.state.ws)
          for (const [key, pending] of ws.pendingDoors)
            ws.pendingDoors.set(key, new Map([...pending].reverse()));
      }
      for (const caches of this.evalCaches)
        for (const cache of caches)
          ++cache.run;
      this.openDoors();
      return inspect(this.state);
    } finally {
      for (let i = undo.length - 1; i >= 0; --i)
        undo[i]();
      this.doorUndo = previousUndo;
      this.state = previousState;
      this.opts = previousOpts;
    }
  }

  private doorProgressionComplete(state: PathfinderState) {
    return state.goal && (this.settings.goal !== 'triforce3' || state.ganonMajora) &&
      (this.settings.logic !== 'allLocations' || state.locations.size === this.worlds.reduce((sum, world) => sum + world.locations.size, 0));
  }

  private spendableKeys(start: PathfinderWorldState, key: Item, opened: ReadonlySet<number>) {
    let count = start.spentKeys.get(key) ?? 0;
    for (const id of start.pendingDoors.get(key)?.keys() ?? [])
      if (opened.has(id))
        ++count;
    return count;
  }

  private recordBlockedPools(initial: PathfinderState, leaf: PathfinderState, blocked: Set<Item>[]) {
    if (!leaf.goal)
      this.lastFailedOpening = leaf.ws.map(ws => ws.openDoors);
    for (const [world, ws] of leaf.ws.entries()) {
      for (const key of ws.pendingDoors.keys()) {
        if ((ws.spentKeys.get(key) ?? 0) > this.spendableKeys(initial.ws[world], key, ws.openDoors))
          return;
      }
    }
    for (const [world, ws] of initial.ws.entries()) {
      for (const [key, doors] of ws.pendingDoors) {
        for (const id of doors.keys()) {
          if (!leaf.ws[world].openDoors.has(id)) {
            blocked[world].add(key);
            break;
          }
        }
      }
    }
  }

  private verifyDoorChoices(opts: PathfinderOptions, check?: DoorCheck, blocked?: Set<Item>[]) {
    const target = check?.type === 'pending' ? check : undefined;
    const pool = check?.type === 'placement' ? check : undefined;
    const probe = this.getDoorProbe();
    const initialState = target ? this.state : undefined;
    const pools = this.doorPools ??= this.worlds.map(world => {
      const keys = new Map<Item, Set<number>>();
      for (const area of Object.values(world.areas)) {
        const lock = area.doorLock;
        if (!lock)
          continue;
        let doors = keys.get(lock.key);
        if (!doors)
          keys.set(lock.key, doors = new Set());
        doors.add(lock.id);
      }
      return keys;
    });
    if (pool && !pools[pool.world].has(pool.key))
      return true;
    const chosen = this.worlds.map((_, w) => new Set(initialState?.ws[w].openDoors));
    const beforeDoors = !check && pools.some(keys => keys.size) ? probe.run(null, {
      ...opts, recursive: true, canOpenDoor: () => false,
    }) : undefined;
    const fresh = () => beforeDoors ? copyDoorStart(beforeDoors) : null;
    const alternatives = new Map<string, number[]>();
    const possibleChoices = (world: number, key: Item, selected: number[]) => {
      const signature = [world, key.id, ...selected].join(',');
      const cached = alternatives.get(signature);
      if (cached)
        return cached;

      const result = probe.run(fresh(), {
        ...opts, recursive: true,
        canOpenDoor: (w, k, id) => w !== world || k !== key || chosen[world].has(id),
      });
      const choices = [...(result.ws[world].pendingDoors.get(key)?.keys() ?? [])];
      alternatives.set(signature, choices);
      return choices;
    };

    const verified = new Set<string>();
    const verifiedStates = new Set<string>();
    let remainingReplays = 128 * this.worlds.length;
    const verify = (parent?: PathfinderState): boolean => {
      const signature = chosen.map(ids => [...ids].sort().join(',')).join('|');
      if (verified.has(signature))
        return true;
      if (--remainingReplays < 0 || !verifyState(parent))
        return false;
      verified.add(signature);
      return true;
    };

    let recursiveBase: PathfinderState | undefined;
    const verifyState = (parent?: PathfinderState): boolean => {
      const initial = parent ? undefined : initialState;
      const replay: PathfinderOptions = {
        ...opts, trace: undefined, recursive: true, stopAtGoal: false, stopAfterOpening: target, assumedItems: initialState?.previousAssumedItems ?? opts.assumedItems,
        canOpenDoor: (world, key, id, count) => (pool !== undefined && (world !== pool.world || key !== pool.key)) ||
          chosen[world].has(id) || count >= pools[world].get(key)!.size,
      };
      if (initial && !opts.recursive) {
        recursiveBase = probe.run(null, replay);
        if (recursiveBase.stopped)
          return true;
      }
      if (parent && target) {
        const base = parent === initialState && recursiveBase ? recursiveBase : parent;
        return probe.resumeDoorChoice(base, replay, state => inspect(state, false));
      }
      return inspect(initial ?? probe.run(fresh(), replay), !!initial);
    };

    const inspect = (state: PathfinderState, initial: boolean): boolean => {
      if (pool && !state.ws[pool.world].pendingDoors.has(pool.key))
        return true;
      if (target && target.doors.every(id => state.ws[target.world].openDoors.has(id)))
        return true;
      if (!initial && this.doorProgressionComplete(state))
        return true;

      const resolved = state.ws.map((ws, w) => [...new Set([...ws.openDoors, ...chosen[w]])].sort().join(',')).join('|');
      if (verifiedStates.has(resolved))
        return true;

      const forced: [number, number][] = [];
      const dependent: [number, number][] = [];
      let branch: [number, number][] | undefined;
      for (const [world, ws] of state.ws.entries()) {
        for (const [key, pending] of ws.pendingDoors) {
          if (initial && target && (world !== target.world || key !== target.key))
            continue;
          const doors = pools[world].get(key)!;
          const selected = [...doors].filter(id => chosen[world].has(id));
          if ((ws.items.get(key) ?? 0) <= selected.length)
            continue;
          const choices = [...pending.keys()];
          if (!check && possibleChoices(world, key, selected).some(id => !pending.has(id))) {
            for (const id of choices)
              dependent.push([world, id]);
          } else if (choices.length === 1) {
            forced.push([world, choices[0]]);
          } else if (!branch || choices.length < branch.length) {
            branch = choices.map(id => [world, id]);
          }
        }
      }
      if (forced.length) {
        for (const [world, id] of forced)
          chosen[world].add(id);
        const safe = verify(state);
        for (const [world, id] of forced)
          chosen[world].delete(id);
        if (!safe)
          return false;
      } else if (branch || dependent.length) {
        for (const [world, id] of branch ?? dependent) {
          chosen[world].add(id);
          const safe = verify(state);
          chosen[world].delete(id);
          if (!safe)
            return false;
        }
      } else {
        if (blocked && initialState && !initial)
          this.recordBlockedPools(initialState, state, blocked);
        return false;
      }
      verifiedStates.add(resolved);
      return true;
    };
    return verify();
  }

  private openDoors() {
    while (!this.state.stopped) {
      if (this.openAvailableDoors(false))
        continue;
      if (this.opts.canOpenDoor || this.opts.deferDoorChoices || !this.opts.items || !this.openAvailableDoors(true))
        break;
    }
  }

  private spendAvailableKeys(reverse: boolean) {
    const spent = this.state.ws.map(ws => new Map(ws.spentKeys));
    return this.getDoorProbe().resumeDoorChoice(this.state, {
      ...this.opts, stopAtGoal: false,
      canOpenDoor: (world, key, id, count) => {
        const used = spent[world].get(key) ?? 0;
        if (used >= count)
          return false;
        spent[world].set(key, used + 1);
        return true;
      },
    }, state => ({ complete: this.doorProgressionComplete(state), opened: state.ws.map(ws => ws.openDoors) }), reverse);
  }

  private canReachGoalWithDoors() {
    const plan = !this.opts.itemUses && this.lastFailedOpening;
    return this.getDoorProbe().resumeDoorChoice(this.state, {
      ...this.opts,
      canOpenDoor: (world, key, id, count) => {
        const start = this.state.ws[world];
        if (count <= (start.spentKeys.get(key) ?? 0))
          return false;
        return !plan || plan[world].has(id) || count > this.spendableKeys(start, key, plan[world]);
      },
    }, state => state.goal);
  }

  private openAvailableDoors(tryChoices: boolean) {
    let progressed = false;
    let trial: DoorTrial | undefined;
    let reverseTrial: DoorTrial | undefined;
    let blocked: Set<Item>[] | undefined;
    for (const [worldId, ws] of this.state.ws.entries()) {
      for (const [key, pending] of ws.pendingDoors) {
        const [first] = pending.values();
        const area = this.worlds[worldId].areas[first[0].area];
        const skeleton = key.id.startsWith('OOT_') ? Items.OOT_SKELETON_KEY : Items.MM_SKELETON_KEY;
        this.opts.itemUses?.[worldId].add(key).add(area.doorLock!.ring).add(skeleton).add(Items.SHARED_SKELETON_KEY);
        const free = ws.items.has(area.doorLock!.ring) || ws.items.has(skeleton) || ws.items.has(Items.SHARED_SKELETON_KEY);
        const spent = ws.spentKeys.get(key) ?? 0;
        const count = free ? Infinity : ws.items.get(key) ?? 0;
        const canOpen = this.opts.canOpenDoor;
        let opening: typeof pending | undefined;
        if (canOpen) {
          for (const [id, exits] of pending) {
            if (canOpen(worldId, key, id, count))
              (opening ??= new Map()).set(id, exits);
          }
          if (!opening)
            continue;
        } else if (count < spent + pending.size) {
          if (!tryChoices || count <= spent || blocked?.[worldId].has(key))
            continue;
          const doors = [...pending.keys()];
          if (this.opts.recursive) {
            /* One legal spending order can disprove several guarantees. Only the
             * full branch check below can establish that a choice is safe. */
            if (!trial && this.opts.goalOnly && !this.canReachGoalWithDoors())
              return false;
            trial ??= this.spendAvailableKeys(false);
            const opened = trial.opened[worldId];
            if (!trial.complete && doors.some(id => !opened.has(id)))
              continue;
            reverseTrial ??= this.spendAvailableKeys(true);
            const reversed = reverseTrial.opened[worldId];
            if (!reverseTrial.complete && doors.some(id => !reversed.has(id)))
              continue;
          }
          if (this.opts.recursive && this.opts.goalOnly && !this.opts.itemUses)
            blocked ??= this.worlds.map(() => new Set<Item>());
          if (!this.verifyDoorChoices(this.opts, { type: 'pending', world: worldId, key, doors }, blocked))
            continue;
          opening = new Map([[doors[0], pending.get(doors[0])!]]);
        } else {
          opening = pending;
        }

        if (opening.size === pending.size) {
          ws.pendingDoors.delete(key);
        } else {
          const remaining = this.doorUndo ? new Map(pending) : pending;
          for (const id of opening.keys())
            remaining.delete(id);
          ws.pendingDoors.set(key, remaining);
        }
        if (!free)
          ws.spentKeys.set(key, spent + opening.size);
        for (const id of opening.keys()) {
          ws.openDoors.add(id);
          if (this.opts.trace) {
            const used = [area.doorLock!.ring, skeleton, Items.SHARED_SKELETON_KEY].find(i => ws.items.has(i)) ?? key;
            this.opts.trace[worldId].keys.set(id, used);
          }
        }
        const target = this.opts.stopAfterOpening;
        if (target && target.world === worldId && target.key === key && target.doors.every(id => ws.openDoors.has(id))) {
          this.state.stopped = true;
          return true;
        }
        for (const exits of opening.values())
          for (const { age, area, exit } of exits)
            this.evalExit(worldId, age, area, exit);
        if (tryChoices)
          return true;
        progressed = true;
      }
    }
    return progressed;
  }

  private evalExit(worldId: number, age: Age, area: string, exit: string, from?: WorldArea, data?: AreaData) {
    if (this.state.stopped) return;

    /* Extract the queue */
    const ws = this.state.ws[worldId];
    const as = ws.ages[age];
    const world = this.worlds[worldId];
    const a = from ?? world.areas[area];
    const expr = a.exits[exit];
    const exprResult = this.evalExpr(worldId, expr, age, area);

    /* Track dependencies */
    this.trackDependencies('exits', as.dependencies, exit, area, exprResult);

    if (exprResult.result.result) {
      const lock = a.doorLock;
      if (lock && exit !== lock.room && !ws.openDoors.has(lock.id)) {
        let pending = ws.pendingDoors.get(lock.key);
        const exits = pending?.get(lock.id) ?? [];
        if (!exits.some(e => e.age === age && e.area === area && e.exit === exit)) {
          if (!pending || this.doorUndo)
            ws.pendingDoors.set(lock.key, pending = new Map(pending));
          pending.set(lock.id, [...exits, { age, area, exit }]);
        }
        return;
      }
      const previousAreaData = as.areas.get(exit);
      const exitArea = world.areas[exit];
      const reset = a.game === 'oot' && exitArea.game === 'mm';
      const r = exprResult.result.restrictions;
      const source = data ?? as.areas.get(area)!;
      const areaData = r || reset ? cloneAreaData(source) : source;
      if (r) {
        if (r.ootTime) {
          areaData.ootTime = (areaData.ootTime & ~(r.ootTime)) >>> 0;
        }
        if (r.mmTime) {
          areaData.mmTime = (areaData.mmTime & ~(r.mmTime)) >>> 0;
        }
        if (r.mmTime2) {
          areaData.mmTime2 = (areaData.mmTime2 & ~(r.mmTime2)) >>> 0;
        }
        areaData.flagsOn = (areaData.flagsOn | r.flagsOn) >>> 0;
        areaData.flagsOff = (areaData.flagsOff | r.flagsOff) >>> 0;
      }
      /* If we come from OoT, we can song of time to get back to day 1 */
      if (reset && !exitArea.carrying) {
        areaData.mmTime = (areaData.mmTime | 1);
      }

      /* Extremely aggressive optimization, skip some areas early if we know there won't be time expansion */
      if (!(previousAreaData && coveringAreaData(previousAreaData, areaData) && exitArea.stay === null)) {
        const trace = this.opts.trace?.[worldId];
        const step = trace?.step(exit, age, source, area);
        if (step) {
          this.explainStep(worldId, age, area, expr, step);
          const key = lock && exit !== lock.room && trace!.keys.get(lock.id);
          if (key) step.items.push({ id: key.id, count: 1, kind: 'door key' });
        }
        this.exploreArea(worldId, age, exit, areaData, area, step);
      }
    }
  }

  private evalEvent(worldId: number, age: Age, area: string, event: string, rule?: Expr) {
    if (this.state.stopped) return;

    const ws = this.state.ws[worldId];
    if (ws.events.has(event)) {
      return;
    }

    const world = this.worlds[worldId];
    const as = ws.ages[age];
    const expr = rule ?? world.areas[area].events[event];
    if (!expr) {
      throw new Error(`Event ${event} not found in area ${area}`);
    }
    const result = this.evalExpr(worldId, expr, age, area);

    /* If the result is true, add the event to the state and queue up everything */
    /* Otherwise, track dependencies */
    if (result.result.result) {
      const trace = this.opts.trace?.[worldId];
      if (trace) {
        const step = trace.step(area, age, as.areas.get(area));
        step.event = event;
        this.explainStep(worldId, age, area, expr, step);
        trace.check(step);
      }
      this.addEventDelayed(worldId, event);
    } else {
      /* Track dependencies */
      this.trackDependencies('events', as.dependencies, event, area, result);
    }
  }

  private evalLocation(worldId: number, age: Age, area: string, location: string, rule?: Expr) {
    if (this.state.stopped) return;

    const ws = this.state.ws[worldId];
    if (ws.locations.has(location)) {
      return;
    }
    const as = ws.ages[age];
    let isAllowed = true;
    if (this.opts.includeForbiddenReachable) {
      if (ws.restrictedLocations && !ws.restrictedLocations.has(location)) {
        isAllowed = false;
      } else if (ws.forbiddenLocations && ws.forbiddenLocations.has(location)) {
        isAllowed = false;
      }
    }


    /* Evaluate the location */
    const expr = rule ?? this.worlds[worldId].areas[area].locations[location];
    const result = this.evalExpr(worldId, expr, age, area);

    /* If the result is true, add the location to the state and queue up everything */
    /* Otherwise, track dependencies */
    if (result.result.result) {
      if (isAllowed) {
        const trace = this.opts.trace?.[worldId];
        if (trace) {
          const step = trace.step(area, age, as.areas.get(area));
          step.location = location;
          this.explainStep(worldId, age, area, expr, step);
          trace.check(step);
        }
        this.addLocationDelayed(worldId, location);
      } else {
        if (!this.doorUndo)
          ws.forbiddenReachableLocations.add(location);
        if (this.opts.includeForbiddenReachable instanceof Set)
          this.opts.includeForbiddenReachable.add(this.globalLocation(worldId, location));
      }
    } else {
      /* Track dependencies */
      this.trackDependencies('locations', as.dependencies, location, area, result);
    }
  }

  private evalGossip(worldId: number, age: Age, area: string, gossip: string) {
    if (this.state.gossips[worldId].has(gossip)) {
      return;
    }

    /* Extract the queue */
    const ws = this.state.ws[worldId];
    const as = ws.ages[age];
    const worldArea = this.worlds[worldId].areas[area];

    /* Evaluate the gossip */
    const expr = worldArea.gossip[gossip];
    const result = this.evalExpr(worldId, expr, age, area);

    /* If any of the results are true, add the gossip to the state and queue up everything */
    /* Otherwise, track dependencies */
    if (result.result.result) {
      this.state.gossips[worldId].add(gossip);
    } else {
      /* Track dependencies */
      this.trackDependencies('gossips', as.dependencies, gossip, area, result);
    }
  }

  private isGanonMajoraReached() {
    for (let worldId = 0; worldId < this.worlds.length; ++worldId) {
      if (this.opts.singleWorld !== undefined && this.opts.singleWorld !== worldId) {
        continue;
      }
      const ws = this.state.ws[worldId];
      if (this.settings.games !== 'mm' && !ws.events.has('OOT_GANON_PRE_BOSS')) return false;
      if (this.settings.games !== 'oot' && !ws.events.has('MM_MAJORA_PRE_BOSS')) return false;
    }

    return true;
  }

  private isGoalReached() {
    const { settings } = this;

    for (let worldId = 0; worldId < this.worlds.length; ++worldId) {
      if (this.opts.singleWorld !== undefined && this.opts.singleWorld !== worldId) {
        continue;
      }
      const ws = this.state.ws[worldId];
      if (!worldGoalReached(settings, ws.items, ws.events)) {
        return false;
      }
    }

    return true;
  }

  private updateGoalFlags() {
    if (this.settings.goal === 'triforce3') {
      this.state.ganonMajora = this.isGanonMajoraReached();
    }
    if (this.isGoalReached()) {
      this.state.goal = true;
      if (this.opts.stopAtGoal) {
        this.state.stopped = true;
      }
    }
  }

  private pathfind() {
    const worldsUncollectedLocations = this.state.ws.map(ws => [...ws.uncollectedLocations]);
    const worldForbiddenReachableLocations = this.state.ws.map(ws => [...ws.forbiddenReachableLocations]);

    /* Reset new locations */
    this.state.newLocations.clear();

    /* Reset new events */
    const newEvents = this.state.ws.map(x => x.newEvents);
    for (const ws of this.state.ws) {
      ws.newEvents = new Set();
    }

    for (let i = 0; i < newEvents.length; ++i) {
      const events = newEvents[i];
      for (const event of events) {
        this.addEvent(i, event);
      }
    }

    /* Collect previous stuff */
    for (let i = 0; i < this.state.ws.length; ++i) {
      const uncollected = worldsUncollectedLocations[i];
      const frl = worldForbiddenReachableLocations[i];
      const ws = this.state.ws[i];

      for (const loc of uncollected) {
        this.collectLocation(i, loc);
      }

      for (const loc of frl) {
        let isAllowed = true;
        if (ws.restrictedLocations && !ws.restrictedLocations.has(loc)) {
          isAllowed = false;
        } else if (ws.forbiddenLocations && ws.forbiddenLocations.has(loc)) {
          isAllowed = false;
        }
        if (isAllowed) {
          this.addLocation(i, loc);
          ws.forbiddenReachableLocations.delete(loc);
        }
      }
    }

    /* Assumed items */
    if (this.opts.assumedItems) {
      for (const [playerItem, amount] of this.opts.assumedItems.entries()) {
        const amountPrev = this.state.previousAssumedItems.get(playerItem) || 0;

        if (amount > amountPrev) {
          const wss = playerItem.player === 'all' ? this.state.ws : [this.state.ws[playerItem.player]];
          for (const ws of wss) {
            const delta = amount - amountPrev;

            countMapAdd(ws.items, playerItem.item, delta);
            countMapAdd(ws.renewables, playerItem.item, delta);
            countMapAdd(ws.licenses, playerItem.item, delta);
            this.state.previousAssumedItems.set(playerItem, amount);
          }

          if (playerItem.player === 'all') {
            for (let i = 0; i < this.worlds.length; ++i)
              this.requeueItem(i, playerItem.item);
          } else {
            this.requeueItem(playerItem.player, playerItem.item);
          }
        }
      }
    }

    /* Handle initial state */
    if (!this.state.started) {
      this.state.started = true;
      const initAreaData = defaultAreaData();
      initAreaData.mmTime = 1;

      this.updateGoalFlags();

      for (let worldId = 0; worldId < this.worlds.length; ++worldId) {
        if (this.opts.singleWorld !== undefined && this.opts.singleWorld !== worldId) {
          continue;
        }
        this.exploreArea(worldId, AGE_CHILD, 'OOT SPAWN', initAreaData, 'OOT SPAWN');
        this.exploreArea(worldId, AGE_ADULT, 'OOT SPAWN', initAreaData, 'OOT SPAWN');
      }
    }
    this.openDoors();
  }
}
