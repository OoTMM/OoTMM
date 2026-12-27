import type { AreaData, Expr, ExprState } from '../expr';
import type { Location } from '../types';
import type { Age } from '../age';
import type { Item } from '../items';
import { CONSTRAINT_FLAGS, MM_TIME_SLICES, OOT_TIME } from '../expr';
import { AGE_CHILD } from '../age';

export type TraceStep = {
  area: string;
  from?: string;
  age: 'Child' | 'Adult';
  location?: string;
  event?: string;
  parents: number[];
  macros: string[];
  items: { id: string; count: number; kind: string; sources?: Location[] }[];
  conditions: string[];
};

function explain(rule: Expr, state: ExprState, step: TraceStep, events: Map<string, number>) {
  function visit(e: Expr) {
    if (e.notes) step.macros.push(...e.notes);
    switch (e.type) {
    case 'and':
      for (const term of e.exprs) visit(term);
      break;
    case 'or': {
      const restricted: Expr[] = [];
      for (const term of e.exprs) {
        const pass = term.eval(state, { items: [], events: [] });
        if (!pass.result) continue;
        if (!pass.restrictions) return visit(term);
        restricted.push(term);
      }
      if (restricted.length > 1) step.conditions.push('Combined alternatives');
      for (const term of restricted) visit(term);
      break;
    }
    case 'enemy':
      step.conditions.push(e.name + ' → ' + e.target);
      visit(e.expr);
      break;
    case 'item': case 'license': case 'renewable':
      step.items.push({ id: e.item.id, count: e.type === 'item' ? e.count : 1, kind: e.type });
      break;
    case 'special': case 'masks': {
      const itemUses = new Set<Item>();
      e.eval({ ...state, itemUses }, { items: [], events: [] });
      for (const item of itemUses) {
        const count = state.items.get(item);
        if (count) step.items.push({ id: item.id, count, kind: 'counted inventory' });
      }
      step.conditions.push(e.type === 'masks' ? e.count + ' masks' : e.specialId + ' ≥ ' +
        state.settings.specialConds[e.specialId as keyof typeof state.settings.specialConds].count);
      break;
    }
    case 'event': {
      const index = events.get(e.event);
      if (index !== undefined) step.parents.push(index);
      step.conditions.push(e.event);
      break;
    }
    case 'time-oot':
      step.conditions.push(Object.entries(OOT_TIME).filter(([, flag]) => e.flag & flag).map(([name]) => name).join(' / '));
      break;
    case 'time-mm': {
      const times = MM_TIME_SLICES.filter((_, i) => i < 32
        ? e.value & state.areaData.mmTime & (1 << i) : e.value2 & state.areaData.mmTime2 & (1 << (i - 32)));
      step.conditions.push('Allowed times · ' + times.join(', '));
      break;
    }
    case 'price': step.conditions.push(state.world.prices[e.slot] + ' rupees ≤ ' + e.max); break;
    case 'flag-on': case 'flag-off':
      step.conditions.push((e.type === 'flag-off' ? 'Off · ' : 'On · ') + CONSTRAINT_FLAGS[e.flag]); break;
    case 'song-event-oot': case 'song-event-mm':
      step.conditions.push(e.type + ' ' + e.songId + ' = ' + e.cmp); break;
    }
  }
  visit(rule);
}

export class PlaythroughTrace {
  readonly steps: TraceStep[] = [];
  private visits = new WeakMap<AreaData, number>();
  private events = new Map<string, number>();
  readonly keys = new Map<number, Item>();
  private sources = new Map<string, Location[]>();

  collect(item: Item, location: Location, renewable: boolean, license: boolean) {
    for (const kind of ['item', ...(renewable ? ['renewable'] : []), ...(license ? ['license'] : [])]) {
      const key = kind + item.id;
      const prior = this.sources.get(key) ?? [];
      this.sources.set(key, [...prior, location]);
    }
  }

  private record(step: TraceStep) {
    for (const item of step.items) {
      const kind = item.kind === 'license' || item.kind === 'renewable' ? item.kind : 'item';
      item.sources = this.sources.get(kind + item.id);
    }
    this.steps.push(step);
  }

  step(area: string, age: Age, source: AreaData | undefined, from?: string): TraceStep {
    const parent = source && this.visits.get(source);
    return { area, from, age: age === AGE_CHILD ? 'Child' : 'Adult', parents: parent === undefined ? [] : [parent],
      macros: [], items: [], conditions: [] };
  }

  rule(step: TraceStep, expr: Expr, state: ExprState) {
    explain(expr, state, step, this.events);
  }

  visit(step: TraceStep, data: AreaData, previous?: AreaData) {
    const prior = previous && this.visits.get(previous);
    if (prior !== undefined) {
      step.parents.push(prior);
      step.conditions.push('Merged with earlier area state');
    }
    this.visits.set(data, this.steps.length);
    this.record(step);
  }

  check(step: TraceStep) {
    if (step.event) {
      if (this.events.has(step.event)) return;
      this.events.set(step.event, this.steps.length);
    }
    this.record(step);
  }
}
