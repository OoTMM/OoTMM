import type { Game } from '@ootmm/data';
import type { EnemyPlan } from './enemies';

import { ENEMY_LOGIC_ENCOUNTERS, ENEMY_LOGIC_GOLD_SKULLTULA, SCENES, WORLD } from '@ootmm/data';
import { registeredEnemySpawns } from './enemy-spawn-rules';
import { enemySpawnLogicName, enemyDefinition, enemyPlacementLogicName, mmNativeDefinition, MM_NATIVE_SCENES, ENEMY_GOLD_SKULLTULA_SOURCES, scopedEnemyEncounter } from './enemies';
import { enemyScriptedRootOffsets } from './enemy-memory';

const ENEMY_SCENE_NAMES = new Map(Object.entries(SCENES).map(([key, id]) => [
  `${key.slice(0, key.indexOf('_')).toLowerCase()}/${id}`,
  key.slice(key.indexOf('_') + 1).toLowerCase().replaceAll('_', ' ').replace(/\b\w/g, ch => ch.toUpperCase()),
]));

ENEMY_SCENE_NAMES.set('oot/65', 'Royal Family’s Tomb');
ENEMY_SCENE_NAMES.set('mm/86', 'Ikana Castle Throne Room');

export function enemySceneName(game: string, scene: number) {
  return ENEMY_SCENE_NAMES.get(`${game}/${scene}`);
}

type EnemyRoomSlots = {
  scene: number;
  room: number;
  setup: number;
  slots: readonly number[];
  grotto?: number;
  source?: string;
  unchanged?: string;
  wave?: number;
};

export type EnemyEncounterDefinition = {
  game: Game;
  mq: boolean;
  areaSets: readonly string[];
  vanilla: string;
  groups: readonly EnemyRoomSlots[];
};

const encounters = ENEMY_LOGIC_ENCOUNTERS as Readonly<Record<string, EnemyEncounterDefinition>>;
const scriptedRooms = new Map<string, EnemyRoomSlots[]>();
for (const def of Object.values(encounters)) {
  for (const group of def.groups) {
    if (!group.source) continue;
    const rooms = scriptedRooms.get(group.source) ?? [];
    if (!rooms.some(r => roomKey(r) === roomKey(group) && r.slots.join(',') === group.slots.join(',')))
      rooms.push(group);
    scriptedRooms.set(group.source, rooms);
  }
}
export const ENEMY_SCRIPTED_ROOMS: ReadonlyMap<string, readonly EnemyRoomSlots[]> = scriptedRooms;

function roomKey({ scene, room, setup }: EnemyRoomSlots) {
  return [scene, room, setup].join('/');
}

function mmNativeActor(room: EnemyRoomSlots, slot: number) {
  const actor = MM_NATIVE_SCENES.find(scene => scene.scene === room.scene)?.maps
    .find(map => map.room === room.room && map.setup === room.setup)?.actors.find(actor => actor.slot === slot);
  if (!actor)
    throw Error('Missing native MM logic slot: ' + roomKey(room) + '/' + slot);
  return actor;
}

function mmNativeCombat(actor: ReturnType<typeof mmNativeActor>): string {
  if (actor.actorId === 0x12d && (actor.params & 0xff) === 2)
    return 'true';
  const native = mmNativeDefinition(actor);
  let combat = 'base_' + native.killMacro;
  if (actor.actorId === 0x24 && (actor.params & 0x1c0) === 0x40 ||
    actor.actorId === 0xc && actor.params & 0x8000 || actor.actorId === 0x4c && (actor.params & 0xff) === 3)
    combat = 'base_can_use_lens && ' + combat;
  return combat;
}

function mmSlotReplacement(room: EnemyRoomSlots, slot: number, plan: EnemyPlan) {
  const actor = mmNativeActor(room, slot);

  return plan.find(row => row.placement?.scene === room.scene && row.placement.grotto === room.grotto &&
    row.placement.actorOffset === actor.offset);
}

function selectorPairs(selector: readonly number[], plan: EnemyPlan, mq: boolean): EnemyPlan {
  const matches = (position: readonly number[]) => selector.every((value, index) => value === position[index]);
  return plan.filter(({ ootr: ootPlacement }) => {
    if (!ootPlacement || ootPlacement.location.mq !== mq)
      return false;
    const { scene, room, setup, slot } = ootPlacement.location;
    return matches([scene, room, setup, slot]) || ootPlacement.aliases.some(matches);
  });
}

function replacements(def: EnemyEncounterDefinition, group: EnemyRoomSlots, slot: number, plan: EnemyPlan) {
  if (group.source)
    return plan.filter(row => row.source === group.source && scopedEnemyEncounter(row));
  if (def.game === 'oot')
    return selectorPairs([group.scene, group.room, group.setup, slot], plan, def.mq);
  const row = mmSlotReplacement(group, slot, plan);
  return row ? [row] : [];
}

export function resolveEnemyEncounter(def: EnemyEncounterDefinition, plan: EnemyPlan, wave?: number) {
  const vanilla = { changed: false, expression: def.vanilla };
  const groups = wave === undefined ? def.groups : def.groups.filter(g => g.wave === wave);
  if (!groups.length) throw new Error('Unknown encounter wave: ' + wave);
  if (!plan.length) return vanilla;

  const terms = new Set<string>();
  let changed = false;
  for (const group of groups) {
    for (const slot of group.slots.length ? group.slots : [-1]) {
      const rows = replacements(def, group, slot, plan);
      if (!rows.length) {
        terms.add(group.unchanged ?? (group.source ? def.vanilla : mmNativeCombat(mmNativeActor(group, slot))));
        continue;
      }
      for (const row of rows) {
        if (row.kind === 'scripted' && def.game === 'mm') {
          const actor = mmNativeActor(group, slot);
          const target = enemyDefinition(row.target);
          if (actor.actorId !== enemyDefinition(row.source).actorId || !enemyScriptedRootOffsets[group.scene]?.includes(actor.offset))
            throw new Error('Unverified scripted enemy encounter: ' + group.source);
          if (actor.actorId === 0x15d && target.game === 'mm' && target.actorId === 0x15d)
            return vanilla;
        }
        const name = enemyPlacementLogicName(row);
        if (!name) throw new Error('Missing enemy macro: ' + row.source);
        terms.add(name);
        changed = true;
      }
    }
  }
  return changed ? { changed, expression: [...terms].map(t => '(' + t + ')').join(' && ') } : vanilla;
}

type LayoutFlags = { mqDungeons: { has(key: string): boolean }; jpLayouts: { has(key: string): boolean } };

const goldSkulltulaAccess: Record<string, Record<string, string>> = ENEMY_LOGIC_GOLD_SKULLTULA;

function isMq(areaSet: string, flags: LayoutFlags) {
  return Object.hasOwn(WORLD.mq, areaSet) && flags.mqDungeons.has(areaSet);
}

const dungeonByScene: Record<number, string> = {
  0: 'DT', 1: 'DC', 2: 'JJ', 3: 'Forest', 4: 'Fire', 5: 'Water', 6: 'Spirit',
  7: 'Shadow', 8: 'BotW', 9: 'IC', 11: 'GTG', 13: 'Ganon',
};

type SpawnAddress = ReturnType<typeof registeredEnemySpawns> extends Generator<infer T> ? T : never;
const byRoom = new Map<string, SpawnAddress[]>();
for (const point of registeredEnemySpawns()) {
  const key = [point.game, point.mq, point.scene, point.room].join('/');
  const entries = byRoom.get(key) ?? [];
  entries.push(point);
  byRoom.set(key, entries);
}

function directSpawn(game: Game, flags: LayoutFlags, plan: EnemyPlan, args: number[], where: string) {
  const [scene, room, slot, setup, grotto] = args;
  const mq = game === 'oot' && flags.mqDungeons.has(dungeonByScene[scene]);
  const points = byRoom.get([game, mq, scene, room].join('/'))?.filter(p =>
    (slot === undefined || slot === p.slot) && (setup === undefined || setup === p.setup) && (grotto === undefined || grotto === p.grotto));
  if (!points?.length)
    throw new Error(where + ' has no matching spawn. Check scene, room and spawn in spawn-key.md.');
  if (slot !== undefined && (new Set(points.map(p => p.grotto)).size > 1 || new Set(points.map(p => p.setup)).size > 1))
    throw new Error(where + ' is ambiguous. Include the setup and, for shared grottos, grotto ID from spawn-key.md.');
  if (!plan.length) return [];
  return points.flatMap(point => {
    if (point.source)
      return plan.filter(row => row.source === point.source && row.kind && row.kind !== 'variant');
    if (game === 'oot')
      return selectorPairs([scene, room, point.setup, point.slot], plan, mq);
    const row = mmSlotReplacement({ ...point, slots: [point.slot] }, point.slot, plan);
    return row ? [row] : [];
  });
}

export function enemyAreaRules(game: Game, plan: EnemyPlan, flags: LayoutFlags) {
  const goldSkulltula = new Map<string, string>();
  for (const row of plan) {
    if (row.kind !== 'gold') continue;
    const source = ENEMY_GOLD_SKULLTULA_SOURCES.find(source => source.key === row.source)!;
    if (source.game === game)
      goldSkulltula.set(source.location, enemyPlacementLogicName(row)!);
  }

  return (areaSet: string, area: string) => {
    const layout = game === 'oot' && isMq(areaSet, flags) ? 'mq' : game;
    const access = goldSkulltulaAccess[layout + '/' + area];
    const spawnRule = (text: string, macro: string, input = '') => {
      if (!/^\s*\d+\s*,\s*\d+(?:\s*,\s*-?\d+(?:\s*,\s*\d+){0,2})?\s*$/.test(input))
        throw new Error(area + ': expected ' + macro + '(scene, room[, spawn[, setup[, grotto]]])');
      const rows = directSpawn(game, flags, plan, input.split(',').map(Number), area + ': ' + text);
      const names = new Set(rows.map(enemySpawnLogicName).filter(Boolean));
      return names.size ? '(' + [...names].map(name => macro + '(' + name + ')').join(' || ') + ')' : 'false';
    };
    return (rule: string, location?: string) => {
      const target = location && goldSkulltula.get(location);
      rule = rule.replace(/\b(ice_block|like_like_spit|mad_scrub_flower|can_hookshot_enemy_(?:short|long))\b(?:\s*\(([^()]*)\))?/g, spawnRule);
      return target ? '(' + (access?.[location!] ?? rule) + ') && ' + target : rule;
    };
  };
}

export function* enemyEncounterSpecializations(game: Game, plan: EnemyPlan, flags: LayoutFlags) {
  const local = plan.filter(row => row.kind !== 'variant' && enemyDefinition(row.source).game === game);
  for (const [id, def] of Object.entries(encounters)) {
    if (def.game !== game || (game === 'oot' && !def.areaSets.some(set => isMq(set, flags) === def.mq)))
      continue;
    const resolved = resolveEnemyEncounter(def, local);
    yield { name: 'encounter_shuffled', args: [id], buffer: String(resolved.changed) };
    for (const name of ['can_clear_encounter', 'can_kill_enemy', 'can_defeat_miniboss'])
      yield { name, args: [id], buffer: resolved.expression };
    for (const wave of new Set(def.groups.map(g => g.wave))) {
      if (wave !== undefined)
        yield { name: 'can_clear_wave', args: [id, wave], buffer: resolveEnemyEncounter(def, local, wave).expression };
    }
  }
}
