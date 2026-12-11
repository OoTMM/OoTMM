import { test, expect } from 'vitest';
import { Monitor, options } from '@ootmm/core';

import { exprHas, Items, makePlayerItem, worldState } from '../../src';
import { makeTestSeed } from '../helpers';

test("Can make a seed - Shared Items", async () => {
  const res = await makeTestSeed("SHARED-ITEMS", {
    sticksNutsUpgradesMm: true,
    sharedBows: true,
    sharedBombBags: true,
    sharedMagic: true,
    sharedMagicArrowFire: true,
    sharedMagicArrowIce: true,
    sharedMagicArrowLight: true,
    sharedSongEpona: true,
    sharedSongStorms: true,
    sharedSongTime: true,
    sharedSongSun: true,
    sharedNutsSticks: true,
    sharedHookshot: true,
    sharedLens: true,
    sharedOcarina: true,
    sharedMaskGoron: true,
    sharedMaskZora: true,
    sharedMaskBunny: true,
    sharedMaskTruth: true,
    sharedMaskKeaton: true,
    sharedWallets: true,
    sharedHealth: true,
  });
  expect(res).toBeDefined();
});

test.each([false, true])('dungeon soul checks use the item in the pool (shared=%s)', async (sharedSoulsEnemy) => {
  const opts = options({ seed: 'DUNGEON-SOULS', settings: { soulsEnemyOot: true, soulsEnemyMm: true, sharedSoulsEnemy } });
  const { worlds: [world], allItems } = await worldState(new Monitor({ onLog: () => {} }), opts);

  const wizzrobe = sharedSoulsEnemy ? Items.SHARED_SOUL_ENEMY_WIZZROBE : Items.MM_SOUL_ENEMY_WIZZROBE;
  const fireArrow = 'MM Snowhead Temple Fire Arrow';
  expect(world.areas['MM Snowhead Temple Lower Wizzrobe Room'].locations[fireArrow]).toBe(exprHas(wizzrobe, 1));
  expect(world.exprParsers.mm.parse('soul_enemy(MM_SOUL_ENEMY_WIZZROBE)')).toBe(exprHas(wizzrobe, 1));
  expect(allItems.get(makePlayerItem(wizzrobe, 0))).toBe(1);

  const stalfos = sharedSoulsEnemy ? Items.SHARED_SOUL_ENEMY_STALFOS : Items.OOT_SOUL_ENEMY_STALFOS;
  expect(world.exprParsers.oot.parse('soul_enemy(SOUL_ENEMY_STALFOS)')).toBe(exprHas(stalfos, 1));
  expect(world.exprParsers.mm.parse('soul_enemy(SOUL_ENEMY_DEEP_PYTHON)')).toBe(exprHas(Items.MM_SOUL_ENEMY_DEEP_PYTHON, 1));
});
