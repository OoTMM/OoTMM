import type { EquipmentGame } from './equipment-targets';
import type { Cosmetics } from './type';
import { COSMETICS } from './data';

export const DEFAULT_COSMETICS: Cosmetics = {
  ...COSMETICS.map(c => {
    return c.type === 'boolean' ? {[c.key]: c.default} : c.type === 'file' ? {[c.key]: null} : {[c.key]: 'default'} as any;
  }).reduce((a, b) => ({...a, ...b} as any), {}),
  equipmentOot: [],
  equipmentMm: [],
} as Cosmetics;

export function makeCosmetics(data: Partial<Cosmetics>) {
  const cleanData = { ...data } as Partial<Cosmetics> & { equipment?: unknown };
  delete cleanData.equipment;

  const equipmentOot = Array.isArray(cleanData.equipmentOot) ? cleanData.equipmentOot : DEFAULT_COSMETICS.equipmentOot;
  const equipmentMm = Array.isArray(cleanData.equipmentMm) ? cleanData.equipmentMm : DEFAULT_COSMETICS.equipmentMm;

  return {
    ...DEFAULT_COSMETICS,
    ...cleanData,
    equipmentOot: [...equipmentOot],
    equipmentMm: [...equipmentMm],
  };
}

type ModelKind = { game: EquipmentGame; age: 'adult' | 'child' | null };

export function classifyProcessedPlayerModel(data: Uint8Array): ModelKind | null {
  if (data.length < 0x5010 || String.fromCharCode(...data.subarray(0x5000, 0x500b)) !== 'MODLOADER64')
    return null;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const hierarchy = view.getUint32(0x500c);
  const type = data[0x500b];

  function hasLinkSkeleton(offset: number) {
    if (offset + 12 > data.length || data[offset + 4] !== 21 || !data[offset + 8] || data[offset + 8] > 21)
      return false;
    const table = view.getUint32(offset);
    if ((table >>> 24) !== 6 || (table & 0xffffff) + 21 * 4 > data.length)
      return false;
    for (let i = 0; i < 21; i++) {
      const limb = view.getUint32((table & 0xffffff) + i * 4);
      if ((limb >>> 24) !== 6 || (limb & 0xffffff) + 16 > data.length)
        return false;
    }
    return true;
  }

  if (type === 0 && (hierarchy === 0 || hierarchy === 0xffffffff || hierarchy === 0x060053a8) &&
    hasLinkSkeleton(0x53a8) && !hasLinkSkeleton(0x5380))
    return { game: 'oot', age: 'child' };
  if (type === 0x00)
    return { game: 'oot', age: 'adult' };
  if (type === 0x01)
    return { game: 'oot', age: 'child' };
  if (type === 0x04)
    return { game: 'mm', age: 'child' };
  if (type === 0x68)
    return { game: 'mm', age: 'adult' };
  if (hierarchy === 0x06005380)
    return { game: 'oot', age: 'adult' };
  if (hierarchy === 0x060053a8)
    return { game: 'oot', age: 'child' };
  if (hierarchy === 0x06005420)
    return { game: 'mm', age: null };
  return null;
}
