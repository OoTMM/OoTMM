import type { Settings } from '@ootmm/core';
import type { ItemPlacement, Location } from '../types';
import type { World } from '../world';
import type { Expr, AreaData, ExprDependencies, ExprResult, ExprEvalCache } from '../expr';
import type { Age } from '../age';
import type { Item, ItemsCount, PlayerItems } from '../items';

import { countMapAdd } from '@ootmm/core';
import { ItemHelpers, Items } from '../items';
import { exprEnemy, exprAnd, exprOr, MM_TIME_SLICES, OOT_TIME, OOT_TIME_ALL } from '../expr';
import { AGE_ADULT, AGE_CHILD, AGES } from '../age';
import { isLocationLicenseGranting, isLocationRenewable, locationData, makeLocation } from '../locations';
import { ANALYSIS_EVENTS } from '../analysis';

const EVENT_TIME_TRAVEL = 'OOT_TIME_TRAVEL_AT_WILL';

const MASKS_BITS_SET = [
  0x00000001, 0x00000003, 0x00000007, 0x0000000f,
  0x0000001f, 0x0000003f, 0x0000007f, 0x000000ff,
  0x000001ff, 0x000003ff, 0x000007ff, 0x00000fff,
  0x00001fff, 0x00003fff, 0x00007fff, 0x0000ffff,
  0x0001ffff, 0x0003ffff, 0x0007ffff, 0x000fffff,
  0x001fffff, 0x003fffff, 0x007fffff, 0x00ffffff,
  0x01ffffff, 0x03ffffff, 0x07ffffff, 0x0fffffff,
  0x1fffffff, 0x3fffffff, 0x7fffffff, 0xffffffff,
];

const MASK_MM_TIME = MM_TIME_SLICES.length > 32 ? 0xffffffff : MASKS_BITS_SET[MM_TIME_SLICES.length - 1];
const MASK_MM_TIME2 = MM_TIME_SLICES.length > 32 ? MASKS_BITS_SET[MM_TIME_SLICES.length - 33] : 0;

type ExprResultWithDeps = {
  result: ExprResult;
  deps: ExprDependencies;
};

type PathfinderDependencyList = {
  locations: Set<string>;
  events: Set<string>;
  gossips: Set<string>;
  exits: Set<string>;
};

type PathfinderDependencySet<T> = Map<T, Map<string, PathfinderDependencyList>>;

type PathfinderDependencies = {
  items: PathfinderDependencySet<Item>;
  events: PathfinderDependencySet<string>;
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

const emptyDepList = (): PathfinderDependencyList => ({
  locations: new Set(),
  events: new Set(),
  gossips: new Set(),
  exits: new Set(),
});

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
  deferDoorChoices?: boolean;
  canOpenDoor?: (world: number, key: Item, id: number, count: number) => boolean;
  ignoreEnemyCombat?: boolean;
  assumedItems?: PlayerItems;
  items?: ItemPlacement;
  recursive?: boolean;
  stopAtGoal?: boolean;
  restrictedLocations?: Set<Location>;
  forbiddenLocations?: Set<Location>;
  includeForbiddenReachable?: boolean;
  gossips?: boolean;
  singleWorld?: number;
};

type AreaVisit = { worldId: number; age: Age; area: string; data: AreaData; from: string };

export class Pathfinder {
  private readonly pendingAreas: AreaVisit[] = [];
  private opts!: PathfinderOptions;
  private state!: PathfinderState;
  private readonly evalCaches: [ExprEvalCache, ExprEvalCache][] = [];
  private doorPools?: Map<Item, Set<number>>[];
  private readonly globalLocations: Map<string, Location>[] = [];

  constructor(
    private readonly worlds: World[],
    private readonly settings: Settings,
    private readonly startingItems: PlayerItems,
  ) {
    const cache = (): ExprEvalCache => ({ run: 0, successes: [] });
    for (const _ of worlds) {
      this.evalCaches.push([cache(), cache()]);
      this.globalLocations.push(new Map());
    }
  }

  private globalLocation(worldId: number, location: string): Location {
    const cache = this.globalLocations[worldId];
    let value = cache.get(location);
    if (value === undefined) {
      value = makeLocation(location, worldId);
      cache.set(location, value);
    }
    return value;
  }

  run(state: PathfinderState | null, opts?: PathfinderOptions) {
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
  private exploreArea(worldId: number, age: Age, area: string, sourceAreaData: AreaData, fromArea: string) {
    this.pendingAreas.push({ worldId, age, area, data: sourceAreaData, from: fromArea });
    if (this.pendingAreas.length > 1)
      return;
    try {
      for (const next of this.pendingAreas) {
        if (this.state.stopped)
          break;
        this.visitArea(next.worldId, next.age, next.area, next.data, next.from);
      }
    } finally {
      this.pendingAreas.length = 0;
    }
  }

  private visitArea(worldId: number, age: Age, area: string, sourceAreaData: AreaData, fromArea: string) {
    /* Compute the previous area data and compare it to the old one */
    const world = this.worlds[worldId];
    const ws = this.state.ws[worldId];
    const as = ws.ages[age];
    const previousAreaData = as.areas.get(area);
    const newAreaData = previousAreaData ? mergeAreaData(previousAreaData, sourceAreaData) : sourceAreaData;
    const worldArea = world.areas[area];

    if (worldArea.game === 'oot') {
      switch (worldArea.time) {
      case 'day':
        newAreaData.ootTime |= OOT_TIME.DAY;
        break;
      case 'night':
        newAreaData.ootTime |= OOT_TIME.NIGHT;
        break;
      case 'flow':
        newAreaData.ootTime |= OOT_TIME_ALL;
        break;
      }
    } else {
      /* MM: Expand the time range */
      if (newAreaData.mmTime === 0 && newAreaData.mmTime2 === 0) {
        return;
      }

      if (worldArea.stay === null) {
        let mmTime;
        let mmTime2;
        if (newAreaData.mmTime) {
          mmTime = newAreaData.mmTime;
          mmTime = (mmTime | (mmTime << 1));
          mmTime = (mmTime | (mmTime << 2));
          mmTime = (mmTime | (mmTime << 4));
          mmTime = (mmTime | (mmTime << 8));
          mmTime = (mmTime | (mmTime << 16));
          mmTime2 = 0xffffffff;
        } else {
          mmTime2 = newAreaData.mmTime2;
          mmTime2 = (mmTime2 | (mmTime2 << 1));
          mmTime2 = (mmTime2 | (mmTime2 << 2));
          mmTime2 = (mmTime2 | (mmTime2 << 4));
          mmTime2 = (mmTime2 | (mmTime2 << 8));
          mmTime2 = (mmTime2 | (mmTime2 << 16));
          mmTime = 0;
        }

        mmTime = (mmTime & MASK_MM_TIME) >>> 0;
        mmTime2 = (mmTime2 & MASK_MM_TIME2) >>> 0;

        newAreaData.mmTime = mmTime;
        newAreaData.mmTime2 = mmTime2;
      } else {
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

    /* Age swap */
    if (ws.events.has(EVENT_TIME_TRAVEL) && worldArea.game === 'oot' && worldArea.ageChange && area !== fromArea) {
      const otherAge = age === AGE_CHILD ? AGE_ADULT : AGE_CHILD;
      this.exploreArea(worldId, otherAge, area, cloneAreaData(newAreaData), area);
    }

    if (ws.items.has(Items.MM_MASK_ADULT) && this.settings.crossAge && worldArea.game === 'mm' && area !== fromArea) {
      const otherAge = age === AGE_CHILD ? AGE_ADULT : AGE_CHILD;
      this.exploreArea(worldId, otherAge, area, cloneAreaData(newAreaData), area);
    }

    if (previousAreaData && coveringAreaData(previousAreaData, newAreaData)) {
      return;
    }
    as.areas.set(area, newAreaData);

    /* Eval locations */
    for (const l of Object.keys(worldArea.locations)) {
      if (ws.restrictedLocations && !this.opts.includeForbiddenReachable && !ws.restrictedLocations.has(l)) {
        continue;
      }
      if (ws.forbiddenLocations && !this.opts.includeForbiddenReachable && ws.forbiddenLocations.has(l)) {
        continue;
      }
      this.evalLocation(worldId, age, area, l);
    }

    /* Eval events */
    for (const e of Object.keys(worldArea.events)) {
      this.evalEvent(worldId, age, area, e);
    }

    /* Eval exits */
    for (const e of Object.keys(worldArea.exits)) {
      this.evalExit(worldId, age, area, e);
    }

    /* Eval gossips */
    if (this.opts.gossips) {
      for (const g of Object.keys(worldArea.gossip)) {
        this.evalGossip(worldId, age, area, g);
      }
    }
  }

  private evalExpr(worldId: number, expr: Expr, age: Age, area: string, ignoredEnemies?: ReadonlySet<string>) {
    const world = this.worlds[worldId];
    const ws = this.state.ws[worldId];
    const as = ws.ages[age];
    const areaData = as.areas.get(area)!;
    const state = { settings: this.settings, world, areaData, items: ws.items, renewables: ws.renewables, licenses: ws.licenses, age, events: ws.events, evalCache: ignoredEnemies ? undefined : this.evalCaches[worldId][age], ignoreEnemyCombat: ignoredEnemies ?? this.opts.ignoreEnemyCombat };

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

  private dependenciesLookup<T>(set: PathfinderDependencySet<T>, dependency: T, areaFrom: string) {
    let data1 = set.get(dependency);
    if (!data1) {
      data1 = new Map();
      set.set(dependency, data1);
    }

    let data2 = data1.get(areaFrom);
    if (!data2) {
      data2 = emptyDepList();
      data1.set(areaFrom, data2);
    }

    return data2;
  }

  private addDependencies<T>(type: 'exits' | 'locations' | 'events' | 'gossips', set: PathfinderDependencySet<T>, id: string, area: string, dependents: T[]) {
    for (const dep of dependents) {
      const data = this.dependenciesLookup(set, dep, area);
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

    this.addDependencies(type, deps.items, id, area, result.deps.items);
    this.addDependencies(type, deps.events, id, area, result.deps.events);
  }

  private requeueItem(worldId: number, item: Item) {
    const ws = this.state.ws[worldId];
    for (const age of AGES) {
      const as = ws.ages[age];
      const deps = as.dependencies.items.get(item);
      if (deps) {
        as.dependencies.items.delete(item);
        for (const [area, d] of deps) {
          d.exits.forEach(x => this.evalExit(worldId, age, area, x));
          d.events.forEach(x => this.evalEvent(worldId, age, area, x));
          d.locations.forEach(x => this.evalLocation(worldId, age, area, x));
          if (this.opts.gossips) {
            d.gossips.forEach(x => this.evalGossip(worldId, age, area, x));
          }
        }
      }
    }

    /* If the item is MM adult mask & cross-age is enabled, re-explore every area */
    if (item === Items.MM_MASK_ADULT && this.settings.crossAge) {
      const world = this.worlds[worldId];
      for (const [area, areaData] of ws.ages[AGE_CHILD].areas) {
        const a = world.areas[area];
        if (a.game === 'mm')
          this.exploreArea(worldId, AGE_ADULT, area, cloneAreaData(areaData), area);
      }
      for (const [area, areaData] of ws.ages[AGE_ADULT].areas) {
        const a = world.areas[area];
        if (a.game === 'mm')
          this.exploreArea(worldId, AGE_CHILD, area, cloneAreaData(areaData), area);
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

  private collectLocation(worldId: number, loc: string) {
    const ws = this.state.ws[worldId];
    if (ws.collectedLocations.has(loc)) {
      return;
    }
    const world = this.worlds[worldId];
    const globalLoc = this.globalLocation(worldId, loc);
    const playerItem = this.opts.items?.get(globalLoc);
    if (playerItem) {
      const otherWss = playerItem.player === 'all' ? this.state.ws : [this.state.ws[playerItem.player]];
      ws.uncollectedLocations.delete(loc);
      ws.collectedLocations.add(loc);
      for (const otherWs of otherWss) {
        countMapAdd(otherWs.items, playerItem.item);
      }
      if (isLocationRenewable(globalLoc)) {
        for (const otherWs of otherWss) {
          countMapAdd(otherWs.renewables, playerItem.item);
        }
      }
      if (isLocationLicenseGranting(world, globalLoc)) {
        for (const otherWs of otherWss) {
          countMapAdd(otherWs.licenses, playerItem.item);
        }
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
    } else {
      ws.uncollectedLocations.add(loc);
    }
  }

  private addLocation(worldId: number, loc: string) {
    const ws = this.state.ws[worldId];
    const globalLoc = this.globalLocation(worldId, loc);
    this.state.locations.add(globalLoc);
    ws.locations.add(loc);
    this.collectLocation(worldId, loc);
  }

  private addEvent(worldId: number, event: string) {
    const world = this.worlds[worldId];
    const ws = this.state.ws[worldId];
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
          d.exits.forEach(x => this.evalExit(worldId, evAge, area, x));
          d.events.forEach(x => this.evalEvent(worldId, evAge, area, x));
          d.locations.forEach(x => this.evalLocation(worldId, evAge, area, x));
          if (this.opts.gossips) {
            d.gossips.forEach(x => this.evalGossip(worldId, evAge, area, x));
          }
        }
      }
    }

    /* If it's time travel at will, we need to re-explore everything */
    if (event === EVENT_TIME_TRAVEL) {
      for (const [area, areaData] of ws.ages[AGE_CHILD].areas) {
        const a = world.areas[area];
        if (a.game === 'oot' && a.ageChange)
          this.exploreArea(worldId, AGE_ADULT, area, cloneAreaData(areaData), area);
      }
      for (const [area, areaData] of ws.ages[AGE_ADULT].areas) {
        const a = world.areas[area];
        if (a.game === 'oot' && a.ageChange)
          this.exploreArea(worldId, AGE_CHILD, area, cloneAreaData(areaData), area);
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

  private verifyDoorChoices(opts: PathfinderOptions, check?: DoorCheck) {
    const target = check?.type === 'pending' ? check : undefined;
    const pool = check?.type === 'placement' ? check : undefined;
    const probe = new Pathfinder(this.worlds, this.settings, this.startingItems);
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
    const locations = this.worlds.reduce((sum, world) => sum + world.locations.size, 0);
    const complete = (state: PathfinderState) => state.goal &&
      (this.settings.goal !== 'triforce3' || state.ganonMajora) &&
      (this.settings.logic !== 'allLocations' || state.locations.size === locations);

    const chosen = this.worlds.map((_, w) => new Set(initialState?.ws[w].openDoors));
    const alternatives = new Map<string, number[]>();
    const possibleChoices = (world: number, key: Item, selected: number[]) => {
      const signature = [world, key.id, ...selected].join(',');
      const cached = alternatives.get(signature);
      if (cached)
        return cached;

      const result = probe.run(null, {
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
    const verify = (initial?: PathfinderState): boolean => {
      const signature = chosen.map(ids => [...ids].sort().join(',')).join('|');
      if (verified.has(signature))
        return true;
      if (--remainingReplays < 0 || !verifyState(initial))
        return false;
      verified.add(signature);
      return true;
    };

    const verifyState = (initial?: PathfinderState): boolean => {
      const state = initial ?? probe.run(null, {
        ...opts, recursive: true, stopAtGoal: false, assumedItems: initialState?.previousAssumedItems ?? opts.assumedItems,
        canOpenDoor: (world, key, id, count) => (pool !== undefined && (world !== pool.world || key !== pool.key)) ||
          chosen[world].has(id) || count >= pools[world].get(key)!.size,
      });
      if (pool && !state.ws[pool.world].pendingDoors.has(pool.key))
        return true;
      if (target && target.doors.every(id => state.ws[target.world].openDoors.has(id)))
        return true;
      if (!initial && complete(state))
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
        const safe = verify();
        for (const [world, id] of forced)
          chosen[world].delete(id);
        if (!safe)
          return false;
      } else if (branch || dependent.length) {
        for (const [world, id] of branch ?? dependent) {
          chosen[world].add(id);
          const safe = verify();
          chosen[world].delete(id);
          if (!safe)
            return false;
        }
      } else {
        return false;
      }
      verifiedStates.add(resolved);
      return true;
    };
    return verify(initialState);
  }

  private openDoors() {
    while (!this.state.stopped) {
      if (this.openAvailableDoors(false))
        continue;
      if (this.opts.canOpenDoor || this.opts.deferDoorChoices || !this.opts.items || !this.openAvailableDoors(true))
        break;
    }
  }

  private openAvailableDoors(tryChoices: boolean) {
    let progressed = false;
    for (const [worldId, ws] of this.state.ws.entries()) {
      for (const [key, pending] of ws.pendingDoors) {
        const [first] = pending.values();
        const area = this.worlds[worldId].areas[first[0].area];
        const skeleton = area.game === 'oot' ? Items.OOT_SKELETON_KEY : Items.MM_SKELETON_KEY;
        const free = ws.items.has(area.doorLock!.ring) || ws.items.has(skeleton) || ws.items.has(Items.SHARED_SKELETON_KEY);
        const spent = ws.spentKeys.get(key) ?? 0;
        const count = free ? Infinity : ws.items.get(key) ?? 0;
        const canOpen = this.opts.canOpenDoor;
        let opening = pending;
        if (canOpen) {
          opening = new Map([...pending].filter(([id]) => canOpen(worldId, key, id, count)));
        } else if (count < spent + pending.size) {
          if (!tryChoices || count <= spent)
            continue;
          const doors = [...pending.keys()];
          if (!this.verifyDoorChoices(this.opts, { type: 'pending', world: worldId, key, doors }))
            continue;
          opening = new Map([[doors[0], pending.get(doors[0])!]]);
        }
        if (!opening.size)
          continue;

        if (opening.size === pending.size) {
          ws.pendingDoors.delete(key);
        } else {
          for (const id of opening.keys())
            pending.delete(id);
        }
        if (!free)
          ws.spentKeys.set(key, spent + opening.size);
        for (const id of opening.keys())
          ws.openDoors.add(id);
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

  private evalExit(worldId: number, age: Age, area: string, exit: string) {
    if (this.state.stopped) return;

    /* Extract the queue */
    const ws = this.state.ws[worldId];
    const as = ws.ages[age];
    const world = this.worlds[worldId];
    const a = world.areas[area];
    const expr = a.exits[exit];
    const exprResult = this.evalExpr(worldId, expr, age, area);

    /* Track dependencies */
    this.trackDependencies('exits', as.dependencies, exit, area, exprResult);

    if (exprResult.result.result) {
      const lock = a.doorLock;
      if (lock && exit !== lock.room && !ws.openDoors.has(lock.id)) {
        let pending = ws.pendingDoors.get(lock.key);
        if (!pending)
          ws.pendingDoors.set(lock.key, pending = new Map());
        let exits = pending.get(lock.id);
        if (!exits)
          pending.set(lock.id, exits = []);
        if (!exits.some(e => e.age === age && e.area === area && e.exit === exit))
          exits.push({ age, area, exit });
        return;
      }
      const areaData = cloneAreaData(as.areas.get(area)!);
      const r = exprResult.result.restrictions;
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
      const previousAreaData = as.areas.get(exit);
      const exitArea = this.worlds[worldId].areas[exit];

      /* If we come from OoT, we can song of time to get back to day 1 */
      if (a.game === 'oot' && exitArea.game === 'mm') {
        areaData.mmTime = (areaData.mmTime | 1);
      }

      /* Extremely aggressive optimization, skip some areas early if we know there won't be time expansion */
      if (!(previousAreaData && coveringAreaData(previousAreaData, areaData) && exitArea.stay === null)) {
        this.exploreArea(worldId, age, exit, areaData, area);
      }
    }
  }

  private evalEvent(worldId: number, age: Age, area: string, event: string) {
    if (this.state.stopped) return;

    const ws = this.state.ws[worldId];
    if (ws.events.has(event)) {
      return;
    }

    const world = this.worlds[worldId];
    const as = ws.ages[age];
    const worldArea = world.areas[area];

    /* Evaluate the event */
    const expr = worldArea.events[event];
    if (!expr) {
      throw new Error(`Event ${event} not found in area ${area}`);
    }
    const result = this.evalExpr(worldId, expr, age, area);

    /* If the result is true, add the event to the state and queue up everything */
    /* Otherwise, track dependencies */
    if (result.result.result) {
      this.addEventDelayed(worldId, event);
    } else {
      /* Track dependencies */
      this.trackDependencies('events', as.dependencies, event, area, result);
    }
  }

  private evalLocation(worldId: number, age: Age, area: string, location: string) {
    if (this.state.stopped) return;

    const ws = this.state.ws[worldId];
    if (ws.locations.has(location)) {
      return;
    }
    const as = ws.ages[age];
    const worldArea = this.worlds[worldId].areas[area];

    let isAllowed = true;
    if (this.opts.includeForbiddenReachable) {
      if (ws.restrictedLocations && !ws.restrictedLocations.has(location)) {
        isAllowed = false;
      } else if (ws.forbiddenLocations && ws.forbiddenLocations.has(location)) {
        isAllowed = false;
      }
    }


    /* Evaluate the location */
    const expr = worldArea.locations[location];
    const result = this.evalExpr(worldId, expr, age, area);

    /* If the result is true, add the location to the state and queue up everything */
    /* Otherwise, track dependencies */
    if (result.result.result) {
      if (isAllowed) {
        this.addLocationDelayed(worldId, location);
      } else {
        ws.forbiddenReachableLocations.add(location);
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
      const ganon = ws.events.has('OOT_GANON');
      const majora = ws.events.has('MM_MAJORA');
      let worldGoal = false;

      switch (settings.goal) {
      case 'any': worldGoal = ganon || majora; break;
      case 'ganon': worldGoal = ganon; break;
      case 'majora': worldGoal = majora; break;
      case 'both': worldGoal = ganon && majora; break;
      case 'triforce': worldGoal = (((ws.items.get(Items.SHARED_TRIFORCE) || 0) >= settings.triforceGoal)); break;
      case 'triforce3': worldGoal = ((ws.items.has(Items.SHARED_TRIFORCE_POWER) && ws.items.has(Items.SHARED_TRIFORCE_COURAGE) && ws.items.has(Items.SHARED_TRIFORCE_WISDOM))); break;
      }

      if (!worldGoal) {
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
        this.exploreArea(worldId, AGE_CHILD, 'OOT SPAWN', cloneAreaData(initAreaData), 'OOT SPAWN');
        this.exploreArea(worldId, AGE_ADULT, 'OOT SPAWN', cloneAreaData(initAreaData), 'OOT SPAWN');
      }
    }
    this.openDoors();
  }
}
