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
export const MM_STATIC_LIMIT = MM_MASK_CACHE - PAYLOAD_LAYOUT.mm.vram;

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
