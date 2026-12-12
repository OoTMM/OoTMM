import { makeSettings } from '@ootmm/core';
import { expect, test } from 'vitest';
import { makeTestSeed } from '../helpers';
import { Items, makePlayerItem } from '../../src';

test.each([false, true])('places one copy of each transformation mask per game or shared pool (shared=%s)', async (shared) => {
  const seed = await makeTestSeed('TRANSFORMATION MASKS', {
    dekuMaskOot: 'flowers', goronMaskOot: true, zoraMaskOot: true, fierceDeityMaskOot: true,
    sharedMaskDeku: shared, sharedMaskGoron: shared, sharedMaskZora: shared, sharedMaskFierceDeity: shared,
  });
  const placed = [...seed.items.values()];
  for (const mask of ['DEKU', 'GORON', 'ZORA', 'FIERCE_DEITY'] as const) {
    for (const game of ['OOT', 'MM', 'SHARED'] as const) {
      const item = makePlayerItem(Items[`${game}_MASK_${mask}`], 0);
      const count = placed.filter(value => value === item).length + (seed.startingItems.get(item) ?? 0);
      expect(count, item.item.id).toBe(Number(shared === (game === 'SHARED')));
    }
  }
});

const masks = ['DEKU', 'GORON', 'ZORA', 'FIERCE_DEITY'] as const;
const games = ['OOT', 'MM', 'SHARED'] as const;
const mixedAliases = Object.fromEntries(masks.flatMap(mask => games.map(game => [`${game}_MASK_${mask}`, 1])));

test('merges imported starting-mask aliases for each enabled shared mask', async () => {
  const seed = await makeTestSeed('SHARED STARTING MASKS', {
    dekuMaskOot: 'on', fierceDeityMaskOot: true,
    sharedMaskDeku: true, sharedMaskGoron: true, sharedMaskZora: true, sharedMaskFierceDeity: true,
    startingItems: {
      OOT_MASK_DEKU: 1, MM_MASK_GORON: 1,
      SHARED_MASK_ZORA: 1, OOT_MASK_ZORA: 1,
      MM_MASK_FIERCE_DEITY: 1, OOT_MASK_FIERCE_DEITY: 1,
    },
  });
  const placed = new Set(seed.items.values());
  for (const mask of masks) {
    for (const game of games) {
      const item = makePlayerItem(Items[`${game}_MASK_${mask}`], 0);
      expect(seed.startingItems.get(item), item.item.id).toBe(game === 'SHARED' ? 1 : undefined);
      expect(placed.has(item), item.item.id).toBe(false);
    }
  }
});

test.each(['ootmm', 'oot', 'mm'] as const)('keeps only available native starting mask IDs in %s', async (gameMode) => {
  const seed = await makeTestSeed('NATIVE STARTING MASKS', makeSettings({ games: gameMode, startingItems: mixedAliases }));
  const placed = new Set(seed.items.values());
  for (const mask of masks) {
    for (const game of games) {
      const item = makePlayerItem(Items[`${game}_MASK_${mask}`], 0);
      const available = (game === 'MM' && gameMode !== 'oot') ||
        (game === 'OOT' && gameMode !== 'mm' && (mask === 'GORON' || mask === 'ZORA'));
      expect(seed.startingItems.get(item), item.item.id).toBe(available ? 1 : undefined);
      expect(placed.has(item), item.item.id).toBe(false);
    }
  }
});
