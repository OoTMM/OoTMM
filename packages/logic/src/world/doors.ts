import { homeKeys, needsBossKey } from './home-keys';
import { physicalRoom } from './door-rooms';
import { LogicEntranceError } from '../error';
import { chestGameUsesDungeonKeys, sample, shuffle, type Random, type Settings } from '@ootmm/core';
import type { ExprMap, World, WorldArea } from './types';

import { ENTRANCES, gameId, type Entrance } from '@ootmm/data';
import { annotate, exprTrue, exprAnd, exprOr, exprHas, type Expr } from '../expr';
import { itemByID, type Item } from '../items';

const doors = new Map(Object.values(ENTRANCES).filter(e => e.type === 'door').map(e => [e.from, e]));

export function doorGroup(settings: Settings, name: Entrance, area: { region?: string; dungeon?: string | null }) {
  if (settings.erDoorsOverworld === 'none' && name.startsWith('MM_PIRATE_FORTRESS_SEWERS_'))
    return 'PF';
  if (area.region === 'MM_MOON')
    return settings.erDoorsMoon ? 'Moon' : null;
  if (area.dungeon && area.dungeon !== 'TCG')
    return area.dungeon;
  return settings.erDoorsOverworld !== 'none' ? 'Overworld' : null;
}

export const towerStairs = ENTRANCES.OOT_GANON_TOWER.from;

const wellAlcoves = new Set<string>([
  ENTRANCES.OOT_BOTTOM_OF_THE_WELL_ENTRANCE_CRAWLSPACE_PASSAGE_B.from,
  ENTRANCES.OOT_BOTTOM_OF_THE_WELL_PITS_CRAWLSPACE_PASSAGE_B.from,
  ENTRANCES.OOT_BOTTOM_OF_THE_WELL_DEAD_HAND_CRAWLSPACE_PASSAGE_B.from,
  ENTRANCES.OOT_MQ_BOTTOM_OF_THE_WELL_ENTRANCE_CRAWLSPACE_PASSAGE_B.from,
  ENTRANCES.OOT_MQ_BOTTOM_OF_THE_WELL_PITS_CRAWLSPACE_PASSAGE_B.from,
  ENTRANCES.OOT_MQ_BOTTOM_OF_THE_WELL_DEAD_HAND_CRAWLSPACE_PASSAGE_B.from,
]);

export function buildDoorAreas(world: World, settings: Settings, arrivals: ExprMap) {
  const mixed = settings.erDoors === 'mixedDungeons';
  if (mixed && world.areas[towerStairs])
    world.areas[towerStairs].dungeon = 'Ganon';
  for (const [room, parent] of Object.entries(world.areas)) {
    const alcove = parent.dungeon === 'BotW' && Object.keys(parent.exits).some(exit => wellAlcoves.has(exit));
    if (mixed && settings.erDoorsVerticalHoles && room === 'OOT Bottom of the Well Basement')
      delete parent.locations['OOT Bottom of the Well Compass'];
    const chestGame = parent.dungeon === 'TCG' && chestGameUsesDungeonKeys(settings);
    if (chestGame)
      delete parent.events.OOT_CHEST_GAME_STARTED;
    for (const [exit, requirement] of Object.entries(parent.exits)) {
      const door = doors.get(exit);
      if (!door)
        continue;
      if (world.areas[exit] || door.game !== parent.game)
        throw new Error(`Invalid or duplicate door exit: ${exit}`);

      const doorRoom = physicalRoom(door.id) ?? room;
      const node: WorldArea = {
        ...parent, boss: false, locations: {}, events: {}, gossip: {},
        doorRoom, doorSection: alcove ? room : doorRoom,
        doorParent: room, routes: undefined,
        exits: { [room]: exprTrue(), [door.to]: chestGame ? exprTrue() : requirement },
      };
      if (arrivals[exit]) {
        node.exits[room] = arrivals[exit];
        node.exits[door.to] = exprTrue();
        parent.exits[exit] = requirement;
      } else {
        parent.exits[exit] = exprTrue();
      }
      world.areas[exit] = node;

      const shuffle = door.game === 'oot' ? settings.smallKeyShuffleOot : settings.smallKeyShuffleMm;
      const locked = door.locked === 'always' || (door.locked === 'anywhere' ?
        shuffle === 'anywhere' : door.locked === true && (shuffle !== 'removed' || mixed));
      if (locked) {
        if (!parent.dungeon)
          throw new Error(`No key pool for ${exit}`);
        const pool = !mixed && parent.dungeon === 'IST' ? 'ST' : parent.dungeon.toUpperCase();
        const key = itemByID(gameId(door.game, 'SMALL_KEY_' + pool, '_'));
        const ring = itemByID(gameId(door.game, 'KEY_RING_' + pool, '_'));
        node.doorLock = { id: door.id & ~1, room, key, ring };
      }
    }
  }
}

type Room = { boss?: Entrance; names: string[]; doors: Entrance[]; dungeon: string };
type Home = { dungeon: string; area: string; boss?: Entrance };
export type RoomExchange = [room: Room, home: Home];
type Layout = Partial<Record<Entrance, Entrance>>;

type RoomBudget = {
  allowance: Map<Item, number>;
  spare: Map<string, number>;
  sharedStoneTower: number;
  puzzleCosts: Map<string, number>;
};

export function roomExchanges(world: World, active: ReadonlySet<Entrance>, random: Random, decoupled: boolean,
  slots: ReadonlySet<string>, settings: Settings, { spare, puzzleCosts, allowance, sharedStoneTower }: RoomBudget,
  completed?: ReadonlySet<string>, shortage = 0) {
  const endpoints = new Map<string, Entrance>();
  const fixed = new Set<string>();
  for (const name of active) {
    const e = ENTRANCES[name];
    if (e.reverse && active.has(e.reverse))
      endpoints.set(e.from, name);
  }
  const bosses = new Map<string, Entrance>();
  for (const id of Object.keys(ENTRANCES) as Entrance[]) {
    const e = ENTRANCES[id];
    if (e.type === 'boss' && world.areas[e.from]?.exits[e.to]) {
      bosses.set(e.from, id);
      continue;
    }
    if (e.type !== 'door') {
      fixed.add(e.from);
      fixed.add(e.to);
    }
  }
  const trials = new Set<string>();
  const graph = new Map<string, Set<string>>();
  for (const [name, area] of Object.entries(world.areas)) {
    if (doors.has(name))
      continue;
    if (settings.erDoorsMoon && area.region === 'MM_MOON' && Object.keys(area.exits).some(exit => endpoints.has(exit)))
      trials.add(name);
    if ((area.dungeon && area.dungeon !== 'TCG' && !area.boss) || trials.has(name))
      graph.set(name, new Set());
  }
  for (const [name, area] of Object.entries(world.areas)) {
    if (endpoints.has(name))
      continue;
    for (const exit of Object.keys(area.exits)) {
      if ((name === 'MM Moon' && trials.has(exit)) || (exit === 'MM Moon' && trials.has(name)))
        continue;
      if (bosses.has(exit) && isBossPad(name, exit))
        continue;
      if ((bosses.has(name) && ENTRANCES[bosses.get(name)!].to === exit) || endpoints.has(exit) || exit.endsWith(' WARP_SONGS') || exit.endsWith(' GLOBAL'))
        continue;
      if (graph.has(name) && graph.has(exit) && area.dungeon === world.areas[exit].dungeon) {
        graph.get(name)!.add(exit);
        graph.get(exit)!.add(name);
      } else {
        fixed.add(name);
        fixed.add(exit);
      }
    }
  }

  fixed.delete(towerStairs);

  type Group = Room & { checks: number; locks: number; balance: number; largest: number };
  const components = new Map<string, string>();
  const owners = new Map<number | string, string>();
  for (const root of graph.keys()) {
    if (components.has(root))
      continue;
    const group = new Set([root]);
    for (const name of group) {
      components.set(name, root);
      for (const next of graph.get(name)!)
        group.add(next);
    }
  }
  for (const [name, neighbors] of graph) {
    const area = world.areas[name];
    const identities: (string | number)[] = Object.keys(area.locations);
    for (const exit of Object.keys(area.exits)) {
      const end = world.areas[exit];
      if (end?.doorSection !== undefined && typeof end.doorRoom === 'number') {
        const entrance = exit === ENTRANCES.OOT_BOTTOM_OF_THE_WELL_ENTRANCE_CRAWLSPACE_PASSAGE_B.from ||
          exit === ENTRANCES.OOT_MQ_BOTTOM_OF_THE_WELL_ENTRANCE_CRAWLSPACE_PASSAGE_B.from;
        identities.push(entrance ? end.doorRoom : end.doorSection);
      }
    }
    for (const id of identities) {
      const owner = owners.get(id);
      if (!owner)
        owners.set(id, name);
      else if (world.areas[owner].dungeon === area.dungeon) {
        neighbors.add(owner);
        graph.get(owner)!.add(name);
      } else {
        fixed.add(owner);
        fixed.add(name);
      }
    }
  }
  const groups: Group[] = [];
  const extraRooms: Group[] = [];
  if (settings.erDoorsOverworld === 'mixed') {
    const outsideAccess = new Set<string>();
    const byRoom = new Map<number, Group>();
    for (const [name, area] of Object.entries(world.areas)) {
      if (endpoints.has(name))
        continue;
      for (const exit of Object.keys(area.exits))
        if (exit !== name) outsideAccess.add(exit);
    }
    for (const [name, area] of Object.entries(world.areas)) {
      if (doors.has(name) || (area.dungeon && area.dungeon !== 'TCG') || area.region === 'MM_MOON')
        continue;
      const ends = Object.keys(area.exits).flatMap(exit => endpoints.get(exit) ?? []);
      if (!ends.length)
        continue;
      const outside = outsideAccess.has(name);
      const dungeon = outside && area.dungeon !== 'TCG' ? 'Overworld' : 'Interior';
      const checks = !outside
        ? Object.keys(area.locations).filter(id => slots.has(id)).length : 0;
      const locks = ends.filter(id => world.areas[ENTRANCES[id].from].doorLock).length;
      const room = world.areas[ENTRANCES[ends[0]].from].doorRoom;
      const singleRoom = typeof room === 'number' && ends.every(id => world.areas[ENTRANCES[id].from].doorRoom === room);
      const group = singleRoom ? byRoom.get(room) : undefined;
      if (group && group.dungeon === dungeon) {
        if (!outside) group.names.push(name);
        group.doors.push(...ends);
        group.checks += checks;
        group.locks += locks;
        group.balance += ends.length - 2;
        group.largest += ends.length;
      } else {
        const entry = { names: outside ? [] : [name], doors: ends, dungeon, checks, locks,
          balance: ends.length - 2, largest: ends.length };
        extraRooms.push(entry);
        if (singleRoom) byRoom.set(room, entry);
      }
    }
  }
  const fixedDoors = new Map<string, { count: number; balance: number; largest: number }>();
  for (const root of graph.keys()) {
    const trial = trials.has(root);
    const dungeon = trial ? 'Moon' : world.areas[root].dungeon!;
    const group = new Set([root]);
    for (const name of group) {
      for (const next of graph.get(name)!)
        group.add(next);
    }
    const names = [...group];
    for (const name of names)
      graph.delete(name);
    const ends = names.flatMap(name => Object.keys(world.areas[name].exits).flatMap(exit => endpoints.get(exit) ?? []));
    if (!ends.length)
      continue;
    const pieces = new Set(names.filter(name => Object.keys(world.areas[name].exits).some(exit => endpoints.has(exit))).map(name => components.get(name)));
    const balance = ends.length - 2 * pieces.size;
    const counts = new Map<number | string, number>();
    for (const id of ends) {
      const room = world.areas[ENTRANCES[id].from].doorSection!;
      counts.set(room, (counts.get(room) ?? 0) + 1);
    }
    const largest = Math.max(...counts.values());
    if (names.some(name => fixed.has(name))) {
      const base = fixedDoors.get(dungeon) ?? { count: 0, balance: 2, largest: 0 };
      base.count += ends.length;
      base.balance += balance;
      base.largest = Math.max(base.largest, largest);
      fixedDoors.set(dungeon, base);
      continue;
    }
    const locations = new Set(names.flatMap(name => Object.keys(world.areas[name].locations)));
    let checks = 0;
    for (const loc of locations)
      checks += Number(slots.has(loc)) - (puzzleCosts.get(loc) ?? 0);
    const boss = names.map(name => bosses.get(name)).find(Boolean);
    const locks = ends.filter(id => world.areas[ENTRANCES[id].from].doorLock).length;
    const pool = trial ? extraRooms : groups;
    pool.push({ names, doors: ends, dungeon, checks, boss, locks, balance, largest });
  }

  const homes = new Map<string, Home>();
  for (const group of groups) {
    if (group.boss || !homes.has(group.dungeon))
      homes.set(group.dungeon, { dungeon: group.dungeon, area: group.names[0], boss: group.boss });
  }
  const approaches = groups.filter(g => g.boss);
  const ordinary = groups.filter(g => !g.boss);
  const fixedLocks = new Map<string, number>();
  for (const area of Object.values(world.areas)) {
    if (area.dungeon && area.doorLock)
      fixedLocks.set(area.dungeon, (fixedLocks.get(area.dungeon) ?? 0) + 1);
  }
  for (const group of groups) {
    const d = group.dungeon;
    fixedLocks.set(d, (fixedLocks.get(d) ?? 0) - group.locks);
    spare.set(d, (spare.get(d) ?? 0) - group.checks);
  }

  const rejected = new Map<Group, Set<Home>>();
  const hall = groups.find(group => group.names.includes(towerStairs));
  if (hall && completed?.size)
    rejected.set(hall, new Set([...homes.values()].filter(home =>
      completed.has(home.dungeon === 'IST' ? 'ST' : home.dungeon))));
  function evaluate(home: Home, rooms: Set<Group>) {
    const d = home.dungeon;
    const base = fixedDoors.get(d);
    let count = base?.count ?? 0;
    let balance = base?.balance ?? 2;
    let largest = base?.largest ?? 0;
    let free = spare.get(d) ?? 0;
    let locks = fixedLocks.get(d) ?? 0;
    let approach = d;
    let unreachable = 0;
    for (const room of rooms) {
      if (rejected.get(room)?.has(home))
        unreachable++;
      count += room.doors.length;
      balance += room.balance;
      largest = Math.max(largest, room.largest);
      free += room.checks;
      locks += room.locks;
      if (room.boss)
        approach = room.dungeon;
    }
    const keys = homeKeys.get(d);
    if (keys) {
      if ((keys.isMm ? settings.smallKeyShuffleMm : settings.smallKeyShuffleOot) === 'removed')
        locks = 0;
      const ring = (keys.isMm ? world.resolvedFlags.smallKeyRingMm : world.resolvedFlags.smallKeyRingOot).has(d);
      const item = ring ? keys.ring : keys.key;
      free -= Math.max(0, (ring ? Number(locks > 0) : locks) - (allowance.get(item) ?? 0));
      const boss = needsBossKey(approach, d, settings);
      if (boss)
        free -= Math.max(0, 1 - (allowance.get(boss) ?? 0));
    }
    const outside = settings.erDoorsSameRoom || settings.erSelfLoops ? 0 : 2 * largest - count;
    const deficit = Math.max(0, -balance, outside) + Math.max(0, -free, locks - 31);
    return { cost: 100 * unreachable + 4 * deficit + (decoupled ? 0 : count % 2), free };
  }

  function distribute() {
    const bins = [...homes.values()].map(home => ({ home, rooms: new Set<Group>(), cost: 0, free: 0 }));
    const byDungeon = new Map(bins.map(bin => [bin.home.dungeon, bin]));
    for (const pool of [approaches, ordinary]) {
      const shuffled = shuffle(random, pool);
      pool.forEach((slot, i) => byDungeon.get(slot.dungeon)!.rooms.add(shuffled[i]));
    }
    for (const room of extraRooms)
      sample(random, bins).rooms.add(room);
    if (completed?.size) {
      const active = bins.filter(b => !completed.has(b.home.dungeon === 'IST' ? 'ST' : b.home.dungeon));
      let remaining = shortage;
      for (const bin of shuffle(random, bins)) {
        if (!active.length || active.includes(bin)) continue;
        for (const room of bin.rooms) {
          if (remaining <= 0) break;
          if (room.boss || room.checks <= 0) continue;
          bin.rooms.delete(room);
          sample(random, active).rooms.add(room);
          remaining -= room.checks;
        }
      }
    }
    type Bin = typeof bins[number];
    const refresh = (bin: Bin) => Object.assign(bin, evaluate(bin.home, bin.rooms));
    const towerCost = () => 4 * Math.max(0, sharedStoneTower - (byDungeon.get('ST')?.free ?? 0) - (byDungeon.get('IST')?.free ?? 0));
    function move(room: Group, from: Bin, to: Bin, swap?: Group) {
      from.rooms.delete(room);
      to.rooms.add(room);
      if (swap) {
        to.rooms.delete(swap);
        from.rooms.add(swap);
      }
      refresh(from);
      refresh(to);
    }
    function balance() {
      bins.forEach(refresh);
      for (;;) {
        const tower = towerCost();
        const invalid = bins.filter(b => b.cost || (tower && ['ST', 'IST'].includes(b.home.dungeon)));
        if (!invalid.length)
          return bins.flatMap(b => [...b.rooms].filter(r => r.dungeon !== b.home.dungeon).map((r): RoomExchange => [r, b.home]));
        const target = sample(random, invalid);
        let best = 0;
        const choices: Parameters<typeof move>[] = [];
        for (const other of bins) {
          if (other === target)
            continue;
          for (const [from, to] of [[target, other], [other, target]]) {
            const before = from.cost + to.cost + tower;
            for (const room of [...from.rooms]) {
              let swap: Group | undefined;
              if (room.boss) {
                if (!rejected.get(room)?.has(from.home))
                  continue;
                swap = [...to.rooms].find(r => r.boss);
                if (!swap)
                  continue;
              }
              move(room, from, to, swap);
              const gain = before - from.cost - to.cost - towerCost();
              move(room, to, from, swap);
              if (gain > best) {
                best = gain;
                choices.length = 0;
              }
              if (gain > 0 && gain === best)
                choices.push([room, from, to, swap]);
            }
          }
        }
        if (!choices.length)
          return;
        move(...sample(random, choices));
      }
    }
    const assignments = balance();
    if (!assignments)
      return;
    function repair(missing: ReadonlySet<string>, layout: World) {
      const missingBosses = new Set<string>();
      const hasMissing = (area: WorldArea) => Object.keys(area.locations).some(id => missing.has(id));
      for (const names of Object.values(layout.dungeonsBossAreas)) {
        for (const name of names) {
          const area = layout.areas[name];
          if (area.dungeon && hasMissing(area))
            missingBosses.add(area.dungeon);
        }
      }
      let changed = false;
      for (const { rooms, home } of bins) {
        for (const room of rooms) {
          if (!(room.boss && missingBosses.has(home.dungeon)) && !room.names.some(name => hasMissing(world.areas[name])))
            continue;
          const failed = rejected.get(room) ?? new Set<Home>();
          failed.add(home);
          rejected.set(room, failed);
          changed = true;
        }
      }
      return changed ? balance() : undefined;
    }
    return { assignments, repair };
  }
  for (let attempt = 0; attempt < 32; attempt++) {
    const plan = distribute();
    if (plan)
      return plan;
  }
  throw new LogicEntranceError('Unable to distribute mixed dungeon rooms');
}

export function applyRoomHomes(world: World, original: World, assignments: RoomExchange[]) {
  world.roomExchanges = assignments;
  for (const [room, home] of assignments) {
    const region = original.areas[home.area].region;
    for (const name of room.names) {
      const area = world.areas[name];
      area.dungeon = home.dungeon;
      area.region = region;
      for (const loc of Object.keys(area.locations)) {
        const source = original.areas[name].dungeon;
        if (source)
          world.dungeons[source].delete(loc);
        world.dungeons[home.dungeon].add(loc);
        world.regions[loc] = region;
      }
    }
    room.doors.forEach(door => {
      const end = world.areas[ENTRANCES[door].from];
      end.dungeon = home.dungeon;
      end.region = region;
    });
  }
}

export function isBossPad(name: string, exit: string) {
  return name.startsWith('MM ') && name.includes(' Entrance') && exit.endsWith(' Boss Access');
}

export function withoutBossKey(expr: Expr): Expr {
  if (expr.type === 'item' && /^(MM|OOT)_BOSS_KEY_/.test(expr.item.id))
    return exprTrue();
  if (expr.type === 'and' || expr.type === 'or')
    return annotate((expr.type === 'and' ? exprAnd : exprOr)(expr.exprs.map(withoutBossKey)), expr.notes);
  return expr;
}

export function homeBossKey(expr: Expr, physical: string, dungeon: string, settings: Settings): Expr {
  const base = withoutBossKey(expr);
  const key = needsBossKey(physical, dungeon, settings);
  return key ? exprAnd([base, exprHas(key, 1)]) : base;
}

export function physicalEntrances(world: World) {
  if (!world.roomExchanges)
    return world.entranceOverrides;
  const result = new Map(world.entranceOverrides);
  for (const [room, home] of world.roomExchanges) {
    if (room.boss && home.boss)
      result.set(room.boss, world.entranceOverrides.get(home.boss) ?? home.boss);
  }
  return result;
}

export function isBlockedDoorLink(world: World, settings: Settings, src: Entrance, dst: Entrance) {
  const a = ENTRANCES[src], b = ENTRANCES[dst];
  if (a.type !== 'door' || b.type !== 'door')
    return false;
  if (a.reverse === dst)
    return !settings.erSelfLoops;
  return !settings.erDoorsSameRoom && world.areas[a.from].doorSection === world.areas[b.to].doorSection;
}

export function retryDoorLinks(world: World, active: ReadonlySet<Entrance>, starts: readonly Entrance[], settings: Settings, slots: ReadonlySet<string>, dungeon: string, random: Random) {
  const decoupled = settings.erDecoupled;
  const groups = new Map<string, Entrance[]>();
  const links = new Map<Entrance, Entrance>();
  const source = new Map<string, Entrance>();
  for (const [name, target] of world.entranceOverrides) {
    const src = name as Entrance, dst = target as Entrance;
    if (!active.has(src) || !active.has(dst))
      continue;
    const a = ENTRANCES[src], b = ENTRANCES[dst];
    const home = world.areas[a.from].dungeon;
    if (!home || home === 'TCG' || home !== world.areas[b.to].dungeon || !a.reverse || !b.reverse)
      continue;
    if (!decoupled && (!active.has(b.reverse) || !active.has(a.reverse) || world.entranceOverrides.get(b.reverse) !== a.reverse))
      continue;
    const group = groups.get(home) ?? [];
    group.push(src);
    groups.set(home, group);
    source.set(a.from, src);
    links.set(src, dst);
  }

  const fixed = new Map<string, string[]>();
  const reachable = (start: string, home: string, keyless = false) => {
    const seen = new Set([start]);
    for (const name of seen) {
      const door = source.get(name);
      if (door && !(keyless && world.areas[name].doorLock))
        seen.add(ENTRANCES[links.get(door)!].to);
      let exits = fixed.get(name);
      if (!exits) {
        const current = door && ENTRANCES[world.entranceOverrides.get(door) as Entrance].to;
        exits = Object.keys(world.areas[name].exits).filter(x => x !== current && world.areas[x]?.dungeon === home);
        fixed.set(name, exits);
      }
      for (const exit of exits)
        seen.add(exit);
    }
    return seen;
  };
  const changes: Layout[] = [];
  for (const [home, group] of groups) {
    if (home !== dungeon)
      continue;
    const roots = starts.map(id => ENTRANCES[id].to).filter(x => world.areas[x]?.dungeon === home);
    if (!roots.length)
      roots.push(ENTRANCES[group[0]].from);
    const required = roots.map(start => reachable(start, home));
    const locked = group.some(id => world.areas[ENTRANCES[id].from].doorLock);
    const countChecks = (start: string) => {
      let count = 0;
      for (const name of reachable(start, home, true))
        count += Object.keys(world.areas[name].locations).filter(loc => slots.has(loc)).length;
      return count;
    };
    const early = locked ? roots.map(countChecks) : [];
    const valid = () => roots.every((start, i) => {
      const seen = reachable(start, home);
      for (const name of required[i])
        if (!seen.has(name)) return false;
      return !locked || countChecks(start) >= early[i];
    });
    const connect = (a: Entrance, b: Entrance) => {
      links.set(a, b);
      if (!decoupled)
        links.set(ENTRANCES[b].reverse!, ENTRANCES[a].reverse!);
    };
    let rerolls = Math.ceil(group.length / 8);
    for (const a of shuffle(random, group)) {
      if (!rerolls)
        break;
      const x = links.get(a)!;
      for (const b of shuffle(random, group)) {
        const y = links.get(b)!;
        if (a === b || isBlockedDoorLink(world, settings, a, y) || isBlockedDoorLink(world, settings, b, x))
          continue;
        if (!decoupled && (ENTRANCES[a].reverse === x) !== (ENTRANCES[b].reverse === y))
          continue;
        connect(a, y);
        connect(b, x);
        if (valid()) {
          --rerolls;
          break;
        }
        connect(a, x);
        connect(b, y);
      }
    }
    const patch: Layout = {};
    for (const src of group) {
      const dst = links.get(src)!;
      if (world.entranceOverrides.get(src) !== dst)
        patch[src] = dst;
    }
    if (Object.keys(patch).length)
      changes.push(patch);
  }
  return changes;
}
