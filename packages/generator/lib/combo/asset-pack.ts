import CRC32 from 'crc-32';
import { GAMES } from '@ootmm/data';
import type { Patchfile } from './patch-build/patchfile';
import type { RomBuilder, RomFile } from './rom-builder';
import { bufReadU32BE, bufWriteU32BE } from './util/buffer';
import { DISK_BYTES, PACK_START, writeDiskHeader } from './external-assets';

export const EXTERNAL_BASE = 0x40000000;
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

type Clip = { start: number; data: Uint8Array };
type Span = { start: number; end: number; prefixEnd: number; rom: number };

function prefixes(clips: Clip[], limit: number) {
  const chunks = new Map<number, { data: Uint8Array; rom: number }[]>();
  const entries: Span[] = [];
  let size = 0;
  for (const clip of clips) {
    const data = clip.data.subarray(0, limit);
    const crc = CRC32.buf(data);
    const bucket = chunks.get(crc) ?? [];
    let copy = bucket.find(x => x.data.length === data.length && x.data.every((v, i) => data[i] === v));
    if (!copy) {
      copy = { data, rom: size };
      size += align(data.length);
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
  return { entries, bytes };
}

export async function buildAssetPack(builder: RomBuilder, symbols: Patchfile['symbols'], dpad: Uint8Array | null) {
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
  const samples = new Map<Uint8Array, number>();
  const selected = builder.allFiles().filter(f => f.external && f.type !== 'dummy')
    .sort((a, b) => Number(!!b.voiceRanges) - Number(!!a.voiceRanges));
  for (const file of selected) {
    if (file.injected || file.alias || file.paddr !== undefined || file.vaddr === undefined || !file.data.length)
      throw new Error(`Cannot move ${file.name ?? 'unnamed file'} to external storage`);
    for (const [off, sample] of file.externalSamples ?? []) {
      const size = bufReadU32BE(file.data, off) & 0xffffff;
      if ((file.data[off] & 0x0f) !== 8 || !size || size > sample.length)
        throw new Error('Invalid external soundfont reference');
      let start = samples.get(sample);
      if (start === undefined) {
        start = place(sample, 'custom/music_sample', 0x1000);
        samples.set(sample, start);
        clips.push({ start, data: sample });
      }
      bufWriteU32BE(file.data, off + 4, start);
    }
    const rate = file.voiceRateCap ? ` (up to ${file.voiceRateCap} Hz, no storage downsampling)` : '';
    file.externalAddress = place(file.data, (file.name ?? 'audio') + rate);
    for (const { start, size } of file.voiceRanges ?? []) {
      const from = start & ~15;
      clips.push({ start: file.externalAddress + from, data: file.data.subarray(from, start + size) });
    }
  }
  if (files.length === 0 && !dpad)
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
  let local = prefixes(cached, 12672);
  for (const size of [9504, 6336, 4752, 3168, 1584, 1024, 0]) {
    if (local.bytes.length <= room)
      break;
    local = prefixes(cached, size);
  }
  if (local.bytes.length > room)
    throw new Error('Insufficient ROM space for the external index. No audio was downsampled.');
  let prefixBase = 0;
  if (local.bytes.length) {
    const prefix: RomFile = { name: 'external/sample_starts', type: 'uncompressed', game: 'raw',
      data: local.bytes, injected: false };
    await builder.inject(prefix);
    prefixBase = prefix.paddr!;
  }
  let cursor = 0;
  const word = (n: number) => { bufWriteU32BE(index, cursor, n); cursor += 4; };
  word(dpad ? CRC32.buf(dpad) : 0);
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
  writeDiskHeader(disk, header, dpad);
  for (const game of GAMES) {
    const addr = symbols[game].get('EXTERNAL_PACK')![0];
    const file = builder.fileByVRAM(game, addr)!;
    file.data.set(header, addr - file.vram![game]![0]);
  }
  const id = (CRC32.buf(index) >>> 0).toString(16).padStart(8, '0');
  const log = [
    `External pack CRC32  ${id}`,
    `${files.length} assets, ${pos - PACK_START} bytes, ${local.bytes.length} ROM bytes for sample starts`,
    ...files,
  ].join('\n');
  return { disk, log };
}
