import type { Entrance, Game } from '@ootmm/data';
import type { Settings, CountMap, Region } from '@ootmm/core';
import type { PlayerItems, PlayerItem } from './items';
import type { ItemPlacement, Location } from './types';
import type { Analysis, AnalysisPath } from './analysis';
import type { RoomPreset, World } from './world';

import { hintLocations, CHECKS_BY_LOCATION, ENTRANCES, REGIONS } from '@ootmm/data';
import { Monitor, Random, sample, shuffle, randomInt, countMapArray, makeRegion } from '@ootmm/core';
import { ItemGroups, ItemHelpers, Items, itemByID, makePlayerItem } from './items';
import { Pathfinder } from './pathfind';
import { DUNGEONS_REGIONS, FOREST_POES, ROOM_PRESETS } from './world';
import { DUNGEONS_BY_KEY } from './data/dungeons';
import { DUNGEON_ENTRANCES } from './solver/entrances';
import { isLocationFullyShuffled, locationData, makeLocation } from './locations';

const FIXED_HINTS_LOCATIONS = [
  'OOT Skulltula House 100 Tokens',
  'OOT Skulltula House 10 Tokens',
  'OOT Skulltula House 20 Tokens',
  'OOT Skulltula House 30 Tokens',
  'OOT Skulltula House 40 Tokens',
  'OOT Skulltula House 50 Tokens',
  'OOT Hyrule Field Ocarina of Time',
  'OOT Hyrule Field Song of Time',
  'MM Laboratory Zora Song',
  'MM Moon Fierce Deity Mask',
  'MM Woodfall Great Fairy',
  'MM Snowhead Great Fairy',
  'MM Great Bay Great Fairy',
  'MM Ikana Great Fairy',
  'MM Goron Powder Keg',
  'MM Waterfall Rapids Beaver Race 1',
  'MM Waterfall Rapids Beaver Race 2',
  'MM Swamp Spider House Mask of Truth',
  'MM Ocean Spider House Wallet',
  'MM Clock Town Great Fairy',
  'MM Clock Town Great Fairy Alt',
];

const HINTS_ITEMS_ALWAYS = [
  'OOT_FROGS_FINAL',
  'MM_RANCH_DEFENSE',
  'MM_BUTLER_RACE',
  'MM_COUPLE_MASK',
  'MM_DON_GERO_CHOIR',
  'MM_GORON_RACE',
  'MM_GRAVEYARD_NIGHT3',
  'MM_SONGS_GOSSIPS',
];

const HINTS_ITEMS_SOMETIMES = [
  'OOT_FISHING',
  'OOT_RAVAGED_VILLAGE',
  'OOT_ZORA_KING',
  'OOT_GANON_FAIRY',
  'OOT_TEMPLE_FIRE_HAMMER',
  'OOT_TEMPLE_FIRE_SCARECROW',
  'OOT_GTG_WATER',
  'OOT_HAUNTED_WASTELAND',
  'OOT_GERUDO_ARCHERY',
  'OOT_BIGGORON',
  'OOT_ICE_CAVERN_CHEST',
  'OOT_TREASURE_GAME',
  'OOT_SHOOT_SUN',
  'OOT_FOREST_FLOORMASTER',
  'OOT_SHADOW_SKULL_POT',
  'OOT_MQ_SHADOW_STALFOS',
  'OOT_WATER_RIVER',
  'OOT_LOST_WOODS_TRADE',
  'OOT_JABU_RANG',
  'OOT_MQ_SPIRIT_SYMPHONY',
  'OOT_MQ_DEKU_TIME_BLOCK',
  'MM_BANK_3',
  'MM_SOUND_CHECK',
  'MM_BOAT_ARCHERY',
  'MM_OSH_CHEST',
  'MM_PINNACLE_ROCK_HP',
  'MM_FISHERMAN_GAME',
  'MM_SONG_ELEGY',
  'MM_SECRET_SHRINE_WART_HP',
  'MM_BLACKSMITH',
  'MM_MIDNIGHT_MEETING',
  'MM_MADAME_AROMA_BAR',
  'MM_CUCCOS',
  'MM_KAFEI',
  'MM_INVISIBLE_SOLDIER',
  'MM_GBT_ICE_ARROW',
  'MM_SHT_BOSS_KEY',
  'MM_WFT_BOSS_KEY',
  'MM_ISTT_BOSS_KEY',
  'MM_HUNGRY_GORON',
  'MM_KAMARO'
];

export type HintGossipPath = {
  type: 'path',
  player: number | 'all';
  region: Region,
  location: Location;
  path: AnalysisPath;
};

export type HintGossipFoolish = {
  type: 'foolish',
  region: Region,
};

export type HintGossipItemExact = {
  type: 'item-exact';
  check: string;
  world: number;
  items: PlayerItem[];
  importances: number[];
};

export type HintGossipItemRegion = {
  type: 'item-region',
  region: Region,
  item: PlayerItem;
  importance: number;
};

export type HintGossipJunk = {
  type: 'junk';
  id: number;
};

export type HintGossip = { game: Game } & (HintGossipPath | HintGossipFoolish | HintGossipItemExact | HintGossipItemRegion | HintGossipJunk);

function nearestDungeonEntrances(world: World) {
  const doors = new Map<string, string>();
  for (const [source, target] of world.entranceOverrides) {
    const from = ENTRANCES[source as Entrance];
    if (from.type === 'door')
      doors.set(from.from, ENTRANCES[target as Entrance].to);
  }

  const routes = new Map<string, string>();
  let layer = new Map<string, string>();
  for (const id of DUNGEON_ENTRANCES) {
    const start = id === 'MM_MOON' ? 'MM Moon' : ENTRANCES[id].to;
    const dungeon = id === 'MM_MOON' ? 'Moon' : world.areas[start]?.dungeon;
    if (!dungeon || !world.areas[start])
      continue;
    const sources = world.entranceOverridesRev.get(id);
    if (sources?.every(src => ENTRANCES[src as Entrance].type === 'door'))
      continue;
    layer.set(start, dungeon);
  }

  while (layer.size) {
    const next = new Map<string, string>();
    for (const [name, dungeon] of layer) {
      if (routes.has(name))
        continue;
      routes.set(name, dungeon);
      const area = world.areas[name];
      for (const [exit, rule] of Object.entries(area.exits)) {
        const dest = world.areas[exit];
        if (!dest || dest.boss || rule.type === 'false' || routes.has(exit))
          continue;
        if (doors.get(name) === exit) {
          if (!next.has(exit))
            next.set(exit, dungeon);
        } else if (!layer.has(exit) && (area.dungeon ? area.dungeon === dest.dungeon : area.region === dest.region)) {
          layer.set(exit, dungeon);
        }
      }
    }
    layer = next;
  }
  return routes;
}

const ROOM_HINT_PRECOMPLETED = 0xfe;

export function roomHintDungeons(world: World, erDoors: Settings['erDoors'] = 'none') {
  const routes = erDoors === 'ownGame' || erDoors === 'full' ? nearestDungeonEntrances(world) : undefined;
  const rooms = routes ? Array.from(routes.keys()) : Object.keys(world.areas).filter(name => world.areas[name].dungeon);
  const dungeonForRoom = (room: string | undefined, fallback: string) => {
    const dungeon = routes ? room && routes.get(room) : (room && world.areas[room]?.dungeon) || fallback;
    return dungeon ? DUNGEONS_BY_KEY.get(dungeon)!.id : 0xff;
  };
  const dungeonForEvents = (events: string[], fallback: string) => {
    const room = rooms.find(name => events.some(event => world.areas[name].events[event]));
    return dungeonForRoom(room, fallback);
  };
  const dungeonFor = (preset: RoomPreset, fallback: string) => {
    if (world.roomPresets?.has(preset))
      return ROOM_HINT_PRECOMPLETED;
    const [, ...events] = ROOM_PRESETS.find(([key]) => key === preset)!;
    return dungeonForEvents(events, fallback);
  };
  const doorRegion = (target: Entrance, fallback: keyof typeof REGIONS) => {
    const sources = world.entranceOverridesRev.get(target) as readonly Entrance[] | undefined;
    if (routes) {
      const from = (sources ?? [target]).map(id => ENTRANCES[id].from);
      const to = ENTRANCES[target].to;
      for (const [name, dungeon] of routes) {
        const rule = world.areas[name].exits[to];
        if (from.includes(name) && rule && rule.type !== 'false')
          return REGIONS[dungeon === 'IST' ? 'MM_TEMPLE_STONE_TOWER_INVERTED' : DUNGEONS_REGIONS[dungeon] as keyof typeof REGIONS];
      }
      return REGIONS.NONE;
    }
    const source = sources?.find(id => ENTRANCES[id].type === 'door') ?? sources?.[0] ?? target;
    const area = world.areas[ENTRANCES[source].from];
    return area ? REGIONS[area.region as keyof typeof REGIONS] || REGIONS.NAMELESS : REGIONS[fallback];
  };
  const trials = [
    ['Light', 'PRESET_TRIAL_LIGHT'],
    ['Forest', 'PRESET_TRIAL_FOREST'],
    ['Fire', 'PRESET_TRIAL_FIRE'],
    ['Water', 'PRESET_TRIAL_WATER'],
    ['Shadow', 'PRESET_TRIAL_SHADOW'],
    ['Spirit', 'PRESET_TRIAL_SPIRIT'],
  ] as const;
  let ganonTrialMask = 0;
  const ganonTrialDungeons = trials.map(([name, preset], i) => {
    if (!world.resolvedFlags.ganonTrials.has(name))
      return 0xff;
    ganonTrialMask |= 1 << i;
    return dungeonFor(preset, 'Ganon');
  });
  return {
    ganonTrialMask,
    ganonTrialDungeons,
    moonChildDungeons: [
      dungeonFor('PRESET_MOON_TRIAL_DEKU', 'Moon'),
      dungeonFor('PRESET_MOON_TRIAL_GORON', 'Moon'),
      dungeonFor('PRESET_MOON_TRIAL_LINK', 'Moon'),
    ],
    poeDungeons: FOREST_POES.map(([preset]) => dungeonFor(preset, 'Forest')),
    rutoDungeon: erDoors === 'mixedDungeons' ? dungeonFor('PRESET_JABU_RUTO', 'JJ') : 0xff,
    parasiteDungeons: [
      dungeonFor('PRESET_JABU_RED', 'JJ'),
      dungeonFor('PRESET_JABU_GREEN', 'JJ'),
      dungeonFor('PRESET_JABU_BLUE', 'JJ'),
    ],
    valveDungeons: [
      dungeonFor('PRESET_GB_RED', 'GB'),
      dungeonFor('PRESET_GB_RED2', 'GB'),
      dungeonFor('PRESET_GB_GREEN', 'GB'),
      dungeonFor('PRESET_GB_GREEN2', 'GB'),
      dungeonForRoom('MM Great Bay Temple Pre-Boss', 'GB'),
      dungeonFor('PRESET_GB_WHEEL', 'GB'),
    ],
    spiritLightDungeons: [
      dungeonFor('PRESET_SPIRIT_MIRRORS', 'Spirit'),
      dungeonForEvents(['OOT_SPIRIT_LIGHT_STATUE', 'OOT_SPIRIT_TEMPLE_LIGHT'], 'Spirit'),
    ],
    forestHallDungeons: [
      dungeonFor('PRESET_FOREST_WEST', 'Forest'),
      dungeonFor('PRESET_FOREST_EAST', 'Forest'),
    ],
    waterLevelDungeons: [
      dungeonFor('PRESET_WATER_LOW', 'Water'),
      dungeonFor('PRESET_WATER_MEDIUM', 'Water'),
    ],
    waterHighDoorRegion: doorRegion(world.resolvedFlags.mqDungeons.has('Water')
      ? 'OOT_MQ_TEMPLE_WATER_ELEVATOR_ROOM_UPPER_DOOR_TO_MAIN_ROOM'
      : 'OOT_TEMPLE_WATER_ELEVATOR_ROOM_UPPER_DOOR_TO_MAIN_ROOM', 'OOT_TEMPLE_WATER'),
    snowheadPillarDoorRegion: doorRegion('MM_TEMPLE_SNOWHEAD_PILLARS_ROOM_DOOR_TO_SWITCH_CAGE', 'MM_TEMPLE_SNOWHEAD'),
  };
}

type WorldItemHints = ReturnType<typeof roomHintDungeons> & {
  dungeonRewards: Region[];
  lightArrow: Region;
  oathToOrder: Region[];
  ganonBossKey: Region;
  staticHintsImportances: number[];
};

export type WorldHints = WorldItemHints & {
  foolish: CountMap<string>;
  gossip: {[k: string]: HintGossip};
};

export type Hints = WorldHints[];

export type HintClass = 'path' | 'item' | 'location';

type LocRegion = {
  loc: Location | null;
  region: Region;
};

type LogicPassHintsState = {
  monitor: Monitor;
  random: Random;
  settings: Settings;
  worlds: World[];
  items: ItemPlacement;
  analysis: Analysis;
  fixedLocations: Set<Location>;
  startingItems: PlayerItems;
  plandoLocations: Map<Location, PlayerItem>;
};

class LogicPassHints {
  private hintedLocations = new Set<Location>();
  private stronglyHintedLocations = new Set<Location>();
  private hintedPlaythroughItems = new Set<PlayerItem>();
  private gossip: {[k: string]: HintGossip}[];
  private pathfinder: Pathfinder;
  private hintsAlways: string[];
  private hintsSometimes: string[];
  private ignoredRegions: Set<Region>;

  constructor(
    private readonly state: LogicPassHintsState,
  ){
    this.ignoredRegions = new Set;
    for (let worldId = 0; worldId < this.state.worlds.length; ++worldId) {
      const world = this.state.worlds[worldId];
      for (const dungeon of world.preCompleted) {
        const rawRegion = DUNGEONS_REGIONS[dungeon];
        if (!rawRegion)
          continue;
        const region = makeRegion(rawRegion, worldId);
        this.ignoredRegions.add(region);
      }
      if (world.preCompleted.has('ST')) {
        this.ignoredRegions.add(makeRegion(DUNGEONS_REGIONS.IST, worldId));
      }
      if (world.preCompleted.has('BtW')) {
        this.ignoredRegions.add(makeRegion(DUNGEONS_REGIONS.BtWE, worldId));
      }
    }

    this.hintsAlways = this.alwaysHints();
    this.hintsSometimes = this.sometimesHints();
    this.pathfinder = new Pathfinder(state.worlds, state.settings, state.startingItems);
    this.gossip = Array.from({ length: this.state.settings.players }).map(_ => ({}));
  }

  private alwaysHints() {
    const { settings } = this.state;
    const alwaysHints = [...HINTS_ITEMS_ALWAYS];

    if (settings.cowShuffleOot) {
      alwaysHints.push('OOT_COW_LINK');
    }

    if(settings.shuffleLotteryMm) {
      alwaysHints.push('MM_LOTTERY');
    }

    return alwaysHints;
  }

  private sometimesHints() {
    const { settings } = this.state;
    const sometimesHints = [...HINTS_ITEMS_SOMETIMES];

    if (settings.cowShuffleMm) {
      sometimesHints.push('MM_COW_WELL');
    }

    if (settings.scrubShuffleOot) {
      sometimesHints.push('OOT_DMC_SCRUB');
    }

    if (settings.goldSkulltulaTokens === 'dungeons' || settings.goldSkulltulaTokens === 'all') {
      sometimesHints.push('OOT_DEKU_BACK_SKULL');
    }

    if (settings.strayFairyChestShuffle === 'starting' || settings.strayFairyChestShuffle === 'anywhere') {
      sometimesHints.push('MM_WFT_DARK');
    }

    return sometimesHints;
  }

  private toRegion(world: number, loc: Location) {
    const locD = locationData(loc);
    return makeRegion(this.state.worlds[locD.world as number].regions[locD.id], locD.world as number);
  }

  private findItems(item: PlayerItem | PlayerItem[]): LocRegion[] {
    const locRegions: LocRegion[] = [];
    const items = Array.isArray(item) ? item : [item];

    for (const sphere of this.state.analysis.spheres) {
      for (const entry of sphere) {
        if (entry.type !== 'location') {
          continue;
        }
        const loc = entry.location;
        const it = this.state.items.get(loc);
        if (it && items.includes(it)) {
          const locD = locationData(loc);
          locRegions.push({ loc, region: this.toRegion(locD.world as number, loc) });
        }
      }
    }

    for (const loc of this.state.items.keys()) {
      const it = this.state.items.get(loc);
      if (it && items.includes(it)) {
        const locD = locationData(loc);
        locRegions.push({ loc, region: this.toRegion(locD.world as number, loc) });
      }
    }

    return locRegions;
  }

  private findItem(item: PlayerItem | PlayerItem[]): LocRegion {
    const items = Array.isArray(item) ? item : [item];
    const locs = this.findItems(item);
    if (locs.length) {
      return locs[0];
    }

    /* We found nothing, check if starting items have it */
    let regName = 'NONE';
    if (items.some(x => this.state.startingItems.has(x))) {
      regName = 'POCKET';
    }
    return { loc: null, region: makeRegion(regName, 0) };
  }

  private findItemMulti(item: PlayerItem | PlayerItem[], count: number): LocRegion[] {
    item = Array.isArray(item) ? item : [item];
    let regions: LocRegion[] = [];
    for (const i of item) {
      const itemCount = this.state.startingItems.get(i) || 0;
      for (let i = 0; i < itemCount; ++i) {
        regions.push({ loc: null, region: makeRegion('POCKET', 0) });
      }
    }

    const inSpheres = this.findItems(item);
    for (const locRegion of inSpheres) {
      regions.push(locRegion);
    }

    regions = regions.slice(0, count);
    while (regions.length < count) {
      regions.push({ loc: null, region: makeRegion('NONE', 0) });
    }

    return regions;
  }

  private locRegionOath(playerId: number): LocRegion[] {
    if (this.state.settings.songs === 'notes') {
      return this.findItemMulti([makePlayerItem(Items.MM_SONG_NOTE_ORDER, playerId), makePlayerItem(Items.SHARED_SONG_NOTE_ORDER, playerId)], 6);
    } else {
      const oath = [this.findItem([makePlayerItem(Items.MM_SONG_ORDER, playerId), makePlayerItem(Items.SHARED_SONG_ORDER, playerId)])];
      for (let i = 0; i < 5; ++i) {
        oath.push({ loc: null, region: makeRegion('NONE', playerId) });
      }
      return oath;
    }
  }

  private isLocationHintable(loc: Location, klass: HintClass) {
    /* Get the item and region  */
    const item = this.state.items.get(loc)!;
    const locD = locationData(loc);
    const world = this.state.worlds[locD.world as number];
    const region = world.regions[locD.id];
    const playerRegion = makeRegion(region, locD.world as number);

    /* Special regions */
    if (region === 'POCKET' || region === 'NONE')
        return false;

    /* Ignored region */
    if (this.ignoredRegions.has(playerRegion)) {
      return false;
    }

    /* Nameless regions are restricted */
    if (klass !== 'item' && region === 'NAMELESS') {
      return false;
    }

    /* Not shuffled */
    if (!isLocationFullyShuffled(this.state.settings, this.state.fixedLocations, this.state.items, this.state.plandoLocations, loc, {
      noPlando: this.state.settings.noPlandoHints,
      songs: klass === 'path',
    })) {
      return false;
    }

    /* These specific locations are always ignored */
    if (['OOT Temple of Time Medallion', 'MM Oath to Order', 'OOT Hatch Chicken', 'OOT Hatch Pocket Cucco'].includes(locD.id)) {
      return false;
    }

    /* CHecks with no region are ignored (skip zelda) */
    if (!region || region === 'NONE') {
      return false;
    }

    /* Don't hint specific items, except for locations */
    if (klass !== 'location') {
      if (ItemHelpers.isTriforcePiece(item.item) || ItemHelpers.isSongNote(item.item))
        return false;
    }

    /* Additional restrictions for WotH */
    if (klass === 'path') {
      if (ItemHelpers.isKey(item.item) || ItemHelpers.isStrayFairy(item.item) || ItemHelpers.isSilverRupee(item.item) || ItemHelpers.isToken(item.item) || ItemHelpers.isDungeonReward(item.item)) {
        return false;
      }
    }

    return true;
  }

  private findValidGossip(world: number, locs: Set<Location> | Location) {
    if (typeof locs === 'string') {
      locs = new Set([locs]);
    }
    const pathfinderState = this.pathfinder.run(null, { gossips: true, recursive: true, items: this.state.items, forbiddenLocations: locs });
    const gossips = Array.from(pathfinderState.gossips[world]).filter(x => ['gossip', 'gossip-grotto'].includes(this.state.worlds[world].gossip[x].type)).filter(x => !this.gossip[world][x]);
    if (gossips.length === 0) {
      return null;
    }
    return sample(this.state.random, gossips);
  }

  private playthroughLocations(player: number) {
    const locations = this.state.analysis.spheres.flat()
      .filter(x => x.type === 'location')
      .map(x => x.location)
      .filter(x => this.state.items.get(x)!.player === player)
      .filter(x => this.isLocationHintable(x, 'item'))
    return shuffle(this.state.random, locations);
  }

  private locationFoolish(loc: Location) {
    if (!this.isLocationHintable(loc, 'location') || this.state.analysis.unreachable.has(loc)) {
      return 0;
    }
    if (!this.state.analysis.useless.has(loc)) {
      return -1;
    }
    if (this.hintedLocations.has(loc) || this.state.settings.junkLocations.includes(locationData(loc).id)) {
      return 0;
    }
    return 1;
  }

  private foolishRegions(worldId: number) {
    let regions: CountMap<string> = new Map;
    const world = this.state.worlds[worldId];

    for (const locationId of world.locations) {
      const location = makeLocation(locationId, worldId);
      const region = world.regions[locationId];
      if (!regions.has(region)) {
        regions.set(region, 0);
      }
      const prev = regions.get(region)!;
      if (prev === -1) {
        continue;
      }
      const value = this.locationFoolish(location);
      if (value === -1) {
        regions.set(region, -1);
      } else {
        regions.set(region, prev + value);
      }
    }

    for (const r of regions.keys()) {
      const playerRegion = makeRegion(r, worldId);
      if (this.ignoredRegions.has(playerRegion) || (regions.get(r)! <= 0)) {
        regions.delete(r);
      }
    }

    return regions;
  }

  private locImportance(loc: Location) {
    const pi = this.state.items.get(loc)!;
    if (!pi)
      return 0;

    if (!ItemHelpers.isItemMajor(pi.item)) {
      return -1;
    }

    if (this.state.analysis.unreachable.has(loc)) {
      return 0;
    }

    if (this.state.analysis.useless.has(loc)) {
      return 1;
    }

    if (this.state.analysis.required.has(loc)) {
      return 3;
    }

    return 2;
  }

  private placeGossipItemExact(worldId: number, checkWorldId: number, checkHint: string, extra: number, context: 'normal' | 'moon' | 'playthrough') {
    const world = this.state.worlds[worldId];
    const checkWorld = this.state.worlds[checkWorldId];
    const locations = hintLocations(checkHint).filter(x => checkWorld.locations.has(x)).map(x => makeLocation(x, checkWorldId));
    if (((context !== 'moon') && this.state.settings.noPlandoHints && locations.every(l => this.state.plandoLocations.has(l))) || locations.every(l => this.hintedLocations.has(l)) || locations.some(l => this.stronglyHintedLocations.has(l))) {
      return false;
    }
    const items = locations.map(l => this.state.items.get(l)!);
    const regions = locations.map(l => this.toRegion(worldId, l));
    if (regions.some(r => this.ignoredRegions.has(r))) {
      return false;
    }
    let gossip;
    if (context === 'moon') {
      const candidates = Object.keys(world.gossip)
        .filter(x => world.gossip[x].type === 'gossip-moon')
        .filter(x => !this.gossip[worldId][x]);
      if (candidates.length === 0)
        return false;
      gossip = sample(this.state.random, candidates);
    } else {
      gossip = this.findValidGossip(worldId, new Set(locations));
    }
    if (!gossip) {
      return false;
    }
    const importances = locations.map(l => this.locImportance(l));

    /* Found a valid gossip */
    for (const l of locations) {
      this.hintedLocations.add(l);
    }
    const hint: HintGossip = { game: world.gossip[gossip].game, type: 'item-exact', items, importances, check: checkHint, world: checkWorldId };
    this.placeWithExtra(worldId, gossip, hint, extra);
    return true;
  }

  private placeGossipItemExactPool(worldId: number, pool: string[], count: number | 'max', extra: number) {
    const world = this.state.worlds[worldId];
    if (count === 'max') {
      count = pool.length;
    }
    let placed = 0;
    pool = shuffle(this.state.random, pool);
    for (const checkHint of pool) {
      if (placed >= count) {
        break;
      }
      const locations = hintLocations(checkHint).filter(x => world.locations.has(x)).map(x => makeLocation(x, worldId));
      if (!locations) {
        continue;
      }
      if (locations.every(l => this.state.settings.junkLocations.includes(locationData(l).id))) {
        continue;
      }
      if (this.placeGossipItemExact(worldId, worldId, checkHint, extra, 'normal')) {
        placed++;
      }
    }
    return placed;
  }

  private placeGossipFoolish(worldId: number, regions: CountMap<string>, count: number | 'max', extra: number) {
    const world = this.state.worlds[worldId];
    if (count === 'max') {
      count = 999;
    }
    let placed = 0;
    regions = new Map(regions);
    while (placed < count) {
      const regionsArray = countMapArray(regions);
      if (regionsArray.length === 0) {
        break;
      }
      const region = sample(this.state.random, regionsArray);
      regions.delete(region);
      const gossips = Object.keys(world.gossip)
        .filter(x => !this.gossip[worldId][x])
        .filter(x => ['gossip', 'gossip-grotto'].includes(world.gossip[x].type));
      if (gossips.length === 0)
        break;
      const gossip = sample(this.state.random, gossips);

      /* Found a gossip */
      for (const locId of world.locations) {
        const loc = makeLocation(locId, worldId);
        if (world.regions[locId] === region) {
          this.hintedLocations.add(loc);
        }
      }

      const hint: HintGossip = { game: world.gossip[gossip].game, type: 'foolish', region: makeRegion(region, worldId) };
      this.placeWithExtra(worldId, gossip, hint, extra);

      placed++;
    }
    return placed;
  }

  private findPath(loc: Location) {
    const paths = this.state.analysis.paths.filter(x => x.locations.has(loc));
    return sample(this.state.random, paths);
  }

  private placePath(worldId: number, count: number | 'max', extra: number) {
    if (count === 'max') {
      count = 999;
    }
    const world = this.state.worlds[worldId];
    let placed = 0;
    const locs = shuffle(this.state.random, Array.from(this.state.analysis.required)
      .filter(loc => this.isLocationHintable(loc, 'path'))
      .filter(loc => locationData(loc).world === worldId)
      .filter(loc => !this.hintedLocations.has(loc)));

    for (;;) {
      if (placed >= count || locs.length === 0) {
        break;
      }
      const loc = locs.pop()!;
      const pi = this.state.items.get(loc)!;
      const gossip = this.findValidGossip(worldId, loc);
      if (gossip !== null) {
        const path = this.findPath(loc);
        const locD = locationData(loc);
        this.hintedLocations.add(loc);
        this.stronglyHintedLocations.add(loc);
        const hint: HintGossip = { player: path.player, game: world.gossip[gossip].game, type: 'path', path, region: makeRegion(world.regions[locD.id], locD.world as number), location: loc };
        this.placeWithExtra(worldId, gossip, hint, extra);
        placed++;
      }
    }
    return placed;
  }

  private placeGossipJunk(worldId: number, count: number | 'max', extra: number, moon: boolean) {
    const world = this.state.worlds[worldId];
    if (count === 'max') {
      count = 999;
    }
    let placed = 0;
    let gossips = Object.keys(world.gossip)
      .filter(x => !this.gossip[worldId][x]);
    if (!moon) {
      gossips = gossips.filter(x => ['gossip', 'gossip-grotto'].includes(world.gossip[x].type));
    }
    gossips = shuffle(this.state.random, gossips);
    for (;;) {
      if (placed >= count || gossips.length === 0) {
        break;
      }
      const gossip = gossips.pop()!;
      const id = randomInt(this.state.random, 65536);
      const hint: HintGossip = { game: world.gossip[gossip].game, type: 'junk', id };
      this.placeWithExtra(worldId, gossip, hint, extra);
      placed++;
    }
    return placed;
  }

  private placeGossipItemRegion(worldId: number, location: Location | null, extra: number, context: 'normal' | 'playthrough' | 'moon') {
    const world = this.state.worlds[worldId];
    if (location === null) {
      return false;
    }
    const locD = locationData(location);
    const locWorld = this.state.worlds[locD.world as number];
    if (this.hintedLocations.has(location) && (context !== 'moon')) {
      return false;
    }
    const item = this.state.items.get(location)!;
    if (this.state.settings.noDuplicatePlaythroughHints && context === 'playthrough' && this.hintedPlaythroughItems.has(item)) {
      return false;
    }
    const check = CHECKS_BY_LOCATION[locD.id];
    const hint = check.hint;
    if (hint && this.placeGossipItemExact(worldId, locD.world as number, hint, extra, context)) {
      return true;
    }
    let gossip;
    if (context === 'moon') {
      const candidates = Object.keys(world.gossip)
        .filter(x => world.gossip[x].type === 'gossip-moon')
        .filter(x => !this.gossip[worldId][x]);
      if (candidates.length === 0)
        return false;
      gossip = sample(this.state.random, candidates);
    } else {
      gossip = this.findValidGossip(worldId, location);
    }
    if (gossip === null) {
      return false;
    }
    this.hintedLocations.add(location);
    if (context === 'playthrough') {
      this.hintedPlaythroughItems.add(item);
    }
    const importance = this.locImportance(location);
    const h: HintGossip = { game: world.gossip[gossip].game, type: 'item-region', item, importance, region: makeRegion(locWorld.regions[locD.id], locD.world as number) };
    this.placeWithExtra(worldId, gossip, h, extra);
    return true;
  }

  private placeGossipItemName(world: number, itemId: string, count: number | 'max', extra: number) {
    const item = itemByID(itemId);
    const playerItem = makePlayerItem(item, world);
    const locations = this.findItems(playerItem).map(x => x.loc);
    if (count === 'max') {
      count = locations.length;
    }
    let placed = 0;
    for (let i = 0; i < locations.length; ++i) {
      if (placed >= count)
        break;
      const loc = locations[i];
      if (this.placeGossipItemRegion(world, loc, extra, 'normal')) {
        placed++;
      }
    }
    return placed;
  }

  private placeGossipItemRegionSpheres(world: number, count: number | 'max', extra: number) {
    if (count === 'max') {
      count = 999;
    }
    const locations = this.playthroughLocations(world);
    let placed = 0;
    for (const loc of locations) {
      if (placed >= count) {
        break;
      }
      if (this.placeGossipItemRegion(world, loc, extra, 'playthrough')) {
        placed++;
      }
    }
    return placed;
  }

  private place(worldId: number, loc: string, hint: HintGossip) {
    /* KLUDGE */
    if (loc.startsWith('MM ')) {
      hint.game = 'mm';
    } else {
      hint.game = 'oot';
    }
    this.gossip[worldId][loc] = { ...hint };
  }

  private placeWithExtra(worldId: number, loc: string, hint: HintGossip, extra: number) {
    const world = this.state.worlds[worldId];
    this.place(worldId, loc, hint);

    for (let i = 0; i < extra; ++i) {
      const gossips = Object.keys(world.gossip)
        .filter(x => !this.gossip[worldId][x])
        .filter(x => ['gossip', 'gossip-grotto'].includes(world.gossip[x].type));
      if (gossips.length === 0) {
        break;
      }
      const gossip = sample(this.state.random, gossips);
      this.place(worldId, gossip, hint);
    }
  }

  private placeMoonGossip(world: number) {
    for (const mask of ItemGroups.MASKS_REGULAR_VANILLA_MM) {
      const location = this.findItem(makePlayerItem(mask, world)).loc;
      this.placeGossipItemRegion(world, location, 0, 'moon');
    }
  }

  private placeGossipsJunkIgnored(worldId: number) {
    const world = this.state.worlds[worldId];
    const gossips = new Set<string>();
    for (const a of Object.keys(world.areas)) {
      const area = world.areas[a];
      const playerRegion = makeRegion(area.region, worldId);
      if (!this.ignoredRegions.has(playerRegion)) {
        continue;
      }
      for (const g of Object.keys(area.gossip)) {
        gossips.add(g);
      }
    }

    for (const g of gossips) {
      this.place(worldId, g, { game: world.gossip[g].game, type: 'junk', id: randomInt(this.state.random, 65536) });
    }
  }

  private placeGossips(foolish: CountMap<string>[]) {
    const settingsHints = this.state.settings.hints;

    for (let world = 0; world < this.state.settings.players; ++world) {
      this.placeGossipsJunkIgnored(world);
    }

    for (const s of settingsHints) {
      for (let world = 0; world < this.state.settings.players; ++world) {
        switch (s.type) {
        case 'always':
          this.placeGossipItemExactPool(world, this.hintsAlways, s.amount, s.extra);
          break;
        case 'sometimes':
          this.placeGossipItemExactPool(world, this.hintsSometimes, s.amount, s.extra);
          break;
        case 'foolish':
          this.placeGossipFoolish(world, foolish[world], s.amount, s.extra);
          break;
        case 'item':
          this.placeGossipItemName(world, s.item!, s.amount, s.extra);
          break;
        case 'playthrough':
          this.placeGossipItemRegionSpheres(world, s.amount, s.extra);
          break;
        case 'woth':
          this.placePath(world, s.amount, s.extra);
          break;
        case 'junk':
          this.placeGossipJunk(world, s.amount, s.extra, false);
          break;
        }
      }
    }

    /* Place moon hints */
    for (let world = 0; world < this.state.settings.players; ++world)
      this.placeMoonGossip(world);

    /* Fill with junk hints */
    for (let world = 0; world < this.state.settings.players; ++world)
      this.placeGossipJunk(world, 'max', 0, true);
  }

  markLocation(location: Location | null) {
    if (location === null) {
      return;
    }
    this.hintedLocations.add(location);
  }

  run() {
    this.state.monitor.log('Logic: Hints');
    const worldFoolish: CountMap<string>[] = [];
    const worldItemHints: WorldItemHints[] = [];

    /* Mark static hints */
    for (let world = 0; world < this.state.settings.players; ++world) {
      for (const loc of FIXED_HINTS_LOCATIONS) {
        if (this.state.worlds[world].locations.has(loc)) {
          this.hintedLocations.add(makeLocation(loc, world));
        }
      }
    }

    /* Compute foolish */
    for (let world = 0; world < this.state.settings.players; ++world) {
      worldFoolish.push(this.foolishRegions(world));
    }

    /* Compute item hints */
    for (let world = 0; world < this.state.settings.players; ++world) {
      const locRegDungeonRewards = [...ItemGroups.DUNGEON_REWARDS].map(item => this.findItem(makePlayerItem(item, world)));
      const locRegLightArrow = this.findItem([makePlayerItem(Items.OOT_ARROW_LIGHT, world), makePlayerItem(Items.SHARED_ARROW_LIGHT, world)]);
      const locRegOathToOrder = this.locRegionOath(world);
      let locRegGanonBossKey: LocRegion;
      if (this.state.settings.ganonBossKey === 'anywhere') {
        locRegGanonBossKey = this.findItem(makePlayerItem(Items.OOT_BOSS_KEY_GANON, world));
      } else {
        locRegGanonBossKey = { loc: null, region: makeRegion('NONE', world) };
      }

      /* We consider LAs hinted only if they don't lock the hint itself */
      if (locRegLightArrow.loc) {
        if (this.state.settings.logic === 'none') {
          this.markLocation(locRegLightArrow.loc);
        } else {
          const pathfinderStateNoLA = this.pathfinder.run(null, { recursive: true, items: this.state.items, forbiddenLocations: new Set([locRegLightArrow.loc]) });
          if (pathfinderStateNoLA.ws[world].events.has('OOT_GANON_START')) {
            this.markLocation(locRegLightArrow.loc);
          }
        }
      }

      for (const lr of [...locRegDungeonRewards, ...locRegOathToOrder, locRegGanonBossKey]) {
        this.markLocation(lr.loc);
      }

      /* Compute static hints importance */
      const staticHintsImportances = FIXED_HINTS_LOCATIONS.map(x => this.locImportance(makeLocation(x, world)));

      worldItemHints.push({
        ...roomHintDungeons(this.state.worlds[world], this.state.settings.erDoors),
        dungeonRewards: locRegDungeonRewards.map(x => x.region),
        lightArrow: locRegLightArrow.region,
        oathToOrder: locRegOathToOrder.map(x => x.region),
        ganonBossKey: locRegGanonBossKey.region,
        staticHintsImportances,
      });
    }

    /* Place hints */
    this.placeGossips(worldFoolish);

    /* Make hints */
    const hints: Hints = [];
    for (let world = 0; world < this.state.settings.players; ++world) {
      hints.push({ foolish: worldFoolish[world], ...worldItemHints[world], gossip: { ...this.gossip[world] }});
    }

    return { hints };
  }
}

export function logicPassHints(state: LogicPassHintsState) {
  const pass = new LogicPassHints(state);
  return pass.run();
}
