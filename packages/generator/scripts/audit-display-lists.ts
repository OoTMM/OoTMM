import { readFileSync } from 'node:fs';
import { strict as assert } from 'node:assert';
import { Monitor } from '@ootmm/core';
import { decompressGames } from '../lib/combo/decompress';
import { FileResolver } from '../lib/combo/file-resolver';
import { prepareRomFiles } from '../lib/combo/pack';
import { Patchfile } from '../lib/combo/patch-build/patchfile';
import { compactAssets } from '../lib/combo/optimizations/assets';
import { actorEditOffset } from '../lib/combo/optimizations/actor-references';
import { objectGeometry, roomGeometry, roomReferences } from './display-lists';
import { auditPalettes } from './texture-lists';

async function main() {
  assert(process.argv[2], 'Expected a performance-enabled .ootmm patch');
  const patchfile = new Patchfile();
  await patchfile.deserialize(readFileSync(process.argv[2]));
  const monitor = new Monitor({ onLog: console.error });
  const roms = await decompressGames(monitor, {
    oot: readFileSync('../../roms/oot.z64'),
    mm: readFileSync('../../roms/mm.z64'),
  });
  const { romBuilder, optimized } = prepareRomFiles({ monitor, roms, patchfile });
  assert(optimized, 'This patch does not enable optimization');
  const bytes = await new FileResolver().fetch('n64-layouts.json');
  const { banks, edits, debugOffsets }: {
    banks: [string, number, number, number][],
    edits: Record<string, [number, number, number][]>,
    debugOffsets: Record<string, number[]>,
  } = JSON.parse(new TextDecoder().decode(bytes));
  const debug = romBuilder.fileByName('debug/warps');
  const before = new Map<string, Buffer>();
  for (const file of romBuilder.allFiles()) {
    if (file.name && file.type !== 'dummy') before.set(file.name, Buffer.from(file.data));
  }
  await compactAssets(romBuilder, console.error);
  const after = (name: string) => Buffer.from(romBuilder.fileByNameRequired(name).data);
  const stats = { rooms: 0, listVisits: 0, vertexLoads: 0, objects: 0, objectLoads: 0, paletteLoads: 0, actors: 0, edits: 0 };
  const issues: string[] = [];
  const skipped: string[] = [];
  const maxRoom = Math.max(...banks.filter(([n]) => n.includes('_room_')).map(b => b[2]));
  const refs = new Map<string, number>();
  for (const file of romBuilder.allFiles()) {
    if (!file.name || !/(\/(code|payload)$|ovl_|\.zovlx$)/.test(file.name)) continue;
    const data = Buffer.from(file.data);
    for (const { site, address } of roomReferences(data, maxRoom)) {
      if (address === 0x03060100 && data.readUInt32BE(site + 4) === 0x00431024) continue;
      refs.set(file.name + '+' + site.toString(16), address);
    }
  }
  const references = Object.fromEntries([...refs].map(([k, v]) => [k, '0x' + v.toString(16)]));
  const take = (site: string) => {
    const address = refs.get(site);
    assert(address, 'missing external reference ' + site);
    refs.delete(site);
    return address;
  };

  for (const [name, archive, original, compact] of banks) {
    const target = archive ? 'foreign/' + name : name;
    const src = before.get(name);
    const file = romBuilder.fileByName(target);
    if (!src || !file || src.length !== original || file.data.length !== compact) {
      skipped.push(target);
      continue;
    }
    const dst = Buffer.from(file.data);
    try {
      const segment = name.includes('_room_') ? 3 : name.endsWith('/gameplay_keep') ? 4 : name.includes('/gameplay_') ? 5 : 6;
      stats.paletteLoads += auditPalettes(src, dst, segment);
      if (segment === 3) {
        const field = name === 'oot/scenes/spot00_room_0';
        const trail = name === 'oot/scenes/spot16_room_0';
        const old = roomGeometry(src, field ? [0x03012b20] : trail ? [0x0300a9c8] : []);
        const next = roomGeometry(dst, field ? [take('oot/code+75814')] : trail ? [take('oot/code+76f30')] : []);
        assert.deepEqual(next.geometry, old.geometry, 'room geometry changed');
        if (name === 'oot/scenes/ddan_boss_room_1') {
          const texture = dst.readUInt32BE(0x1aac);
          const start = texture & 0xffffff;
          assert(src.subarray(0x21c8, 0x31c8).equals(dst.subarray(start, start + 0x1000)), 'lava bytes changed');
          for (const site of ['950', '34d4'])
            assert.equal(take('oot/actors/ovl_Boss_Dodongo+' + site), texture, 'stale lava writer');
        }
        stats.rooms++;
        stats.listVisits += next.lists;
        stats.vertexLoads += next.loads;
      } else {
        const next = objectGeometry(dst, segment);
        assert.deepEqual(next.batches, objectGeometry(src, segment).batches, 'object geometry changed');
        if (name === 'oot/objects/object_spot17_obj') {
          assert.equal(dst.readUInt32BE(0xb80), 0xf5800400, 'incorrect crater smoke tile');
          assert.equal(dst.readUInt32BE(0xb98), dst.readUInt32BE(0xb80), 'mismatched crater smoke tiles');
        }
        stats.objects++;
        stats.objectLoads += next.loads;
      }
    } catch (error) {
      issues.push(target + ' ' + String(error).split('\n')[0]);
    }
  }
  for (const [name, changes] of Object.entries(edits)) {
    const src = before.get(name);
    if (!src) {
      skipped.push(name);
      continue;
    }
    const dst = after(name);
    for (const [index, [offset, expected, next]] of changes.entries()) {
      const i = actorEditOffset(name, src.length, index, (debug && debugOffsets[name]?.[index]) ?? offset);
      if (src.readUInt32BE(i) !== expected || dst.readUInt32BE(i) !== next)
        issues.push(name + ' relocation at 0x' + i.toString(16));
      else stats.edits++;
    }
    stats.actors++;
  }
  for (const site of refs.keys()) issues.push('Review external room reference ' + site);
  console.log(JSON.stringify({ seed: patchfile.hash, stats, references, skipped, issues }, null, 2));
  if (issues.length || skipped.length) process.exitCode = 1;
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
