import { exprTrue } from '../expr';
import { MAP_CONTROLS } from './dungeon-controls';
import type { World } from './types';

export const FOREST_POES = [
  ['PRESET_FOREST_JOELLE', 'OOT_FOREST_POE_1', 'OOT_FOREST_MQ_JOELLE_CLEAR'],
  ['PRESET_FOREST_BETH', 'OOT_FOREST_POE_2', 'OOT_FOREST_MQ_BETH_CLEAR'],
  ['PRESET_FOREST_AMY', 'OOT_FOREST_POE_3', 'OOT_FOREST_MQ_AMY_CLEAR'],
] as const;

export const ROOM_PRESETS = [
  ...FOREST_POES,
  ['PRESET_SPIRIT_MIRRORS', 'OOT_SPIRIT_MIRRORS_ALIGNED', 'OOT_SPIRIT_MQ_MIRRORS'],
  ['PRESET_JABU_RED', 'OOT_RED_PARASITE', 'OOT_JABU_TENTACLE_RED'],
  ['PRESET_JABU_BLUE', 'OOT_BLUE_PARASITE', 'OOT_JABU_TENTACLE_BLUE'],
  ['PRESET_JABU_GREEN', 'OOT_GREEN_PARASITE', 'OOT_JABU_TENTACLE_GREEN'],
  ['PRESET_JABU_LIKE_LIKE', 'OOT_JABU_MQ_LIKE_LIKE_ROOM_CLEAR'],
  ['PRESET_WATER_TARGETS', 'OOT_RUTO_COLUMN_HOOKSHOTS'],
  ['PRESET_TRIAL_LIGHT', 'OOT_GANON_TRIAL_LIGHT'],
  ['PRESET_TRIAL_FOREST', 'OOT_GANON_TRIAL_FOREST'],
  ['PRESET_TRIAL_FIRE', 'OOT_GANON_TRIAL_FIRE'],
  ['PRESET_TRIAL_WATER', 'OOT_GANON_TRIAL_WATER'],
  ['PRESET_TRIAL_SHADOW', 'OOT_GANON_TRIAL_SHADOW'],
  ['PRESET_TRIAL_SPIRIT', 'OOT_GANON_TRIAL_SPIRIT'],
  ['PRESET_WOODFALL_FLOWER', 'MM_WOODFALL_TEMPLE_MAIN_FLOWER'],
  ['PRESET_WOODFALL_FROG', 'MM_FROG_2'],
  ['PRESET_GB_FROG', 'MM_FROG_4'],
  ['PRESET_GB_RED', 'MM_GB_PIPE_RED'],
  ['PRESET_GB_RED2', 'MM_GB_PIPE_RED2'],
  ['PRESET_GB_GREEN', 'MM_GB_PIPE_GREEN'],
  ['PRESET_GB_GREEN2', 'MM_GB_PIPE_GREEN2'],
  ['PRESET_ST_WATER_SWITCH', 'MM_STONE_TOWER_WATER_CHEST_SWITCH'],
  ['PRESET_ST_WATER_SUN', 'MM_STONE_TOWER_WATER_CHEST_SUN'],
  ['PRESET_ST_ENTRANCE_SWITCH', 'MM_STONE_TOWER_ENTRANCE_CHEST_SWITCH'],
  ['PRESET_ST_BRIDGE_SWITCH', 'MM_STONE_TOWER_BRIDGE_CHEST_SWITCH'],
  ['PRESET_SHRINE_DINOLFOS', 'MM_SECRET_SHRINE_DINOLFOS'],
  ['PRESET_SHRINE_WIZZROBE', 'MM_SECRET_SHRINE_WIZZROBE'],
  ['PRESET_SHRINE_WART', 'MM_SECRET_SHRINE_WART'],
  ['PRESET_SHRINE_GARO', 'MM_SECRET_SHRINE_GARO'],
  ['PRESET_JABU_RUTO', 'OOT_RUTO_AVAILABLE'],
  ['PRESET_WELL_GIBDOS_ENTRANCE', 'MM_WELL_GIBDOS_ENTRANCE'],
  ['PRESET_WELL_GIBDOS_LEFT_WATER', 'MM_WELL_GIBDOS_LEFT_WATER'],
  ['PRESET_WELL_GIBDOS_BUG_AND_BOMB', 'MM_WELL_GIBDOS_BUG_AND_BOMB'],
  ['PRESET_WELL_GIBDOS_RIGHT_WATER', 'MM_WELL_GIBDOS_RIGHT_WATER'],
  ['PRESET_WELL_GIBDOS_RIGHT_BUG', 'MM_WELL_GIBDOS_RIGHT_BUG'],
  ['PRESET_WELL_GIBDOS_MINI_BABA', 'MM_WELL_GIBDOS_MINI_BABA'],
  ['PRESET_WELL_GIBDOS_SPIKE_ROLLER', 'MM_WELL_GIBDOS_SPIKE_ROLLER'],
  ['PRESET_MOON_FIELD_DEKU', 'MM_MOON_FIELD_DEKU'],
  ['PRESET_MOON_FIELD_GORON', 'MM_MOON_FIELD_GORON'],
  ['PRESET_MOON_FIELD_LINK', 'MM_MOON_FIELD_LINK'],
  ['PRESET_MOON_TRIAL_DEKU', 'MM_MOON_TRIAL_DEKU'],
  ['PRESET_MOON_TRIAL_GORON', 'MM_MOON_TRIAL_GORON'],
  ['PRESET_MOON_TRIAL_LINK', 'MM_MOON_TRIAL_LINK'],
  ...MAP_CONTROLS,
  ['PRESET_FOREST_WELL', 'OOT_FOREST_WELL', 'OOT_FOREST_MQ_DRAIN_WELL'],
] as const;

export type RoomPreset = typeof ROOM_PRESETS[number][0];

const presetsByEvent = new Map<string, RoomPreset>(
  ROOM_PRESETS.flatMap(([preset, ...events]) => events.map(event => [event, preset] as const))
);

export function preCompleteRoomEvents(world: World, dungeons: readonly string[]) {
  const presets = new Set<RoomPreset>();
  if (!dungeons.length)
    return presets;

  const spawn = world.areas['OOT SPAWN'].events;
  for (const area of Object.values(world.areas)) {
    if (!area.dungeon || !dungeons.includes(area.dungeon))
      continue;
    delete area.events.MM_HOT_WATER_WELL_WINTER;
    delete area.events.MM_HOT_WATER_WELL_SPRING;
    delete area.events.MM_WELL_BIG_POE;

    for (const [event, rule] of Object.entries(area.events)) {
      const preset = presetsByEvent.get(event);
      if (!preset)
        continue;
      const control = world.dungeonControlRules?.[event];
      if (!control && MAP_CONTROLS.some(([key]) => key === preset))
        continue;
      presets.add(preset);
      spawn[event] = control ?? (preset === 'PRESET_JABU_RUTO' ? rule : exprTrue());
      if (preset === 'PRESET_FOREST_WELL')
        spawn.OOT_FOREST_WELL_DRY_ON_ENTRY = exprTrue();
    }
  }
  return presets;
}
