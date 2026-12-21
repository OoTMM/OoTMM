import { bufReadU32BE as read, bufWriteU32BE as write } from '../util/buffer';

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

export function rebindOotActorHelpers(data: Uint8Array) {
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
