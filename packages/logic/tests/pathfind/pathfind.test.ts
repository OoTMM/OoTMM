import { describe, it, expect } from 'vitest';
import type { ItemPlacement, Location, World, WorldArea } from '../../src';

import { makeSettings, Monitor, Random } from '@ootmm/core';
import { Items, makePlayerItem, Pathfinder, makeLocation, exprTrue, exprFalse, exprHas, exprEvent, exprOr, logicPassAnalysisFoolish, logicPassItemProperties } from '../../src';

/*
 * Check metadata (type, item) lives in the global CHECKS_BY_LOCATION table rather
 * than on the world, so locations used here have to be real ids — the pathfinder
 * resolves them whenever it collects an item.
 */
const LOC_A = 'OOT Kokiri Forest Kokiri Sword Chest';
const LOC_B = 'OOT Kokiri Forest Storms Grotto';
const LOC_LOCKED = 'OOT Lost Woods Grotto Generic';
const LOC_REWARD = 'OOT Sacred Meadow Grotto';

const SETTINGS = makeSettings({
  goal: 'ganon',
  games: 'oot',
  triforceGoal: 1,
});

function makeArea(overrides: Partial<WorldArea> = {}): WorldArea {
  return {
    game: 'oot',
    boss: false,
    ageChange: false,
    dungeon: null,
    time: 'still',
    region: 'NONE',
    exits: {},
    events: {},
    locations: {},
    gossip: {},
    stay: null,
    ...overrides,
  };
}

function makeWorld(areas: World['areas'], locations: string[] = []): World {
  return {
    areas,
    dungeons: {},
    dungeonsBossAreas: {},
    regions: {},
    gossip: {},
    locations: new Set(locations),
    checkItems: new Map(locations.map(l => [l, Items.NOTHING])),
    songLocations: new Set(),
    warpLocations: new Set(),
    enemyPlan: [],
    prices: [],
    songEventsOot: [],
    songEventsMm: [],
    bossIds: [],
    preCompleted: new Set(),
    entranceOverrides: new Map(),
    entranceOverridesRev: new Map(),
    dungeonsEntrances: new Map(),
    resolvedFlags: {} as any,
    exprParsers: {} as any,
  };
}

describe('Pathfinder', () => {
  describe('basic reachability', () => {
    it('follows a long cycle of entrances with age changes', () => {
      const areas: World['areas'] = {
        'OOT SPAWN': makeArea({ events: { OOT_TIME_TRAVEL_AT_WILL: exprTrue() }, exits: { 'room-0': exprTrue() } }),
      };
      const length = 5000;
      for (let i = 0; i < length; ++i) {
        areas[`room-${i}`] = makeArea({
          ageChange: true,
          exits: { [`room-${(i + 1) % length}`]: exprTrue() },
        });
      }
      areas[`room-${length - 1}`].locations[LOC_A] = exprTrue();
      const world = makeWorld(areas, [LOC_A]);
      const state = new Pathfinder([world], SETTINGS, new Map()).run(null, { recursive: true });
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(true);
      for (const age of state.ws[0].ages)
        expect(age.areas.size).toBe(length + 1);
    });

    it('finds no locations when the world has none', () => {
      const world = makeWorld({ 'OOT SPAWN': makeArea() });
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null);
      expect(state.locations.size).toBe(0);
    });

    it('reaches a free location in the spawn area', () => {
      const world = makeWorld(
        { 'OOT SPAWN': makeArea({ locations: { [LOC_A]: exprTrue() } }) },
        [LOC_A],
      );
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null);
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(true);
    });

    it('does not reach a location whose condition is false', () => {
      const world = makeWorld(
        { 'OOT SPAWN': makeArea({ locations: { [LOC_A]: exprFalse() } }) },
        [LOC_A],
      );
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null);
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(false);
    });
  });

  describe('connected areas', () => {
    it('reaches a location in a directly connected area', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { 'OOT Area A': exprTrue() } }),
        'OOT Area A': makeArea({ locations: { [LOC_A]: exprTrue() } }),
      }, [LOC_A]);
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null);
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(true);
    });

    it('cannot reach a location behind a false exit', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { 'OOT Area A': exprFalse() } }),
        'OOT Area A': makeArea({ locations: { [LOC_A]: exprTrue() } }),
      }, [LOC_A]);
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null);
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(false);
    });
  });

  it('keeps both cross-world hint alternatives and ignores an unused copy for the other player', async () => {
    const settings = makeSettings({ mode: 'multi', players: 2, games: 'oot', goal: 'ganon', probabilisticFoolish: true });
    const first = makeWorld({
      'OOT SPAWN': makeArea({
        locations: { [LOC_A]: exprTrue(), [LOC_B]: exprTrue(), [LOC_LOCKED]: exprTrue() },
        events: { OOT_GANON: exprHas(Items.OOT_HOOKSHOT, 1) },
      }),
    }, [LOC_A, LOC_B, LOC_LOCKED]);
    const either = exprOr([exprHas(Items.OOT_BOW, 1), exprHas(Items.OOT_SWORD, 1)]);
    const second = makeWorld({
      'OOT SPAWN': makeArea({ locations: { [LOC_REWARD]: either }, events: { OOT_GANON: either } }),
    }, [LOC_REWARD]);
    const items: ItemPlacement = new Map([
      [makeLocation(LOC_A, 0), makePlayerItem(Items.OOT_BOW, 1)],
      [makeLocation(LOC_B, 0), makePlayerItem(Items.OOT_SWORD, 'all')],
      [makeLocation(LOC_LOCKED, 0), makePlayerItem(Items.OOT_BOW, 0)],
      [makeLocation(LOC_REWARD, 1), makePlayerItem(Items.OOT_HOOKSHOT, 0)],
    ]);
    const random = new Random();
    await random.seed('multiworld hints');
    const { analysis } = logicPassAnalysisFoolish({
      settings, worlds: [first, second], items, random, monitor: new Monitor({ onLog: () => {} }),
      startingItems: new Map(), fixedLocations: new Set(), ...logicPassItemProperties({ settings }),
      analysis: { spheres: [], paths: [], required: new Set(), unreachable: new Set(), useless: new Set() },
    });
    expect(analysis.useless).toEqual(new Set([makeLocation(LOC_LOCKED, 0)]));
  });

  describe('small key progression', () => {
    const water = makePlayerItem(Items.OOT_SMALL_KEY_WATER, 0);
    const forest = makePlayerItem(Items.OOT_SMALL_KEY_FOREST, 0);

    function door(id: number, exit: string, key = water) {
      const ring = key === water ? Items.OOT_KEY_RING_WATER : Items.OOT_KEY_RING_FOREST;
      return makeArea({
        doorLock: { id, room: 'OOT SPAWN', key: key.item, ring },
        exits: { [exit]: exprTrue() },
      });
    }

    it('rejects a key that can be stranded by spending both starting keys on one path', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { left: exprTrue(), right: exprTrue() } }),
        left: door(1, 'hall'),
        right: door(2, 'chest'),
        hall: makeArea({ locations: { [LOC_A]: exprTrue() }, exits: { deeper: exprTrue() } }),
        deeper: door(3, 'end'),
        end: makeArea({ events: { OOT_GANON: exprTrue() } }),
        chest: makeArea({ locations: { [LOC_B]: exprTrue() } }),
      }, [LOC_A, LOC_B]);
      const pf = new Pathfinder([world], SETTINGS, new Map([[water, 2]]));
      const unsafe = new Map([[makeLocation(LOC_B, 0), water]]);
      const safe = new Map([[makeLocation(LOC_A, 0), water]]);

      expect(pf.run(null, { items: unsafe, recursive: true }).goal).toBe(true);
      expect(pf.checkKeyPlacement(unsafe, new Map(), 0, water.item)).toBe(false);
      expect(pf.checkDoorProgression(unsafe)).toBe(false);
      expect(pf.checkKeyPlacement(safe, new Map(), 0, water.item)).toBe(true);
      expect(pf.checkDoorProgression(safe)).toBe(true);
    });

    it.each(['allLocations', 'beatable'] as const)('rechecks a losing door choice when a teammate can return a key ring (%s)', logic => {
      const settings = makeSettings({ mode: 'multi', players: 2, games: 'oot', goal: 'ganon', logic });
      const first = makeWorld({
        'OOT SPAWN': makeArea({ exits: { left: exprTrue(), middle: exprTrue(), right: exprTrue() } }),
        left: door(1, 'goal'),
        middle: door(2, 'sword'),
        right: door(3, 'chest'),
        goal: makeArea({ locations: { [LOC_A]: exprTrue() }, events: { OOT_GANON: exprTrue() } }),
        sword: makeArea({ locations: { [LOC_B]: exprTrue() } }),
        chest: makeArea({ locations: { [LOC_LOCKED]: exprTrue() } }),
      }, [LOC_A, LOC_B, LOC_LOCKED]);
      const second = makeWorld({
        'OOT SPAWN': makeArea({
          locations: { [LOC_REWARD]: exprHas(Items.OOT_SWORD, 1) },
          events: { OOT_GANON: exprTrue() },
        }),
      }, [LOC_REWARD]);
      const ring = makePlayerItem(Items.OOT_KEY_RING_WATER, 0);
      const reward = makeLocation(LOC_REWARD, 1);
      const items: ItemPlacement = new Map([
        [makeLocation(LOC_A, 0), ring],
        [makeLocation(LOC_B, 0), makePlayerItem(Items.OOT_SWORD, 1)],
        [makeLocation(LOC_LOCKED, 0), ring],
        [reward, ring],
      ]);
      const pf = new Pathfinder([first, second], settings, new Map([[water, 1]]));
      for (const available of [false, true, false]) {
        const forbiddenLocations = new Set(available ? [] : [reward]);
        const opts = { items, recursive: true, stopAtGoal: true, forbiddenLocations };
        expect(pf.run(null, { ...opts, goalOnly: true }).goal).toBe(available);
        expect(pf.run(null, opts).goal).toBe(available);
      }
    });

    it.each(['allLocations', 'beatable'] as const)('protects a teammate’s key refund and its prerequisite from foolish hints (%s)', async logic => {
      const settings = makeSettings({ mode: 'multi', players: 2, games: 'oot', goal: 'ganon', logic, probabilisticFoolish: true });
      const first = makeWorld({
        'OOT SPAWN': makeArea({ exits: { left: exprTrue(), right: exprTrue() } }),
        left: door(1, 'hall'),
        right: door(2, 'goal'),
        hall: makeArea({ locations: { [LOC_A]: exprTrue() }, exits: { deeper: exprTrue() } }),
        deeper: door(3, 'empty'),
        empty: makeArea(),
        goal: makeArea({ events: { OOT_GANON: exprTrue() } }),
      }, [LOC_A]);
      const second = makeWorld({
        'OOT SPAWN': makeArea({
          locations: { [LOC_B]: exprHas(Items.OOT_SWORD, 1), [LOC_REWARD]: exprTrue() },
          events: { OOT_GANON: exprTrue() },
        }),
      }, [LOC_B, LOC_REWARD]);
      const worlds = [first, second];
      const startingItems = new Map([[water, 2]]);
      const items: ItemPlacement = new Map([
        [makeLocation(LOC_A, 0), makePlayerItem(Items.OOT_SWORD, 1)],
        [makeLocation(LOC_B, 1), water],
        [makeLocation(LOC_REWARD, 1), makePlayerItem(Items.OOT_BOW, 0)],
      ]);
      const pf = new Pathfinder(worlds, settings, startingItems);
      expect(pf.checkDoorProgression(items)).toBe(true);
      const random = new Random();
      await random.seed('key refund');
      const { analysis } = logicPassAnalysisFoolish({
        settings, worlds, items, random, startingItems, monitor: new Monitor({ onLog: () => {} }),
        fixedLocations: new Set(), ...logicPassItemProperties({ settings }),
        analysis: { spheres: [], paths: [], required: new Set(), unreachable: new Set(), useless: new Set() },
      });
      expect(analysis.useless).toEqual(new Set([makeLocation(LOC_REWARD, 1)]));
      expect(items.size).toBe(3);
      expect(settings.logic).toBe(logic);
    });

    it.each(['allLocations', 'beatable'] as const)('checks both ways to spend a key found outside its dungeon (%s)', logic => {
      const map = 'OOT Water Temple Map';
      const river = 'OOT Water Temple River Chest';
      const world = makeWorld({
        'OOT SPAWN': makeArea({ locations: { [LOC_A]: exprTrue() }, exits: { left: exprTrue(), right: exprTrue() } }),
        left: door(1, 'hall'),
        right: door(2, 'chest'),
        hall: makeArea({ dungeon: 'Water', locations: { [map]: exprTrue() } }),
        chest: makeArea({ dungeon: 'Water', locations: { [river]: exprTrue() }, events: { OOT_GANON: exprTrue() } }),
      }, [LOC_A, map, river]);
      world.dungeons.Water = new Set([map, river]);
      const settings = makeSettings({ games: 'oot', goal: 'ganon', logic, smallKeyShuffleOot: 'anywhere' });
      const pf = new Pathfinder([world], settings, new Map());
      const items = new Map([[makeLocation(LOC_A, 0), water], [makeLocation(river, 0), water]]);

      expect(pf.checkDoorProgression(items)).toBe(false);
      items.set(makeLocation(map, 0), water);
      expect(pf.run(null, { items, recursive: true, deferDoorChoices: true }).locations).toEqual(new Set([makeLocation(LOC_A, 0)]));
      expect(pf.run(null, { items, recursive: true }).locations.size).toBe(3);
      expect(pf.checkDoorProgression(items)).toBe(true);
    });

    it('isolates cross-world keys and dependencies between choices and hint trials', () => {
      const first = makeWorld({
        'OOT SPAWN': makeArea({ exits: { left: exprTrue(), right: exprTrue() } }),
        left: door(1, 'hall'),
        right: door(2, 'chest'),
        hall: makeArea({ locations: { [LOC_A]: exprTrue() }, events: { OOT_GANON: exprTrue() } }),
        chest: makeArea({ locations: { [LOC_B]: exprTrue() } }),
      }, [LOC_A, LOC_B]);
      const second = makeWorld({
        'OOT SPAWN': makeArea({
          locations: { [LOC_A]: exprHas(Items.OOT_SWORD, 1), [LOC_B]: exprHas(Items.OOT_BOW, 1) },
          events: { OOT_GANON: exprHas(Items.OOT_SWORD, 1) },
        }),
      }, [LOC_A, LOC_B]);
      const items: ItemPlacement = new Map([
        [makeLocation(LOC_A, 0), makePlayerItem(Items.OOT_SWORD, 1)],
        [makeLocation(LOC_B, 0), makePlayerItem(Items.OOT_BOW, 1)],
        [makeLocation(LOC_A, 1), water],
        [makeLocation(LOC_B, 1), water],
      ]);
      const settings = makeSettings({ mode: 'multi', players: 2, games: 'oot', goal: 'ganon' });
      const pf = new Pathfinder([first, second], settings, new Map([[water, 1]]));
      const forbiddenLocations = new Set([makeLocation(LOC_B, 1)]);
      const blocked = pf.run(null, { items, recursive: true, forbiddenLocations, stopAtGoal: true, goalOnly: true });
      expect(blocked.goal).toBe(false);
      expect(blocked.locations.size).toBe(0);
      expect(blocked.ws[0].openDoors.size).toBe(0);
      expect(blocked.ws[0].events.has('OOT_GANON')).toBe(false);
      expect(blocked.ws[0].ages.every(age => !age.areas.has('hall') && !age.areas.has('chest'))).toBe(true);
      expect(blocked.ws[1].items.size).toBe(0);
      expect(blocked.ws[1].licenses.size).toBe(0);
      const reachable = new Set<Location>();
      const hint = pf.run(null, { items, recursive: true, forbiddenLocations, includeForbiddenReachable: reachable });
      expect(hint.ws[1].forbiddenReachableLocations.size).toBe(0);
      expect(reachable).toEqual(forbiddenLocations);
      expect(pf.run(hint, { items, recursive: true }).goal).toBe(true);
      expect(pf.run(null, { items, recursive: true }).locations.size).toBe(4);
      expect(pf.checkDoorProgression(items)).toBe(true);
      items.delete(makeLocation(LOC_B, 1));
      expect(pf.checkDoorProgression(items)).toBe(false);
    });

    it('counts equivalent key orders once when two doors lead to the same key', () => {
      const spawn = makeArea();
      const world = makeWorld({
        'OOT SPAWN': spawn,
        keyRoom: makeArea({ locations: { [LOC_A]: exprTrue() } }),
        goal: makeArea({ events: { OOT_GANON: exprTrue() } }),
        empty: makeArea(),
      }, [LOC_A]);
      for (let i = 0; i < 7; ++i) {
        spawn.exits[`door${i}`] = exprTrue();
        world.areas[`door${i}`] = door(i, i < 2 ? 'keyRoom' : i === 2 ? 'goal' : 'empty');
      }
      const pf = new Pathfinder([world], SETTINGS, new Map([[water, 6]]));
      const items = new Map([[makeLocation(LOC_A, 0), water]]);
      expect(pf.checkDoorProgression(items)).toBe(true);
    });

    it('advances a forced door before enumerating unrelated key orders', () => {
      const spawn = makeArea();
      const world = makeWorld({
        'OOT SPAWN': spawn,
        forestEntry: door(20, 'forestHall', forest),
        forestHall: makeArea({ locations: { [LOC_A]: exprTrue() }, exits: { forestEnd: exprTrue() } }),
        forestEnd: door(21, 'goal', forest),
        goal: makeArea({ events: { OOT_GANON: exprTrue() } }),
      }, [LOC_A]);
      for (let i = 0; i < 8; ++i) {
        spawn.exits[`water${i}`] = exprTrue();
        world.areas[`water${i}`] = door(i, `room${i}`);
        world.areas[`room${i}`] = makeArea();
      }
      spawn.exits.forestEntry = exprTrue();
      const pf = new Pathfinder([world], SETTINGS, new Map([[water, 7], [forest, 1]]));
      expect(pf.checkDoorProgression(new Map([[makeLocation(LOC_A, 0), forest]]))).toBe(true);
    });

    it('waits for the Forest key before considering the Water door behind it', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({ locations: { [LOC_A]: exprTrue() }, exits: { waterEntry: exprTrue(), forestEntry: exprTrue() } }),
        waterEntry: door(1, 'forestKey'),
        forestKey: makeArea({ locations: { [LOC_B]: exprTrue() } }),
        forestEntry: door(2, 'hall', forest),
        hall: makeArea({ locations: { [LOC_LOCKED]: exprTrue() }, exits: { waterEnd: exprTrue() } }),
        waterEnd: door(3, 'goal'),
        goal: makeArea({ events: { OOT_GANON: exprTrue() } }),
      }, [LOC_A, LOC_B, LOC_LOCKED]);
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const items = new Map([
        [makeLocation(LOC_A, 0), water],
        [makeLocation(LOC_B, 0), forest],
        [makeLocation(LOC_LOCKED, 0), water],
      ]);
      expect(pf.checkDoorProgression(items)).toBe(true);
    });

    it('considers a competing door that only becomes reachable through another key pool', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { waterEntry: exprTrue(), forestEntry: exprTrue() } }),
        waterEntry: door(1, 'goal'),
        goal: makeArea({ events: { OOT_GANON: exprTrue() } }),
        forestEntry: door(2, 'hall', forest),
        hall: makeArea({ exits: { waterDetour: exprTrue(), forestEnd: exprTrue() } }),
        waterDetour: door(3, 'empty'),
        forestEnd: door(4, 'empty', forest),
        empty: makeArea(),
      });
      const pf = new Pathfinder([world], SETTINGS, new Map([[water, 1], [forest, 1]]));
      expect(pf.checkDoorProgression(new Map())).toBe(false);
    });
  });

  describe('item gating', () => {
    it('cannot reach a location that requires an item when the item is absent', () => {
      const world = makeWorld(
        { 'OOT SPAWN': makeArea({ locations: { [LOC_A]: exprHas(Items.OOT_SWORD, 1) } }) },
        [LOC_A],
      );
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null);
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(false);
    });

    it('reaches an item-gated location when the item is provided as a starting item', () => {
      const world = makeWorld(
        { 'OOT SPAWN': makeArea({ locations: { [LOC_A]: exprHas(Items.OOT_SWORD, 1) } }) },
        [LOC_A],
      );
      const startingItems = new Map([
        [makePlayerItem(Items.OOT_SWORD, 0), 1],
      ]);
      const pf = new Pathfinder([world], SETTINGS, startingItems);
      const state = pf.run(null);
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(true);
    });

    it('collects an item from one location and uses it to reach another (recursive)', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({
          locations: {
            [LOC_A]: exprTrue(),
            [LOC_B]: exprHas(Items.OOT_SWORD, 1),
          },
        }),
      }, [LOC_A, LOC_B]);

      const loc1 = makeLocation(LOC_A, 0);
      const items: ItemPlacement = new Map([
        [loc1, makePlayerItem(Items.OOT_SWORD, 0)],
      ]);

      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null, { recursive: true, items });
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(true);
      expect(state.locations.has(makeLocation(LOC_B, 0))).toBe(true);
    });

    it('item in a locked area can only unlock things once the area itself is reachable', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({
          exits: { 'OOT Area A': exprHas(Items.OOT_SWORD, 1) },
          locations: { [LOC_LOCKED]: exprTrue() },
        }),
        'OOT Area A': makeArea({
          locations: { [LOC_REWARD]: exprTrue() },
        }),
      }, [LOC_LOCKED, LOC_REWARD]);

      /* loc in locked area has the sword — but you need the sword to enter */
      const lockedLoc = makeLocation(LOC_LOCKED, 0);
      const items: ItemPlacement = new Map([
        [lockedLoc, makePlayerItem(Items.OOT_SWORD, 0)],
      ]);

      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null, { recursive: true, items });
      /* locked_loc is freely reachable from spawn */
      expect(state.locations.has(makeLocation(LOC_LOCKED, 0))).toBe(true);
      /* reward_loc requires the sword from locked_loc — it should be reached recursively */
      expect(state.locations.has(makeLocation(LOC_REWARD, 0))).toBe(true);
    });
  });

  describe('event gating', () => {
    it('event from one area unlocks an exit in the same area', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({
          events: { 'MY_EVENT': exprTrue() },
          exits: { 'OOT Area A': exprEvent('MY_EVENT') },
        }),
        'OOT Area A': makeArea({ locations: { [LOC_A]: exprTrue() } }),
      }, [LOC_A]);
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null, { recursive: true });
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(true);
    });

    it('cannot reach an area behind an event that is never set', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({
          exits: { 'OOT Area A': exprEvent('MISSING_EVENT') },
        }),
        'OOT Area A': makeArea({ locations: { [LOC_A]: exprTrue() } }),
      }, [LOC_A]);
      const pf = new Pathfinder([world], SETTINGS, new Map());
      const state = pf.run(null, { recursive: true });
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(false);
    });
  });

  describe('no-logic mode', () => {
    it('makes all check locations reachable regardless of conditions', () => {
      const noLogicSettings = makeSettings({ ...SETTINGS, logic: 'none' });
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { 'OOT Area A': exprFalse() } }),
        'OOT Area A': makeArea({ locations: { [LOC_A]: exprFalse() } }),
      }, [LOC_A]);
      const pf = new Pathfinder([world], noLogicSettings, new Map());
      const state = pf.run(null);
      expect(state.locations.has(makeLocation(LOC_A, 0))).toBe(true);
      expect(state.goal).toBe(true);
    });
  });
});
