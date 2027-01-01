import { MM_ROOM_OVERLAPS, OOT_ROOM_OVERLAPS, ROOM_LINKS, ROOM_BUFFER_SIZES } from './enemy-room-overlap-data';

type RoomOverlaps = typeof MM_ROOM_OVERLAPS;
type Links = Record<number, number[][]>;
type Sizes = Record<number, number[]>;

const ootBases: Record<number, number> = {
  0: 0x1000, 1: 0x1004, 2: 0x1028, 3: 0x1169, 4: 0x1165, 5: 0x1010,
  6: 0x1082, 7: 0x1037, 8: 0x1098, 9: 0x1088, 10: 0x141b, 11: 0x1008,
  13: 0x1467, 16: 0x1063, 65: 0x102d, 76: 0x104f, 0x55: 0x1286, 0x5b: 0x111e,
};
const mmBases: Record<number, number> = {
  0x0c: 0x20a, 0x10: 0x206, 0x12: 0x200, 0x16: 0x226, 0x18: 0x22a,
  0x1a: 0x22e, 0x1b: 0x230, 0x1d: 0x234, 0x21: 0x23c, 0x23: 0x240,
  0x27: 0x248, 0x28: 0x24a, 0x2a: 0x24e, 0x3f: 0x278, 0x49: 0x28c,
  0x4b: 0x290, 0x4f: 0x298, 0x56: 0x2a6, 0x60: 0x2ba, 0x61: 0x2bc, 0x64: 0x2c2, 0x66: 0x2c6,
};

export function enemyPhysicalRoom(game: 'oot' | 'mm', scene: number, room: number, mq = false) {
  const base = (game === 'oot' ? ootBases : mmBases)[scene];
  if (base === undefined) return;
  return ((base + (mq && game === 'oot' ? 0x1000 : 0)) << 8) | room;
}

function transitionKey(base: number, data: DataView, slot: number, index: number) {
  const actor = data.getUint16(slot + 4);
  if (base < 0x1000 && actor === 0x100)
    index = Math.min(index, data.getUint16(slot + 14) >>> 10);
  else if (!(base < 0x1000 ? [5, 0x18, 0x1e] : [9, 0x23, 0x2e]).includes(actor))
    return 0;
  return (base << 8) | (index << 1);
}

const EXTRA_SETUPS: Record<number, number> = {
  0x2036000: 3, 0x2249000: 1, 0x263b000: 1, 0x265e000: 1,
  0x26bf000: 1, 0x26fc000: 1, 0x2778000: 1, 0x2879000: 2,
  0x2bfe000: 1, 0x2c09000: 1, 0x2da7000: 1, 0x2e1d000: 1,
};

function readRoomOverlaps(rom: Uint8Array, game: 'OoT' | 'MM', links: Links, sizes: Sizes): RoomOverlaps {
  const data = new DataView(rom.buffer, rom.byteOffset, rom.byteLength);
  const result: RoomOverlaps = {};
  const oot = game === 'OoT';
  for (let scene = 0; scene < (oot ? 101 : 113); scene++) {
    const entry = oot ? 0xb71440 + scene * 0x14 : 0xc5a1e0 + scene * 16;
    const start = data.getUint32(entry);
    const end = data.getUint32(entry + 4);
    if (!start && !end)
      continue;
    const bounds = (at: number, size: number) => {
      if (at < start || at + size > end || end > rom.length)
        throw Error(`Invalid ${game} scene ${scene} topology range`);
    };
    const pointer = (at: number) => {
      bounds(at, 4);
      const ptr = data.getUint32(at);
      if (ptr >>> 24 !== 2)
        throw Error(`Invalid ${game} scene ${scene} topology segment`);
      const address = start + (ptr & 0xffffff);
      bounds(address, 0);
      return address;
    };
    let rooms = 0;
    const pairs = new Set<string>();
    const base = (oot ? ootBases : mmBases)[scene];
    const transitions = new Set<string>();
    let profile: string | undefined;
    for (let setup = 0; setup <= (oot ? 3 : EXTRA_SETUPS[start] ?? 0); setup++) {
      let roomCount = 0;
      let bytes: number[] = [];
      const edges: number[][] = [];
      const read = (header: number, depth = 0) => {
        if (depth > 1)
          throw Error(`Recursive ${game} alternate scene header`);
        for (let n = 0, at = header; n < 256; n++, at += 8) {
          bounds(at, 8);
          const command = rom[at];
          if (command === 0x14)
            return;
          if (command === 0x18 && setup && data.getUint32(at + 4)) {
            const alt = pointer(at + 4) + (setup - 1) * 4;
            bounds(alt, 4);
            if (data.getUint32(alt)) {
              read(pointer(alt), depth + 1);
              return;
            }
          }
          if (command === 4) {
            const list = pointer(at + 4);
            roomCount = rom[at + 1];
            bounds(list, roomCount * 8);
            if (base) {
              bytes = Array.from({ length: roomCount }, (_, i) => {
                const offset = list + i * 8;
                const size = data.getUint32(offset + 4) - data.getUint32(offset);
                if (size <= 0 || size > rom.length)
                  throw Error(`${game} scene ${scene}: invalid room size`);
                return size;
              });
            }
          }
          if (command === 0x0e) {
            const list = pointer(at + 4), count = rom[at + 1];
            bounds(list, count * 16);
            edges.length = 0;
            for (let i = 0; i < count; i++) {
              const slot = list + i * 16;
              edges.push([data.getInt8(slot), data.getInt8(slot + 2), transitionKey(base, data, slot, i)]);
            }
          }
        }
        throw Error(`Unterminated ${game} topology header`);
      };
      read(start);
      if (base) {
        const current = JSON.stringify([bytes, edges]);
        if (profile === undefined)
          sizes[base] = bytes;
        else if (profile !== current)
          delete sizes[base];
        profile = current;
      }
      rooms = Math.max(rooms, roomCount);
      for (const [a, b, key] of edges) {
        if (a < 0 || b < 0 || a === b)
          continue;
        if (a >= roomCount || b >= roomCount)
          throw Error(`${game} scene ${scene}: transition outside room list`);
        if (base)
          transitions.add([Math.min(a, b), Math.max(a, b), key].join(','));
        pairs.add(`${Math.min(a, b)},${Math.max(a, b)}`);
      }
    }
    if (base)
      links[base] = [...transitions].map(row => row.split(',').map(Number));
    result[scene] = { rooms, pairs: [...pairs].sort().map(pair => pair.split(',').map(Number)) };
  }
  return result;
}

export function readMmRoomOverlaps(rom: Uint8Array, links: Links = {}, sizes: Sizes = {}): RoomOverlaps {
  return readRoomOverlaps(rom, 'MM', links, sizes);
}

export function readOotRoomOverlaps(rom: Uint8Array, mqScenes: Uint8Array, links: Links = {}, sizes: Sizes = {}) {
  const result = readRoomOverlaps(rom, 'OoT', links, sizes);
  const seen = new Set<number>();
  const data = new DataView(mqScenes.buffer, mqScenes.byteOffset, mqScenes.byteLength);
  const entries = data.getUint32(0);
  if (entries !== 12 || (entries + 1) * 0x40 > data.byteLength)
    throw Error('Invalid MQ scene directory');
  for (let index = 1; index <= entries; index++) {
    const at = index * 0x40, dungeon = data.getUint8(at + 8);
    const scene = dungeon === 11 ? 13 : dungeon === 10 ? 11 : dungeon;
    const size = data.getUint32(at), start = data.getUint32(at + 4);
    const count = data.getUint16(at + 10), offset = data.getUint16(at + 12);
    if (dungeon > 11 || seen.has(scene) || !result[scene] || start < (entries + 1) * 0x40 ||
        start + size > data.byteLength || offset + count * 16 > size)
      throw Error('Invalid MQ scene transitions');
    seen.add(scene);
    const entry = result[scene];
    const base = ootBases[scene] + 0x1000;
    links[base] = [];
    for (let i = 0; i < count; i++) {
      const slot = start + offset + i * 16;
      const a = data.getInt8(slot), b = data.getInt8(slot + 2);
      if (a < 0 || b < 0 || a === b)
        continue;
      if (a >= entry.rooms || b >= entry.rooms)
        throw Error(`MQ scene ${scene}: transition outside room list`);
      links[base].push([Math.min(a, b), Math.max(a, b), transitionKey(base, data, slot, i)]);
      if (!roomsOverlap(entry, a, b))
        entry.pairs.push([Math.min(a, b), Math.max(a, b)]);
    }
  }
  return result;
}

function roomsOverlap(entry: RoomOverlaps[number] | undefined, first: number, second: number): boolean {
  if (first === second)
    return true;
  if (!entry || first < 0 || second < 0 || first >= entry.rooms || second >= entry.rooms)
    return true;
  const low = Math.min(first, second);
  const high = Math.max(first, second);
  return entry.pairs.some(([a, b]) => a === low && b === high);
}

export type EnemyRoomOptions = {
  enemyRoomDoors?: ReadonlySet<number>;
  ootRoomObjects?: ReadonlyMap<string, ReadonlySet<number>>;
};

function canOverlap(key: number, doors: ReadonlySet<number>) {
  return !key || !doors.has(key) || !doors.has(key ^ 1);
}

export function roomBufferSavings(game: 'oot' | 'mm', scene: number, options: EnemyRoomOptions, mq = false) {
  const doors = options.enemyRoomDoors;
  const base = game === 'oot' ? ootBases[scene] : mmBases[scene];
  const sizes = ROOM_BUFFER_SIZES[base];
  const links = ROOM_LINKS[base + (mq ? 0x1000 : 0)];
  if (!doors?.size || !sizes?.length || !links)
    return 0;
  let reserved = Math.max(...sizes);
  let original = reserved;
  for (const [a, b, key] of links) {
    const pair = sizes[a] + sizes[b];
    original = Math.max(original, pair);
    if (canOverlap(key, doors))
      reserved = Math.max(reserved, pair);
  }
  return Math.floor((original - reserved) / 16) * 16;
}

function activePairs(base: number, fallback: RoomOverlaps[number], options: EnemyRoomOptions) {
  const doors = options.enemyRoomDoors;
  const links = ROOM_LINKS[base];
  if (!doors?.size || !links || !fallback)
    return fallback;
  return { rooms: fallback.rooms, pairs: links.filter(([, , key]) => canOverlap(key, doors)) };
}

export function ootRoomOverlapStates(scene: number, rooms: readonly number[], options: EnemyRoomOptions = {}, mq = false) {
  const entry = activePairs(ootBases[scene] + (mq ? 0x1000 : 0), OOT_ROOM_OVERLAPS[scene], options);
  return rooms.flatMap((a, i) => rooms.slice(i).filter(b => roomsOverlap(entry, a, b)).map(b => [a, b] as const));
}

function verifyLinks(links: Links, sizes: Sizes) {
  for (const base of Object.keys(links)) {
    if (+base < 0x2000 && JSON.stringify(ROOM_BUFFER_SIZES[+base]) !== JSON.stringify(sizes[+base]))
      throw Error('Unexpected room allocation sizes for entrance prefix ' + (+base).toString(16));
  }
  for (const [base, rows] of Object.entries(links))
    if (JSON.stringify(ROOM_LINKS[+base]) !== JSON.stringify(rows))
      throw Error('Unexpected enemy room transitions for entrance prefix ' + (+base).toString(16));
}

export function verifyOotRoomOverlaps(rom: Uint8Array, mqScenes: Uint8Array): void {
  const links: Links = {};
  const sizes: Sizes = {};
  const actual = readOotRoomOverlaps(rom, mqScenes, links, sizes);
  verifyLinks(links, sizes);
  for (const [scene, entry] of Object.entries(actual))
    for (const [a, b] of entry.pairs)
      if (!roomsOverlap(OOT_ROOM_OVERLAPS[+scene], a, b))
        throw Error(`OoT scene ${scene}: unbudgeted room overlap ${a}/${b}`);
}

export function verifyMmRoomOverlaps(rom: Uint8Array): void {
  const links: Links = {};
  const sizes: Sizes = {};
  const actual = readMmRoomOverlaps(rom, links, sizes);
  verifyLinks(links, sizes);
  for (const [scene, entry] of Object.entries(actual))
    for (const [a, b] of entry.pairs)
      if (!roomsOverlap(MM_ROOM_OVERLAPS[+scene], a, b))
        throw Error(`MM scene ${scene}: unbudgeted room overlap ${a}/${b}`);
}

export function mmRoomOverlapStates(scene: number, maps: readonly {
  room: number;
  setup: number;
}[], options: EnemyRoomOptions = {}): {
  setup: number;
  maps: number[];
}[] {
  const entry = activePairs(mmBases[scene], MM_ROOM_OVERLAPS[scene], options);
  const rooms = [...new Set(maps.map(map => map.room))];
  const states: {
    setup: number;
    maps: number[];
  }[] = [];
  for (const setup of new Set([0, ...maps.map(map => map.setup)])) {
    const active = rooms.map(room => {
      const alternate = maps.findIndex(map => map.room === room && map.setup === setup);
      return alternate >= 0 ? alternate : maps.findIndex(map => map.room === room && map.setup === 0);
    }).filter(index => index >= 0);
    for (let a = 0; a < active.length; a++)
      for (let b = a; b < active.length; b++)
        if (roomsOverlap(entry, maps[active[a]].room, maps[active[b]].room))
          states.push({ setup, maps: a === b ? [active[a]] : [active[a], active[b]] });
  }
  return states;
}
