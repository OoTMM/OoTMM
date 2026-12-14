import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import path from 'node:path';
import test from 'node:test';
import JSZip from 'jszip';
import CRC32 from 'crc-32';
import { EXTERNAL_BASE, packBlocks } from '../lib/combo/asset-pack';
import { externalMusicSamples } from '../lib/combo/cosmetics/music-samples';
import { readMusicTrack } from '../lib/combo/cosmetics/music';
import { NIGHT_SCENES, NightTable, sceneGame } from '../lib/combo/cosmetics/night-music';
import { demoMusic } from './external-music-demo';
import type { GeneratorOutput, OptionsInput } from '../lib/combo';
import { dpadDescriptor, externalDpadTexture, makeExternalDisk, PACK_HEADER_OFFSET, PACK_START } from '../lib/combo/external-assets';

const root = path.resolve(import.meta.dirname, '..');
const png = (name: string) => readFileSync(path.join(root, 'data/assets', name + '.png'));

function sampleBank() {
  const bank = Buffer.alloc(0x60);
  bank.writeUInt32BE(0x10, 8);
  bank[0x12] = 0x7f;
  bank.writeUInt32BE(0x30, 0x20);
  bank.writeUInt32BE(0x5000, 0x30);
  bank.writeUInt32BE(0xdeadbeef, 0x34);
  const meta = Uint8Array.of(2, 2, 0, 0xff, 1, 0, 0, 0);
  const sample = Uint8Array.from({ length: 0x5000 }, (_, i) => (i * 53) & 255);
  const file = new JSZip();
  file.file('note_deadbeef.zsound', sample);
  return { bank, sample, meta, file };
}

test('external music resolves instrument and legacy sample references', async () => {
  const { bank, sample, meta, file } = sampleBank();
  const sounds = file.file(/\.zsound$/);
  for (const ref of [undefined, ['ZSOUND:note_deadbeef.zsound:deadbeef'], ['ZSOUND:INST:0:NORM:note_deadbeef.zsound']]) {
    const data = new Uint8Array(bank);
    const samples = await externalMusicSamples(data, meta, sounds, ref);
    assert.deepEqual(samples.get(0x30), sample);
    assert.equal(data[0x30], 8);
  }
  await assert.rejects(externalMusicSamples(bank, meta, sounds, []), /Missing/);
  bank.writeUInt32BE(0x5001, 0x30);
  await assert.rejects(externalMusicSamples(bank, meta, sounds), /length/);
});

test('template sample sizes use verified ADPCM endpoints and never extend looping notes', async () => {
  const file = new JSZip();
  const note = new Uint8Array(9 * 3 + 1);
  file.file('note_deadbeef.zsound', note);
  const { meta, bank } = sampleBank();
  const font = Buffer.alloc(0xe0);
  bank.copy(font);
  font.writeUInt32BE(0xd0, 0x38);
  font.writeUInt32BE(0x40, 0x3c);
  font.writeUInt32BE(4, 0x40);
  font.writeUInt32BE(4, 0x44);
  font.writeUInt32BE(47, 0xd4);
  const sounds = file.file(/\.zsound$/);
  const samples = await externalMusicSamples(font, meta, sounds);
  assert.equal(font.readUInt32BE(0x30), 0x08000000 | note.length);
  assert.equal(font.readUInt32BE(0x40), 2);
  assert.deepEqual(samples.get(0x30), note);
  font.writeUInt32BE(32, 0x30);
  font.writeUInt32BE(64, 0xd4);
  font.writeUInt32BE(0xffffffff, 0xd8);
  await assert.rejects(externalMusicSamples(font, meta, sounds), /length/);
  font.writeUInt32BE(0, 0xd8);
  await externalMusicSamples(font, meta, sounds);
  assert.equal(font.readUInt32BE(0xd4), 48);
});

test('resolves all instrument ranges, drum and SFX samples in nested archives', async () => {
  const data = Buffer.alloc(0xb0);
  data.writeUInt32BE(0x30, 0);
  data.writeUInt32BE(0x38, 4);
  data.writeUInt32BE(0x10, 8);
  data.set([0, 12, 64], 0x10);
  data.writeUInt32BE(0x40, 0x30);
  const meta = Uint8Array.of(2, 2, 0, 255, 1, 1, 0, 1);
  const zip = new JSZip();
  const targets = ['INST:0:LOW', 'INST:0:NORM', 'INST:0:HIGH', 'DRUM:0:', 'SFX:0:'];
  const refs = targets.map((target, i) => {
    const header = 0x50 + 16 * i;
    data.writeUInt32BE(header, [0x18, 0x20, 0x28, 0x44, 0x38][i]);
    data.writeUInt32BE(16, header);
    zip.file(`group/Samples/n${i}.ZSOUND`, new Uint8Array(9).fill(i + 1));
    return `ZSOUND:${target}:samples/n${i}.zsound`;
  });
  const sounds = zip.file(/\.zsound$/i);
  const samples = await externalMusicSamples(data, meta, sounds, refs);
  assert.equal(samples.size, 5);
  for (const [i, sample] of Array.from(samples.values()).entries()) {
    assert.equal(sample.length, 16);
    assert.equal(sample[8], i + 1);
    assert.equal(sample[9], 0);
  }
  await assert.rejects(externalMusicSamples(data, meta, sounds, [...refs, 'ZSOUND:DRUM:0::samples/n1.zsound']), /Conflicting/);
  await assert.rejects(externalMusicSamples(data, meta, sounds, ['ZSOUND:SFX:5::samples/n0.zsound']), /Unknown/);
});

test('playable OoTR and MMR demo songs use separate night IDs and intact encoded notes', async () => {
  const { music, nightMusic } = await demoMusic();
  const day = await JSZip.loadAsync(music);
  const night = await JSZip.loadAsync(nightMusic);
  const ids = { oot: new Set<number>(), mm: new Set<number>() };
  const tables = { oot: new NightTable(), mm: new NightTable() };
  const sequences = new Set<string>();
  for (const scene of NIGHT_SCENES) {
    const game = sceneGame(scene);
    const files = night.file(new RegExp('^' + scene + '/.*\\.(ootrs|mmrs)$'));
    assert.equal(files.length, 1);
    const archive = await JSZip.loadAsync(await files[0].async('uint8array'));
    const track = await readMusicTrack(archive, files[0].name);
    const sample = track.bankCustom!.samples!.get(0x40);
    assert.deepEqual(sample, await archive.file(/\.zsound$/)[0].async('uint8array'));
    sequences.add(Buffer.from(track.seq).toString('hex'));
    const id = tables[game].add(scene, 0x60, 0xf1000000, track.seq.length);
    assert(!ids[game].has(id) && id >= 0x82 && id < 0xff);
    assert(![0xa5, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xc3].includes(id));
    ids[game].add(id);
  }
  assert.equal(sequences.size, NIGHT_SCENES.length);
  const song = day.file(/\.ootrs$/)[0];
  const zip = await JSZip.loadAsync(await song.async('uint8array'));
  assert((await readMusicTrack(zip, song.name)).bankCustom?.samples?.size);
  zip.remove('tone.zbank');
  zip.remove('tone.bankmeta');
  await assert.rejects(readMusicTrack(zip, song.name), /soundfont bank/);
});

test('night music switches at dusk, dawn and shared-sequence boundaries in both games', t => {
  const dir = mkdtempSync(path.join(tmpdir(), 'ootmm-night-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  for (const game of ['OOT', 'MM']) {
    const exe = path.join(dir, game);
    execFileSync(process.env.CC || 'cc', [
      '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', '-idirafter', 'include',
      '-DGAME_' + game, 'scripts/external-night.c', '-o', exe,
    ], { cwd: root });
    execFileSync(exe);
  }
});

test('type 6 block map covers the SDK disk without gaps', () => {
  let cursor = PACK_START;
  const blocks = Array.from(packBlocks());
  assert.equal(blocks.length, 4251);
  for (const b of blocks) {
    assert.equal(b.offset, cursor);
    cursor += b.size;
  }
  assert.equal(cursor, 0x3dec800);
});

function verifyPack({ files }: GeneratorOutput) {
  const cart = files.find(f => f.name.endsWith('.z64'))!;
  const companion = files.find(f => f.name === cart.name + '.ndd')!;
  const log = files.find(f => f.name.includes('Cosmetics'))!.data;
  assert(typeof log === 'string' && typeof cart.data !== 'string' && typeof companion.data !== 'string');
  const rom = Buffer.from(cart.data.buffer, cart.data.byteOffset, cart.data.byteLength);
  const disk = Buffer.from(companion.data.buffer, companion.data.byteOffset, companion.data.byteLength);
  assert.equal(rom.length, 0x4000000);
  assert.equal(disk.length, 0x3dec800);
  const header = disk.subarray(PACK_HEADER_OFFSET, PACK_HEADER_OFFSET + 16);
  assert.equal(header.toString('ascii', 0, 8), 'OEX2PACK');
  assert(rom.indexOf(header) > 0 && rom.lastIndexOf(header) > rom.indexOf(header));
  const table = rom.readUInt32BE(0x3fff000);
  const entries = rom.readUInt32BE(0x3fff004);
  const dma = new Map<number, number>();
  for (let i = 0; i < entries; ++i) {
    const off = table + 16 * i;
    dma.set(rom.readUInt32BE(off), rom.readUInt32BE(off + 8));
  }
  const base = dma.get(0xf1110000)!;
  const index = rom.subarray(base, base + header.readUInt32BE(8));
  assert.equal(CRC32.buf(index) >>> 0, header.readUInt32BE(12));
  const spans = index.readUInt32BE(12);
  let prevEnd = EXTERNAL_BASE + PACK_START;
  for (let i = 0; i < spans; ++i) {
    const p = 16 + i * 16;
    const start = index.readUInt32BE(p);
    const end = index.readUInt32BE(p + 4);
    const size = index.readUInt32BE(p + 8) - start;
    const local = index.readUInt32BE(p + 12);
    assert(start >= prevEnd && end > start && size >= 0 && start + size <= end);
    const off = start - EXTERNAL_BASE;
    assert.deepEqual(rom.subarray(local, local + size), disk.subarray(off, off + size));
    prevEnd = end;
  }
  let n = 0;
  for (const { offset, size } of packBlocks()) {
    if (offset >= index.readUInt32BE(4))
      break;
    assert.equal(CRC32.buf(disk.subarray(offset, offset + size)) >>> 0, index.readUInt32BE(16 + spans * 16 + n * 4));
    ++n;
  }
  assert.equal(n, index.readUInt32BE(8));
  const position = (name: string) => {
    const line = log.split('\n').find(l => l.includes('  ' + name));
    assert(line, name);
    return parseInt(line.trim().split(' ')[0], 16);
  };
  const mapped = new Set(dma.values());
  assert(mapped.has(EXTERNAL_BASE + position('custom/keep')));
  return { position, disk, log, spans, mapped };
}

test('rejects a non-PNG or wrong-sized texture', async () => {
  await assert.rejects(externalDpadTexture(new Uint8Array(10)), /32×32/);
  await assert.rejects(externalDpadTexture(png('small_icon_key')), /32×32/);
  assert.throws(() => makeExternalDisk(new Uint8Array(2047)), /size/);
});

test('mono and stereo sample DMA survives slow reads, overlapping buffers and a CRC retry', t => {
  const dir = mkdtempSync(path.join(tmpdir(), 'ootmm-stream-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  const exe = path.join(dir, 'stream');
  const src = 'src/common/external';
  execFileSync(process.env.CC || 'cc', [
    '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', '-idirafter', 'include',
    'scripts/external-stream.c', `${src}/disk.c`, `${src}/pack.c`, '-o', exe,
  ], { cwd: root });
  execFileSync(exe, [], { input: Uint8Array.from({ length: 50058 }, (_, i) => (i * 37 + (i >> 8)) & 255) });
});

test('one SDK disk record loads through the DD and FAT32 readers', async t => {
  const texture = await externalDpadTexture(png('adult_mask_icon'));
  const disk = makeExternalDisk(texture);
  const block = 85 * 232;
  const offset = 64 * block;
  assert.equal(disk.length, 0x3dec800);
  assert.equal(Buffer.from(disk.subarray(0, 8)).toString('hex'), 'e848d31610160001');
  for (const lba of [0, 1, 8, 9, 14, 15]) {
    const reference = lba < 14 ? 0 : 14 * block;
    for (let i = 0; i < 85; ++i) {
      const start = lba * block + i * 232;
      assert.deepEqual(disk.subarray(start, start + 232), disk.subarray(reference, reference + 232));
    }
  }
  assert.equal(new TextDecoder().decode(disk.subarray(offset, offset + 8)), 'OEX1DPAD');
  assert.deepEqual(disk.slice(offset, offset + 16), dpadDescriptor(texture));
  assert.deepEqual(disk.slice(offset + 16, offset + 2064), texture);

  const dir = mkdtempSync(path.join(tmpdir(), 'ootmm-pack-'));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  const exe = path.join(dir, 'reader');
  const src = 'src/common/external';
  execFileSync(process.env.CC || 'cc', [
    '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', '-I', src,
    'scripts/external-assets.c', ...['pack', 'card', 'disk'].map(name => `${src}/${name}.c`),
    '-o', exe,
  ], { cwd: root });
  execFileSync(exe, [], { input: disk.subarray(offset, offset + 5 * 512) });
});

test('automatic standalone output, overflow, sample banks and distinct matching pairs for one seed', {
  skip: !process.env.OOTMM_TEST_ROMS,
}, async () => {
  const { generate } = await import('../lib/combo');
  const rom = (game: string) => new Uint8Array(readFileSync(path.join(root, '../../roms', game + '.z64')));
  const run = (opts: OptionsInput) => generate({
    oot: rom('oot'), mm: rom('mm'), opts, monitor: { onLog() {} },
  }).run();
  const cosmetics = { externalDpad: png('adult_mask_icon') };
  const descriptor = dpadDescriptor(await externalDpadTexture(cosmetics.externalDpad));
  const checkPair = ({ files, hash }: GeneratorOutput) => {
    const cartridge = files.find(file => file.name.endsWith('.z64'))!;
    const disk = files.find(file => file.name.endsWith('.ndd'))!;
    assert(cartridge.name.startsWith(`OoTMM-${hash}-`));
    assert.equal(disk.name, cartridge.name + '.ndd');
    assert(typeof disk.data !== 'string' && typeof cartridge.data !== 'string');
    assert.deepEqual(disk.data.slice(1262080, 1262096), descriptor);
    const bytes = Buffer.from(cartridge.data.buffer, cartridge.data.byteOffset, cartridge.data.byteLength);
    assert.equal(bytes.length, 64 * 1024 * 1024);
    assert.equal(bytes[0x3b], 0x43);
    const first = bytes.indexOf(descriptor);
    assert(first > 0 && bytes.lastIndexOf(descriptor) > first);
    return cartridge.name;
  };
  const seed = await run({ seed: 'EXTERNAL-ASSET-SMOKE', cosmetics });
  const patch = seed.files.find(file => file.name.endsWith('.ootmm'))!.data;
  assert(typeof patch !== 'string');
  const again = await run({ mode: 'patch', patch, cosmetics });
  assert.equal(again.hash, seed.hash);
  assert.notEqual(checkPair(seed), checkPair(again));
  const normal = await run({ mode: 'patch', patch });
  assert(!normal.files.some(file => file.name.endsWith('.ndd')));
  const ordinary = normal.files.find(file => file.name.endsWith('.z64'))!.data;
  assert(typeof ordinary !== 'string' && ordinary[0x3b] === 0x4e);
  const sequence = async (size: number) => {
    const song = new JSZip();
    song.file('test.meta', 'Size check\n02\nbgm\nField');
    song.file('test.seq', new Uint8Array(size));
    return song.generateAsync({ type: 'uint8array' });
  };
  const small = await run({ mode: 'patch', patch, cosmetics: { music: await sequence(32) } });
  assert(!small.files.some(f => f.name.endsWith('.ndd')));
  const large = await run({ mode: 'patch', patch, cosmetics: { music: await sequence(0x800000) } });
  const overflow = verifyPack(large);
  assert(overflow.mapped.has(EXTERNAL_BASE + overflow.position('custom/music_seq_')));
  const { bank, sample, meta, file } = sampleBank();
  file.file('test.zbank', bank);
  file.file('test.bankmeta', meta);
  file.file('test.seq', new Uint8Array(32));
  file.file('test.meta', 'Test\n00\nbgm\n\nZSOUND:INST:0:NORM:note_deadbeef.zsound');
  const music = await file.generateAsync({ type: 'uint8array' });
  const sampled = verifyPack(await run({ mode: 'patch', patch, cosmetics: { music } }));
  assert(sampled.mapped.has(EXTERNAL_BASE + sampled.position('custom/music_bank_96')));
  const night = verifyPack(await run({ mode: 'patch', patch, cosmetics: { nightMusic: await sequence(32), nightBgm: true } }));
  assert(night.mapped.has(EXTERNAL_BASE + night.position('custom/music_night_')));
  const { nightMusic } = await demoMusic();
  const voice = process.env.OOTMM_TEST_VOICE;
  const voices = voice ? {
    voiceOotAdultLink: voice, voiceOotChildLink: voice, voiceMmAdultLink: voice, voiceMmChildLink: voice,
  } : {};
  const packed = await run({ mode: 'patch', patch, cosmetics: { music, nightMusic, nightBgm: true, ...voices } });
  const { position, disk, spans, mapped, log } = verifyPack(packed);
  for (const scene of NIGHT_SCENES)
    assert(mapped.has(position('custom/music_night_' + scene) + EXTERNAL_BASE));
  const font = position('custom/music_bank_98');
  const off = disk.readUInt32BE(font + 0x34) - EXTERNAL_BASE;
  assert(log.includes('test') || log.includes('Test'));
  assert.deepEqual(new Uint8Array(disk.subarray(off, off + sample.length)), sample);
  assert(mapped.has(font + EXTERNAL_BASE) && mapped.has(position('custom/music_seq_') + EXTERNAL_BASE));
  assert.equal(disk.readUInt32BE(font + 0x34), off + EXTERNAL_BASE);
  assert.equal(disk[font + 0x30], 8);
  assert(spans >= 1);
  if (voice) {
    assert(spans > 1);
    for (const game of ['oot', 'mm'])
      assert(mapped.has(EXTERNAL_BASE + position(`custom/${game}_human_voice_bank`)));
  }
});
