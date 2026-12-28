import CRC32 from 'crc-32';
import type { RomBuilder, RomFile } from '../rom-builder';
import { FileResolver } from '../file-resolver';
import { bufReadU32BE as read, bufWriteU32BE as write } from '../util/buffer';
import { actorEditOffset, rebindGomessBats, rebindObjectHelpers } from './actor-references';
import { compactBank, type Layout } from './layout';
import { rebindDeathMountainTrail, rebindDodongoLava } from './room-references';

type Layouts = { banks: Layout[], debugOffsets: Record<string, number[]>, edits: Record<string, [number, number, number][]> };

const crc = (data: Uint8Array) => CRC32.buf(data) >>> 0;

function rebindSparks(builder: RomBuilder, keep: Uint8Array) {
  const offset = keep.length - 1952;
  const base = 0x04000000 + offset;
  for (const name of ['mm/code', 'oot/payload']) {
    const data = builder.fileByNameRequired(name).data;
    let hits = 0;
    for (let i = 0; i <= data.length - 16; i += 4) {
      if (read(data, i) !== base || ![1, 2, 3].every(j => read(data, i + j * 4) === base + j * 512)) continue;
      for (let j = 1; j < 4; j++) write(data, i + j * 4, base + j * 480);
      hits++;
    }
    if (hits !== 1) throw new Error('Unknown spark table in ' + name);
  }
  const cache = builder.fileByName('oot/enemy-keep-assets')?.data;
  if (!cache) return;
  const count = read(cache, 12);
  const end = 16 + 24 * count;
  for (let i = 16; i < end; i += 24) {
    if (read(cache, i) !== 0x1001 || read(cache, i + 4) !== offset) continue;
    for (let j = 0; j < 4; j++) {
      const p = i + j * 24;
      if (read(cache, p) !== 0x1001 || read(cache, p + 4) !== offset + j * 512 ||
          read(cache, p + 8) !== 512 || read(cache, p + 20) !== 0)
        throw new Error('Unexpected spark texture cache layout');
    }
    write(cache, i + 8, 1952);
    write(cache, i + 12, crc(keep.subarray(offset)));
    write(cache, i + 16, cache.length);
    cache.copyWithin(i + 24, i + 96, end);
    cache.fill(0, end - 72, end);
    write(cache, 12, count - 3);
    return;
  }
}

function rebindObjects(builder: RomBuilder, plans: Layout[], edits: Layouts['edits'], offsets: Layouts['debugOffsets']) {
  const changed = new Map<RomFile, Uint8Array>();
  const archives = new Map<RomFile, { start: number, data: Uint8Array }>();
  const files = builder.allFiles();
  const byName = new Map(files.map(f => [f.name, f]));
  for (const plan of plans) {
    const [name, start] = plan;
    const file = byName.get(name);
    if (!file || file.type === 'dummy') return name;
    const data = compactBank(file.data, plan);
    if (!data) return name;
    if (start) {
      if (files.some(f => f.vaddr !== undefined && f.vaddr < start + data.length && f.vaddr + f.data.length > start))
        return name;
      archives.set(file, { start, data });
    } else {
      changed.set(file, data);
    }
  }
  const actors = new Map<RomFile, Uint8Array>();
  for (const [name, changes] of Object.entries(edits)) {
    const file = byName.get(name);
    if (!file || file.type === 'dummy') continue;
    const copy = new Uint8Array(file.data);
    for (const [index, [offset, expected, next]] of changes.entries()) {
      const i = actorEditOffset(name, copy.length, index, offsets[name]?.[index] ?? offset);
      if (i + 4 > copy.length || read(copy, i) !== expected) return name + ' at 0x' + i.toString(16);
      write(copy, i, next);
    }
    if (name === 'ovl/mm/mm_ovl_Standalone_Gomess.zovlx' && !rebindGomessBats(copy, 'mm')) return name;
    if (name === 'ovl/oot/oot_ovl_Native_Enemy_mm_en_death.zovlx' && !rebindGomessBats(copy, 'oot')) return name;
    actors.set(file, copy);
  }

  const hearts = changed.get(byName.get('mm/objects/object_gi_hearts')!);
  const zf = changed.get(byName.get('oot/objects/object_zf')!);
  if (!hearts || !zf || !rebindObjectHelpers(builder.fileByNameRequired('oot/payload').data,
      builder.fileByNameRequired('mm/payload').data, hearts, zf)) return 'object helpers';

  for (const game of ['oot', 'mm']) {
    const other = game === 'oot' ? 'mm' : 'oot';
    const objects = new Map(files.filter(f => f.game === game && (changed.has(f) || archives.has(f))).map(f => [f.vaddr!, f]));
    for (const foreign of [false, true]) {
      const table = builder.fileByNameRequired(foreign ? other + '/payload' : game + '/code').data;
      const mask = foreign ? 0x04000000 : 0;
      const seen = new Set<RomFile>();
      for (let i = 0; i <= table.length - 8; i += 4) {
        const v = read(table, i);
        const file = objects.get(v ^ mask);
        if (!file || !foreign && !changed.has(file) || read(table, i + 4) !== v + file.data.length) continue;
        const archive = foreign ? archives.get(file) : undefined;
        const start = archive?.start ?? v;
        const data = archive?.data ?? changed.get(file)!;
        write(table, i, start);
        write(table, i + 4, start + data.length);
        seen.add(file);
      }
      for (const file of objects.values()) {
        if (foreign ? file.name === 'oot/objects/object_st' : !changed.has(file)) continue;
        if (!seen.has(file)) throw new Error('Missing object table entry for ' + file.name);
      }
    }
  }

  rebindSparks(builder, changed.get(byName.get('mm/objects/gameplay_keep')!)!);
  for (const [file, data] of actors) {
    if (file.game === 'custom') {
      for (const manifest of files) {
        if (manifest.data.length !== 28 || !manifest.name?.startsWith('enemy/import/') ||
            read(manifest.data, 0) !== file.vaddr) continue;
        if (read(manifest.data, 4) !== data.length || read(manifest.data, 24) !== crc(file.data))
          throw new Error('Invalid enemy import metadata for ' + file.name);
        write(manifest.data, 24, crc(data));
      }
    }
    file.data = data;
  }
  for (const [file, data] of changed) {
    file.data = data;
    file.vsize = undefined;
  }
  for (const [file, { start, data }] of archives) {
    builder.addFile({ name: 'foreign/' + file.name, type: 'compressed', game: 'custom', vaddr: start, data });
  }
}

export async function compactAssets(builder: RomBuilder, log: (message: string) => void) {
  const bytes = await new FileResolver().fetch('n64-layouts.json');
  const { banks, edits, debugOffsets }: Layouts = JSON.parse(new TextDecoder().decode(bytes));
  // The Adult Mask reloads adult Epona into the child horse's persistent slot.
  // Shrinking it by 0x3c0 would overwrite the next room object on age change.
  const objects = banks.filter(([name]) => name.includes('/objects/') && name !== 'mm/objects/object_horse_link_child');
  const debug = builder.fileByName('debug/warps');
  const skipped = rebindObjects(builder, objects, edits, debug ? debugOffsets : {});
  if (skipped) log('Keeping original object layouts due to changes in ' + skipped);

  const files = builder.allFiles();
  const byName = new Map(files.map(f => [f.name, f]));
  let count = 0;
  for (const game of ['oot', 'mm']) {
    const rooms = new Map<number, { file: RomFile, data: Uint8Array }>();
    for (const plan of banks) {
      const file = byName.get(plan[0]);
      if (!file || file.game !== game || !plan[0].includes('_room_') || file.type === 'dummy') continue;
      const data = compactBank(file.data, plan);
      if (data) rooms.set(file.vaddr!, { file, data });
    }
    const referenced = new Set<number>();
    for (const scene of files) {
      if (scene.game !== game || !scene.name?.includes('/scenes/') || scene.name.includes('_room_')) continue;
      for (let i = 0; i <= scene.data.length - 8; i += 4) {
        const v = read(scene.data, i);
        const room = rooms.get(v);
        if (!room || read(scene.data, i + 4) !== v + room.file.data.length) continue;
        write(scene.data, i + 4, v + room.data.length);
        referenced.add(v);
      }
    }
    for (const v of referenced) {
      const { file, data } = rooms.get(v)!;
      if (file.name === 'oot/scenes/spot16_room_0')
        rebindDeathMountainTrail(builder.fileByNameRequired('oot/code').data, data);
      if (file.name === 'oot/scenes/ddan_boss_room_1') {
        const boss = builder.fileByNameRequired('oot/actors/ovl_Boss_Dodongo');
        if (boss.type !== 'dummy') {
          const actor = new Uint8Array(boss.data);
          rebindDodongoLava(actor, data);
          boss.data = actor;
        }
      }
      file.data = data;
      file.vsize = undefined;
      count++;
    }
  }
  const sizes = new Map<string, number>();
  if (!skipped) {
    for (const [name, archive, , after] of objects) {
      if (!archive)
        sizes.set(name, after);
    }
  }
  log(`Compacted ${skipped ? 0 : objects.length} object layouts and ${count} rooms`);
  return sizes;
}
