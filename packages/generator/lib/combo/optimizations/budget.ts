import { ENEMY_MEMORY_POLICY } from '@ootmm/core';
import type { Game } from '@ootmm/data';
import type { RomBuilder } from '../rom-builder';
import { bufReadU16BE as half, bufReadU32BE as read, bufWriteU16BE as putHalf, bufWriteU32BE as write } from '../util/buffer';

class UnknownLayout extends Error {}
function requireLayout(ok: unknown): asserts ok {
  if (!ok) throw new UnknownLayout();
}

function ootPauseBytes(builder: RomBuilder, scene: number) {
  const size = (name: string) => builder.fileByNameRequired('oot/' + name).data.length;
  const dungeon = scene <= 0x09 || (scene >= 0x11 && scene <= 0x18);
  const map = size(dungeon ? 'icon_item_dungeon_static' : 'icon_item_field_static');
  const icons = size('icon_item_static') + size('icon_item_24_static') + size('icon_item_nes_static');
  const playerPixels = 64 * 112;
  const player = playerPixels * 2 + 0x5000 + 0x90;
  const names = 0x400 + 0xa00;
  const padding = 0x30;
  return padding + player + icons + map + names + playerPixels;
}

export function reserveMmPauseSpace(builder: RomBuilder) {
  const table = builder.fileByName('mm/object-buffer-budgets')?.data;
  if (!table || table.length !== 114 * 16 || read(table, 0) !== 0x4f424d31 || read(table, 4) !== 1) return;
  const code = builder.fileByNameRequired('mm/code').data;
  const modelSize = (id: number) => {
    const off = 0xc58c80 - 0xb3c000 + id * 8;
    return (read(code, off + 4) - read(code, off) + 15) & ~15;
  };
  const adult = builder.fileByName('custom/mm_adult_link_runtime') ?? builder.fileByNameRequired('custom/mm_adult_link');
  const player = Math.max((adult.data.length + 15) & ~15, ...[0x10, 0x11, 0x14c, 0x14d, 0x154, 0x192].map(modelSize));
  const horse = modelSize(0x7d);
  for (let p = 16; p < table.length; p += 16) {
    const base = read(table, p);
    if (!base || read(table, p + 12) !== 1) continue;
    const players = read(table, p + 4);
    const horses = read(table, p + 8) & 0x7fffffff;
    const minimum = ENEMY_MEMORY_POLICY.mmPauseBytes - players * player - horses * horse - 0x1000;
    if (base < minimum) write(table, p, minimum);
  }
}

function header(data: Uint8Array, segment: number, setup: number, payload: Uint8Array, mm: boolean) {
  const rooms: [number, number][] = [];
  const ids: number[] = [];
  let keep = 0, players = 0, horse = false, pos = 0;

  function local(pointer: number, size: number) {
    const off = pointer & 0xffffff;
    requireLayout((pointer >>> 24) === segment && off + size <= data.length);
    return off;
  }

  function list(pointer: number, size: number) {
    if ((pointer >>> 24) === segment) return data.subarray(local(pointer, size));
    const off = (pointer & 0x1fffffff) - (mm ? 0x700000 : 0x400000);
    requireLayout(off >= 0 && off + size <= payload.length);
    return payload.subarray(off);
  }

  for (let step = 0; step < 96 && pos + 8 <= data.length; step++) {
    const op = data[pos], count = data[pos + 1], ptr = read(data, pos + 4);
    if (op === 0x14) return { rooms, ids, keep, players, horse, end: pos };
    if (op === 0x18 && ptr && setup) {
      requireLayout(step === 0);
      const offset = local(ptr, setup * 4);
      let next = read(data, offset + (setup - 1) * 4);
      if (!next && !mm && setup === 3) next = read(data, offset + 4);
      if (next) {
        pos = local(next, 8);
        continue;
      }
    }
    if (op === 4 && count) {
      requireLayout(segment === 2 && rooms.length === 0);
      const offset = local(ptr, count * 8);
      for (let i = 0; i < count; i++) {
        const p = offset + i * 8;
        rooms.push([read(data, p), read(data, p + 4)]);
      }
    }
    if (op === 7) {
      requireLayout(segment === 2 && !keep);
      keep = ptr;
    }
    if (op === 0) {
      requireLayout(segment === 2);
      players++;
    }
    if (op === 11 && count) {
      requireLayout(segment === 3 && count <= 35 && !ids.length);
      const objects = list(ptr, count * 2);
      for (let i = 0; i < count; i++) ids.push(half(objects, i * 2));
    }
    if (op === 1 && count && mm) {
      const actors = list(ptr, count * 16);
      for (let i = 0; i < count; i++) horse ||= (half(actors, i * 16) & 0xfff) === 0xd;
    }
    pos += 8;
  }
  throw new UnknownLayout();
}

export function budgetObjects(builder: RomBuilder, game: Game) {
  const mm = game === 'mm';
  const code = builder.fileByNameRequired(game + '/code').data;
  const payload = builder.fileByNameRequired(game + '/payload').data;
  const files = new Map(builder.allFiles().filter(f => f.game === game).map(f => [f.vaddr!, f]));
  const table = builder.fileByName('mm/object-buffer-budgets')?.data;
  const config = !mm && builder.allFiles().find(f => f.vaddr === 0xf0200000)?.data;
  if (mm && (!table || table.length !== 114 * 16 || read(table, 0) !== 0x4f424d31 || read(table, 4) !== 1)) return 0;

  function size(id: number) {
    requireLayout(id > 0 && id < (mm ? 0x283 : 0x192));
    const off = (mm ? 0xc58c80 - 0xb3c000 : 0xb6ef58 - 0xa87000) + id * 8;
    const v = read(code, off);
    const n = read(code, off + 4) - v;
    requireLayout(n > 0 && files.get(v)?.data.length === n);
    return (n + 15) & ~15;
  }

  function mqRoomBytes(scene: number) {
    const dungeon = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 13].indexOf(scene);
    if (dungeon < 0) return 0;
    const mqOffset = 0x98;
    requireLayout(config && config.length >= mqOffset + 4);
    if (!(read(config, mqOffset) & (1 << dungeon))) return 0;

    const rooms = builder.fileByName('custom/mq_rooms')?.data;
    requireLayout(rooms && rooms.length >= 0x20);
    const directoryEnd = (read(rooms, 0) + 1) * 0x20;
    requireLayout(directoryEnd <= rooms.length);
    let high = 0;
    for (let p = 0x20; p < directoryEnd; p += 0x20) {
      if (rooms[p + 8] !== dungeon) continue;
      const start = read(rooms, p + 4), length = read(rooms, p);
      const count = half(rooms, p + 14), offset = half(rooms, p + 16);
      if (!count) continue;
      requireLayout(start >= directoryEnd && start + length <= rooms.length);
      requireLayout(count <= 15 && offset + count * 2 <= length);
      let cost = 0;
      for (let i = 0; i < count; i++) cost += size(half(rooms, start + offset + i * 2));
      high = Math.max(high, cost);
    }
    return high;
  }

  function requirements(data: Uint8Array, layer: number, mqBytes = 0) {
    const scene = header(data, 2, layer, payload, mm);
    requireLayout(scene.players === 1 && scene.rooms.length);
    const base = size(1) + (scene.keep ? size(scene.keep) : 0);
    let high = mqBytes, slots = 0, horse = false, forms = 0;
    for (const [start, end] of scene.rooms) {
      const room = files.get(start);
      requireLayout(room && room.name?.includes('_room_') && room.data.length === end - start);
      const info = header(room.data, 3, layer, payload, mm);
      let cost = 0, extra = 0;
      for (const id of info.ids) {
        if (mm && [0x10, 0x11, 0x14c, 0x14d, 0x154].includes(id)) extra++;
        else cost += size(id);
      }
      forms = Math.max(forms, extra);
      high = Math.max(high, cost);
      slots = Math.max(slots, info.ids.length + 2 + Number(!!scene.keep));
      horse ||= info.horse || info.ids.includes(0x7d);
    }
    requireLayout(slots <= (mm ? 35 : 19));
    return { fixed: base + high, slots, horse, forms, end: scene.end };
  }

  let updated = 0;
  for (let id = 0; id < (mm ? 113 : 101); id++) {
    const off = mm ? 0xc5a1e0 - 0xb3c000 + id * 16 : 0xb71440 - 0xa87000 + id * 20;
    const start = read(code, off);
    const scene = files.get(start);
    if (!start || !scene?.name?.includes('_scene') || scene.data.length !== read(code, off + 4) - start) continue;
    const data = scene.data;
    try {
      if (mm && table) {
        const { fixed, slots, horse, forms } = requirements(data, 0);
        const reserve = horse || [0x35, 0x6a, 0x41, 0x42].includes(id) ? 1 :
          [0x2d, 0x40, 0x45, 0, 0x37, 0x38, 0x22, 0x53, 0x1c].includes(id) ? 0x80000000 : 0;
        requireLayout(slots + Number(!!reserve) <= 35);
        const p = 16 + id * 16;
        const known = read(table, p + 12) === 1;
        const base = fixed + (known ? 0 : 8192);
        if (known && (base > read(table, p) || 1 + forms > read(table, p + 4))) continue;
        [base, 1 + forms, reserve, 1].forEach((v, j) => write(table, p + j * 4, v));
      } else {
        const cap = id === 0x4f ? 1150 : [0x17, 0x44, 0x19].includes(id) ? 1050 : 1000;
        const mqBytes = mqRoomBytes(id);
        const layers = [0, 1, 2, 3].map(layer => requirements(data, layer, mqBytes));
        const pauseKiB = Math.ceil(ootPauseBytes(builder, id) / 1024);
        const rates = layers.map(({ fixed }) => {
          const gameplayKiB = Math.ceil(fixed / 1024) + 8;
          return Math.max(0, cap - Math.max(gameplayKiB, pauseKiB));
        });
        const min = Math.min(...rates), end = layers[0].end;
        requireLayout(end >= 72 && end <= 104 && Math.max(...rates) - min <= 255);
        requireLayout(read(data, end) === 0x14000000 && read(data, end + 4) === 0);
        for (let p = 72; p < end; p += 8) requireLayout(half(data, p) !== 0x1480 + id);
        putHalf(data, end, 0x1480 + id);
        putHalf(data, end + 2, min);
        data.set(rates.map(n => n - min), end + 4);
      }
      updated++;
    } catch (error) {
      if (!(error instanceof UnknownLayout)) throw error;
    }
  }
  return updated;
}
