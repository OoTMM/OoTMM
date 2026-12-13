import { bufWriteI8, bufWriteU16BE, bufWriteU32BE, bufWriteU32LE } from './util/buffer';

export const arrayToIndexMap = (arr: string[]) => {
  const map: {[k: string]: number} = {};
  for (let i = 0; i < arr.length; ++i) {
    map[arr[i]] = i;
  }
  return map;
};

export const align = (n: number, alignment: number) => {
  const missing = (alignment - (n % alignment)) % alignment;
  return n + missing;
}

export function align16(value: number) {
  return (value + 0xf) & ~0xf;
}

export function objectValue(value: unknown): Record<string, unknown> | null {
  if (!value || typeof value !== 'object' || Array.isArray(value))
    return null;
  return value as Record<string, unknown>;
}

export const toU8Buffer = (data: number[]) => {
  return new Uint8Array(data);
};

export const toI8Buffer = (data: number[]) => {
  const buf = new Uint8Array(data.length);
  for (let i = 0; i < data.length; ++i) {
    bufWriteI8(buf, i, data[i]);
  }
  return buf;
};

export const toU16Buffer = (data: number[]) => {
  const buf = new Uint8Array(data.length * 2);
  for (let i = 0; i < data.length; ++i) {
    bufWriteU16BE(buf, i * 2, data[i]);
  }
  return buf;
};

export const toU32Buffer = (data: number[]) => {
  const buf = new Uint8Array(data.length * 4);
  for (let i = 0; i < data.length; ++i) {
    bufWriteU32BE(buf, i * 4, data[i]);
  }
  return buf;
};

export const toU32BufferLE = (data: number[]) => {
  const buf = new Uint8Array(data.length * 4);
  for (let i = 0; i < data.length; ++i) {
    bufWriteU32LE(buf, i * 4, data[i]);
  }
  return buf;
};

export function padBuffer16(data: Uint8Array, fill = 0xff) {
  const len = data.length;
  const newLen = align(len, 16);
  if (newLen === len) {
    return data;
  }
  const buf = new Uint8Array(newLen);
  buf.fill(fill);
  buf.set(data);
  return buf;
}
