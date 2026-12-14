import { mkdirSync, writeFileSync } from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import JSZip from 'jszip';
import { NIGHT_SCENES, sceneGame } from '../lib/combo/cosmetics/night-music';
import { encodeVadpcm } from '../lib/combo/cosmetics/voice';

function instrument(bell: boolean) {
  const frames = 48000;
  const pcm = new Int16Array(frames);
  for (let i = 0; i < frames; ++i) {
    const t = i / 32000;
    const phase = t * 2 * Math.PI * 261.626;
    const wave = bell ? Math.sin(phase) + 0.34 * Math.sin(phase * 2.71) * Math.exp(-4 * t) :
      Math.sin(phase) + 0.3 * Math.sin(phase * 2) + 0.18 * Math.sin(phase * 3);
    const envelope = Math.min(1, t * 140, (1.5 - t) * 20) * Math.exp((bell ? -2.7 : -4.5) * t);
    pcm[i] = Math.round(17000 * wave * envelope);
  }
  const book = new Int16Array(16);
  book.fill(2048, 8);
  const sound = encodeVadpcm(pcm, { order: 2, npredictors: 1, data: book });
  const bank = Buffer.alloc(0x90);
  bank.writeUInt32BE(0x10, 8);
  bank.set([0, 0, 127, 190], 0x10);
  bank.writeUInt32BE(0x30, 0x14);
  bank.writeUInt32BE(0x40, 0x20);
  bank.writeFloatBE(1, 0x24);
  bank.set([0, 2, 0x7f, 0xff, 0xff, 0xff, 0, 0], 0x30);
  bank.writeUInt32BE(sound.length, 0x40);
  bank.writeUInt32BE(0xdeadbeef, 0x44);
  bank.writeUInt32BE(0x50, 0x48);
  bank.writeUInt32BE(0x60, 0x4c);
  bank.writeUInt32BE(frames, 0x54);
  bank.writeUInt32BE(frames, 0x5c);
  bank.writeUInt32BE(2, 0x60);
  bank.writeUInt32BE(1, 0x64);
  book.forEach((value, i) => bank.writeInt16BE(value, 0x68 + i * 2));
  return { bank, sound };
}

function sequence(variation: number, night: boolean) {
  const seq = Buffer.alloc(0x50);
  seq.set([0xd7, 0, 1, 0xdd, (night ? 80 : 106) + variation % 9, 0xdb, 105,
    0x90, 0, 16, 0xfd, 127, 0xfb, 0, 10]);
  seq.set([0xc4, 0xc1, 0, 0xdf, 127, 0xdd, 64, 0x88, 0, 32, 0xfd, 127, 0xfb, 0, 26], 16);
  const scale = night ? [0, 2, 3, 7, 8, 10, 12] : [0, 2, 4, 7, 9, 11, 12];
  const motif = [0, 3, 2, 5, 4, 3, 1, 0];
  let p = 32;
  for (const [i, note] of motif.entries()) {
    const step = i === 1 ? variation % 7 : i === 4 ? Math.floor(variation / 7) % 7 : note;
    const pitch = 39 + scale[step] - (night ? 5 : 0) + Math.floor(variation / 49);
    seq.set([pitch, [48, 24, 24, 48, 36, 12, 48, 96][i], i % 2 ? 93 : 110, 24], p);
    p += 4;
  }
  seq.set([0xc0, 48, 0xfb, 0, 32], p);
  return seq;
}

export async function demoMusic() {
  const day = new JSZip();
  const night = new JSZip();
  const instruments = [instrument(false), instrument(true)];
  async function song(zip: JSZip, folder: string, title: string, mm: boolean, variation: number) {
    const track = new JSZip();
    const { bank, sound } = instruments[Number(mm === (zip === night))];
    track.file('tone.zbank', bank);
    track.file('tone.bankmeta', Uint8Array.of(2, 2, 0, 0xff, 1, 0, 0, 0));
    track.file(mm ? '00.zseq' : 'tone.seq', sequence(variation, zip === night));
    if (mm) {
      track.file('categories.txt', '0-1-6');
      track.file('tone_deadbeef.zsound', sound);
    } else {
      track.file('tone.meta', title + '\n-\nbgm\nField,Calm\nZSOUND:INST:0:NORM:tone.zsound');
      track.file('tone.zsound', sound);
    }
    zip.file(folder + '/' + title + (mm ? '.mmrs' : '.ootrs'), await track.generateAsync({ type: 'uint8array' }));
  }
  await song(day, 'Slots/OOT_TITLE', 'Glass Steps', false, 3);
  await song(day, 'Slots/OOT_FILE_SELECT', 'Wooden Keys', true, 12);
  await song(day, 'Slots/OOT_HYRULE_FIELD', 'Field Bells', false, 21);
  await song(day, 'Slots/MM_TERMINA_FIELD', 'Meadow Keys', true, 8);
  await song(day, 'Slots/MM_CLOCK_TOWN_DAY_1', 'Market Keys', true, 25);
  for (const [i, scene] of NIGHT_SCENES.entries()) {
    const name = scene.split('_').slice(1).map(s => s[0] + s.slice(1).toLowerCase()).join(' ');
    await song(night, scene, 'Moonlight - ' + name, sceneGame(scene) === 'mm', i);
  }
  const output = (zip: JSZip) => zip.generateAsync({ type: 'uint8array', compression: 'DEFLATE' });
  return { music: await output(day), nightMusic: await output(night) };
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const dir = process.argv[2];
  if (!dir)
    throw new Error('Provide an output directory');
  mkdirSync(dir, { recursive: true });
  demoMusic().then(({ music, nightMusic }) => {
    writeFileSync(path.join(dir, 'Instruments.zip'), music, { flag: 'wx' });
    writeFileSync(path.join(dir, 'NightMusic.zip'), nightMusic, { flag: 'wx' });
  });
}
