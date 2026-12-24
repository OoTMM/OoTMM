import { bufReadU32BE as read, bufWriteU32BE as write } from '../util/buffer';

export function rebindDeathMountainTrail(code: Uint8Array, room: Uint8Array) {
  const offset = 0x80087fd0 - 0x800110a0;
  const target = 0x9288;
  const instruction = read(code, offset);
  if (read(code, offset - 4) !== 0x3c0c0301 ||
      (instruction !== 0x258ca9c8 && instruction !== 0x258c0000 + target) ||
      read(code, offset + 4) !== 0x3c19de00)
    throw new Error('Unexpected Death Mountain Trail night display list reference');
  if (target + 0x70 > room.length || read(room, target) !== 0xe7000000 ||
      read(room, target + 0x58) !== 0x01004008 || read(room, target + 0x5c) !== 0x03009248 ||
      read(room, target + 0x68) !== 0xdf000000)
    throw new Error('Unexpected compacted Death Mountain Trail night display list');
  write(code, offset, 0x258c0000 + target);
}

export function rebindDodongoLava(actor: Uint8Array, room: Uint8Array) {
  const texture = read(room, 0x1aac);
  if (read(room, 0x1aa8) !== 0xfd100000 || texture >>> 16 !== 0x0300 ||
      (texture & 0xffff) + 0x1000 > room.length || (texture & 0x8007))
    throw new Error('Unexpected compacted King Dodongo lava texture');
  const sites = [
    [0x948, 0x3c020300, 0x950, 0x24420000],
    [0x34c8, 0x3c040300, 0x34d4, 0x24840000],
  ];
  const target = texture & 0xffff;
  for (const [hi, lui, lo, addiu] of sites) {
    const instruction = read(actor, lo);
    if (read(actor, hi) !== lui || (instruction !== addiu + 0x21c8 && instruction !== addiu + target))
      throw new Error('Unexpected King Dodongo lava texture reference');
  }
  for (const [, , lo, addiu] of sites) write(actor, lo, addiu + target);
}
