import { buildRuntime } from './build/runtime';
import { promises as fs } from 'fs';
import path from 'path';
import { sync as globSync } from 'glob';
import JSZip from 'jszip';
import childProcess from 'child_process';
import { Monitor } from '@ootmm/core';
import { ENEMY_ACTOR_CATALOG } from '@ootmm/data';

import { codegen as comboCodegen } from './combo/codegen';
import { customAssetsKeep, customFiles, custom } from './combo/custom';
import { cosmeticsAssets } from './combo/cosmetics';
import { decompressGames } from './combo/decompress';
import { Patchfile } from './combo/patch-build/patchfile';
import { CodeGen } from './combo/util/codegen';
import { CONFIG, MM_STATIC_LIMIT, PAYLOAD_LAYOUT } from './combo/config';

import { setupAssetsMap } from './build/build-assets-map';
import { refreshEnemyMemory } from './build/refresh-enemy-memory';
import { refreshOotFormMemory } from './build/refresh-oot-form-memory';

const env = process.env.NODE_ENV || 'development';
const isProd = (env === 'production');

const DIR_OOTMM_DATA_DIST = path.resolve(import.meta.dirname, '..', 'node_modules', '@ootmm', 'data', 'dist');

async function runCommand(cmd: string, args: string[]) {
  return new Promise((resolve, reject) => {
    const proc = childProcess.spawn(cmd, args, { stdio: 'inherit' });
    proc.on('close', (code) => {
      if (code === 0) {
        resolve(null);
      } else {
        reject(new Error(`${cmd} exited with code ${code}`));
      }
    });
  });
}

export async function buildNative(optimized = false) {
  const cmakeBuildType = isProd ? 'Release' : 'Debug';

  /* Resolve paths */
  const root = path.resolve(import.meta.dirname, '..', 'build');
  const installDir = optimized ? path.join(root, 'optimized') : root;
  const buildDir = path.join(installDir, 'tree', cmakeBuildType);
  const sourceDir = path.resolve(import.meta.dirname, '..');
  const binDir = path.resolve(installDir, 'bin');
  const ovlDir = path.resolve(binDir, 'ovl');

  /* Remove old overlays */
  await fs.rm(ovlDir, { recursive: true, force: true });

  /* Make directories */
  await fs.mkdir(buildDir, { recursive: true });
  await fs.mkdir(installDir, { recursive: true });

  /* Build and install with CMake */
  await runCommand('cmake', ['-B', buildDir, '-S', sourceDir, '-G', 'Ninja', `-DCMAKE_BUILD_TYPE=${cmakeBuildType}`,
    `-DOOTMM_OPTIMIZATIONS=${optimized ? "ON" : "OFF"}`]);
  await runCommand('cmake', ['--build', buildDir]);
  await runCommand('cmake', ['--install', buildDir, '--prefix', installDir]);

  for (const game of ['oot', 'mm'] as const) {
    const { size } = await fs.stat(path.join(binDir, `${game}_payload.bin`));
    const limit = optimized && game === 'mm' ? MM_STATIC_LIMIT : PAYLOAD_LAYOUT[game].maxSize;
    if (size > limit)
      throw new Error(`${game} payload exceeds its RAM limit by ${size - limit} bytes`);
  }
  if (!optimized)
    return binDir;

  const cache = await fs.readFile(path.join(buildDir, 'CMakeCache.txt'), 'utf8');
  const compiler = /^CMAKE_C_COMPILER:[^=]+=(.+)$/m.exec(cache)?.[1]?.trim();
  if (!compiler)
    throw new Error('Cannot locate the N64 compiler selected by CMake');
  buildRuntime(compiler, buildDir, binDir);
  return binDir;
}

function readFileUint8(path: string): Promise<Uint8Array> {
  return fs.readFile(path).then((x) => new Uint8Array(x.buffer, x.byteOffset, x.byteLength));
}

async function codegenCustomAssets(monitor: Monitor) {
  /* We can't run that during CI because it requires the ROMs */
  if (process.env.CI)
    return;

  const [oot, mm] = await Promise.all([
    readFileUint8('../../roms/oot.z64'),
    readFileUint8('../../roms/mm.z64'),
  ]);

  const roms = await decompressGames(monitor, { oot, mm });
  const pullsPlayer = ENEMY_ACTOR_CATALOG.filter(({ game, actorId }) => {
    const rom = roms[game].rom;
    const view = new DataView(rom.buffer, rom.byteOffset, rom.byteLength);
    const entry = CONFIG[game].actorsOvlAddr + actorId * 32;
    const start = view.getUint32(entry);
    const profile = start + view.getUint32(entry + 20) - view.getUint32(entry + 8);
    return start && profile >= start && profile + 8 <= view.getUint32(entry + 4) &&
      (view.getUint32(profile + 4) & (1 << 10));
  }).map(({ game, actorId }) => `  '${game}/${actorId}',`);
  const flags = `export const HOOKSHOT_PULLS_PLAYER = new Set([\n${pullsPlayer.join('\n')}\n]);\n`;
  const flagsPath = path.resolve(import.meta.dirname, '../../core/src/enemy-hookshot-data.ts');
  if (await fs.readFile(flagsPath, 'utf8') !== flags)
    await fs.writeFile(flagsPath, flags);
  const customDefines = await custom(monitor, roms, new Patchfile());
  await custom(monitor, roms, new Patchfile(), true);
  const cg = new CodeGen('build/include/custom.h', 'CUSTOM_H');
  for (const [key, value] of customDefines) {
    cg.define(key, value);
  }
  await cg.emit();
}

async function copyFiles(dir: string, pattern: string, zip: JSZip) {
  const matches = globSync(pattern, { cwd: dir });
  for (const filename of matches) {
    const data = await fs.readFile(path.join(dir, filename));
    zip.file(filename, data);
  }
}

async function build() {
  const dummyMonitor = new Monitor({});

  await Promise.all([
    codegenCustomAssets(dummyMonitor),
    comboCodegen(dummyMonitor),
    cosmeticsAssets(),
    setupAssetsMap(),
  ]);

  const zip = new JSZip();
  for (const optimized of [false, true]) {
    const bin = await buildNative(optimized);
    await refreshEnemyMemory(bin, path.resolve(import.meta.dirname, '../../core/src/enemy-memory-data.ts'), !!process.env.CI);
    await refreshOotFormMemory(bin, path.resolve(import.meta.dirname, '../../core/src/oot-form-memory.ts'), !!process.env.CI);
    const folder = optimized ? zip.folder('optimized')! : zip;
    const files = globSync('**/*', { cwd: bin, nodir: true });
    for (const file of files) {
      if (optimized || file !== 'runtime.json')
        folder.file(file, await fs.readFile(path.join(bin, file)));
    }
  }

  /* Add the extra assets */
  await customAssetsKeep();
  await customFiles();
  zip.file("n64-layouts.json", await fs.readFile("optimizations/layouts.json"));

  for (const basePath of ["build/assets", "data/static"]) {
    const matches = globSync(['**/*.bin', '**/*.zobj'], { cwd: basePath });
    for (const filename of matches) {
      const data = await fs.readFile(path.join(basePath, filename));
      zip.file(filename, data);
    }
  }

  await copyFiles(DIR_OOTMM_DATA_DIST, 'manifests/**/*.json', zip);

  /* Compress the data */
  const zipBuf = await zip.generateAsync({ type: 'uint8array', compression: 'DEFLATE', compressionOptions: { level: 9 } });
  await fs.mkdir('dist', { recursive: true });
  await fs.writeFile('dist/data.zip', zipBuf);
}

build().catch((err) => {
  console.error(err);
  process.exit(1);
});
