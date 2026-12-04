import { bufReadU16BE, bufReadU32BE, bufWriteU16BE, bufWriteU32BE } from '../util/buffer';

export function buildFormInteractions(player: Uint8Array, keep: Uint8Array, code: Uint8Array) {
  const forms = [
    { index: 3, doors: [0xe280, 0xe288] }, 
    { index: 1, doors: [0xe1b8, 0xe1c0] },
    { index: 2, doors: [0xe3c8, 0xe3d0] }, 
    { index: 0, doors: [0xd578, 0xd588] }, 
  ];
  const bytes = new Uint8Array(forms.length * 0x180);
  forms.forEach(({ index, doors }, i) => {
    const properties = 0x2dfa8 + index * 0xdc;
    const dest = i * 0x180;
    bytes.set(player.subarray(properties, properties + 0x92), dest);
    const offsets = [0xa0, ...Array.from({ length: 12 }, (_, j) => 0xac + j * 4)];
    const headers = offsets.map(offset => {
      const ptr = bufReadU32BE(player, properties + offset);
      if ((ptr >>> 24) !== 4)
        throw new Error('Invalid MM player interaction animation');
      return ptr & 0xffffff;
    });
    [...headers, ...doors].forEach((offset, j) => {
      const frameCount = bufReadU16BE(keep, offset);
      const address = bufReadU32BE(keep, offset + 4);
      if (!frameCount || (address >>> 24) !== 7)
        throw new Error('Invalid MM interaction frame data');
      const dst = dest + 0x98 + j * 8;
      bufWriteU16BE(bytes, dst, frameCount);
      bufWriteU16BE(bytes, dst + 2, 0x86);
      bufWriteU32BE(bytes, dst + 4, 0x08000000 | (address & 0xffffff));
    });
    const boots = [3, 6, 4, 0][i];
    const submerged = [3, 7, 6, 0][i];
    for (const [water, row] of [boots, submerged].entries()) {
      const start = 0x11a354 + row * 36;
      bytes.set(code.subarray(start, start + 36), dest + 0x110 + water * 36);
    }
  });
  return bytes;
}
