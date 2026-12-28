import type { Game } from '../lib/game';

import { gameId } from '../lib/game';
import { loadYaml } from './helpers';

type GameWorldDefinition = {[k in string]: string};

const DATA_OOT = {
  overworld: 'world/oot/overworld/**/*.yml',
  boss: 'world/oot/boss/**/*.yml',
  DT: 'world/oot/dungeons/deku_tree.yml',
  DC: 'world/oot/dungeons/dodongo_cavern.yml',
  JJ: 'world/oot/dungeons/jabu_jabu.yml',
  Forest: 'world/oot/dungeons/forest_temple.yml',
  Fire: 'world/oot/dungeons/fire_temple.yml',
  Water: 'world/oot/dungeons/water_temple.yml',
  Spirit: 'world/oot/dungeons/spirit_temple.yml',
  Shadow: 'world/oot/dungeons/shadow_temple.yml',
  BotW: 'world/oot/dungeons/bottom_of_the_well.yml',
  IC: 'world/oot/dungeons/ice_cavern.yml',
  Gerudo: 'world/oot/dungeons/thieves_hideout.yml',
  GTG: 'world/oot/dungeons/gerudo_training_grounds.yml',
  Ganon: 'world/oot/dungeons/ganon_castle.yml',
  Ganon2: 'world/oot/dungeons/ganon_tower.yml',
  TCG: 'world/oot/dungeons/treasure_chest_game.yml',
};

const DATA_MQ = {
  DT: 'world/oot/dungeons_mq/deku_tree_mq.yml',
  DC: 'world/oot/dungeons_mq/dodongo_cavern_mq.yml',
  JJ: 'world/oot/dungeons_mq/jabu_jabu_mq.yml',
  Forest: 'world/oot/dungeons_mq/forest_temple_mq.yml',
  Fire: 'world/oot/dungeons_mq/fire_temple_mq.yml',
  Water: 'world/oot/dungeons_mq/water_temple_mq.yml',
  Spirit: 'world/oot/dungeons_mq/spirit_temple_mq.yml',
  Shadow: 'world/oot/dungeons_mq/shadow_temple_mq.yml',
  BotW: 'world/oot/dungeons_mq/bottom_of_the_well_mq.yml',
  IC: 'world/oot/dungeons_mq/ice_cavern_mq.yml',
  GTG: 'world/oot/dungeons_mq/gerudo_training_grounds_mq.yml',
  Ganon: 'world/oot/dungeons_mq/ganon_castle_mq.yml',
};

const DATA_MM = {
  overworld: 'world/mm/overworld/**/*.yml',
  boss: 'world/mm/boss/**/*.yml',
  WF: 'world/mm/dungeons/woodfall_temple.yml',
  SH: 'world/mm/dungeons/snowhead_temple.yml',
  GB: 'world/mm/dungeons/great_bay_temple.yml',
  ST: 'world/mm/dungeons/stone_tower_temple.yml',
  IST: 'world/mm/dungeons/stone_tower_temple_inverted.yml',
  PF: 'world/mm/dungeons/pirate_fortress.yml',
  ACoI: 'world/mm/dungeons/ancient_castle_of_ikana.yml',
  BtW: 'world/mm/dungeons/beneath_the_well.yml',
  SS: 'world/mm/dungeons/secret_shrine.yml',
  SSH: 'world/mm/dungeons/swamp_spider_house.yml',
  OSH: 'world/mm/dungeons/ocean_spider_house.yml',
  Moon: 'world/mm/dungeons/moon.yml',
};

const DATA_MM_US = {
  DekuPalace: 'world/mm/us/deku_palace_us.yml',
};

const DATA_MM_JP = {
  DekuPalace: 'world/mm/jp/deku_palace_jp.yml',
};

async function parseDefinition(def: GameWorldDefinition) {
  const keys = Object.keys(def);
  const results = await Promise.all(keys.map(k => loadYaml(def[k])));
  return Object.fromEntries(keys.map((k, i) => [k, results[i]]));
}

type PassageKind = 'vertical' | 'horizontal' | 'stairs';
type Room = {
  passages?: Partial<Record<PassageKind, {
    exits: Record<string, string>;
    arrivals?: Record<string, string>;
    transitions?: Record<string, unknown>;
    transport?: Record<string, unknown>;
  }>>;
  transitions?: Record<string, unknown>;
  exits?: Record<string, unknown>;
  resources?: Record<string, string>;
  transport?: Record<string, unknown>;
};

const resourceIds = new Map([
  ['has_ruto', 'ruto'],
  ['has_fire', 'burning_stick'],
]);

function normalizeRoom(name: string, area: Room) {
  const condition = (v: unknown) => typeof v === 'string' && v.trim().length > 0;
  const direction = (v: unknown) => condition(v) || (v && typeof v === 'object' &&
    Object.keys(v).length && Object.entries(v).every(([k, value]) => ['carried', 'burning_stick'].includes(k) && condition(value)));
  const directional = (v: unknown) => v && typeof v === 'object' &&
    Object.keys(v).length === 2 && Object.hasOwn(v, 'enter') && Object.hasOwn(v, 'exit') &&
    Object.values(v).every(direction);
  if (area.resources !== undefined) {
    if (!area.resources || typeof area.resources !== 'object' || Array.isArray(area.resources))
      throw new Error('Expected a resource mapping: ' + name);
    const resources: Record<string, string> = {};
    for (const [key, rule] of Object.entries(area.resources)) {
      const id = resourceIds.get(key);
      if (!id || Object.hasOwn(resources, id) || !condition(rule))
        throw new Error('Invalid or duplicate resource: ' + name + '/' + key);
      resources[id] = rule;
    }
    area.resources = resources;
  }
  for (const passage of Object.values(area.passages ?? {}))
    normalizeRoom(name, passage);
  for (const routes of [area.transitions, area.exits]) {
    if (!routes) continue;
    for (const [exit, value] of Object.entries(routes)) {
      if (typeof value === 'string') continue;
      if (!value || typeof value !== 'object')
        throw new Error('Invalid exit: ' + name + '/' + exit);
      const { access, carry, ...extra } = value as Record<string, unknown>;
      if (!condition(access) || Object.keys(extra).length ||
          (carry !== undefined && !directional(carry)) ||
          Object.hasOwn(area.transport ?? {}, exit))
        throw new Error('Invalid door or carry rule: ' + name + '/' + exit);
      routes[exit] = String(access);
      if (carry !== undefined) {
        area.transport ??= {};
        area.transport[exit] = carry;
      }
    }
  }
}
type GameWorld = Record<string, Record<string, Room>>;
type Entrance = { type: string; areas: string[]; locked?: boolean | string; passage?: PassageKind };

function passageGroup(area: Room, kind: PassageKind) {
  if (!['vertical', 'horizontal', 'stairs'].includes(kind))
    throw new Error('Unknown passage type: ' + kind);
  area.passages ??= {};
  return area.passages[kind] ??= { exits: {}, transitions: {} };
}

function compilePassage(area: Room, kind: PassageKind, name: string, target: string, rule: unknown) {
  const group = passageGroup(area, kind);
  const { vanilla, arrival, ...route } = rule as Record<string, unknown>;
  const direct = vanilla ?? route.access;
  if (vanilla !== 'false') {
    if (typeof direct !== 'string' || Object.hasOwn(area.exits ?? {}, target) ||
        (Object.hasOwn(group.exits, target) && group.exits[target] !== direct))
      throw new Error('Conflicting vanilla passage: ' + name + ' / ' + target);
    group.exits[target] = direct;
  }
  if (arrival !== undefined) {
    if (typeof arrival !== 'string')
      throw new Error('Invalid passage arrival: ' + name);
    group.arrivals ??= {};
    group.arrivals[name] = arrival;
  }
  group.transitions![name] = route;
  delete area.transitions![name];
}

export function prepareWorldDoors(world: Record<Game | 'mq' | 'mm_us' | 'mm_jp', GameWorld>, entrances: Record<string, Entrance>) {
  type Owner = { set: string; room: string; area: Room; name: string };
  const owners = new Map<string, Owner>();
  const doors = new Map(Object.values(entrances).filter(e => e.type === 'door').map(e => [e.areas[0], e]));
  for (const [layout, sets] of Object.entries(world)) {
    const game = layout === 'oot' || layout === 'mq' ? 'oot' : 'mm';
    for (const [set, rooms] of Object.entries(sets)) {
      for (const [room, area] of Object.entries(rooms)) {
        if ('doors' in area || area.passages)
          throw new Error('Declare doors and passages under transitions: ' + room);
        for (const name of Object.keys(area.transitions ?? {})) {
          const route = area.transitions![name];
          if (!route || typeof route !== 'object' || !Object.hasOwn(route, 'carry'))
            throw new Error('Missing carry rule: ' + room + '/' + name);
          const exit = gameId(game, name, ' ');
          if (!doors.has(exit) || Object.hasOwn(area.exits ?? {}, name))
            throw new Error('Invalid door exit: ' + room + '/' + name);
          if (owners.has(exit))
            throw new Error('Duplicate door exit: ' + exit);
          owners.set(exit, { set: layout + '/' + set, room, area, name });
        }
      }
    }
  }
  for (const [from, a] of owners) {
    const { areas: [, to], locked, passage } = doors.get(from)!;
    const b = owners.get(to);
    if (!b || a.set !== b.set || a.room === b.room || doors.get(to)?.passage !== passage)
      throw new Error('Invalid or unmapped door: ' + from + ' / ' + to);
    if (locked !== undefined && ![true, false, 'always', 'anywhere', 'never'].includes(locked))
      throw new Error('Unknown door lock mode: ' + from);
    if (passage)
      compilePassage(a.area, passage, a.name, b.room, a.area.transitions![a.name]);
  }
  for (const from of doors.keys())
    if (!owners.has(from))
      throw new Error('Unmapped door: ' + from);
  for (const sets of Object.values(world))
    for (const rooms of Object.values(sets))
      for (const [name, area] of Object.entries(rooms))
        normalizeRoom(name, area);
}

export async function parseWorld() {
  const [oot, mq, mm, mm_us, mm_jp] = await Promise.all([
    parseDefinition(DATA_OOT),
    parseDefinition(DATA_MQ),
    parseDefinition(DATA_MM),
    parseDefinition(DATA_MM_US),
    parseDefinition(DATA_MM_JP),
  ]);

  const data = {
    oot,
    mq,
    mm,
    mm_us,
    mm_jp,
  };

  data.mm.DekuPalace = {};
  return data;
}
