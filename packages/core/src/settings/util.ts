import type { PartialDeep } from 'type-fest';
import type { Settings, SettingsBase } from './type';
import type { SettingsPatch } from './patch';
import type { SongEventSongs } from '../song-events';

import { cloneDeep, isEqual } from 'lodash-es';
import { SETTINGS } from './data';
import { isEnemyPlandoEntry, normalizeEnemyShuffleWeights } from '../enemies';
import { MM_AGE_REQ_ITEMS } from '../mm-age-requirements';
import { DEFAULT_TRICKS, TRICKS } from './tricks';
import { DEFAULT_SPECIAL_COND, DEFAULT_SPECIAL_CONDS, SPECIAL_CONDS, SPECIAL_CONDS_FIELDS } from './special-conds';
import { patchArray } from './patch';
import { SETTINGS_DEFAULT_HINTS } from './hints';
import { SONG_EVENT_LOCATIONS_OOT, SONG_EVENT_LOCATIONS_MM, type PlandoSongEvent, SONG_EVENT_SONG_IDS } from '../song-events';

const DEFAULT_BASE_SETTINGS = Object.fromEntries(SETTINGS.map(s =>
  [s.key, s.type === 'set' ? { type: s.default } : s.default])) as SettingsBase;

export const DEFAULT_SETTINGS: Settings = {
  ...DEFAULT_BASE_SETTINGS,
  startingItems: {},
  junkLocations: [] as string[],
  enemyShuffleExcluded: [],
  enemyShuffleWeights: {},
  tricks: [ ...DEFAULT_TRICKS ],
  specialConds: { ...DEFAULT_SPECIAL_CONDS },
  plando: { locations: {}, entrances: {} as Settings['plando']['entrances'], songEvents: { oot: {}, mm: {} } },
  hints: [ ...SETTINGS_DEFAULT_HINTS ],
};

const sortUnique = <T>(arr: T[]): T[] => {
  return [ ...new Set(arr.sort()) ];
};

function validateSettingsStep(settings: Settings): Settings {
  const s = cloneDeep(settings);

  /* Validate tricks */
  s.tricks = sortUnique(s.tricks.filter(t => TRICKS.hasOwnProperty(t)));

  /* Validate junk locations */
  s.junkLocations = sortUnique(s.junkLocations);
  s.enemyShuffleWeights = sortCopyObject(normalizeEnemyShuffleWeights(Object.fromEntries(Object.entries(s.enemyShuffleWeights ?? {}).filter(
    ([key, value]) => /^(oot|mm):[a-z0-9_-]+$/.test(key) &&
      typeof value === 'number' && Number.isFinite(value) && value >= 0 && value <= 1000,
  ))));
  s.enemyShuffleExcluded = sortUnique((s.enemyShuffleExcluded ?? []).filter(key => typeof key === 'string'));

  /* Validate starting items */
  const newStartingItems: Settings['startingItems'] = {};
  for (const key in s.startingItems) {
    const value = s.startingItems[key];
    if (value > 0) {
      newStartingItems[key] = value;
    }
  }
  s.startingItems = newStartingItems;

  /* Filter special conds */
  for (const key in SPECIAL_CONDS) {
    const cond = SPECIAL_CONDS[key];
    for (const field of Object.keys(SPECIAL_CONDS_FIELDS)) {
      const f = SPECIAL_CONDS_FIELDS[field as keyof typeof SPECIAL_CONDS_FIELDS];
      const fcond = (f as  any).cond;
      if (fcond && !fcond(s)) {
        (s.specialConds as any)[key][field] = false;
      }
    }
    if (!cond.cond) break;
    if (!cond.cond(s)) {
      s.specialConds[key] = { ...DEFAULT_SPECIAL_COND };
    }
  }

  /* Hardcoded game checks */
  if (s.goal === 'both') {
    if (s.games === 'oot') s.goal = 'ganon';
    if (s.games === 'mm') s.goal = 'majora';
  }

  if (s.plando.enemies) {
    const entries = Object.entries(s.plando.enemies).filter(([id, key]) => isEnemyPlandoEntry(id, key));
    if (entries.length)
      s.plando.enemies = sortCopyObject(Object.fromEntries(entries));
    else
      delete s.plando.enemies;
  }
  s.plando.songEvents = {
    oot: sortCopySongEvents(s.plando.songEvents.oot, SONG_EVENT_LOCATIONS_OOT),
    mm: sortCopySongEvents(s.plando.songEvents.mm, SONG_EVENT_LOCATIONS_MM),
  };

  /* Specific validation */
  for (const data of SETTINGS) {
    const key = data.key;
    const cond = (data as any).cond;
    const min = (data as any).min;
    const max = (data as any).max;
    const defaultV = data.default;

    if (cond && !cond(s)) {
      if (data.type === 'set') {
        (s as any)[key] = { type: defaultV };
      } else {
        (s as any)[key] = defaultV;
      }
    }

    if (data.type === 'enum') {
      const curV = (s as any)[key];
      const enumD = (data as any).values.find((x: any) => x.value === curV);
      if (enumD) {
        if (enumD.cond && !enumD.cond(s)) {
          (s as any)[key] = defaultV;
        }
      }
    }

    if (min !== undefined) {
      const v = typeof min === 'function' ? min(s) : min;
      if ((s as any)[key] < v) {
        (s as any)[key] = v;
      }
    }
    if (max !== undefined) {
      const v = typeof max === 'function' ? max(s) : max;
      if ((s as any)[key] > v) {
        (s as any)[key] = v;
      }
    }
  }

  return s;
}

export function validateSettings(settings: Settings) {
  for (;;) {
    const s = validateSettingsStep(settings);
    if (isEqual(s, settings)) {
      return s;
    }
    settings = s;
  }
}

function applyBaseSettings(dest: SettingsBase, src: PartialDeep<SettingsBase>) {
  const damageLink: unknown = src.damageLink;
  if (damageLink === 'off' || damageLink === 'damage' || damageLink === 'knockback') {
    dest.damageLink = damageLink !== 'off';
    dest.knockbackLink = damageLink === 'knockback';
  }

  for (const setting of SETTINGS) {
    const { key } = setting;
    if (src.hasOwnProperty(key)) {
      let newValue = src[setting.key];
      if (key === 'erDoors' && newValue === 'ownDungeon' && 'erDoorsMixRooms' in src && src.erDoorsMixRooms === true)
        newValue = 'mixedDungeons';
      if (key === 'erDoorsOverworld' && typeof newValue === 'boolean')
        newValue = newValue ? (src.erDoors === 'ownDungeon' ? 'separate' : 'mixed') : 'none';
      if (key === 'gloomHeartsOnDeath' && typeof newValue === 'boolean')
        newValue = newValue ? 'on' : 'off';
      switch (setting.type) {
      case 'enum':
        if (setting.values.some(v => v.value === newValue)) {
          (dest as any)[key] = newValue;
        }
        break;
      case 'set':
        if (newValue instanceof Object && (['all', 'none', 'random', 'specific', 'random-mixed'].includes(newValue.type!))) {
          (dest as any)[key] = { ...newValue };
          if (newValue.type === 'specific') {
            (dest[key] as any).values = Array.from(new Set(Array.from(newValue.values || []).filter(x => setting.values.some(v => v.value === x))));
          } else if (newValue.type === 'random-mixed') {
            const set = Array.from(new Set(Array.from(newValue.set || []).filter(x => setting.values.some(v => v.value === x))));
            const unset = Array.from(new Set(Array.from(newValue.unset || []).filter(x => setting.values.some(v => v.value === x) && !set.includes(x))));
            (dest[key] as any).set = set;
            (dest[key] as any).unset = unset;
          }
        }
        break;
      case 'boolean':
        if (typeof newValue === 'boolean') {
          (dest as any)[key] = newValue;
        }
        break;
      case 'number':
        if (typeof newValue === 'number') {
          (dest as any)[key] = newValue;
        }
        break;
      }
    }
  }
}

function sortCopyArray<T>(arr: T[]): T[] {
  return [ ...arr ].sort();
}

function sortCopyObject<T extends {[k: string]: any}>(obj: T): T {
  const result = {} as {[k: string]: any};
  for (const key of Object.keys(obj).sort()) {
    const data = obj[key];
    result[key] = data;
  }
  return result as T;
}

function sortCopySongEvents<T extends readonly string[]>(
  obj: Partial<Record<T[number], Partial<PlandoSongEvent>>> | undefined,
  validEvents: T,
): Partial<Record<T[number], PlandoSongEvent>> {
  const result: Partial<Record<T[number], PlandoSongEvent>> = {};

  if (!obj || typeof obj !== 'object') {
    return result;
  }

  const valid = new Set<string>(validEvents);

  for (const event of Object.keys(obj).sort()) {
    if (!valid.has(event)) {
      continue;
    }

    const key = event as T[number];
    const data = obj[key];

    if (!data || typeof data !== 'object') {
      continue;
    }

    const { song, group } = data;

    if (typeof song !== 'string') continue;

    if (song === 'random') {
      const resultData: PlandoSongEvent = { song };
      if (typeof group === 'string' && group.length > 0) {
        resultData.group = group;
      }
      result[key] = resultData;
      continue;
    }
    if (!SONG_EVENT_SONG_IDS.hasOwnProperty(song)) continue;

    const resultData: PlandoSongEvent = { song };

    if (typeof group === 'string' && group.length > 0) {
      resultData.group = group;
    }

    result[key] = resultData;
  }

  return result;
}

export function makeSettings(arg: PartialDeep<Settings>): Settings {
  /* Clone the base setting to avoid mutating it */
  const result = cloneDeep(DEFAULT_SETTINGS);

  /* Apply the base settings */
  applyBaseSettings(result, arg);

  /* Apply the starting items */
  if (arg.startingItems !== undefined && typeof arg.startingItems === 'object') {
    result.startingItems = sortCopyObject(arg.startingItems) as Settings['startingItems'];
  }

  /* Apply the junkLocations */
  if (arg.junkLocations !== undefined && Array.isArray(arg.junkLocations)) {
    result.junkLocations = sortCopyArray(arg.junkLocations);
  }

  if (arg.enemyShuffleWeights) {
    result.enemyShuffleWeights = { ...arg.enemyShuffleWeights } as Settings['enemyShuffleWeights'];
  }

  if (Array.isArray(arg.enemyShuffleExcluded)) {
    result.enemyShuffleExcluded = sortCopyArray(arg.enemyShuffleExcluded);
  }

  /* Apply the tricks */
  if (arg.tricks !== undefined && Array.isArray(arg.tricks)) {
    result.tricks = sortCopyArray(arg.tricks);
  }

  /* Apply special conds */
  if (arg.specialConds !== undefined) {
    for (const k in arg.specialConds) {
      const cond = arg.specialConds[k];
      if (cond !== undefined) {
        result.specialConds[k] = { ...DEFAULT_SPECIAL_CONDS[k], ...cond };
      }
    }
  }

  /* Apply plando */
  if (arg.plando !== undefined) {
    if (arg.plando.enemies)
      result.plando.enemies = { ...arg.plando.enemies } as Record<string, string>;
    if (arg.plando.enemyTargets !== undefined)
      result.plando.enemyTargets = { ...arg.plando.enemyTargets };
    if (arg.plando.locations !== undefined) {
      result.plando.locations = sortCopyObject({ ...arg.plando.locations }) as Settings['plando']['locations'];
    }

    if (arg.plando.entrances !== undefined) {
      result.plando.entrances = sortCopyObject({ ...arg.plando.entrances }) as Settings['plando']['entrances'];
    }

    if (arg.plando.songEvents !== undefined) {
      result.plando.songEvents = {
        oot: sortCopySongEvents(arg.plando.songEvents.oot, SONG_EVENT_LOCATIONS_OOT),
        mm: sortCopySongEvents(arg.plando.songEvents.mm, SONG_EVENT_LOCATIONS_MM),
      } as Settings['plando']['songEvents'];
    }
  }

  if (arg.hints !== undefined) {
    result.hints = [ ...arg.hints ];
  }

  return validateSettings(result);
}

function applyKeyValue<K extends string, V>(data: Record<K, V>, patch: undefined | null | Record<K, V | null>): Record<K, V> {
  if (patch === undefined)
    return data;
  if (patch === null)
    return {} as Record<K, V>;
  const result = { ...data };
  for (const key in patch) {
    const value = patch[key];
    if (value === null) {
      delete result[key];
    } else {
      result[key] = value;
    }
  }
  return result;
}

function applyPartialKeyValue<K extends string, V>(data: Partial<Record<K, V>>, patch: undefined | null | Partial<Record<K, V | null>>): Partial<Record<K, V>> {
  if (patch === undefined) {
    return data;
  }
  if (patch === null) {
    return {};
  }
  const result = { ...data };
  for (const key in patch) {
    const value = patch[key];
    if (value === null) {
      delete result[key];
    } else if (value !== undefined) {
      result[key] = value;
    }
  }
  return result;
}

export function mergeSettings(settings: Settings, patch: SettingsPatch): Settings {
  const s = cloneDeep(settings);

  /* Apply the base settings */
  applyBaseSettings(s, patch);

  /* Apply the starting items */
  if (patch.startingItems !== undefined)
    s.startingItems = { ...s.startingItems, ...patch.startingItems } as Settings['startingItems'];

  /* Apply junk locations */
  if (patch.junkLocations !== undefined)
    s.junkLocations = patchArray(s.junkLocations, patch.junkLocations);

  if (patch.enemyShuffleWeights !== undefined) {
    s.enemyShuffleWeights = { ...patch.enemyShuffleWeights } as Settings['enemyShuffleWeights'];
  }

  if (patch.enemyShuffleExcluded !== undefined)
    s.enemyShuffleExcluded = patchArray(s.enemyShuffleExcluded, patch.enemyShuffleExcluded);

  /* Apply tricks */
  if (patch.tricks !== undefined)
    s.tricks = patchArray(s.tricks, patch.tricks);

  /* Apply special conds */
  if (patch.specialConds !== undefined) {
    for (const key in patch.specialConds) {
      const cond = patch.specialConds[key];
      if (cond !== undefined) {
        s.specialConds[key] = { ...s.specialConds[key], ...cond };
      }
    }
  }

  /* Apply plando */
  if (patch.plando !== undefined) {
    if (patch.plando.enemies !== undefined)
      s.plando.enemies = applyKeyValue(s.plando.enemies ?? {}, patch.plando.enemies);
    if (patch.plando.enemyTargets !== undefined)
      s.plando.enemyTargets = patch.plando.enemyTargets === null ? {} : applyPartialKeyValue(s.plando.enemyTargets ?? {}, patch.plando.enemyTargets);
    s.plando.locations = applyKeyValue(s.plando.locations, patch.plando.locations);
    s.plando.entrances = applyKeyValue(s.plando.entrances, patch.plando.entrances);

    if (patch.plando.songEvents !== undefined) {
      s.plando.songEvents.oot = applyPartialKeyValue(s.plando.songEvents.oot, patch.plando.songEvents.oot);
      s.plando.songEvents.mm = applyPartialKeyValue(s.plando.songEvents.mm, patch.plando.songEvents.mm);
    }
  }

  /* Apply hints */
  if (patch.hints !== undefined) {
    s.hints = patchArray(s.hints, patch.hints);
  }

  return validateSettings(s);
}
