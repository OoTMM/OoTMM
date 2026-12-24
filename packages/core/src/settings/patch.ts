import type { PartialDeep } from 'type-fest';
import type { Entrance } from '@ootmm/data';

import type { TrickKey } from './tricks';
import type { Settings } from './type';
import type { PlandoSongEvent, SongEventLocationOot, SongEventLocationMm } from '../song-events';

type SettingsArrayAdd<T> = { add: T[] };
type SettingsArrayRemove<T> = { remove: T[] };
type SettingsArraySet<T> = { set: T[] };
type SettingsArrayPatch<T> = SettingsArrayAdd<T> | SettingsArrayRemove<T> | SettingsArraySet<T>;

export type SettingsPatch = PartialDeep<Omit<Settings, 'junkLocations' | 'enemyShuffleExcluded' | 'tricks' | 'plando' | 'hints'>> & {
  junkLocations?: SettingsArrayPatch<string>;
  enemyShuffleExcluded?: SettingsArrayPatch<string>;
  tricks?: SettingsArrayPatch<TrickKey>;
  plando?: {
    enemyTargets?: null | Partial<Record<'oot' | 'mm', string | null>>;
    enemies?: null | Record<string, string | null>;
    locations?: null | {[k: string]: string | null};
    entrances?: null | Record<Entrance, Entrance | null>;
    songEvents?: {
      oot?: null | Partial<Record<SongEventLocationOot, PlandoSongEvent | null>>;
      mm?: null | Partial<Record<SongEventLocationMm, PlandoSongEvent | null>>;
    };
  };
  hints?: SettingsArrayPatch<Settings['hints'][number]>;
};

export function patchArray<T>(arr: T[], patch: SettingsArrayPatch<T>): T[] {
  if ('add' in patch) {
    return [...arr, ...patch.add];
  } else if ('remove' in patch) {
    return arr.filter(x => !patch.remove.includes(x));
  } else if ('set' in patch) {
    return patch.set;
  } else {
    throw new Error('Invalid patch');
  }
}
