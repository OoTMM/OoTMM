import { describe, it, expect, vi } from 'vitest';
import type { ItemPlacement, Location, World, WorldArea } from '../../src';

import { makeCosmetics, makeRandomSettings, makeSettings, Monitor, Random } from '@ootmm/core';
import { worldState } from '../../src/pipeline';
import { ENTRANCES, type Entrance } from '@ootmm/data';
import { EntranceConnectivity, EntranceTrial } from '../../src/solver/entrances';
import { preCompleteRoomEvents } from '../../src/world';
import {
  AGE_ADULT, AGE_CHILD, MM_TIME_SLICES, Items, Pathfinder, makePlayerItem, makeLocation,
  exprAge, exprAnd, exprEnemy, exprEvent, exprFalse, exprFlagOff, exprFlagOn, exprHas, exprMmTime, exprOotTime, exprOr, exprTrue,
  logicPassAnalysis, logicPassAnalysisFoolish, logicPassItemProperties, logicPassSolver, logicPassSolverValidate,
} from '../../src';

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

it('requires swimming to reach the Pirate Fortress cage barrels from a shuffled door', async () => {
  const settings = makeSettings({
    erDoors: 'full', shuffleBarrelsMm: 'all', scalesMm: true, bronzeScale: true, sharedScales: false,
  });
  const { worlds: [world] } = await worldState(new Monitor({ onLog() {} }), {
    settings, seed: 'cage', mode: 'create', random: makeRandomSettings({}), cosmetics: makeCosmetics({}),
  });
  world.areas['OOT SPAWN'] = makeArea({
    events: { MM_ACCESS: exprTrue() },
    exits: { 'MM Pirate Fortress Cage Room Door to Water Current Room': exprTrue() },
  });
  const barrel = makeLocation('MM Pirate Fortress Sewers Barrel Cage Room 14', 0);
  const finder = new Pathfinder([world], settings, new Map());
  expect(finder.run(null, { recursive: true }).locations.has(barrel)).toBe(false);
  for (const item of [Items.MM_SCALE, Items.MM_MASK_ZORA]) {
    const assumedItems = new Map([[makePlayerItem(item, 0), 1]]);
    expect(finder.run(null, { recursive: true, assumedItems }).locations.has(barrel)).toBe(true);
  }
});

describe('pre-completed dungeons', () => {
  it('opens only the trade doors guarded by Gibdos in the pre-completed room', async () => {
    const settings = makeSettings({ erDoors: 'mixedDungeons', preCompletedDungeons: true, beneathWell: 'vanilla' });
    const { worlds: [source] } = await worldState(new Monitor({ onLog() {} }), {
      settings, seed: 'gibdos', mode: 'create', random: makeRandomSettings({}), cosmetics: makeCosmetics({}),
    });
    const rooms = [
      ['Entrance', 'ENTRANCE', 2], ['North Section', 'LEFT_WATER', 2], ['Near Fountain', 'BUG_AND_BOMB', 2],
      ['East Section', 'RIGHT_WATER', 2], ['Cow Hall', 'RIGHT_BUG', 2], ['Middle Section', 'MINI_BABA', 2],
      ['Final Hall', 'SPIKE_ROLLER', 1],
    ] as const;
    for (const [selected, preset] of rooms) {
      // Test the real door requirements in isolation so other routes cannot bypass a trade.
      const spawn = makeArea({ events: { MM_ACCESS: exprTrue() } });
      const world = makeWorld({ 'OOT SPAWN': spawn });
      for (const [room] of rooms) {
        const name = 'MM Beneath The Well ' + room;
        const area = source.areas[name];
        world.areas[name] = makeArea({ dungeon: room === selected ? 'WF' : 'BtW', events: { ...area.events } });
        for (const door of Object.keys(area.exits).filter(id => source.areas[id]?.doorParent === name)) {
          for (const [target, rule] of Object.entries(source.areas[door].exits)) {
            if (target === name || rule.type === 'true') continue;
            spawn.exits[door] = rule;
            world.areas[door] = makeArea({ events: { [room + door]: exprTrue() } });
          }
        }
      }
      expect(Object.keys(spawn.exits)).toHaveLength(13);
      expect(preCompleteRoomEvents(world, ['WF'])).toEqual(new Set(['PRESET_WELL_GIBDOS_' + preset]));
      const { ws } = new Pathfinder([world], settings, new Map()).run(null, { recursive: true });
      for (const [room, , count] of rooms) {
        const opened = [...ws[0].events].filter(id => id.startsWith(room));
        expect(opened).toHaveLength(room === selected ? count : 0);
      }
    }
  });

  it.each(['WF', 'SH'])('excludes only the Well source shuffled into pre-completed %s', dungeon => {
    const world = makeWorld({
      'OOT SPAWN': makeArea({ exits: { Spring: exprTrue(), Poe: exprTrue(), Other: exprTrue() } }),
      Spring: makeArea({ dungeon: 'WF', events: {
        MM_HOT_WATER_WELL_WINTER: exprTrue(), MM_HOT_WATER_WELL_SPRING: exprTrue(), MM_FISH: exprTrue(),
      } }),
      Poe: makeArea({ dungeon: 'SH', events: { MM_WELL_BIG_POE: exprTrue() } }),
      Other: makeArea({ events: { MM_HOT_WATER_NORTH_WINTER: exprTrue(), MM_DAMPE_BIG_POE: exprTrue() } }),
    });
    preCompleteRoomEvents(world, [dungeon]);
    const { ws } = new Pathfinder([world], SETTINGS, new Map()).run(null, { recursive: true });
    const events = ws[0].events;
    expect(events.has('MM_HOT_WATER_WELL_WINTER')).toBe(dungeon !== 'WF');
    expect(events.has('MM_HOT_WATER_WELL_SPRING')).toBe(dungeon !== 'WF');
    expect(events.has('MM_WELL_BIG_POE')).toBe(dungeon !== 'SH');
    expect(events.has('MM_FISH')).toBe(true);
    expect(events.has('MM_HOT_WATER_NORTH_WINTER')).toBe(true);
    expect(events.has('MM_DAMPE_BIG_POE')).toBe(true);
  });
});

describe('playthrough analysis', () => {
  function input() {
    const world = makeWorld({
      'OOT SPAWN': makeArea({
        locations: { [LOC_A]: exprTrue() },
        events: { OOT_GANON: exprHas(Items.OOT_BOW, 1) },
      }),
    }, [LOC_A]);
    return {
      settings: SETTINGS, worlds: [world], random: new Random(), startingItems: new Map(),
      monitor: new Monitor({ onLog: () => {} }),
      items: new Map([[makeLocation(LOC_A, 0), makePlayerItem(Items.OOT_BOW, 0)]]),
      ...logicPassItemProperties({ settings: SETTINGS }),
    };
  }

  it('restores omitted checks if a recursive shortcut cannot be replayed sphere by sphere', () => {
    const run = Pathfinder.prototype.run;
    let calls = 0;
    const spy = vi.spyOn(Pathfinder.prototype, 'run').mockImplementation(function (this: Pathfinder, state, opts) {
      if (++calls > 30)
        throw new Error('Playthrough did not converge');
      const result = run.call(this, state, opts);
      if (opts?.recursive && opts.restrictedLocations)
        result.goal = true;
      return result;
    });
    try {
      const { analysis } = logicPassAnalysis(input());
      expect(analysis.spheres).toEqual([
        [{ type: 'location', location: makeLocation(LOC_A, 0) }],
        [{ type: 'event', event: 'OOT_GANON', playerId: 0 }],
      ]);
    } finally {
      spy.mockRestore();
    }
  });

  it('stops if even the unrestricted world cannot reach the goal', () => {
    const state = input();
    state.worlds[0].areas['OOT SPAWN'].events = {};
    expect(() => logicPassAnalysis(state)).toThrow('Playthrough stalled');
  });
});

it('a single starting check can lead to the last two Song of Time notes', async () => {
  const settings = makeSettings({ goal: 'ganon', songs: 'notes', erDoors: 'full' });
  const bow = makePlayerItem(Items.OOT_BOW, 0);
  const note = makePlayerItem(Items.MM_SONG_NOTE_TIME, 0);
  const sword = makePlayerItem(Items.OOT_SWORD, 0);
  const locations = {
    [LOC_A]: exprTrue(),
    [LOC_B]: exprHas(bow.item, 1),
    [LOC_LOCKED]: exprHas(bow.item, 1),
    [LOC_REWARD]: exprHas(note.item, 6),
  };
  const world = makeWorld({
    'OOT SPAWN': makeArea({ locations, events: { OOT_GANON: exprHas(sword.item, 1) } }),
  }, Object.keys(locations));
  const random = new Random();
  await random.seed('notes behind shuffled doors');
  const input = {
    settings, random, worlds: [world], monitor: new Monitor({ onLog: () => {} }),
    pool: new Map([[bow, 1], [note, 6], [sword, 1]]), startingItems: new Map([[note, 4]]),
    fixedLocations: new Set<Location>(), renewableJunks: new Map(), plandoLocations: new Map(),
    ...logicPassItemProperties({ settings }),
  };
  logicPassSolverValidate(input);
  const { items } = logicPassSolver(input);
  expect(items.get(makeLocation(LOC_A, 0))).toBe(bow);
  expect(items.get(makeLocation(LOC_REWARD, 0))).toBe(sword);
});

describe('Unfinished entrance pools', () => {
  const doors: Entrance[] = [
    'OOT_KOKIRI_FOREST_FROM_MIDO', 'OOT_KOKIRI_FOREST_FROM_SARIA',
    'OOT_KOKIRI_FOREST_FROM_TWINS', 'OOT_KOKIRI_FOREST_FROM_KNOW_IT_ALL',
    'OOT_KOKIRI_FOREST_FROM_SHOP', 'OOT_MARKET_ENTRANCE_FROM_POTS',
  ];
  const rooms = doors.map(door => ENTRANCES[door].from);
  const exit = (i: number) => ENTRANCES[doors[i]].reverse!;
  it('reuses results only along the same ordered sequence of pool choices', () => {
    const root = new EntranceTrial();
    const first = root.child('A', doors[0], exit(1));
    const trial = first.child('B', doors[2], exit(3));
    expect(trial.structural(() => false)).toBe(false);
    expect(trial.allItems(() => ({ goal: false, locations: 4 }))).toEqual({ goal: false, locations: 4 });
    const repeated = root.child('A', doors[0], exit(1)).child('B', doors[2], exit(3));
    expect(repeated.structural(() => true)).toBe(false);
    expect(repeated.allItems(() => ({ goal: true, locations: 7 }))).toEqual({ goal: false, locations: 4 });
    const rejected = first.child('C', doors[2], exit(3));
    expect(rejected.allItems(() => false)).toBe(false);
    expect(rejected.allItems(() => ({ goal: true, locations: 7 }))).toBe(false);
    for (const other of [
      first.child('A', doors[2], exit(3)),
      first.child('B', doors[2], exit(4)),
      first.child('B', doors[4], exit(3)),
      root.child('B', doors[2], exit(3)),
      new EntranceTrial().child('A', doors[0], exit(1)).child('B', doors[2], exit(3)),
    ]) {
      expect(other.structural(() => true)).toBe(true);
      expect(other.allItems(() => ({ goal: true, locations: 7 }))).toEqual({ goal: true, locations: 7 });
    }
  });

  const pool = (...indices: number[]) => ({
    INDOORS: { src: new Set(indices.map(i => doors[i])), dst: new Set(indices.map(exit)) },
  });
  function graph() {
    const areas: World['areas'] = { 'OOT SPAWN': makeArea({ exits: { [rooms[0]]: exprTrue() } }) };
    for (const room of rooms)
      areas[room] = makeArea();
    areas[rooms[1]].locations[LOC_A] = exprTrue();
    areas[rooms[3]].locations[LOC_B] = exprTrue();
    areas[rooms[5]].locations[LOC_REWARD] = exprTrue();
    return makeWorld(areas, [LOC_A, LOC_B, LOC_REWARD]);
  }

  it('rejects four separate required rooms with only two pairs left', () => {
    expect(new EntranceConnectivity(graph()).canComplete(pool(0, 1, 3, 5))).toBe(false);
  });

  it('keeps one-way links separate when grouping fixed rooms and rolling back a trial', () => {
    const world = graph();
    for (const [a, b] of [[0, 1], [1, 3], [4, 5]]) {
      world.areas[rooms[a]].exits[rooms[b]] = exprTrue();
      world.areas[rooms[b]].exits[rooms[a]] = exprTrue();
    }
    world.areas[rooms[4]].exits[rooms[3]] = exprTrue();
    world.areas[rooms[3]].exits[rooms[4]] = exprFalse();
    const check = new EntranceConnectivity(world);
    expect(check.canComplete({})).toBe(false);
    expect(check.canComplete(pool(0, 4))).toBe(true);
    const undo = check.connect(doors[0], exit(4));
    expect(check.canComplete({})).toBe(true);
    undo();
    expect(check.canComplete({})).toBe(false);
  });

  it('allows two isolated rooms to pair before either joins the start and undoes failed choices', () => {
    const world = graph();
    for (const [a, b] of [[1, 2], [3, 4]]) {
      world.areas[rooms[a]].exits[rooms[b]] = exprTrue();
      world.areas[rooms[b]].exits[rooms[a]] = exprTrue();
    }
    const check = new EntranceConnectivity(world);
    const undo = check.connect(doors[0], exit(5));
    const undoReverse = check.connect(doors[5], exit(0));
    expect(check.canComplete(pool(1, 2, 3, 4))).toBe(false);
    undoReverse();
    undo();
    check.connect(doors[2], exit(3));
    check.connect(doors[3], exit(2));
    expect(check.canComplete(pool(0, 1, 4, 5))).toBe(true);
  });

  it('accepts alternate access to the same check and ignores empty dead ends', () => {
    const world = graph();
    world.areas[rooms[0]].locations[LOC_A] = exprTrue();
    world.areas[rooms[0]].locations[LOC_B] = exprTrue();
    expect(new EntranceConnectivity(world).canComplete(pool(0, 5))).toBe(true);
  });

  it('counts several checks in one required room once and still requires access to shared checks', () => {
    const world = graph();
    world.locations.add(LOC_LOCKED);
    world.areas[rooms[5]].locations[LOC_LOCKED] = exprTrue();
    world.areas[rooms[0]].locations[LOC_A] = exprTrue();
    world.areas[rooms[1]].locations[LOC_B] = exprTrue();
    world.areas[rooms[0]].exits[rooms[2]] = exprTrue();
    const check = new EntranceConnectivity(world);
    expect(check.canComplete(pool(0, 5))).toBe(false);
    const undo = check.connect(doors[2], exit(3));
    expect(check.canComplete(pool(0, 5))).toBe(true);
    undo();
    expect(check.canComplete(pool(0, 5))).toBe(false);
  });

  it('allows a single door pair to reach two new rooms when the return trip lands elsewhere', () => {
    const outward = ENTRANCES.OOT_TEMPLE_WATER;
    const inward = ENTRANCES[outward.reverse!];
    const world = makeWorld({
      'OOT SPAWN': makeArea({ exits: { [outward.from]: exprTrue() } }),
      [outward.from]: makeArea(),
      [rooms[0]]: makeArea({ locations: { [LOC_A]: exprTrue() } }),
      [inward.to]: makeArea({ locations: { [LOC_B]: exprTrue() } }),
    }, [LOC_A, LOC_B]);
    const { INDOORS } = pool(0);
    INDOORS.src.add('OOT_TEMPLE_WATER');
    INDOORS.dst.add(outward.reverse!);
    expect(new EntranceConnectivity(world).canComplete({ MIXED: INDOORS })).toBe(true);
  });
});

describe('Pathfinder', () => {
  it('reuses check properties while items and owners change between searches', () => {
    const shop = 'OOT Haunted Wasteland Carpet Merchant';
    const worlds = [
      makeWorld({ 'OOT SPAWN': makeArea({ locations: { [LOC_A]: exprTrue(), [shop]: exprTrue() } }) }, [LOC_A, shop]),
      makeWorld({ 'OOT SPAWN': makeArea() }),
    ];
    const finder = new Pathfinder(worlds, makeSettings({ mode: 'multi', players: 2 }), new Map());
    const chest = makeLocation(LOC_A, 0);
    const merchant = makeLocation(shop, 0);
    const items: ItemPlacement = new Map([
      [chest, makePlayerItem(Items.OOT_BOW, 1)],
      [merchant, makePlayerItem(Items.OOT_SWORD, 0)],
    ]);
    const first = finder.run(null, { items, recursive: true });
    expect(first.ws[1].licenses.get(Items.OOT_BOW)).toBe(1);
    expect(first.ws[0].renewables.get(Items.OOT_SWORD)).toBe(1);
    expect(first.ws[0].licenses.size).toBe(0);

    items.set(chest, makePlayerItem(Items.OOT_SWORD, 0));
    items.set(merchant, makePlayerItem(Items.OOT_BOW, 'all'));
    const second = finder.run(null, { items, recursive: true });
    expect(second.ws[0].licenses.get(Items.OOT_SWORD)).toBe(1);
    expect(second.ws[1].licenses.size).toBe(0);
    for (const ws of second.ws)
      expect([...ws.renewables]).toEqual([[Items.OOT_BOW, 1]]);
  });

  it('counts only the selected world during an entrance trial', () => {
    const worlds = [LOC_A, LOC_B].map(loc => makeWorld({
      'OOT SPAWN': makeArea({
        events: { OOT_GANON: exprHas(Items.OOT_BOW, 1) },
        locations: { [loc]: exprHas(Items.OOT_BOW, 1) },
      }),
    }, [loc]));
    const inventory = new Map([[makePlayerItem(Items.OOT_BOW, 1), 1]]);
    const finder = new Pathfinder(worlds, SETTINGS, new Map(), { world: 1, items: inventory });
    expect(finder.checkEntrances(1, inventory)).toMatchObject({ goal: true, locations: 1 });
    expect(finder.checkEntrances(0, inventory)).toMatchObject({ goal: false, locations: 0 });
    finder.checkEntranceLayout(1, inventory);
    expect(finder.checkEntranceLayout(0, inventory)).toMatchObject({ goal: false, locations: 0 });
    expect(finder.checkEntranceLayout(1, inventory)).toMatchObject({ goal: true, locations: 1 });
    expect(finder.checkEntrances(1)).toMatchObject({ goal: false, locations: 0 });
    expect(finder.checkEntrances(1, new Map())).toMatchObject({ goal: false, locations: 0 });
    expect(finder.checkEntrances(1, inventory)).toMatchObject({ goal: true, locations: 1 });
    expect(finder.run(null, { assumedItems: inventory, recursive: true }).locations).toEqual(new Set([makeLocation(LOC_B, 1)]));
  });

  it('can reject using old routes but never accepts a combination of two failed layouts', () => {
    const items = new Map([[makePlayerItem(Items.OOT_BOW, 0), 1]]);
    const spawn = makeArea({ exits: { A: exprTrue() }, events: { OOT_GANON: exprTrue() } });
    const world = makeWorld({
      'OOT SPAWN': spawn,
      A: makeArea({ locations: { [LOC_A]: exprTrue() } }),
      B: makeArea({ locations: { [LOC_B]: exprTrue() } }),
      Empty: makeArea(),
    }, [LOC_A, LOC_B]);
    const finder = new Pathfinder([world], SETTINGS, new Map(), { world: 0, items });
    const check = () => finder.checkEntranceLayout(0, items, world.locations.size);
    expect(check()).toMatchObject({ goal: true, locations: 1 });
    expect(check()).toMatchObject({ goal: true, locations: 1 });
    spawn.exits = { Empty: exprTrue() };
    expect(check()).toBe(false);
    spawn.exits = { B: exprTrue() };
    expect(check()).toMatchObject({ goal: true, locations: 1 });
    spawn.exits = { A: exprTrue(), B: exprTrue() };
    expect(check()).toMatchObject({ goal: true, locations: 2 });
  });

  it('reopens event dependencies when only a room event changes after a failed trial', () => {
    const items = new Map([[makePlayerItem(Items.OOT_BOW, 0), 1]]);
    const world = makeWorld({
      'OOT SPAWN': makeArea({ exits: { Gate: exprEvent('OPEN'), Switch: exprTrue() } }),
      Switch: makeArea(),
      Gate: makeArea({ events: { OOT_GANON: exprTrue() }, locations: { [LOC_A]: exprTrue() } }),
    }, [LOC_A]);
    const finder = new Pathfinder([world], SETTINGS, new Map(), { world: 0, items });
    const check = () => finder.checkEntranceLayout(0, items, world.locations.size);
    expect(check()).toMatchObject({ goal: false, locations: 0 });
    expect(check()).toMatchObject({ goal: false, locations: 0 });
    expect(check()).toBe(false);
    world.areas.Switch.events = { OPEN: exprTrue() };
    expect(check()).toMatchObject({ goal: true, locations: 1 });
  });

  it('clears time, age changes, events and assumed access when a trial is undone', () => {
    const items = new Map([[makePlayerItem(Items.OOT_BOW, 0), 1]]);
    const stay = MM_TIME_SLICES.map(() => exprTrue());
    stay[1] = exprFalse();
    const day3 = exprMmTime('at', ['DAY3_AM_07_00']);
    const world = makeWorld({
      'OOT SPAWN': makeArea({ exits: { Temple: exprAge(AGE_CHILD), 'MM SOARING': exprFalse() } }),
      Temple: makeArea({
        ageChange: true,
        exits: { Clock: exprAnd([exprAge(AGE_ADULT), exprHas(Items.OOT_BOW, 1)]) },
      }),
      Clock: makeArea({
        game: 'mm', stay, locations: { [LOC_A]: exprTrue(), [LOC_B]: day3 },
        events: { OOT_GANON: exprAnd([exprEvent('OPEN'), day3]) },
      }),
      Field: makeArea({ game: 'mm', exits: { Clock: day3 }, events: { OPEN: exprTrue() } }),
    }, [LOC_A, LOC_B]);
    const finder = new Pathfinder([world], SETTINGS, new Map(), { world: 0, items });
    const spawn = world.areas['OOT SPAWN'];
    const exits = spawn.exits;
    const compare = (goal: boolean, locations: number) => {
      const result = finder.checkEntranceLayout(0, items);
      expect(result).toMatchObject({ goal, locations });
      const reference = finder.checkEntrances(0, items, 'counts');
      expect(result).toMatchObject({ goal: reference.goal, locations: reference.locations });
    };
    compare(false, 0);
    spawn.events = { OOT_TIME_TRAVEL_AT_WILL: exprTrue() };
    compare(false, 1);
    for (let i = 0; i < 2; ++i) {
      world.areas.ASSUMED = makeArea({ game: 'mm', exits: { Field: exprTrue() } });
      spawn.exits = { ...exits, ASSUMED: exprTrue() };
      compare(true, 2);
      delete world.areas.ASSUMED;
      spawn.exits = exits;
      compare(false, 1);
    }
    spawn.events = {};
    compare(false, 0);
  });

  it('revisits conditional exits as events and times become available', () => {
    const items = new Map([[makePlayerItem(Items.OOT_BOW, 0), 1]]);
    const path = exprAnd([exprEvent('OPEN'), exprHas(Items.OOT_BOW, 1)]);
    const world = makeWorld({
      'OOT SPAWN': makeArea({ time: 'flow', exits: { A: exprTrue() } }),
      A: makeArea({ exits: { B: exprOr([exprOotTime('night'), path]) } }),
      B: makeArea({ events: { OOT_GANON: exprOotTime('day') }, locations: { [LOC_A]: exprOotTime('day') } }),
      C: makeArea({ exits: { D: exprTrue() } }),
      D: makeArea({ events: { OPEN: exprTrue() } }),
    }, [LOC_A]);
    const finder = new Pathfinder([world], SETTINGS, new Map(), { world: 0, items });
    for (const connected of [false, true, false, true]) {
      world.areas['OOT SPAWN'].exits = connected ? { A: exprTrue(), C: exprTrue() } : { A: exprTrue() };
      expect(finder.checkEntranceLayout(0, items)).toMatchObject({ goal: connected, locations: Number(connected) });
    }
  });

  it('rechecks age, events and time when entrances change between fixed-inventory trials', () => {
    const bow = makePlayerItem(Items.OOT_BOW, 0);
    const inventory = new Map([[bow, 1]]);
    const world = makeWorld({
      'OOT SPAWN': makeArea({ exits: { Room: exprTrue() } }),
      Day: makeArea({ time: 'day', exits: { Room: exprTrue() } }),
      Switch: makeArea({ events: { OPEN: exprTrue() } }),
      Room: makeArea({
        locations: {
          [LOC_A]: exprAnd([exprAge(AGE_ADULT), exprHas(bow.item, 1)]),
          [LOC_B]: exprAnd([exprEvent('OPEN'), exprHas(bow.item, 1)]),
          [LOC_LOCKED]: exprOotTime('day'),
        },
        events: { OOT_GANON: exprAnd([exprEvent('OPEN'), exprOotTime('day')]) },
      }),
    }, [LOC_A, LOC_B, LOC_LOCKED]);
    const worlds = [world];
    const finder = new Pathfinder(worlds, SETTINGS, new Map(), { world: 0, items: inventory });
    for (const exits of [['Room'], ['Day', 'Switch'], ['Room', 'Switch'], ['Day'], ['Room']]) {
      world.areas['OOT SPAWN'].exits = Object.fromEntries(exits.map(name => [name, exprTrue()]));
      for (const assumedItems of [undefined, inventory]) {
        const trial = finder.checkEntrances(0, assumedItems);
        const counts = finder.checkEntrances(0, assumedItems, 'counts');
        const reference = finder.run(null, { singleWorld: 0, recursive: true, assumedItems });
        expect(counts.goal).toBe(trial.goal);
        expect(counts.locations).toBe(trial.locations);
        expect(counts.ages.map(a => a.areas)).toEqual(trial.ages.map(a => a.areas));
        expect(trial.goal).toBe(reference.goal);
        expect(trial.locations).toBe(reference.locations.size);
        expect(trial.ages.map(a => a.areas)).toEqual(reference.ws[0].ages.map(a => a.areas));
      }
    }
  });

  it('keeps enemy combat and event restrictions scoped to each entrance check', () => {
    const inventory = new Map([[makePlayerItem(Items.OOT_BOW, 0), 1]]);
    const enemy = exprEnemy('guard', 'test', exprHas(Items.OOT_SWORD, 1));
    const world = makeWorld({
      'OOT SPAWN': makeArea({
        locations: {
          [LOC_A]: exprOr([exprEvent('OPEN'), exprHas(Items.OOT_BOW, 1)]),
          [LOC_B]: exprAnd([exprEvent('OPEN'), enemy]),
        },
        events: { OOT_GANON: exprOr([exprEvent('OPEN'), enemy]) },
      }),
      Switch: makeArea({ events: { OPEN: exprTrue() } }),
    }, [LOC_A, LOC_B]);
    for (const logic of ['allLocations', 'beatable'] as const) {
      const finder = new Pathfinder([world], { ...SETTINGS, logic }, new Map(), { world: 0, items: inventory });
      const ignore = logic === 'allLocations';
      for (const connected of [false, true, false]) {
        world.areas['OOT SPAWN'].exits = connected ? { Switch: exprTrue() } : {};
        const trial = finder.checkEntrances(0, inventory);
        const counts = finder.checkEntrances(0, inventory, 'counts');
        expect(finder.checkEntranceLayout(0, inventory)).toMatchObject({ goal: trial.goal, locations: trial.locations });
        expect(counts.goal).toBe(trial.goal);
        expect(counts.locations).toBe(trial.locations);
        expect(trial.goal).toBe(ignore || connected);
        expect(trial.locations).toBe(connected && ignore ? 2 : 1);
        const normal = finder.run(null, { recursive: true, assumedItems: inventory });
        expect(normal.goal).toBe(connected);
        expect(normal.locations.size).toBe(1);
      }
    }
  });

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
    it('keeps time changes local to each queued arrival and age', () => {
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { Day: exprAge(AGE_CHILD), Still: exprTrue(), Night: exprAge(AGE_ADULT) } }),
        Day: makeArea({ time: 'day' }),
        Still: makeArea({ locations: { [LOC_A]: exprOotTime('day'), [LOC_B]: exprOotTime('night') } }),
        Night: makeArea({ time: 'night' }),
      }, [LOC_A, LOC_B]);
      const { ws, locations } = new Pathfinder([world], SETTINGS, new Map()).run(null);
      expect(locations.size).toBe(0);
      for (const age of ws[0].ages) {
        expect(age.areas.get('OOT SPAWN')!.ootTime).toBe(0);
        expect(age.areas.get('Still')!.ootTime).toBe(0);
      }
    });

    it('rechecks conditional waiting after an event on an otherwise redundant age swap', () => {
      const settings = makeSettings({ crossAge: true });
      const wait = exprAnd([exprAge(AGE_ADULT), exprEvent('OPEN')]);
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { Room: exprAge(AGE_CHILD), Path: exprAge(AGE_CHILD) } }),
        Room: makeArea({ game: 'mm', stay: MM_TIME_SLICES.map(() => wait) }),
        Path: makeArea({ exits: { Switch: exprTrue() } }),
        Switch: makeArea({ events: { OPEN: exprTrue() }, exits: { Room: exprTrue() } }),
      });
      const mask = makePlayerItem(Items.MM_MASK_ADULT, 0);
      const { ws } = new Pathfinder([world], settings, new Map([[mask, 1]])).run(null);
      expect(ws[0].ages[AGE_CHILD].areas.get('Room')!.mmTime).toBe(1);
      expect(ws[0].ages[AGE_ADULT].areas.get('Room')!.mmTime & 2).toBe(2);

      world.locations.add(LOC_A);
      world.areas.Room.locations[LOC_A] = exprMmTime('at', ['DAY1_AM_07_00']);
      const items = new Map([[mask, 1]]);
      const finder = new Pathfinder([world], settings, new Map(), { world: 0, items });
      for (const connected of [false, true, false]) {
        world.areas.Path.exits = connected ? { Switch: exprTrue() } : {};
        expect(finder.checkEntranceLayout(0, items)).toMatchObject({ locations: Number(connected) });
      }
    });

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

    it('does not credit unrelated hints when removing a competing door changes the key route', async () => {
      const settings = makeSettings({ games: 'oot', goal: 'ganon', probabilisticFoolish: true });
      const world = makeWorld({
        'OOT SPAWN': makeArea({
          locations: { [LOC_A]: exprTrue(), [LOC_B]: exprTrue(), [LOC_LOCKED]: exprTrue(), [LOC_REWARD]: exprTrue() },
          exits: { left: exprTrue(), right: exprHas(Items.OOT_BOW, 1) },
        }),
        left: door(1, 'goal'),
        right: door(2, 'empty'),
        goal: makeArea({ events: { OOT_GANON: exprTrue() } }),
        empty: makeArea(),
      }, [LOC_A, LOC_B, LOC_LOCKED, LOC_REWARD]);
      const key = makeLocation(LOC_A, 0);
      const bow = makeLocation(LOC_B, 0);
      const mask = makeLocation(LOC_LOCKED, 0);
      const song = makeLocation(LOC_REWARD, 0);
      const items: ItemPlacement = new Map([
        [key, water], [bow, makePlayerItem(Items.OOT_BOW, 0)],
        [mask, makePlayerItem(Items.MM_MASK_KAMARO, 0)], [song, makePlayerItem(Items.SHARED_SONG_ZELDA, 0)],
      ]);
      const startingItems = new Map([[water, 1]]);
      const finder = new Pathfinder([world], settings, startingItems);
      const canFinish = (...excluded: Location[]) => finder.run(null, {
        recursive: true, items, forbiddenLocations: new Set(excluded),
      }).goal;
      expect(canFinish()).toBe(true);
      expect(canFinish(key)).toBe(false);
      expect(canFinish(key, bow, mask, song)).toBe(true);

      const random = new Random();
      await random.seed('foolish 0');
      const { analysis } = logicPassAnalysisFoolish({
        settings, worlds: [world], items, startingItems, random, monitor: new Monitor({ onLog: () => {} }),
        fixedLocations: new Set(), ...logicPassItemProperties({ settings }),
        analysis: { spheres: [], paths: [], required: new Set(), unreachable: new Set(), useless: new Set() },
      });
      expect(analysis.useless.has(key)).toBe(false);
      expect(analysis.useless.has(mask)).toBe(true);
      expect(analysis.useless.has(song)).toBe(true);
    });

    it('counts checks once after a door opens a second route with different flags', () => {
      const flag = 'MM_REGION_SWAMP_CURSED';
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { Room: exprFlagOn(flag), Lock: exprTrue() }, locations: { [LOC_A]: exprTrue() } }),
        Lock: door(1, 'Switch'),
        Switch: makeArea({ events: { OPEN: exprTrue() }, exits: { Room: exprFlagOff(flag) } }),
        Room: makeArea({
          game: 'mm',
          locations: {
            [LOC_A]: exprTrue(),
            [LOC_B]: exprFlagOff(flag),
            [LOC_REWARD]: exprAnd([exprEvent('OPEN'), exprMmTime('at', ['DAY3_AM_07_00'])]),
          },
        }),
      }, [LOC_A, LOC_B, LOC_REWARD]);
      for (const amount of [0, 1]) {
        const items = new Map([[water, amount]]);
        const finder = new Pathfinder([world], makeSettings({}), new Map(), { world: 0, items });
        const expected = finder.checkEntrances(0, items);
        const counts = finder.checkEntrances(0, items, 'counts');
        finder.checkEntranceLayout(0, items);
        expect(finder.checkEntranceLayout(0, items)).toMatchObject({ goal: expected.goal, locations: expected.locations });
        expect(expected.locations).toBe(amount ? 3 : 1);
        expect(counts.locations).toBe(expected.locations);
        expect(counts.ages.map(a => a.areas)).toEqual(expected.ages.map(a => a.areas));
      }
    });

    it('keeps key contention when two locks share the only assumed key', () => {
      const items = new Map([[water, 1]]);
      const world = makeWorld({
        'OOT SPAWN': makeArea({ exits: { left: exprTrue(), right: exprTrue() } }),
        left: door(1, 'hall'),
        right: door(2, 'chest'),
        hall: makeArea({ events: { OOT_GANON: exprTrue() } }),
        chest: makeArea({ locations: { [LOC_A]: exprTrue() } }),
      }, [LOC_A]);
      const finder = new Pathfinder([world], SETTINGS, new Map(), { world: 0, items });
      for (const both of [true, false, true]) {
        world.areas['OOT SPAWN'].exits = both ? { left: exprTrue(), right: exprTrue() } : { left: exprTrue() };
        expect(finder.checkEntranceLayout(0, items)).toMatchObject({ goal: !both, locations: 0 });
      }
    });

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
      const assumed = new Map([[water, 1]]);
      expect(pf.checkDoorProgression(unsafe, assumed)).toBe(true);
      assumed.clear();
      expect(pf.checkDoorProgression(unsafe, assumed)).toBe(false);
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
