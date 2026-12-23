import type { EnemyDefinition, Settings } from '@ootmm/core';
import { Monitor, countMapAdd, enemyDefinition, isMinibossEnemy, options } from '@ootmm/core';
import { ENTRANCES, type EntranceData } from '@ootmm/data';
import { test, expect } from 'vitest';

import type { Item, ItemPlacement, PlayerItems } from '../../src';
import { logicPassEntrances, AGE_ADULT, ItemGroups, Items, Pathfinder, exprTrue, locationData, makeLocation, makePlayerItem, worldState, dungeonControlProgram } from '../../src';
import { makeDeps, makeState } from '../expr/helpers';
import { isPlainDoor, passageHomes, physicalRoom } from '../../src/world/door-rooms';
import { homeKeys } from '../../src/world/home-keys';
import { physicalEntrances } from '../../src/world/doors';
import { makeTestSeed } from '../helpers';

test("Can make a seed - MQ", async () => {
  const res = await makeTestSeed("MQ", {
    mqDungeons: { type: 'all' }
  });
  expect(res).toBeDefined();
});

test('MQ Forest Temple bow room shuffles all three upper enemies and still requires the lower floor', async () => {
  const opts = options({ seed: 'MQ-FOREST-BOW', settings: {
    games: 'oot', mqDungeons: { type: 'specific', values: ['Forest'] },
    enemyShuffleOot: true, soulsEnemyOot: true,
  } });
  const compatibility = new Map(['oot-keese', 'oot-wolfos', 'oot-tektite'].map((key, i) => {
    const enemy = enemyDefinition(key);
    const matches = (target: EnemyDefinition) => target.game === enemy.game &&
      target.actorId === enemy.actorId && target.spawnParams === enemy.spawnParams;
    return [`fight_oot_forest_bow_${i}`, matches] as const;
  }));
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts, [compatibility]);
  const bow = world.enemyPlan.filter(row => row.kind === 'forest-bow');
  expect(bow.map(row => row.source).sort()).toEqual(['oot-forest-bow-0', 'oot-forest-bow-1', 'oot-forest-bow-2']);
  expect(bow.every(row => row.field?.location.mq)).toBe(true);

  const upper = world.areas['OOT Forest Temple Upper Section Of Stalfos Battle Room'];
  const clear = upper.events.OOT_FOREST_MQ_BOW_ROOM_STALFOS_BATTLE_CLEAR;
  const events = new Set(['OOT_FOREST_MQ_UNDER_STALFOS_BATTLE_WOLFOS_CLEAR']);
  const souls = [Items.OOT_SOUL_ENEMY_KEESE, Items.OOT_SOUL_ENEMY_WOLFOS, Items.OOT_SOUL_ENEMY_TEKTITE];
  const items = new Map([Items.OOT_SWORD_KOKIRI, ...souls].map(item => [item, 1]));
  expect(clear.eval(makeState({ items }), makeDeps()).result).toBe(false);
  expect(clear.eval(makeState({ items, events }), makeDeps()).result).toBe(true);
  for (const soul of souls) {
    const missing = new Map(items);
    missing.delete(soul);
    expect(clear.eval(makeState({ items: missing, events }), makeDeps()).result, soul.id).toBe(false);
  }
});

test.each(['none', 'all'] as const)('miniboss-only shuffle targets only the left enemy of the Forest bow pair with MQ set to %s', async type => {
  const opts = options({ seed: 'FOREST-BOW-MINIBOSS', settings: {
    games: 'oot', mqDungeons: { type }, enemyShuffleOotMinibossOnly: true,
  } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const bow = world.enemyPlan.filter(row => row.kind === 'forest-bow');
  expect(bow.map(row => row.source)).toEqual(['oot-forest-bow-1']);
  const target = enemyDefinition(bow[0].target);
  expect(isMinibossEnemy(target.game, target.actorId, target.spawnParams)).toBe(true);
});

type DoorLayoutCase = {
  name: string;
  mqDungeons: Settings['mqDungeons'];
  jpLayouts: Settings['jpLayouts'];
  keys: Settings['smallKeyShuffleOot'];
};

const layouts: DoorLayoutCase[] = [
  { name: 'vanilla', mqDungeons: { type: 'none' }, jpLayouts: { type: 'none' }, keys: 'ownDungeon' },
  { name: 'all MQ and JP', mqDungeons: { type: 'all' }, jpLayouts: { type: 'all' }, keys: 'ownDungeon' },
  { name: 'mixed with keys anywhere', mqDungeons: { type: 'specific', values: ['Fire', 'Spirit', 'Water'] }, jpLayouts: { type: 'all' }, keys: 'anywhere' },
  { name: 'all MQ with fixed keys', mqDungeons: { type: 'all' }, jpLayouts: { type: 'none' }, keys: 'vanilla' },
  { name: 'all MQ with keys removed', mqDungeons: { type: 'all' }, jpLayouts: { type: 'none' }, keys: 'removed' },
];

test.each(layouts)('uses the physical doors and key pools for $name', async ({ mqDungeons, jpLayouts, keys }) => {
  const opts = options({ seed: 'MQ-DOORS', settings: { erDoors: 'full', mqDungeons, jpLayouts, smallKeyShuffleOot: keys } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const pairs = Object.values(ENTRANCES).filter(e => e.type === 'door' && !(e.id & 1));
  const active = pairs.filter(e => world.areas[e.from]?.exits[e.to]);
  const oot = active.filter(e => e.game === 'oot');
  const slots = new Set(pairs.filter(e => e.game === 'oot').map(e => e.id & 0xfffff));
  expect(oot).toHaveLength(slots.size);
  expect(new Set(oot.map(e => e.id & 0xfffff))).toEqual(slots);
  expect(active.filter(e => e.game === 'mm')).toEqual(pairs.filter(e => e.game === 'mm'));

  const mqSlots = new Set(pairs.filter(e => e.game === 'oot' && e.id >>> 20 === 2).map(e => e.id & 0xfffff));
  for (const door of oot) {
    const from = world.areas[door.from];
    const to = world.areas[door.to];
    expect(to.exits[door.from]).toBeDefined();
    expect(to.dungeon).toBe(from.dungeon);
    expect((door.id >>> 20) === 2).toBe(mqSlots.has(door.id & 0xfffff) && world.resolvedFlags.mqDungeons.has(from.dungeon!));
    if ((door.id >>> 20) === 2) {
      const locked = door.locked === 'always' || (door.locked === 'anywhere'
        ? keys === 'anywhere' : door.locked === true && keys !== 'removed');
      expect(!!from.doorLock, door.from).toBe(locked);
      expect(to.doorLock?.id).toBe(from.doorLock?.id);
      if (from.doorLock) {
        expect(from.doorLock.id).toBe(door.id);
        expect(to.doorLock?.key).toBe(from.doorLock.key);
        expect(from.doorLock.key.id).toBe('OOT_SMALL_KEY_' + from.dungeon!.toUpperCase());
      }
    }
  }
});

test.each([0x116900, 0x216900])('Forest well inherits the mixed garden home in scene %i', base => {
  const doors = new Map<number, number>();
  for (const door of Object.values(ENTRANCES)) {
    if (door.type === 'door' && (door.id & ~0xff) === base) {
      const room = physicalRoom(door.id)! & 0xff;
      doors.set(door.id, room === 7 || room === 8 ? 5 : 3);
    }
  }
  const passages = passageHomes(doors);
  expect(passages.get(base | 0x24) ?? passages.get(base | 0x26)).toBe(5);
  for (const id of passages.keys())
    expect(doors.has(id)).toBe(false);
});

const doorShuffleModes = ['none', 'ownDungeon', 'ownGame', 'full'] as const;

test.each(doorShuffleModes)('Jabu rooms provide Ruto locally with door shuffle set to %s', async erDoors => {
  for (const mq of [false, true]) {
    const opts = options({ seed: 'DOOR-RUTO', settings: {
      erDoors, soulsNpcOot: true, mqDungeons: { type: mq ? 'all' : 'none' },
    } });
    const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
    const available = (area: string, soul: boolean) =>
      world.areas['OOT Jabu-Jabu ' + area].events.OOT_RUTO_AVAILABLE?.eval(makeState({
        items: new Map(soul ? [[Items.OOT_SOUL_NPC_RUTO, 1]] : []),
      }), makeDeps()).result ?? false;

    for (const area of mq ? ['Big Octo Room'] : ['Parasite Fork', 'Big Octo']) {
      expect(available(area, false)).toBe(false);
      expect(available(area, true)).toBe(erDoors !== 'none');
    }
    const original = mq ? 'Ruto Section Bottom Floor' : 'Hole Room';
    expect(available(original, false)).toBe(false);
    expect(available(original, true)).toBe(true);
  }
});

test.each(doorShuffleModes)('permanent bars and puzzle shutters with door shuffle set to %s', async erDoors => {
  const opts = options({ seed: 'DOOR-BARS', settings: { erDoors, mqDungeons: { type: 'all' }, soulsEnemyMm: true } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const open = (door: EntranceData, events: string[] = [], items: Item[] = []) =>
    world.areas[door.from].exits[door.to].eval(makeState({
      events: new Set(events), items: new Map(items.map(item => [item, 1])),
    }), makeDeps()).result;

  for (const door of [
    ENTRANCES.OOT_MQ_TEMPLE_FIRE_BOULDER_MAZE_ROOM_DOOR_TO_ABOVE_LAVA_BRIDGE_ROOM,
    ENTRANCES.OOT_MQ_TEMPLE_FIRE_ABOVE_LAVA_BRIDGE_ROOM_DOOR_TO_THIRD_FLOOR_LAVA_ROOM,
    ENTRANCES.OOT_MQ_TEMPLE_FIRE_ABOVE_LAVA_BRIDGE_ROOM_DOOR_TO_MAP_ENCLOSURE,
    ENTRANCES.OOT_MQ_TEMPLE_FIRE_FIRE_WALL_MAZE_ROOM_DOOR_TO_AFTER_HIGHEST_WEST_ROOM,
    ENTRANCES.OOT_MQ_TEMPLE_WATER_MAIN_ROOM_UPPER_DOOR_TO_ELEVATOR_ROOM,
  ]) {
    expect(open(door), door.from).toBe(erDoors !== 'none');
  }

  const bridge = world.areas['MM Stone Tower Temple Water Bridge'];
  const defeatEyegore = bridge.events.MM_STONE_TOWER_BRIDGE_OPEN;
  const goron = Items.MM_MASK_GORON;
  const eyegore = Items.MM_SOUL_ENEMY_EYEGORE;
  expect(defeatEyegore.eval(makeState({ items: new Map([[goron, 1]]) }), makeDeps()).result).toBe(false);
  expect(defeatEyegore.eval(makeState({ items: new Map([[goron, 1], [eyegore, 1]]) }), makeDeps()).result).toBe(true);
  const fromEntrance = ENTRANCES.MM_TEMPLE_STONE_TOWER_ENTRANCE_ROOM_DOOR_TO_EYEGORE_BRIDGE_ROOM;
  expect(open(fromEntrance)).toBe(erDoors !== 'none');
  expect(open(fromEntrance, ['MM_STONE_TOWER_BRIDGE_OPEN'])).toBe(true);
  expect(open(ENTRANCES.MM_TEMPLE_STONE_TOWER_BEFORE_WATER_BRIDGE_DOOR_TO_EYEGORE_BRIDGE_ROOM)).toBe(true);
  for (const door of [
    ENTRANCES.MM_TEMPLE_STONE_TOWER_EYEGORE_BRIDGE_ROOM_DOOR_TO_ENTRANCE_ROOM,
    ENTRANCES.MM_TEMPLE_STONE_TOWER_EYEGORE_BRIDGE_ROOM_DOOR_TO_BEFORE_WATER_BRIDGE,
  ]) {
    expect(open(door, [], [goron, eyegore]), door.from).toBe(false);
    expect(open(door, ['MM_STONE_TOWER_BRIDGE_OPEN']), door.from).toBe(true);
  }

  const gekko = ENTRANCES.MM_TEMPLE_GREAT_BAY_GEKKO_ROOM_BARRED_DOOR_TO_COMPASS_ROOM;
  const garo = ENTRANCES.MM_TEMPLE_STONE_TOWER_LIGHT_ARROW_ROOM_DOOR_TO_WIND_ROOM;
  const ammo = ['MM_ARROWS', 'MM_MAGIC'];
  const iceArrows = [Items.MM_BOW, Items.MM_MAGIC_UPGRADE, Items.MM_ARROW_ICE];
  expect(open(gekko, ammo, iceArrows)).toBe(false);
  expect(open(garo, ammo, iceArrows)).toBe(false);
  expect(open(gekko, ammo, [...iceArrows, Items.MM_SOUL_ENEMY_GEKKO])).toBe(erDoors !== 'none');
  expect(open(garo, ammo, [...iceArrows, Items.MM_SOUL_ENEMY_GARO])).toBe(erDoors !== 'none');

  const main = ENTRANCES.MM_TEMPLE_SNOWHEAD_UPPER_WIZZROBE_ROOM_BARRED_DOOR_TO_MAIN_ROOM;
  const enclosure = ENTRANCES.MM_TEMPLE_SNOWHEAD_UPPER_WIZZROBE_ROOM_DOOR_TO_BOSS_KEY_ENCLOSURE;
  const gate = ENTRANCES.MM_TEMPLE_SNOWHEAD_MAIN_ROOM_DOOR_TO_BOSS_KEY_ENCLOSURE;
  expect(open(ENTRANCES.MM_TEMPLE_SNOWHEAD_BOSS_KEY_ENCLOSURE_DOOR_TO_MAIN_ROOM)).toBe(true);
  expect(open(ENTRANCES.MM_TEMPLE_SNOWHEAD_MAIN_ROOM_DOOR_TO_UPPER_WIZZROBE_ROOM)).toBe(true);
  expect(open(ENTRANCES.MM_TEMPLE_SNOWHEAD_BOSS_KEY_ENCLOSURE_DOOR_TO_UPPER_WIZZROBE_ROOM)).toBe(true);
  expect(open(main)).toBe(false);
  expect(open(enclosure)).toBe(false);
  expect(open(gate)).toBe(false);
  expect(open(gate, ['MM_SHT_WIZZROBE_CLEAR'])).toBe(erDoors !== 'none');
  expect(open(main, ['MM_SHT_WIZZROBE_CLEAR'])).toBe(erDoors !== 'none');
  expect(open(enclosure, ['MM_SHT_WIZZROBE_CLEAR'])).toBe(true);

  const clear = ENTRANCES.OOT_MQ_DEKU_TREE_AFTER_WATER_ROOM_DOOR_TO_WATER_ROOM;
  const torches = ENTRANCES.OOT_MQ_DEKU_TREE_WATER_ROOM_DOOR_TO_AFTER_WATER_ROOM;
  expect(open(clear)).toBe(false);
  expect(open(clear, ['OOT_DEKU_MQ_ROOM_AFTER_WATER_CLEAR'])).toBe(true);
  expect(open(torches, ['OOT_DEKU_MQ_ROOM_AFTER_WATER_CLEAR'])).toBe(false);
  expect(open(torches, ['OOT_MQ_DEKU_WATER_TORCHES'])).toBe(true);
  expect(open(ENTRANCES.OOT_MQ_TEMPLE_FIRE_AFTER_HIGHEST_WEST_ROOM_DOOR_TO_FIRE_WALL_MAZE_ROOM)).toBe(false);
});

test('shuffled doors separate the rooms and checks on opposite sides', async () => {
  const opts = options({ seed: 'DOOR-ACCESS', settings: {
    erDoors: 'ownDungeon', erDoorsMixRooms: true, silverRupeeShuffle: 'anywhere', shufflePotsMm: 'dungeons',
    tricks: ['OOT_DC_JUMP', 'OOT_HAMMER_WALLS'],
  } });
  const { worlds: [world], startingItems, pool } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const enter = (area: string) => {
    world.areas['OOT SPAWN'].exits = { [area]: exprTrue() };
    return new Pathfinder([world], opts.settings, startingItems).run(null, { recursive: true, assumedItems: pool }).ws[0];
  };

  const stairs = 'OOT Dodongo Cavern Stairs Top';
  const crossing = 'OOT Dodongo Cavern Main Room Upper Crossing';
  const bridge = 'OOT Dodongo Cavern Bridge Chest';
  expect(enter(stairs).locations.has(bridge)).toBe(true);

  // Disconnect the door pairs while keeping access to each side from its own room.
  for (const door of Object.values(ENTRANCES)) {
    if (door.type === 'door' && world.areas[door.from])
      delete world.areas[door.from].exits[door.to];
  }
  expect(enter(stairs).locations.has(bridge)).toBe(false);
  const upper = enter(crossing);
  expect(upper.locations.has(bridge)).toBe(true);
  expect(upper.ages.some(age => age.areas.has(stairs))).toBe(false);

  const snowheadLanding = (id: number) => {
    const door = Object.values(ENTRANCES).find(e => e.game === 'mm' && e.id === id)!;
    return enter(door.to).locations;
  };
  const inside = snowheadLanding(0x23c24);
  const outside = snowheadLanding(0x23c25);
  const chest = 'MM Snowhead Temple Boss Key';
  const pot = 'MM Snowhead Temple Pot Central Room Near Boss Key 2';
  expect(inside.has(chest)).toBe(true);
  expect(inside.has(pot)).toBe(false);
  expect(outside.has(chest)).toBe(false);
  expect(outside.has(pot)).toBe(true);

  const maze = enter('OOT Gerudo Training Grounds Maze Side');
  expect(maze.locations.has('OOT Gerudo Training Grounds SR Lava Back Center')).toBe(true);
  expect(maze.ages.some(age => age.areas.has('OOT Gerudo Training Grounds Hammer'))).toBe(false);
  for (const [door, check] of [
    [ENTRANCES.OOT_TEMPLE_FOREST_EAST_GARDEN_DOOR_TO_CHECKERBOARD_ROOM, 'OOT Forest Temple Garden'],
    [ENTRANCES.OOT_TEMPLE_FIRE_JAIL_BELOW_HAMMER_HAMMER_DOOR_TO_FIRE_WALL_MAZE_ROOM, 'OOT Fire Temple Ring Jail'],
    [ENTRANCES.OOT_GERUDO_TRAINING_GROUND_LAVA_ROOM_DOOR_TO_HAMMER_STATUES_ROOM, 'OOT Gerudo Training Grounds SR Lava Back Right'],
    [ENTRANCES.MM_TEMPLE_GREAT_BAY_COMPASS_ROOM_DOOR_TO_GEKKO_ROOM, 'MM Great Bay Temple Boss Key'],
  ] as const) {
    expect(enter(door.from).locations.has(check), check).toBe(true);
    expect(enter(door.to).locations.has(check), check).toBe(false);
  }
});

test.each(['vanilla', 'MQ'])('GTG maze doors land in the correct cages in %s', async layout => {
  const mq = layout === 'MQ';
  const opts = options({ seed: 'GTG-MAZE', settings: { erDoors: 'full', mqDungeons: { type: mq ? 'all' : 'none' } } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const cages = mq
    ? ['Left Room 2', 'Left Room 3', 'Left Room 4', 'Left Room 5', 'Left Room 6', 'Center Room']
    : ['Second Left Cage', 'Third Left Cage', 'Fourth Left Cage', 'Fifth Left Cage', 'Sixth Left Cage', 'Central Cage'];
  const doors = new Map(Object.values(ENTRANCES).filter(e => e.game === 'oot' && e.type === 'door').map(e => [e.id, e]));
  for (let i = 0; i < cages.length - 1; i++) {
    const id = (mq ? 0x200822 : 0x100822) + i * 2;
    const inward = doors.get(id)!;
    const outward = doors.get(id + 1)!;
    expect(world.areas[inward.to].exits['OOT Gerudo Training Grounds Maze ' + cages[i + 1]], inward.to).toBeDefined();
    expect(world.areas[outward.to].exits['OOT Gerudo Training Grounds Maze ' + cages[i]], outward.to).toBeDefined();
  }
});

test('vanilla Ice Cavern requires swimming to surface and sinking to use the underwater door', async () => {
  const opts = options({ seed: 'ICE-CAVERN-PIT', settings: {
    erDoors: 'ownDungeon', erDoorsMixRooms: true, bronzeScale: true, zoraMaskOot: true, agelessMaskZora: true,
  } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const wet = ENTRANCES.OOT_ICE_CAVERN_BOSS_ROOM_DOOR_TO_AFTER_BOSS_CORRIDOR;
  const dry = ENTRANCES.OOT_ICE_CAVERN_BOSS_ROOM_DOOR_TO_PRE_BOSS_CORRIDOR;
  for (const door of [wet, dry])
    world.areas[door.to].exits = {};

  const enter = (door: EntranceData, ...items: Item[]) => {
    world.areas['OOT SPAWN'].exits = { [door.from]: exprTrue() };
    const inventory: PlayerItems = new Map();
    for (const item of [Items.OOT_SWORD_MASTER, ...items])
      countMapAdd(inventory, makePlayerItem(item, 0));
    const state = new Pathfinder([world], opts.settings, inventory).run(null, { recursive: true }).ws[0];
    return {
      sheik: state.locations.has('OOT Ice Cavern Sheik Song'),
      corridor: state.ages.some(age => age.areas.has(wet.to)),
    };
  };

  expect(enter(wet)).toEqual({ sheik: false, corridor: false });
  expect(enter(wet, Items.OOT_BOOTS_IRON)).toEqual({ sheik: false, corridor: true });
  expect(enter(wet, Items.OOT_SCALE)).toEqual({ sheik: true, corridor: false });
  expect(enter(wet, Items.OOT_MASK_ZORA)).toEqual({ sheik: true, corridor: true });
  expect(enter(dry)).toEqual({ sheik: true, corridor: false });
  expect(enter(dry, Items.OOT_BOOTS_IRON)).toEqual({ sheik: true, corridor: true });
});

test('GTG lava separates the Hammer ledge from the Lizalfos side', async () => {
  const opts = options({ seed: 'GTG-LAVA', settings: {
    erDoors: 'ownDungeon', erDoorsMixRooms: true, mmStyleAirMovementOot: false, tricks: [],
  } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const lava = 'OOT Gerudo Training Grounds Lava';
  const ledge = lava + ' Hammer Ledge';
  const across = world.areas[lava].exits[ledge];
  const back = world.areas[ledge].exits[lava];
  const adult = makeState({ age: AGE_ADULT });
  expect(across.eval(adult, makeDeps()).result).toBe(false);
  expect(across.eval(makeState(), makeDeps()).result).toBe(false);
  expect(across.eval(makeState({ age: AGE_ADULT, items: new Map([[Items.OOT_HOOKSHOT, 1]]) }), makeDeps()).result).toBe(false);
  expect(back.eval(adult, makeDeps()).result).toBe(false);
  expect(back.eval(makeState(), makeDeps()).result).toBe(true);
  expect(back.eval(makeState({ age: AGE_ADULT, items: new Map([[Items.OOT_BOOTS_HOVER, 1]]) }), makeDeps()).result).toBe(true);
  expect(across.eval(makeState({ age: AGE_ADULT, items: new Map([[Items.OOT_HOOKSHOT, 2]]) }), makeDeps()).result).toBe(true);
});

test.each(doorShuffleModes)('Snowhead separates cage access from pillar controls with doors set to %s', async erDoors => {
  const opts = options({ seed: 'SNOWHEAD-PILLAR', settings: {
    erDoors, spellFireMm: true, hammerMm: true, erDungeons: 'ownGame', erMajorDungeons: true,
    tricks: ['MM_SHT_HOT_WATER', 'MM_SHT_STICKS_RUN'],
  } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const state = (items: Item[], events: string[] = []) => makeState({
    items: new Map(items.map(item => [item, 1])), events: new Set(events),
  });
  const door = ENTRANCES.MM_TEMPLE_SNOWHEAD_PILLARS_ROOM_DOOR_TO_SWITCH_CAGE;
  const enter = world.areas[door.from].exits[door.to];
  const fire = state([Items.MM_SPELL_FIRE, Items.MM_MAGIC_UPGRADE], ['MM_MAGIC']);
  const hotWater = ['MM_HOT_WATER_NORTH_WINTER', 'MM_HOT_WATER_NORTH_SPRING'];
  expect(enter.eval(state([Items.MM_MASK_GORON, Items.MM_HAMMER]), makeDeps()).result).toBe(false);
  expect(enter.eval(fire, makeDeps()).result).toBe(true);
  expect(enter.eval(state([Items.MM_BOTTLE_EMPTY], hotWater), makeDeps()).result).toBe(false);
  const stickRun = state([Items.MM_BOTTLE_EMPTY], [...hotWater, 'MM_SHT_STICK_RUN']);
  expect(enter.eval(stickRun, makeDeps()).result).toBe(erDoors === 'none');

  const raise = world.areas['MM Snowhead Temple Switch Cage'].events.MM_SNOWHEAD_RAISE_PILLAR;
  const control = world.dungeonControlRules!.MM_SNOWHEAD_RAISE_PILLAR;
  for (const rule of [raise, control]) {
    expect(rule.eval(fire, makeDeps()).result).toBe(false);
    expect(rule.eval(state([Items.MM_MASK_GORON]), makeDeps()).result).toBe(true);
    expect(rule.eval(state([Items.MM_HAMMER]), makeDeps()).result).toBe(true);
  }
  expect(dungeonControlProgram(world)).toBeDefined();
});

test('GTG silver block can only be pushed from the Wolfos side of the pit', async () => {
  const opts = options({ seed: 'GTG-SILVER-BLOCK', settings: {
    erDoors: 'ownDungeon', erDoorsMixRooms: true, goronMaskOot: true, zoraMaskOot: true, tricks: [],
  } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const front = ENTRANCES.OOT_GERUDO_TRAINING_GROUND_PUSH_BLOCK_ROOM_DOOR_TO_SLOPES_ROOM;
  const back = ENTRANCES.OOT_GERUDO_TRAINING_GROUND_PUSH_BLOCK_ROOM_DOOR_TO_PUSH_BLOCK_SIDE_ROOM;
  const ledge = ENTRANCES.OOT_GERUDO_TRAINING_GROUND_PUSH_BLOCK_ROOM_DOOR_TO_STATUE_ROOM;

  /* Isolate the room so no other entrance can supply the push or the switch. */
  for (const door of [front, back, ledge])
    world.areas[door.to].exits = {};
  world.areas['OOT SPAWN'].events.OOT_MAGIC = exprTrue();
  const enter = (door: EntranceData, ...items: Item[]) => {
    world.areas['OOT SPAWN'].exits = { [door.from]: exprTrue() };
    const inventory: PlayerItems = new Map();
    for (const item of items)
      countMapAdd(inventory, makePlayerItem(item, 0));
    const state = new Pathfinder([world], opts.settings, inventory).run(null, { recursive: true }).ws[0];
    return { events: state.events, reached: (area: string) => state.ages.some(age => age.areas.has(area)) };
  };

  for (const strength of [[Items.OOT_MASK_GORON], [Items.OOT_MASK_ZORA], [Items.OOT_STRENGTH, Items.OOT_STRENGTH]]) {
    const trapped = enter(back, ...strength);
    expect(trapped.events.has('OOT_GTG_SILVER_BLOCK_PUSH')).toBe(false);
    expect(trapped.reached(front.from)).toBe(false);
    expect(trapped.reached(ledge.from)).toBe(false);
    const pushed = enter(front, ...strength);
    expect(pushed.reached(back.from)).toBe(true);
    expect(pushed.reached(back.to)).toBe(false);
  }
  expect(enter(front).reached(back.from)).toBe(false);
  expect(enter(ledge).events.has('OOT_GTG_LIKE_LIKE_ROOM')).toBe(true);
  const equipped = [Items.OOT_MASK_GORON, Items.OOT_HOOKSHOT, Items.OOT_LENS, Items.OOT_MAGIC_UPGRADE];
  expect(enter(back, ...equipped).reached(front.from)).toBe(false);
  expect(enter(front, ...equipped).reached(back.to)).toBe(true);
});

test('the switch on the MQ Spirit Temple chest opens the stair door from the Dinolfos room', async () => {
  const opts = options({ seed: 'SPIRIT-MQ', settings: { mqDungeons: { type: 'specific', values: ['Spirit'] }, soulsEnemyOot: true } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const door = ENTRANCES.OOT_MQ_TEMPLE_SPIRIT_ADULT_UPPER_ROOM_DOOR_TO_ADULT_STRAIGHT_STAIRS;
  const forward = world.areas[door.from].exits[door.to];
  const childSword = makeState({ items: new Map([[Items.OOT_SWORD_KOKIRI, 1]]) });
  const adultHammer = makeState({ age: AGE_ADULT, items: new Map([[Items.OOT_HAMMER, 1]]) });

  expect(forward.eval(makeState(), makeDeps()).result).toBe(false);
  expect(forward.eval(childSword, makeDeps()).result).toBe(true);
  expect(forward.eval(adultHammer, makeDeps()).result).toBe(true);
  expect(world.areas[door.to].exits[door.from].eval(makeState(), makeDeps()).result).toBe(true);
});

test('rejects an unsafe MQ Spirit key layout and accepts the same keys placed outside the dungeon', async () => {
  const opts = options({ seed: 'MQ-SPIRIT-KEYS', settings: {
    games: 'oot', logic: 'allLocations', smallKeyShuffleOot: 'vanilla',
    mqDungeons: { type: 'specific', values: ['Fire', 'Water', 'Spirit'] },
  } });
  const { worlds, fixedLocations, startingItems, pool } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const items: ItemPlacement = new Map();
  for (const loc of fixedLocations) {
    const { id, world } = locationData(loc);
    items.set(loc, makePlayerItem(worlds[world!].checkItems.get(id)!, world!));
  }
  const pathfinder = new Pathfinder(worlds, opts.settings, startingItems);
  expect(pathfinder.checkDoorProgression(items, pool)).toBe(false);

  for (const [chest, destination] of [
    ['Topmost Chest', 'Top Left'],
    ['Paradox Chest', 'Top Right'],
    ['Child Upper Ledge Chest', 'Bottom Left'],
  ]) {
    const source = makeLocation('OOT MQ Spirit Temple ' + chest, 0);
    const key = items.get(source)!;
    expect(key.item).toBe(Items.OOT_SMALL_KEY_SPIRIT);
    items.delete(source);
    items.set(makeLocation("OOT Mido's House " + destination, 0), key);
  }
  expect(pathfinder.checkDoorProgression(items, pool)).toBe(true);
});

test('Own Dungeon small keys and boss keys follow the entrance in mixed rooms', async () => {
  const { worlds: [world], items } = await makeTestSeed('ROOM-STATS', {
    logic: 'none', erDoors: 'ownDungeon', erDoorsMixRooms: true,
    smallKeyShuffleOot: 'ownDungeon', smallKeyShuffleMm: 'ownDungeon',
    bossKeyShuffleOot: 'ownDungeon', bossKeyShuffleMm: 'ownDungeon',
  });
  expect(world.roomExchanges!.length).toBeGreaterThan(0);
  for (const [room, home] of world.roomExchanges!) {
    for (const loc of room.names.flatMap(name => Object.keys(world.areas[name].locations))) {
      expect(world.dungeons[room.dungeon].has(loc)).toBe(false);
      expect(world.dungeons[home.dungeon].has(loc)).toBe(true);
    }
  }
  const keyHomes = new Map<Item, string>();
  for (const [home, keys] of homeKeys) {
    keyHomes.set(keys.key, home);
    if (keys.boss)
      keyHomes.set(keys.boss, home);
  }
  const checked = new Set<string>();
  for (const [location, { item }] of items) {
    const home = keyHomes.get(item);
    if (!home)
      continue;
    const id = locationData(location).id;
    const dungeon = Object.keys(world.dungeons).find(d => world.dungeons[d].has(id));
    expect(dungeon, item.id + ' at ' + id).toBe(home);
    checked.add(item === homeKeys.get(home)!.key ? 'small' : 'boss');
  }
  expect(checked).toEqual(new Set(['small', 'boss']));
});

test('an enemy reroll can replace a mixed layout that fails validation', async () => {
  const opts = options({ seed: 'ROOM-STATS', settings: {
    erDoors: 'ownDungeon', erDoorsMixRooms: true,
  } });
  const state = await worldState(new Monitor({ onLog: () => {} }), opts);
  const candidate = logicPassEntrances({ ...state, settings: { ...state.settings, logic: 'none' } });
  const finder = new Pathfinder(candidate.worlds, state.settings, state.startingItems);
  const reached = finder.run(null, { assumedItems: candidate.allItems, recursive: true });
  expect(reached.locations.size).toBeLessThan(candidate.worlds[0].locations.size);
  const { worlds: [world] } = logicPassEntrances({ ...state, enemyRetryWorlds: candidate.worlds });
  expect(world.entranceOverrides).not.toEqual(candidate.worlds[0].entranceOverrides);
}, 180000);

test('mixed rooms keep the destination dungeon and leave minor dungeons bossless', async () => {
  const opts = options({ seed: 'HOME', settings: {
    logic: 'none', erDoors: 'ownDungeon', erDoorsMixRooms: true,
    erDungeons: 'full', erMajorDungeons: true, erMinorDungeons: true,
  } });
  opts.settings.plando.entrances.OOT_DEKU_TREE = 'MM_TEMPLE_WOODFALL';
  const state = await worldState(new Monitor({ onLog: () => {} }), opts);
  const { worlds: [world] } = logicPassEntrances(state);
  expect(world.entranceOverrides.get('OOT_DEKU_TREE')).toBe('MM_TEMPLE_WOODFALL');
  expect(world.areas[ENTRANCES.MM_TEMPLE_WOODFALL.to].dungeon).toBe('WF');
  expect(world.roomExchanges?.length).toBeGreaterThan(0);
  for (const [room, home] of world.roomExchanges!) {
    for (const door of room.doors)
      expect(world.areas[ENTRANCES[door].from].dungeon).toBe(home.dungeon);
  }
  for (const entrance of ['OOT_BOTTOM_OF_THE_WELL', 'OOT_ICE_CAVERN', 'OOT_GERUDO_TRAINING_GROUNDS'] as const) {
    const reachable = new Set([ENTRANCES[entrance].to]);
    for (const name of reachable) {
      const area = world.areas[name];
      expect(area.boss, name).toBe(false);
      for (const exit of Object.keys(area.exits)) {
        if (world.areas[exit]?.dungeon)
          reachable.add(exit);
      }
    }
  }
});

test.each(['none', 'full'] as const)('mixing has no effect with doors off and dungeon ER set to %s', async erDungeons => {
  const shuffle = async (erDoorsMixRooms: boolean) => {
    const opts = options({ seed: 'DOORS-OFF', settings: { logic: 'none', erDungeons, erMajorDungeons: erDungeons === 'full' } });
    opts.settings.erDoorsMixRooms = erDoorsMixRooms;
    const state = await worldState(new Monitor({ onLog: () => {} }), opts);
    return logicPassEntrances(state).worlds[0];
  };
  const normal = await shuffle(false);
  const toggled = await shuffle(true);
  expect(toggled.roomExchanges).toBeUndefined();
  expect(toggled.entranceOverrides).toEqual(normal.entranceOverrides);
  expect(toggled.regions).toEqual(normal.regions);
});

test.each([false, true])('mixed doors stay within their assigned dungeon (decoupled=%s)', async erDecoupled => {
  const opts = options({ seed: 'ROOM-STATS', settings: {
    logic: 'none', erDoors: 'ownDungeon', erDoorsMixRooms: true, erDecoupled,
  } });
  const state = await worldState(new Monitor({ onLog: () => {} }), opts);
  const { worlds: [world] } = logicPassEntrances(state);
  expect(world.roomExchanges!.length).toBeGreaterThan(0);
  if (!erDecoupled) {
    const changes = new Map<string, number>();
    for (const [room, home] of world.roomExchanges!) {
      changes.set(room.dungeon, (changes.get(room.dungeon) ?? 0) - room.doors.length);
      changes.set(home.dungeon, (changes.get(home.dungeon) ?? 0) + room.doors.length);
    }
    for (const delta of changes.values())
      expect(Math.abs(delta) % 2).toBe(0);
  }
  for (const [src, dst] of world.entranceOverrides) {
    const door = ENTRANCES[src as keyof typeof ENTRANCES];
    if (door.type !== 'door')
      continue;
    const target = ENTRANCES[dst as keyof typeof ENTRANCES];
    const area = world.areas[door.from];
    const other = world.areas[target.to];
    expect(area.dungeon, src).toBe(other.dungeon);
    const paired = world.entranceOverrides.get(target.reverse!) === door.reverse;
    if (!erDecoupled)
      expect(paired, src).toBe(true);
    if (paired)
      expect(area.doorLock?.id, src).toBe(other.doorLock?.id);
    else if (area.doorLock)
      expect(area.doorLock.id, src).toBe(door.id);
  }
});

test.each(['ownDungeon', 'full'] as const)('Ganon’s boss doors stay paired through the pot room with %s door shuffle', async erDoors => {
  const opts = options({ seed: 'GANON-BOSS-DOORS', settings: {
    logic: 'none', erDoors, erDoorsMixRooms: erDoors === 'ownDungeon', erDecoupled: erDoors === 'full',
    erBoss: 'full', erDungeons: 'full', erGanonTower: true, ganonBossKey: 'custom',
  } });
  Object.assign(opts.settings.specialConds.GANON_BK, { count: 8, stones: true, medallions: true, remains: true });
  const state = await worldState(new Monitor({ onLog: () => {} }), opts);
  const { worlds: [world] } = logicPassEntrances(state);
  const stairs = 'OOT Ganon Castle Tower Staircase Before Boss Door';
  const pots = 'OOT Ganon Castle Tower Lower Arena';
  const final = 'OOT Ganon Castle Tower Final Staircase';
  const boss = 'OOT Ganon Castle Tower Boss';
  const rewards = [...ItemGroups.DUNGEON_REWARDS];
  const inventory = (count: number) => makeState({
    settings: opts.settings, items: new Map(rewards.slice(0, count).map(item => [item, 1])),
  });
  for (const [from, to] of [[stairs, pots], [pots, stairs], [pots, final], [final, pots], [final, boss]]) {
    expect(world.areas[from].dungeon, from).toBe('Tower');
    const exit = world.areas[from].exits[to];
    expect(exit, from + ' -> ' + to).toBeDefined();
    expect(exit.eval(inventory(7), makeDeps()).result).toBe(false);
    expect(exit.eval(inventory(8), makeDeps()).result).toBe(true);
  }
  const overrides = physicalEntrances(world);
  const bosses = Object.keys(ENTRANCES).filter(name => ENTRANCES[name as keyof typeof ENTRANCES].type === 'boss');
  expect(new Set(bosses.map(name => overrides.get(name) ?? name))).toEqual(new Set(bosses));
});

for (const erBoss of ['none', 'full'] as const) {
  test('mixed boss approaches preserve assigned bosses with boss shuffle ' + erBoss, async () => {
    const opts = options({ seed: 'ROOM-STATS', settings: {
      logic: 'none', erDoors: 'ownDungeon', erDoorsMixRooms: true, erBoss,
    } });
    const state = await worldState(new Monitor({ onLog: () => {} }), opts);
    const { worlds: [world] } = logicPassEntrances(state);
    const overrides = physicalEntrances(world);
    const moved = world.roomExchanges!.filter(([a]) => a.boss);
    expect(moved.length).toBeGreaterThan(0);
    const homes = new Set<string>();
    for (const [room, home] of moved) {
      expect(room.dungeon).not.toBe(home.dungeon);
      expect(homes.has(home.dungeon)).toBe(false);
      homes.add(home.dungeon);
      const target = world.entranceOverrides.get(home.boss!) ?? home.boss!;
      expect(overrides.get(room.boss!)).toBe(target);
      const from = world.areas[ENTRANCES[room.boss!].from];
      const to = ENTRANCES[target as keyof typeof ENTRANCES].to;
      expect(from.dungeon).toBe(home.dungeon);
      expect(world.areas[to].dungeon).toBe(home.dungeon);
      expect(from.exits[to]).toBeDefined();
      const expr = JSON.stringify(from.exits[to]);
      if (['DC', 'JJ', 'DT'].includes(room.dungeon)) {
        expect(expr).not.toContain('_BOSS_KEY_');
      } else {
        const game = ENTRANCES[home.boss!].game.toUpperCase();
        expect(expr).toContain(game + '_BOSS_KEY_' + (home.dungeon === 'IST' ? 'ST' : home.dungeon.toUpperCase()));
      }
    }
  });
}

for (const pouches of ['none', 'all'] as const) {
  test('own dungeon silver rupees follow mixed puzzle rooms with pouches ' + pouches, async () => {
    const { worlds: [world], items } = await makeTestSeed('MIX-0', {
      logic: 'none', erDoors: 'ownDungeon', erDoorsMixRooms: true,
      silverRupeeShuffle: 'ownDungeon', silverRupeePouches: { type: pouches },
      mqDungeons: { type: pouches },
    });
    const homes = new Map<string, Set<string>>();
    const puzzles = new Map<string, string>();
    const counts = new Map<string, number>();
    let foreign = false;
    for (const [home, locations] of Object.entries(world.dungeons)) {
      homes.set(home, locations);
      for (const id of locations) {
        const rupee = world.checkItems.get(id)?.id;
        if (!rupee?.startsWith('OOT_RUPEE_SILVER_'))
          continue;
        const item = pouches === 'all' ? rupee.replace('RUPEE_', 'POUCH_') : rupee;
        expect(puzzles.get(item) ?? home).toBe(home);
        puzzles.set(item, home);
        counts.set(item, pouches === 'all' ? 1 : (counts.get(item) ?? 0) + 1);
        foreign ||= !rupee.startsWith('OOT_RUPEE_SILVER_' + home.toUpperCase());
      }
    }
    expect(foreign).toBe(true);
    for (const [location, { item }] of items) {
      if (!/^OOT_(RUPEE|POUCH)_SILVER_/.test(item.id))
        continue;
      expect(homes.get(puzzles.get(item.id)!), item.id).toContain(locationData(location).id);
      counts.set(item.id, counts.get(item.id)! - 1);
    }
    expect(new Set(counts.values())).toEqual(new Set([0]));
  }, 60000);
}

for (const mode of ['ownDungeon', 'anywhere', 'vanilla', 'removed', 'rings'] as const) {
  test('mixed rooms have one home and count each shared lock once with ' + mode, async () => {
    const rings = mode === 'rings';
    const shuffle = mode === 'rings' ? 'ownDungeon' : mode;
    const opts = options({ seed: 'ROOM-STATS', settings: {
      logic: 'none', erDoors: 'ownDungeon', erDoorsMixRooms: true,
      mqDungeons: { type: rings || mode === 'vanilla' ? 'all' : 'none' },
      smallKeyShuffleOot: shuffle, smallKeyShuffleMm: shuffle,
      smallKeyRingOot: { type: rings ? 'all' : 'none' },
      smallKeyRingMm: { type: rings ? 'all' : 'none' },
    } });
    const state = await worldState(new Monitor({ onLog: () => {} }), opts);
    const { worlds: [world], pool, fixedLocations } = logicPassEntrances(state);
    const original = state.worlds[0].areas;
    const rooms = new Map<number, string>();
    const locks = new Map<string, Set<number>>();
    let plain = 0, gated = 0;
    for (const [name, door] of Object.entries(ENTRANCES)) {
      if (door.type !== 'door' || !world.areas[door.from]?.dungeon)
        continue;
      const room = physicalRoom(door.id);
      if (room === undefined)
        continue;
      const area = world.areas[door.from];
      const dungeon = area.dungeon!;
      if (rooms.has(room))
        expect(rooms.get(room), name).toBe(dungeon);
      rooms.set(room, dungeon);
      const target = ENTRANCES[(world.entranceOverrides.get(name) ?? name) as keyof typeof ENTRANCES];
      const other = world.areas[target.to];
      expect(other.doorLock?.id, name).toBe(area.doorLock?.id);
      if (original[door.from].doorLock && !original[target.to].doorLock) {
        const normal = isPlainDoor(ENTRANCES[target.reverse!].id);
        expect(!!area.doorLock, name).toBe(normal && mode !== 'removed');
        if (normal) ++plain;
        else ++gated;
      }
      if (!area.doorLock)
        continue;
      expect(area.doorLock.key, name).toBe(homeKeys.get(dungeon)!.key);
      expect(area.doorLock.ring, name).toBe(homeKeys.get(dungeon)!.ring);
      const ids = locks.get(dungeon) ?? new Set<number>();
      ids.add(area.doorLock.id);
      locks.set(dungeon, ids);
    }
    expect(plain).toBeGreaterThan(0);
    expect(gated).toBeGreaterThan(0);
    const count = (item: typeof Items.OOT_SMALL_KEY_DT) =>
      (pool.get(makePlayerItem(item, 0)) ?? 0) +
      [...fixedLocations].filter(loc => world.checkItems.get(locationData(loc).id) === item).length;
    for (const [home, keys] of homeKeys) {
      const total = locks.get(home)?.size ?? 0;
      expect(count(keys.key), home).toBe(rings ? 0 : total);
      expect(count(keys.ring), home).toBe(rings && total ? 1 : 0);
    }
    for (const [room, home] of world.roomExchanges!) {
      if (room.boss)
        expect(count(homeKeys.get(home.dungeon)!.boss!)).toBe(['DT', 'DC', 'JJ'].includes(room.dungeon) ? 0 : 1);
    }
  });
}
