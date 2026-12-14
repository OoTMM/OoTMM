import CRC32 from 'crc-32';
import { bufReadU32BE, bufWriteU32BE } from './util/buffer';
import { decodeRgba16 } from '#generator-platform';

const SECTOR = 232;
const BLOCK = SECTOR * 85;
export const PACK_HEADER_OFFSET = BLOCK * 64;
export const PACK_START = BLOCK * 65;
export const DISK_BYTES = 0x03dec800;
export const PACK_CAPACITY = DISK_BYTES - ((PACK_START + 15) & ~15);
const TEXTURE_BYTES = 32 * 32 * 2;

export async function externalDpadTexture(png: Uint8Array): Promise<Uint8Array> {
  if (png.length < 33 || bufReadU32BE(png, 0) !== 0x89504e47 ||
      bufReadU32BE(png, 4) !== 0x0d0a1a0a || bufReadU32BE(png, 12) !== 0x49484452 ||
      bufReadU32BE(png, 16) !== 32 || bufReadU32BE(png, 20) !== 32)
    throw new Error('The external D-Pad needs a 32×32 PNG.');
  const pixels = await decodeRgba16(png);
  if (pixels.length !== TEXTURE_BYTES)
    throw new Error('Unexpected external D-Pad texture length.');
  return pixels;
}

export function dpadDescriptor(texture: Uint8Array) {
  if (texture.length !== TEXTURE_BYTES)
    throw new Error('Invalid D-Pad texture size');
  const header = new Uint8Array(16);
  header.set(new TextEncoder().encode('OEX1DPAD'));
  bufWriteU32BE(header, 8, texture.length);
  bufWriteU32BE(header, 12, CRC32.buf(texture));
  return header;
}

export function makeExternalDisk(texture: Uint8Array) {
  const disk = new Uint8Array(DISK_BYTES);
  writeDiskHeader(disk, dpadDescriptor(texture), texture);
  return disk;
}

export function writeDiskHeader(disk: Uint8Array, descriptor: Uint8Array, texture: Uint8Array | null) {
  if (disk.length !== DISK_BYTES || descriptor.length !== 16 || (texture && texture.length !== TEXTURE_BYTES))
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
  if (texture)
    disk.set(texture, PACK_HEADER_OFFSET + descriptor.length);
}
