import type { Settings } from '@ootmm/core';
import type { Age } from '../age';
import type { AreaData, Expr, ExprDependencies, ExprRestrictions, ExprState } from '../expr';
import type { Item, ItemsCount } from '../items';
import type { World, WorldArea } from '../world';

import { exprAnd, exprFalse, exprOr, exprTrue, MM_TIME_SLICES, OOT_TIME, OOT_TIME_ALL } from '../expr';
import { AGES } from '../age';
import { Items } from '../items';

export const EVENT_TIME_TRAVEL = 'OOT_TIME_TRAVEL_AT_WILL';

const MASKS_BITS_SET = [
  0x00000001, 0x00000003, 0x00000007, 0x0000000f,
  0x0000001f, 0x0000003f, 0x0000007f, 0x000000ff,
  0x000001ff, 0x000003ff, 0x000007ff, 0x00000fff,
  0x00001fff, 0x00003fff, 0x00007fff, 0x0000ffff,
  0x0001ffff, 0x0003ffff, 0x0007ffff, 0x000fffff,
  0x001fffff, 0x003fffff, 0x007fffff, 0x00ffffff,
  0x01ffffff, 0x03ffffff, 0x07ffffff, 0x0fffffff,
  0x1fffffff, 0x3fffffff, 0x7fffffff, 0xffffffff,
];

export const MASK_MM_TIME = MM_TIME_SLICES.length > 32 ? 0xffffffff : MASKS_BITS_SET[MM_TIME_SLICES.length - 1];
export const MASK_MM_TIME2 = MM_TIME_SLICES.length > 32 ? MASKS_BITS_SET[MM_TIME_SLICES.length - 33] : 0;

export function ootTimeMask(time: WorldArea['time']) {
  switch (time) {
  case 'day': return OOT_TIME.DAY;
  case 'night': return OOT_TIME.NIGHT;
  case 'flow': return OOT_TIME_ALL;
  default: return 0;
  }
}

export function waitUntilEnd(data: AreaData) {
  let mmTime;
  let mmTime2;
  if (data.mmTime) {
    mmTime = data.mmTime;
    mmTime = (mmTime | (mmTime << 1));
    mmTime = (mmTime | (mmTime << 2));
    mmTime = (mmTime | (mmTime << 4));
    mmTime = (mmTime | (mmTime << 8));
    mmTime = (mmTime | (mmTime << 16));
    mmTime2 = 0xffffffff;
  } else {
    mmTime2 = data.mmTime2;
    mmTime2 = (mmTime2 | (mmTime2 << 1));
    mmTime2 = (mmTime2 | (mmTime2 << 2));
    mmTime2 = (mmTime2 | (mmTime2 << 4));
    mmTime2 = (mmTime2 | (mmTime2 << 8));
    mmTime2 = (mmTime2 | (mmTime2 << 16));
    mmTime = 0;
  }

  mmTime = (mmTime & MASK_MM_TIME) >>> 0;
  mmTime2 = (mmTime2 & MASK_MM_TIME2) >>> 0;

  data.mmTime = mmTime;
  data.mmTime2 = mmTime2;
}

export function worldGoalReached(settings: Settings, items: ItemsCount, events: Set<string>) {
  const ganon = events.has('OOT_GANON');
  const majora = events.has('MM_MAJORA');
  switch (settings.goal) {
  case 'any': return ganon || majora;
  case 'ganon': return ganon;
  case 'majora': return majora;
  case 'both': return ganon && majora;
  case 'triforce': return (items.get(Items.SHARED_TRIFORCE) ?? 0) >= settings.triforceGoal;
  case 'triforce3':
    return items.has(Items.SHARED_TRIFORCE_POWER) && items.has(Items.SHARED_TRIFORCE_COURAGE) && items.has(Items.SHARED_TRIFORCE_WISDOM);
  default: return false;
  }
}

export type EntranceRules = (boolean | null | undefined)[];

export function fixedRule(rules: EntranceRules, expr: Expr, state: ExprState): boolean | null {
  const cached = rules[expr.id];
  if (cached !== undefined)
    return cached;

  const value = evaluateFixedRule(rules, expr, state);
  rules[expr.id] = value;
  return value;
}

function evaluateFixedRule(rules: EntranceRules, expr: Expr, state: ExprState): boolean | null {
  switch (expr.type) {
    case 'and':
      for (const child of expr.exprs) {
        const value = fixedRule(rules, child, state);
        if (value !== true)
          return value;
      }
      return true;

    case 'or': {
      let value: false | null = false;
      for (const child of expr.exprs) {
        const result = fixedRule(rules, child, state);
        if (result === true)
          return true;
        if (result === null)
          value = null;
      }
      return value;
    }

    case 'enemy':
      return state.ignoreEnemyCombat === true || fixedRule(rules, expr.expr, state);

    case 'true': case 'false': case 'age':
    case 'item': case 'license': case 'renewable': case 'masks': case 'special':
    case 'price': case 'song-event-oot': case 'song-event-mm':
      return expr.eval(state, { items: [], events: [] }).result;

    default:
      return null;
  }
}

const SUCCESS = { result: true, restrictions: undefined } as const;
const FAILURE = { result: false } as const;

type Inventory = Pick<ExprState, 'items' | 'licenses' | 'renewables'>;
type Rule<T> = { target: T; expr: Expr | null };
type Room = {
  name: string;
  ages: Node[];
  exits?: WorldArea['exits'];
  events?: WorldArea['events'];
};

class Node {
  other!: Node;
  readonly direct: Node[] = [];
  readonly exits: { target: Node; expr: Expr }[] = [];
  readonly events: Rule<string>[] = [];
  readonly locations: Rule<number>[] = [];
  reached = false;
  queued = false;
  full = false;
  readonly data: AreaData = { ootTime: 0, mmTime: 0, mmTime2: 0, flagsOn: 0, flagsOff: 0 };
  readonly mm: boolean;
  readonly time: number;

  constructor(readonly age: Age, readonly area: WorldArea, readonly stay: boolean[] | null) {
    this.mm = area.game === 'mm';
    this.time = this.mm ? 0 : ootTimeMask(area.time);
  }
}

function canOpenAll(world: World, { items }: Inventory) {
  const locks = new Map<Item, Set<number>>();
  for (const area of Object.values(world.areas)) {
    const lock = area.doorLock;
    if (!lock) continue;
    const skeleton = lock.key.id.startsWith('OOT_') ? Items.OOT_SKELETON_KEY : Items.MM_SKELETON_KEY;
    if (items.has(skeleton) || items.has(Items.SHARED_SKELETON_KEY) || items.has(lock.ring))
      continue;
    let ids = locks.get(lock.key);
    if (!ids) locks.set(lock.key, ids = new Set());
    ids.add(lock.id);
    if (ids.size > (items.get(lock.key) ?? 0))
      return false;
  }
  return true;
}

export class EntranceSearch {
  private readonly rooms: Room[] = [];
  private readonly byName: Record<string, Room> = {};
  private rejected = false;
  private readonly queue: Node[] = [];
  private readonly reached: Node[] = [];
  private readonly withLocations: Node[] = [];
  private readonly events = new Set<string>();
  private readonly waiting = new Map<string, Node[]>();
  private readonly deps: ExprDependencies = { items: [], events: [] };
  private readonly states: ExprState[];
  private readonly simplified: Expr[][] = [[], []];
  private readonly locations = new Map<string, number>();
  private found!: Uint8Array;
  private readonly crossAge: boolean;

  static create(world: World, settings: Settings, inventory: Inventory, rules: EntranceRules[]) {
    if (settings.logic === 'none' || !canOpenAll(world, inventory))
      return null;
    const search = new EntranceSearch(world, settings, inventory, rules);
    for (const name in world.areas)
      if (!search.addRoom(name, world.areas[name])) return null;
    search.found = new Uint8Array(search.locations.size);
    return search;
  }

  private constructor(world: World, private readonly settings: Settings, inventory: Inventory, private readonly rules: EntranceRules[]) {
    const { items, licenses, renewables } = inventory;
    this.crossAge = settings.crossAge && items.has(Items.MM_MASK_ADULT);
    this.states = AGES.map(age => ({
      world, settings, items, licenses, renewables, age, events: this.events,
      ignoreEnemyCombat: settings.logic === 'allLocations',
      areaData: { ootTime: 0, mmTime: 0, mmTime2: 0, flagsOn: 0, flagsOff: 0 },
    }));
  }

  private addRoom(name: string, area: WorldArea) {
    const ages: Node[] = [];
    let stay: boolean[] | null = null;
    for (const age of AGES) {
      if (area.stay) {
        const allowed: boolean[] = [];
        for (const expr of area.stay) {
          const value = fixedRule(this.rules[age], expr, this.states[age]);
          if (value === null || (stay && stay[allowed.length] !== value)) return false;
          allowed.push(value);
        }
        stay = allowed;
      }
      const node = new Node(age, area, stay);
      ages.push(node);
      for (const loc in area.locations) {
        if (!this.locations.has(loc)) this.locations.set(loc, this.locations.size);
        this.addRule(node.locations, this.locations.get(loc)!, area.locations[loc], age);
      }
      if (node.locations.length) this.withLocations.push(node);
    }
    ages[0].other = ages[1];
    ages[1].other = ages[0];
    const room = this.byName[name] = { name, ages };
    this.rooms.push(room);
    return true;
  }

  private addRule<T>(list: Rule<T>[], target: T, expr: Expr, age: Age) {
    const rule = this.simplify(expr, age);
    if (rule.type !== 'false')
      list.push({ target, expr: rule.type === 'true' ? null : rule });
  }

  private simplify(expr: Expr, age: Age): Expr {
    const cache = this.simplified[age];
    const known = cache[expr.id];
    if (known) return known;
    const fixed = fixedRule(this.rules[age], expr, this.states[age]);
    let result = expr;
    if (fixed !== null)
      result = fixed ? exprTrue() : exprFalse();
    else if (expr.type === 'and' || expr.type === 'or') {
      const children = expr.exprs.map(child => this.simplify(child, age));
      result = expr.type === 'and' ? exprAnd(children) : exprOr(children);
    } else if (expr.type === 'enemy') {
      result = this.simplify(expr.expr, age);
    }
    return cache[expr.id] = result;
  }

  private refresh(world: World, extend: boolean) {
    if (world.areas.ASSUMED && !this.byName.ASSUMED && !this.addRoom('ASSUMED', world.areas.ASSUMED))
      return false;
    for (const room of this.rooms) {
      const area = world.areas[room.name];
      if (!area) continue;
      if (extend && (room.exits !== area.exits || room.events !== area.events)) {
        for (const node of room.ages)
          if (node.reached) this.enqueue(node);
      }
      if (room.exits !== area.exits) {
        for (const node of room.ages) {
          node.direct.length = node.exits.length = 0;
          for (const to in area.exits) {
            const expr = this.simplify(area.exits[to], node.age);
            if (expr.type === 'false') continue;
            const target = this.byName[to]?.ages[node.age];
            if (!target) return false;
            if (expr.type === 'true') node.direct.push(target);
            else node.exits.push({ target, expr });
          }
        }
        room.exits = area.exits;
      }
      if (room.events !== area.events) {
        room.events = area.events;
        for (const node of room.ages) {
          node.events.length = 0;
          for (const event in area.events)
            this.addRule(node.events, event, area.events[event], node.age);
        }
      }
    }
    return true;
  }

  private enqueue(node: Node) {
    if (!node.queued) {
      node.queued = true;
      this.queue.push(node);
    }
  }

  private evaluate(node: Node, expr: Expr, track: boolean) {
    if (expr.type === 'event') {
      if (this.events.has(expr.event)) return SUCCESS;
      if (track) this.subscribe(expr.event, node);
      return FAILURE;
    }
    const state = this.states[node.age];
    state.areaData = node.data;
    const deps = this.deps;
    deps.events.length = deps.items.length = 0;
    const result = expr.eval(state, deps);
    if (track && (!result.result || result.restrictions)) {
      for (const event of deps.events) this.subscribe(event, node);
    }
    return result;
  }

  private subscribe(event: string, node: Node) {
    let nodes = this.waiting.get(event);
    if (!nodes) this.waiting.set(event, nodes = []);
    nodes.push(node);
  }

  private addEvent(event: string) {
    this.events.add(event);
    const waiting = this.waiting.get(event);
    if (waiting)
      for (const node of waiting) this.enqueue(node);
    if (event === EVENT_TIME_TRAVEL)
      for (const node of this.reached)
        if (!node.mm && node.area.ageChange) this.enqueue(node);
  }

  private arrive(node: Node, source: AreaData, reset: boolean, r?: ExprRestrictions) {
    if (node.full) return;
    let ootTime = source.ootTime | node.time;
    let mmTime = source.mmTime;
    let mmTime2 = source.mmTime2;
    let on = source.flagsOn;
    let off = source.flagsOff;
    if (r) {
      ootTime = (source.ootTime & ~r.ootTime) | node.time;
      mmTime = (mmTime & ~r.mmTime) >>> 0;
      mmTime2 = (mmTime2 & ~r.mmTime2) >>> 0;
      on = (on | r.flagsOn) >>> 0;
      off = (off | r.flagsOff) >>> 0;
    }
    if (reset) mmTime = (mmTime | 1) >>> 0;

    const data = node.data;
    if (node.reached) {
      ootTime |= data.ootTime;
      mmTime = (mmTime | data.mmTime) >>> 0;
      mmTime2 = (mmTime2 | data.mmTime2) >>> 0;
      on = (on & data.flagsOn) >>> 0;
      off = (off & data.flagsOff) >>> 0;
      if (data.ootTime === ootTime && data.mmTime === mmTime && data.mmTime2 === mmTime2 &&
          data.flagsOn === on && data.flagsOff === off)
        return;
    } else {
      if (node.mm && !mmTime && !mmTime2) return;
      node.reached = true;
      this.reached.push(node);
    }
    data.ootTime = ootTime;
    data.mmTime = mmTime;
    data.mmTime2 = mmTime2;
    data.flagsOn = on;
    data.flagsOff = off;
    if (node.mm && (mmTime !== MASK_MM_TIME || mmTime2 !== MASK_MM_TIME2)) {
      if (node.stay) {
        let waiting = false;
        for (let i = 0; i < node.stay.length; ++i) {
          const mask = 1 << (i & 31);
          if ((i < 32 ? mmTime : mmTime2) & mask) waiting = true;
          else if (waiting && node.stay[i]) {
            if (i < 32) data.mmTime = (data.mmTime | mask) >>> 0;
            else data.mmTime2 = (data.mmTime2 | mask) >>> 0;
          } else waiting = false;
        }
      } else waitUntilEnd(data);
    }
    node.full = data.ootTime === OOT_TIME_ALL && data.mmTime === MASK_MM_TIME && data.mmTime2 === MASK_MM_TIME2 && !on && !off;
    this.enqueue(node);
  }

  run(world: World, required?: number) {
    const extend = this.rejected && required !== undefined;
    this.queue.length = 0;
    if (!this.refresh(world, extend)) return null;
    if (extend) {
      this.flood();
      if (!this.goal() || this.countLocations() < required)
        return false;
    }
    for (const node of this.reached) node.reached = node.full = false;
    this.reached.length = this.queue.length = 0;
    this.events.clear();
    this.waiting.clear();
    const start = { ootTime: 0, mmTime: 1, mmTime2: 0, flagsOn: 0, flagsOff: 0 };
    for (const node of this.byName['OOT SPAWN'].ages) this.arrive(node, start, false);
    this.flood();
    const goal = this.goal();
    const locations = this.countLocations();
    this.rejected = required !== undefined && (!goal || locations < required);
    return { goal, locations };
  }

  private goal() {
    return worldGoalReached(this.settings, this.states[0].items, this.events);
  }

  private flood() {
    for (let i = 0; i < this.queue.length; i++) {
      const node = this.queue[i];
      node.queued = false;
      if (node.mm ? this.crossAge : node.area.ageChange && this.events.has(EVENT_TIME_TRAVEL))
        this.arrive(node.other, node.data, false);
      for (const { target, expr } of node.events)
        if (!this.events.has(target) && (!expr || this.evaluate(node, expr, true).result))
          this.addEvent(target);
      for (const target of node.direct) {
        if (!target.full)
          this.arrive(target, node.data, !node.mm && target.mm);
      }
      for (const { target, expr } of node.exits) {
        if (target.full) continue;
        const result = this.evaluate(node, expr, true);
        if (result.result)
          this.arrive(target, node.data, !node.mm && target.mm, result.restrictions);
      }
    }
  }

  private countLocations() {
    this.found.fill(0);
    let locations = 0;
    for (const node of this.withLocations) {
      if (!node.reached) continue;
      for (const { target, expr } of node.locations) {
        if (!this.found[target] && (!expr || this.evaluate(node, expr, false).result)) {
          this.found[target] = 1;
          ++locations;
        }
      }
    }
    return locations;
  }
}
