import { exprTransform } from '../world/optimizer';
import { buildTransport } from '../world/transport';
import { homeKeyPlan, homeKeys } from '../world/home-keys';
import { Items, makePlayerItem } from '../items';
import type { Settings, Region } from '@ootmm/core';
import type { Location } from '../types';
import type { World, WorldArea } from '../world';
import type { PlayerItem, PlayerItems, ItemProperties } from '../items';
import type { Expr } from '../expr';

import { ENTRANCES } from '@ootmm/data';
import { Monitor, Random, chestGameUsesDungeonKeys, randomInt, sample } from '@ootmm/core';
import { exprAnd, exprEvent, exprOr, exprTrue } from '../expr';
import { BOSS_INDEX_BY_DUNGEON, cloneWorld, DUNGEONS_REGIONS } from '../world';
import { BOSS_METADATA_BY_ENTRANCE } from '../data';
import { Pathfinder } from '../pathfind';
import { DungeonPlacementError, EnemyCompatibilityError, LogicEntranceError, LogicError, PreCompletionCapacityError } from '../error';
import { makeLocation } from '../locations';
import { towerStairs, doorGroup, retryDoorLinks, isBlockedDoorLink, isBossPad, withoutBossKey, homeBossKey, type RoomExchange, applyRoomHomes, roomExchanges } from '../world/doors';
import { dungeonSpareSlots, logicPassSolverValidate } from './solve';

type EntrancePolarity = 'in' | 'out' | 'any';
type Entrance = keyof typeof ENTRANCES;

type PlaceOpts = {
  ownGame?: boolean;
  alias?: boolean;
};

type EntrancePoolDescr = {
  src: string[];
  dst: string[];
  opts: PlaceOpts;
};

type EntrancePoolSets = {
  src: Set<Entrance>;
  dst: Set<Entrance>;
};

type EntrancePool = EntrancePoolSets & {
  opts: PlaceOpts;
};

type EntrancePoolDescrs = {[k: string]: EntrancePoolDescr};
type EntrancePools = {[k: string]: EntrancePool};

type EntranceOverrides = {[k in Entrance]?: Entrance};
type PlacementResult = 'placed' | 'backtrack' | 'retryBatch';

const MAX_PLACEMENT_BATCH = 32;
const ENTRANCE_NAMES = Object.keys(ENTRANCES) as Entrance[];

const POLARITY_ANY_OVERWORLD = new Set<string>([
  'region',
  'region-extra',
  'region-shortcut',
  'region-exit',
]);

const POLARITY_IN = new Set<string>([
  'boss',
  'dungeon',
  'dungeon-minor',
  'dungeon-ganon',
  'dungeon-ganon-tower',
  'dungeon-sh',
  'dungeon-pf',
  'dungeon-btw',
  'dungeon-acoi',
  'dungeon-ss',
  'dungeon-ctr',
  'wallmaster',
  'region',
  'region-extra',
  'region-shortcut',
  'indoors',
  'indoors-pf',
  'indoors-extra',
  'indoors-special',
  'indoors-telescope',
  'grotto',
  'grave',
]);

const POLARITY_OUT = new Set<string>([
  'dungeon-exit',
  'indoors-exit',
  'region-exit',
  'grotto-exit',
  'grave-exit',
]);

export const DUNGEON_ENTRANCES: readonly Entrance[] = [
  'OOT_DEKU_TREE',
  'OOT_DODONGO_CAVERN',
  'OOT_JABU_JABU',
  'OOT_TEMPLE_FOREST',
  'OOT_TEMPLE_FIRE',
  'OOT_TEMPLE_WATER',
  'OOT_TEMPLE_SHADOW',
  'OOT_TEMPLE_SPIRIT',
  'MM_TEMPLE_WOODFALL',
  'MM_TEMPLE_SNOWHEAD',
  'MM_TEMPLE_GREAT_BAY',
  'MM_TEMPLE_STONE_TOWER_INVERTED',
  'MM_TEMPLE_STONE_TOWER',
  'MM_SPIDER_HOUSE_SWAMP',
  'MM_SPIDER_HOUSE_OCEAN',
  'OOT_BOTTOM_OF_THE_WELL',
  'OOT_ICE_CAVERN',
  'OOT_GERUDO_TRAINING_GROUNDS',
  'MM_BENEATH_THE_WELL',
  'MM_IKANA_CASTLE',
  'MM_SECRET_SHRINE',
  'MM_BENEATH_THE_WELL_BACK',
  'MM_PIRATE_FORTRESS',
  'OOT_GANON_CASTLE',
  'OOT_GANON_TOWER',
  'MM_MOON',
];

type Area = {
  incoming: Area[];
  exits: Area[];
  reachable: number;
  seen: number;
  open: number;
  required: boolean;
};

type Endpoint = { from: Area; to: Area; reverse?: Entrance | null; split: boolean };

export class EntranceConnectivity {
  private readonly areas: Record<string, Area> = {};
  private readonly endpoints: Record<string, Endpoint> = {};
  private readonly sharedLocations: Area[][] = [];
  private requiredAreas = 0;
  private readonly queue: Area[] = [];
  private pass = 0;

  constructor(world: World) {
    this.groupRooms(world);
    const locations = new Map<string, Area[]>();
    for (const [name, area] of Object.entries(world.areas)) {
      for (const exit in area.exits) {
        if (area.exits[exit].type === 'false' || this.areas[name] === this.areas[exit])
          continue;
        this.areas[exit].incoming.push(this.areas[name]);
        this.areas[name].exits.push(this.areas[exit]);
      }
      for (const loc in area.locations) {
        if (!world.locations.has(loc))
          continue;
        if (!locations.has(loc))
          locations.set(loc, []);
        locations.get(loc)!.push(this.areas[name]);
      }
    }
    for (const name of ENTRANCE_NAMES) {
      const { from, to, reverse } = ENTRANCES[name];
      this.endpoints[name] = {
        from: this.areas[from], to: this.areas[to], reverse,
        split: !!reverse && ENTRANCES[reverse].to !== from,
      };
    }
    for (const owners of locations.values()) {
      if (owners.length > 1) {
        this.sharedLocations.push(owners);
      } else if (!owners[0].required) {
        owners[0].required = true;
        this.requiredAreas++;
      }
    }
  }

  private groupRooms(world: World) {
    const stack: string[] = [];
    for (const name in world.areas) {
      if (this.areas[name])
        continue;
      const group: Area = { incoming: [], exits: [], seen: 0, open: 0, reachable: 0, required: false };
      this.areas[name] = group;
      stack.push(name);
      while (stack.length) {
        const from = stack.pop()!;
        const exits = world.areas[from].exits;
        for (const to in exits) {
          if (this.areas[to] || exits[to].type === 'false')
            continue;
          const back = world.areas[to].exits[from];
          if (back && back.type !== 'false') {
            this.areas[to] = group;
            stack.push(to);
          }
        }
      }
    }
  }

  connect(src: Entrance, dst: Entrance) {
    const from = this.endpoints[src].from;
    const to = this.endpoints[dst].to;
    to.incoming.push(from);
    from.exits.push(to);
    return () => {
      to.incoming.pop();
      from.exits.pop();
    };
  }

  canComplete(pools: Record<string, EntrancePoolSets>) {
    const active = Object.values(pools).filter(pool => pool.src.size);
    if (this.canConnect(active))
      return true;
    for (const { src, dst } of active) {
      for (const name of src) {
        const reverse = this.endpoints[name].reverse;
        if (reverse && !dst.has(reverse))
          return true;
      }
      for (const name of dst) {
        const reverse = this.endpoints[name].reverse;
        if (reverse && !src.has(reverse))
          return true;
      }
    }
    return false;
  }

  private canConnect(pools: EntrancePoolSets[]) {
    const pass = ++this.pass;
    const queue = this.queue;
    queue.length = 0;
    let missing = this.requiredAreas;
    const add = (area: Area) => {
      if (area.reachable !== pass) {
        area.reachable = pass;
        if (area.required)
          --missing;
        queue.push(area);
      }
    };
    add(this.areas['OOT SPAWN']);
    if (this.areas['MM ACCESS'])
      add(this.areas['MM ACCESS']);
    let cursor = 0;
    const flood = () => {
      while (cursor < queue.length)
        for (const exit of queue[cursor++].exits)
          add(exit);
    };
    flood();
    const connected = queue.length;
    const pending = new Set(pools);
    while (pending.size) {
      const before = queue.length;
      for (const pool of pending) {
        if (!this.hasSource(pool))
          continue;
        pending.delete(pool);
        for (const dst of pool.dst)
          add(this.endpoints[dst].to);
      }
      if (before === queue.length)
        break;
      flood();
    }
    if (missing)
      return false;
    for (const owners of this.sharedLocations)
      if (!owners.some(a => a.reachable === pass))
        return false;
    if (connected === queue.length)
      return true;
    return this.enoughDoors(connected, pools);
  }

  private hasSource(pool: EntrancePoolSets) {
    for (const src of pool.src)
      if (this.endpoints[src].from.reachable === this.pass)
        return true;
    return false;
  }

  private enoughDoors(connected: number, pools: EntrancePoolSets[]) {
    const { queue, pass } = this;
    for (let i = 0; i < queue.length; ++i) {
      queue[i].open = 0;
      if (i < connected)
        queue[i].seen = pass;
    }
    let balance = 0;
    for (const pool of pools) {
      for (const src of pool.src) {
        const { reverse, from: area, split } = this.endpoints[src];
        if (!reverse || !pool.dst.has(reverse))
          return true;
        if (split)
          balance += 2;
        if (area.seen === pass)
          balance++;
        else if (area.reachable === pass)
          area.open++;
      }
    }
    const stack: Area[] = [];
    const visit = (a: Area) => {
      if (a.reachable === pass && a.seen !== pass) {
        a.seen = pass;
        stack.push(a);
      }
    };
    for (let i = connected; i < queue.length; ++i) {
      const root = queue[i];
      if (root.seen === pass)
        continue;
      root.seen = pass;
      stack.push(root);
      let doors = 0;
      let required = false;
      while (stack.length) {
        const area = stack.pop()!;
        doors += area.open;
        required ||= area.required;
        for (const exit of area.exits)
          visit(exit);
        for (const entry of area.incoming)
          visit(entry);
      }
      if (required || doors > 2)
        balance += doors - 2;
    }
    return balance >= 0;
  }
}

type Reachability = { goal: boolean; locations: number };

export class EntranceTrial {
  private children?: Map<string, EntranceTrial>;
  private connected?: boolean;
  private reachable?: Reachability | false;

  child(pool: string, src: Entrance, dst: Entrance) {
    const key = pool + '\0' + src + '\0' + dst;
    const children = this.children ??= new Map<string, EntranceTrial>();
    let child = children.get(key);
    if (!child) {
      child = new EntranceTrial();
      children.set(key, child);
    }
    return child;
  }

  structural(check: () => boolean) {
    return this.connected ??= check();
  }

  allItems(check: () => Reachability | false) {
    if (this.reachable === undefined) {
      const result = check();
      this.reachable = result && { goal: result.goal, locations: result.locations };
    }
    return this.reachable;
  }
}

class WorldShuffler {
  private world: World;
  private worldChanged: boolean;
  private overrides: EntranceOverrides;
  private backtrackCount: number;
  private readonly allEntrances: Entrance[];
  private usedEntrancesSrc: Set<Entrance>;
  private usedEntrancesDst: Set<Entrance>;
  private sotExpr: Expr;
  private ootCycleReset?: Expr;
  private connectivity?: EntranceConnectivity;
  private readonly worlds: World[];
  private readonly pathfinder: Pathfinder;
  private readonly withReset = new Map<Expr, Expr>();
  private assumed?: { base: World; world: World; changed: string[] };

  constructor(
    private random: Random,
    private worldId: number,
    worlds: World[],
    private settings: Settings,
    startingItems: PlayerItems,
    private allItems: PlayerItems,
    private readonly needsStart: boolean,
    private readonly slots: ReadonlySet<string>,
    private readonly pool: PlayerItems,
  ) {
    this.backtrackCount = 0;
    this.world = worlds[worldId];
    this.worlds = [...worlds];
    if (worlds.length > 1)
      this.allItems = new Map([...allItems].filter(([item]) => item.player === worldId || item.player === 'all'));
    if (settings.erDoors === 'mixedDungeons') {
      this.allItems = new Map(this.allItems);
      if (chestGameUsesDungeonKeys(settings))
        this.allItems.set(makePlayerItem(Items.OOT_KEY_RING_TCG, worldId), 1);
      for (const keys of homeKeys.values()) {
        this.allItems.set(makePlayerItem(keys.key, worldId), 31);
        if (keys.boss)
          this.allItems.set(makePlayerItem(keys.boss, worldId), 1);
      }
    }
    this.pathfinder = new Pathfinder(this.worlds, settings, startingItems, { world: worldId, items: this.allItems });
    this.worldChanged = false;
    this.overrides = {};
    this.allEntrances = this.computeAllEntrances();
    this.usedEntrancesSrc = new Set();
    this.usedEntrancesDst = new Set();
    this.sotExpr = this.world.exprParsers.mm.parseRule('can_reset_time');
  }

  private entrancePolarity(entrance: Entrance): EntrancePolarity {
    const type = ENTRANCES[entrance].type;
    if (this.settings.erOverworld !== 'none' && POLARITY_ANY_OVERWORLD.has(type)) {
      return 'any';
    }
    if (POLARITY_IN.has(type)) {
      return 'in';
    }
    if (POLARITY_OUT.has(type)) {
      return 'out';
    }
    return 'any';
  }

  private entrancePolarityMatch(a: Entrance, b: Entrance) {
    if (this.settings.erNoPolarity) {
      return true;
    }
    const polA = this.entrancePolarity(a);
    const polB = this.entrancePolarity(b);
    if (polA === 'any' || polB === 'any') {
      return true;
    }
    return polA === polB;
  }

  private getExpr(original: Entrance) {
    const eData = ENTRANCES[original];
    const from = this.world.areas[eData.from];
    const expr = from.exits[eData.to];
    if (!expr) {
      throw new Error(`No expr for ${original}`);
    }
    return expr;
  }

  private ootCycleResetExpr() {
    const { oot, mm } = this.world.exprParsers;
    return this.ootCycleReset ??= exprAnd([
      mm.parseRule('has_song_time'),
      oot.parseRule('has_ocarina && ocarina_button_a && ocarina_button_right && ocarina_button_down'),
    ]);
  }

  private addOotCycleReset(area: WorldArea) {
    area.events.MM_ACCESS = this.ootCycleResetExpr();
  }

  private songOfTime(e: Expr): Expr {
    let result = this.withReset.get(e);
    if (!result) {
      result = exprAnd([e, this.sotExpr]);
      this.withReset.set(e, result);
    }
    return result;
  }

  private readonly doorGroups = new Map<Entrance, string>();

  private get groupedDoors() {
    return this.settings.erDoors === 'ownDungeon' || this.settings.erDoors === 'mixedDungeons';
  }

  private computeAllEntrances() {
    let entrances: Entrance[] = [];
    for (const name of ENTRANCE_NAMES) {
      const e = ENTRANCES[name];

      if (this.settings.games !== 'ootmm' && e.game !== this.settings.games) {
        continue;
      }

      if (e.type === 'door') {
        if (this.settings.erDoors === 'none' || !this.world.areas[e.from]?.exits[e.to] || !this.world.areas[e.to]?.exits[e.from])
          continue;
        const group = doorGroup(this.settings, name, this.world.areas[e.from]);
        if (!group)
          continue;
        this.doorGroups.set(name, group);
      }

      if (e.from !== 'NONE' && !this.world.areas.hasOwnProperty(e.from)) {
        continue;
      }

      if (e.to !== 'NONE' && !this.world.areas.hasOwnProperty(e.to)) {
        continue;
      }

      entrances.push(name);
    }

    return entrances;
  }

  private placeSingleExpr(world: World, original: Entrance, replacement: Entrance, physical = original) {
    const entranceOriginal = ENTRANCES[physical];
    const entranceReplacement = ENTRANCES[replacement];
    const areaFrom = world.areas[entranceOriginal.from];

    /* Change the world */
    let expr = this.getExpr(physical);
    if (physical !== original)
      expr = homeBossKey(expr, BOSS_METADATA_BY_ENTRANCE.get(physical)!.dungeon, BOSS_METADATA_BY_ENTRANCE.get(original)!.dungeon, this.settings);

    if (entranceReplacement.type === 'door' && /_CRAWLSPACE_PASSAGE_[AB]$/.test(replacement)) {
      const rule = entranceOriginal.game === 'mm' ? 'is_child' : 'can_crawl';
      expr = exprAnd([expr, world.exprParsers.oot.parseRule(rule)]);
    }

    const dungeon = world.roomExchanges && entranceReplacement.type === 'door'
      ? world.areas[entranceReplacement.to].dungeon : undefined;
    const mmClock = (dungeon && homeKeys.get(dungeon)?.isMm) ?? (entranceReplacement.game === 'mm');
    if (!mmClock && entranceOriginal.type === 'door' && entranceOriginal.game === 'mm' && dungeon) {
      expr = exprTransform(expr, e => e.type === 'event' && e.event === 'MM_ACCESS' ? exprTrue() : null);
    }
    if (mmClock && !entranceReplacement.flags.includes('no-sot')) {
      /* Add MM Access rule */
      let mmAccessExpr = expr;
      const existing = areaFrom.exits['MM ACCESS'];
      if (existing && existing !== expr) {
        mmAccessExpr = exprOr([expr, existing]);
      }
      areaFrom.exits['MM ACCESS'] = mmAccessExpr;

      expr = entranceReplacement.game === 'oot'
        ? exprAnd([expr, exprOr([this.sotExpr, this.ootCycleResetExpr()])])
        : this.songOfTime(expr);
    }

    const previous = areaFrom.exits[entranceReplacement.to];
    if (previous && previous !== expr) {
      expr = exprOr([expr, previous]);
    }
    areaFrom.exits[entranceReplacement.to] = expr;
  }

  private connectEntrance(world: World, original: Entrance, replacement: Entrance, physical = original) {
    this.placeSingleExpr(world, original, replacement, physical);

    if (this.settings.regionState === 'dungeonBeaten') {
      const eventClear = BOSS_METADATA_BY_ENTRANCE.get(original)?.eventClear;
      const bossDst = BOSS_METADATA_BY_ENTRANCE.get(replacement);
      if (eventClear && bossDst)
        world.areas['OOT SPAWN'].events[eventClear] = exprEvent(bossDst.event);
    }
  }

  private placeSingle(world: World, original: Entrance, replacement: Entrance, physical = original) {
    this.connectEntrance(world, original, replacement, physical);

    /* Mark the override */
    world.entranceOverrides.set(original, replacement);
    world.entranceOverridesRev.set(replacement, [ ...world.entranceOverridesRev.get(replacement) || [], original ]);

    /* Track dungeons replacing dungeons */
    if (DUNGEON_ENTRANCES.includes(original) && DUNGEON_ENTRANCES.includes(replacement)) {
      world.dungeonsEntrances.set(replacement, { type: 'replace', entrance: original });
    }

    /* Boss needs special handling */
    const bossSrc = BOSS_METADATA_BY_ENTRANCE.get(original);
    const bossDst = BOSS_METADATA_BY_ENTRANCE.get(replacement);
    if (bossSrc && bossDst) {
      /* Set the boss ID */
      const bossIndexSrc = BOSS_INDEX_BY_DUNGEON[bossSrc.dungeon];
      const bossIndexDst = BOSS_INDEX_BY_DUNGEON[bossDst.dungeon];
      world.bossIds[bossIndexDst] = bossIndexSrc;

      /* Collect areas */
      const areas = this.world.dungeonsBossAreas[bossDst.dungeon];
      for (const a of areas) {
        /* Patch dungeon and region */
        world.areas[a].dungeon = bossSrc.dungeon;
        world.areas[a].region = DUNGEONS_REGIONS[bossSrc.dungeon];
        if (world.areas[a].game === 'oot' && ENTRANCES[original].game === 'mm')
          this.addOotCycleReset(world.areas[a]);

        /* Patch locations */
        for (const loc of Object.keys(world.areas[a].locations)) {
          world.dungeons[bossDst.dungeon].delete(loc);
          world.dungeons[bossSrc.dungeon].add(loc);
          world.regions[loc] = DUNGEONS_REGIONS[bossSrc.dungeon];
        }
      }
    }
  }

  private changeWorldAssumePools(base: World, pools: EntrancePools) {
    if (this.assumed?.base !== base)
      this.assumed = { base, world: { ...base, areas: { ...base.areas } }, changed: [] };
    const { world, changed } = this.assumed;
    for (const name of changed)
      world.areas[name] = base.areas[name];
    changed.length = 0;
    if (base.areas['ASSUMED'])
      world.areas['ASSUMED'] = base.areas['ASSUMED'];
    else
      delete world.areas['ASSUMED'];
    const spawn = base.areas['OOT SPAWN'];
    world.areas['OOT SPAWN'] = { ...spawn, exits: { ...spawn.exits }, events: { ...spawn.events } };
    const assumedSets: Set<Entrance>[] = [];

    for (const pool of Object.values(pools)) {
      const cardinality = pool.src.size * pool.dst.size;
      if (cardinality > 5000 && pool.src.size > 50 && !base.roomExchanges) {
        assumedSets.push(pool.dst);
      } else {
        for (const oldName of pool.src) {
          const from = ENTRANCES[oldName].from;
          const area = base.areas[from];
          if (world.areas[from] === area) {
            changed.push(from);
            world.areas[from] = { ...area, exits: { ...area.exits } };
          }
          for (const newName of pool.dst) {
            if (this.isAssignableConstraints(oldName, newName, !!pool.opts.ownGame)) {
              this.placeSingleExpr(world, oldName, newName);
            }
          }
        }
      }
    }

    if (assumedSets.length) {
      const assumedExits: {[k: string]: Expr} = { ...base.areas['ASSUMED']?.exits };
      for (const s of assumedSets) {
        for (const e of s) {
          const ee = ENTRANCES[e];
          assumedExits[ee.to] = exprTrue();
        }
      }

      const assumedArea: WorldArea = {
        game: 'mm',
        region: 'NONE',
        exits: assumedExits,
        events: {},
        locations: {},
        gossip: {},
        dungeon: null,
        boss: false,
        stay: null,
        ageChange: false,
        time: 'still',
      };

      world.areas['ASSUMED'] = assumedArea;
      world.areas['OOT SPAWN'].exits['ASSUMED'] = exprTrue();
    }

    if (this.settings.regionState === 'dungeonBeaten') {
      const bossPool = pools.BOSS;
      if (bossPool) {
        for (const oldName of bossPool.src) {
          /* Assume we can get the event */
          const meta = BOSS_METADATA_BY_ENTRANCE.get(oldName)!;
          const eventClear = meta.eventClear;
          if (eventClear) {
            world.areas['OOT SPAWN'].events[eventClear] = exprEvent(meta.event);
          }
        }
      }
    }
    return world;
  }

  private changedWorld(overrides: EntranceOverrides, pools?: EntrancePools, exchanges?: RoomExchange[]): World {
    const newWorld = cloneWorld(this.world);
    const sources = new Map<Entrance, Entrance>();
    if (exchanges) {
      applyRoomHomes(newWorld, this.world, exchanges);
      overrides = { ...overrides };
      for (const [room, home] of exchanges) {
        if (this.world.areas[room.names[0]]?.game === 'oot' && this.world.areas[home.area].game === 'mm') {
          for (const name of room.names)
            this.addOotCycleReset(newWorld.areas[name]);
        }
        if (room.boss && home.boss) {
          sources.set(home.boss, room.boss);
          overrides[home.boss] ??= home.boss;
        }
      }
    }

    /* Delete the overriden entrances */
    for (const oldName of Object.keys(overrides) as Entrance[]) {
      const oldE = ENTRANCES[oldName];
      delete newWorld.areas[oldE.from].exits[oldE.to];
    }

    /* Delete all pool entrances */
    if (pools) {
      for (const pool of Object.values(pools)) {
        for (const oldName of pool.src) {
          const oldE = ENTRANCES[oldName];
          delete newWorld.areas[oldE.from].exits[oldE.to];
        }
      }
    }

    /* Apply overrides */
    for (const [oldName, newName] of Object.entries(overrides)) {
      this.placeSingle(newWorld, oldName as Entrance, newName as Entrance, sources.get(oldName as Entrance));
    }

    for (const physical of sources.keys()) {
      const boss = ENTRANCES[physical];
      if (boss.game !== 'mm')
        continue;
      const target = ENTRANCES[overrides[physical]!].to;
      for (const [name, area] of Object.entries(newWorld.areas)) {
        const expr = area.exits[boss.from];
        if (!expr)
          continue;
        if (isBossPad(name, boss.from)) {
          delete area.exits[boss.from];
          area.exits[target] = expr;
        } else {
          area.exits[boss.from] = withoutBossKey(expr);
        }
      }
    }

    /* Handle dungeons that aren't shuffled */
    for (const dungeonEntrance of DUNGEON_ENTRANCES) {
      if (!overrides.hasOwnProperty(dungeonEntrance)) {
        newWorld.dungeonsEntrances.set(dungeonEntrance, { type: 'replace', entrance: dungeonEntrance });
      }
    }

    if (exchanges) {
      for (const [name, lock] of homeKeyPlan(this.world, exchanges, this.settings, newWorld).locks)
        newWorld.areas[name].doorLock = lock;
    }
    return newWorld;
  }

  private isValidShuffle(newWorld: World, pools: EntrancePools, trial: EntranceTrial) {
    if (this.settings.logic === 'none') {
      return true;
    }

    if (this.needsStart && !(pools.BOSS && this.settings.regionState === 'dungeonBeaten')) {
      this.worlds[this.worldId] = newWorld;
      const start = this.pathfinder.checkEntrances(this.worldId);
      if (!start.locations && !start.goal) {
        const ages = start.ages;
        const canExpand = Object.values(pools).some(pool => {
          for (const entrance of pool.src) {
            const from = ENTRANCES[entrance].from;
            if (ages.some(age => age.areas.has(from)))
              return true;
          }
          return false;
        });
        if (!canExpand)
          return false;
      }
    }

    const pathfinderState = trial.allItems(() => {
      this.worlds[this.worldId] = this.changeWorldAssumePools(newWorld, pools);
      const required = this.settings.logic === 'allLocations' ? newWorld.locations.size : undefined;
      return this.pathfinder.checkEntranceLayout(this.worldId, this.allItems, required);
    });

    if (!pathfinderState || !pathfinderState.goal) {
      return false;
    }

    if (this.settings.logic === 'allLocations' && pathfinderState.locations < newWorld.locations.size) {
      return false;
    }

    return true;
  }

  private reverseEntranceRaw(entrance: Entrance): Entrance | null {
    const e = ENTRANCES[entrance];
    const rr = (e as any).reverse as Entrance | undefined;

    if (!rr) {
      return null;
    }
    return rr;
  }

  private reverseEntrance(entrance: Entrance): Entrance | null {
    if (this.settings.erDecoupled) {
      return null;
    }

    return this.reverseEntranceRaw(entrance);
  }

  private unbalancedPool(name: string) {
    throw new LogicEntranceError(`Unbalanced pool: ${name}`);
  }

  private isBlockedLoop(src: Entrance, dst: Entrance) {
    const dstEntrance = ENTRANCES[dst];
    const srcEntrance = ENTRANCES[src];
    if (srcEntrance.type === 'door' && dstEntrance.type === 'door')
      return isBlockedDoorLink(this.world, this.settings, src, dst);
    if (this.settings.erSelfLoops)
      return false;
    const map = srcEntrance.fromMap;
    if (map !== 'NONE') {
      if (dstEntrance.toMap !== map) {
        return false;
      }

      /* Same map, check for internal submap */
      if (srcEntrance.fromMap !== srcEntrance.toMap) {
        return true;
      }

      if (dstEntrance.fromMap !== dstEntrance.toMap) {
        return true;
      }

      /* Both entrances are internal, check the submap */
      return srcEntrance.fromSubmap === dstEntrance.toSubmap;
    }

    return false;
  }

  private isAssignableConstraints(src: Entrance, dst: Entrance, ownGame: boolean) {
    if (ownGame && ENTRANCES[src].game !== ENTRANCES[dst].game) {
      return false;
    }

    return this.entrancePolarityMatch(src, dst) && !this.isBlockedLoop(src, dst);
  }

  private requiredDoorRoom(pool: EntrancePoolSets) {
    if (this.settings.erDoorsSameRoom || this.settings.erSelfLoops)
      return;
    const counts = new Map<number | string, number>();
    const count = (area: string) => {
      const room = this.world.areas[area].doorSection!;
      counts.set(room, (counts.get(room) ?? 0) + 1);
    };
    for (const src of pool.src)
      count(ENTRANCES[src].from);
    for (const dst of pool.dst)
      count(ENTRANCES[dst].to);
    for (const [room, ends] of counts) {
      if (ends > pool.src.size)
        throw new LogicEntranceError('Too few doors outside a room to avoid same-room connections');
      if (ends === pool.src.size)
        return room;
    }
  }

  private tryEntrance(world: World, src: Entrance, dst: Entrance) {
    const area = world.areas[ENTRANCES[src].from];
    const spawn = world.areas['OOT SPAWN'];
    const exits = area.exits;
    const events = spawn.events;
    area.exits = { ...exits };
    if (this.settings.regionState === 'dungeonBeaten' && BOSS_METADATA_BY_ENTRANCE.has(src))
      spawn.events = { ...events };
    this.connectEntrance(world, src, dst);
    const undoConnection = this.connectivity?.connect(src, dst);
    return () => {
      undoConnection?.();
      area.exits = exits;
      spawn.events = events;
    };
  }

  private placePoolsRecursive(world: World, pools: EntrancePools, overrides: EntranceOverrides, batchDepth = 0, parent?: EntranceTrial): PlacementResult {
    const names = Object.keys(pools);
    if (names.length === 0) {
      return 'placed';
    }
    if (!batchDepth && this.settings.logic !== 'none' && this.settings.erDoors !== 'none' &&
        Object.values(pools).some(pool => pool.src.size > 80))
      batchDepth = 1;

    const aliases = this.connectivity ? names.filter(name => pools[name].opts.alias) : [];
    const poolName = sample(this.random, aliases.length ? aliases : names);
    const pool = pools[poolName];

    const src = sample(this.random, pool.src);

    /* Build the candidates list */
    const required = poolName === 'DOORS' && this.groupedDoors
      ? this.requiredDoorRoom(pool) : undefined;
    const anyRoom = required === undefined || this.world.areas[ENTRANCES[src].from].doorSection === required;
    const dstCandidates = [...pool.dst].filter(x =>
      (anyRoom || this.world.areas[ENTRANCES[x].to].doorSection === required) &&
      this.isAssignableConstraints(src, x, !!pool.opts.ownGame));

    while (dstCandidates.length > 0) {
      const [dst] = dstCandidates.splice(randomInt(this.random, dstCandidates.length), 1);
      const revSrc = this.reverseEntrance(src);
      const revDst = this.reverseEntrance(dst);
      overrides[src] = dst;
      const undo = this.tryEntrance(world, src, dst);
      let undoReverse: (() => void) | undefined;
      if (revSrc && revDst) {
        overrides[revDst] = revSrc;
        undoReverse = this.tryEntrance(world, revDst, revSrc);
      }

      /* Build the new pool */
      const newSrc = new Set(pool.src);
      const newDst = new Set(pool.dst);
      const newPool = { ...pool, src: newSrc, dst: newDst };
      const newPools = { ...pools, [poolName]: newPool };

      newSrc.delete(src);
      newDst.delete(dst);
      if (revSrc && revDst) {
        newSrc.delete(revDst);
        newDst.delete(revSrc);
      }

      const trial = parent ? parent.child(poolName, src, dst) : new EntranceTrial();
      const possible = !this.connectivity || pool.opts.alias || trial.structural(() => this.connectivity!.canComplete(newPools));
      let remaining = newPools;
      if (newSrc.size === 0) {
        if (newDst.size !== 0 && !pool.opts.alias) {
          this.unbalancedPool(poolName);
        }
        remaining = { ...newPools };
        delete remaining[poolName];
      }
      let result: PlacementResult = 'retryBatch';
      if (possible) {
        const extend = batchDepth > 0 && batchDepth < MAX_PLACEMENT_BATCH;
        const checkpoint = (batchDepth & (batchDepth - 1)) === 0;
        if (extend) {
          const rewind = checkpoint ? this.random.checkpoint() : undefined;
          result = this.placePoolsRecursive(world, remaining, overrides, batchDepth + 1, trial);
          if (result === 'retryBatch' && rewind)
            rewind();
        }
        if (result === 'retryBatch' && (!extend || checkpoint) && this.isValidShuffle(world, newPools, trial))
          result = this.placePoolsRecursive(world, remaining, overrides, 0, extend || parent ? trial : undefined);
        if (batchDepth === 1)
          batchDepth = 0;
      }
      if (result === 'placed')
        return result;
      delete overrides[src];
      if (revSrc && revDst)
        delete overrides[revDst];
      undoReverse?.();
      undo();
      if (possible && batchDepth && result === 'retryBatch')
        return result;
      if (result === 'backtrack') {
        batchDepth = 0;
        this.backtrackCount++;
        if (this.backtrackCount >= 10) {
          throw new LogicEntranceError('Too many backtracks');
        }
      }
    }

    return batchDepth > 1 ? 'retryBatch' : 'backtrack';
  }

  private placePools(poolDescrs: EntrancePoolDescrs, plan?: ReturnType<typeof roomExchanges>) {
    const pools: EntrancePools = {};

    /* Get entrances */
    const poolNames = new Set(Object.keys(poolDescrs));

    for (const name of poolNames) {
      const descr = poolDescrs[name];
      const pe = this.poolEntrancesForTypes(descr.src, descr.dst, !!descr.opts.alias);
      pools[name] = { src: pe.src, dst: pe.dst, opts: descr.opts };
    }

    if (!this.groupedDoors && this.settings.erDoorsOverworld === 'separate') {
      const main = pools.DOORS ?? pools.MIXED;
      const separate: EntrancePoolSets = { src: new Set(), dst: new Set() };
      for (const side of ['src', 'dst'] as const) {
        for (const id of main[side]) {
          if (this.doorGroups.get(id) === 'Overworld') {
            main[side].delete(id);
            separate[side].add(id);
          }
        }
      }
      if (separate.src.size)
        pools.OVERWORLD_DOORS = { ...separate, opts: main.opts };
    }

    /* Remove any empty pools */
    for (const name of poolNames) {
      if (pools[name].src.size === 0) {
        if (pools[name].dst.size !== 0 && !pools[name].opts.alias) {
          this.unbalancedPool(name);
        }
        delete pools[name];
      }
    }

    if (this.groupedDoors && pools.DOORS) {
      const doors = pools.DOORS;
      delete pools.DOORS;
      const makeGroups = () => {
        const exchanges = plan?.assignments.filter(([room]) => room.dungeon !== 'Overworld');
        const homes = new Map(this.doorGroups);
        for (const [room, home] of plan?.assignments ?? []) {
          for (const door of room.doors)
            homes.set(door, home.dungeon);
        }
        const groups: EntrancePools = {};
        for (const side of ['src', 'dst'] as const) {
          for (const entrance of doors[side]) {
            const key = homes.get(side === 'dst' && exchanges ? ENTRANCES[entrance].reverse! : entrance)!;
            groups[key] ??= { src: new Set(), dst: new Set(), opts: doors.opts };
            groups[key][side].add(entrance);
          }
        }
        if (exchanges) {
          for (const group of Object.values(groups))
            this.requiredDoorRoom(group);
        }
        return { groups, exchanges };
      };
      let { groups, exchanges } = makeGroups();
      let pending: EntrancePools | undefined;
      if (this.settings.erDoorsOverworld === 'separate' && groups.Overworld)
        pending = { Overworld: groups.Overworld };
      if (this.settings.erDoorsOverworld === 'mixed' || (plan && pools.DUNGEONS && this.settings.erGanonTower))
        pending = { DOORS: doors };
      this.placePoolSet(pools, undefined, pending);
      if (plan && this.settings.logic === 'allLocations') {
        for (let attempt = 0; ; attempt++) {
          const world = this.changedWorld(this.overrides, groups, exchanges);
          if (this.isValidShuffle(world, groups, new EntranceTrial()))
            break;
          this.worlds[this.worldId] = this.changeWorldAssumePools(world, groups);
          const reachable = this.pathfinder.run(null, { singleWorld: this.worldId, assumedItems: this.allItems, recursive: true });
          const missing = new Set([...world.locations].filter(id => !reachable.locations.has(makeLocation(id, this.worldId))));
          const repaired = attempt < 10 && plan.repair(missing, world);
          if (!repaired)
            throw new LogicEntranceError('Unreachable locations in mixed dungeon assignment');
          plan.assignments = repaired;
          ({ groups, exchanges } = makeGroups());
        }
      }
      for (const [key, group] of Object.entries(groups)) {
        delete groups[key];
        for (let attempt = 0; ; attempt++) {
          try {
            this.placePoolSet({ DOORS: group }, exchanges, exchanges ? groups : undefined);
            break;
          } catch (err) {
            if (!(err instanceof LogicEntranceError) || attempt >= 9)
              throw err;
          }
        }
      }
      return exchanges;
    }
    this.placePoolSet(pools);
  }

  private placePoolSet(pools: EntrancePools, exchanges?: RoomExchange[], pending?: EntrancePools) {
    this.backtrackCount = 0;
    const overrides: EntranceOverrides = {};
    let world = this.changedWorld(this.overrides, pending ? { ...pending, ...pools } : pools, exchanges);
    if (pending && this.settings.logic !== 'none')
      world = this.changeWorldAssumePools(world, pending);
    if (this.settings.logic === 'allLocations' && this.settings.erDoors !== 'none' && !this.settings.erDecoupled)
      this.connectivity = new EntranceConnectivity(world);
    if (this.placePoolsRecursive(world, pools, overrides) !== 'placed') {
      throw new LogicEntranceError('Unable to place pools');
    }

    for (const [src, dst] of Object.entries(overrides)) {
      this.overrideEntrance(src as Entrance, dst!);
    }
  }

  private entrancesForTypes(aTypes: Iterable<string>) {
    const types = new Set(aTypes);
    const entrances = this.allEntrances.filter(x => types.has(ENTRANCES[x].type));
    const entrancesReverse = entrances.map(x => this.reverseEntranceRaw(x)).filter(x => x) as Entrance[];
    return [...entrances, ...entrancesReverse];
  }

  private poolEntrancesForTypes(srcTypes: Iterable<string>, dstTypes: Iterable<string>, alias: boolean) {
    let entrancesSrc = this.entrancesForTypes(srcTypes);
    let entrancesDst = this.entrancesForTypes(dstTypes);

    entrancesSrc = entrancesSrc.filter(x => !this.usedEntrancesSrc.has(x));
    if (!alias) {
      entrancesDst = entrancesDst.filter(x => !this.usedEntrancesDst.has(x));
    }

    const src = new Set(entrancesSrc);
    const dst = new Set(entrancesDst);

    /* Fixup for game links */
    src.delete('OOT_MARKET_FROM_MASK_SHOP');
    src.delete('MM_CLOCK_TOWN_FROM_CLOCK_TOWER');
    dst.delete('OOT_SHOP_MASKS');
    dst.delete('MM_CLOCK_TOWER_FROM_CLOCK_TOWN');

    return { src, dst };
  }

  private overrideEntrance(src: Entrance, dst: Entrance, useDst = true) {
    this.overrides[src] = dst;
    this.worldChanged = true;
    this.usedEntrancesSrc.add(src);
    if (useDst) {
      this.usedEntrancesDst.add(dst);
    }
  }

  private poolSpawns() {
    /* Compute types */
    const types = new Set(this.poolsTypesDst());
    types.delete('boss');
    types.delete('indoors-telescope');
    types.add('spawn');
    types.add('indoors');
    types.add('one-way-song');
    types.add('region');

    let typesSrc: string[] = [];
    switch (this.settings.erSpawns) {
    case 'adult': typesSrc = ['spawn-adult']; break;
    case 'child': typesSrc = ['spawn-child']; break;
    case 'both': typesSrc = ['spawn-adult', 'spawn-child']; break;
    }

    return { src: typesSrc, dst: [...types], opts: { alias: true, ownGame: true } };
  }

  private poolWallmasters() {
    /* Compute types */
    const types = new Set(this.poolsTypesDst());
    types.add('dungeon');
    types.add('dungeon-minor');
    types.add('dungeon-sh');
    types.delete('indoors-telescope');

    if (this.settings.erBoss !== 'none') {
      types.add('boss');
    }

    return { src: ['wallmaster'], dst: [...types], opts: { alias: true, ownGame: this.settings.erWallmasters === 'ownGame' } };
  }

  private poolBoss() {
    return { src: ['boss'], dst: ['boss'], opts: { ownGame: this.settings.erBoss === 'ownGame' } };
  }

  private poolDungeons() {
    const types: string[] = [];

    if (this.settings.erMajorDungeons) types.push('dungeon');
    if (this.settings.erMinorDungeons) types.push('dungeon-minor');
    if (this.settings.erGanonCastle) types.push('dungeon-ganon');
    if (this.settings.erGanonTower) types.push('dungeon-ganon-tower');
    if (this.settings.erSpiderHouses) types.push('dungeon-sh');
    if (this.settings.erPirateFortress) types.push('dungeon-pf');
    if (this.settings.erBeneathWell) types.push('dungeon-btw');
    if (this.settings.erIkanaCastle) types.push('dungeon-acoi');
    if (this.settings.erSecretShrine) types.push('dungeon-ss');
    if (this.settings.erMoon) types.push('dungeon-ctr');

    return { src: types, dst: types, opts: { ownGame: this.settings.erDungeons === 'ownGame' } };
  }

  private poolRegions() {
    const types = new Set(['region']);
    if (this.settings.erRegionsExtra) {
      types.add('region-extra');
    }
    if (this.settings.erRegionsShortcuts) {
      types.add('region-shortcut');
    }
    return { src: [...types], dst: [...types], opts: { ownGame: this.settings.erRegions === 'ownGame' } };
  }

  private poolOverworld() {
    const types = ['region', 'region-extra', 'region-shortcut', 'overworld'];
    if (this.settings.erPiratesWorld) types.push('overworld-pf', 'dungeon-pf');
    return { src: types, dst: types, opts: { ownGame: this.settings.erOverworld === 'ownGame' } };
  }

  private poolIndoors() {
    const types = new Set(['indoors']);
    if (!this.settings.erIndoorsMajor) {
      types.delete('indoors');
    }
    if (this.settings.erIndoorsExtra) {
      types.add('indoors-extra');
    }
    if (this.settings.erIndoorsExtra && this.settings.erPiratesWorld) {
      types.add('indoors-pf');
    }
    if (this.settings.erIndoorsTelescopes) {
      types.add('indoors-telescope');
    }
    if (this.settings.erIndoorsGameLinks) {
      types.add('indoors-link');
    }
    return { src: [...types], dst: [...types], opts: { ownGame: this.settings.erIndoors === 'ownGame' } };
  }

  private poolWarps() {
    const types = new Set(['one-way-song', 'one-way-statue']);

    if (this.settings.erWarps === 'ootOnly' || this.settings.erOneWaysStatues) {
      types.delete('one-way-statue');
    }
    if (this.settings.erWarps === 'mmOnly' || this.settings.erOneWaysSongs) {
      types.delete('one-way-song');
    }

    return { src: [...types], dst: [...types], opts: { ownGame: this.settings.erWarps === 'ownGame' } };
  }

  private poolOneWaysAnywhere() {
    /* Compute types */
    const types = new Set(this.poolsTypesDst());
    types.add('dungeon');
    types.add('dungeon-minor');
    types.add('dungeon-sh');

    if (this.settings.erBoss !== 'none') {
      types.add('boss');
    }

    /* Compute entrances */
    const oneWays = this.poolOneWays();
    return { src: oneWays.src, dst: [...types, ...oneWays.dst], opts: { alias: true, ownGame: this.settings.erOneWays === 'ownGame' } };
  }

  private poolOneWays() {
    const types = new Set<string>();

    if (this.settings.erOneWaysMajor) {
      types.add('one-way');
    }
    if (this.settings.erOneWaysIkana) {
      types.add('one-way-ikana');
    }
    if (this.settings.erOneWaysPirateCurrents) {
      types.add('one-way-pf-current');
    }
    if (this.settings.erOneWaysSongs) {
      types.add('one-way-song');
    }
    if (this.settings.erOneWaysStatues) {
      types.add('one-way-statue');
    }
    if (this.settings.erOneWaysOwls) {
      types.add('one-way-owl');
    }
    if (this.settings.erOneWaysWoods) {
      types.add('one-way-woods');
    }
    if (this.settings.erOneWaysWaterVoids) {
      types.add('one-way-water-void');
    }

    return { src: [...types], dst: [...types], opts: { ownGame: this.settings.erOneWays === 'ownGame' } };
  }

  private poolGrottos() {
    const types = ['grotto', 'grave'];
    return { src: types, dst: types, opts: { ownGame: this.settings.erGrottos === 'ownGame' } };
  }

  private makePoolsSimple(): EntrancePoolDescrs {
    const pools: EntrancePoolDescrs = {};

    if (this.settings.erBoss !== 'none') {
      pools.BOSS = this.poolBoss();
    }

    if (this.settings.erDungeons !== 'none') {
      pools.DUNGEONS = this.poolDungeons();
    }

    if (this.settings.erGrottos !== 'none') {
      pools.GROTTOS = this.poolGrottos();
    }

    if (this.settings.erRegions !== 'none') {
      pools.REGIONS = this.poolRegions();
    }

    if (this.settings.erOverworld !== 'none') {
      pools.OVERWORLD = this.poolOverworld();
    }

    if (this.settings.erDoors !== 'none') {
      pools.DOORS = { src: ['door'], dst: ['door'], opts: { ownGame: this.settings.erDoors === 'ownGame' } };
    }

    if (this.settings.erIndoors !== 'none') {
      pools.INDOORS = this.poolIndoors();
    }

    if (this.settings.erMixed !== 'none') {
      pools.MIXED = { src: [], dst: [], opts: { ownGame: this.settings.erMixed === 'ownGame' } };

      if (this.settings.erMixedDungeons) {
        pools.MIXED.src = [...pools.MIXED.src, ...pools.DUNGEONS.src];
        pools.MIXED.dst = [...pools.MIXED.dst, ...pools.DUNGEONS.dst];
        delete pools.DUNGEONS;
      }

      if (this.settings.erMixedGrottos) {
        pools.MIXED.src = [...pools.MIXED.src, ...pools.GROTTOS.src];
        pools.MIXED.dst = [...pools.MIXED.dst, ...pools.GROTTOS.dst];
        delete pools.GROTTOS;
      }

      if (this.settings.erMixedRegions) {
        pools.MIXED.src = [...pools.MIXED.src, ...pools.REGIONS.src];
        pools.MIXED.dst = [...pools.MIXED.dst, ...pools.REGIONS.dst];
        delete pools.REGIONS;
      }

      if (this.settings.erMixedOverworld) {
        pools.MIXED.src = [...pools.MIXED.src, ...pools.OVERWORLD.src];
        pools.MIXED.dst = [...pools.MIXED.dst, ...pools.OVERWORLD.dst];
        delete pools.OVERWORLD;
      }

      if (this.settings.erMixedDoors && pools.DOORS) {
        pools.MIXED.src.push(...pools.DOORS.src);
        pools.MIXED.dst.push(...pools.DOORS.dst);
        delete pools.DOORS;
      }

      if (this.settings.erMixedIndoors) {
        pools.MIXED.src = [...pools.MIXED.src, ...pools.INDOORS.src];
        pools.MIXED.dst = [...pools.MIXED.dst, ...pools.INDOORS.dst];
        delete pools.INDOORS;
      }
    }

    if (this.settings.erWarps !== 'none') {
      pools.WARPS = this.poolWarps();
    }

    if (this.settings.erOneWays !== 'none' && !this.settings.erOneWaysAnywhere) {
      pools.ONE_WAYS = this.poolOneWays();
    }

    return pools;
  }

  private makePools(): EntrancePoolDescrs {
    const pools = this.makePoolsSimple();

    if (this.settings.erSpawns !== 'none') {
      pools.SPAWNS = this.poolSpawns();
    }

    if (this.settings.erWallmasters !== 'none') {
      pools.WALLMASTERS = this.poolWallmasters();
    }

    if (this.settings.erOneWays !== 'none' && this.settings.erOneWaysAnywhere) {
      pools.ONE_WAYS = this.poolOneWaysAnywhere();
    }

    return pools;
  }

  private poolsTypesDst(): string[] {
    const pools = this.makePoolsSimple();
    const poolValues = Object.values(pools);
    const types = poolValues.flatMap(x => x.dst).filter(type => type !== 'door');
    return [...new Set(types)];
  }

  private compatibleDoorPools(src: Entrance, dst: Entrance) {
    const a = this.doorGroups.get(src);
    const b = this.doorGroups.get(dst);
    if (this.groupedDoors)
      return a === b;
    if (this.settings.erDoorsOverworld === 'separate' && (a === 'Overworld') !== (b === 'Overworld'))
      return false;
    return !(a || b) || this.settings.erDoors !== 'ownGame' || ENTRANCES[src].game === ENTRANCES[dst].game;
  }

  private connectGamesDefault() {
    switch (this.settings.games) {
    case 'oot':
      this.overrideEntrance('OOT_SHOP_MASKS', 'OOT_MARKET_FROM_MASK_SHOP');
      break;
    case 'mm':
      this.overrideEntrance('MM_CLOCK_TOWER_FROM_CLOCK_TOWN', 'MM_CLOCK_TOWN_FROM_CLOCK_TOWER');
      break;
    case 'ootmm':
      this.overrideEntrance('OOT_SHOP_MASKS', 'MM_CLOCK_TOWN_FROM_CLOCK_TOWER');
      this.overrideEntrance('MM_CLOCK_TOWER_FROM_CLOCK_TOWN', 'OOT_MARKET_FROM_MASK_SHOP');
      break;
    }

    this.worldChanged = false;
  }

  run(fixed?: World, retry?: { world: World; dungeon: string }, capacity?: PreCompletionCapacityError) {
    if (fixed) {
      const world = this.changedWorld(Object.fromEntries(fixed.entranceOverrides) as EntranceOverrides, undefined, fixed.roomExchanges);
      return { world, changed: true };
    }
    this.overrides = {};

    /* Connect the games */
    if (!this.settings.erIndoorsGameLinks) {
      this.connectGamesDefault();
    }

    /* Plando */
    for (const [src, dst] of Object.entries(this.settings.plando.entrances)) {
      if (!this.allEntrances.includes(src as Entrance)
        || !this.allEntrances.includes(dst)
        || isBlockedDoorLink(this.world, this.settings, src as Entrance, dst)
        || !this.compatibleDoorPools(src as Entrance, dst)
        || this.usedEntrancesSrc.has(src as Entrance)
        || this.usedEntrancesDst.has(dst))
        continue;

      this.overrideEntrance(src as Entrance, dst);
      const revSrc = this.reverseEntrance(src as Entrance);
      const revDst = this.reverseEntrance(dst);
      if (revSrc && revDst) {
        this.overrideEntrance(revDst, revSrc);
      }
    }

    const mix = this.settings.erDoors === 'mixedDungeons';
    const movable = mix && new Set([...this.doorGroups.keys()].filter(name =>
      !this.usedEntrancesSrc.has(name) && !this.usedEntrancesDst.has(name)));

    if (movable && retry?.world.roomExchanges) {
      const previous = retry.world;
      const assignments = previous.roomExchanges!;
      const base = Object.fromEntries(previous.entranceOverrides) as EntranceOverrides;
      for (let i = 0; i < 6; ++i) {
        const changes = retryDoorLinks(previous, movable, DUNGEON_ENTRANCES, this.settings, this.slots, retry.dungeon, this.random);
        if (!changes.length)
          break;
        const world = this.changedWorld(Object.assign({}, base, ...changes), undefined, assignments);
        if (this.isValidShuffle(world, {}, new EntranceTrial()))
          return { world, changed: true };
      }
      retry = undefined;
    }

    if (retry) {
      for (const [name, target] of retry.world.entranceOverrides) {
        const src = name as Entrance;
        const group = this.doorGroups.get(src);
        if (!group || this.usedEntrancesSrc.has(src))
          continue;
        let home = group;
        if (!mix && group === 'Tower') home = 'Ganon';
        if (!mix && group === 'IST') home = 'ST';
        if (home !== retry.dungeon)
          this.overrideEntrance(src, target as Entrance);
      }
    }
    const plan = movable ? roomExchanges(this.world, movable, this.random, this.settings.erDecoupled, this.slots,
      this.settings, dungeonSpareSlots(this.world, this.slots, this.settings, this.pool, this.worldId),
      capacity?.completed[this.worldId], capacity?.shortage) : undefined;
    const exchanges = this.placePools(this.makePools(), plan);
    const world = this.changedWorld(this.overrides, undefined, exchanges);
    if (exchanges && world.areas[towerStairs]) {
      const target = ENTRANCES[this.overrides.OOT_GANON_TOWER ?? 'OOT_GANON_TOWER'].to;
      const host = world.areas[towerStairs].dungeon;
      if (host && host === world.areas[target]?.dungeon)
        throw new LogicEntranceError("The trial hall cannot contain its own dungeon entrance");
    }
    return { world, changed: this.worldChanged };
  }
};

type LogicPassEntranceState = {
  worlds: World[];
  enemyRetryWorlds?: readonly World[];
  settings: Settings;
  random: Random;
  monitor: Monitor;
  fixedLocations: Set<Location>,
  pool: PlayerItems;
  allItems: PlayerItems;
  renewableJunks: PlayerItems;
  startingItems: PlayerItems;
  itemProperties: ItemProperties;
  plandoLocations: Map<Location, PlayerItem>;
};

class LogicPassEntrances {
  private worlds: World[];
  private attempts = 1;

  constructor(
    private readonly input: LogicPassEntranceState,
  ) {
    this.worlds = [];
  }

  private changeRegion(worldId: number, area: string, newRegion: string, force?: boolean) {
    const world = this.worlds[worldId];
    world.areas[area].region = newRegion;
    for (const loc of Object.keys(world.areas[area].locations)) {
      if (world.regions[loc] === 'ENTRANCE' || force) {
        world.regions[loc] = newRegion;
      }
    }
  }

  private isRegionInvalid(region: string) {
    return region === 'NONE' || region === 'ENTRANCE' || region === 'BUFFER' || region === 'BUFFER_DELAYED';
  }

  private propagateRegionsStep(worldId: number) {
    const world = this.worlds[worldId];
    let changed = false;
    for (const areaName of Object.keys(world.areas)) {
      const a = world.areas[areaName];
      if (this.isRegionInvalid(a.region))
        continue;
      /* We need to propagate the region */
      for (const exitName of Object.keys(a.exits)) {
        const exitArea = world.areas[exitName];
        if (exitArea == undefined) {
          throw new LogicEntranceError(`Unknown exit: ${exitName}`);
        }
        if (exitArea.region === 'ENTRANCE') {
          this.changeRegion(worldId, exitName, a.region);
          changed = true;
        }
      }
    }
    return changed;
  }

  private propagateDungeons(i: number) {
    const world = this.worlds[i];
    for (const dungeonEntrance of DUNGEON_ENTRANCES) {
      /* Dungeon is already marked somewhere */
      if (world.dungeonsEntrances.has(dungeonEntrance))
        continue;

      /* Dungeon is not marked, so it cannot be reached from another dungeon entrance */
      /* We need to figure our what replaces it */
      const overrides = world.entranceOverridesRev.get(dungeonEntrance) || [];
      for (const o of overrides) {
        const data = ENTRANCES[o as Entrance];
        const areaName = data.from;
        const area = world.areas[areaName];
        if (this.isRegionInvalid(area.region))
          continue;
        world.dungeonsEntrances.set(dungeonEntrance, { type: 'region', region: area.region as Region });
        break;
      }
    }
  }

  private propagateRegions(i: number) {
    for (;;) {
      if (!this.propagateRegionsStep(i)) {
        break;
      }
    }
    this.propagateDungeons(i);
  }

  private replaceAllRegions(worldId: number, oldRegion: string, newRegion: string) {
    const world = this.worlds[worldId];
    for (const areaName of Object.keys(world.areas)) {
      const a = world.areas[areaName];
      if (a.region === oldRegion) {
        this.changeRegion(worldId, areaName, newRegion, true);
      }
    }
  }

  private simplifyRegions(worldId: number) {
    if (this.input.settings.erDoors !== 'mixedDungeons')
      this.replaceAllRegions(worldId, 'OOT_GANON_CASTLE_TOWER', 'OOT_GANON_CASTLE');
    this.replaceAllRegions(worldId, 'MM_TEMPLE_STONE_TOWER_INVERTED', 'MM_TEMPLE_STONE_TOWER');
    this.replaceAllRegions(worldId, 'MM_BUTLER_RACE', 'ENTRANCE');
    this.replaceAllRegions(worldId, 'MM_GORON_RACETRACK', 'ENTRANCE');
  }

  private processRegions() {
    for (let i = 0; i < this.worlds.length; ++i) {
      /* Simplify */
      if (!this.input.settings.extraHintRegions) {
        this.simplifyRegions(i);
      }

      this.propagateRegions(i);
      this.replaceAllRegions(i, 'BUFFER', 'ENTRANCE');
      this.propagateRegions(i);
      this.replaceAllRegions(i, 'BUFFER_DELAYED', 'ENTRANCE');
      this.propagateRegions(i);
      this.replaceAllRegions(i, 'ENTRANCE', 'NAMELESS');
      this.propagateDungeons(i);
    }
  }

  private layoutItems() {
    if (!this.worlds.some(w => w.roomExchanges)) {
      const { pool, allItems, fixedLocations } = this.input;
      return { worlds: this.worlds, pool, allItems, fixedLocations };
    }
    const pool = new Map(this.input.pool);
    const allItems = new Map(this.input.allItems);
    const fixedLocations = new Set(this.input.fixedLocations);
    for (const [i, world] of this.worlds.entries()) {
      if (!world.roomExchanges)
        continue;
      const { counts } = homeKeyPlan(this.input.worlds[i], world.roomExchanges, this.input.settings, world);
      const remainingCounts = new Map(counts);
      for (const planned of this.input.plandoLocations.values()) {
        if (planned.player === i && counts.has(planned.item))
          remainingCounts.set(planned.item, remainingCounts.get(planned.item)! - 1);
      }
      for (const [id, original] of world.checkItems) {
        if (!counts.has(original))
          continue;
        const loc = makeLocation(id, i);
        if (!fixedLocations.has(loc))
          continue;
        let item = original;
        if (original === Items.OOT_SMALL_KEY_GANON && world.dungeons.Tower.has(id))
          item = Items.OOT_SMALL_KEY_TOWER;
        if (original === Items.MM_SMALL_KEY_ST && world.dungeons.IST.has(id))
          item = Items.MM_SMALL_KEY_IST;
        const remaining = remainingCounts.get(item)!;
        if (remaining > 0) {
          if (item !== original)
            world.checkItems.set(id, item);
          remainingCounts.set(item, remaining - 1);
        } else {
          fixedLocations.delete(loc);
        }
      }
      for (const [item, count] of counts) {
        const pi = makePlayerItem(item, i);
        if (count)
          allItems.set(pi, count);
        else
          allItems.delete(pi);
        const remaining = remainingCounts.get(item)!;
        if (remaining > 0)
          pool.set(pi, remaining);
        else
          pool.delete(pi);
      }
    }
    return { worlds: this.worlds, pool, allItems, fixedLocations };
  }

  private validate(layout: ReturnType<LogicPassEntrances['layoutItems']>) {
    if (this.input.settings.logic === 'none')
      return;

    const pathfinder = new Pathfinder(this.worlds, this.input.settings, this.input.startingItems);
    const pathfinderState = pathfinder.run(null, { assumedItems: layout.allItems, recursive: true });

    /* We want to make sure everything that needs to is reachable */
    if (!pathfinderState.goal) {
      throw new LogicEntranceError('Goal is not reachable');
    }

    if (this.input.settings.logic === 'allLocations') {
      const allLocsCount = this.worlds.map(x => x.locations.size).reduce((a, b) => a + b, 0);
      if (pathfinderState.locations.size < allLocsCount) {
        const allLocations = this.worlds.map((x, i) => [...x.locations].map(y => makeLocation(y, i))).flat();
        const unreachableLocs = allLocations.filter(x => !pathfinderState.locations.has(x));
        throw new LogicEntranceError(`Unreachable locations: ${unreachableLocs.join(', ')}`);
      }
    }

    /* Validate using the solver */
    const replayDungeonItems = this.worlds.some(world => world.roomExchanges?.length) ? this.input.random.checkpoint() : undefined;
    logicPassSolverValidate({ ...this.input, ...layout });
    replayDungeonItems?.();
  }

  private retryDungeon?: string;
  private capacity?: PreCompletionCapacityError;

  private runAttempt() {
    const previous = this.worlds;
    const dungeon = this.retryDungeon;
    this.retryDungeon = undefined;
    this.worlds = [];
    let changed = false;
    const { settings, startingItems, worlds } = this.input;
    let needsStart = settings.logic !== 'none' && settings.erDoors !== 'none' && !settings.preCompletedDungeons &&
      (settings.erDecoupled || settings.logic === 'allLocations');

    for (let i = 0; i < worlds.length; ++i) {
      const last = i === worlds.length - 1;
      const slots = new Set<string>();
      if (settings.erDoors === 'mixedDungeons') {
        for (const id of worlds[i].locations) {
          const loc = makeLocation(id, i);
          if (this.input.fixedLocations.has(loc) || this.input.plandoLocations.has(loc) ||
              settings.junkLocations.includes(id) ||
              (settings.songs === 'songLocations' && worlds[i].songLocations.has(id)) ||
              (settings.dungeonRewardShuffle === 'dungeonBlueWarps' && worlds[i].warpLocations.has(id)))
            continue;
          slots.add(id);
        }
      }
      const shuffle = () => {
        const shuffler = new WorldShuffler(this.input.random, i, worlds, settings, startingItems, this.input.allItems, needsStart && last, slots, this.input.pool);
        const fixed = this.input.enemyRetryWorlds?.[i];
        return shuffler.run(fixed?.roomExchanges && this.attempts > 1 ? undefined : fixed,
          dungeon ? { world: previous[i], dungeon } : undefined, this.capacity);
      };
      const independent = i > 0 && settings.erDoors !== 'none' && !(needsStart && last);
      const result = independent ? this.retry(shuffle) : shuffle();
      this.worlds.push(result.world);
      changed = changed || result.changed;
      if (needsStart && !last) {
        const pathfinder = new Pathfinder(this.worlds, settings, startingItems);
        const start = pathfinder.run(null, { singleWorld: i, recursive: true, ignoreEnemyCombat: settings.logic === 'allLocations' });
        needsStart = start.locations.size === 0;
      }
    }

    const layout = this.layoutItems();
    if (this.input.settings.logic === 'allLocations' && this.worlds.some(world => world.enemyPlan.length)) {
      this.input.monitor.log('Checking enemy fight compatibility');
      const pathfinder = new Pathfinder(this.worlds, this.input.settings, this.input.startingItems);
      pathfinder.run(null, { assumedItems: layout.allItems, recursive: true, ignoreEnemyCombat: true });
      const failures = pathfinder.enemyCompatibilityFailures();
      if (failures.length)
        throw new EnemyCompatibilityError(failures, this.worlds);
    }

    /* Validate */
    if (changed) {
      try {
        this.validate(layout);
      } catch (err) {
        if (err instanceof PreCompletionCapacityError)
          this.capacity = err;
        if (err instanceof DungeonPlacementError && this.attempts % 10 !== 0)
          this.retryDungeon = err.dungeon;
        throw err;
      }
    }

    this.processRegions();
    for (const world of this.worlds) buildTransport(world, settings);

    return layout;
  }

  private retry<T>(generate: () => T): T {
    for (;;) {
      try {
        return generate();
      } catch (e) {
        if (!(e instanceof LogicError) || this.attempts >= 1000)
          throw e;
        if (e.stack) {
          this.input.monitor.debug(e.stack);
        }
        this.input.monitor.log(`Logic: Entrances (attempt ${++this.attempts})`);
      }
    }
  }

  run() {
    this.input.monitor.log(`Logic: Entrances (attempt ${this.attempts})`);
    return this.retry(() => this.runAttempt());
  }
};

export function logicPassEntrances(input: LogicPassEntranceState) {
  const pass = new LogicPassEntrances(input);
  return pass.run();
}
