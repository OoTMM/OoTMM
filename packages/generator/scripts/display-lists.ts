import { strict as assert } from 'node:assert';

export function* roomReferences(data: Buffer, maxSize: number) {
  for (let p = 0; p + 8 <= data.length; p += 4) {
    const hi = data.readUInt32BE(p);
    if (hi >>> 21 !== 0x1e0 || data[p + 2] !== 3) continue;
    const reg = (hi >>> 16) & 31;
    for (let i = p + 4; i + 4 <= data.length && i <= p + 100; i += 4) {
      const word = data.readUInt32BE(i);
      const op = word >>> 26;
      if (((word >>> 21) & 31) === reg && (op === 9 || op === 13)) {
        const lo = op === 9 ? data.readInt16BE(i + 2) : word & 0xffff;
        const address = (hi & 0xffff) * 65536 + lo;
        if (!(address & 7) && address >= 0x03000000 && address < 0x03000000 + maxSize)
          yield { site: i, address };
      }
      if (((word >>> 16) & 31) === reg && [9, 13, 15, 35].includes(op)) break;
    }
  }
}

function vertexCount(w: number) {
  const n = (w >>> 12) & 255;
  const end = (w >>> 1) & 127;
  return (w & 0xfff00f01) === 0x01000000 && n <= end && end <= 32 ? n : 0;
}

function vertices(data: Buffer, w: number, address: number) {
  const n = vertexCount(w);
  const offset = address & 0xffffff;
  assert(n && offset + n * 16 <= data.length, 'invalid vertex load at 0x' + address.toString(16));
  return data.toString('hex', offset, offset + n * 16);
}

export function objectGeometry(data: Buffer, segment: number) {
  const batches = new Set<string>();
  let loads = 0;
  for (let i = 0; i + 8 <= data.length; i += 8) {
    if (data[i] !== 1 || data[i + 4] !== segment) continue;
    const w = data.readUInt32BE(i);
    const count = vertexCount(w);
    if (!count) continue;
    loads++;
    const first = ((w >>> 1) & 127) - count;
    const bytes = vertices(data, w, data.readUInt32BE(i + 4));
    const corners: string[] = [];
    const returns: number[] = [];
    let commands = 0;
    for (let p = i + 8; p + 8 <= data.length; p += 8) {
      assert(++commands <= data.length / 8, 'loop after vertex load at 0x' + i.toString(16));
      if (data[p] === 0xde && data[p + 4] === segment) {
        if (!data[p + 1]) returns.push(p);
        const target = data.readUInt32BE(p + 4) & 0xffffff;
        assert(!(target & 7) && target + 8 <= data.length, 'bad list at 0x' + p.toString(16));
        p = target - 8;
        continue;
      }
      if (data[p] === 0xdf && returns.length) {
        p = returns.pop()!;
        continue;
      }
      if (data[p] < 5 || data[p] > 7) break;
      for (const j of data[p] === 5 ? [1, 2, 3] : [1, 2, 3, 5, 6, 7]) {
        const slot = data[p + j] / 2;
        assert(Number.isInteger(slot) && slot < 32, 'invalid triangle index at 0x' + p.toString(16));
        const k = (slot - first) * 32;
        corners.push(k >= 0 && k < bytes.length ? bytes.slice(k, k + 32) : 'cache' + slot);
      }
    }
    batches.add(corners.length ? corners.join(',') : w + ':' + bytes);
  }
  return { loads, batches: [...batches].sort() };
}

export function roomGeometry(data: Buffer, extraRoots: number[] = []) {
  const read = (i: number) => data.readUInt32BE(i);
  const local = (address: number, alignment = 4) => {
    const offset = address & 0xffffff;
    assert(address >>> 24 === 3 && offset % alignment === 0 && offset < data.length,
      'invalid room address 0x' + address.toString(16));
    return offset;
  };

  const roots: number[] = [];
  const headers = new Set([0]);
  for (const header of headers) {
    for (let i = header; data[i] !== 0x14; i += 8) {
      const address = read(i + 4);
      if (data[i] === 0x18 && address) {
        for (let p = local(address); p + 4 <= data.length; p += 4) {
          const alt = read(p);
          if (alt === 0) continue;
          if (alt >>> 24 !== 3) break;
          headers.add(local(alt));
        }
      }
      if (data[i] !== 0x0a) continue;
      const shape = local(address);
      const type = data[shape];
      assert(type <= 2, 'unknown room shape');
      const count = type === 1 ? 1 : data[shape + 1];
      if (!count) continue;
      const entries = local(read(shape + 4));
      for (let j = 0; j < count; j++) {
        const pair = entries + (type === 2 ? j * 16 + 8 : j * 8);
        roots.push(read(pair), read(pair + 4));
      }
    }
  }
  roots.push(...extraRoots);

  const geometry: (string | number)[] = [];
  const active = new Set<number>();
  let loads = 0;
  let lists = 0;
  function walk(address: number) {
    if (address >>> 24 !== 3) {
      geometry.push(address);
      return;
    }
    assert(!active.has(address), 'recursive display list 0x' + address.toString(16));
    active.add(address);
    lists++;
    let half = 0;
    for (let p = local(address, 8); ; p += 8) {
      const w = read(p);
      const arg = read(p + 4);
      const op = w >>> 24;
      if (op === 0xdf) break;
      if (op === 0xde) {
        walk(arg);
        if (w & 0x10000) break;
      }
      if (op === 0xe1) half = arg;
      if (op === 0x04) walk(half);
      if (op === 0x01) {
        geometry.push(w, arg >>> 24 === 3 ? vertices(data, w, arg) : arg);
        loads++;
      }
      if (op >= 5 && op <= 7) geometry.push(w, arg);
      if ((op === 0xfd || op === 0xda) && arg >>> 24 === 3) local(arg);
    }
    active.delete(address);
  }
  for (const root of roots) {
    geometry.push('root');
    walk(root);
  }
  return { geometry, lists, loads };
}
