import type { Game } from '../lib/game';
import type { EnemySpawnRoom } from '../lib/enemy-spawn-rules';
import { fail, integer, numberList, object, pointId, record, stringList } from '../lib/enemy-spawn-helpers';
import { compileEnemySpawnPolicies } from '../lib/enemy-spawn-rules';
import { loadYaml } from './helpers';
import type { parseWorld } from './world';

type Mapping = Record<string, unknown>;
type Actor = { id: number; source?: string };
type Point = Omit<EnemySpawnRoom, 'slots'> & { slot?: number };
type Group = { scene: number; room: number; setup: number; slots: number[]; grotto?: number; source?: string; unchanged?: string; wave?: number };
type Encounter = { game: Game; mq: boolean; vanilla: string; groups: Group[]; areaSets: string[] };

function list(value: unknown, where: string): unknown[] {
  return Array.isArray(value) ? value : fail(where + ': expected a list');
}

function parseActors(input: unknown) {
  const actors = new Map<string, Actor>();
  for (const [game, entries] of Object.entries(object(input, ['oot', 'mm'], 'enemy-actors.yml'))) {
    for (const [name, data] of Object.entries(record(entries, game))) {
      const key = game + '/' + name;
      const { id, source } = object(data, ['id', 'source'], key);
      if (source !== undefined && (typeof source !== 'string' || !source.startsWith(game + '-')))
        return fail(key + ': invalid source');
      actors.set(key, { id: integer(id, 0xffff, key), source });
    }
  }
  return actors;
}

export function expandEnemyLogic(scenes: Record<string, number>, actorInput: unknown, macroInput: unknown, spawnInput: unknown) {
  const actors = parseActors(actorInput);

  function actor(name: unknown, game: unknown, where: string) {
    if (typeof name !== 'string')
      return fail(where + ': expected an enemy name');
    const key = game === undefined ? name : game + '/' + name;
    return actors.get(key) ?? fail(where + ': unknown enemy ' + key + ' (see defs/enemy-actors.yml)');
  }

  function scene(name: unknown, where: string) {
    if (typeof name !== 'string' || !Object.hasOwn(scenes, name) || !/^(OOT|MM)_/.test(name))
      return fail(where + ': unknown scene ' + name + ' (see defs/scenes.yml)');
    // MQ has its own scene symbol, but spawn locations use the base ID plus a layout flag.
    const mq = name.endsWith('_MQ');
    const game: Game = name.startsWith('OOT_') ? 'oot' : 'mm';
    const id = integer(scenes[mq ? name.slice(0, -3) : name], 255, where + ': scene');
    return { game, scene: id, ...(game === 'oot' ? { mq } : {}) };
  }

  // Resolve names before the existing predicate compiler checks operators and macro references.
  function resolve(input: unknown, where: string): unknown {
    if (Array.isArray(input))
      return input.map(child => resolve(child, where));
    if (!input || typeof input !== 'object')
      return input;
    const row = record(input, where);
    return Object.fromEntries(Object.entries(row).map(([key, value]) => {
      const compare = ['equals', 'oneOf', 'contains', 'min', 'max'].includes(key);
      const convert = (v: unknown) => {
        if (key === 'actor')
          return actor(v, row.game, where).id;
        if ((key === 'spawns' || compare && (row.field === 'source.key' || row.field === 'target.key')) &&
          typeof v === 'string' && v.includes('/'))
          return actor(v, undefined, where).source ?? fail(where + ': no source for ' + v);
        if (compare && typeof v === 'string') {
          if (row.field === 'location.scene')
            return scene(v, where).scene;
          if (['source.actorId', 'target.actorId', 'facts.allowedActors'].includes(String(row.field)))
            return actor(v, undefined, where).id;
        }
        return resolve(v, where);
      };
      return [key, Array.isArray(value) ? value.map(convert) : convert(value)];
    }));
  }

  const macros = Object.fromEntries(Object.entries(record(macroInput, 'spawn-macros.yml')).map(([name, input]) => {
    const native = /^(oot|mm)-native\/(.+)$/.exec(name);
    if (native) {
      const [, game, form] = native;
      const row = object(input, game === 'oot' ? ['actor', 'params', 'habitat'] : ['actor'], name);
      input = { ...(game === 'oot' ? { name: form } : {}), game, ...row };
    }
    return [name, resolve(input, 'macro ' + name)];
  }));

  function location(input: unknown, where: string, scripted = false): Point {
    const row = object(input, ['scene', 'room', 'setup', 'grotto', 'slot'], where);
    const point: Point = { ...scene(row.scene, where), room: integer(row.room, 255, where + ': room') };
    if (!scripted || row.setup !== 'any')
      point.setup = row.setup === undefined ? 0 : integer(row.setup, 255, where + ': setup');
    if (row.grotto !== undefined) {
      if (point.game !== 'mm')
        fail(where + ': grotto is MM-only');
      point.grotto = integer(row.grotto, 255, where + ': grotto');
    }
    if (row.slot !== undefined) {
      // Scripted encounters can use negative slots for additional enemies.
      if (typeof row.slot !== 'number' || !Number.isSafeInteger(row.slot) || (!scripted && (row.slot < 0 || row.slot > 255)))
        return fail(where + ': invalid slot');
      point.slot = row.slot;
    }
    return point;
  }

  const document = object(spawnInput, ['spawns', 'named', 'policies'], 'spawn-encounters.yml');
  const encounters = new Map<string, Mapping>();
  const roomEnemies = new Map<string, Map<number, string>>();
  const fights = new Map<string, Encounter>();

  function bind(point: Point, slots: number[], id: unknown, unchanged: unknown, wave: unknown, source?: string) {
    if (id === undefined && unchanged === undefined && wave === undefined) return;
    const ids = stringList(typeof id === 'string' ? [id] : id, 'encounter');
    if (!ids.length || (unchanged !== undefined && (typeof unchanged !== 'string' || !unchanged.trim())))
      return fail('Invalid encounter at ' + pointId(point));
    for (const key of ids) {
      const fight: Encounter = fights.get(key) ?? { game: point.game, mq: !!point.mq, vanilla: '', groups: [], areaSets: [] };
      if (fight.game !== point.game || fight.mq !== !!point.mq || !/^[A-Z][A-Z0-9_]*$/.test(key))
        fail('Invalid encounter or mixed layouts: ' + key);
      fight.groups.push({ scene: point.scene!, room: point.room!, setup: point.setup ?? 0, slots, source, grotto: point.grotto,
        unchanged, wave: wave === undefined ? undefined : integer(wave, 255, key) });
      fights.set(key, fight);
    }
  }

  function register(id: string, game: Game, enemy: Actor, sourceKey: string | undefined, locations: string[], options: Mapping) {
    if (encounters.has(id))
      fail('duplicate encounter ' + id);
    const attributes = record(resolve(options, id), id);
    for (const field of ['game', 'actorId', 'sourceKey', 'locations'])
      if (Object.hasOwn(attributes, field))
        fail(id + ': unexpected ' + field);
    encounters.set(id, {
      game, actorId: enemy.id, sourceKey, locations,
      sharedController: false, minibossEncounter: false, excluded: false, ...attributes,
    });
  }

  for (const [name, entries] of Object.entries(record(document.spawns, 'spawns'))) {
    for (const [i, input] of list(entries, name).entries()) {
      const where = name + ' spawn ' + (i + 1);
      const { room, setup, grotto, enemy, slots, aliases, source, encounter, unchanged, wave, ...options } = record(input, where);
      const point = location({ scene: name, room, setup, grotto }, where);
      if (typeof enemy !== 'string')
        return fail(where + ': expected an enemy name');
      const original = actor(enemy, point.game, where);
      const indices = numberList(slots, 255, where + ': slots', false);
      bind(point, indices, encounter, unchanged, wave);
      if (source !== undefined && source !== null)
        fail(where + ': use the enemy source from defs/enemy-actors.yml or null');
      if (aliases !== undefined && indices.length !== 1)
        fail(where + ': aliases require a single slot');
      const extra = aliases === undefined ? [] : list(aliases, where).map(a => location(a, where));
      for (const slot of indices) {
        const points = [{ ...point, slot }, ...extra];
        const ids = points.map(pointId);
        register(ids[0], point.game, original, source === null ? undefined : original.source, ids, options);
        for (const { slot, ...room } of points) {
          const key = pointId(room);
          const bySlot = roomEnemies.get(key) ?? new Map<number, string>();
          if (slot === undefined || bySlot.has(slot))
            return fail(where + ': missing or duplicate slot ' + slot);
          bySlot.set(slot, enemy);
          roomEnemies.set(key, bySlot);
        }
      }
    }
  }

  function named(key: unknown, locations: Point[], input: Mapping) {
    const game = locations[0]?.game;
    if (!game || typeof key !== 'string' || !key.startsWith(game + '-') || locations.some(p => p.game !== game))
      return fail('invalid named encounter or locations for ' + key);
    const { enemy, ...options } = input;
    register(game + '/named/' + key, game, actor(enemy, game, key), key, locations.map(pointId), options);
  }
  for (const [key, input] of Object.entries(record(document.named, 'named'))) {
    const { locations, ...row } = record(input, key);
    named(key, list(locations, key).map(input => {
      const { encounter, unchanged, wave, ...fields } = record(input, key);
      const point = location(fields, key, true);
      bind(point, point.slot === undefined ? [] : [point.slot], encounter, unchanged, wave, key);
      return point;
    }), row);
  }

  function selectSlots(point: Point, enemies: unknown, slots: unknown, where: string) {
    const bySlot = roomEnemies.get(pointId(point));
    if (!bySlot)
      return fail(where + ': no regular spawns in room ' + point.room + ', setup ' + point.setup);
    const names = stringList(enemies, where);
    const selected = slots === undefined
      ? [...bySlot].filter(([, enemy]) => names.includes(enemy)).map(([slot]) => slot).sort((a, b) => a - b)
      : numberList(slots, 255, where, false);
    if (!names.length || selected.some(slot => !names.includes(bySlot.get(slot)!)))
      fail(where + ': slots must belong to the listed enemies');
    for (const enemy of names)
      if (!selected.some(slot => bySlot.get(slot) === enemy))
        fail(where + ': no ' + enemy + ' in the selected slots');
    return selected;
  }

  function singleSpawn(input: unknown, where: string) {
    const { enemy, ...fields } = record(input, where);
    const point = location(fields, where);
    if (enemy !== undefined) {
      if (point.slot !== undefined)
        fail(where + ': use either enemy or slot');
      const slots = selectSlots(point, [enemy], undefined, where);
      if (slots.length !== 1)
        fail(where + ': multiple copies of ' + enemy + ', specify a slot');
      point.slot = slots[0];
    }
    return pointId(point);
  }

  function policyRoom(input: unknown, where: string): EnemySpawnRoom {
    const { scene: name, layout, ...rest } = record(input, where);
    if (name === undefined) {
      const { game } = object(input, ['game'], where);
      if (game !== 'oot' && game !== 'mm')
        return fail(where + ': expected a game or scene');
      return { game };
    }
    const { game, scene: id, mq } = scene(name, where);
    if (layout !== undefined && (layout !== 'both' || game !== 'oot' || mq))
      fail(where + ': use layout: both only on a base OoT scene');
    const { room, setup, slots, enemies, grotto } = object(rest, ['room', 'setup', 'slots', 'enemies', 'grotto'], where);
    const result: EnemySpawnRoom = { game, scene: id };
    if (room !== undefined)
      result.room = integer(room, 255, where);
    if (setup !== undefined || slots !== undefined || enemies !== undefined)
      result.setup = setup === undefined ? 0 : integer(setup, 255, where);
    if (grotto !== undefined)
      result.grotto = integer(grotto, 255, where);
    if (enemies !== undefined) {
      if (layout === 'both')
        fail(where + ': select enemies separately for each layout');
      result.slots = selectSlots({ ...result, mq }, enemies, slots, where);
    } else if (slots !== undefined) {
      result.slots = numberList(slots, 255, where, false);
    }
    if (mq !== undefined && layout !== 'both')
      result.mq = mq;
    return result;
  }

  // Keep shared and single-spawn policies in the same order as the YAML.
  const policies = record(document.policies, 'policies');
  const sharedPolicies: Mapping = {};
  for (const [name, input] of Object.entries(policies)) {
    const { at, encounter, rooms: selectors, ...fields } = record(input, name);
    const rule = record(resolve(fields, name), name);
    if (at !== undefined) {
      const id = singleSpawn(at, name);
      const row = encounters.get(id) ?? fail(name + ': unknown spawn ' + id);
      if (encounter !== undefined || selectors !== undefined)
        fail(name + ': at cannot be combined with rooms or encounter');
      const local = record(row.policies ?? {}, name);
      if (Object.hasOwn(local, name))
        fail(name + ': duplicate local policy');
      row.policies = { ...local, [name]: rule };
      continue;
    }
    const rooms = selectors === undefined ? undefined : list(selectors, name).map(room => policyRoom(room, name));
    if (encounter !== undefined) {
      const { key, ...options } = record(encounter, name);
      if (!rooms || rule.spawns !== undefined)
        return fail(name + ': an inline encounter requires rooms and supplies its own spawns');
      const points = rooms.flatMap(({ slots, ...room }) => {
        if (room.scene === undefined || room.room === undefined || !slots || (room.game === 'oot' && room.mq === undefined))
          return fail(name + ': expected a specific scene, room and slots');
        return slots.map(slot => ({ ...room, slot }));
      });
      named(key, points, options);
      sharedPolicies[name] = { rooms, spawns: [key], ...rule };
    } else {
      sharedPolicies[name] = rooms ? { rooms, ...rule } : rule;
    }
  }

  // Stable registry order is independent of how contributors group the scenes.
  const registry = Object.fromEntries([...encounters.keys()].sort().map(id => [id, encounters.get(id)]));
  return { macros, document: { encounters: registry, sharedPolicies, policyOrder: Object.keys(policies) }, fights };
}

export async function parseEnemyLogic(scenes: Record<string, number>, world: Awaited<ReturnType<typeof parseWorld>>) {
  const [actors, macros, spawns, requirements] = await Promise.all([
    loadYaml('defs/enemy-actors.yml'),
    loadYaml('enemy-logic/spawn-macros.yml'),
    loadYaml('enemy-logic/spawn-encounters.yml'),
    loadYaml('enemy-logic/encounters/*.yml'),
  ]);
  const expanded = expandEnemyLogic(scenes, actors, macros, spawns);
  const { fights } = expanded;
  for (const [id, rule] of Object.entries(requirements)) {
    const fight = fights.get(id);
    if (!fight || typeof rule !== 'string' || !rule.trim())
      return fail('Missing spawns or invalid vanilla requirement: ' + id);
    fight.vanilla = rule;
  }
  for (const [layout, sets] of Object.entries(world)) {
    const game = layout.startsWith('mm') ? 'mm' : 'oot';
    for (const [set, areas] of Object.entries(sets)) {
      for (const [name, area] of Object.entries(areas as Record<string, Mapping>)) {
        const ids = new Set(stringList(area.encounters ?? [], name));
        for (const match of JSON.stringify(area).matchAll(/\b(?:can_clear_encounter|can_defeat_miniboss|can_kill_enemy|can_clear_wave|encounter_shuffled)\s*\(\s*(\w+)/g))
          ids.add(match[1]);
        if (ids.size) area.encounters = [...ids];
        for (const id of ids) {
          const fight = fights.get(id);
          if (!fight || fight.game !== game || fight.mq !== (layout === 'mq'))
            return fail('Unknown encounter or wrong layout: ' + name + '/' + id);
          if (!fight.areaSets.includes(set)) fight.areaSets.push(set);
        }
      }
    }
  }
  for (const [id, fight] of fights) {
    if (!fight.vanilla || !fight.areaSets.length) fail('Missing requirement or unused encounter: ' + id);
    for (const group of fight.groups) {
      if (group.unchanged === 'vanilla') group.unchanged = fight.vanilla;
      if (!group.unchanged && !group.source && fight.game === 'oot') {
        group.unchanged = /^\w+(\(\w+\))?$/.test(fight.vanilla) ? 'base_' + fight.vanilla : fight.vanilla;
      }
    }
  }
  return {
    spawn: compileEnemySpawnPolicies(expanded.macros, expanded.document),
    encounters: Object.fromEntries(fights),
  };
}
