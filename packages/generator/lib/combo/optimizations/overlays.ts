import type { Game } from '@ootmm/data';
import type { RomBuilder } from '../rom-builder';
import { bufReadI16BE, bufReadU32BE as read, bufWriteU16BE, bufWriteU32BE as write } from '../util/buffer';

type Site = { pos: number; type: number; high: number; offset: number };
type Overlay = { data: Uint8Array; capacity: number; live: number; ordered: boolean };

const preserveLayoutOot = new Set([
  0x33,
  0xfe,
  0x175,
]);
const preserveLayoutMm = new Set([
  0x115,
  0x11b,
  0x12f,
  0x159,
  0x18f,
  0x219,
  0x291,
]);

function orderedStream(src: Uint8Array, body: number, count: number, bss: number): Overlay | undefined {
  const data = new Uint8Array(src.length);
  data.set(src.subarray(0, body + 20));
  let end = body + 20;
  let prev = 0;
  for (let i = 0; i < count; i++) {
    const word = read(src, body + 20 + i * 4);
    const pos = (word & 0xffffff) >>> 2;
    const type = (word >>> 24) & 63;
    const kind = type === 2 ? 3 : type - 4;
    if (kind < 0 || kind > 3 || type === 7 || pos >= 65536 || (word & 3)) return;
    let delta = pos - prev;
    prev = pos;
    if (delta < 0 || delta >= 15) {
      bufWriteU16BE(data, end, pos);
      end += 2;
      delta = 15;
    }
    data[end++] = ((word >>> 24) & 0xc0) | (kind << 4) | delta;
  }
  const size = (end + 4 + 15) & ~15;
  if (size >= src.length || end - body >= 65536 || src.subarray(body + 20 + count * 4, -4).some(Boolean)) return;
  write(data, size - 4, 0x40000000 | (body << 12) | (end - body));
  return { data: data.subarray(0, size), capacity: src.length + bss, live: src.length + bss, ordered: true };
}

export function encodeOverlay(src: Uint8Array, base: number, capacity: number, profile: number,
  game: Game, actor: number, absolute: boolean): Overlay | undefined {
  if (game === 'oot' && preserveLayoutOot.has(actor)) return;
  if (src.length < 24 || (src.length & 15) || (base & 15)) return;
  const tail = read(src, src.length - 4);
  const body = src.length - tail;
  if (tail < 24 || body <= 0 || body >= 0x40000 || (body & 15) || profile >= base + body) return;
  const text = read(src, body);
  const data = read(src, body + 4);
  const ro = read(src, body + 8);
  const bss = read(src, body + 12);
  const count = read(src, body + 16);
  if (text + data + ro !== body || count * 4 + 24 > tail || src.length + bss !== capacity ||
      bss >= 0x100000 || (bss & 15)) return;
  if (game === 'mm' && preserveLayoutMm.has(actor)) return orderedStream(src, body, count, bss);

  const sections = [0, 0, text, text + data];
  const upper = new Int32Array(32).fill(-1);
  const references = new Map<number, number>();
  const sites: Site[] = [];
  for (let i = 0; i < count; i++) {
    const reloc = read(src, body + 20 + i * 4);
    const type = (reloc >>> 24) & 63;
    if (!type) continue;
    const pos = sections[reloc >>> 30] + (reloc & 0xffffff);
    if (pos >= body || (pos & 3)) return;
    const word = read(src, pos);
    let high = -1;
    let address: number;
    switch (type) {
    case 2:
      if (word & 0x0f000000) continue;
      address = word;
      break;
    case 4:
      if ((word >>> 26) !== 2 && (word >>> 26) !== 3) return;
      address = 0x80000000 + (word & 0x3ffffff) * 4;
      break;
    case 5:
      if ((word >>> 26) !== 15) return;
      upper[(word >>> 16) & 31] = pos;
      continue;
    case 6:
      high = upper[(word >>> 21) & 31];
      if (high < 0 || high >= pos || pos - high >= 65536) return;
      address = ((read(src, high) << 16) + bufReadI16BE(src, pos + 2)) >>> 0;
      if (address & 0x0f000000) continue;
      if (references.has(high) && references.get(high) !== (address >>> 4)) return;
      references.set(high, address >>> 4);
      break;
    default:
      return;
    }
    let offset = address - base;
    if (offset < 0 || offset > capacity || (offset >= body && offset < src.length)) return;
    if (offset >= src.length) offset -= tail;
    if (offset >= 0x40000) return;
    sites.push({ pos, type, high, offset });
  }

  const out = new Uint8Array(src.length);
  out.set(src.subarray(0, body));
  let end = body;
  let prev = 0;
  sites.sort((a, b) => a.pos - b.pos);
  for (const { pos, type, high, offset } of sites) {
    const back = (pos - high) >>> 2;
    const kind = type === 2 ? 0 : type === 4 ? 1 : back === 1 && offset < 65536 ? 2 : 3;
    const delta = (pos - prev) >>> 2;
    if (delta === 0 && end > body) return;
    prev = pos;
    out[end++] = (kind << 6) | Math.min(delta, 63);
    if (delta >= 63) {
      bufWriteU16BE(out, end, delta);
      end += 2;
    }
    if (kind === 3) {
      if (back < 256 && offset < 65536) out[end++] = back;
      else {
        out[end++] = 0;
        bufWriteU16BE(out, end, ((offset >>> 16) << 14) | back);
        end += 2;
      }
    }
    const word = read(out, pos);
    write(out, pos, type === 2 ? offset : type === 4 ? (word & 0xfc000000) | (offset >>> 2) :
      (word & 0xffff0000) | (offset & 65535));
  }
  const size = (end + (bss ? 6 : 4) + 15) & ~15;
  if (size >= src.length || end - body >= 65536) return;
  if (bss) bufWriteU16BE(out, size - 6, bss >>> 4);
  write(out, size - 4, (bss ? 0xc0000000 : 0x80000000) | (body << 12) | (end - body));

  const live = body + bss;
  const minimum = game === 'mm' ? 32 : 64;
  const reserve = size > live && !absolute ? Math.min(capacity, live + minimum) : live;
  return { data: out.subarray(0, size), capacity: Math.max(reserve, size), live, ordered: false };
}

export function compactOverlays(builder: RomBuilder, game: Game) {
  const code = builder.fileByNameRequired(game + '/code').data;
  const table = game === 'mm' ? 0x801aefd0 - 0x800a5ac0 : 0x800e8530 - 0x800110a0;
  const count = game === 'mm' ? 0x2b2 : 0x1d7;
  const files = new Map(builder.allFiles().filter(f => f.type === 'compressed' && !f.alias &&
    (f.game === game || f.game === 'custom')).map(f => [f.vaddr, f]));
  let absoluteSize = 0;
  let packed = 0;
  let ordered = 0;
  let saved = 0;
  for (let actor = 0; actor < count; actor++) {
    const k = table + actor * 32;
    const vrom = read(code, k);
    const base = read(code, k + 8);
    const file = files.get(vrom);
    if (!base || !file || read(code, k + 4) - vrom !== file.data.length) continue;
    const old = read(code, k + 12) - base;
    const absolute = (read(code, k + 28) & 0x10000) !== 0;
    const result = encodeOverlay(file.data, base, old, read(code, k + 20), game, actor, absolute);
    if (!result) continue;
    write(code, k + 4, vrom + result.data.length);
    write(code, k + 12, base + result.capacity);
    if (file.vram?.[game]) file.vram[game] = [base, base + result.capacity];
    file.data = result.data;
    packed++;
    if (result.ordered) ordered++;
    saved += old - result.capacity;
  }
  for (let actor = 0; actor < count; actor++) {
    const k = table + actor * 32;
    if (read(code, k + 28) & 0x10000) {
      const bytes = read(code, k + 12) - read(code, k + 8);
      if (bytes < 0) throw new Error('Invalid absolute actor extent');
      absoluteSize = Math.max(absoluteSize, Math.ceil(bytes / 16) * 16);
    }
  }
  const mm = game === 'mm';
  const original = mm ? 0x20f0 : 0x24e0;
  const site = mm ? 0x800bad48 - 0x800a5ac0 : 0x800251a8 - 0x800110a0;
  if (absoluteSize && absoluteSize < original) {
    if (read(code, site) !== (mm ? 0x012a2023 : 0x240424e0)) throw new Error('Unexpected absolute slot allocator');
    write(code, site, 0x24040000 | absoluteSize);
  }
  return 'Compacted ' + packed + ' ' + game + ' actor overlays (' + ordered + ' ordered), ' +
    saved + ' bytes less allocation across all actors';
}
