import { findSkeleton } from './player-model';
import { bufReadU32BE, bufWriteU32BE } from '../util/buffer';
import { toU32Buffer } from '../util';

const BASE = 0x0b000000;
const BODY = 0x0a000000;
const EYES = BODY + 8;
const LIMBS = 21;

export function darkLinkDrawTable(addresses: number[]) {
  return toU32Buffer([
    ...addresses, 0xde010000, BODY + 0x10, 0xde010000, BODY + 0x50,
    0xe7000000, 0, 0xde000000, 0x0c000000,
    0xd9f3fdff, 0, 0xd9ffffff, 0x00020404,
    0xd7000002, 0xffffffff, 0xfa000000, 0x26262eff,
    0xfc327e64, 0xfffffbfd, 0xdf000000, 0,
    0xe7000000, 0, 0xe3001001, 0,
    0xd7000002, 0xffffffff, 0xfd900000, BASE + 0x160,
    0xf5900000, 0x0708c932, 0xe6000000, 0,
    0xf3000000, 0x0701f800, 0xe7000000, 0,
    0xf5880200, 0x0008cb32, 0xf2000000, 0x0003c01c,
    0xfc50fea1, 0x33fdfafd, 0xdf000000, 0,
  ]);
}

export const DARK_LINK_STOCK_HANDS = {
  oot: { adult: [0x06021f78, 0x06022970], child: [0x06013f38, 0x06014440] },
  mm: { adult: [0x0601c068, 0x0601c0c0], child: [0x0601dc68, 0x0601dc28] },
} as const;

export function darkLinkModel(source: Uint8Array, weapons: readonly [number, number], legacyObject = false, gameplayKeep?: Uint8Array) {
  const { limbs, dlistCount } = findSkeleton(source);
  const header = new Uint8Array(16 + LIMBS * 4 + LIMBS * 12);
  header[0] = dlistCount;
  const chunks: Uint8Array[] = [header];
  let size = header.length;
  function append(bytes: Uint8Array) {
    const pad = (-size) & 15;
    if (pad)
      chunks.push(new Uint8Array(pad));
    const addr = BASE + size + pad;
    chunks.push(bytes);
    size += pad + bytes.length;
    return addr;
  }
  const iris = new Uint8Array(64);
  iris.set([40, 60], 19);
  iris.set([24, 235, 255, 44], 26);
  iris.set([160, 210, 24], 35);
  append(iris);
  const blocks = new Map<string, number>();
  function copy(addr: number, length: number) {
    const segment = addr >>> 24;
    const buffer = segment === 4 ? gameplayKeep : segment === 6 ? source : undefined;
    const off = addr & 0xffffff;
    if (!buffer || off + length > buffer.length)
      throw new Error('Invalid player geometry reference in Dark Link model');
    if (!legacyObject)
      return segment === 4 ? addr : 0x0e000000 + off;
    const key = addr + '/' + length;
    let dest = blocks.get(key);
    if (dest === undefined) {
      dest = append(buffer.slice(off, off + length));
      blocks.set(key, dest);
    }
    return dest;
  }

  function mesh(root: number, head: boolean) {
    const words = [0xde000000, BODY];
    const active = new Set<number>();
    let eye = false;
    let textureSegment = 0;
    let budget = source.length + (gameplayKeep?.length ?? 0);
    function visit(addr: number) {
      if (active.has(addr) || active.size >= 64)
        throw new Error('Cyclic player display list in Dark Link model');
      const buffer = addr >>> 24 === 4 ? gameplayKeep! : source;
      active.add(addr);
      for (let p = addr & 0xffffff; ; p += 8) {
        if (p + 8 > buffer.length || (budget -= 8) < 0)
          throw new Error(`Unterminated Dark Link display list at 0x${addr.toString(16)} (root 0x${root.toString(16)}, size ${buffer.length})`);
        const w = bufReadU32BE(buffer, p);
        const v = bufReadU32BE(buffer, p + 4);
        const op = w >>> 24;
        if (op === 0xdf)
          break;
        if (op === 0xde) {
          if ((v >>> 24) === 6 || ((v >>> 24) === 4 && gameplayKeep))
            visit(v);
          if (w & 0x10000)
            break;
        } else if (op === 1) {
          words.push(w, copy(v, ((w >>> 12) & 255) * 16));
        } else if (op === 0xda) {
          if ((v >>> 24) === 13)
            words.push(w, v);
          else if ((v >>> 24) === 6 || ((v >>> 24) === 4 && gameplayKeep))
            words.push(w, copy(v, 64));
        } else if ([2, 5, 6, 7, 0xd8].includes(op)) {
          words.push(w, v);
        } else if (op === 0xd9) {
          const cull = 0x600;
          words.push((0xd9ffffff & (w | ~cull)) >>> 0, v & cull);
        } else if (head && op === 0xfd) {
          textureSegment = v >>> 24;
        } else if (head && (op === 0xf3 || op === 0xf4)) {
          const next = textureSegment === 8;
          if (eye !== next)
            words.push(0xde000000, next ? EYES : BODY);
          eye = next;
        }
      }
      active.delete(addr);
    }
    visit(root);
    words.push(0xdf000000, 0);
    return append(toU32Buffer(words));
  }

  for (const [i, limb] of limbs.entries()) {
    const p = 16 + LIMBS * 4 + i * 12;
    bufWriteU32BE(header, 16 + i * 4, BASE + p);
    header.set(source.subarray(limb.recordOffset, limb.recordOffset + 8), p);
    let root = limb.dlistNear || limb.dlistFar;
    if (!root)
      continue;
    if (i === 15)
      root = weapons[0];
    if (i === 18)
      root = weapons[1];
    bufWriteU32BE(header, p + 8, mesh(root, i === 10));
  }
  const output = new Uint8Array((size + 15) & ~15);
  let offset = 0;
  for (const chunk of chunks) {
    output.set(chunk, offset);
    offset += chunk.length;
  }
  return output;
}
