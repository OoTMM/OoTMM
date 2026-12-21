import { Monitor, options } from '@ootmm/core';
import { expect, test } from 'vitest';
import { DUNGEONS_BY_KEY, logicPassEntrances, roomHintDungeons, worldState } from '../../src';

test('the castle sign follows mixed trial rooms and skips pre-completed spheres', async () => {
  const opts = options({ seed: 'sphere-trial-mixed', settings: {
    logic: 'none', erDoors: 'ownDungeon', erDoorsMixRooms: true, ganonTrials: { type: 'all' },
  } });
  const state = await worldState(new Monitor({ onLog: () => {} }), opts);
  const { worlds: [world] } = logicPassEntrances(state);
  const hints = () => roomHintDungeons(world, opts.settings.erDoors);
  const expected = ['LIGHT', 'FOREST', 'FIRE', 'WATER', 'SHADOW', 'SPIRIT'].map(name => {
    const area = Object.values(world.areas).find(area => area.events['OOT_GANON_TRIAL_' + name])!;
    return DUNGEONS_BY_KEY.get(area.dungeon!)!.id;
  });
  expect(hints().ganonTrialMask).toBe(0x3f);
  expect(hints().ganonTrialDungeons).toEqual(expected);
  world.roomPresets = new Set(['PRESET_TRIAL_WATER', 'PRESET_TRIAL_FOREST']);
  expect(hints().ganonTrialMask).toBe(0x35);
});

test('the MQ castle sign uses the nearest entrance for enabled spheres only', async () => {
  const opts = options({ seed: 'sphere-trial-full', settings: {
    logic: 'none', erDoors: 'full', mqDungeons: { type: 'specific', values: ['Ganon'] },
    ganonTrials: { type: 'specific', values: ['Fire'] },
  } });
  opts.settings.plando.entrances.OOT_DEKU_TREE_MAIN_ROOM_DOOR_TO_BEFORE_SLINGSHOT_ROOM =
    'OOT_MQ_INSIDE_GANON_CASTLE_FIRE_TRIAL_ROOM_DOOR_TO_FIRE_TRIAL_END_ROOM';
  const state = await worldState(new Monitor({ onLog: () => {} }), opts);
  const { worlds: [world] } = logicPassEntrances(state);
  const hints = roomHintDungeons(world, opts.settings.erDoors);
  expect(hints.ganonTrialMask).toBe(0x04);
  expect(hints.ganonTrialDungeons[2]).toBe(DUNGEONS_BY_KEY.get('DT')!.id);
  world.roomPresets = new Set(['PRESET_TRIAL_FIRE']);
  expect(roomHintDungeons(world, opts.settings.erDoors).ganonTrialMask).toBe(0);
});
