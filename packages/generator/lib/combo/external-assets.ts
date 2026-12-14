import { bufWriteU32BE } from './util/buffer';

const SECTOR = 232;
const BLOCK = SECTOR * 85;
export const PACK_HEADER_OFFSET = BLOCK * 64;
export const PACK_START = BLOCK * 65;
export const DISK_BYTES = 0x03dec800;
export const PACK_CAPACITY = DISK_BYTES - ((PACK_START + 15) & ~15);

export function writeDiskHeader(disk: Uint8Array, descriptor: Uint8Array) {
  if (disk.length !== DISK_BYTES || descriptor.length !== 16)
    throw new Error('Invalid external disk header');
  const system = new Uint8Array(SECTOR);
  bufWriteU32BE(system, 0, 0xe848d316);
  system.set([0x10, 0x16, 0, 1], 4);
  const tracks = [158, 158, 149, 149, 149, 149, 149, 114];
  for (let zone = 0; zone < 16; ++zone) {
    system[8 + zone] = (zone + 1) * 12;
    for (let i = 0; i < 12; ++i)
      system[0x20 + zone * 12 + i] = tracks[zone % 8] - 12 + i;
  }
  bufWriteU32BE(system, 0x18, 0xffffffff);
  bufWriteU32BE(system, 0x1c, 0x80000400);
  const id = new Uint8Array(SECTOR);
  id.set(new TextEncoder().encode('DEDJ'));
  id.set(descriptor.slice(12), 0x10);
  for (let i = 0; i < 85; ++i) {
    for (const lba of [0, 1, 8, 9])
      disk.set(system, lba * BLOCK + i * SECTOR);
    for (const lba of [14, 15])
      disk.set(id, lba * BLOCK + i * SECTOR);
  }
  disk.set(descriptor, PACK_HEADER_OFFSET);
}
