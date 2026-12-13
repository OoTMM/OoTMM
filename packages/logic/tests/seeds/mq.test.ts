import type { Settings } from '@ootmm/core';
import { Monitor, options } from '@ootmm/core';
import { ENTRANCES } from '@ootmm/data';
import { test, expect } from 'vitest';

import type { ItemPlacement } from '../../src';
import { AGE_ADULT, Items, Pathfinder, locationData, makeLocation, makePlayerItem, worldState } from '../../src';
import { makeDeps, makeState } from '../expr/helpers';
import { makeTestSeed } from '../helpers';

test("Can make a seed - MQ", async () => {
  const res = await makeTestSeed("MQ", {
    mqDungeons: { type: 'all' }
  });
  expect(res).toBeDefined();
});

type DoorLayoutCase = {
  name: string;
  mqDungeons: Settings['mqDungeons'];
  jpLayouts: Settings['jpLayouts'];
  keys: Settings['smallKeyShuffleOot'];
  mqDoors: number;
  mqLocks: number;
};

const layouts: DoorLayoutCase[] = [
  { name: 'vanilla', mqDungeons: { type: 'none' }, jpLayouts: { type: 'none' }, keys: 'ownDungeon', mqDoors: 0, mqLocks: 0 },
  { name: 'all MQ and JP', mqDungeons: { type: 'all' }, jpLayouts: { type: 'all' }, keys: 'ownDungeon', mqDoors: 205, mqLocks: 34 },
  { name: 'mixed with keys anywhere', mqDungeons: { type: 'specific', values: ['Fire', 'Spirit', 'Water'] }, jpLayouts: { type: 'all' }, keys: 'anywhere', mqDoors: 77, mqLocks: 14 },
  { name: 'all MQ with fixed keys', mqDungeons: { type: 'all' }, jpLayouts: { type: 'none' }, keys: 'vanilla', mqDoors: 205, mqLocks: 34 },
  { name: 'all MQ with keys removed', mqDungeons: { type: 'all' }, jpLayouts: { type: 'none' }, keys: 'removed', mqDoors: 205, mqLocks: 0 },
];

test.each(layouts)('uses the physical doors and key pools for $name', async ({ mqDungeons, jpLayouts, keys, mqDoors, mqLocks }) => {
  const opts = options({ seed: 'MQ-DOORS', settings: { erDoors: 'full', mqDungeons, jpLayouts, smallKeyShuffleOot: keys } });
  const { worlds: [world] } = await worldState(new Monitor({ onLog: () => {} }), opts);
  const pairs = Object.values(ENTRANCES).filter(e => e.type === 'door' && !(e.id & 1));
  const active = pairs.filter(e => world.areas[e.from]?.exits[e.to]);
  const oot = active.filter(e => e.game === 'oot');
  const mq = oot.filter(e => (e.id >>> 20) === 2);
  expect(mq).toHaveLength(mqDoors);
  expect(oot).toHaveLength(222);
  expect(new Set(oot.map(e => e.id & 0xfffff)).size).toBe(oot.length);
  expect(active.filter(e => e.game === 'mm')).toEqual(pairs.filter(e => e.game === 'mm'));
  expect(mq.filter(e => world.areas[e.from].doorLock)).toHaveLength(mqLocks);

  const mqSlots = new Set(pairs.filter(e => e.game === 'oot' && e.id >>> 20 === 2).map(e => e.id & 0xfffff));
  for (const door of oot) {
    const from = world.areas[door.from];
    const to = world.areas[door.to];
    expect(to.exits[door.from]).toBeDefined();
    expect(to.dungeon).toBe(from.dungeon);
    expect((door.id >>> 20) === 2).toBe(mqSlots.has(door.id & 0xfffff) && world.resolvedFlags.mqDungeons.has(from.dungeon!));
    if ((door.id >>> 20) === 2) {
      expect(to.doorLock?.id).toBe(from.doorLock?.id);
      if (from.doorLock) {
        expect(from.doorLock.id).toBe(door.id);
        expect(to.doorLock?.key).toBe(from.doorLock.key);
        expect(from.doorLock.key.id).toBe('OOT_SMALL_KEY_' + from.dungeon!.toUpperCase());
      }
    }
  }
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
