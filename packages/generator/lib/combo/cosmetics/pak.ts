import { bufMatches, bufReadU32BE } from '../util/buffer';

export type PakEntry = {
  name: string;
  compression: string;
  dataStart: number;
  dataEnd: number;
};

const PAK_MAGIC = new TextEncoder().encode('ModLoader64\0');
const PAK_VERSION = 3;
const MAX_FILES = 0x10000;
const decoder = new TextDecoder();

function findFilenameEnd(data: Uint8Array, start: number) {
  if (start < 0 || start >= data.length) {
    throw new Error('Invalid pak filename offset');
  }

  for (let i = start; i < data.length; ++i) {
    if (data[i] === 0xff || data[i] === 0x00) {
      return i;
    }
  }

  throw new Error('Unterminated pak filename');
}

export function isPak(data: Uint8Array) {
  return bufMatches(data, 0, PAK_MAGIC);
}

export function readPakEntries(data: Uint8Array) {
  if (!isPak(data)) {
    throw new Error('Invalid ModLoader64 pak');
  }

  if (data.length < 0x10) {
    throw new Error('Invalid ModLoader64 pak header');
  }

  const packed = bufReadU32BE(data, 0x0c);
  const version = packed & 0xff;
  const count = packed >>> 8;

  if (version !== PAK_VERSION) {
    throw new Error(`Unsupported ModLoader64 pak version ${version}`);
  }

  if (count > MAX_FILES) {
    throw new Error(`ModLoader64 pak contains too many files: ${count}`);
  }

  const tableEnd = 0x10 + count * 0x10;
  if (tableEnd > data.length) {
    throw new Error('Invalid ModLoader64 pak file table');
  }

  const entries: PakEntry[] = [];

  for (let i = 0; i < count; ++i) {
    const offset = 0x10 + i * 0x10;
    const compression = decoder.decode(data.subarray(offset, offset + 4));
    const nameOffset = bufReadU32BE(data, offset + 4);
    const dataStart = bufReadU32BE(data, offset + 8);
    const dataEnd = bufReadU32BE(data, offset + 0x0c);

    if (nameOffset < tableEnd || nameOffset >= data.length) {
      throw new Error(`Invalid pak filename offset for file ${i}`);
    }

    if (dataStart > dataEnd || dataEnd > data.length) {
      throw new Error(`Invalid pak data range for file ${i}`);
    }

    const nameEnd = findFilenameEnd(data, nameOffset);
    const name = decoder.decode(data.subarray(nameOffset, nameEnd));

    entries.push({
      name,
      compression,
      dataStart,
      dataEnd,
    });
  }

  return entries;
}

export async function decompressPakEntry(entry: PakEntry, pak: Uint8Array, maxSize: number, kind: 'model' | 'voice') {
  const input = pak.subarray(entry.dataStart, entry.dataEnd);

  if (entry.compression === 'DEFL') {
    const blobInput = new Uint8Array(input);
    const stream = new Blob([blobInput])
      .stream()
      .pipeThrough(new DecompressionStream('deflate'));

    const output = new Uint8Array(await new Response(stream).arrayBuffer());

    if (output.length > maxSize) {
      const suffix = kind === 'model' ? ' after decompression' : '';
      throw new Error(`Pak file ${entry.name} is too large${suffix}`);
    }

    return output;
  }

  if (
    (kind === 'model' && entry.compression === 'UNCO') ||
    entry.compression === 'NONE' ||
    entry.compression === 'RAW ' ||
    entry.compression === '\0\0\0\0'
  ) {
    if (input.length > maxSize) {
      throw new Error(`Pak file ${entry.name} is too large`);
    }

    return new Uint8Array(input);
  }

  throw new Error(
    `Unsupported pak compression ${entry.compression} for ${entry.name}`
  );
}
