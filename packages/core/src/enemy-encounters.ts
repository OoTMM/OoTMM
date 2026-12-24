import type { Game } from '@ootmm/data';
import type { EnemyDefinition, EnemyPlan } from './enemies';

import { ENEMY_LOGIC_ENCOUNTERS, ENEMY_LOGIC_GOLD_SKULLTULA, ENEMY_LOGIC_MM_ROOMS, ENEMY_LOGIC_OOT_ROOMS, SCENES, WORLD } from '@ootmm/data';
import { enemyDefinition, enemyPlacementLogicName, mmNativeDefinition, MM_NATIVE_SCENES, ENEMY_GOLD_SKULLTULA_SOURCES, scopedEnemyEncounter } from './enemies';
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

type EnemyReplacement = EnemyPlan[number];
type MmPlacement = NonNullable<EnemyReplacement['placement']>;
type EnemyRoomSlots = {
  scene: number;
  room: number;
  setup: number;
  slots: readonly number[];
  vanilla?: string;
};
type Rooms = readonly (string | EnemyRoomSlots)[];
type EnemyEncounterGroup =
  | { kind: 'slots'; rooms: Rooms; vanillaIfUnchanged?: string; eventVanilla?: string }
  | { kind: 'scripted'; source: string; encounterKind?: EnemyReplacement['kind']; room?: EnemyRoomSlots; vanilla?: string }
  | { kind: 'mm-predicate'; rooms: Rooms; predicate: string };

type EnemyEncounterCase = {
  template: string;
  groups: Readonly<Record<string, EnemyEncounterGroup>>;
};

export type EnemyEncounterDefinition = {
  game: Game;
  layout: 'vanilla' | 'mq' | 'mm' | 'mm_us' | 'mm_jp';
  areaSet: string | readonly string[];
  vanilla: string;
  cases: readonly EnemyEncounterCase[];
  waves?: Readonly<Record<string, readonly string[]>>;
};

type Requirement = { expression: string; changed: boolean; preserve?: boolean };
const encounters = ENEMY_LOGIC_ENCOUNTERS as unknown as Readonly<Record<string, EnemyEncounterDefinition>>;
const roomsByGame: Record<Game, Record<string, readonly EnemyRoomSlots[]>> = { oot: ENEMY_LOGIC_OOT_ROOMS, mm: ENEMY_LOGIC_MM_ROOMS };

function roomSlots(game: Game, rooms: Rooms) {
  return rooms.flatMap(room => {
    if (typeof room !== 'string')
      return [room];
    const slots = roomsByGame[game][room];
    if (!slots)
      throw new Error('Unknown enemy room: ' + room);
    return slots;
  });
}

const scriptedRooms = new Map<string, EnemyRoomSlots[]>();
for (const [id, def] of Object.entries(encounters)) {
  if (!/^[A-Z][A-Z0-9_]*$/.test(id) || !def.vanilla || !def.cases?.length)
    throw new Error('Invalid enemy encounter: ' + id);
  for (const entry of def.cases) {
    const names = new Set([...entry.template.matchAll(/\$([A-Z][A-Z0-9_]*)\b/g)].map(match => match[1]));
    if (!names.size || names.size !== Object.keys(entry.groups).length || Object.keys(entry.groups).some(key => !names.has(key)))
      throw new Error('Invalid encounter template groups: ' + id);
    for (const group of Object.values(entry.groups)) {
      if ('rooms' in group && !roomSlots(def.game, group.rooms).length)
        throw new Error('Empty enemy room: ' + id);
      if (group.kind === 'scripted' && group.room) {
        const rooms = scriptedRooms.get(group.source) ?? [];
        const room = group.room;
        if (!rooms.some(r => roomKey(r) === roomKey(room) && r.slots.join(',') === room.slots.join(',')))
          rooms.push(room);
        scriptedRooms.set(group.source, rooms);
      }
    }
  }
  for (const [wave, keys] of Object.entries(def.waves ?? {})) {
    if (!/^[1-9]\d*$/.test(wave) || def.cases?.length !== 1 || !keys.length || keys.some(key => !def.cases[0].groups[key]))
      throw new Error('Invalid encounter wave: ' + id + '/' + wave);
  }
}
export const ENEMY_SCRIPTED_ROOMS: ReadonlyMap<string, readonly EnemyRoomSlots[]> = scriptedRooms;

function roomKey({ scene, room, setup }: EnemyRoomSlots | MmPlacement) {
  return [scene, room, setup].join('/');
}

const matchesRoomSlot = (binding: EnemyRoomSlots, placement: MmPlacement) => roomKey(binding) === roomKey(placement) && binding.slots.includes(placement.slot);

const conjunction = (rows: readonly EnemyReplacement[]) => [...new Set(rows.map(enemyPlacementLogicName))].join(' && ') || 'true';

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

function mmSlotReplacement(room: EnemyRoomSlots, slot: number, plan: EnemyPlan): EnemyReplacement | undefined {
  const actor = mmNativeActor(room, slot);

  return plan.find(row => row.placement?.scene === room.scene && row.placement.actorOffset === actor.offset);
}

function mmRoomRequirement(room: EnemyRoomSlots, plan: EnemyPlan) {
  let changed = false;
  const requirements = room.slots.map(slot => {
    const replacement = mmSlotReplacement(room, slot, plan);
    if (replacement) {
      changed = true;
      return enemyPlacementLogicName(replacement)!;
    }
    return room.vanilla ?? mmNativeCombat(mmNativeActor(room, slot));
  });
  return { changed, expression: [...new Set(requirements)].map(rule => '(' + rule + ')').join(' && ') || 'true' };
}

function selectorPairs(selector: readonly number[], plan: EnemyPlan, mq: boolean): EnemyReplacement[] {
  const matches = (position: readonly number[]) => selector.every((value, index) => value === position[index]);
  return plan.filter(({ ootr: ootPlacement }) => {
    if (!ootPlacement || ootPlacement.location.mq !== mq)
      return false;
    const { scene, room, setup, slot } = ootPlacement.location;
    return matches([scene, room, setup, slot]) || ootPlacement.aliases.some(matches);
  });
}

function resolveGroup(def: EnemyEncounterDefinition, group: EnemyEncounterGroup, plan: EnemyPlan): Requirement {
  if (group.kind === 'scripted') {
    const row = plan.find(row => row.source === group.source && (group.encounterKind ? row.kind === group.encounterKind : scopedEnemyEncounter(row)));
    if (!row)
      return { changed: false, expression: group.vanilla ?? def.vanilla };
    const room = group.room;
    if (room && def.game === 'mm') {
      const source = enemyDefinition(row.source), target = enemyDefinition(row.target);
      if (!room.slots.every(slot => {
        const actor = mmNativeActor(room, slot);
        return actor.actorId === source.actorId && enemyScriptedRootOffsets[room.scene]?.includes(actor.offset);
      }))
        throw new Error('Unverified scripted enemy encounter: ' + group.source);
      if (source.actorId === 0x15d && target.game === 'mm' && target.actorId === 0x15d)
        return { changed: false, expression: def.vanilla, preserve: true };
    }
    const expression = enemyPlacementLogicName(row);
    if (!expression)
      throw new Error('Missing scripted enemy macro: ' + group.source);
    return { changed: true, expression };
  }

  const rooms = roomSlots(def.game, group.rooms);
  if (group.kind === 'slots') {
    let changed = false;
    const terms: string[] = [];
    if (def.game === 'oot') {
      for (const selector of group.rooms) {
        const slots: string[] = [];
        for (const room of roomSlots('oot', [selector])) {
          for (const slot of room.slots) {
            const rows = selectorPairs([room.scene, room.room, room.setup, slot], plan, def.layout === 'mq');
            if (rows.length) {
              changed = true;
              slots.push(conjunction(rows));
            } else if (room.vanilla) {
              slots.push(room.vanilla);
            } else {
              throw new Error('Missing native OoT slot logic: ' + roomKey(room) + '/' + slot);
            }
          }
        }
        terms.push(slots.map(term => '(' + term + ')').join(' && '));
      }
    } else {
      for (const room of rooms) {
        let selector = room;
        if (group.eventVanilla) {
          const kinds = new Set(room.slots.map(slot => mmNativeActor(room, slot).actorId));
          if (kinds.size === 1)
            selector = { ...room, vanilla: group.eventVanilla };
        }
        const requirement = mmRoomRequirement(selector, plan);
        changed ||= requirement.changed;
        terms.push(requirement.expression);
      }
    }
    const expression = !changed && group.vanillaIfUnchanged !== undefined ? group.vanillaIfUnchanged :
      terms.map(term => '(' + term + ')').join(' && ');
    return { changed, expression };
  }

  const local = plan.filter(row => row.placement && rooms.some(room => matchesRoomSlot(room, row.placement!)));
  return mmPredicate(group.predicate, rooms, local, plan);
}

function mmPredicate(predicate: string, rooms: readonly EnemyRoomSlots[], local: EnemyPlan, plan: EnemyPlan): Requirement {
  const soul = /^soul_enemy\(\s*(SOUL_ENEMY_[A-Z0-9_]+)\s*\)$/.exec(predicate)?.[1];
  const matches = (source: EnemyDefinition) => soul ? source.soulItem === soul :
    source.killMacro === predicate || source.soulMacro === predicate || source.logicMacros.includes(predicate);
  const affected = local.filter(row => matches(enemyDefinition(row.source)));
  if (!affected.length)
    return { changed: false, expression: predicate };
  const remains = rooms.some(room => room.slots.some(slot =>
    !mmSlotReplacement(room, slot, plan) && matches(mmNativeDefinition(mmNativeActor(room, slot)))));
  return { changed: true, expression: (remains ? predicate + ' && ' : '') + conjunction(affected) };
}

export function resolveEnemyEncounter(def: EnemyEncounterDefinition, plan: EnemyPlan, wave?: number): Requirement {
  const keys = wave === undefined ? undefined : def.waves?.[wave];
  if (wave !== undefined && !keys)
    throw new Error('Unknown encounter wave: ' + wave);
  const vanilla = { changed: false, expression: def.vanilla };
  if (!plan.length)
    return vanilla;

  for (const entry of def.cases) {
    let changed = false;
    let preserve = false;
    const template = keys ? keys.map(key => '$' + key).join(' && ') : entry.template;
    const expression = template.replace(/\$([A-Z][A-Z0-9_]*)\b/g, (_, key: string) => {
      const group = entry.groups[key];
      if (!group)
        throw new Error('Unknown encounter group: ' + key);
      const value = resolveGroup(def, group, plan);
      changed ||= value.changed;
      preserve ||= !!value.preserve;
      return '(' + value.expression + ')';
    });
    if (preserve)
      return vanilla;
    if (changed)
      return { changed, expression };
  }
  return vanilla;
}

type LayoutFlags = { mqDungeons: { has(key: string): boolean }; jpLayouts: { has(key: string): boolean } };

const goldSkulltulaAccess: Record<string, Record<string, string>> = ENEMY_LOGIC_GOLD_SKULLTULA;

function isMq(areaSet: string, flags: LayoutFlags) {
  return Object.hasOwn(WORLD.mq, areaSet) && flags.mqDungeons.has(areaSet);
}

export function enemyAreaRules(game: Game, plan: EnemyPlan, flags: LayoutFlags) {
  const goldSkulltula = new Map<string, string>();
  const placements = plan.filter(row => row.placement);
  for (const row of plan) {
    if (row.kind !== 'gold')
      continue;
    const source = ENEMY_GOLD_SKULLTULA_SOURCES.find(source => source.key === row.source)!;
    if (source.game === game)
      goldSkulltula.set(source.location, enemyPlacementLogicName(row)!);
  }

  return (areaSet: string, area: string) => {
    const layout = game === 'oot' && isMq(areaSet, flags) ? 'mq' : game;
    const access = goldSkulltulaAccess[layout + '/' + area];
    const mmLayout = flags.jpLayouts.has(areaSet) ? 'mm_jp' : 'mm_us';
    const areaKey = '/' + areaSet + '/' + area;
    const rooms = game === 'mm' && placements.length ? roomsByGame.mm[mmLayout + areaKey] ?? roomsByGame.mm['mm' + areaKey] : undefined;
    const local = rooms ? placements.filter(row => rooms.some(room => matchesRoomSlot(room, row.placement!))) : [];
    const predicates = new Map<string, string>();
    return (rule: string, location?: string) => {
      const target = location && goldSkulltula.get(location);
      if (rooms && local.length) {
        rule = rule.replace(/\bcan_kill_[A-Za-z0-9_]+\b/g, token => {
          const cached = predicates.get(token);
          if (cached)
            return cached;
          const result = mmPredicate(token, rooms, local, plan);
          const expression = result.changed ? '(' + result.expression + ')' : token;
          predicates.set(token, expression);
          return expression;
        });
      }
      return target ? '(' + (access?.[location!] ?? rule) + ') && ' + target : rule;
    };
  };
}

export function* enemyEncounterSpecializations(game: Game, plan: EnemyPlan, flags: LayoutFlags) {
  const local = plan.filter(row => row.kind !== 'variant' && enemyDefinition(row.source).game === game);
  for (const [id, def] of Object.entries(encounters)) {
    if (def.game !== game)
      continue;
    const areaSets = typeof def.areaSet === 'string' ? [def.areaSet] : def.areaSet;
    if (!areaSets.some(areaSet => game === 'oot'
      ? def.layout === (isMq(areaSet, flags) ? 'mq' : 'vanilla')
      : def.layout === 'mm' || def.layout === (flags.jpLayouts.has(areaSet) ? 'mm_jp' : 'mm_us')))
      continue;
    const resolved = resolveEnemyEncounter(def, local);
    const buffer = resolved.expression;
    yield { name: 'encounter_shuffled', args: [id], buffer: String(resolved.changed) };
    for (const name of ['can_clear_encounter', 'can_kill_enemy', 'can_defeat_miniboss'])
      yield { name, args: [id], buffer };
    for (const wave of Object.keys(def.waves ?? {}))
      yield { name: 'can_clear_wave', args: [id, +wave], buffer: resolveEnemyEncounter(def, local, +wave).expression };
  }
}
