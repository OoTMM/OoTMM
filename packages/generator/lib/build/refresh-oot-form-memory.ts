import { promises as fs } from 'node:fs';
import path from 'node:path';

const align16 = (n: number) => Math.ceil(n / 16) * 16;
const charge = (n: number) => n ? align16(n) + 48 : 0;

async function readOverlay(binDir: string, name: string, id: number) {
  const file = path.join('ovl', 'oot', `oot_ovl_${name}.zovlx`);
  const raw = await fs.readFile(path.join(binDir, file));
  if (raw.length < 64)
    throw new Error(`Invalid form overlay header: ${file}`);

  const start = raw.readUInt32BE(0), end = raw.readUInt32BE(4);
  const kind = raw.readUInt32BE(8), actor = raw.readUInt32BE(12);
  const profile = raw.readUInt32BE(16) - start;
  const data = raw.subarray(64);
  if (kind !== 1 || actor !== id || end <= start ||
      profile < 0 || profile % 4 || profile + 32 > data.length || data.readUInt16BE(profile) !== id)
    throw new Error(`Invalid form actor profile: ${file}`);

  const instance = data.readUInt32BE(profile + 12);
  if (!instance || instance > 0xffff)
    throw new Error(`Invalid form actor instance: ${file}`);

  return { memory: align16(Math.max(end - start, data.length)), instance };
}

export async function refreshOotFormMemory(binDir: string, factsPath: string, checkOnly = false) {
  const original = await fs.readFile(factsPath, 'utf8');
  const bankRows = /(\{\s*name:\s*'([^']+)'\s*,\s*bytes:\s*)(\d+)(\s*\})/g;
  const actorRows = /(\{\s*name:\s*'([^']+)'\s*,\s*id:\s*(0x[\da-fA-F]+|\d+)\s*,\s*overlay:\s*)(\d+)(\s*,\s*instance:\s*)(\d+)(\s*\})/g;
  const banks = [...original.matchAll(bankRows)];
  const actors = [...original.matchAll(actorRows)];
  const bankNames = ['Deku', 'Goron', 'Zora', 'Fierce_Deity'];
  const actorIds = new Map([
    ['Form_Strike', 0x7e], ['Form_Transform_Fx', 0x83], ['Deku_Bubble', 0x79],
    ['En_M_Fire1', 0x56], ['Goron_Impact', 0xa0], ['Zora_Fin', 0x7a],
    ['Sword_Beam', 0x7f], ['Deku_Flower', 0x7b],
  ]);

  if (banks.length !== bankNames.length || banks.some((row, i) => row[2] !== bankNames[i]))
    throw new Error('Unexpected OOT_FORM_BANKS layout');
  if (actors.length !== actorIds.size || new Set(actors.map(row => row[2])).size !== actorIds.size ||
      actors.some(row => actorIds.get(row[2]) !== Number(row[3])))
    throw new Error('Unexpected OOT_FORM_ACTORS layout');

  const bankBounds = new Map<string, number>();
  const actorBounds = new Map<string, { memory: number; instance: number }>();
  let strikeInstance = 0;

  for (const [, , name, oldBytes] of banks) {
    const cost = await readOverlay(binDir, `Form_Strike_${name}`, actorIds.get('Form_Strike')!);
    const bytes = Math.max(Number(oldBytes), cost.memory);
    bankBounds.set(name, bytes);
    strikeInstance = Math.max(strikeInstance, cost.instance);
    if (bytes !== Number(oldBytes))
      console.log(`OoT form bank: ${name}: ${oldBytes} -> ${bytes}`);
  }

  for (const [, , name, id, oldOverlay, , oldInstance] of actors) {
    if (name === 'En_M_Fire1')
      continue;

    if (name === 'Form_Strike' && Number(oldOverlay) !== 0)
      throw new Error('Unexpected Form_Strike overlay charge');
    const cost = name === 'Form_Strike'
      ? { memory: 0, instance: strikeInstance }
      : await readOverlay(binDir, name, Number(id));
    const memory = Math.max(Number(oldOverlay), cost.memory);
    const instance = Math.max(Number(oldInstance), cost.instance);
    if (charge(memory) > 0xffff || charge(instance) > 0xffff)
      throw new Error(`OoT form actor reserve exceeds uint16: ${name}`);
    actorBounds.set(name, { memory, instance });
    if (memory !== Number(oldOverlay) || instance !== Number(oldInstance))
      console.log(`OoT form actor: ${name}: ${oldOverlay}/${oldInstance} -> ${memory}/${instance}`);
  }

  const updated = original
    .replace(bankRows, (_row, prefix: string, name: string, _bytes: string, suffix: string) =>
      `${prefix}${bankBounds.get(name)!}${suffix}`)
    .replace(actorRows, (row, prefix: string, name: string, _id: string, _overlay: string, separator: string,
      _instance: string, suffix: string) => {
      const bound = actorBounds.get(name);
      return bound ? `${prefix}${bound.memory}${separator}${bound.instance}${suffix}` : row;
    });

  if (updated !== original) {
    if (checkOnly)
      throw new Error('OoT form memory facts are stale. Run the generator build locally and commit packages/core/src/oot-form-memory.ts');
    await fs.writeFile(factsPath, updated);
    console.log('Refreshed oot-form-memory.ts; review and commit the changes.');
  }
  console.log(`Checked ${bankBounds.size} OoT form bank and ${actorBounds.size - 1} custom form actor overlay memory bounds.`);
}
