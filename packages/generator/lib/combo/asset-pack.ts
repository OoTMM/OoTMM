import CRC32 from 'crc-32';
import { GAMES } from '@ootmm/data';
import type { Patchfile } from './patch-build/patchfile';
import { RomCapacityError, type RomBuilder, type RomFile } from './rom-builder';
import { bufReadU32BE, bufWriteU32BE } from './util/buffer';
import { DISK_BYTES, PACK_START, writeDiskHeader } from './external-assets';

export const EXTERNAL_BASE = 0x40000000;
export const RESIDENT_FILES = [
  'custom/music_names',
  'custom/mm_adult_link_spin_attack_vtx_1', 'custom/mm_adult_link_spin_attack_vtx_2',
  'custom/mm_adult_link_spin_attack_vtx_3', 'custom/mm_adult_link_mask_mtx',
  'custom/cosmetic_mm_link_child', 'custom/mm_adult_link_runtime', 'custom/mm_adult_link',
  'mm/objects/object_link_child', 'custom/cosmetic_mm_gameplay_keep', 'mm/objects/gameplay_keep',
];
const INDEX_VROM = 0xf1110000;
const align = (n: number) => (n + 15) & ~15;

export function* packBlocks() {
  const tracks = [146, 146, 137, 137, 137, 137, 137, 102];
  const sector = [232, 216, 208, 192, 176, 160, 144, 128, 112];
  let offset = 0;
  for (let z = 0; z < 16; ++z) {
    const zone = z < 8 ? z : 15 - z;
    const size = sector[z < 8 ? zone : zone + 1] * 85;
    for (let n = 0; n < tracks[zone] * 2; ++n) {
      if (offset >= PACK_START)
        yield { offset, size };
      offset += size;
    }
  }
}

type Clip = { start: number; data: Uint8Array; instrument?: boolean; looping?: boolean };
type Span = { start: number; end: number; prefixEnd: number; rom: number };

function prefixes(clips: Clip[], limit: number, room: number, complete?: Set<Clip>) {
  const chunks = new Map<number, { data: Uint8Array; rom: number }[]>();
  const entries: Span[] = [];
  let size = 0;
  for (const clip of clips) {
    const data = complete?.has(clip) ? clip.data : clip.data.subarray(0, limit);
    const crc = CRC32.buf(data);
    const bucket = chunks.get(crc) ?? [];
    let copy = bucket.find(x => x.data.length === data.length && x.data.every((v, i) => data[i] === v));
    if (!copy) {
      copy = { data, rom: size };
      size += align(data.length);
      if (size && size + 0x1000 > room)
        return null;
      bucket.push(copy);
      chunks.set(crc, bucket);
    }
    entries.push({ start: clip.start, end: clip.start + clip.data.length,
      prefixEnd: clip.start + data.length, rom: copy.rom });
  }
  const bytes = new Uint8Array(size ? size + 0x1000 : 0);
  for (const bucket of chunks.values())
    for (const chunk of bucket)
      bytes.set(chunk.data, chunk.rom);
  return bytes.length <= room ? { entries, bytes } : null;
}

function cacheSamples(clips: Clip[], room: number, reserve: number) {
  const instruments = clips.filter(c => c.instrument)
    .sort((a, b) => Number(!!b.looping) - Number(!!a.looping) || a.data.length - b.data.length);
  const complete = new Set(instruments);
  const budget = room - reserve;
  for (const limit of [12672, 9504, 6336, 4752, 3168, 1584, 1024, 0]) {
    const full = prefixes(clips, limit, budget, complete);
    if (full)
      return full;
    let best = prefixes(clips, limit, room);
    if (!best)
      continue;
    let lo = 0, hi = instruments.length - 1;
    while (lo < hi) {
      const mid = Math.ceil((lo + hi) / 2);
      const next = prefixes(clips, limit, budget, new Set(instruments.slice(0, mid)));
      if (next) {
        best = next;
        lo = mid;
      } else {
        hi = mid - 1;
      }
    }
    return best;
  }
  throw new Error('Insufficient ROM space for the external index. No audio was downsampled.');
}

function* sampleReferences(file: RomFile) {
  for (const [off, sample] of file.externalSamples ?? []) {
    const size = bufReadU32BE(file.data, off) & 0xffffff;
    if ((file.data[off] & 0x0f) !== 8 || !size || size > sample.length)
      throw new Error('Invalid custom soundfont reference');
    yield { file, off, sample };
  }
}

export async function storeRomSamples(builder: RomBuilder) {
  const refs = builder.allFiles().flatMap(file => [...sampleReferences(file)]);
  if (!refs.length)
    return;
  const clips = refs.map(({ sample }) => ({ start: 0, data: sample }));
  const packed = prefixes(clips, Infinity, builder.metaOffset - builder.currentPaddr());
  if (!packed)
    throw new RomCapacityError();
  const samples: RomFile = { name: 'custom/music_samples', game: 'raw', type: 'uncompressed',
    data: packed.bytes, injected: false };
  await builder.inject(samples);
  for (const [i, { file, off }] of refs.entries())
    bufWriteU32BE(file.data, off + 4, samples.paddr! + packed.entries[i].rom);
}

export async function buildAssetPack(builder: RomBuilder, symbols: Patchfile['symbols']) {
  const disk = new Uint8Array(DISK_BYTES);
  const clips: Clip[] = [];
  const files: string[] = [];
  let pos = PACK_START;
  const place = (data: Uint8Array, label: string, padding = 0) => {
    pos = align(pos);
    const start = pos;
    pos += align(data.length) + padding;
    if (pos > disk.length)
      throw new Error(`External disk is full while adding ${label}. Reduce the selected assets.`);
    disk.set(data, start);
    files.push(`  ${start.toString(16).padStart(8, '0')}  ${data.length}  ${label}`);
    return EXTERNAL_BASE + start;
  };
  const samples = new Map<Uint8Array, Clip>();
  const selected = builder.allFiles().filter(f => f.external && f.type !== 'dummy')
    .sort((a, b) => Number(!!b.voiceRanges) - Number(!!a.voiceRanges));
  for (const file of selected) {
    if (file.injected || file.alias || file.paddr !== undefined || file.vaddr === undefined || !file.data.length)
      throw new Error(`Cannot move ${file.name ?? 'unnamed file'} to external storage`);
    for (const { off, sample } of sampleReferences(file)) {
      let clip = samples.get(sample);
      if (!clip) {
        const start = place(sample, 'custom/music_sample', 0x1000);
        clip = { start, data: sample, instrument: true, looping: false };
        samples.set(sample, clip);
        clips.push(clip);
      }
      const loop = bufReadU32BE(file.data, off + 8);
      if (loop && loop + 12 <= file.data.length && bufReadU32BE(file.data, loop + 8))
        clip.looping = true;
      bufWriteU32BE(file.data, off + 4, clip.start);
    }
    const rate = file.voiceRateCap ? ` (up to ${file.voiceRateCap} Hz, no storage downsampling)` : '';
    file.externalAddress = place(file.data, (file.name ?? 'audio') + rate);
    for (const { start, size } of file.voiceRanges ?? []) {
      const from = start & ~15;
      clips.push({ start: file.externalAddress + from, data: file.data.subarray(from, start + size) });
    }
  }
  if (files.length === 0)
    throw new Error('No assets are available for external storage.');

  const checksums: number[] = [];
  for (const { offset, size } of packBlocks()) {
    if (offset >= pos)
      break;
    checksums.push(CRC32.buf(disk.subarray(offset, offset + size)));
  }
  const maxSpans = Math.floor((0x8000 - 16 - checksums.length * 4) / 16);
  const cached = clips.slice(0, maxSpans);
  const index = new Uint8Array(align(16 + cached.length * 16 + checksums.length * 4));
  const room = (await builder.measurePackedSize()).headroom - index.length - 16;
  const reserve = selected.filter(f => f.name && RESIDENT_FILES.includes(f.name))
    .reduce((sum, f) => sum + align(f.data.length), 0);
  const local = cacheSamples(cached, room, reserve);
  const resident = local.entries.filter((span, i) => cached[i].instrument && span.prefixEnd === span.end).length;
  let prefixBase = 0;
  if (local.bytes.length) {
    const prefix: RomFile = { name: 'external/sample_starts', type: 'uncompressed', game: 'raw',
      data: local.bytes, injected: false };
    await builder.inject(prefix);
    prefixBase = prefix.paddr!;
  }
  let cursor = 0;
  const word = (n: number) => { bufWriteU32BE(index, cursor, n); cursor += 4; };
  word(0);
  word(pos);
  word(checksums.length);
  word(local.entries.length);
  for (const item of local.entries) {
    word(item.start);
    word(item.end);
    word(item.prefixEnd);
    word(item.rom + prefixBase);
  }
  for (const crc of checksums)
    word(crc);
  builder.addFile({ game: 'custom', name: 'external/index', type: 'uncompressed', vaddr: INDEX_VROM, data: index });

  const header = new Uint8Array(16);
  header.set(new TextEncoder().encode('OEX2PACK'));
  bufWriteU32BE(header, 8, index.length);
  bufWriteU32BE(header, 12, CRC32.buf(index));
  writeDiskHeader(disk, header);
  for (const game of GAMES) {
    const addr = symbols[game].get('EXTERNAL_PACK')![0];
    const file = builder.fileByVRAM(game, addr)!;
    file.data.set(header, addr - file.vram![game]![0]);
  }
  const id = (CRC32.buf(index) >>> 0).toString(16).padStart(8, '0');
  const log = [
    `External pack CRC32  ${id}`,
    `${files.length} assets, ${pos - PACK_START} bytes, ${local.bytes.length} ROM bytes for sample cache`,
    `${resident}/${samples.size} custom instrument samples fully cached in ROM`,
    ...files,
  ].join('\n');
  return { disk, log };
}
