import { expect, test } from 'vitest';
import { waterSurfaceY, type WaterScene } from '../lib/combo/enemies/water-surface';
import { bufWriteU16BE, bufWriteU32BE } from '../lib/combo/util/buffer';

function fixture() {
  const base = 0x100;
  const rom = new Uint8Array(base + 0x100);
  const slot = { collisionHeader: base + 0x10, surfaceY: 0, original: '' };
  const scene: WaterScene = {
    rom,
    addresses: { fileFromROM: addr => ({ name: 'scene', addr, offset: addr - base }) },
    patch: { newFiles: [], patches: { scene: [] } },
  };
  const actor = new Uint8Array(16);
  bufWriteU16BE(actor, 2, 0xfffc);
  bufWriteU16BE(actor, 6, 8);
  bufWriteU16BE(rom, slot.collisionHeader + 0x24, 3);
  bufWriteU32BE(rom, slot.collisionHeader + 0x28, 0x02000060);
  for (const [i, room, y] of [[0, 2, 50], [1, 3, 20], [2, 63, 0]]) {
    const start = base + 0x60 + i * 16;
    bufWriteU16BE(rom, start, 0xfff8);
    bufWriteU16BE(rom, start + 2, y);
    bufWriteU16BE(rom, start + 6, 16);
    bufWriteU16BE(rom, start + 8, 16);
    bufWriteU32BE(rom, start + 12, room << 13);
  }
  return { scene, slot, actor, edits: scene.patch.patches.scene };
}

test('unrelated collision edits leave the water surface unchanged', () => {
  const { scene, slot, actor, edits } = fixture();
  edits.push({ addr: 0x48, data: Uint8Array.of(0, 169) });
  expect(waterSurfaceY(scene, slot, 3, actor)).toBe(20);
  expect(waterSurfaceY(scene, slot, 0, actor)).toBe(0);
});

test('water placements use the patched signed height in the active room', () => {
  const { scene, slot, actor, edits } = fixture();
  edits.push({ addr: 0x72, data: Uint8Array.of(0xff, 0xff) }, { addr: 0x73, data: Uint8Array.of(0xf0) });
  expect(waterSurfaceY(scene, slot, 3, actor)).toBe(-16);
  expect(waterSurfaceY(scene, slot, 2, actor)).toBe(50);
  expect(scene.rom[0x173]).toBe(20);
});

test('water placements skip disabled boxes and honor a relocated water table', () => {
  const { scene, slot, actor, edits } = fixture();
  edits.push({ addr: 0x7d, data: Uint8Array.of(8) });
  expect(waterSurfaceY(scene, slot, 3, actor)).toBe(0);
  edits.push({ addr: 0x3b, data: Uint8Array.of(0x80) }, { addr: 0x82, data: Uint8Array.of(0, 17) });
  expect(waterSurfaceY(scene, slot, 2, actor)).toBe(17);
});
