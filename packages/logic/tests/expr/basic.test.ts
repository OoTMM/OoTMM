import { describe, it, expect } from 'vitest';
import { DEFAULT_SETTINGS, enemyDefinition, enemySpawnTargetAllowed, enemyWeight, exportSettings, importForeignEnemyCombat, importSettings, makeSettings } from '@ootmm/core';
import { MACROS, SCENES } from '@ootmm/data';
import { exprTrue, exprFalse, exprEvent, exprAge, AGE_CHILD, AGE_ADULT } from '../../src';
import { makeDeps, makeState } from './helpers';

describe('true / false', () => {
  it('exprTrue evaluates to true', () => {
    const deps = makeDeps();
    expect(exprTrue().eval(makeState(), deps)).toEqual({ result: true });
    expect(deps.items).toHaveLength(0);
    expect(deps.events).toHaveLength(0);
  });

  it('exprFalse evaluates to false', () => {
    expect(exprFalse().eval(makeState(), makeDeps())).toEqual({ result: false });
  });
});

describe('event', () => {
  it('returns true when event is present', () => {
    const state = makeState({ events: new Set(['MY_EVENT']) });
    const deps = makeDeps();
    expect(exprEvent('MY_EVENT').eval(state, deps)).toEqual({ result: true });
    expect(deps.events).toHaveLength(0);
  });

  it('returns false and tracks dependency when event is missing', () => {
    const deps = makeDeps();
    expect(exprEvent('MY_EVENT').eval(makeState(), deps)).toEqual({ result: false });
    expect(deps.events).toContain('MY_EVENT');
  });
});

/* ── Age ─────────────────────────────────────────────────────────────────── */

describe('age', () => {
  it('returns true for matching age', () => {
    expect(exprAge(AGE_CHILD).eval(makeState({ age: AGE_CHILD }), makeDeps())).toEqual({ result: true });
    expect(exprAge(AGE_ADULT).eval(makeState({ age: AGE_ADULT }), makeDeps())).toEqual({ result: true });
  });

  it('returns false for non-matching age', () => {
    expect(exprAge(AGE_ADULT).eval(makeState({ age: AGE_CHILD }), makeDeps())).toEqual({ result: false });
    expect(exprAge(AGE_CHILD).eval(makeState({ age: AGE_ADULT }), makeDeps())).toEqual({ result: false });
  });
});

describe('enemy logic across worlds', () => {
  it('keeps ice blocks off the Zora Cape waterfall heart piece in both setups', () => {
    const settings = makeSettings({ enemyShuffleMm: true, crossGameEnemies: true });
    const scene = SCENES.MM_ZORA_CAPE;
    const { key, actorId, habitat } = enemyDefinition('mm-like-like');
    for (const [setup, heartSlot, otherSlot] of [[0, 18, 16], [1, 19, 17]]) {
      const allowed = (slot: number, target: string) => enemySpawnTargetAllowed(
        { game: 'mm', scene, room: 0, setup, slot },
        { key, actorId, habitat, params: 2, encounterId: `mm/normal/${scene}/0/${setup}/${slot}` },
        enemyDefinition(target), settings);
      for (const enemy of ['redead', 'wallmaster']) {
        expect(allowed(heartSlot, `mm-${enemy}`)).toBe(enemy === 'wallmaster');
        for (const ice of ['frozen', 'red-ice']) {
          const target = `mm-${ice}-${enemy}-native-target`;
          expect(allowed(heartSlot, target)).toBe(false);
          expect(allowed(otherSlot, target)).toBe(true);
        }
      }
    }
  });

  it('excludes both fighters from the upright and inverted Stone Tower Eyegore bridges', () => {
    const settings = makeSettings({ enemyShuffleMm: true, crossGameEnemies: true });
    const { key, actorId, habitat } = enemyDefinition('mm-eyegore-scripted');
    const source = { key, actorId, habitat, encounterId: `mm/named/${key}` };
    for (const [scene, slot] of [[SCENES.MM_TEMPLE_STONE_TOWER, 2], [SCENES.MM_TEMPLE_STONE_TOWER_INVERTED, 3]]) {
      const location = { game: 'mm' as const, scene, room: 1, setup: 0, slot };
      const allowed = (target: string) => enemySpawnTargetAllowed(location, source, enemyDefinition(target), settings);
      expect(allowed('oot-gerudo-fighter-native-target')).toBe(false);
      expect(allowed('mm-pirate-fighter-native-target')).toBe(false);
      expect(allowed('mm-iron-knuckle')).toBe(true);
    }
  });

  it('keeps infinite engagement range opt-in for either shuffle mode in both games', () => {
    expect(DEFAULT_SETTINGS.enemyShuffleInfiniteRange).toBe(false);
    for (const mode of ['enemyShuffleOot', 'enemyShuffleMm', 'enemyShuffleOotMinibossOnly', 'enemyShuffleMmMinibossOnly']) {
      const settings = makeSettings({ [mode]: true, enemyShuffleInfiniteRange: true });
      expect(importSettings(exportSettings(settings)).enemyShuffleInfiniteRange).toBe(true);
    }
  });

  it('keeps weights specific to the host game and current settings', () => {
    const target = enemyDefinition('oot-dinolfos');
    const settings = { ...DEFAULT_SETTINGS, enemyShuffleWeights: { 'oot:oot-dinolfos': 7, 'mm:oot-dinolfos': 0 } };
    expect(enemyWeight(settings, 'oot', target)).toBe(7);
    expect(enemyWeight(settings, 'mm', target)).toBe(0);
    const other = { ...settings, enemyShuffleWeights: { 'oot:oot-dinolfos': 2 } };
    expect(enemyWeight(other, 'oot', target)).toBe(2);
    expect(enemyWeight(settings, 'oot', target)).toBe(7);
  });

  it('reuses completed combat rules only within one output, retaining parameterized dependencies', () => {
    const native = { ...MACROS.common, ...MACROS.oot };
    const output: Record<string, string> = {};
    const load = (out: Record<string, string>) => importForeignEnemyCombat(out, native, 'mm', 'oot', 'can_kill_wallmasters');
    expect(load(output)).toBe('mm_can_kill_wallmasters');
    const first = Object.entries(output);
    expect(output['mm_soul_enemy(x)']).toBeDefined();
    expect(load(output)).toBe('mm_can_kill_wallmasters');
    expect(importForeignEnemyCombat(output, native, 'mm', 'oot', 'soul_enemy')).toBe('mm_soul_enemy');
    expect(Object.entries(output)).toEqual(first);
    const second = Object.create(output);
    load(second);
    expect(Object.entries(second)).toEqual(first);
    expect(() => importForeignEnemyCombat(output, native, 'mm', 'mm', 'can_kill_wallmasters')).toThrow(/different games/);
    expect(() => importForeignEnemyCombat(output, native, 'mm', 'oot', 'missing_rule')).toThrow(/Unreviewed/);
    expect(Object.entries(output)).toEqual(first);
  });
});
