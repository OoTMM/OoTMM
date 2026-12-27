import { isKnobDoor } from './door-rooms';
import { ENTRANCES, gameId, type Game } from '@ootmm/data';
import type { Settings } from '@ootmm/core';
import { exprAnd, exprFalse, exprOr, exprTrue, type Expr, type ExprParser } from '../expr';
import { exprTransform } from './optimizer';
import type { ExprMap, World, WorldArea } from './types';

const holes = new Set(Object.values(ENTRANCES)
  .filter(e => e.passage === 'vertical' || e.passage === 'horizontal').map(e => e.from));

const knobRooms = new Set(Object.values(ENTRANCES)
  .filter(e => e.type === 'door' && isKnobDoor(e.id)).map(e => e.from));

type Conditions = { carried: Expr; burning_stick: Expr };
type Route = { exit: Conditions; enter: Conditions };
export type Routes = Record<string, Route>;
type Rule = boolean | string;
type ByKind = { carried?: Rule; burning_stick?: Rule };
type Direction = Rule | ByKind;
type Override = boolean | (ByKind & { exit?: Direction; enter?: Direction });

export function prepareRoutes(exits: Record<string, string>, overrides: Record<string, Override> = {}, game: Game,
  parser: ExprParser, resolve: (s: string) => string) {
  const routes: Routes = {};
  for (const name of Object.keys(overrides))
    if (!Object.hasOwn(exits, name)) throw new Error('Unknown transport exit: ' + name);
  for (const [name, text] of Object.entries(exits)) {
    const override = overrides[name];
    const options = typeof override === 'boolean' ? { exit: override } : override ?? {};
    const direction = (value: Direction, leaving: boolean): Conditions => {
      const condition = (kind: keyof Conditions) => {
        const rule = typeof value === 'object' ? value[kind] : value;
        if (rule === undefined) return leaving ? parser.parseRule(resolve(text), kind) : exprTrue();
        if (typeof rule === 'boolean') return rule ? exprTrue() : exprFalse();
        return parser.parseRule(resolve(rule));
      };
      return { carried: condition('carried'), burning_stick: condition('burning_stick') };
    };
    routes[gameId(game, name, ' ')] = {
      exit: direction(options.exit ?? options, true),
      enter: direction(options.enter ?? true, false),
    };
  }
  return routes;
}

function substitute(rule: Expr, id: string) {
  return exprTransform(rule, e => e.type === 'event' && /^(OOT|MM)_CARRY_/.test(e.event)
    ? e.event.endsWith('_CARRY_' + id.toUpperCase()) ? exprTrue() : exprFalse() : null);
}

function uses(rule: Expr, id: string): boolean {
  if (rule.type === 'and' || rule.type === 'or') return rule.exprs.some(x => uses(x, id));
  if (rule.type === 'enemy') return uses(rule.expr, id);
  return rule.type === 'event' && rule.event.endsWith('_CARRY_' + id.toUpperCase());
}

function local(map: ExprMap, id: string) {
  return Object.fromEntries(Object.entries(map).filter(([, e]) => uses(e, id)).map(([k, e]) => [k, substitute(e, id)]));
}

export function buildTransport(world: World, settings: Settings) {
  const { oot, mm } = world.exprParsers;
  const used = new Set([...oot.carryUses, ...mm.carryUses]);
  if (settings.erDoors === 'none' || !used.size) return;
  const carryFire = settings.tricks.includes('DOOR_BURNING_STICK');
  const rooms = new Map<string, Routes>();
  for (const [name, room] of Object.entries(world.areas))
    if (room.routes) rooms.set(name, room.routes());
  const sticks = settings.games === 'ootmm'
    ? exprAnd([world.exprParsers.oot.parseRule('can_use_sticks'), world.exprParsers.mm.parseRule('can_use_sticks')]) : exprFalse();
  for (const id of used) {
    const fire = id === 'burning_stick';
    const needed = new Set<string>();
    const pickups = new Map<string, Expr>();
    const incoming = new Map<string, string[]>();
    type Link = { pass: Expr; to: string; door?: WorldArea; consume: Expr };
    const links = new Map<string, Link[]>();
    for (const [name, routes] of rooms) {
      const room = world.areas[name];
      const source = room.resources?.[id];
      if (source && source.type !== 'false')
        pickups.set(name, fire ? exprAnd([source, world.exprParsers[room.game].parseRule('can_use_sticks')]) : source);
      if ([...Object.values(room.events), ...Object.values(room.locations)].some(e => uses(e, id))) needed.add(name);
      const list: Link[] = [];
      links.set(name, list);
      for (const [exit, route] of Object.entries(routes)) {
        const dest = world.areas[exit];
        if (!dest || !room.exits[exit]) continue;
        const door = dest.doorRoom !== undefined ? dest : undefined;
        for (const [target, rule] of door ? Object.entries(door.exits) : [[exit, room.exits[exit]] as const]) {
          const end = world.areas[target];
          if (!end || (door && end.doorRoom === undefined)) continue;
          const to = door ? end.doorParent : target;
          if (!to || !rooms.has(to) || (door && !end.exits[to])) continue;
          const cross = room.game !== end.game;
          if (cross && !door) continue;
          const consume = uses(rule, id) ? substitute(rule, id) : exprFalse();
          if (consume.type !== 'false') needed.add(name);
          const kind = fire ? 'burning_stick' : 'carried';
          const arrival = door ? rooms.get(to)![target].enter[kind] : exprTrue();
          const holeToKnob = door && holes.has(exit) && knobRooms.has(target);
          const pass = holeToKnob || (fire && door && !carryFire) ? exprFalse() : exprAnd([substitute(rule, fire ? id : ''), substitute(route.exit[kind], id),
            substitute(arrival, id), cross && fire ? sticks : exprTrue()]);
          if (pass.type !== 'false') {
            if (!incoming.has(to)) incoming.set(to, []);
            incoming.get(to)!.push(name);
          }
          list.push({ to, door, pass, consume });
        }
      }
    }
    if (!pickups.size || !needed.size) continue;
    for (const to of needed) for (const from of incoming.get(to) ?? []) needed.add(from);
    const queue: [string, string][] = [];
    const add = (room: string) => {
      const key = '@carry/' + id + '/' + room;
      if (!world.areas[key]) {
        const base = world.areas[room];
        world.areas[key] = { ...base, carrying: id, routes: undefined, ageChange: false,
          exits: { [room]: exprTrue() }, events: local(base.events, id), locations: local(base.locations, id), gossip: {} };
        queue.push([room, key]);
      }
      return key;
    };
    for (const [room, condition] of pickups)
      if (needed.has(room)) world.areas[room].exits[add(room)] = condition;
    for (const [room, key] of queue) {
      const node = world.areas[key];
      for (const [i, link] of links.get(room)!.entries()) {
        const exits: ExprMap = {};
        if (link.consume.type !== 'false') exits[link.to] = link.consume;
        if (link.pass.type !== 'false' && needed.has(link.to)) {
          const target = add(link.to);
          exits[target] = link.pass;
        }
        if (!Object.keys(exits).length) continue;
        if (link.door?.doorLock) {
          const lock = key + '/lock/' + i;
          node.exits[lock] = exprTrue();
          world.areas[lock] = { ...node, events: {}, locations: {}, exits, doorLock: link.door.doorLock };
        } else {
          for (const [to, rule] of Object.entries(exits))
            node.exits[to] = node.exits[to] ? exprOr([node.exits[to], rule]) : rule;
        }
      }
    }
  }
}
