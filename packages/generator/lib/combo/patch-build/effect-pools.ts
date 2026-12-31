import CRC32 from 'crc-32';
import { enemyNativeActorFact } from '@ootmm/core';
import type { Addresses } from '../addresses';
import { CONFIG } from '../config';
import { bufReadU16BE, bufReadU32BE, bufWriteU16BE } from '../util/buffer';
import type { Patchfile } from './patchfile';

const pools = [
  { id: 0x05f, crc: 0x73fea555, size: 0x2a70, stride: 52, old: 200, count: 100, loops: [0x5cc, 0x5f8, 0x92c] },
  { id: 0x282, crc: 0x3cae1c42, size: 0x2a44, stride: 52, old: 200, count: 100, loops: [0x628, 0x654, 0x988] },
  { id: 0x15f, crc: 0x36a0356e, size: 0x2af4, stride: 52, old: 200, count: 24, loops: [0x271c, 0x274c, 0x2ae0] },
  { id: 0x109, crc: 0x064df7e9, size: 0x1870, stride: 48, old: 100, count: 66, loops: [0x2684, 0x26f0, 0x29bc] },
];

export function compactMmEffectPools(rom: Uint8Array, addresses: Addresses, patch: Patchfile) {
  const clearTag = addresses.fileFromRAM(0x8094ad4c);
  const sizePatch = patch.patches[clearTag.name]?.find(edit =>
    edit.addr <= clearTag.offset && edit.addr + edit.data.length >= clearTag.offset + 4);
  if (!sizePatch || bufReadU32BE(sizePatch.data, clearTag.offset - sizePatch.addr) !== 0x2014 ||
      enemyNativeActorFact('mm', 0xa2).instance !== 0x2030)
    throw new Error('Unexpected MM En_Clear_Tag profile or memory budget');

  for (const pool of pools) {
    const table = CONFIG.mm.actorsOvlAddr + pool.id * 32;
    const start = bufReadU32BE(rom, table);
    const end = bufReadU32BE(rom, table + 4);
    const profile = bufReadU32BE(rom, table + 20) - bufReadU32BE(rom, table + 8);
    const data = rom.subarray(start, end);
    const saved = (pool.old - pool.count) * pool.stride;
    const size = pool.size - saved;
    if ((CRC32.buf(data) >>> 0) !== pool.crc || bufReadU16BE(data, profile) !== pool.id ||
        bufReadU32BE(data, profile + 12) !== pool.size ||
        enemyNativeActorFact('mm', pool.id).instance !== Math.ceil(size / 16) * 16 + 16)
      throw new Error('Unexpected MM effect pool or memory budget for actor ' + pool.id);

    const file = addresses.fileFromROM(start);
    const write = (offset: number, expected: number, value: number) => {
      if (bufReadU16BE(data, offset) !== expected)
        throw new Error('Unexpected effect pool operand in ' + file.name);
      const bytes = new Uint8Array(2);
      bufWriteU16BE(bytes, 0, value);
      patch.addPatch(file.name, file.offset + offset, bytes);
    };
    for (const offset of pool.loops)
      write(offset + 2, pool.old, pool.count);
    write(profile + 14, pool.size, size);
  }
}
