export const CUSTOM_ADDR = 0x03f80000;

export const OOT_AUDIO_RECLAIM = {
  base: 0x8018ee60,
  end: 0x801c6e60,
  nodeOverhead: 0x60,
  originalPayloadSize: 0x80000,
} as const;

export const PAYLOAD_LAYOUT = {
  oot: {
    vrom: 0xf0000000,
    vram: 0x80400000,
    maxSize: OOT_AUDIO_RECLAIM.originalPayloadSize + OOT_AUDIO_RECLAIM.end - OOT_AUDIO_RECLAIM.base - OOT_AUDIO_RECLAIM.nodeOverhead,
    itemNamesVrom: 0xf00c0000,
    itemNamesMaxSize: 0x40000,
  },
  mm: {
    vrom: 0xf0100000,
    vram: 0x80700000,
    maxSize: 0x80000,
    itemNamesVrom: 0xf0180000,
    itemNamesMaxSize: 0x80000,
  },
} as const;

export const MM_OVERLAY_LOADER_SIZE = 0x530;
export const MM_OVERLAY_LOADER = 0x8077e500 - MM_OVERLAY_LOADER_SIZE;
export const MM_MASK_CACHE_SIZE = 16 * 12;
export const MM_MASK_CACHE = MM_OVERLAY_LOADER - MM_MASK_CACHE_SIZE;

export const MM_LEGACY_RUNTIME = {
  loader: MM_OVERLAY_LOADER, mask: MM_MASK_CACHE, affine: 0x8077e500,
  crc: 0x8077e8c0, floor: 0x8077ed00, motion: 0x8077f2c0, tiles: 0x8077f790,
} as const;

export const MM_RUNTIME = {
  loader: 0x80163000,
  affine: 0x80140970,
  crc: 0x80135000,
  floor: 0x8019d8f0,
  motion: 0x80184640,
  tiles: 0x80184b10,
  mask: 0x80185380,
} as const;

export const MM_RUNTIME_RANGES = [
  [MM_RUNTIME.motion, MM_RUNTIME.mask + MM_MASK_CACHE_SIZE - MM_RUNTIME.motion, 0x9d17617a],
  [MM_RUNTIME.floor, 0x5c0, 0xc754efdd],
  [MM_RUNTIME.loader, MM_OVERLAY_LOADER_SIZE, 0xde514d29],
  [MM_RUNTIME.crc, 0x400, 0x5c1fddb7],
  [MM_RUNTIME.affine, 0x370, 0x2ca8b3ad],
  [0x800e7310, 0x050, 0xb7e1ca01],
  [0x800e7c6c, 0x13c, 0x099f684b],
  [0x800f4c14, 0x20c, 0xc4775073],
  [0x801748a8, 0x198, 0x28f2680f],
  [0x80144a9c, 0x3dc, 0x9a596713],
  [0x800e2748, 0x0d4, 0x338e8aa2],
  [0x800e652c, 0x128, 0xdc23ac51],
  [0x800e263c, 0x104, 0xde71daab],
  [0x800e2560, 0x0d4, 0xee58f98f],
  [0x800e665c, 0x0c8, 0x74d396b8],
  [0x800e2824, 0x104, 0x8e74011f],
  [0x800c0e7c, 0x280, 0x5b2aed7b],
  [0x80139a08, 0x210, 0x08cd084f],
  [0x80135448, 0x480, 0x7b3905b7],
  [0x8017fee4, 0x1e8, 0x338b158f],
] as const;

type GameConfig = {
  crc32: readonly number[];
  dmaAddr: number;
  dmaCount: number;
  actorsOvlAddr: number;
  actorsOvlCount: number;
  effectsSsOvlAddr: number;
  effectsSsOvlCount: number;
  gamestatesOvlAddr: number;
  objectTableAddr: number;
  objectCount: number;
};

export const CONFIG_OOT: GameConfig = {
  //sha256: ["d38fd6ff19daf05320b3c23f9adc119b017408686e12aaf32f313a7582b020af", "c916ab315fbe82a22169bff13d6b866e9fddc907461eb6b0a227b82acdf5b506"],
  crc32: [0xcd16c529, 0xd423e8b0],
  dmaAddr: 0x7430,
  dmaCount: 1510,
  actorsOvlAddr: 0xb5e490,
  actorsOvlCount: 471,
  effectsSsOvlAddr: 0xB5DBA0,
  effectsSsOvlCount: 37,
  gamestatesOvlAddr: 0xb672a0,
  objectTableAddr: 0xb6ef58,
  objectCount: 0x192,
};

export const CONFIG_MM: GameConfig = {
  //sha256: ["efb1365b3ae362604514c0f9a1a2d11f5dc8688ba5be660a37debf5e3be43f2b"],
  crc32: [0xb428d8a7],
  dmaAddr: 0x1a500,
  dmaCount: 1552,
  actorsOvlAddr: 0xc45510,
  actorsOvlCount: 690,
  effectsSsOvlAddr: 0xc449e0,
  effectsSsOvlCount: 0x27,
  gamestatesOvlAddr: 0xc53e50,
  objectTableAddr: 0xc58c80,
  objectCount: 0x283,
};

export const CONFIG = {
  oot: CONFIG_OOT,
  mm: CONFIG_MM,
};
