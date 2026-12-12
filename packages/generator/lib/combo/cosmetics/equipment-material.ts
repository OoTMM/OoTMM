export function ootPartMaterial(data: Uint8Array, root: number): number[] {
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  let texture = false;
  let paletteMode = false;
  let cycleType = false;
  let combiner = 0;
  let combinerArg = 0;
  let format = -1;
  let commands = 0;
  const active = new Set<number>();
  type Scan = 'geometry' | 'end' | 'unknown';

  function scan(start: number, depth: number): Scan {
    if (depth > 64 || (start & 7) !== 0 || start + 8 > data.length || active.has(start))
      return 'unknown';
    active.add(start);
    try {
      for (let p = start; p + 8 <= data.length; p += 8) {
        if (++commands > 0x10000)
          return 'unknown';
        const w = view.getUint32(p);
        const v = view.getUint32(p + 4);
        const op = w >>> 24;
        if (op === 0xdf)
          return 'end';
        if (op === 0xde) {
          const branch = ((w >>> 16) & 0xff) === 1;
          if (v === 0x0c000000) {
            if (branch)
              return 'unknown';
            continue;
          }
          if (v >>> 24 !== 0x06)
            return 'unknown';
          const result = scan(v & 0xffffff, depth + 1);
          if (result !== 'end' || branch)
            return result;
          continue;
        }
        if (op === 0xd7)
          texture = true;
        if (w === 0xe3001001 || op === 0xef)
          paletteMode = true;
        if (w === 0xe3000a01 || op === 0xef)
          cycleType = true;
        if (op === 0xfc) {
          combiner = w;
          combinerArg = v;
        }
        if (op === 0xf5 && ((v >>> 24) & 7) === 0)
          format = (w >>> 21) & 7;
        if (op === 1 || op === 5 || op === 6 || op === 7)
          return 'geometry';
      }
      return 'unknown';
    } finally {
      active.delete(start);
    }
  }

  if (scan(root & 0xffffff, 0) !== 'geometry' || format < 0)
    return [];
  const setup: number[] = [];
  if (!paletteMode && format !== 2)
    setup.push(0xe3001001, 0);
  if (!texture)
    setup.push(0xd7000002, 0xffffffff);
  if (!combiner)
    setup.push(0xfc1219ff, 0xfffffe38);
  if (!cycleType && (!combiner || combiner === 0xfc127e03 || combiner === 0xfc127e05 ||
      (combiner === 0xfc119604 && combinerArg === 0xff13ffff)))
    setup.push(0xe3000a01, 0x00100000);
  return setup.length ? [0xe7000000, 0, ...setup] : [];
}

const SWORD_METAL_HASH = 0x286d4093;
function metalTexture(source: Uint8Array, address: number) {
  const offset = address & 0xffffff;
  if (address >>> 24 !== 0x06 || offset + 64 > source.length)
    return false;
  let hash = 0x811c9dc5;
  for (let i = offset; i < offset + 64; ++i)
    hash = Math.imul(hash ^ source[i], 0x01000193) >>> 0;
  return hash === SWORD_METAL_HASH;
}

export function patchOotSwordMetalHighlight(input: Uint8Array, source: Uint8Array): Uint8Array {
  const read = new DataView(input.buffer, input.byteOffset, input.byteLength);
  const starts: number[] = [];
  for (let p = 0; p + 0x68 <= input.length; p += 8) {
    if (read.getUint32(p) !== 0xd7000002 || read.getUint32(p + 4) !== 0xffffffff ||
        read.getUint32(p + 8) !== 0xe7000000 ||
        read.getUint32(p + 0x10) !== 0xe200001c || read.getUint32(p + 0x14) !== 0xc8112078 ||
        read.getUint32(p + 0x18) !== 0xfc119604 || read.getUint32(p + 0x1c) !== 0xff13ffff ||
        read.getUint8(p + 0x20) !== 0xfa ||
        read.getUint32(p + 0x30) !== 0xfd900000 ||
        read.getUint32(p + 0x58) !== 0xf5880200 ||
        read.getUint32(p + 0x60) !== 0xf2000000 || read.getUint32(p + 0x64) !== 0x0001c01c)
      continue;
    const geometry = read.getUint32(p + 0x28);
    const mode = read.getUint32(p + 0x2c);
    if (geometry >>> 24 !== 0xd9 || (geometry & 0x000c0000) ||
        (mode & 0x000c0000) || !(mode & 0x00020000) ||
        !metalTexture(source, read.getUint32(p + 0x34)))
      continue;
    starts.push(p);
  }
  if (!starts.length)
    return input;

  const corrected = new Uint8Array(input);
  const write = new DataView(corrected.buffer);
  for (const p of starts) {
    write.setUint32(p + 4, 0x01c001c0);
    write.setUint32(p + 0x2c, read.getUint32(p + 0x2c) | 0x00040000);
  }

  const result = new Uint8Array(corrected.length + 8 * starts.length);
  const resultView = new DataView(result.buffer);
  let from = 0;
  let to = 0;
  for (const p of starts) {
    const insert = p + 0x10;
    result.set(corrected.subarray(from, insert), to);
    to += insert - from;
    resultView.setUint32(to, 0xe3000a01);
    resultView.setUint32(to + 4, 0x00100000);
    to += 8;
    from = insert;
  }
  result.set(corrected.subarray(from), to);
  return result;
}
