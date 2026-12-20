import { readFile, readdir, rm, writeFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import JSZip from 'jszip';

const distDir = resolve(import.meta.dirname, '../dist');
const appDir = resolve(distDir, 'ootmm');
const resources = await readFile(resolve(appDir, 'resources.neu'));
const entries = await readdir(appDir, { withFileTypes: true });
const binaries = entries.filter(entry => entry.isFile() && entry.name.startsWith('ootmm-'));
if (!binaries.length)
  throw new Error('No Neutralino binaries found in ' + appDir);

for (const { name } of binaries) {
  const archive = new JSZip();
  archive.file(name, await readFile(resolve(appDir, name)), { unixPermissions: 0o100755 });
  archive.file('resources.neu', resources, { unixPermissions: 0o100644 });
  const output = name.replace(/\.exe$/, '') + '.zip';
  const bytes = await archive.generateAsync({ type: 'nodebuffer', platform: 'UNIX', compression: 'DEFLATE' });
  await writeFile(resolve(distDir, output), bytes);
  console.log('Created ' + output);
}

await rm(appDir, { recursive: true });
await rm(resolve(distDir, 'ootmm-release.zip'));
