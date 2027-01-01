import type { Game } from '@ootmm/data';
import type { EnemyRoomOptions, Settings, SongEventSongs, EnemyPlan, EnemyPlanCompatibility } from '@ootmm/core';
import type { World, WorldArea, ExprMap, ExprParsers } from './types';
import type { Expr } from '../expr';
import { buildDungeonControls } from './dungeon-controls';

import { cloneDeep, mapValues } from 'lodash-es';
import { ENTRANCES, type Entrance, gameId, MACROS, WORLD, REGIONS, CHECKS, GAMES, GOSSIPS_BY_LOCATION } from '@ootmm/data';
import { Monitor, Random, SONG_EVENT_SONG_IDS, makeEnemyPlan, enemyDefinition, enemyHookshotSoul, enemyPlacementLogicName, enemySpawnLogicName, enemyLogicMacros, enemySoulSpecializations, enemyEncounterSpecializations, enemyAreaRules, isEmptyEnemyPlacement } from '@ootmm/core';
import { itemByID, ItemHelpers, SharedItemGroups } from '../items';
import { ExprParser, exprTrue, MM_TIME_SLICES } from '../expr';
import { defaultPrices } from '../price';
import type { ResolvedWorldFlags } from './flags';
import { resolveWorldFlags } from './flags';
import { buildDoorAreas, doorGroup } from './doors';
import { prepareRoutes } from './transport';

function* worldAreaSets(game: Game, flags: ResolvedWorldFlags) {
  const data = WORLD[game];
  for (let areaSetName in data) {
    let areaSet = (data as any)[areaSetName];
    if (game === 'oot' && Object.hasOwn(WORLD.mq, areaSetName) && flags.mqDungeons.has(areaSetName)) {
      areaSet = (WORLD.mq as any)[areaSetName];
    }
    if (game === 'mm') {
      const areaSetUs = (WORLD.mm_us as any)[areaSetName];
      const areaSetJp = (WORLD.mm_jp as any)[areaSetName];
      if (areaSetUs !== undefined && areaSetJp !== undefined) {
        const areaSetPatch = flags.jpLayouts.has(areaSetName) ? areaSetJp : areaSetUs;
        areaSet = { ...areaSet, ...areaSetPatch };
      }
    }
    yield [areaSetName, areaSet] as const;
  }
}

function shuffleHorizontalPassages(settings: Settings, room: string) {
  if (!settings.erDoorsHorizontalHoles) return false;
  if (room.startsWith('OOT Lost Woods')) return settings.erDoorsLostWoods;
  if (room.startsWith('MM Woods of Mystery')) return settings.erDoorsWoodsOfMystery;
  return true;
}

function areaDungeon(settings: Settings, area: { dungeon?: string; region?: string }) {
  if (settings.erDoors === 'mixedDungeons' && (settings.erDoorsHorizontalHoles || settings.erDoorsVerticalHoles) && area.region === 'PIRATE_FORTRESS_SEWERS')
    return 'PF';
  return area.dungeon;
}

function areaConnections(settings: Settings, area: any, room: string) {
  let exitRules = area.transitions ? { ...area.exits, ...area.transitions } : area.exits;
  let transport = area.transport;
  const passages = area.passages;
  const arrivals = [];
  if (passages) {
    exitRules = { ...exitRules };
    transport = { ...transport };
    for (const [passage, enabled] of [
      [passages.vertical, settings.erDoorsVerticalHoles],
      [passages.horizontal, shuffleHorizontalPassages(settings, room)],
      [passages.stairs, settings.erDoorsStaircases],
    ] as const) {
      if (!passage) continue;
      const overworld = !area.dungeon && area.region !== 'PIRATE_FORTRESS_SEWERS';
      if (!enabled || settings.erDoors === 'none' || (overworld && settings.erDoorsOverworld === 'none')) {
        Object.assign(exitRules, passage.exits);
        continue;
      }
      if (passage.arrivals)
        arrivals.push(passage.arrivals);
      Object.assign(transport, passage.transport);
      Object.assign(exitRules, passage.transitions);
    }
  }
  return { exitRules, transport, arrivals };
}

export function enemyRoomDoors(settings: Settings, flags: ResolvedWorldFlags) {
  if (settings.erDoors === 'none')
    return undefined;
  const areas = new Map<string, { region?: string; dungeon?: string }>();
  for (const game of GAMES) {
    if (settings.games !== 'ootmm' && settings.games !== game)
      continue;
    for (const [, set] of worldAreaSets(game, flags)) {
      for (const name in set) {
        const area = set[name];
        const { exitRules } = areaConnections(settings, area, gameId(game, name, ' '));
        const region = area.dungeon ? DUNGEONS_REGIONS[area.dungeon] : area.region && gameId(game, area.region, '_');
        for (const exit in exitRules)
          areas.set(gameId(game, exit, ' '), { region, dungeon: areaDungeon(settings, area) });
      }
    }
  }
  const ids = new Set<number>();
  for (const name of Object.keys(ENTRANCES) as Entrance[]) {
    const e = ENTRANCES[name];
    const area = areas.get(e.from);
    if (e.type === 'door' && area && areas.has(e.to) && doorGroup(settings, name, area))
      ids.add(e.id);
  }
  return ids;
}

export const BOSS_INDEX_BY_DUNGEON = {
  DT: 0,
  DC: 1,
  JJ: 2,
  Forest: 3,
  Fire: 4,
  Water: 5,
  Shadow: 6,
  Spirit: 7,
  WF: 8,
  SH: 9,
  GB: 10,
  IST: 11,
} as {[k: string]: number};

export const DUNGEONS_REGIONS: { [k: string]: string } = {
  DT: "OOT_DEKU_TREE",
  DC: "OOT_DODONGO_CAVERN",
  JJ: "OOT_JABU_JABU",
  Forest: "OOT_TEMPLE_FOREST",
  Fire: "OOT_TEMPLE_FIRE",
  Water: "OOT_TEMPLE_WATER",
  Spirit: "OOT_TEMPLE_SPIRIT",
  Shadow: "OOT_TEMPLE_SHADOW",
  BotW: "OOT_BOTTOM_OF_THE_WELL",
  IC: "OOT_ICE_CAVERN",
  GTG: "OOT_GERUDO_TRAINING_GROUNDS",
  GF: "OOT_THIEVES_HIDEOUT",
  Ganon: "OOT_GANON_CASTLE",
  Tower: "OOT_GANON_CASTLE_TOWER",
  WF: "MM_TEMPLE_WOODFALL",
  SH: "MM_TEMPLE_SNOWHEAD",
  GB: "MM_TEMPLE_GREAT_BAY",
  ST: "MM_TEMPLE_STONE_TOWER",
  IST: "MM_TEMPLE_STONE_TOWER_INVERTED",
  SSH: "MM_SPIDER_HOUSE_SWAMP",
  OSH: "MM_SPIDER_HOUSE_OCEAN",
  BtW: "MM_BENEATH_THE_WELL",
  ACoI: "MM_IKANA_CASTLE",
  SS: "MM_SECRET_SHRINE",
  BtWE: "MM_BENEATH_THE_WELL",
  PF: "MM_PIRATE_FORTRESS_EXTERIOR",
  Moon: "MM_CLOCK_TOWER_ROOFTOP",
  TCG: "ENTRANCE",
};

type AreaRule = (rule: string, location?: string) => string;

const mapExprs = (exprParser: ExprParser | undefined, game: Game, char: string, data: Record<string, string>, resolve: AreaRule, locations = false) => {
  const result: ExprMap = {};
  for (const [k, rule] of Object.entries(data)) {
    const name = gameId(game, k, char);
    result[name] = exprParser ? exprParser.parseRule(resolve(rule, locations ? k : undefined)) : exprTrue();
  }
  return result;
}

function cloneWorldArea(worldArea: WorldArea): WorldArea {
  return {
    exits: { ...worldArea.exits },
    doorRoom: worldArea.doorRoom,
    doorSection: worldArea.doorSection,
    doorParent: worldArea.doorParent,
    routes: worldArea.routes,
    resources: worldArea.resources,
    carrying: worldArea.carrying,
    doorLock: worldArea.doorLock,
    events: { ...worldArea.events },
    locations: { ...worldArea.locations },
    gossip: { ...worldArea.gossip },
    stay: worldArea.stay ? [...worldArea.stay] : null,
    game: worldArea.game,
    boss: worldArea.boss,
    ageChange: worldArea.ageChange,
    dungeon: worldArea.dungeon,
    time: worldArea.time,
    region: worldArea.region,
  };
}

export function cloneWorld(world: World): World {
  return {
    areas: mapValues(world.areas, cloneWorldArea),
    dungeons: mapValues(world.dungeons, x => new Set(x)),
    dungeonsBossAreas: mapValues(world.dungeonsBossAreas, x => new Set(x)),
    regions: cloneDeep(world.regions),
    gossip: cloneDeep(world.gossip),
    locations: new Set(world.locations),
    songLocations: new Set(world.songLocations),
    warpLocations: new Set(world.warpLocations),
    enemyPlan: world.enemyPlan.map(e => ({ ...e })),
    prices: [...world.prices],
    songEventsOot: [...world.songEventsOot],
    songEventsMm: [...world.songEventsMm],
    preCompleted: new Set(world.preCompleted),
    roomPresets: world.roomPresets && new Set(world.roomPresets),
    bossIds: [...world.bossIds],
    roomExchanges: world.roomExchanges,
    entranceOverrides: new Map(world.entranceOverrides),
    entranceOverridesRev: new Map(world.entranceOverridesRev),
    resolvedFlags: world.resolvedFlags,
    exprParsers: world.exprParsers,
    dungeonControlRules: world.dungeonControlRules,
    dungeonsEntrances: new Map(world.dungeonsEntrances),
    checkItems: new Map(world.checkItems),
  };
}

type LogicPassWorldState = {
  monitor: Monitor,
  settings: Settings,
  random: Random;
  enemyRandom?: Random;
  mmModelReserve?: number;
  ootRoomObjects?: EnemyRoomOptions['ootRoomObjects'];
  settingsListsOnly?: boolean;
  enemyCompatibility?: readonly EnemyPlanCompatibility[];
  preservedEnemyPlans?: readonly (EnemyPlan | undefined)[];
  resolvedWorldFlags?: readonly ResolvedWorldFlags[];
};

class LogicPassWorld {
  private world!: World;
  private passageArrivals: ExprMap = {};

  constructor(
    private readonly state: LogicPassWorldState,
  ){
  }

  run() {
    const worlds: World[] = [];
    this.state.monitor.log('Logic: World Building');

    for (let i = 0; i < this.state.settings.players; ++i) {
      worlds.push(this.createWorld(i));
    }

    return { worlds };
  }

  private createWorld(worldId: number): World {
    this.passageArrivals = {};
    this.world = this.makeDefaultWorld(worldId);
    for (const g of GAMES) {
      if (this.state.settings.games === 'ootmm' || this.state.settings.games === g) {
        this.state.monitor.log(`Building ${g === 'oot' ? 'OoT' : 'MM'} world logic`);
        this.world.exprParsers[g].withMacroCache(() => this.loadGame(g));
      }
    }

    if (this.state.settings.games === 'mm') {
      this.world.areas['OOT SPAWN'] = {
        game: 'mm',
        boss: false,
        ageChange: false,
        dungeon: null,
        exits: {
          'MM Clock Town From Clock Tower': exprTrue(),
        },
        events: {},
        locations: {},
        gossip: {},
        stay: null,
        time: 'still',
        region: 'NONE',
      };
    }
    if (!this.state.settingsListsOnly) {
      buildDungeonControls(this.world, this.state.settings.erDoors !== 'none');
      buildDoorAreas(this.world, this.state.settings, this.passageArrivals);
    }
    return this.world;
  }

  private makeDefaultWorld(worldId: number): World {
    /* Resolve flags */
    const rolledFlags = resolveWorldFlags(this.state.settings, this.state.random);
    const resolvedFlags = this.state.resolvedWorldFlags?.[worldId] ?? rolledFlags;

    const { settings, settingsListsOnly, monitor } = this.state;
    const prefix = settings.players > 1 ? `World ${worldId + 1}/${settings.players} - ` : '';
    const preserved = this.state.preservedEnemyPlans?.[worldId];
    if (preserved)
      monitor.log(prefix + 'Keeping compatible enemy placements');
    let lastMessage = '';
    const enemyPlan = settingsListsOnly ? [] : preserved ?? makeEnemyPlan(settings, this.state.enemyRandom ?? this.state.random, {
      mmModelReserve: this.state.mmModelReserve,
      ootRoomObjects: this.state.ootRoomObjects,
      enemyRoomDoors: settings.enemyShuffleOot || settings.enemyShuffleMm || settings.enemyShuffleOotMinibossOnly || settings.enemyShuffleMmMinibossOnly
        ? enemyRoomDoors(settings, resolvedFlags) : undefined,
      compatibility: this.state.enemyCompatibility?.[worldId],
      mqDungeons: new Set(['DT', 'DC', 'JJ', 'Forest', 'Fire', 'Water', 'Spirit', 'Shadow', 'BotW', 'IC', 'GTG', 'Ganon'].filter(key => resolvedFlags.mqDungeons.has(key)))
    }, (message, completed, total) => {
      if (message !== lastMessage) {
        monitor.log(prefix + message);
        lastMessage = message;
      }
      if (completed !== undefined && total !== undefined)
        monitor.setProgress(completed, total);
    });
    monitor.log(prefix + 'Applying enemy requirements to logic');

    /* Create expr parsers */
    const exprParsers = {} as ExprParsers;
    for (const g of GAMES) {
      const traceRules = !settingsListsOnly && this.state.settings.generateSpoilerLog && this.state.settings.logic !== 'none';
      const parser = new ExprParser(this.state.settings, resolvedFlags, g, traceRules);
      exprParsers[g] = parser;
      if (settingsListsOnly)
        continue;
      const macros = { ...MACROS.common, ...MACROS[g] };
      this.loadMacrosFile(parser, enemyLogicMacros(macros, enemyPlan, g));
      for (const name of ['can_clear_encounter', 'encounter_shuffled', 'can_kill_enemy', 'can_defeat_miniboss'])
        parser.addMacro(name, ['id'], 'unknown_enemy_encounter');
      parser.addMacro('can_clear_wave', ['id', 'wave'], 'unknown_enemy_encounter_wave');
      for (const { name, args, buffer } of enemyEncounterSpecializations(g, enemyPlan, resolvedFlags))
        parser.addMacroSpecialization(name, args, buffer);
      if (settings.sharedSoulsEnemy) {
        parser.addMacro('base_soul_enemy', ['x'], macros['soul_enemy(x)']);
        parser.addMacro('soul_enemy', ['x'], 'base_soul_enemy(x)');
        for (const soul of SharedItemGroups.SOULS_ENEMY) {
          const localId = soul[g].id.slice(g.length + 1);
          for (const id of [localId, soul.oot.id, soul.mm.id]) {
            parser.addMacroSpecialization('base_soul_enemy', [id], `base_soul_enemy(${soul.shared.id})`);
          }
        }
      }
      const hookshotMacros = ['can_hookshot_enemy_short', 'can_hookshot_enemy_long'] as const;
      for (const macro of ['ice_block', ...hookshotMacros, 'like_like_spit', 'mad_scrub_flower'])
        parser.addMacro(macro, ['spawn'], 'false');
      if (enemyPlan.length)
        for (const row of enemyPlan) {
          const name = enemySpawnLogicName(row);
          if (!name || isEmptyEnemyPlacement(row) || enemyDefinition(row.source).game !== g)
            continue;
          if (settings.logic === 'allLocations' && enemyPlacementLogicName(row))
            parser.addEnemyMacro(name, row.target);
          if (row.chaoticMmChoices?.length || row.chaoticOotChoices?.length)
            continue;
          const enemy = enemyDefinition(row.target);
          const params = row.placement?.targetParams ?? row.ootr?.targetParams ?? row.field?.targetParams ?? enemy.spawnParams;
          if (enemy.game === 'mm' && enemy.actorId === 0x14a && (params & 255) === 0)
            parser.addMacroSpecialization('ice_block', [name], 'base_ice_block');
          if ((g === 'oot' && enemy.key === 'oot-deku-scrub' && (params & 255) === 0) ||
              (g === 'mm' && enemy.key === 'mm-mad-scrub' && ((params & 255) === 0 || (params & 255) === 2)))
            parser.addMacroSpecialization('mad_scrub_flower', [name], 'base_mad_scrub_flower');
          const soul = enemyHookshotSoul(enemy, params);
          if (soul)
            for (const macro of hookshotMacros)
              parser.addMacroSpecialization(macro, [name], macros[macro].replace('soul_hookshot_target', soul));
          if (enemy.actorId === (enemy.game === 'oot' ? 0xdd : 0x6c))
            parser.addMacroSpecialization('like_like_spit', [name], 'base_like_like_spit');
        }
      for (const specialization of enemySoulSpecializations(macros, enemyPlan, g))
        parser.addMacroSpecialization(specialization.name, specialization.args, specialization.buffer);
    }

    /* Expr parser settings */
    exprParsers.mm.addVar('STRAY_FAIRY_COUNT', this.state.settings.strayFairyRewardCount);

    /* Prices */
    const prices = defaultPrices(resolvedFlags);

    /* Song events */
    const songEventsOot = [
      'TIME',                /* SONG_EVENT_TEMPLE_OF_TIME                */
      'STORMS',              /* SONG_EVENT_WINDMILL                      */
      'ZELDAS_LULLABY',      /* SONG_EVENT_GRAVEYARD                     */
      'ZELDAS_LULLABY',      /* SONG_EVENT_ZORA_RIVER                    */
      'ZELDAS_LULLABY',      /* SONG_EVENT_GORON_CITY                    */
      'ZELDAS_LULLABY',      /* SONG_EVENT_GREAT_FAIRY_SPELL_WIND        */
      'ZELDAS_LULLABY',      /* SONG_EVENT_GREAT_FAIRY_SPELL_FIRE        */
      'ZELDAS_LULLABY',      /* SONG_EVENT_GREAT_FAIRY_SPELL_LOVE        */
      'ZELDAS_LULLABY',      /* SONG_EVENT_GREAT_FAIRY_UPGRADE_MAGIC     */
      'ZELDAS_LULLABY',      /* SONG_EVENT_GREAT_FAIRY_UPGRADE_MAGIC2    */
      'ZELDAS_LULLABY',      /* SONG_EVENT_GREAT_FAIRY_UPGRADE_DEFENSE   */
      'ZELDAS_LULLABY',      /* SONG_EVENT_TEMPLE_WATER                  */
      'ZELDAS_LULLABY',      /* SONG_EVENT_TEMPLE_SHADOW                 */
      'ZELDAS_LULLABY',      /* SONG_EVENT_TEMPLE_SPIRIT_STATUE          */
      'ZELDAS_LULLABY',      /* SONG_EVENT_TEMPLE_SPIRIT_LOWER           */
      'ZELDAS_LULLABY',      /* SONG_EVENT_TEMPLE_SPIRIT_HIGHER          */
      'ZELDAS_LULLABY',      /* SONG_EVENT_TEMPLE_BOTW                   */
      'ZELDAS_LULLABY',      /* SONG_EVENT_TEMPLE_GANON                  */
    ].map(x => SONG_EVENT_SONG_IDS[x as SongEventSongs]);

    const songEventsMm = [
      'SONATA',              /* SONG_EVENT_TEMPLE_WOODFALL       */
      'GORON_LULLABY',       /* SONG_EVENT_TEMPLE_SNOWHEAD       */
      'NEW_WAVE',            /* SONG_EVENT_TEMPLE_GREATBAY       */
      'HEALING',             /* SONG_EVENT_HEALING_POEHUT        */
      'HEALING',             /* SONG_EVENT_HEALING_DARMANI       */
      'HEALING',             /* SONG_EVENT_HEALING_PAMELA_FATHER */
      'HEALING',             /* SONG_EVENT_HEALING_KAMARO        */
      'HEALING',             /* SONG_EVENT_HEALING_MIKAU         */
      'SONATA',              /* SONG_EVENT_AWAKENING_KEETA       */
      'SONATA',              /* SONG_EVENT_AWAKENING_SCRUB       */
      'GORON_LULLABY_INTRO', /* SONG_EVENT_LULLABY_KID           */
      'STORMS',              /* SONG_EVENT_STORMS_COMPOSER       */
      'OATH',                /* SONG_EVENT_CLOCK_TOWER_ROOF      */
    ].map(x => SONG_EVENT_SONG_IDS[x as SongEventSongs]);

    return {
      enemyPlan,
      areas: {},
      dungeons: {},
      dungeonsBossAreas: {},
      regions: {},
      gossip: {},
      locations: new Set(),
      songLocations: new Set(),
      warpLocations: new Set(),
      prices,
      songEventsOot,
      songEventsMm,
      preCompleted: new Set(),
      bossIds: Object.values(BOSS_INDEX_BY_DUNGEON),
      entranceOverrides: new Map,
      entranceOverridesRev: new Map,
      resolvedFlags,
      exprParsers,
      dungeonsEntrances: new Map,
      checkItems: new Map,
    };
  }

  private loadGame(game: Game) {
    /* Create the expr parser */
    this.loadAreas(game, this.world.exprParsers[game]);
    this.loadChecks(game);
  }

  private loadMacrosFile(exprParser: ExprParser, data: any) {
    for (let name in data) {
      const buffer = data[name];

      /* Horrible hack */
      name = name.replace('(', ' ');
      name = name.replace(')', ' ');
      name = name.replace(/,/g, ' ');

      const parts = name.split(' ').filter(x => !!x);
      name = parts[0];
      const args = parts.slice(1);
      exprParser.addMacro(name, args, buffer);
    }
  }

  private loadAreas(game: Game, exprParser: ExprParser) {
    if (game === 'oot' && this.state.settings.games === 'mm') {
      this.world.areas['OOT SPAWN'] = {
        game: 'oot',
        boss: false,
        ageChange: false,
        dungeon: null,
        exits: {
          'MM Clock Town': exprTrue(),
        },
        events: {},
        locations: {},
        gossip: {},
        stay: null,
        time: 'still',
        region: 'NONE',
      };
      return;
    }

    const listsOnly = this.state.settingsListsOnly;
    const areaRules = enemyAreaRules(game, this.world.enemyPlan, this.world.resolvedFlags);
    for (const [areaSetName, areaSet] of worldAreaSets(game, this.world.resolvedFlags)) {
      for (let name in areaSet) {
        const area = areaSet[name];
        const resolve = areaRules(areaSetName, name);
        name = gameId(game, name, ' ');
        const boss = area.boss || false;
        const ageChange = area.age_change ?? (game === 'oot' ? true : false);
        const dungeon = areaDungeon(this.state.settings, area) || null;
        let region = area.region;
        if (region !== 'NONE' && region !== 'ENTRANCE' && region !== 'BUFFER' && region !== 'BUFFER_DELAYED') {
          region = region ? gameId(game, region, '_') : undefined;
        }
        if (area.dungeon) {
          region = DUNGEONS_REGIONS[area.dungeon];
        }
        const settings = this.state.settings;
        const { exitRules, transport, arrivals } = areaConnections(settings, area, name);
        if (!listsOnly)
          for (const arrival of arrivals)
            Object.assign(this.passageArrivals, mapExprs(exprParser, game, ' ', arrival, resolve));
        const hasDoors = area.transitions || area.passages;
        const routes = (dungeon || hasDoors) && !boss && !listsOnly && settings.erDoors !== 'none'
          ? () => prepareRoutes(exitRules ?? {}, transport, game, exprParser, resolve) : undefined;
        const locations = mapExprs(listsOnly ? undefined : exprParser, game, ' ', area.locations || {}, resolve, true);
        const exits = listsOnly ? {} : mapExprs(exprParser, game, ' ', exitRules || {}, resolve);
        const events = listsOnly ? {} : mapExprs(exprParser, game, '_', area.events || {}, resolve);
        const resources = area.resources && !listsOnly
          ? mapValues(area.resources, rule => exprParser.parseRule(resolve(String(rule)))) : undefined;
        const gossip = listsOnly ? {} : mapExprs(exprParser, game, ' ', area.gossip || {}, resolve);
        const time = area.time || 'still';
        let stay: Expr[] | null = null;

        if (name === undefined) {
          throw new Error(`Area name is undefined`);
        }

        if (region === undefined) {
          throw new Error(`Undefined region for area ${name}`);
        }

        if (region !== 'ENTRANCE' && region !== 'BUFFER' && region !== 'BUFFER_DELAYED' && REGIONS[region as keyof typeof REGIONS] === undefined) {
          throw new Error(`Unknown region ${region}`);
        }

        if (area.stay && !listsOnly) {
          stay = Object.values(MM_TIME_SLICES).map(x => exprTrue());
          for (const [k, v] of Object.entries(area.stay)) {
            const timeId = MM_TIME_SLICES.indexOf(k as any);
            if (timeId === -1) {
              throw new Error(`Unknown time ${k}`);
            }
            stay[timeId] = exprParser.parseRule(resolve(v as string));
          }
        }

        this.world.areas[name] = { game, boss, ageChange, dungeon, exits, events, locations, gossip, time, stay, region, routes, resources };

        if (dungeon) {
          if (this.world.dungeons[dungeon] === undefined) {
            this.world.dungeons[dungeon] = new Set();
          }
          const d = this.world.dungeons[dungeon];
          Object.keys(locations).forEach(x => d.add(x));

          if (boss) {
            if (this.world.dungeonsBossAreas[dungeon] === undefined) {
              this.world.dungeonsBossAreas[dungeon] = new Set();
            }
            this.world.dungeonsBossAreas[dungeon].add(name);
          }
        }

        for (const loc in locations) {
          const prevRegion = this.world.regions[loc];
          if (!prevRegion || prevRegion === 'NONE') {
            this.world.regions[loc] = region;
          }
          this.world.locations.add(loc);
        }

        for (const g in gossip) {
          const data = GOSSIPS_BY_LOCATION[g];
          if (!data) throw new Error(`Unknown gossip stone ${g}`);
          const worldGossip = { game, type: data.type };
          this.world.gossip[g] = worldGossip;
        }
      }
    }
  }

  private loadChecks(game: Game) {
    for (const check of CHECKS) {
      if (check.game !== game) continue;
      if (!this.world.locations.has(check.location))
        continue;

      const item = itemByID(check.item);
      if (ItemHelpers.isSong(item)) {
        this.world.songLocations.add(check.location);
      } else if (ItemHelpers.isDungeonReward(item)) {
        this.world.warpLocations.add(check.location);
      }
      this.world.checkItems.set(check.location, item);
    }
  }
}

export function logicPassWorld(state: LogicPassWorldState) {
  return new LogicPassWorld(state).run();
}
