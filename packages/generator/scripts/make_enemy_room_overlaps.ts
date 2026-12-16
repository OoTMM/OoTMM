import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { resolve } from 'node:path';
import { readMmRoomOverlaps, readOotRoomOverlaps } from '../../core/src/enemy-room-overlap';

const root = fileURLToPath(new URL('../../../', import.meta.url));

const rom = readFileSync(process.argv[2] ?? resolve(root, '../mm/baseroms/n64-us/baserom-decompressed.z64'));
const oot = readFileSync(process.argv[3] ?? resolve(root, '../oot/baseroms/ntsc-1.0/baserom-decompressed.z64'));
const mqScenes = readFileSync(process.argv[4] ?? resolve(root, 'packages/generator/data/static/mq_scenes.bin'));
const ootData = 'export const OOT_ROOM_OVERLAPS: Record<number, { rooms: number; pairs: number[][] }> = {\n' +
  Object.entries(readOotRoomOverlaps(oot, mqScenes)).map(([scene, { rooms, pairs }]) =>
    `  ${scene}: { rooms: ${rooms}, pairs: ${JSON.stringify(pairs)} },\n`).join('') + '};\n';

const data = JSON.stringify(readMmRoomOverlaps(rom), null, 2).replace(/"(?:\\.|[^"\\])*"/g,
  value => "'" + value.slice(1, -1).replace(/\\"/g, '"').replace(/'/g, "\\'") + "'");

writeFileSync(resolve(root, 'packages/core/src/enemy-room-overlap-data.ts'),
  ootData +
  'export const MM_ROOM_OVERLAPS: Record<number, { rooms: number; pairs: number[][] }> = ' + data + ';\n');
