export function applyOverlappingEdits(bytes: Uint8Array, offset: number, edits: readonly { addr: number; data: Uint8Array }[], size = bytes.length) {
  for (const { addr, data } of edits) {
    const start = Math.max(offset, addr);
    const end = Math.min(offset + size, addr + data.length);
    if (start < end)
      bytes.set(data.subarray(start - addr, end - addr), start - offset);
  }
}

export function bufReadI8(data: Uint8Array, offset: number) {
  const d = data[offset];
  return d < 0x80 ? d : d - 0x100;
}

export function bufReadU8(data: Uint8Array, offset: number) {
  return data[offset];
}

export function bufReadU16LE(data: Uint8Array, offset: number) {
  return data[offset] | (data[offset + 1] << 8);
}

export function bufReadU16BE(data: Uint8Array, offset: number) {
  return (data[offset] << 8) | data[offset + 1];
}

export function bufReadI16BE(data: Uint8Array, offset: number) {
  let v = bufReadU16BE(data, offset);
  if (v >= 32768) {
    v -= 65536;
  }
  return v;
}

export function bufReadU32LE(data: Uint8Array, offset: number) {
  return (data[offset] | (data[offset + 1] << 8) | (data[offset + 2] << 16) | (data[offset + 3] << 24)) >>> 0;
}

export function bufReadU32BE(data: Uint8Array, offset: number) {
  return ((data[offset] << 24) | (data[offset + 1] << 16) | (data[offset + 2] << 8) | data[offset + 3]) >>> 0;
}

export function bufWriteU8(data: Uint8Array, offset: number, value: number) {
  data[offset] = value;
}

export function bufWriteI8(data: Uint8Array, offset: number, value: number) {
  if (value < 0) {
    value = 0x100 + value;
  }
  data[offset] = value;
}

export function bufWriteU16LE(data: Uint8Array, offset: number, value: number) {
  data[offset] = value & 0xff;
  data[offset + 1] = (value >> 8) & 0xff;
}

export function bufWriteU16BE(data: Uint8Array, offset: number, value: number) {
  data[offset] = (value >> 8) & 0xff;
  data[offset + 1] = value & 0xff;
}

export function bufWriteI16BE(data: Uint8Array, offset: number, value: number) {
  if (value < 0) {
    value += 65536;
  }
  bufWriteU16BE(data, offset, value);
}

export function bufWriteU32LE(data: Uint8Array, offset: number, value: number) {
  data[offset] = value & 0xff;
  data[offset + 1] = (value >>> 8) & 0xff;
  data[offset + 2] = (value >>> 16) & 0xff;
  data[offset + 3] = (value >>> 24) & 0xff;
}

export function bufWriteU32BE(data: Uint8Array, offset: number, value: number) {
  data[offset] = (value >>> 24) & 0xff;
  data[offset + 1] = (value >>> 16) & 0xff;
  data[offset + 2] = (value >>> 8) & 0xff;
  data[offset + 3] = value & 0xff;
}

export function bufEqual(a: Uint8Array, b: Uint8Array): boolean {
  if (a === b)
    return true;
  if (a.length !== b.length)
    return false;
  for (let i = 0; i < a.length; ++i) {
    if (a[i] !== b[i])
      return false;
  }
  return true;
}

export function matchesRomBytes(rom: Uint8Array, offset: number, hex: string): boolean {
  const size = hex.length / 2;
  if (offset < 0 || offset + size > rom.length)
    return false;
  return rom.subarray(offset, offset + size).every((value, i) =>
    value === parseInt(hex.slice(i * 2, i * 2 + 2), 16));
}

export function hashBytes(data: Uint8Array): number {
  let h = 0x811c9dc5;
  for (let i = 0; i < data.length; ++i) {
    h ^= data[i];
    h = Math.imul(h, 0x01000193);
  }
  return h >>> 0;
}

export function bufMatches(data: Uint8Array, offset: number, value: Uint8Array) {
  if (offset < 0 || offset + value.length > data.length) {
    return false;
  }

  for (let i = 0; i < value.length; ++i) {
    if (data[offset + i] !== value[i]) {
      return false;
    }
  }

  return true;
}

export function bufInsert(data: Uint8Array, offset: number, insert: Uint8Array) {
  const out = new Uint8Array(data.length + insert.length);
  out.set(data.subarray(0, offset));
  out.set(insert, offset);
  out.set(data.subarray(offset), offset + insert.length);
  return out;
}
