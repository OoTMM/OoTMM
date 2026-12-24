import { expect, test } from 'vitest';
import { MM_COSMETIC_SHARED_EXPANSION, mmModelEnemyReserve, mmPatchModelReserve, options } from '@ootmm/core';

test('MM enemy placement leaves room for a model chosen after generation', () => {
  const { cosmetics } = options({ seed: 'ENEMY-MODEL' });
  expect(mmModelEnemyReserve(cosmetics)).toBe(MM_COSMETIC_SHARED_EXPANSION);
});

test('MM patch cosmetics respect the tightest scene and multiple player objects', () => {
  const mm = [{ budget: 4096, bytes: 1024 }, { budget: 2048, bytes: 2000 }];
  const verified = [{ playerSlots: 1 }, { playerSlots: 2 }];
  const plan = { version: 3, mm, mmModelReserve: 128 };
  expect(mmPatchModelReserve(plan, verified)).toBe(144);
  expect(mmPatchModelReserve({ version: 3, mm }, verified)).toBe(16);
  expect(mmPatchModelReserve({ ...plan, version: 2 }, verified)).toBe(128);
  expect(mmPatchModelReserve(plan)).toBe(128);
  expect(mmPatchModelReserve({ ...plan, mm: [] }, verified)).toBeUndefined();
  mm[1].bytes = mm[1].budget;
  expect(mmPatchModelReserve(plan, verified)).toBe(128);
});

test('spare enemy memory cannot raise the standard model allowance', () => {
  const mm = [{ budget: 0x80000, bytes: 0 }];
  const verified = [{ playerSlots: 1 }];
  expect(mmPatchModelReserve({ version: 3, mm }, verified)).toBe(MM_COSMETIC_SHARED_EXPANSION);
  expect(mmPatchModelReserve({ version: 3, mm, mmModelReserve: 0x20000 }, verified)).toBe(0x20000);
});
