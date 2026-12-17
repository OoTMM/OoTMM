import path from 'node:path';
import { mkdir, writeFile } from 'node:fs/promises';
import { ENTRANCES, NPC, SCENES } from '@ootmm/data';
import { COSMETICS, Monitor, SETTINGS } from '@ootmm/core';
import { DUNGEON_CONTROL_DEFS, PRICE_RANGES } from '@ootmm/logic';

import { DRAWGI, GI } from './data';
import { PATCH_GROUP_VALUES } from './patch-build/group';
import { CONFVARS_VALUES } from './confvars';
import { CodeGen } from './util/codegen';

const ENTRANCES_DEBUG_CATEGORIES = {
  COMMON: 'Common',
  REGION: 'Region',
  DUNGEON: 'Dungeon',
  BOSS: 'Boss',
  WARP: 'Songs/Owls',
  INTERIOR: 'Interiors',
  OOT_GROTTO: 'Grottos (OoT)',
  MM_GROTTO: 'Grottos (MM)',
  SPECIAL: 'Special',
  EXTRA: 'Extra',
};

const codegenFile = async (data: {[k: string]: number}, prefix: string, filename: string, guard: string) => {
  if (!process.env.__IS_BROWSER__) {
    const cg = new CodeGen(path.resolve('build', 'include', 'combo', filename), guard);
    for (const [k, v] of Object.entries(data)) {
      cg.define(prefix + "_" + k, v);
    }
    await cg.emit();
  }
};

/* Split on <> tags and extract the inner macro */
/* TODO: Make this less ugly */
function textMacro(data: string) {
  data = `"${data}"`;
  data = data.replace(/<[^>]+>/g, (match) => {
    return `" TEXT_${match.substring(1, match.length - 1)} "`;
  });
  return data;
}

async function genGI() {
  if (process.env.__IS_BROWSER__)
    return;

  /* Header */
  const cgHeader = new CodeGen(path.resolve('build', 'include', 'combo', 'gi_data.h'), "GENERATED_GI_DATA_H");
  const nameBytes = Math.max(...Object.values(GI).map(gi => Buffer.byteLength(gi.name) + 1));
  cgHeader.define('GI_NAME_RECORD_SIZE', Math.ceil(nameBytes / 16) * 16);
  cgHeader.define('GI_NONE', 0);
  cgHeader.define('GI_COUNT', Object.keys(GI).length);
  for (const gi of Object.values(GI)) {
    cgHeader.define(`GI_${gi.id}`, gi.index);
  }
  await cgHeader.emit();

  /* Source */
  const cgSource = new CodeGen(path.resolve('build', 'src', 'common', 'gi_data.c'));
  cgSource.include('combo.h');
  cgSource.include('combo/custom.h');
  cgSource.include('combo/item.h');
  cgSource.include('combo/sr.h');
  cgSource.include('combo/notes.h');
  cgSource.raw('');
  cgSource.raw('#if defined(GAME_OOT)');
  cgSource.raw('# define X_OOT(x) x');
  cgSource.raw('# define X_MM(x) ((x) ^ MASK_FOREIGN_OBJECT)');
  cgSource.raw('#else');
  cgSource.raw('# define X_OOT(x) ((x) ^ MASK_FOREIGN_OBJECT)');
  cgSource.raw('# define X_MM(x) x');
  cgSource.raw('#endif');
  cgSource.raw('');
  cgSource.raw('const GetItem kExtendedGetItems[] = {');
  for (const gi of Object.values(GI)) {
    let fields: string[] = [];
    fields.push(gi.item);
    fields.push(`0x${gi.flags.toString(16)}`);
    fields.push(gi.draw);
    fields.push(gi.type);
    if (!gi.object) {
      fields.push('0x0000');
    } else {
      if (gi.object.type === 'custom') {
        fields.push(`CUSTOM_OBJECT_ID_${gi.object.id}`);
      } else {
        fields.push(`X_${gi.object.type.toUpperCase()}(0x${gi.object.id.toString(16)})`);
      }
    }
    cgSource.raw(`    { ${fields.join(', ')} },`);
  }
  cgSource.raw('};');
  cgSource.raw('');
  cgSource.table('kGetItemDrawGiParam', 'u8', Object.values(GI).map(gi => gi.drawParam));
  cgSource.raw('');
  const names = [...new Set(Object.values(GI).map(gi => gi.name))];
  const nameIds = new Map(names.map((name, i) => [name, i]));
  cgSource.raw('typedef struct {');
  cgSource.raw('    u16 offsets[GI_COUNT];');
  for (const [i, name] of names.entries()) {
    cgSource.raw(`    ALIGNED(2) char name${i}[sizeof(${textMacro(name)})];`);
  }
  cgSource.raw('    char padding[GI_NAME_RECORD_SIZE];');
  cgSource.raw('} ItemNameBank;');
  cgSource.raw('_Static_assert(sizeof(ItemNameBank) <= 0x10000, "Item name offsets overflow");');
  cgSource.raw('const ItemNameBank kItemNames __attribute__((section(".item_names"))) = {');
  cgSource.raw('    .offsets = {');
  for (const gi of Object.values(GI)) {
    cgSource.raw(`        offsetof(ItemNameBank, name${nameIds.get(gi.name)}),`);
  }
  cgSource.raw('    },');
  for (const name of names) {
    cgSource.raw(`    ${textMacro(name)},`);
  }
  cgSource.raw('};');
  cgSource.raw('const u8 kAddItemFuncs[] = {');
  for (const gi of Object.values(GI)) {
    cgSource.raw(`    IA_${gi.addFunc},`);
  }
  cgSource.raw('};');
  cgSource.raw('const u16 kAddItemParams[] = {');
  for (const gi of Object.values(GI)) {
    cgSource.raw(`    ${gi.addParam},`);
  }
  cgSource.raw('};');
  await cgSource.emit();
}

async function genDrawGI() {
  if (process.env.__IS_BROWSER__)
    return;

  /* Header */
  const cgHeader = new CodeGen(path.resolve('build', 'include', 'combo', 'drawgi_data.h'), "GENERATED_DRAWGI_DATA_H");
  cgHeader.define('DRAWGI_NONE', 0);
  for (const dgi of Object.values(DRAWGI)) {
    cgHeader.define(`DRAWGI_${dgi.id}`, dgi.index);
  }
  await cgHeader.emit();

  /* Source */
  const cgSource = new CodeGen(path.resolve('build', 'src', 'common', 'drawgi_data.c'));
  cgSource.include('combo.h');
  cgSource.include('combo/custom.h');
  cgSource.raw('const DrawGi kDrawGi[] = {');
  for (const dgi of Object.values(DRAWGI)) {
    cgSource.raw(`    { (void*)${dgi.func}, { ${dgi.params.join(', ')} } },`);
  }
  cgSource.raw('};');
  await cgSource.emit();
}

async function genEntrances() {
  /* Codegen header */
  const data: {[k: string]: number} = {};
  data['NONE'] = 0xffff;
  for (const [k, v] of Object.entries(ENTRANCES)) {
    data[k] = v.id;
  }
  await codegenFile(data, "ENTR", "entrances.h", "GENERATED_ENTRANCES_H");

  /* Codegen debug data */
  const debug = new CodeGen(path.resolve('build', 'src', 'common', 'entrances_debug.c'));
  debug.include('combo.h');
  debug.include('combo/debug.h');
  debug.raw('');
  debug.raw('#if defined(DEBUG)');
  const groups: Buffer[] = [];
  let offset = 0;
  debug.raw('const DebugMenuEntry kDebugMenuWarp[] = {');
  for (const [category, label] of Object.entries(ENTRANCES_DEBUG_CATEGORIES)) {
    const warps = Object.values(ENTRANCES).filter(v => v.debug?.[0] === category);
    const names = warps.map(v => Buffer.from(v.debug[1] + '\0', 'utf8'));
    let nameOffset = (warps.length + 1) * 8;
    const size = nameOffset + names.reduce((n, name) => n + name.length, 0);
    const group = Buffer.alloc(Math.ceil(size / 16) * 16);
    warps.forEach((warp, i) => {
      group.writeUInt32BE(nameOffset, i * 8);
      group.writeUInt32BE(warp.id + (warp.game === 'mm' ? 0x80000000 : 0), i * 8 + 4);
      names[i].copy(group, nameOffset);
      nameOffset += names[i].length;
    });
    debug.raw(`  { ${JSON.stringify(label)}, ${offset} },`);
    groups.push(group);
    offset += group.length;
  }
  debug.raw(`  { NULL, ${offset} },`);
  debug.raw('};');
  const maxSize = Math.max(...groups.map(group => group.length));
  debug.raw(`ALIGNED(16) DebugMenuEntry gDebugWarpEntries[${maxSize} / sizeof(DebugMenuEntry)];`);
  debug.raw('#endif');
  await debug.emit();
  await mkdir('build/assets', { recursive: true });
  await writeFile('build/assets/debug_warps.bin', Buffer.concat(groups));
}

async function genDefaultConfig() {
  const defaultConfig = new CodeGen(path.resolve('../../config_default.yml'));
  defaultConfig.raw('settings:');
  for (const setting of SETTINGS) {
    defaultConfig.raw(`  ${setting.key}: ${setting.default}`);
    defaultConfig.raw(`  # Default: ${setting.default}`);
    if (setting.type == 'boolean')
      defaultConfig.raw(`  # true/false`);
    if (setting.type == 'enum')
      defaultConfig.raw(`  # ${setting.values.map(v => v.value).join('/')}`);
    if (setting.type == 'number')
      if (`${setting.min}`.includes('=>'))
        defaultConfig.raw('  # dynamic');
      else if (`${setting.max}`.includes('=>'))
        defaultConfig.raw(`  # ${setting.min} - dynamic`);
      else
        defaultConfig.raw(`  # ${setting.min} - ${setting.max}`)
    if (setting.type == 'set')
      for (const v of ['all', 'none', 'random', 'mixed', ...setting.values.map(v => v.value)])
        defaultConfig.raw(`  # ${v}`)
    defaultConfig.raw('');
  }
  defaultConfig.raw('');
  defaultConfig.raw('# cosmetics:')
  for (const c of COSMETICS) {
    defaultConfig.raw(`#  ${c.key}: random`)
  }
  await defaultConfig.emit();
}

export const codegen = async (monitor: Monitor) => {
  monitor.log("Codegen");
  return Promise.all([
    genGI(),
    genDrawGI(),
    genEntrances(),
    genDefaultConfig(),
    codegenFile(SCENES,               "SCE",      "scenes.h",             "GENERATED_SCENES_H"),
    codegenFile(NPC,                  "NPC",      "npc.h",                "GENERATED_NPC_H"),
    codegenFile(CONFVARS_VALUES,      "CFG",      "generated_config.h",   "GENERATED_CONFIG_H"),
    codegenFile(DUNGEON_CONTROL_DEFS, "DC",       "control_checks.h",     "GENERATED_CONTROL_CHECKS_H"),
    codegenFile(PATCH_GROUP_VALUES,   "PG",       "patch_group.h",        "GENERATED_PATCH_GROUP_H"),
    codegenFile(PRICE_RANGES,         "PRICES",   "prices.h",             "GENERATED_PRICES_H"),
  ]);
};
