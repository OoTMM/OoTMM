import type { WaterSurfaceSlot } from '@ootmm/core';
import type { Addresses } from '../addresses';
import type { Patchfile } from '../patch-build/patchfile';
import { applyOverlappingEdits, bufReadI16BE, bufReadU16BE, bufReadU32BE } from '../util/buffer';

export type WaterScene = {
  rom: Uint8Array;
  addresses: Pick<Addresses, 'fileFromROM'>;
  patch: Pick<Patchfile, 'newFiles' | 'patches'>;
};

export function waterSurfaceY(scene: WaterScene, slot: WaterSurfaceSlot, room: number, actor: Uint8Array): number {
  const { rom, addresses, patch } = scene;
  const { name, offset } = addresses.fileFromROM(slot.collisionHeader);
  const edits = patch.patches[name] ?? [];
  const replacement = patch.newFiles.find(file => file.name === name);
  const source = replacement?.data ?? rom.subarray(slot.collisionHeader - offset);
  const read = (start: number, size: number) => {
    const bytes = Uint8Array.from(source.subarray(start, start + size));
    applyOverlappingEdits(bytes, start, edits);
    return bytes;
  };
  const header = read(offset + 0x24, 8);
  const count = bufReadU16BE(header, 0);
  const pointer = bufReadU32BE(header, 4);
  if (!count || (pointer >>> 24) !== 2)
    return slot.surfaceY;
  const boxes = read(pointer & 0xffffff, count * 16);
  const x = bufReadI16BE(actor, 2);
  const z = bufReadI16BE(actor, 6);
  for (let i = 0; i + 16 <= boxes.length; i += 16) {
    const flags = bufReadU32BE(boxes, i + 12);
    const boxRoom = (flags >>> 13) & 0x3f;
    if ((flags & (1 << 19)) || (boxRoom !== room && boxRoom !== 0x3f))
      continue;
    const dx = x - bufReadI16BE(boxes, i);
    const dz = z - bufReadI16BE(boxes, i + 4);
    if (dx > 0 && dx < bufReadI16BE(boxes, i + 6) && dz > 0 && dz < bufReadI16BE(boxes, i + 8))
      return bufReadI16BE(boxes, i + 2);
  }
  return slot.surfaceY;
}
