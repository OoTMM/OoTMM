import type JSZip from 'jszip';
import { walkFontSamples } from '../audio-dedupe';
import { bufReadU16BE, bufReadU32BE, bufWriteU32BE } from '../util/buffer';

function checkSampleSize(bank: Uint8Array, off: number, bytes: Uint8Array, name: string) {
  const word = bufReadU32BE(bank, off);
  const size = word & 0xffffff;
  const loop = bufReadU32BE(bank, off + 8);
  const book = bufReadU32BE(bank, off + 12);
  const n = bytes.length;
  const invalid = () => new Error(`Sample length disagrees with the bank for ${name} (bank: ${size} bytes, file: ${n} bytes)`);
  if (!size || !n || n > 0xffffff)
    throw invalid();
  const fits = n >= size && n <= ((size + 15) & ~15);
  const padded = n < size && size === ((n + 15) & ~15) && n % 9 === 0;
  if ((word >>> 28) === 0 && book && book + 8 <= bank.length && loop && loop + 16 <= bank.length) {
    const end = bufReadU32BE(bank, loop + 4);
    const predictors = bufReadU32BE(bank, book + 4);
    const frames = Math.floor(n / 9);
    const samples = frames * 16;
    const order = bufReadU32BE(bank, book);
    const template = order === 4 && predictors === 4;
    if (template || (!fits && !padded)) {
      const bookOrder = template ? 2 : order;
      if (bookOrder < 1 || bookOrder > 8 || predictors < 1 || predictors > 16 ||
          book + 8 + predictors * bookOrder * 16 > bank.length ||
          !frames || n % 9 > 1 || (n % 9 && bytes[n - 1] !== 0))
        throw invalid();
      for (let i = 0; i < frames; i++)
        if ((bytes[i * 9] & 15) >= predictors)
          throw new Error(`Invalid ADPCM predictor in ${name}`);
      if (!fits && !padded) {
        const looping = bufReadU32BE(bank, loop + 8) !== 0;
        if (!end || (looping && (loop + 48 > bank.length || bufReadU32BE(bank, loop) >= end)))
          throw invalid();
        if (end > samples) {
          if (looping || end > samples + 16 * 16 || size !== ((n + 15) & ~15))
            throw invalid();
          bufWriteU32BE(bank, loop + 4, samples);
        }
        bufWriteU32BE(bank, off, (word & 0xff000000) | n);
      }
      if (template)
        bufWriteU32BE(bank, book, bookOrder);
      return;
    }
  }
  if (!fits && !padded)
    throw invalid();
}

export async function externalMusicSamples(
  data: Uint8Array, meta: Uint8Array, sounds: JSZip.JSZipObject[], lines?: string[],
) {
  const addresses = new Map<number, Set<number>>();
  const slots = new Map<string, number>();
  walkFontSamples({
    key: 'custom music', data, numInstruments: meta[4], numDrums: meta[5], numSfx: bufReadU16BE(meta, 6),
  }, (off, kind, index, pitch) => {
    if (!off)
      return;
    if (off + 16 > data.length || (off & 3))
      throw new Error('Invalid sample header in custom music bank');
    const type = kind === 'instrument' ? 'INST' : kind.toUpperCase();
    slots.set(`${type}:${index}:${pitch ?? ''}`, off);
    const addr = bufReadU32BE(data, off + 4);
    const entries = addresses.get(addr) ?? new Set<number>();
    entries.add(off);
    addresses.set(addr, entries);
  });

  const samples = new Map<number, Uint8Array>();
  const normalize = (path: string) => path.replace(/\\/g, '/').replace(/^\.\//, '').toLowerCase();
  const files = new Map(sounds.map(f => [normalize(f.name), f]));
  if (files.size !== sounds.length)
    throw new Error('Ambiguous sample filenames');
  const decoded = new Map<JSZip.JSZipObject, Uint8Array>();
  const refs = lines ? lines.map(line => line.trim()).filter(line => /^ZSOUND:/i.test(line))
    : sounds.map(f => {
      const addr = /^.*?_((?:0x)?[\da-f]{1,8})(?:_|\.z?sound$)/i.exec(f.name.split('/').pop()!)?.[1];
      if (!addr)
        throw new Error(`Missing temporary address in ${f.name}`);
      return `ZSOUND:${f.name}:${addr}`;
    });
  for (const ref of refs) {
    const fields = ref.split(':').map(field => field.trim());
    if (fields.length !== 3 && fields.length !== 5)
      throw new Error(`Malformed sample reference ${ref}`);
    const [, type, id, alt, file] = fields;
    const name = file ?? type;
    const path = normalize(name);
    let source = files.get(path);
    if (!source) {
      const matches = sounds.filter(s => normalize(s.name).endsWith('/' + path));
      if (matches.length > 1)
        throw new Error(`Ambiguous sample path ${name}`);
      source = matches[0];
    }
    if (!source)
      throw new Error(`Missing sample ${name}`);
    let headers: Iterable<number> | undefined;
    if (file && /^\d+$/.test(id)) {
      const slot = type.toUpperCase();
      const header = slots.get(`${slot}:${Number(id)}:${slot === 'INST' ? alt.toUpperCase() : ''}`);
      if (header)
        headers = [header];
    } else if (!file && /^(?:0x)?[\da-f]{1,8}$/i.test(id)) {
      headers = addresses.get(parseInt(id, 16));
    }
    if (!headers)
      throw new Error(`Unknown music sample target ${ref}`);
    const bytes = decoded.get(source) ?? await source.async('uint8array');
    decoded.set(source, bytes);
    for (const header of headers) {
      if (samples.has(header) && samples.get(header) !== bytes)
        throw new Error(`Conflicting replacements for ${name}`);
      checkSampleSize(data, header, bytes, name);
      samples.set(header, bytes);
    }
  }
  if (decoded.size !== files.size)
    throw new Error('Missing ZSOUND mapping for a custom sample');
  const padded = new Map<Uint8Array, Uint8Array>();
  for (const [off, bytes] of samples) {
    const size = bufReadU32BE(data, off) & 0xffffff;
    if (bytes.length < size) {
      const buf = padded.get(bytes) ?? new Uint8Array(size);
      buf.set(bytes);
      padded.set(bytes, buf);
      samples.set(off, buf);
    }
    data[off] = (data[off] & 0xf0) | 0x08;
  }
  return samples;
}
