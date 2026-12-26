import { bufReadU32BE as read, bufWriteU32BE as write } from '../util/buffer';

export function prepareOcRegisters(payload: Uint8Array, entry: number) {
  const load = read(payload, entry + 0x30);
  const inline = read(payload, entry + 0x28);
  const index = read(payload, entry + 0x6c);
  const next = read(payload, entry + 0x88);
  if (inline === 0x24b101c4 && index === 0x02221021 && next === 0x02009025)
    return;
  if (inline !== 0x24b201c4 || read(payload, entry + 0x2c) >>> 16 !== 0x3c02 ||
      load >>> 16 !== 0x8c52 || index !== 0x02421021 || next !== 0x02008825)
    throw new Error('Unexpected collider list register layout in comboCollisionOC');

  write(payload, entry + 0x28, 0x24b101c4);
  write(payload, entry + 0x30, load - 0x10000);
  write(payload, entry + 0x6c, 0x02221021);
  write(payload, entry + 0x88, 0x02009025);
}
