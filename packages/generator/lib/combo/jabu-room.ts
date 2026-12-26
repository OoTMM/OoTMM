import CRC32 from 'crc-32';

const panels = [
  { name: 'floor', original: 0x3000, compact: 0x2da0, count: 185, crc: 0xf0740df0 },
  { name: 'west',  original: 0x38d8, compact: 0x35f8, count: 81,  crc: 0x2259b48a },
  { name: 'east',  original: 0x4140, compact: 0x3de0, count: 84,  crc: 0x3a490dca },
  { name: 'north', original: 0x4928, compact: 0x4548, count: 75,  crc: 0x739ae23a },
  { name: 'south', original: 0x4fb8, compact: 0x4b58, count: 58,  crc: 0x9738d45d },
] as const;

export function alignJabuRoom(source: Uint8Array): Uint8Array {
  const layout = source.length === 0x91d0 ? 'original' : 'compact';
  const data = new Uint8Array(source);
  const view = new DataView(data.buffer);
  for (const panel of panels) {
    const matrix = panel[layout];
    const start = matrix - (panel.count + 8) * 16;
    if ((CRC32.buf(source.subarray(start, matrix + 64)) >>> 0) !== panel.crc)
      return source;

    if (panel.name === 'floor' || panel.name === 'north' || panel.name === 'south') {
      if (panel.name === 'floor') view.setInt16(matrix + 24, -75);
      if (panel.name === 'north') view.setInt16(matrix + 26, -26);
      data.fill(0, matrix + 56, matrix + 62);
    }

    for (let offset = start; offset < matrix - 8 * 16; offset += 16) {
      let x = view.getInt16(offset);
      let z = view.getInt16(offset + 4);
      switch (panel.name) {
        case 'floor':
          if (x < 0) x--;
          if (z > 0) z++;
          break;
        case 'west':
        case 'east':
          if (z > 0 && z < 280) z++;
          break;
        case 'north':
          if (x > 0) x++;
          if (z > 0) z++;
          break;
        case 'south':
          if (x < 0) x--;
          if (z < 0) z--;
          break;
      }
      view.setInt16(offset, x);
      view.setInt16(offset + 4, z);
    }
  }
  return data;
}
