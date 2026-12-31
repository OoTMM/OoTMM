export type { Settings, SettingsPatch, SettingHint, SettingHintType, TrickKey, Cosmetics, OptionRandomSettings, OptionsInput, Options } from '@ootmm/core';
export type { ItemsCount } from '@ootmm/logic';

export type { Presets } from './presets';
export type { GeneratorOutput, GeneratorParams } from './generator';
export type { Items } from './item-pool';

export { COLORS, makeRandomSettings, COSMETICS, makeCosmetics, SETTINGS_DEFAULT_HINTS, HINT_TYPES, SETTINGS, TRICKS, SPECIAL_CONDS, SPECIAL_CONDS_FIELDS, makeSettings, mergeSettings, exportSettings, importSettings, DEFAULT_SETTINGS, SUBCATEGORIES } from '@ootmm/core';

export { PRESETS } from './presets';
export { locationList } from './location-list';
export { generate } from './generator';
export { readEquipmentKeep } from './decompress';
export { itemPool, seedCapacity, type SeedCapacity } from './item-pool';
export { itemName } from './names';
export { inspectEquipmentInput, stripEquipmentConfig, type EquipmentFileConfig, type EquipmentSourceItem } from './cosmetics/equipment-input';
