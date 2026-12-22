import { homeKeyPlan, homeKeys, needsBossKey } from './home-keys';
import { physicalRoom } from './door-rooms';
import { sample, shuffle, type Random, type Settings } from '@ootmm/core';
import type { World, WorldArea } from './types';

import { ENTRANCES, gameId, type Entrance } from '@ootmm/data';
import { exprTrue, exprAnd, exprOr, exprHas, type Expr } from '../expr';
import { itemByID, type Item } from '../items';

const doors = new Map(Object.values(ENTRANCES).filter(e => e.type === 'door').map(e => [e.from, e]));

export function buildDoorAreas(world: World, settings: Settings) {
  const mixed = settings.erDoors === 'ownDungeon' && settings.erDoorsMixRooms;
  for (const [room, parent] of Object.entries(world.areas)) {
    for (const [exit, requirement] of Object.entries(parent.exits)) {
      const door = doors.get(exit);
      if (!door)
        continue;
      if (world.areas[exit] || door.game !== parent.game)
        throw new Error(`Invalid or duplicate door exit: ${exit}`);

      const node: WorldArea = {
        ...parent, boss: false, locations: {}, events: {}, gossip: {},
        doorRoom: physicalRoom(door.id) ?? room,
        exits: { [room]: exprTrue(), [door.to]: requirement },
      };
      world.areas[exit] = node;
      parent.exits[exit] = exprTrue();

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
export type RoomExchange = [Room, Room];
type Layout = Partial<Record<Entrance, Entrance>>;

type RoomBudget = {
  allowance: Map<Item, number>;
  spare: Map<string, number>;
  sharedStoneTower: number;
  puzzleCosts: Map<string, number>;
};

export function roomExchanges(world: World, active: ReadonlySet<Entrance>, random: Random, decoupled: boolean,
  slots: ReadonlySet<string>, settings: Settings, { spare, puzzleCosts, allowance, sharedStoneTower }: RoomBudget) {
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
  const graph = new Map<string, Set<string>>();
  for (const [name, area] of Object.entries(world.areas)) {
    if (area.dungeon && area.dungeon !== 'TCG' && !area.boss && !doors.has(name))
      graph.set(name, new Set());
  }
  for (const [name, area] of Object.entries(world.areas)) {
    if (endpoints.has(name))
      continue;
    for (const exit of Object.keys(area.exits)) {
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

  type Group = Room & { checks: number; locks: number; balance: number };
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
      const door = doors.get(exit);
      const room = door && physicalRoom(door.id);
      if (room !== undefined)
        identities.push(room);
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
  const slack = new Map<string, number>();
  for (const root of graph.keys()) {
    const dungeon = world.areas[root].dungeon!;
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
    slack.set(dungeon, (slack.get(dungeon) ?? 2) + balance);
    if (names.some(name => fixed.has(name)))
      continue;
    const locations = new Set(names.flatMap(name => Object.keys(world.areas[name].locations)));
    let checks = 0;
    for (const loc of locations)
      checks += Number(slots.has(loc)) - (puzzleCosts.get(loc) ?? 0);
    const boss = names.map(name => bosses.get(name)).find(Boolean);
    const locks = ends.filter(id => world.areas[ENTRANCES[id].from].doorLock).length;
    groups.push({ names, doors: ends, dungeon, checks, boss, locks, balance });
  }

  const fits = (a: Group, b: Group) =>
    (a.dungeon === b.dungeon || slack.get(a.dungeon)! + b.balance >= a.balance);
  const transfer = (a: Group, b: Group) => {
    slack.set(a.dungeon, slack.get(a.dungeon)! + b.balance - a.balance);
  };
  const initialSlack = new Map(slack);
  const pairs: [Group, Group][] = [];
  const compatible = (a: Group, b: Group) =>
    (decoupled || (a.doors.length + b.doors.length) % 2 === 0) && fits(a, b) && fits(b, a);
  const trade = (a: Group, b: Group) => {
    if (a.dungeon === b.dungeon)
      return;
    transfer(a, b);
    transfer(b, a);
    pairs.push([a, b]);
  };
  const remaining = shuffle(random, groups.filter(g => !g.boss));
  const approaches = shuffle(random, groups.filter(g => g.boss));
  const bundle = (base: Group, extra: Group): Group => ({
    dungeon: base.dungeon, boss: base.boss,
    names: base.names.concat(extra.names), doors: base.doors.concat(extra.doors),
    checks: base.checks + extra.checks, locks: base.locks + extra.locks, balance: base.balance + extra.balance,
  });
  function support(base: Group, target: Group) {
    const options = remaining.filter(g => g.dungeon === base.dungeon);
    for (const room of options) {
      const combined = bundle(base, room);
      if (compatible(combined, target))
        return { combined, rooms: [room] };
    }
    for (const [i, room] of options.entries()) {
      const combined = bundle(base, room);
      for (const other of options.slice(i + 1)) {
        const both = bundle(combined, other);
        if (compatible(both, target))
          return { combined: both, rooms: [room, other] };
      }
    }
  }
  while (approaches.length) {
    const a = approaches.pop()!;
    const choices = [{ left: a, right: a, rooms: [] as Group[], partner: a }];
    for (const b of approaches) {
      if (compatible(a, b)) {
        choices.push({ left: a, right: b, rooms: [], partner: b });
        continue;
      }
      const left = support(a, b);
      const right = support(b, a);
      if (left && (!right || sample(random, [true, false])))
        choices.push({ left: left.combined, right: b, rooms: left.rooms, partner: b });
      else if (right)
        choices.push({ left: a, right: right.combined, rooms: right.rooms, partner: b });
    }
    const choice = sample(random, choices);
    if (choice.partner === a)
      continue;
    approaches.splice(approaches.indexOf(choice.partner), 1);
    for (const room of choice.rooms)
      remaining.splice(remaining.indexOf(room), 1);
    trade(choice.left, choice.right);
  }
  while (remaining.length) {
    const a = remaining.pop()!;
    const index = remaining.findIndex(b => compatible(a, b));
    if (index !== -1)
      trade(a, remaining.splice(index, 1)[0]);
  }
  function discard(rejected: (room: Group) => boolean) {
    const previous = pairs.splice(0);
    for (const [dungeon, count] of initialSlack)
      slack.set(dungeon, count);
    for (const [a, b] of previous) {
      if (!rejected(a) && !rejected(b) && fits(a, b) && fits(b, a))
        trade(a, b);
    }
  }
  function checkCapacity() {
    for (;;) {
      const free = new Map(spare);
      for (const [a, b] of pairs) {
        const left = a.dungeon;
        const right = b.dungeon;
        free.set(left, (free.get(left) ?? 0) + b.checks - a.checks);
        free.set(right, (free.get(right) ?? 0) + a.checks - b.checks);
      }
      const plan = homeKeyPlan(world, pairs, settings);
      for (const [home, keys] of homeKeys) {
        let available = free.get(home) ?? 0;
        for (const item of [keys.key, keys.ring, keys.boss]) {
          if (item)
            available -= Math.max(0, (plan.counts.get(item) ?? 0) - (allowance.get(item) ?? 0));
        }
        free.set(home, (plan.ids.get(home)?.size ?? 0) > 31 ? -1 : available);
      }
      const towerShort = (free.get('ST') ?? 0) + (free.get('IST') ?? 0) < sharedStoneTower;
      const short = (a: Group, b: Group) => (a.checks > b.checks || b.locks || b.boss) &&
        ((free.get(a.dungeon) ?? 0) < 0 || (towerShort && (a.dungeon === 'ST' || a.dungeon === 'IST')));
      const conflicts = pairs.filter(([a, b]) => short(a, b) || short(b, a));
      if (!conflicts.length)
        return;
      const [room] = sample(random, conflicts);
      discard(r => r === room);
    }
  }
  function repair(unreachable: ReadonlySet<string>) {
    const count = pairs.length;
    discard(r => r.names.some(name => Object.keys(world.areas[name].locations).some(id => unreachable.has(id))));
    checkCapacity();
    return pairs.length > 0 && pairs.length < count;
  }
  checkCapacity();
  return { pairs, repair };
}

export function applyRoomHomes(world: World, original: World, pairs: RoomExchange[], settings: Settings) {
  world.roomExchanges = pairs;
  function assign(room: Room, home: Room) {
    const region = original.areas[home.names[0]].region;
    for (const name of room.names) {
      const area = world.areas[name];
      area.dungeon = home.dungeon;
      area.region = region;
      for (const loc of Object.keys(area.locations)) {
        world.dungeons[room.dungeon].delete(loc);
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
  for (const [a, b] of pairs) {
    assign(a, b);
    assign(b, a);
  }
  for (const [name, lock] of homeKeyPlan(original, pairs, settings, world).locks)
    world.areas[name].doorLock = lock;
}

export function isBossPad(name: string, exit: string) {
  return name.startsWith('MM ') && name.includes(' Entrance') && exit.endsWith(' Boss Access');
}

export function withoutBossKey(expr: Expr): Expr {
  if (expr.type === 'item' && /^(MM|OOT)_BOSS_KEY_/.test(expr.item.id))
    return exprTrue();
  if (expr.type === 'and' || expr.type === 'or')
    return (expr.type === 'and' ? exprAnd : exprOr)(expr.exprs.map(withoutBossKey));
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
  for (const [a, b] of world.roomExchanges) {
    if (a.boss && b.boss) {
      result.set(a.boss, world.entranceOverrides.get(b.boss) ?? b.boss);
      result.set(b.boss, world.entranceOverrides.get(a.boss) ?? a.boss);
    }
  }
  return result;
}

export function isBlockedDoorLink(world: World, settings: Settings, src: Entrance, dst: Entrance) {
  const a = ENTRANCES[src], b = ENTRANCES[dst];
  if (a.type !== 'door' || b.type !== 'door')
    return false;
  if (a.reverse === dst)
    return !settings.erSelfLoops;
  return !settings.erDoorsSameRoom && world.areas[a.from].doorRoom === world.areas[b.to].doorRoom;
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
