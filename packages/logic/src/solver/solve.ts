import { towerStairs } from '../world/doors';
import { homeKeys } from '../world/home-keys';
import type { Settings } from '@ootmm/core';
import type { World } from '../world';
import type { Location, ItemPlacement } from '../types';
import type { PlayerItem, PlayerItems, Item, ItemProperties } from '../items';
import type { PathfinderState } from '../pathfind';

import { Monitor, Random, sample, shuffle, countMapAdd, countMapArray, countMapCombine, countMapRemove } from '@ootmm/core';
import { ItemHelpers, ItemGroups, Items, itemByID, makePlayerItem } from '../items';
import { cloneWorld, preCompleteRoomEvents } from '../world';
import { mustStartWithMasterSword } from '../helpers';
import { DungeonPlacementError, LogicError, LogicSeedError, PreCompletionCapacityError } from '../error';
import { exprTrue } from '../expr';
import { isLocationChestFairy, isLocationOtherFairy, isLocationRenewable, locationData, makeLocation } from '../locations';
import { Pathfinder } from '../pathfind';

const VALIDATION_CRITICAL_ITEMS = [
  Items.MM_SONG_TIME,
  Items.SHARED_SONG_TIME,
  Items.MM_SONG_NOTE_TIME,
  Items.SHARED_SONG_NOTE_TIME,
  Items.MM_OCARINA,
  Items.SHARED_OCARINA,
  Items.MM_BUTTON_C_RIGHT,
  Items.MM_BUTTON_A,
  Items.MM_BUTTON_C_DOWN,
  Items.SHARED_BUTTON_C_RIGHT,
  Items.SHARED_BUTTON_A,
  Items.SHARED_BUTTON_C_DOWN,
  Items.OOT_OCARINA,
  Items.OOT_SONG_TIME,
  Items.OOT_SONG_NOTE_TIME,
  Items.OOT_BUTTON_C_RIGHT,
  Items.OOT_BUTTON_A,
  Items.OOT_BUTTON_C_DOWN,
  Items.OOT_SWORD,
  Items.OOT_SWORD_MASTER,
  Items.SHARED_SWORD_MASTER,
  Items.MM_SONG_EPONA,
  Items.MM_BUTTON_C_UP,
  Items.MM_BUTTON_C_LEFT,
  Items.SHARED_BUTTON_C_UP,
  Items.SHARED_BUTTON_C_LEFT,
];

const NORMAL_DUNGEONS_OOT = ['DT', 'DC', 'JJ', 'Forest', 'Fire', 'Water', 'Shadow', 'Spirit'];
const NORMAL_DUNGEONS_MM = ['WF', 'SH', 'GB', 'ST'];
const ST_SHARED_ITEMS: Item[] = [Items.MM_STRAY_FAIRY_ST];

const DUNGEON_ITEMS = {
  DT: [
    Items.OOT_SMALL_KEY_DT,
    Items.OOT_KEY_RING_DT,
    Items.OOT_BOSS_KEY_DT,
    Items.OOT_MAP_DT,
    Items.OOT_COMPASS_DT
  ],
  DC: [
    Items.OOT_SMALL_KEY_DC,
    Items.OOT_KEY_RING_DC,
    Items.OOT_BOSS_KEY_DC,
    Items.OOT_RUPEE_SILVER_DC,
    Items.OOT_POUCH_SILVER_DC,
    Items.OOT_MAP_DC,
    Items.OOT_COMPASS_DC
  ],
  JJ: [
    Items.OOT_SMALL_KEY_JJ,
    Items.OOT_KEY_RING_JJ,
    Items.OOT_BOSS_KEY_JJ,
    Items.OOT_MAP_JJ,
    Items.OOT_COMPASS_JJ
  ],
  Forest: [
    Items.OOT_SMALL_KEY_FOREST,
    Items.OOT_KEY_RING_FOREST,
    Items.OOT_BOSS_KEY_FOREST,
    Items.OOT_MAP_FOREST,
    Items.OOT_COMPASS_FOREST
  ],
  Fire: [
    Items.OOT_SMALL_KEY_FIRE,
    Items.OOT_KEY_RING_FIRE,
    Items.OOT_BOSS_KEY_FIRE,
    Items.OOT_MAP_FIRE,
    Items.OOT_COMPASS_FIRE
  ],
  Water: [
    Items.OOT_SMALL_KEY_WATER,
    Items.OOT_KEY_RING_WATER,
    Items.OOT_BOSS_KEY_WATER,
    Items.OOT_MAP_WATER,
    Items.OOT_COMPASS_WATER
  ],
  Shadow: [
    Items.OOT_SMALL_KEY_SHADOW,
    Items.OOT_KEY_RING_SHADOW,
    Items.OOT_RUPEE_SILVER_SHADOW_BLADES,
    Items.OOT_RUPEE_SILVER_SHADOW_PIT,
    Items.OOT_RUPEE_SILVER_SHADOW_SCYTHE,
    Items.OOT_RUPEE_SILVER_SHADOW_SPIKES,
    Items.OOT_POUCH_SILVER_SHADOW_BLADES,
    Items.OOT_POUCH_SILVER_SHADOW_PIT,
    Items.OOT_POUCH_SILVER_SHADOW_SCYTHE,
    Items.OOT_POUCH_SILVER_SHADOW_SPIKES,
    Items.OOT_BOSS_KEY_SHADOW,
    Items.OOT_MAP_SHADOW,
    Items.OOT_COMPASS_SHADOW
  ],
  Spirit: [
    Items.OOT_SMALL_KEY_SPIRIT,
    Items.OOT_KEY_RING_SPIRIT,
    Items.OOT_RUPEE_SILVER_SPIRIT_ADULT,
    Items.OOT_RUPEE_SILVER_SPIRIT_CHILD,
    Items.OOT_RUPEE_SILVER_SPIRIT_LOBBY,
    Items.OOT_RUPEE_SILVER_SPIRIT_SUN,
    Items.OOT_RUPEE_SILVER_SPIRIT_BOULDERS,
    Items.OOT_POUCH_SILVER_SPIRIT_ADULT,
    Items.OOT_POUCH_SILVER_SPIRIT_CHILD,
    Items.OOT_POUCH_SILVER_SPIRIT_LOBBY,
    Items.OOT_POUCH_SILVER_SPIRIT_SUN,
    Items.OOT_POUCH_SILVER_SPIRIT_BOULDERS,
    Items.OOT_BOSS_KEY_SPIRIT,
    Items.OOT_MAP_SPIRIT,
    Items.OOT_COMPASS_SPIRIT
  ],
  BotW: [
    Items.OOT_SMALL_KEY_BOTW,
    Items.OOT_KEY_RING_BOTW,
    Items.OOT_RUPEE_SILVER_BOTW,
    Items.OOT_POUCH_SILVER_BOTW,
    Items.OOT_MAP_BOTW,
    Items.OOT_COMPASS_BOTW
  ],
  IC: [
    Items.OOT_SMALL_KEY_IC,
    Items.OOT_KEY_RING_IC,
    Items.OOT_RUPEE_SILVER_IC_BLOCK,
    Items.OOT_RUPEE_SILVER_IC_SCYTHE,
    Items.OOT_POUCH_SILVER_IC_BLOCK,
    Items.OOT_POUCH_SILVER_IC_SCYTHE,
    Items.OOT_MAP_IC,
    Items.OOT_COMPASS_IC
  ],
  GF: [
    Items.OOT_SMALL_KEY_GF,
    Items.OOT_KEY_RING_GF
  ],
  TCG: [
    Items.OOT_SMALL_KEY_TCG,
    Items.OOT_KEY_RING_TCG
  ],
  GTG: [
    Items.OOT_MAP_GTG,
    Items.OOT_COMPASS_GTG,
    Items.OOT_SMALL_KEY_GTG,
    Items.OOT_KEY_RING_GTG,
    Items.OOT_RUPEE_SILVER_GTG_SLOPES,
    Items.OOT_RUPEE_SILVER_GTG_LAVA,
    Items.OOT_RUPEE_SILVER_GTG_WATER,
    Items.OOT_POUCH_SILVER_GTG_SLOPES,
    Items.OOT_POUCH_SILVER_GTG_LAVA,
    Items.OOT_POUCH_SILVER_GTG_WATER,
  ],
  Ganon: [
    Items.OOT_MAP_GANON,
    Items.OOT_COMPASS_GANON,
    Items.OOT_SMALL_KEY_GANON,
    Items.OOT_KEY_RING_GANON,
    Items.OOT_RUPEE_SILVER_GANON_LIGHT,
    Items.OOT_RUPEE_SILVER_GANON_FOREST,
    Items.OOT_RUPEE_SILVER_GANON_FIRE,
    Items.OOT_RUPEE_SILVER_GANON_WATER,
    Items.OOT_RUPEE_SILVER_GANON_SHADOW,
    Items.OOT_RUPEE_SILVER_GANON_SPIRIT,
    Items.OOT_POUCH_SILVER_GANON_LIGHT,
    Items.OOT_POUCH_SILVER_GANON_FOREST,
    Items.OOT_POUCH_SILVER_GANON_FIRE,
    Items.OOT_POUCH_SILVER_GANON_WATER,
    Items.OOT_POUCH_SILVER_GANON_SHADOW,
    Items.OOT_POUCH_SILVER_GANON_SPIRIT,
    Items.OOT_BOSS_KEY_GANON
  ],
  Tower: [
    Items.OOT_MAP_TOWER,
    Items.OOT_COMPASS_TOWER,
    Items.OOT_SMALL_KEY_TOWER,
    Items.OOT_KEY_RING_TOWER,
  ],
  WF: [
    Items.MM_SMALL_KEY_WF,
    Items.MM_KEY_RING_WF,
    Items.MM_BOSS_KEY_WF,
    Items.MM_STRAY_FAIRY_WF,
    Items.MM_MAP_WF,
    Items.MM_COMPASS_WF
  ],
  SH: [
    Items.MM_SMALL_KEY_SH,
    Items.MM_KEY_RING_SH,
    Items.MM_BOSS_KEY_SH,
    Items.MM_STRAY_FAIRY_SH,
    Items.MM_MAP_SH,
    Items.MM_COMPASS_SH
  ],
  GB: [
    Items.MM_SMALL_KEY_GB,
    Items.MM_KEY_RING_GB,
    Items.MM_BOSS_KEY_GB,
    Items.MM_STRAY_FAIRY_GB,
    Items.MM_MAP_GB,
    Items.MM_COMPASS_GB
  ],
  ST: [
    Items.MM_SMALL_KEY_ST,
    Items.MM_KEY_RING_ST,
    Items.MM_BOSS_KEY_ST,
    Items.MM_MAP_ST,
    Items.MM_COMPASS_ST,
    ...ST_SHARED_ITEMS,
  ],
  SSH: [
    Items.MM_MAP_SSH,
    Items.MM_COMPASS_SSH,
    Items.MM_SMALL_KEY_SSH,
    Items.MM_KEY_RING_SSH,
  ],
  OSH: [
    Items.MM_MAP_OSH,
    Items.MM_COMPASS_OSH,
    Items.MM_SMALL_KEY_OSH,
    Items.MM_KEY_RING_OSH,
  ],
  PF: [],
  BtW: [
    Items.MM_MAP_BTW,
    Items.MM_COMPASS_BTW,
    Items.MM_SMALL_KEY_BTW,
    Items.MM_KEY_RING_BTW,
  ],
  BtWE: [],
  ACoI: [
    Items.MM_MAP_ACOI,
    Items.MM_COMPASS_ACOI,
    Items.MM_SMALL_KEY_ACOI,
    Items.MM_KEY_RING_ACOI,
  ],
  SS: [
    Items.MM_MAP_SS,
    Items.MM_COMPASS_SS,
    Items.MM_SMALL_KEY_SS,
    Items.MM_KEY_RING_SS,
  ],
  Moon: [],
}

const MIXED_DUNGEON_ITEMS = {
  ...DUNGEON_ITEMS,
  ST: [Items.MM_SMALL_KEY_ST, Items.MM_KEY_RING_ST, Items.MM_MAP_ST, Items.MM_COMPASS_ST],
  IST: [Items.MM_SMALL_KEY_IST, Items.MM_KEY_RING_IST, Items.MM_BOSS_KEY_ST, Items.MM_MAP_IST, Items.MM_COMPASS_IST],
};

const REWARDS_DUNGEONS_OOT = [
  'DT',
  'DC',
  'JJ',
  'Forest',
  'Fire',
  'Water',
  'Shadow',
  'Spirit',
  'BotW',
  'IC',
  'GTG',
];

const REWARDS_DUNGEONS_MM = [
  'WF',
  'SH',
  'GB',
  'ST',
  'SSH',
  'OSH',
  'PF',
  'BtW',
  'ACoI',
  'SS',
];

const REWARDS_DUNGEONS_MM_2 = [
  'WF',
  'SH',
  'GB',
  'ST',
  'SSH',
  'OSH',
  'BtW',
  'ACoI',
  'SS',
];
type ItemPools = {
  extra: PlayerItems,
  required: PlayerItems,
  nice: PlayerItems,
  junk: PlayerItems,
  nothing: PlayerItems,
};

function staysInDungeon(item: Item, settings: Settings) {
  return !(
    ((ItemHelpers.isSmallKeyHideout(item) || ItemHelpers.isKeyRingHideout(item)) && settings.smallKeyShuffleHideout === 'anywhere') ||
    ((ItemHelpers.isSmallKeyTCG(item) || ItemHelpers.isKeyRingTCG(item)) && settings.smallKeyShuffleChestGame === 'anywhere') ||
    ((ItemHelpers.isSmallKeyRegularOot(item) || ItemHelpers.isKeyRingRegularOot(item)) && settings.smallKeyShuffleOot === 'anywhere') ||
    ((ItemHelpers.isSmallKeyRegularMm(item) || ItemHelpers.isKeyRingRegularMm(item)) && settings.smallKeyShuffleMm === 'anywhere') ||
    (ItemHelpers.isGanonBossKey(item) && settings.ganonBossKey === 'anywhere') ||
    (ItemHelpers.isRegularBossKeyOot(item) && settings.bossKeyShuffleOot === 'anywhere') ||
    (ItemHelpers.isRegularBossKeyMm(item) && settings.bossKeyShuffleMm === 'anywhere') ||
    (ItemHelpers.isMapCompass(item) && settings.mapCompassShuffle === 'anywhere') ||
    (ItemHelpers.isSilverRupee(item) && settings.silverRupeeShuffle === 'anywhere')
  );
}

function silverPuzzles(world: World) {
  const puzzles = new Map<Item, string>();
  for (const [id, item] of world.checkItems) {
    if (world.locations.has(id) && ItemHelpers.isSilverRupee(item) && !puzzles.has(item))
      puzzles.set(item, id);
  }
  return [...puzzles].map(([rupee, location]) => ({
    location, rupee, pouch: itemByID(rupee.id.replace('RUPEE_SILVER_', 'POUCH_SILVER_')),
  }));
}

function dungeonItemsForWorld(world: World, settings: Settings): Record<string, Item[]> {
  if (!world.roomExchanges) {
    if (settings.erDungeons === 'none')
      return DUNGEON_ITEMS;
    // Without mixed rooms, each tower shares its placement pool with its other half.
    return {
      ...DUNGEON_ITEMS,
      Ganon: [...DUNGEON_ITEMS.Ganon, Items.OOT_MAP_TOWER],
      ST: [...DUNGEON_ITEMS.ST, Items.MM_MAP_IST],
    };
  }
  if (settings.silverRupeeShuffle !== 'ownDungeon' || !world.roomExchanges.length)
    return MIXED_DUNGEON_ITEMS;

  const homes = new Map<string, string>();
  for (const [dungeon, locations] of Object.entries(world.dungeons)) {
    for (const id of locations)
      homes.set(id, dungeon);
  }
  const targets = new Map<Item, string>();
  for (const { location, rupee, pouch } of silverPuzzles(world)) {
    const home = homes.get(location);
    if (home) {
      targets.set(rupee, home);
      targets.set(pouch, home);
    }
  }
  const result: Record<string, Item[]> = {};
  for (const [dungeon, items] of Object.entries(MIXED_DUNGEON_ITEMS)) {
    result[dungeon] ??= [];
    for (const item of items)
      (result[targets.get(item) ?? dungeon] ??= []).push(item);
  }
  return result;
}

export function dungeonSpareSlots(world: World, slots: ReadonlySet<string>, settings: Settings, pool: PlayerItems, player: number) {
  const allowance = new Map<Item, number>();
  for (const keys of homeKeys.values()) {
    for (const item of [keys.key, keys.ring, keys.boss])
      if (item)
        allowance.set(item, staysInDungeon(item, settings) ? 0 : Infinity);
  }
  for (const [id, original] of world.checkItems) {
    const item = original === Items.MM_SMALL_KEY_ST && world.dungeons.IST.has(id) ? Items.MM_SMALL_KEY_IST : original;
    if (allowance.has(item) && world.locations.has(id) && !slots.has(id))
      allowance.set(item, allowance.get(item)! + 1);
  }
  const spare = new Map<string, number>();
  const cost = (item: Item) => {
    if (ItemHelpers.isDungeonStrayFairy(item) && settings.strayFairyChestShuffle === 'anywhere' && settings.strayFairyOtherShuffle === 'anywhere')
      return 0;
    return staysInDungeon(item, settings) ? pool.get(makePlayerItem(item, player)) ?? 0 : 0;
  };
  const sharedStoneTower = ST_SHARED_ITEMS.reduce((total, item) => total + cost(item), 0);
  for (const [dungeon, items] of Object.entries(MIXED_DUNGEON_ITEMS)) {
    let count = [...(world.dungeons[dungeon] ?? [])].filter(id => slots.has(id)).length;
    for (const item of items)
      if (!allowance.has(item))
        count -= cost(item);
    spare.set(dungeon, count);
  }
  const puzzleCosts = new Map<string, number>();
  if (settings.silverRupeeShuffle === 'ownDungeon') {
    for (const { location, rupee, pouch } of silverPuzzles(world)) {
      const count = (pool.get(makePlayerItem(rupee, player)) ?? 0) + (pool.get(makePlayerItem(pouch, player)) ?? 0);
      puzzleCosts.set(location, count);
    }
  }
  return { spare, puzzleCosts, allowance, sharedStoneTower };
}

function normalDungeons(settings: Settings) {
  const dungeons: string[] = [];
  if (settings.games !== 'mm') {
    dungeons.push(...NORMAL_DUNGEONS_OOT);
  }
  if (settings.games !== 'oot') {
    dungeons.push(...NORMAL_DUNGEONS_MM);
  }
  return dungeons;
}

const removeItemPools = (pools: ItemPools, item: PlayerItem) => {
  const keys = ['extra', 'required', 'nice', 'junk', 'nothing'] as const;
  for (const key of keys) {
    const items = pools[key];
    if (items.has(item)) {
      countMapRemove(items, item);
      return;
    }
  }
};

type SolverState = {
  startingItems: PlayerItems;
  items: ItemPlacement;
  pools: ItemPools;
  criticalRenewables: Set<PlayerItem>;
  placedCount: number;
};

const cloneState = (state: SolverState) => {
  return {
    startingItems: new Map(state.startingItems),
    items: new Map(state.items),
    pools: {
      extra: new Map(state.pools.extra),
      required: new Map(state.pools.required),
      nice: new Map(state.pools.nice),
      junk: new Map(state.pools.junk),
      nothing: new Map(state.pools.nothing),
    },
    criticalRenewables: new Set(state.criticalRenewables),
    placedCount: state.placedCount,
  };
};

type LogicPassSolverState = {
  fixedLocations: Set<Location>;
  worlds: World[];
  settings: Settings;
  random: Random;
  monitor: Monitor;
  pool: PlayerItems;
  renewableJunks: PlayerItems;
  startingItems: PlayerItems;
  itemProperties: ItemProperties;
  plandoLocations: Map<Location, PlayerItem>;
};

function makeItemPools(input: LogicPassSolverState) {
  const pools: ItemPools = { extra: new Map, required: new Map, nice: new Map, junk: new Map, nothing: new Map };
  const junkDistribution: PlayerItems = new Map;
  for (const [pi, amount] of input.pool.entries()) {
    const junk = input.itemProperties.junk.has(pi.item);

    if (pi.item === Items.NOTHING) {
      pools.nothing.set(pi, amount);
    } else if (ItemHelpers.isNamedTriforce(pi.item)) {
      pools.extra.set(pi, amount);
    } else if (ItemHelpers.isItemMajor(pi.item)) {
      if (junk && ItemHelpers.isItemConsumable(pi.item)) {
        const renewableCount = input.renewableJunks.get(pi) || 0;
        const junkCount = amount - renewableCount;

        if (renewableCount) {
          pools.required.set(pi, renewableCount);
        }
        if (junkCount) {
          pools.junk.set(pi, junkCount);
          junkDistribution.set(pi, junkCount);
        }
      } else {
        pools.required.set(pi, amount);
      }
    } else if (junk) {
      pools.junk.set(pi, amount);
      junkDistribution.set(pi, amount);
    } else {
      pools.nice.set(pi, amount);
    }
  }

  for (const [pi, count] of input.startingItems.entries()) {
    if (ItemHelpers.isItemUnlimitedStarting(pi.item))
      continue;
    for (let i = 0; i < count; ++i) {
      removeItemPools(pools, pi);
    }
  }
  return { pools, junkDistribution };
}

export function seedCapacity(input: LogicPassSolverState, pools = makeItemPools(input).pools) {
  let checks = 0;
  let items = 0;
  let reserved = 0;
  const junk = new Set(input.settings.junkLocations);
  if (!input.settings.shuffleMasterSword && mustStartWithMasterSword(input.settings))
    junk.add('OOT Temple of Time Master Sword');
  for (const pool of [pools.required, pools.nice, pools.extra])
    for (const amount of pool.values())
      items += amount;
  for (const [player, world] of input.worlds.entries()) {
    for (const id of world.locations) {
      const loc = makeLocation(id, player);
      if (input.fixedLocations.has(loc))
        continue;
      checks++;
      const planned = input.plandoLocations.get(loc);
      if (planned && planned.item !== Items.NOTHING && !input.itemProperties.junk.has(planned.item))
        items++;
      else if (planned || junk.has(id))
        reserved++;
    }
  }
  return { checks, items, reserved, overflow: Math.max(0, items + reserved - checks) };
}

class LogicPassSolver {
  private worlds: World[];
  private readonly dungeonItems: Record<string, Item[]>[];
  private monitor: Monitor;
  private pathfinder!: Pathfinder;
  private junkDistribution!: PlayerItems;
  private locations!: Location[];
  private state: SolverState;
  private pathfinderState: PathfinderState;
  private modeValidate = false;
  private attempts = 0;
  private attemptsMax = 100;

  constructor(
    private readonly input: LogicPassSolverState,
  ) {
    this.monitor = this.input.monitor;
    this.worlds = this.input.worlds.map(x => cloneWorld(x));
    this.dungeonItems = this.worlds.map(world => dungeonItemsForWorld(world, input.settings));
    this.locations = this.worlds.map((x, i) => [...x.locations].map(l => makeLocation(l, i))).flat();
    const { pools, junkDistribution } = makeItemPools(input);
    const { overflow } = seedCapacity(input, pools);
    if (overflow > 0)
      throw new Error('This layout needs ' + overflow + (overflow === 1 ? ' more check.' : ' more checks.') + ' Enable more shuffles or remove items.');
    this.junkDistribution = junkDistribution;
    this.state = {
      startingItems: new Map(this.input.startingItems),
      items: new Map,
      pools,
      criticalRenewables: new Set,
      placedCount: 0,
    }
    this.pathfinder = new Pathfinder(this.worlds, this.input.settings, this.state.startingItems);
    this.pathfinderState = this.pathfinder.run(null, { recursive: true });
  }

  private retry(cb: () => void, retries = this.attemptsMax) {
    const stateBackup = cloneState(this.state);

    for (;;) {
      try {
        cb();
        return;
      } catch (e) {
        this.monitor.debug((e as Error).stack!);
        if (e instanceof LogicError && retries > 0 && this.attempts < this.attemptsMax) {
          retries--;
          this.attempts++;
          this.state = cloneState(stateBackup);
          this.pathfinder = new Pathfinder(this.worlds, this.input.settings, this.state.startingItems);
          this.monitor.log(`Logic: Solver (attempt ${this.attempts + 1})`);
          continue;
        } else {
          throw e;
        }
      }
    }
  }

  validate() {
    this.modeValidate = true;
    this.monitor = new Monitor({ onLog: () => {} });
    this.attemptsMax = 10;
    return this.run();
  }

  run() {
    this.monitor.log(`Logic: Solver`);

    /* Place plando items */
    this.placePlando();

    /* Place junk into junkLocations */
    this.placeJunkLocations();

    /* Fix vanilla items */
    this.fixItems();

    const { settings } = this.input;
    if (this.modeValidate && !settings.preCompletedDungeons) {
      const start = this.pathfinder.run(this.pathfinderState, { recursive: true, items: this.state.items });
      if (!start.goal && ![...start.locations].some(loc => !this.state.items.has(loc)))
        throw new LogicSeedError('No reachable locations for the first progression item');
    }

    if (settings.logic !== 'none' && (settings.smallKeyShuffleOot === 'vanilla' || settings.smallKeyShuffleMm === 'vanilla') &&
        !this.pathfinder.checkDoorProgression(this.state.items, this.input.pool))
      throw new LogicError('Fixed small keys cannot guarantee progression for every door choice');

    /* Place dungeon rewards (when set to dungeon locs) */
    if (['dungeons', 'dungeonsLimited'].includes(this.input.settings.dungeonRewardShuffle)) {
      this.retry(() => {
        this.placeDungeonRewardsInDungeons();
      });
    }

    /* Place semi-shuffled items */
    this.retry(() => {
      this.placeSemiShuffled();
    });

    /* Handle dungeon items */
    const allDungeons = new Set(this.worlds.map(x => Object.keys(x.dungeons)).flat());
    if (this.input.settings.erDoors !== 'none') {
      this.retry(() => {
        for (const dungeon of allDungeons) {
          try {
            this.retry(() => this.fixDungeon(dungeon), 4);
          } catch (err) {
            if ((this.input.settings.erDoors === 'ownDungeon' || this.input.settings.erDoors === 'mixedDungeons') && err instanceof LogicSeedError)
              throw new DungeonPlacementError(dungeon, err.message);
            throw err;
          }
        }
        if (allDungeons.has('ST') && this.worlds.some(world => world.roomExchanges))
          this.retry(() => this.fixDungeon('ST', true), 4);
      }, 4);
    } else {
      for (const dungeon of allDungeons)
        this.retry(() => this.fixDungeon(dungeon));
    }

    /* Handle pre-completed dungeons */
    this.preCompleteDungeons();

    if (settings.erDoors !== 'none' && settings.logic === 'allLocations' &&
        (settings.smallKeyShuffleOot === 'anywhere' || settings.smallKeyShuffleMm === 'anywhere'))
      this.retry(() => this.placeSmallKeysAnywhere(), 4);

    /* Place required items */
    if (this.input.settings.logic !== 'none') {
      this.retry(() => {
        this.pathfinderState = this.pathfinder.run(null, { recursive: true });

        for (;;) {
          /* Pathfind */
          this.pathfinderState = this.pathfinder.run(this.pathfinderState, { recursive: true, items: this.state.items });

          let goal = true;
          if (this.input.settings.logic === 'allLocations') {
            if (this.pathfinderState.locations.size !== this.locations.length) {
              goal = false;
            }
          }

          if (goal) {
            if (this.input.settings.goal === 'triforce3') {
              goal = this.pathfinderState.ganonMajora;
            } else {
              goal = this.pathfinderState.goal;
            }
          }

          if (goal) {
            break;
          }

          /* We need to place a required item */
          this.randomPlace(this.state.pools.required);
        }
      });
    }

    /* At this point we have a beatable game */
    this.fillAll();

    if (this.input.settings.logic !== 'none' && !this.modeValidate) {
      const replay = this.pathfinder.run(null, { recursive: true, items: this.state.items });
      const goal = this.input.settings.goal === 'triforce3' ? replay.ganonMajora : replay.goal;
      if (!goal || (this.input.settings.logic === 'allLocations' && replay.locations.size !== this.locations.length))
        throw new LogicSeedError('Door progression failed with the final item placements');
    }

    return { items: this.state.items, startingItems: this.state.startingItems, worlds: this.worlds };
  }

  private placePlando() {
    for (const [loc, pi] of this.input.plandoLocations) {
      this.place(loc, pi);
    }
  }

  private fixItems() {
    for (const loc of this.input.fixedLocations.values()) {
      const locD = locationData(loc);
      const world = this.worlds[locD.world as number];
      const item = world.checkItems.get(locD.id)!;
      const pi = makePlayerItem(item, locD.world as number);
      this.place(loc, pi);
    }
  }

  private getSpheres() {
    let spheres = new Map<Location, number>;
    let sphereId = 1;
    let pathfinderState: PathfinderState | null = null;

    for (;;) {
      pathfinderState = this.pathfinder.run(pathfinderState, { items: this.state.items });
      if (!pathfinderState.newLocations.size) {
        break;
      }
      for (const l of pathfinderState.newLocations) {
        spheres.set(l, sphereId);
      }
      sphereId++;
    }

    return spheres;
  }

  private placeExtra() {
    this.placeNamedTriforce();
  }

  private placeNamedTriforceWorld(worldId: number | 'all') {
    let locs: Map<Location, number>;
    if (this.input.settings.logic !== 'none') {
      locs = this.getSpheres();
    } else {
      locs = new Map(this.locations.map(x => [x, 1] as const));
    }
    locs = new Map(Array.from(locs.entries()).filter(x => (worldId === 'all' || locationData(x[0]).world === worldId) && !this.state.items.has(x[0])));
    const medianSphere = Array.from(locs.values()).sort((a, b) => a - b)[Math.floor(locs.size / 2)];
    const underMedian = Array.from(locs.keys()).filter(x => locs.get(x)! < medianSphere);
    for (const l of underMedian) {
      locs.delete(l);
    }
    let locsArray = shuffle(this.input.random, countMapArray(locs));
    const triforces = [
      makePlayerItem(Items.SHARED_TRIFORCE_POWER, worldId),
      makePlayerItem(Items.SHARED_TRIFORCE_COURAGE, worldId),
      makePlayerItem(Items.SHARED_TRIFORCE_WISDOM, worldId),
    ];

    for (;;) {
      const candidates = shuffle(this.input.random, triforces);
      let pi: PlayerItem | undefined;
      for (;;) {
        pi = candidates.pop();
        if (!pi)
          break;
        if (this.state.pools.extra.has(pi))
          break;
      }
      if (!pi)
        break;
      const l = locsArray.pop();
      if (!l)
        throw new LogicSeedError('Failed to place extra triforce');
      const locWorld = locationData(l).world!;
      const region = this.worlds[locWorld].regions[locationData(l).id];
      if (region !== 'NONE') {
        locsArray = locsArray.filter(x => locationData(x).world !== locWorld || this.worlds[locWorld].regions[locationData(x).id] !== region);
      }
      this.place(l, pi);
      removeItemPools(this.state.pools, pi);
    }
  }

  private placeNamedTriforce() {
    if (this.input.settings.goal !== 'triforce3')
      return;

    this.retry(() => {
      if (this.input.settings.triforceSharedMulti) {
        this.placeNamedTriforceWorld('all');
      } else {
        for (let worldId = 0; worldId < this.worlds.length; ++worldId) {
          this.placeNamedTriforceWorld(worldId);
        }
      }
    });
  }

  private fixDungeon(dungeon: string, sharedStoneTower = false) {
    const { settings } = this.input;

    const pool = countMapCombine(this.state.pools.required, this.state.pools.nice);

    for (let player = 0; player < settings.players; ++player) {
      const world = this.worlds[player];
      if ((dungeon === 'Tower' || dungeon === 'IST') && !world.roomExchanges)
        continue;
      let locationIds = world.dungeons[dungeon];
      if (dungeon === 'ST' && (!world.roomExchanges || sharedStoneTower)) {
        locationIds = new Set([...locationIds, ...world.dungeons['IST']]);
      }
      const items = sharedStoneTower ? ST_SHARED_ITEMS : this.dungeonItems[player][dungeon];
      for (const item of items) {
        const playerItem = makePlayerItem(item, player);
        if (!staysInDungeon(item, settings))
          continue;

        /* The Ganon boss key keeps its original Castle + Tower placement pool. */
        const ids = dungeon === 'Ganon' && (!world.roomExchanges || ItemHelpers.isGanonBossKey(item))
          ? [...locationIds, ...world.dungeons.Tower] : [...locationIds];
        const locations = new Set(ids.map(x => makeLocation(x, player)));

        /* How much of each type of items do we need to place */
        let count = pool.get(playerItem) || 0;
        if (ItemHelpers.isDungeonStrayFairy(item)) {
          if (settings.strayFairyChestShuffle === 'anywhere') {
            for (const l of locations) {
              if (isLocationChestFairy(world, l)) {
                count--;
              }
            }
          }

          if (settings.strayFairyOtherShuffle === 'anywhere') {
            for (const l of locations) {
              if (isLocationOtherFairy(world, l)) {
                count--;
              }
            }
          }
        }
        const countRemaining = (pool.get(playerItem) || 0) - count;

        while (pool.get(playerItem)! > countRemaining) {
          this.randomAssumed(pool, { restrictedLocations: locations, forcedItem: playerItem });
          removeItemPools(this.state.pools, playerItem);
        }
        if (count > 0 && ItemHelpers.isSmallKey(item) &&
            (settings.logic === 'allLocations' || (settings.logic === 'beatable' && settings.erDoors !== 'none')) &&
            !this.pathfinder.checkKeyPlacement(this.state.items, pool, player, item))
          throw new LogicSeedError(`Spending ${item.id} could lock progression`);
      }
    }
  }

  private placeSmallKeysAnywhere() {
    const { settings } = this.input;
    for (const key of [...this.state.pools.required.keys()]) {
      const { item, player } = key;
      const anywhere = (ItemHelpers.isSmallKeyRegularOot(item) && settings.smallKeyShuffleOot === 'anywhere') ||
        (ItemHelpers.isSmallKeyRegularMm(item) && settings.smallKeyShuffleMm === 'anywhere');
      if (!anywhere || player === 'all')
        continue;
      this.retry(() => {
        const pool = countMapCombine(this.state.pools.required, this.state.pools.nice);
        while (pool.has(key)) {
          this.randomAssumed(pool, { forcedItem: key });
          removeItemPools(this.state.pools, key);
        }
        if (!this.pathfinder.checkKeyPlacement(this.state.items, pool, player, item))
          throw new LogicSeedError(`Spending ${item.id} could lock progression`);
      }, 4);
    }
  }

  private tryJunk(locations: Iterable<Location>) {
    for (const l of locations) {
      const item = this.state.items.get(l);
      if (item) {
        if (this.input.itemProperties.junk.has(item.item)) {
          continue;
        }
        if (this.input.fixedLocations.has(l)) {
          continue;
        }
        if (ItemHelpers.isDungeonStrayFairy(item.item) && this.input.settings.strayFairyChestShuffle !== 'anywhere' && this.input.settings.strayFairyOtherShuffle !== 'anywhere') {
          continue;
        }

        /* Add to starting items */
        countMapAdd(this.state.startingItems, item, 1);
        this.state.items.delete(l);
        this.state.placedCount--;
      }
    }

    this.fillJunk(locations);
  }

  private selectPreCompletedDungeonsItem(worldId: number, items: PlayerItems, count: number, group: Set<Item>) {
    const world = this.worlds[worldId];
    const dungeons = shuffle(this.input.random, normalDungeons(this.input.settings));

    while (dungeons.length) {
      const stoneCount = Array.from(items.keys()).filter(x => group.has(x.item)).length;
      if (stoneCount >= count) {
        break;
      }
      const dungeon = dungeons.pop()!;
      if (world.preCompleted.has(dungeon)) {
        continue;
      }
      const d = [dungeon];
      if (dungeon === 'ST') {
        d.push('IST');
      }
      const locNames = d.map(x => Array.from(world.dungeons[x])).flat();
      const locItems = locNames.map(x => makeLocation(x, worldId)).map(x => this.state.items.get(x)!).filter(x => x);
      if (!locItems.some(x => group.has(x.item))) {
        continue;
      }
      world.preCompleted.add(dungeon);
      for (const locItem of locItems) {
        countMapAdd(items, locItem, 1);
      }
    }
  }

  private selectPreCompletedDungeonsMajor(worldId: number) {
    const world = this.worlds[worldId];
    let dungeons = shuffle(this.input.random, normalDungeons(this.input.settings));

    while (dungeons.length) {
      if (world.preCompleted.size >= this.input.settings.preCompletedDungeonsMajor) {
        break;
      }
      const dungeon = dungeons.pop()!;
      if (world.preCompleted.has(dungeon)) {
        continue;
      }
      world.preCompleted.add(dungeon);
    }
  }

  private selectPreCompletedDungeons() {
    for (let worldId = 0; worldId < this.worlds.length; ++worldId) {
      const items: PlayerItems = new Map;
      this.selectPreCompletedDungeonsItem(worldId, items, this.input.settings.preCompletedDungeonsStones, ItemGroups.STONES);
      this.selectPreCompletedDungeonsItem(worldId, items, this.input.settings.preCompletedDungeonsMedallions, ItemGroups.MEDALLIONS);
      this.selectPreCompletedDungeonsItem(worldId, items, this.input.settings.preCompletedDungeonsRemains, ItemGroups.REMAINS);
      this.selectPreCompletedDungeonsMajor(worldId);
    }
  }

  private preCompleteDungeons() {
    if (!this.input.settings.preCompletedDungeons)
      return;

    this.selectPreCompletedDungeons();

    for (let worldId = 0; worldId < this.worlds.length; ++worldId) {
      const WISPS: Record<string, string> = {
        'Water': 'OOT_WISP_CLEAR_STATE_LAKE',
        'WF': 'MM_WISP_CLEAR_STATE_WOODFALL',
        'SH': 'MM_WISP_CLEAR_STATE_SNOWHEAD',
        'GB': 'MM_WISP_CLEAR_STATE_GREAT_BAY',
        'IST': 'MM_WISP_CLEAR_STATE_IKANA',
      };

      const world = this.worlds[worldId];
      const dungeons = [...world.preCompleted];
      if (dungeons.includes('ST')) {
        dungeons.push('IST');
      }
      const hall = world.areas[towerStairs]?.dungeon;
      if (world.roomExchanges && hall && dungeons.includes(hall))
        throw new LogicSeedError("Ganon's Tower entrance is inside a pre-completed dungeon");
      world.roomPresets = preCompleteRoomEvents(world, dungeons);
      let locNames = dungeons.map(x => Array.from(world.dungeons[x])).flat();
      const locs = locNames.map(x => makeLocation(x, worldId));
      const areas = Object.keys(world.areas).filter(x => dungeons.includes(world.areas[x].dungeon || ''));
      const areasBoss = areas.filter(x => world.areas[x].boss);

      /* Get every item and fill with junk */
      this.tryJunk(locs);

      /* Fetch remaining items */
      const items = locs.map(x => this.state.items.get(x)!).filter(x => x);

      /* Handle Oath to Order */
      const LOCS_OATH = [
        'MM Woodfall Temple Boss',
        'MM Snowhead Temple Boss',
        'MM Great Bay Temple Boss',
        'MM Stone Tower Temple Inverted Boss',
      ];
      if (LOCS_OATH.some(x => locNames.includes(x))) {
        const oathLoc = makeLocation('MM Oath to Order', worldId);
        this.tryJunk([oathLoc]);
      }

      /* Handle MM Great Fairies */
      const fairies = [
        [Items.MM_STRAY_FAIRY_WF, 'MM Woodfall Great Fairy'],
        [Items.MM_STRAY_FAIRY_SH ,'MM Snowhead Great Fairy'],
        [Items.MM_STRAY_FAIRY_GB, 'MM Great Bay Great Fairy'],
        [Items.MM_STRAY_FAIRY_ST, 'MM Ikana Great Fairy'],
      ] as const;
      const greatFairyLocs = new Set<Location>;
      for (const [item, fairy] of fairies) {
        for (const pi of items) {
          if (pi.item === item) {
            const loc = makeLocation(fairy, pi.player as number);
            greatFairyLocs.add(loc);
          }
        }
      }
      this.tryJunk(greatFairyLocs);

      /* Handle boss events */
      if (this.input.settings.regionState === 'dungeonBeaten') {
        for (const d of dungeons) {
          const wisp = WISPS[d];
          if (wisp) {
            world.areas['OOT SPAWN'].events[wisp] = exprTrue();
          }
        }
      }

      /* Handle boss souls */
      const BOSSES = [
        ['OOT Deku Tree Boss', Items.OOT_SOUL_BOSS_QUEEN_GOHMA],
        ['OOT Dodongo Cavern Boss', Items.OOT_SOUL_BOSS_KING_DODONGO],
        ['OOT Jabu-Jabu Boss', Items.OOT_SOUL_BOSS_BARINADE],
        ['OOT Forest Temple Boss', Items.OOT_SOUL_BOSS_PHANTOM_GANON],
        ['OOT Fire Temple Boss', Items.OOT_SOUL_BOSS_VOLVAGIA],
        ['OOT Water Temple Boss', Items.OOT_SOUL_BOSS_MORPHA],
        ['OOT Spirit Temple Boss', Items.OOT_SOUL_BOSS_TWINROVA],
        ['OOT Shadow Temple Boss', Items.OOT_SOUL_BOSS_BONGO_BONGO],
        ['MM Woodfall Temple Boss', Items.MM_SOUL_BOSS_ODOLWA],
        ['MM Snowhead Temple Boss', Items.MM_SOUL_BOSS_GOHT],
        ['MM Great Bay Temple Boss', Items.MM_SOUL_BOSS_GYORG],
        ['MM Stone Tower Temple Boss', Items.MM_SOUL_BOSS_TWINMOLD],
      ] as const;

      for(const [loc, soul] of BOSSES) {
        if(areasBoss.includes(loc)) {
          const pi = makePlayerItem(soul, worldId);
          const amount = this.state.pools.required.get(pi) || 0;
          countMapRemove(this.state.pools.required, pi, amount);
          countMapAdd(this.state.startingItems, pi, amount);
        }
      }

      /* Handle small keys and silver rupees */
      const KEYS_SILVER_RUPEES = [
        ['DT', [Items.OOT_SMALL_KEY_DT, Items.OOT_KEY_RING_DT, Items.OOT_BOSS_KEY_DT]],
        ['DC', [Items.OOT_SMALL_KEY_DC, Items.OOT_KEY_RING_DC, Items.OOT_BOSS_KEY_DC, Items.OOT_RUPEE_SILVER_DC, Items.OOT_POUCH_SILVER_DC]],
        ['JJ', [Items.OOT_SMALL_KEY_JJ, Items.OOT_KEY_RING_JJ, Items.OOT_BOSS_KEY_JJ]],
        ['Forest', [Items.OOT_SMALL_KEY_FOREST, Items.OOT_KEY_RING_FOREST, Items.OOT_BOSS_KEY_FOREST]],
        ['Fire', [Items.OOT_SMALL_KEY_FIRE, Items.OOT_KEY_RING_FIRE, Items.OOT_BOSS_KEY_FIRE]],
        ['Water', [Items.OOT_SMALL_KEY_WATER, Items.OOT_KEY_RING_WATER, Items.OOT_BOSS_KEY_WATER]],
        ['Shadow', [Items.OOT_SMALL_KEY_SHADOW, Items.OOT_KEY_RING_SHADOW, Items.OOT_BOSS_KEY_SHADOW,
            Items.OOT_RUPEE_SILVER_SHADOW_SCYTHE, Items.OOT_POUCH_SILVER_SHADOW_SCYTHE,
            Items.OOT_RUPEE_SILVER_SHADOW_PIT,    Items.OOT_POUCH_SILVER_SHADOW_PIT,
            Items.OOT_RUPEE_SILVER_SHADOW_SPIKES, Items.OOT_POUCH_SILVER_SHADOW_SPIKES,
            Items.OOT_RUPEE_SILVER_SHADOW_BLADES, Items.OOT_POUCH_SILVER_SHADOW_BLADES
          ]
        ],
        ['Spirit', [Items.OOT_SMALL_KEY_SPIRIT, Items.OOT_KEY_RING_SPIRIT, Items.OOT_BOSS_KEY_SPIRIT,
            Items.OOT_RUPEE_SILVER_SPIRIT_CHILD,    Items.OOT_POUCH_SILVER_SPIRIT_CHILD,
            Items.OOT_RUPEE_SILVER_SPIRIT_SUN,      Items.OOT_POUCH_SILVER_SPIRIT_SUN,
            Items.OOT_RUPEE_SILVER_SPIRIT_BOULDERS, Items.OOT_POUCH_SILVER_SPIRIT_BOULDERS,
            Items.OOT_RUPEE_SILVER_SPIRIT_LOBBY,    Items.OOT_POUCH_SILVER_SPIRIT_LOBBY,
            Items.OOT_RUPEE_SILVER_SPIRIT_ADULT,    Items.OOT_POUCH_SILVER_SPIRIT_ADULT
          ]
        ],
        ['WF', [Items.MM_SMALL_KEY_WF, Items.MM_KEY_RING_WF, Items.MM_BOSS_KEY_WF]],
        ['SH', [Items.MM_SMALL_KEY_SH, Items.MM_KEY_RING_SH, Items.MM_BOSS_KEY_SH]],
        ['GB', [Items.MM_SMALL_KEY_GB, Items.MM_KEY_RING_GB, Items.MM_BOSS_KEY_GB]],
        ['ST', [Items.MM_SMALL_KEY_ST, Items.MM_KEY_RING_ST, Items.MM_BOSS_KEY_ST]],
        ['IST', [Items.MM_SMALL_KEY_IST, Items.MM_KEY_RING_IST]],
      ] as const;

      for(const [d, keys_sr] of KEYS_SILVER_RUPEES) {
        if(dungeons.includes(d)) {
          for(const k of keys_sr) {
            const pi = makePlayerItem(k, worldId);
            const amount = this.state.pools.required.get(pi) || 0;
            countMapRemove(this.state.pools.required, pi, amount);
            countMapAdd(this.state.startingItems, pi, amount);
          }
        }
      }
    }

    if (this.worlds.some(w => w.roomExchanges?.length && w.preCompleted.size)) {
      const { required, nice, extra } = this.state.pools;
      let needed = 0;
      for (const pool of [required, nice, extra])
        for (const count of pool.values()) needed += count;
      const available = this.locations.length - this.state.items.size;
      if (needed > available)
        throw new PreCompletionCapacityError(this.worlds.map(w => w.preCompleted), needed - available);
    }

    /* We need to reset the pathfinder as we changed the starting items and the world */
    this.pathfinder = new Pathfinder(this.worlds, this.input.settings, this.state.startingItems);
    this.pathfinderState = this.pathfinder.run(null, { recursive: true });
  }

  private placeSemiShuffled() {
    const assumedPool = countMapCombine(this.state.pools.required, this.state.pools.nice);
    const pool = countMapArray(assumedPool);
    let songLocations: Location[] = [];
    let rewardsLocations: Location[] = [];
    let items: PlayerItem[] = [];

    if (this.input.settings.songs === 'songLocations') {
      const songs = pool.filter(x => ItemHelpers.isSong(x.item));
      songLocations = this.worlds.map((x, i) => [...x.songLocations].map(l => makeLocation(l, i))).flat();
      items = [ ...items, ...songs ];
    }

    if (this.input.settings.dungeonRewardShuffle === 'dungeonBlueWarps') {
      const rewards = pool.filter(x => ItemHelpers.isDungeonReward(x.item));
      rewardsLocations = this.worlds.map((x, i) => [...x.warpLocations].map(l => makeLocation(l, i))).flat();
      items = [ ...items, ...rewards ];
    }

    const locations = [...songLocations, ...rewardsLocations];

    if (items.length > locations.length) {
      throw new Error(`Not enough locations for songs/dungeon rewards`);
    }

    /* Place items */
    items = shuffle(this.input.random, items);
    for (;;) {
      /* Get an item */
      const item = items.pop();
      if (!item) {
        break;
      }

      /* Get the player */
      const player = item.player;

      /* Get available locations */
      let restrictedLocations: Location[];
      if (ItemHelpers.isSong(item.item)) {
        restrictedLocations = songLocations;
      } else {
        restrictedLocations = rewardsLocations;
      }

      const playerLocs = restrictedLocations.filter(x => locationData(x).world === player);

      /* Place the item */
      this.randomAssumed(assumedPool, { restrictedLocations: new Set(playerLocs), forcedItem: item });
      removeItemPools(this.state.pools, item);
    }

    /* Fill extra locations with junk */
    this.fillJunk(locations);
  }

  private placeDungeonRewardsInDungeons() {
    const allDungeons: Set<string>[] = [];
    for (let i = 0; i < this.input.settings.players; ++i) {
      let dungeons: string[] = [];
      if (this.input.settings.games !== 'mm') {
        dungeons = [...dungeons, ...REWARDS_DUNGEONS_OOT];
      }
      if (this.input.settings.games !== 'oot' && !this.input.settings.erPiratesWorld) {
        dungeons = [...dungeons, ...REWARDS_DUNGEONS_MM];
      }
      if (this.input.settings.games !== 'oot' && this.input.settings.erPiratesWorld) {
        dungeons = [...dungeons, ...REWARDS_DUNGEONS_MM_2];
      }
      allDungeons.push(new Set(dungeons));
    }

    const rewards = shuffle(this.input.random, countMapArray(this.state.pools.required)
      .filter(x => ItemHelpers.isDungeonReward(x.item)));

    for (const reward of rewards) {
      let candidates = allDungeons.flatMap((x, i) => [...x].map(y => ({ player: i, dungeon: y })));
      candidates = shuffle(this.input.random, candidates);
      const pool = countMapCombine(this.state.pools.required);
      let error: LogicSeedError | null = null;

      /* If it's limited - filter dungeons that already have rewards (plando?) */
      if (this.input.settings.dungeonRewardShuffle === 'dungeonsLimited') {
        let validCandidates: typeof candidates = [];
        for (const c of candidates) {
          const world = this.worlds[c.player];
          const locations = Array.from(world.dungeons[c.dungeon]).map(x => makeLocation(x, c.player));
          let valid = true;
          for (const l of locations) {
            const pi = this.state.items.get(l);
            if (pi && ItemHelpers.isDungeonReward(pi.item)) {
              valid = false;
              break;
            }
          }
          if (valid) {
            validCandidates.push(c);
          }
        }
        candidates = validCandidates;
      }

      for (;;) {
        if (!candidates.length) {
          throw new LogicSeedError(`No valid candidates for ${reward.item}`);
        }
        const c = candidates.pop()!;
        const { player, dungeon } = c;
        const world = this.worlds[player];
        /* We have a reward and a dungeon - try to place it */
        let rawLocations = world.dungeons[dungeon];
        if (dungeon === 'ST') {
          rawLocations = new Set([...rawLocations, ...world.dungeons['IST']]);
        }

        /* Exclude song locs in non-songsanity */
        if (this.input.settings.songs === 'songLocations') {
          rawLocations = new Set([...rawLocations].filter(x => !world.songLocations.has(x)));
        }

        const locations = new Set([...rawLocations].map(x => makeLocation(x, player)));
        error = null;
        try {
          this.randomAssumed(pool, { restrictedLocations: locations, forcedItem: reward });
        } catch (err) {
          if (err instanceof LogicSeedError) {
            error = err;
          } else {
            throw err;
          }
        }

        if (!error) {
          countMapRemove(this.state.pools.required, reward);
          break;
        }
      }
    }
  }

  private makePlayerLocations(locs: string[]) {
    const result: Location[] = [];
    for (let i = 0; i < this.input.settings.players; ++i) {
      result.push(...locs.map(x => makeLocation(x, i)));
    }
    return result;
  }

  private placeJunkLocations() {
    const { settings } = this.input;
    let locs = this.makePlayerLocations(settings.junkLocations).filter(x => this.locations.includes(x));
    if (!settings.shuffleMasterSword && mustStartWithMasterSword(settings)) {
      locs = [...locs, ...this.makePlayerLocations(['OOT Temple of Time Master Sword'])];
    }
    this.fillJunk(locs);
  }

  private randomPlace(pool: PlayerItems) {
    if (this.modeValidate) {
      this.forwardFill(pool);
    } else {
      this.randomAssumed(pool);
    }
  }

  private forwardFill(pool: PlayerItems) {
    /* Only used for validation, needs to be fast */
    const items = countMapArray(pool);
    let unplacedLocs = [...this.pathfinderState.locations].filter(x => !this.state.items.has(x));

    if (items.length === 0) {
      const unreachableLocs = this.locations.filter(x => !this.pathfinderState.locations.has(x));
      throw new LogicError(`Unreachable locations: ${unreachableLocs.join(', ')}`);
    }

    const availableLocsCount = unplacedLocs.length;
    if (availableLocsCount === 0)
      throw new LogicSeedError('No locations left to place items');

    /* Try to find an item that unlocks at least two locations */
    let item: PlayerItem | null = null;

    for (const candidate of VALIDATION_CRITICAL_ITEMS) {
      for (let playerId = 0; playerId < this.input.settings.players; ++playerId) {
        const pi = makePlayerItem(candidate, playerId);
        if (pool.has(pi)) {
          item = pi;
          break;
        }
      }
      if (item)
        break;
    }

    if (availableLocsCount < 5) {
      for (const pi of pool.keys()) {
        /* Ignore critical renewables right now */
        if (ItemHelpers.isItemCriticalRenewable(pi.item)) {
          continue;
        }

        /* Pathfind to see how many locations this item unlocks */
        const assumedItems: PlayerItems = new Map;
        assumedItems.set(pi, 1);
        const pathfindState = this.pathfinder.run(null, { recursive: true, items: this.state.items, assumedItems });
        const newAvailableLocsCount = [...pathfindState.locations].filter(x => !this.state.items.has(x)).length;
        const netGain = newAvailableLocsCount - availableLocsCount - 1;

        if (netGain > 0) {
          item = pi;
          break;
        }
      }
    }

    if (!item) {
      item = sample(this.input.random, items);
    }

    if (this.input.settings.logic === 'allLocations' && ItemHelpers.isItemCriticalRenewable(item.item) && !this.state.criticalRenewables.has(item)) {
      unplacedLocs = unplacedLocs.filter(x => isLocationRenewable(x));
    }

    if (unplacedLocs.length === 0) {
      throw new LogicSeedError(`No locations left to place items`);
    }

    const location = sample(this.input.random, unplacedLocs);
    this.place(location, item);
    countMapRemove(pool, item);
  }

  private randomAssumed(pool: PlayerItems, opts?: { restrictedLocations?: Set<Location>, forcedItem?: PlayerItem }) {
    const options = opts || {};

    /* Select a random item from the required pool */
    let requiredItem: PlayerItem | null = null
    if (options.forcedItem) {
      requiredItem = options.forcedItem;
    } else {
      const items = countMapArray(pool);
      if (items.length === 0) {
        const unreachableLocs = this.locations.filter(x => !this.pathfinderState.locations.has(x));
        throw new LogicError(`Unreachable locations: ${unreachableLocs.join(', ')}`);
      }
      requiredItem = sample(this.input.random, items);
    }

    /* Remove the selected item from the required pool */
    countMapRemove(pool, requiredItem);

    if (!this.tryPlaceAssumed(pool, requiredItem, options.restrictedLocations, true) &&
        !this.tryPlaceAssumed(pool, requiredItem, options.restrictedLocations, false))
      throw new LogicSeedError(`No reachable locations for item ${requiredItem.item.id}@${requiredItem.player}`);
  }

  private independentWorld(player: PlayerItem['player'], locations?: Set<Location>) {
    if (this.worlds.length === 1 || player === 'all' || !locations)
      return;
    for (const loc of locations)
      if (locationData(loc).world !== player)
        return;
    for (const [loc, item] of this.state.items)
      if ((item.player === player || item.player === 'all') && locationData(loc).world !== player)
        return;
    return player;
  }

  private tryPlaceAssumed(pool: PlayerItems, requiredItem: PlayerItem, restrictedLocations: Set<Location> | undefined, deferDoorChoices: boolean) {
    let unplacedLocs: Location[] = [];
    if (this.input.settings.logic !== 'beatable') {
      const { item, player } = requiredItem;
      const singleWorld = deferDoorChoices ? this.independentWorld(player, restrictedLocations) : undefined;
      const result = this.pathfinder.run(null, { recursive: true, items: this.state.items, assumedItems: pool, deferDoorChoices, singleWorld });
      let candidates = result.locations;
      if (ItemHelpers.isSmallKey(item) && result.ws.some((ws, i) =>
        (player === 'all' || player === i) && ws.pendingDoors.has(item) && (ws.items.get(item) ?? 0) > (ws.spentKeys.get(item) ?? 0)
      )) {
        const withKey = new Map(pool);
        countMapAdd(withKey, requiredItem);
        candidates = this.pathfinder.run(null, { recursive: true, items: this.state.items, assumedItems: withKey, deferDoorChoices, singleWorld }).locations;
      }

      if (this.attempts > 0 && this.input.settings.erDoors === 'mixedDungeons' &&
          restrictedLocations && ItemHelpers.isSmallKey(item) && pool.has(requiredItem)) {
        const earlyPool = new Map(pool);
        earlyPool.delete(requiredItem);
        const early = this.pathfinder.run(null, { recursive: true, items: this.state.items, assumedItems: earlyPool, deferDoorChoices, singleWorld });
        if ([...restrictedLocations].some(loc => !this.state.items.has(loc) && early.locations.has(loc)))
          candidates = early.locations;
      }

      unplacedLocs = [...candidates].filter(loc => !this.state.items.has(loc) &&
        (!restrictedLocations || restrictedLocations.has(loc)));
      if (this.input.settings.logic === 'allLocations' && ItemHelpers.isItemCriticalRenewable(item) && !this.state.criticalRenewables.has(requiredItem)) {
        unplacedLocs = unplacedLocs.filter(x => isLocationRenewable(x));
      }

      while (unplacedLocs.length) {
        const location = sample(this.input.random, unplacedLocs);
        if (!result.locations.has(location)) {
          const items = new Map(this.state.items);
          items.set(location, requiredItem);
          const trial = this.pathfinder.run(null, { recursive: true, items, assumedItems: pool });
          if (!trial.locations.has(location)) {
            unplacedLocs.splice(unplacedLocs.indexOf(location), 1);
            continue;
          }
        }
        this.place(location, requiredItem);
        return true;
      }
      return false;
    } else {
      if (restrictedLocations) {
        unplacedLocs = Array.from(restrictedLocations);
      } else {
        unplacedLocs = this.locations;
      }
      unplacedLocs = shuffle(this.input.random, unplacedLocs.filter(x => !this.state.items.has(x)));
      if (this.input.settings.erDoors !== 'none' && ItemHelpers.isSmallKey(requiredItem.item)) {
        const { locations } = this.pathfinder.run(null, { recursive: true, items: this.state.items, assumedItems: pool, deferDoorChoices });
        unplacedLocs.sort((a, b) => Number(locations.has(a)) - Number(locations.has(b)));
      }

      while (unplacedLocs.length) {
        const loc = unplacedLocs.pop()!;
        const newPlacement = new Map(this.state.items);
        newPlacement.set(loc, requiredItem);
        const result = this.pathfinder.run(null, {
          recursive: true, items: newPlacement, assumedItems: pool, deferDoorChoices,
          stopAtGoal: this.input.settings.goal !== 'triforce3',
        });
        let goal: boolean;
        if (this.input.settings.goal === 'triforce3') {
          goal = result.ganonMajora;
        } else {
          goal = result.goal;
        }
        if (goal) {
          this.place(loc, requiredItem);
          return true;
        }
      }

      return false;
    }
  }

  private fillAll() {
    /* Get all unplaced locs */
    let locs = this.locations.filter(x => !this.state.items.has(x));

    /* Fill using every pool */
    this.fill(locs, this.state.pools.required, true);
    this.placeExtra();
    this.fill(locs, this.state.pools.nice, true);
    this.fillJunk(locs);
  }

  private fillJunk(locs: Iterable<Location>) {
    /* Fill using the junk pool */
    this.fill(locs, this.state.pools.junk, false);

    /* Fill with the nothing pool */
    this.fill(locs, this.state.pools.nothing, false);

    /* Junk pool empty - fill with extra junk */
    locs = shuffle(this.input.random, Array.from(locs).filter(loc => !this.state.items.has(loc)));
    const junkDistribution = countMapArray(this.junkDistribution);
    const junkDistributionRenewable = countMapArray(this.junkDistribution).filter(x => !ItemHelpers.isItemMajor(x.item));
    for (const loc of locs) {
      const locD = locationData(loc);
      const junkPool = isLocationRenewable(loc) ? junkDistributionRenewable : junkDistribution;
      const item = sample(this.input.random, junkPool);
      this.place(loc, item);
    }
  }

  private fill(locs: Iterable<Location>, pool: PlayerItems, required: boolean) {
    const items = shuffle(this.input.random, countMapArray(pool));
    const locations = shuffle(this.input.random, Array.from(locs).filter(loc => !this.state.items.has(loc)));

    for (const item of items) {
      if (locations.length === 0) {
        if (required) {
          throw new Error('There are more items than places to put them. Try reducing the number of items or increasing the number of places where items can be placed (e.g. add more shuffles).');
        }
        break;
      }
      const loc = locations.pop()!;
      this.place(loc, item);
    }
  }

  private place(location: Location, item: PlayerItem) {
    const locD = locationData(location);
    const world = this.worlds[locD.world as number];
    if (!world.locations.has(locationData(location).id)) {
      throw new Error('Invalid Location: ' + location);
    }
    if (this.state.items.has(location)) {
      throw new Error('Location already placed: ' + location);
    }
    this.state.items.set(location, item);
    if (isLocationRenewable(location) && ItemHelpers.isItemCriticalRenewable(item.item)) {
      this.state.criticalRenewables.add(item);
    }

    this.state.placedCount++;
    this.monitor.setProgress(this.state.placedCount, this.locations.length);
  }
}

export function logicPassSolver(input: LogicPassSolverState) {
  const solver = new LogicPassSolver(input);
  return solver.run();
}

export function logicPassSolverValidate(input: LogicPassSolverState) {
  const solver = new LogicPassSolver(input);
  solver.validate();
}
