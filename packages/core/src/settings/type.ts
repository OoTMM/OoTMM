import type { Entrance } from '@ootmm/data';
import type { SettingHint } from './hints';
import type { SpecialConds } from './special-conds';
import type { TrickKey } from './tricks';
import type { PlandoSongEvents } from '../song-events';
import { SETTINGS } from './data';

type SettingDataEnumValue = {
  readonly value: string;
  readonly name: string;
  readonly description?: string;
  readonly cond?: (settings: any) => boolean;
};

type SettingDataCommon = {
  readonly key: string;
  readonly name: string;
  readonly category: string;
  readonly description?: string;
  readonly cond?: (settings: any) => boolean;
};

type SettingDataEnum = SettingDataCommon & {
  readonly type: 'enum';
  readonly values: ReadonlyArray<SettingDataEnumValue>;
  readonly default: string | ((x: any) => string);
};

type SettingDataSet = SettingDataCommon & {
  readonly type: 'set';
  readonly values: ReadonlyArray<SettingDataEnumValue>;
  readonly default: 'none' | 'all';
};

type SettingDataBoolean = SettingDataCommon & {
  readonly type: 'boolean';
  readonly default: boolean;
};

type SettingDataNumber = SettingDataCommon & {
  readonly type: 'number';
  readonly default: number;
  readonly min?: number | ((s: any) => number);
  readonly max?: number | ((s: any) => number);
};

type InputToShape<T> = T extends SettingDataEnum ? { [K in T['key']]: T['values'][number]['value'] }
  : T extends SettingDataSet ? { [K in T['key']]:
    { type: 'all' | 'none' | 'random' }
    | { type: 'specific', values: T['values'][number]['value'][] }
    | { type: 'random-mixed', set: T['values'][number]['value'][], unset: T['values'][number]['value'][] }
  }
  : T extends SettingDataBoolean ? { [K in T['key']]: boolean }
  : T extends SettingDataNumber ? { [K in T['key']]: number }
  : never;

type SettingDataEntry = typeof SETTINGS[number];

type SettingShapes = InputToShape<SettingDataEntry>;

type UnionToIntersection<U> =
  (U extends any ? (k: U)=>void : never) extends ((k: infer I)=>void) ? I : never

export type SettingsBase = UnionToIntersection<SettingShapes>;

type SettingsPlando = {
  enemyTargets?: Partial<Record<'oot' | 'mm', string>>;
  enemies?: Record<string, string>;
  locations: {[k: string]: string | null};
  entrances: Record<Entrance, Entrance>;
  songEvents: PlandoSongEvents;
};
export type Settings = SettingsBase & {
  startingItems: {[k: string]: number};
  junkLocations: string[];
  enemyShuffleExcluded: string[];
  enemyShuffleWeights: Record<string, number>;
  tricks: TrickKey[];
  specialConds: SpecialConds;
  plando: SettingsPlando;
  hints: SettingHint[];
};
