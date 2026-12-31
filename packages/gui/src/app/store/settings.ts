import type { Items, SeedCapacity, Settings, SettingsPatch } from '@ootmm/generator';
import type { StateCreator } from 'zustand';
import type { Store } from './';

import { makeSettings, mergeSettings } from '@ootmm/generator';
import * as API from '../api';

export interface SettingsSlice {
  settings: Settings;
  capacity: SeedCapacity | 'pending' | 'error';
  itemPool: Items;
  locations: string[];
  setSettings: (newSettings: Settings | ((s: Settings) => Settings)) => void;
  patchSettings: (patch: SettingsPatch) => void;
}

export const createSettingsSlice: StateCreator<Store, [], [], SettingsSlice> = (set, get) => ({
  settings: API.initialSettings(),
  capacity: 'pending',
  itemPool: {} as Items,
  locations: [] as string[],
  setSettings: (newSettings) => {
    if (typeof newSettings === 'function') {
      newSettings = newSettings(get().settings);
    }
    set({ settings: makeSettings(newSettings) });
  },
  patchSettings: (patch) => {
    set({ settings: mergeSettings(get().settings, patch) });
  }
});
