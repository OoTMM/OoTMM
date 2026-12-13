import { equipmentFileRules, equipmentTargetOwners, type EquipmentRule, type EquipmentGame } from '@ootmm/core';
import { inspectEquipmentInput, stripEquipmentConfig, type EquipmentFileConfig } from '@ootmm/generator';

export { equipmentTargetOptions as targetsForItem, type EquipmentGame } from '@ootmm/core';
export type EquipmentInspection = Awaited<ReturnType<typeof inspectEquipmentInput>>;

const encoder = new TextEncoder();
const CONFIG_MAGIC = encoder.encode('OOTMMEQCFG1');

export async function inspectEquipmentFile(file: File): Promise<EquipmentInspection> {
  return inspectEquipmentInput(new Uint8Array(await file.arrayBuffer()));
}

export async function equipmentFromPlayerModel(file: File, game: EquipmentGame) {
  const { data: raw } = stripEquipmentConfig(new Uint8Array(await file.arrayBuffer()));
  const { items } = await inspectEquipmentInput(raw);
  if (!items.length)
    return null;
  return {
    file: writeEquipmentConfig(file, raw, game, equipmentFileRules(items, new Map())),
    async matches(other: File) {
      if (other.name !== file.name || other.size < raw.length)
        return false;
      const existing = stripEquipmentConfig(new Uint8Array(await other.arrayBuffer())).data;
      return existing.length === raw.length && raw.every((value, i) => existing[i] === value);
    },
  };
}

export async function configureEquipmentFile(file: File, game: EquipmentGame, rules?: EquipmentRule[]) {
  const bytes = new Uint8Array(await file.arrayBuffer());
  const { data, config } = stripEquipmentConfig(bytes);
  const { items } = await inspectEquipmentInput(data);
  if (!items.length)
    throw new Error(`${file.name} contains no supported equipment`);
  const owners = equipmentTargetOwners(items, game, rules ?? (config?.game === game ? config.rules : undefined));
  return writeEquipmentConfig(file, data, game, equipmentFileRules(items, owners));
}

function writeEquipmentConfig(file: File, raw: Uint8Array, game: EquipmentGame, rules: EquipmentRule[]) {
  const config: EquipmentFileConfig = { version: 1, game, rules };
  const json = encoder.encode(JSON.stringify(config));
  const out = new Uint8Array(raw.length + json.length + 4 + CONFIG_MAGIC.length);
  out.set(raw, 0);
  out.set(json, raw.length);
  new DataView(out.buffer).setUint32(raw.length + json.length, json.length);
  out.set(CONFIG_MAGIC, raw.length + json.length + 4);
  return new File([out], file.name, { type: file.type, lastModified: file.lastModified });
}
