import CRC32 from 'crc-32';
import { bufReadU16BE as half, bufReadU32BE as read, bufWriteU16BE as putHalf, bufWriteU32BE as write } from '../util/buffer';

type Transform = [kind: 1 | 2 | 4 | 8, offset: number, size: number] |
  [kind: 16, header: number, tracks: number, destination: number];
export type Layout = [name: string, archive: number, before: number, after: number, checksum: number, transforms: Transform[], spans: (number | string)[], deltaCrc: number];

const crc = (data: Uint8Array) => CRC32.buf(data) >>> 0;

export function encodeClip(data: Uint8Array, header: number, count: number, target: number) {
  const frames = half(data, header);
  const values = read(data, header + 4) & 0xffffff;
  const indices = read(data, header + 8) & 0xffffff;
  const limit = half(data, header + 12);
  const start = 16 + count * 4;
  let bits = 0;
  const tracks = Array.from({ length: count }, (_, i) => {
    const index = half(data, indices + i * 2);
    const samples = Array.from({ length: frames }, (_, frame) =>
      half(data, values + 2 * (index + (index >= limit ? frame : 0))));
    const points = [...new Set(samples)].sort((a, b) => a - b);
    let gap = 0, base = 0;
    for (let j = 0; j < points.length; j++) {
      const next = points[j + 1] ?? points[0] + 0x10000;
      const delta = next - points[j];
      if (delta > gap || (delta === gap && (next & 0xffff) > base)) {
        gap = delta;
        base = next & 0xffff;
      }
    }
    const width = 32 - Math.clz32(0x10000 - gap);
    const bit = bits;
    bits += width;
    return { samples, base, bit, width };
  });
  const stride = Math.ceil(bits / 8);
  const out = new Uint8Array((start + frames * stride + 6) & ~3);
  putHalf(out, 0, frames);
  putHalf(out, 2, target / 4);
  write(out, 4, 0x06000000 + target + start);
  write(out, 8, 0x06000000 + target + 16);
  putHalf(out, 12, 0xffff);
  putHalf(out, 14, stride);
  tracks.forEach(({ samples, base, bit, width }, i) => {
    putHalf(out, 16 + i * 4, base);
    putHalf(out, 18 + i * 4, (bit << 5) | width);
    samples.forEach((value, frame) => {
      const offset = start + frame * stride + (bit >>> 3);
      const word = ((value - base) & 0xffff) << (24 - (bit & 7) - width);
      out[offset] |= word >>> 16;
      out[offset + 1] |= word >>> 8;
      out[offset + 2] |= word;
    });
  });
  return out;
}

function transform(source: Uint8Array, op: Transform) {
  const [kind, offset, length] = op;
  if (kind === 16) return encodeClip(source, offset, length, op[3]);
  const pixels = source.subarray(offset, offset + length);
  if (kind === 1 || kind === 2) {
    const out = new Uint8Array(length / 2);
    for (let i = 0; i < length; i += 2)
      out[i / 2] = kind === 1 ? (pixels[i] & 0xf0) | (pixels[i + 1] & 15) : pixels[i];
    return out;
  }

  const palette = new Map<number, number>();
  const bytes = length * kind / 16;
  const out = new Uint8Array(bytes + (2 << kind));
  for (let i = 0; i < length; i += 2) {
    const color = half(pixels, i);
    if (!palette.has(color)) {
      putHalf(out, bytes + palette.size * 2, color);
      palette.set(color, palette.size);
    }
    const index = palette.get(color)!;
    if (kind === 8) out[i / 2] = index;
    else out[i >>> 2] |= index << (i & 2 ? 0 : 4);
  }
  return out.subarray(0, bytes + ((palette.size * 2 + 7) & ~7));
}

export function compactBank(source: Uint8Array, layout: Layout) {
  const [name, , before, after, checksum, transforms, spans, deltaCrc] = layout;
  if (source.length !== before) return;
  const room = name.includes('_room_');
  const check = room ? new Uint8Array(source) : source;
  const moved: [number, number][] = [];
  if (room) {
    let dst = 0;
    for (let i = 0; i < spans.length; i++) {
      const src = spans[i];
      if (typeof src === 'string') dst += atob(src).length;
      else {
        const size = spans[++i] as number;
        if (src === dst) check.fill(0, dst, dst + size);
        else if (src < before) moved.push([src, size]);
        dst += size;
      }
    }
    for (const [src, size] of moved)
      check.set(source.subarray(src, src + size), src);
    for (const [, offset, size] of transforms)
      check.set(source.subarray(offset, offset + size), offset);
  }
  if (crc(check) !== checksum) return;

  const extra = transforms.map(t => transform(source, t));
  let data = source;
  if (extra.length) {
    data = new Uint8Array(extra.reduce((n, x) => n + x.length, source.length));
    data.set(source);
    let pos = source.length;
    for (const x of extra) {
      data.set(x, pos);
      pos += x.length;
    }
  }
  const out = new Uint8Array(after);
  let pos = 0;
  for (let i = 0; i < spans.length; i++) {
    const src = spans[i];
    if (typeof src === 'string') {
      const mask = atob(src);
      for (let j = 0; j < mask.length; j++, pos++) out[pos] = source[pos] ^ mask.charCodeAt(j);
    } else {
      const size = spans[++i] as number;
      if (src + size > data.length) throw new Error('Invalid span in ' + name);
      out.set(data.subarray(src, src + size), pos);
      pos += size;
    }
  }
  if (pos !== after) throw new Error('Incorrect compacted size for ' + name);
  const diff = new Uint8Array(after);
  for (let i = 0; i < after; i++) diff[i] = source[i] ^ out[i];
  if (crc(diff) !== deltaCrc) throw new Error('Incorrect compaction result for ' + name);
  return out;
}
