import { strict as assert } from 'node:assert';

function* commands(data: Buffer, segment: number, start: number) {
  const returns: number[] = [];
  let p = start;
  for (let count = 0; count < data.length / 8; count++) {
    assert(!(p & 7) && p + 8 <= data.length, 'invalid texture display list');
    const w = data.readUInt32BE(p);
    const arg = data.readUInt32BE(p + 4);
    if (w >>> 24 === 0xde && arg >>> 24 === segment) {
      if (!(w & 0x10000)) returns.push(p + 8);
      p = arg & 0xffffff;
    } else if (w >>> 24 === 0xdf) {
      if (!returns.length) return;
      p = returns.pop()!;
    } else {
      yield { p, w, arg };
      p += 8;
    }
  }
  throw new Error('loop in texture display list');
}

function texels(size: number) {
  return [((size >>> 14) & 1023) + 1, ((size >>> 2) & 1023) + 1];
}

export function auditPalettes(src: Buffer, dst: Buffer, segment: number) {
  const originals = new Set<string>();
  for (let p = 0; p + 56 <= src.length; p += 8) {
    if (src[p] !== 0xfd || src[p + 4] !== segment || src[p + 48] !== 0xf2) continue;
    const mode = src.readUInt32BE(p);
    if (mode !== 0xfd100000 && mode !== 0xfd700000) continue;
    const size = src.readUInt32BE(p + 52);
    const [width, height] = texels(size);
    const off = src.readUInt32BE(p + 4) & 0xffffff;
    const pixels = src.toString('hex', off, off + 2 * width * height);
    originals.add([mode, size, src.readUInt32BE(p + 44), pixels].join('/'));
  }

  let loads = 0;
  for (let p = 0; p + 8 <= dst.length; p += 8) {
    if (dst.readUInt32BE(p) !== 0xde000000 || dst[p + 4] !== segment) continue;
    const target = dst.readUInt32BE(p + 4) & 0xffffff;
    if (target + 24 > dst.length || dst[target] !== 0xe7 ||
        dst.readUInt32BE(target + 8) !== 0xe3001001 || dst[target + 16] !== 0xfd) continue;
    const select = target + (dst[target + 24] === 0xde ? 32 : 64);
    if (dst[select + 8] !== 0xdf || dst.readUInt32BE(select) !== 0xfd500000) continue;
    const list = commands(dst, segment, p);
    const at = ' at 0x' + p.toString(16);
    function take(expected: number) {
      const cmd = list.next().value;
      assert(cmd && cmd.w === expected, 'unexpected palette command' + at);
      return cmd.arg;
    }
    take(0xe7000000);
    const lut = take(0xe3001001);
    assert(lut === 0x8000 || lut === 0xc000, 'invalid palette type' + at);
    const palette = take(0xfd100000) - segment * 0x1000000;
    take(0xe8000000);
    take(0xf5000100);
    take(0xe6000000);
    const entries = ((take(0xf0000000) >>> 14) & 1023) + 1;
    take(0xe7000000);
    const image = take(0xfd500000) - segment * 0x1000000;
    take(0xf5500000);
    take(0xe6000000);
    const block = take(0xf3000000);
    take(0xe7000000);
    const tile = list.next().value;
    assert(tile, 'missing render tile' + at);
    const size = take(0xf2000000);
    const [width, height] = texels(size);
    const ci8 = !!(tile.w & 0x80000);
    const line = width / (ci8 ? 8 : 16);
    assert.equal(tile.w, (ci8 ? 0xf5480000 : 0xf5400000) + line * 512, 'incorrect CI stride' + at);
    assert.equal(block, 0x07000000 + (line * height * 4 - 1) * 4096 + Math.ceil(2048 / line), 'incorrect texture load' + at);
    assert(image >= 0 && image + line * height * 8 === palette && palette + entries * 2 <= dst.length,
      'invalid image or palette range' + at);
    const pixels = Buffer.alloc(width * height * 2);
    for (let i = 0; i < width * height; i++) {
      const byte = dst[image + (ci8 ? i : i >>> 1)];
      const index = ci8 ? byte : i & 1 ? byte & 15 : byte >>> 4;
      assert(index < entries, 'unloaded color' + at);
      pixels.writeUInt16BE(dst.readUInt16BE(palette + 2 * index), 2 * i);
    }
    const mode = lut === 0x8000 ? 0xfd100000 : 0xfd700000;
    assert(originals.has([mode, size, tile.arg, pixels.toString('hex')].join('/')), 'texture changed' + at);
    let reset = false;
    let enabled = true;
    for (const cmd of list) {
      const op = cmd.w >>> 24;
      if (op === 0xfd) break;
      if (cmd.w === 0xe3001001 && cmd.arg === 0) reset = true;
      if (op === 0xd7) enabled = !!(cmd.w & 2);
      if (op >= 5 && op <= 7 && enabled && reset)
        throw new Error('textured draw after palette reset at 0x' + cmd.p.toString(16));
    }
    assert(reset, 'palette left active' + at);
    loads++;
  }
  return loads;
}
