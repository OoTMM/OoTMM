import type { Settings, Random } from '@ootmm/core';
import { SETTINGS } from '@ootmm/core';
import { gameId, WORLD } from '@ootmm/data';

export const WORLD_FLAGS = [
  'ganonTrials',
  'smallKeyRingOot',
  'smallKeyRingMm',
  'silverRupeePouches',
  'openDungeonsMm',
  'openDungeonsOot',
  'mmPreActivatedOwls',
  'mqDungeons',
  'jpLayouts',
  'clearStateDungeonsMm',
] as const;

export type WorldFlag = typeof WORLD_FLAGS[number];

class ResolvedWorldFlag {
  private values: Set<string>;
  constructor(
    public readonly setting: keyof Settings,
    public readonly value: 'all' | 'none' | 'specific'
  ) {
    this.values = new Set;
  }

  add(value: string) {
    this.values.add(value);
  }

  has(value: string) {
    if (this.value === 'all') {
      return true;
    }
    if (this.value === 'none') {
      return false;
    }
    return this.values.has(value);
  }
}

export type ResolvedWorldFlags = {[k in WorldFlag]: ResolvedWorldFlag};

function plandoLayouts(settings: Settings) {
  const required = new Map<string, boolean>();
  const planned = new Set(Object.keys(settings.plando.locations).filter(id => settings.plando.locations[id] != null));
  if (!planned.size || settings.games === 'mm')
    return required;

  const locations = (rooms: Record<string, Record<string, unknown>>) =>
    new Set(Object.values(rooms).flatMap(room => Object.keys(room.locations ?? {})));
  for (const dungeon of Object.keys(WORLD.mq) as (keyof typeof WORLD.mq)[]) {
    const vanilla = locations(WORLD.oot[dungeon]);
    const mq = locations(WORLD.mq[dungeon]);
    for (const name of new Set([...vanilla, ...mq])) {
      if (vanilla.has(name) === mq.has(name) || !planned.has(gameId('oot', name, ' ')))
        continue;
      if (required.has(dungeon) && required.get(dungeon) !== mq.has(name))
        throw new Error(`Plando requires both vanilla and MQ locations in ${dungeon}`);
      required.set(dungeon, mq.has(name));
    }
  }
  return required;
}

function resolveWorldFlag<T extends WorldFlag>(settings: Settings, random: Random, flag: T): ResolvedWorldFlag {
  const v = settings[flag];
  let wf: ResolvedWorldFlag;
  if (v.type === 'random-mixed' || v.type === 'random') {
    const setting = SETTINGS.find(x => x.key === flag)!;
    let values = ((setting as any).values as any[]).map(x => x.value) as string[];
    if (settings.erDoors !== 'mixedDungeons') {
      if (flag === 'smallKeyRingOot')
        values = values.filter(d => !['DT', 'DC', 'JJ', 'IC', 'Tower'].includes(d));
      if (flag === 'smallKeyRingMm')
        values = values.filter(d => !['SSH', 'OSH', 'BtW', 'ACoI', 'SS', 'IST'].includes(d));
    }
    let set: string[] = [];
    let unset: string[] = [];
    if (v.type === 'random-mixed') {
      set = v.set;
      unset = v.unset;
    }
    wf = new ResolvedWorldFlag(flag, 'specific');
    const layouts = flag === 'mqDungeons' ? plandoLayouts(settings) : undefined;
    for (const v of values) {
      if (set.includes(v)) {
        wf.add(v);
      } else if (!unset.includes(v)) {
        const rolled = !!(random.next() & 0x1000);
        if (layouts?.get(v) ?? rolled)
          wf.add(v);
      }
    }
  } else {
    wf = new ResolvedWorldFlag(flag, v.type);
    if (v.type === 'specific') {
      for (const k of v.values) {
        wf.add(k);
      }
    }
  }

  return wf;
}

export function resolveWorldFlags(settings: Settings, random: Random): ResolvedWorldFlags {
  const result = {} as ResolvedWorldFlags;
  for (const flag of WORLD_FLAGS) {
    result[flag] = resolveWorldFlag(settings, random, flag);
  }
  return result;
}
