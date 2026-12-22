import { bufReadU16BE as half, bufReadU32BE as read, bufWriteU16BE as putHalf, bufWriteU32BE as write } from '../util/buffer';

export function actorEditOffset(name: string, size: number, index: number, offset: number) {
  if (name === 'ovl/mm/mm_ovl_Native_Enemy_oot_en_geldb.zovlx') {
    if (size === 0x4da0) return offset + 16;
    if (size === 0x4d40) return offset - (index < 12 ? 44 : 96);
  }
  if (name === 'ovl/mm/mm_ovl_En_Ik.zovlx' && offset >= 0x27cc && offset <= 0x2810) {
    if (size === 0x2d90) return offset - 0x70;
    if (size === 0x2da0) return offset - 96;
  }
  return offset;
}

function uniquePattern(data: Uint8Array, width: 2 | 4, pattern: number[]) {
  const get = width === 2 ? half : read;
  let match = -1;
  for (let i = 0; i + pattern.length * width <= data.length; i += width) {
    if (get(data, i) !== pattern[0] || !pattern.every((v, j) => get(data, i + j * width) === v)) continue;
    if (match !== -1) return -1;
    match = i;
  }
  return match;
}

export function rebindObjectHelpers(oot: Uint8Array, mm: Uint8Array, hearts: Uint8Array, zf: Uint8Array) {
  if (read(hearts, 0x16e8) !== 0xfd900000 || read(hearts, 0x16ec) !== 0x04044bb0 ||
      read(zf, 0xcdc0) !== 0xfd900000 || read(zf, 0xcdc4) !== 0x04016ef0) return false;

  const heart = uniquePattern(oot, 2, [0x96, 0x12c8, 0x14a8, 0x15c8, 0x1600, 0x16f0, 0, 0, 0]);

  const lizalfos = uniquePattern(mm, 4, [
    0x3c020001, 0x00822021, 0x8c83deb0, 0x3c02fd90, 0x14620007, 0x3c020401,
    0x8c83deb4, 0x24426ef0, 0x14620003, 0x3c020402, 0x3442cab0, 0xac82deb4,
  ]);

  if (heart === -1 || lizalfos === -1 || !rebindOotActorHelpers(oot)) return false;
  putHalf(oot, heart + 10, 0x16e8);
  write(mm, lizalfos + 8, 0x8c83cdc0);
  write(mm, lizalfos + 24, 0x8c83cdc4);
  write(mm, lizalfos + 44, 0xac82cdc4);
  return true;
}

function rebindOotActorHelpers(data: Uint8Array) {
  let scrub = -1;
  let fire = -1;
  for (let i = 8; i + 4 <= data.length; i += 4) {
    const word = read(data, i);
    if (word === 0x24a54404 && read(data, i - 8) === 0x3c050600 && read(data, i - 4) === 0x0c023487) {
      if (scrub !== -1) return false;
      scrub = i;
    }
    if (word === 0x346398a0 && i >= 60 && i + 8 <= data.length &&
        read(data, i - 60) === 0x340490a0 && read(data, i - 12) === 0x3c03de00 &&
        read(data, i - 8) === 0xac430000 && read(data, i - 4) === 0x3c030600 &&
        read(data, i + 4) === 0xac430004) {
      if (fire !== -1) return false;
      fire = i;
    }
  }
  if (scrub === -1 || fire === -1) return false;
  write(data, scrub, 0x24a54244);
  write(data, fire - 60, 0x34048e40);
  write(data, fire, 0x34639640);
  return true;
}

export function rebindGomessBats(data: Uint8Array, game: 'oot' | 'mm') {
  const oot = game === 'oot';
  const start = oot ? 0x181c : 0x1798;
  const opa = oot ? 0x2c0 : 0x2b0;
  const frame = oot ? 0x2ee : 0x2f6;
  const original = [
    0x8e420000 | opa, 0x8fa301e0, 0x24440008, 0xae440000 | opa, 0xac430000, 0xac550004,
    0x8e440000 | opa, 0x8fa301e4, 0x24820008, 0xae420000 | opa, 0x3c02de00, 0xac820000,
    0x03c91021, 0x90420000 | frame, 0x8fb501dc, 0x00021200, 0x00431021, 0xac820004
  ];
  if (start + original.length * 4 > data.length ||
      original.some((word, i) => read(data, start + i * 4) !== word >>> 0)) return false;
  write(data, start + 12, 0xac430000);
  write(data, start + 16, 0xac550004);
  write(data, start + 20, 0x03c91021);
  write(data, start + 24, 0x90430000 | frame);
  write(data, start + 28, 0x8fb501dc);
  write(data, start + 48, 0x00031100);
  write(data, start + 52, 0x00431023);
  write(data, start + 56, 0x8fa301e4);
  write(data, start + 60, 0x00021100);
  return true;
}
