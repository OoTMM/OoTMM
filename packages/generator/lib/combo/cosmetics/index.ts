import { DARK_LINK_STOCK_HANDS, darkLinkModel } from './dark-link';
import type { Game } from '@ootmm/data';
import type { ColorArg, BufferPath, Options, Cosmetics } from '@ootmm/core';

import { GAMES } from '@ootmm/data';
import { MM_COSMETIC_SHARED_EXPANSION, MM_MODEL_ENEMY_RESERVE, EQUIPMENT_TARGETS, COLORS, Monitor, Random, randString, sample, shuffle } from '@ootmm/core';
import { recolorImage } from '../image';
import { getDecompressedGameFile } from '../compact';
import type { DecompressedRoms } from '../decompress';
import type { Patchfile } from '../patch-build/patchfile';
import { RomBuilder } from '../rom-builder';
import { png, readCosmeticFile } from '#generator-platform';
import { LogWriter } from '../util/log-writer';
import { bufReadU32BE, bufWriteU32BE } from '../util/buffer';
import { align, toU32Buffer } from '../util';

import { randomizeMusic } from './music';
import {
  OOT_LINK_ADULT_OFFSETS,
  OOT_LINK_CHILD_OFFSETS,
  enableModelOotLinkAdult,
  enableModelOotLinkChild,
  mergePlayerModelInputs,
  resolvePlayerModelInput,
  type ResolvedPlayerModel,
} from './player-model';
import {
  compactOotPlayerModel,
  OOT_ADULT_MODEL_SIZE,
  OOT_CHILD_MODEL_SIZE,
  prepareOotModel,
} from './oot-model-loader.ts';
import {
  compactMmPlayerModel,
  MM_LINK_OFFSETS,
  patchMmAdultModelTables,
  patchMmChildModelTables,
  prepareMmModel,
  prepareStockMmAdultModel,
} from './mm-model-loader.ts';
import { prepareLashVoices } from './voice';
import { mergePlayerVoiceInputs, resolvePlayerVoiceInput } from './voice-input';
import {
  applyEquipmentOverridesToMmGameplayKeep,
  applyEquipmentOverridesToMmModel,
  applyEquipmentOverridesToOotModel,
  applyEquipmentOverridesToPreparedMmModel,
  applyEquipmentOverridesToPreparedOotModel,
  directEquipmentObject, hasMmPlayerEquipment, mmEquipmentKeepRoots, type DirectEquipmentRoots,
  resolveEquipmentInput,
  type EquipmentResolvedOverride,
} from './equipment-input';

export async function cosmeticsAssets() {
  return {
    MASK_TUNIC: await png('masks/tunic', 'bitmask'),
    MASK_OOT_SHIELD_MIRROR: await png('masks/oot_shield_mirror', 'bitmask'),
  }
}

type Unpromise<T extends Promise<any>> = T extends Promise<infer U> ? U : never;
type Assets = Unpromise<ReturnType<typeof cosmeticsAssets>>;

function colorBufferRGB(color: number) {
  const buffer = new Uint8Array(3);
  buffer[0] = color >>> 16;
  buffer[1] = (color >>> 8) & 0xff;
  buffer[2] = color & 0xff;
  return buffer;
}

function clamp8(value: number): number {
  return Math.max(0, Math.min(255, value));
}

function brightness(color: number, bright: number): number {
  const r = clamp8((color >>> 16) * bright);
  const g = clamp8(((color >>> 8) & 0xff) * bright);
  const b = clamp8((color & 0xff) * bright);
  return (r & 0xff) << 16 | (g & 0xff) << 8 | (b & 0xff);
}

function resolveColor(random: Random, c: ColorArg, auto?: () => number | null): number | null {
  switch (c) {
  case 'default':
    return null;
  case 'random':
    return sample(random, Object.values(COLORS)).value;
  case 'auto':
    return auto ? auto() : null;
  default:
    return COLORS[c].value;
  }
}

const MM_ADULT_BASE_OBJECT_BUDGET = 0x00040000;

const MM_DIRECT_OBJECTS = new Set(['eq_master_sword', 'eq_biggoron_sword', 'eq_biggoron_sword_broken',
  'eq_boomerang', 'eq_boomerang_flight', 'eq_hammer', 'eq_slingshot', 'eq_ocarina_fairy', 'eq_shield_deku', 'eq_shield_hylian_adult',
  'boots_iron', 'boots_hover', 'gauntlets', 'mask_oot_skull', 'mask_oot_gerudo', 'mask_oot_spooky']);

class CosmeticsPass {
  private assetsPromise: Promise<Assets> | null;
  private logWriter: LogWriter;

  constructor(
    private monitor: Monitor,
    private opts: Options,
    private builder: RomBuilder,
    private mmEnemyModelReserve: number | undefined,
    private symbols: Record<Game, Map<string, number[]>>,
    private directRoots: DirectEquipmentRoots = {},
    private optimizeModels = false,
  ) {
    this.assetsPromise = null;
    this.logWriter = new LogWriter();
  }

  private asset(key: keyof Assets): Promise<Uint8Array> {
    if (this.assetsPromise === null) {
      this.assetsPromise = cosmeticsAssets();
    }
    return this.assetsPromise.then((assets) => assets[key]);
  }

  private patchSymbol(name: string, buffer: Uint8Array, games: readonly Game[] = GAMES) {
    for (const game of games) {
      const addrs = this.symbols[game].get(name) || [];
      for (const addr of addrs) {
        const file = this.builder.fileByVRAM(game, addr);
        if (!file) {
          throw new Error(`Failed to find file for symbol ${name} at 0x${addr.toString(16)}`);
        }
        const offset = addr - file.vram![game]![0];
        file.data.set(buffer, offset);
      }
    }
  }

  private addNewFile(data: Uint8Array, compressed = true, name?: string) {
    const size = align(data.length, 16);
    const vrom = this.builder.addFile({name, data, type: compressed ? 'compressed' : 'uncompressed', game: 'custom'})!;
    return [vrom, (vrom + size) >>> 0];
  }

  private async patchMmTunicDeku(color: number) {
    const file = this.builder.fileByNameRequired('mm/objects/object_link_nuts');
    const lutOff = 0x4090;
    const lut = file.data.subarray(lutOff, lutOff + 16 * 2);
    const newLut = recolorImage('rgba16', lut, null, 0x00b439, color);
    lut.set(newLut);
  }

  private patchMmTunicGoron(color: number) {
    const file = this.builder.fileByNameRequired('mm/objects/object_link_goron');

    const texOff = 0x2780;
    const tex = file.data.subarray(texOff, texOff + 8 * 16 * 2);
    const newTex = recolorImage('rgba16', tex, null, 0x00b439, color);
    tex.set(newTex);

    const texOff2 = 0xceb8;
    const tex2 = file.data.subarray(texOff2, texOff2 + 8 * 16 * 2);
    const newTex2 = recolorImage('rgba16', tex2, null, 0x00b439, color);
    tex2.set(newTex2);
  }

  private patchMmTunicZora(color: number) {
    const fileLink = this.builder.fileByNameRequired('mm/objects/object_link_zora');
    const fileKeep = this.builder.fileByNameRequired('mm/objects/gameplay_keep');

    const lutOff = 0x5000 + 9 * 16 * 2;
    const lut = fileLink.data.subarray(lutOff, lutOff + 16 * 2 * 2);
    const newLut = recolorImage('rgba16', lut, null, 0x00b439, color);
    lut.set(newLut);

    const lutOff2 = 0xc578 + 9 * 16 * 2;
    const lut2 = fileLink.data.subarray(lutOff2, lutOff2 + 16 * 2 * 2);
    const newLut2 = recolorImage('rgba16', lut2, null, 0x00b439, color);
    lut2.set(newLut2);

    const texOff = 0x10228 + 7 * 16 * 2;
    const tex = fileLink.data.subarray(texOff, texOff + (32 - 7) * 16 * 2);
    const newTex = recolorImage('rgba16', tex, null, 0x00b439, color);
    tex.set(newTex);

    /* Fin */
    const texOff2 = 0x700b0 + 7 * 16 * 2;
    const tex2 = fileKeep.data.subarray(texOff2, texOff2 + (32 - 7) * 16 * 2);
    const newTex2 = recolorImage('rgba16', tex2, null, 0x00b439, color);
    tex2.set(newTex2);
  }

  private patchMmTunicFierceDeity(color: number) {
    const file = this.builder.fileByNameRequired('mm/objects/object_link_boy');
    const lutOff = 0x8128;
    const lut = file.data.subarray(lutOff, lutOff + 16 * 2);
    const newLut = recolorImage('rgba16', lut, null, 0xffffff, color);
    lut.set(newLut);
  }

  private async patchOotTunic(index: number, color: number) {
    const defaultColorIcons: number[] = [
      0x005a00,
      0x7a0000,
      0x0020b7,
    ];
    const defaultColorIcon = defaultColorIcons[index];
    const fileOotCode = this.builder.fileByNameRequired('oot/code');
    const fileOotIconItemStatic = this.builder.fileByNameRequired('oot/icon_item_static');
    const mask = await this.asset('MASK_TUNIC');
    const colorBuffer = colorBufferRGB(color);

    /* Patch the in-game color */
    fileOotCode.data.set(colorBuffer, 0xe6a38 + index * 3);

    /* Patch the icon */
    const iconIndex = 0x41 + index;
    const iconOffset = 0x1000 * iconIndex;
    const icon = fileOotIconItemStatic.data.subarray(iconOffset, iconOffset + 0x1000);
    const newIcon = recolorImage('rgba32', icon, mask, defaultColorIcon, color);
    icon.set(newIcon);

    /* Patch the GI */
    if (index !== 0 && this.opts.cosmetics.applyFreestandings) {
      const file = this.builder.fileByNameRequired('oot/objects/object_gi_clothes');
      let off = 0x14e0 + (index - 1) * 0x20;
      const colorPrim1 = colorBufferRGB(brightness(color, 0.76));
      const colorEnv1 = colorBufferRGB(brightness(color, 0.53));
      const colorPrim2 = colorBuffer;
      const colorEnv2 = colorBufferRGB(brightness(color, 0.59));

      file.data.set(colorPrim1, off + 0x0c);
      file.data.set(colorEnv1, off + 0x14);
      file.data.set(colorPrim2, off + 0x4c);
      file.data.set(colorEnv2, off + 0x54);
    }
  }

  private async patchOotShieldMirror(color: number) {
    const buffer = colorBufferRGB(color);
    const fileObjectLinkBoy = this.builder.fileByNameRequired('oot/objects/object_link_boy');
    const fileIconItemStatic = this.builder.fileByNameRequired('oot/icon_item_static');
    const fileGi = this.builder.fileByNameRequired('oot/objects/object_gi_shield_3');
    const mask = await this.asset('MASK_OOT_SHIELD_MIRROR');

    /* Patch the field model */
    for (const off of [0x21270, 0x21768, 0x24278, 0x26560, 0x26980, 0x28dd0]) {
      fileObjectLinkBoy.data.set(buffer, off + 4);
    }

    /* Patch icon */
    const iconOffset = 0x40 * 0x1000;
    const icon = fileIconItemStatic.data.subarray(iconOffset, iconOffset + 0x1000);
    const newIcon = recolorImage('rgba32', icon, mask, 0xff1313, color);
    icon.set(newIcon);

    /* Patch gi */
    if (this.opts.cosmetics.applyFreestandings) {
      const primColor = colorBufferRGB(color);
      const envColor = colorBufferRGB(brightness(color, 0.2));
      fileGi.data.set(primColor, 0xfc8 + 4);
      fileGi.data.set(envColor, 0xfd0 + 4);
    }

    /* Patch the ageless shield (sheath) */
    const fileAgeless1 = this.builder.fileByName('custom/eq_shield_mirror');
    if (fileAgeless1) {
      const off = 0x1b1c;
      const original = bufReadU32BE(fileAgeless1.data, off);
      if (original === 0xd70000ff) {
        fileAgeless1.data.set(buffer, off);
      }
    }

    const fileAgeless2 = this.builder.fileByName('custom/eq_sheath_shield_mirror');
    if (fileAgeless2) {
      const off = 0x1e7c;
      const original = bufReadU32BE(fileAgeless2.data, off);
      if (original === 0xd70000ff) {
        fileAgeless2.data.set(buffer, off);
      }
    }
  }

  private async getPathBuffer(path: BufferPath | null): Promise<Uint8Array | null> {
    if (path === null) {
      return null;
    }

    if (typeof path === 'string') {
      if (!process.env.__IS_BROWSER__) {
        return readCosmeticFile(path);
      } else {
        throw new Error(`Cannot load buffers from path`);
      }
    } else if (typeof File !== 'undefined' && path instanceof File) {
      return new Uint8Array(await path.arrayBuffer());
    } else {
      return new Uint8Array(path as Uint8Array);
    }
  }

  private equipmentInputName(path: BufferPath, index: number) {
    if (typeof path === 'string')
      return path;
    if (typeof File !== 'undefined' && path instanceof File)
      return path.name;
    return `equipment-${index + 1}`;
  }

  private async resolveEquipmentCosmetics(game: 'oot' | 'mm', paths: BufferPath[]): Promise<Map<string, EquipmentResolvedOverride>> {
    const winners = new Map<string, EquipmentResolvedOverride>();

    for (let i = 0; i < paths.length; ++i) {
      const data = await this.getPathBuffer(paths[i]);
      if (!data)
        continue;
      const sourceName = this.equipmentInputName(paths[i], i);
      const overrides = await resolveEquipmentInput(data, sourceName);
      for (let j = 0; j < overrides.length; ++j) {
        const override = overrides[j];
        if (!override.targetId.startsWith(`${game}:`)) {
          throw new Error(`${sourceName}: configured for ${override.targetId.startsWith('oot:') ? 'OoT' : 'MM'} but was placed in the ${game === 'oot' ? 'OoT' : 'MM'} equipment list`);
        }
        winners.set(override.targetId, { ...override, stackOrder: i * 0x1000 + j });
      }
    }

    return winners;
  }

  private async resolveVoices(game: 'OoT' | 'MM', childFile: BufferPath | null, adultFile: BufferPath | null) {
    const child = await resolvePlayerVoiceInput(await this.getPathBuffer(childFile), 'child');
    const adult = await resolvePlayerVoiceInput(await this.getPathBuffer(adultFile), 'adult');
    const voices = mergePlayerVoiceInputs(child, adult);

    for (const slot of ['child', 'adult', 'ocarina'] as const) {
      const value = voices[slot];
      if (!value) continue;
      const path = value === child[slot] ? childFile : adultFile;
      const source = typeof path === 'string' ? path.split(/[\\/]/).pop() :
        typeof File !== 'undefined' && path instanceof File ? path.name : undefined;
      const label = slot === 'ocarina' ? 'Ocarina' : slot === 'child' ? 'Child Link' : 'Adult Link';
      const count = value instanceof Map ? ` (${value.size} voice event${value.size === 1 ? '' : 's'})` : '';
      this.logWriter.write(`${game} ${label} — ${source || 'Uploaded archive'}${count}`);
    }
    return voices;
  }

  private async resolveModel(path: BufferPath | null, game: Game, age: 'adult' | 'child') {
    const pair = await resolvePlayerModelInput(await this.getPathBuffer(path), game, age);
    const file = typeof path === 'string' ? path.split(/[\\/]/).pop() :
      typeof File !== 'undefined' && path instanceof File ? path.name : undefined;
    for (const model of Object.values(pair)) {
      if (model)
        model.name = [file, model.name].filter(Boolean).join(' / ') || 'Uploaded model';
    }
    return pair;
  }

  private logCompaction(game: 'OoT' | 'MM', age: 'adult' | 'child', before: number, used: number, replaced: string[], reducedTextures = 0) {
    this.logWriter.write(`${game} ${age} compacted size 0x${used.toString(16)} bytes (from 0x${before.toString(16)}), ${reducedTextures} textures reduced` +
      (replaced.length ? `, stock fallback for ${replaced.join(', ')}` : ''));
    if (reducedTextures)
      this.monitor.log(`${game} ${age}: reduced the resolution of ${reducedTextures} textures to fit the cosmetic memory budget.`);
    const fallback = replaced.length > 0
      ? `; forced vanilla equipment: ${replaced.join(', ')}`
      : '';
    this.monitor.log(
      `${game} ${age} player model compacted: ` +
      `0x${before.toString(16)} -> 0x${used.toString(16)}${fallback}`
    );
  }

  private installOotModel(age: 'child' | 'adult', data: Uint8Array) {
    const name = age === 'child' ? 'oot/objects/object_link_child' : 'oot/objects/object_link_boy';
    const original = this.builder.fileByNameRequired(name);
    if (data === original.data) return;

    const id = age === 'child' ? 0x15 : 0x14;
    const table = this.builder.fileByNameRequired('oot/code').data;
    const entry = 0xe7f58 + id * 8;
    const start = bufReadU32BE(table, entry);
    const end = bufReadU32BE(table, entry + 4);
    const relocated = data.length > original.data.length;
    if (this.optimizeModels && (start !== original.vaddr || end - start !== original.data.length))
      throw new Error('Unexpected OoT player object table entry for ' + name);

    const range = relocated
      ? this.addNewFile(data, true, 'custom/cosmetic_oot_link_' + age)
      : [start, start + data.length];
    if (relocated) this.builder.removeFile(name);
    else original.data = data;

    if (relocated || this.optimizeModels)
      table.set(toU32Buffer(range), entry);
    if (!this.optimizeModels || (!relocated && range[1] === end)) return;

    for (const address of this.symbols.mm.get('FOREIGN_ENEMY_OBJECT_TABLE_MM_V1') ?? []) {
      const file = this.builder.fileByVRAM('mm', address);
      if (!file) throw new Error('Missing MM foreign object table');
      const offset = address - file.vram!.mm![0] + id * 8;
      const mask = 0x04000000;
      if (bufReadU32BE(file.data, offset) !== (start | mask) ||
          bufReadU32BE(file.data, offset + 4) !== (end | mask))
        throw new Error('Unexpected MM foreign object entry for ' + name);
      file.data.set(toU32Buffer(relocated ? range : range.map(v => v | mask)), offset);
    }
  }

  private async patchOotChildModel(modelInput: ResolvedPlayerModel | null, equipment: Map<string, EquipmentResolvedOverride>) {
    const original = this.builder.fileByNameRequired('oot/objects/object_link_child');

    if (!modelInput) {
      const patched = applyEquipmentOverridesToOotModel(original.data, 'child', equipment.values(), this.optimizeModels);
      if (patched !== original.data)
        this.patchDarkLink('oot', 'child', patched, true);
      this.installOotModel('child', patched);
      return;
    }

    const crossGame = modelInput.sourceGame !== null && modelInput.sourceGame !== 'oot';
    let model = prepareOotModel(modelInput.data, original.data, 'child', crossGame);

    const equipmentResult = applyEquipmentOverridesToPreparedOotModel(
      model.data, 'child', equipment.values());
    model = { ...model, data: equipmentResult.data };

    const before = model.data.length;
    model = compactOotPlayerModel(
      model, original.data, 'child', OOT_CHILD_MODEL_SIZE,
      equipmentResult.preservedPieces, this.optimizeModels);
    if (model.compaction) {
      this.logCompaction('OoT', 'child', before, model.compaction.usedSize, model.compaction.replacedPieces);
      if (equipmentResult.preservedPieces.length > 0) {
        this.monitor.log(`OoT child custom equipment kept in final compacted Link object: ${equipmentResult.preservedPieces.join(', ')}.`);
      }
    }

    this.installOotModel('child', model.data);
    this.patchDarkLink('oot', 'child', model.data);
    enableModelOotLinkChild(this.builder, model.dfAddr, !!model.hasCombinedFirstPersonArm);
  }

  private async patchOotAdultModel(modelInput: ResolvedPlayerModel | null, equipment: Map<string, EquipmentResolvedOverride>) {
    const original = this.builder.fileByNameRequired('oot/objects/object_link_boy');

    if (!modelInput) {
      const patched = applyEquipmentOverridesToOotModel(original.data, 'adult', equipment.values(), this.optimizeModels);
      if (patched !== original.data)
        this.patchDarkLink('oot', 'adult', patched, true);
      this.installOotModel('adult', patched);
      return;
    }

    const crossGame = modelInput.sourceGame !== null && modelInput.sourceGame !== 'oot';
    let model = prepareOotModel(modelInput.data, original.data, 'adult', crossGame);
    const equipmentResult = applyEquipmentOverridesToPreparedOotModel(
      model.data, 'adult', equipment.values());
    model = { ...model, data: equipmentResult.data };

    const before = model.data.length;
    model = compactOotPlayerModel(
      model, original.data, 'adult', OOT_ADULT_MODEL_SIZE,
      equipmentResult.preservedPieces, this.optimizeModels);
    if (model.compaction) {
      this.logCompaction('OoT', 'adult', before, model.compaction.usedSize, model.compaction.replacedPieces);
      if (equipmentResult.preservedPieces.length > 0) {
        this.monitor.log(`OoT adult custom equipment kept in final compacted Link object: ${equipmentResult.preservedPieces.join(', ')}.`);
      }
    }

    this.installOotModel('adult', model.data);
    this.patchDarkLink('oot', 'adult', model.data);
    enableModelOotLinkAdult(this.builder, model.dfAddr, !!model.hasCombinedFirstPersonArm);
  }

  private patchDarkLink(game: Game, age: 'child' | 'adult', model: Uint8Array, native = false) {
    const name = `custom/dark_link_${game}_${age}`;
    const table = this.builder.fileByName('custom/dark_list_table');
    if (!table && !this.builder.fileByName(name))
      return;
    const weapons: [number, number] = game === 'mm'
      ? [MM_LINK_OFFSETS.LUT_DL_LFIST_KOKIRI_SWORD, MM_LINK_OFFSETS.LUT_DL_RFIST_SHIELD_HERO]
      : age === 'adult'
        ? [OOT_LINK_ADULT_OFFSETS.LUT_DL_LFIST_SWORD, OOT_LINK_ADULT_OFFSETS.LUT_DL_RFIST_SHIELD_HYLIAN]
        : [OOT_LINK_CHILD_OFFSETS.LUT_DL_LFIST_SWORD, OOT_LINK_CHILD_OFFSETS.LUT_DL_RFIST_SHIELD_DEKU];
    const keep = (this.builder.fileByName(`custom/cosmetic_${game}_gameplay_keep`) ??
      this.builder.fileByNameRequired(`${game}/objects/gameplay_keep`)).data;
    const data = darkLinkModel(model, native ? DARK_LINK_STOCK_HANDS[game][age] : weapons, !table, keep);
    if (!table)
      return this.replaceCustomObject(name, data);
    const index = (game === 'mm' ? 2 : 0) + Number(age === 'adult');
    const old = `custom/dark_lists_${game}_${age}`;
    const [start] = this.addNewFile(data, true, old + '_runtime');
    bufWriteU32BE(table.data, index * 4, start);
    this.builder.removeFile(old);
  }

  private replaceCustomObject(name: string, data: Uint8Array) {
    const original = this.builder.fileByNameRequired(name);
    const objectTable = this.builder.fileByNameRequired('custom/object_table');

    if (original.vaddr === undefined) {
      throw new Error(`Custom object ${name} has no VROM address`);
    }

    const oldStart = original.vaddr;
    const oldEnd = oldStart + original.data.length;
    let tableOffset = -1;

    for (let offset = 0; offset + 8 <= objectTable.data.length; offset += 8) {
      const start = bufReadU32BE(objectTable.data, offset);
      const end = bufReadU32BE(objectTable.data, offset + 4);

      if (start === oldStart && end === oldEnd) {
        tableOffset = offset;
        break;
      }
    }

    if (tableOffset === -1) {
      throw new Error(`Failed to find custom object table entry for ${name}`);
    }

    if (data.length <= original.data.length) {
      original.data = data;
      bufWriteU32BE(objectTable.data, tableOffset + 4, oldStart + data.length);
      return;
    }

    const [start] = this.addNewFile(data, true, `${name}_runtime`);
    bufWriteU32BE(objectTable.data, tableOffset, start);
    bufWriteU32BE(objectTable.data, tableOffset + 4, start + data.length);
    this.builder.removeFile(name);
  }

  private prepareDirectEquipment(game: Game, equipment: Map<string, EquipmentResolvedOverride>) {
    const files = [];
    let growth = 0;
    if (!equipment.size)
      return { files: [], growth };
    for (const [name, roots] of Object.entries(this.directRoots)) {
      if (game === 'mm' && !MM_DIRECT_OBJECTS.has(name))
        continue;
      const stock = this.builder.fileByNameRequired('custom/' + name);
      const replacement = directEquipmentObject(game, name, roots, stock.data, equipment);
      if (!replacement)
        continue;
      const { data, hasSheath } = replacement;
      files.push({ name, stock, data, hasSheath });
      growth += Math.max(0, align(data.length, 16) - align(stock.data.length, 16));
    }
    return { files, growth };
  }

  private patchDirectEquipment(game: Game, prepared: ReturnType<CosmeticsPass['prepareDirectEquipment']>) {
    if (!prepared.files.length)
      return;
    const table = this.builder.fileByNameRequired('custom/object_table').data.slice();
    const replaced = new Uint8Array(Math.ceil(table.length / 64));
    const sheaths = new Uint8Array(replaced.length);
    for (const { name, stock, data, hasSheath } of prepared.files) {
      let offset = 0;
      while (offset < table.length && bufReadU32BE(table, offset) !== stock.vaddr)
        offset += 8;
      if (offset === table.length)
        throw new Error('Missing equipment object table entry: ' + name);
      const [start, end] = this.addNewFile(data, true, 'custom/' + game + '_' + name);
      bufWriteU32BE(table, offset, start);
      bufWriteU32BE(table, offset + 4, end);
      const index = offset / 8;
      if (hasSheath)
        sheaths[index >> 3] |= 1 << (index & 7);
      replaced[index >> 3] |= 1 << (index & 7);
    }
    const [start] = this.addNewFile(table, true, 'custom/' + game + '_equipment_table');
    this.patchSymbol('COSMETIC_OBJECT_FLAGS', replaced, [game]);
    this.patchSymbol('COSMETIC_SHEATH_FLAGS', sheaths, [game]);
    this.patchSymbol('COSMETIC_OBJECT_TABLE_VROM', toU32Buffer([start]), [game]);
    this.monitor.log(game + ': applied ' + prepared.files.length + ' standalone equipment object overrides.');
  }

  patchFileSelect(color: number) {
    /* Patch the skybox */
    const basePal = this.builder.fileByNameRequired('oot/misc/vr_fine3_pal_static');
    const newPal = recolorImage('rgba16', basePal.data, null, 0x0000ff, color);
    this.builder.addFile({ game: 'custom', type: 'uncompressed', vaddr: 0xf1100000, data: newPal });

    /* Patch the file select color */
    this.patchSymbol('COLOR_FILE_SELECT', colorBufferRGB(color));
    this.patchSymbol('COLOR_FILE_SELECT_HIGHLIGHT', colorBufferRGB(brightness(color, 1.2)));
  }

  private async patchMmChildModel(
    modelInput: ResolvedPlayerModel | null,
    equipment: Map<string, EquipmentResolvedOverride>,
    persistentFootprintGrowth = 0,
    playerLimit?: number,
  ) {
    const original = this.builder.fileByNameRequired('mm/objects/object_link_child');
    const code = this.builder.fileByNameRequired('mm/code');

    if (persistentFootprintGrowth > MM_COSMETIC_SHARED_EXPANSION) {
      throw new Error(
        `MM gameplay_keep equipment growth alone exceeds the cosmetic expansion budget: ` +
        `0x${persistentFootprintGrowth.toString(16)} > 0x${MM_COSMETIC_SHARED_EXPANSION.toString(16)}`
      );
    }

    const stockChildFootprint = align(original.data.length, 16);
    const childExpansion = MM_COSMETIC_SHARED_EXPANSION - persistentFootprintGrowth;
    const childObjectBudget = Math.min(stockChildFootprint + childExpansion, playerLimit ?? Infinity);

    if (!modelInput) {
      const patched = applyEquipmentOverridesToMmModel(original.data, equipment.values(), this.optimizeModels);
      if (patched !== original.data)
        this.patchDarkLink('mm', 'child', patched, true);
      const patchedFootprint = align(patched.length, 16);
      if (patchedFootprint > childObjectBudget) {
        throw new Error(
          `MM child Link/equipment exceeds the object-space growth budget: ` +
          `0x${patchedFootprint.toString(16)} > 0x${childObjectBudget.toString(16)}`
        );
      }
      if (patched.length <= original.data.length) {
        original.data = patched;
      } else {
        const object = this.addNewFile(patched, true, 'custom/cosmetic_mm_link_child');
        code.data.set(toU32Buffer(object), 0x11cc80 + 8 * 0x11);
        this.builder.removeFile('mm/objects/object_link_child');
      }
      return;
    }

    const childTables = this.builder.fileByNameRequired('custom/mm_age_model_child_tables');
    const crossGame = modelInput.sourceGame !== null && modelInput.sourceGame !== 'mm';
    let model = prepareMmModel(modelInput.data, original.data, code.data, 'child', crossGame);
    if (model.firstPersonForearm && !this.symbols.mm.has('MM_CHILD_FPS_FOREARM')) {
      model.customFirstPerson = false;
      model.firstPersonForearm = 0;
    }
    const equipmentResult = applyEquipmentOverridesToPreparedMmModel(model.data, equipment.values(), mmEquipmentKeepRoots(equipment.values()));
    model = { ...model, data: equipmentResult.data };
    const before = model.data.length;
    model = compactMmPlayerModel(model, original.data, 'child', childObjectBudget, equipmentResult.preservedPieces, this.optimizeModels);
    this.patchSymbol('MM_CHILD_FPS_FOREARM', toU32Buffer([model.firstPersonForearm ?? 0]), ['mm']);
    if (model.compaction) {
      this.logCompaction('MM', 'child', before, model.compaction.usedSize, model.compaction.replacedPieces, model.compaction.downsampledTextureCount);
      if (equipmentResult.preservedPieces.length > 0) {
        this.monitor.log(`MM child custom equipment kept in final compacted Link object: ${equipmentResult.preservedPieces.join(', ')}.`);
      }
    }

    patchMmChildModelTables(childTables.data, code.data, model);
    this.patchDarkLink('mm', 'child', model.data);
    if (model.data.length <= original.data.length) {
      if (this.optimizeModels && model.data.length < original.data.length) {
        original.data = new Uint8Array(original.data.length);
        original.data.set(model.data);
      } else {
        original.data = model.data;
      }
    } else {
      const object = this.addNewFile(model.data, true, 'custom/cosmetic_mm_link_child');
      code.data.set(toU32Buffer(object), 0x11cc80 + 8 * 0x11);
      this.builder.removeFile('mm/objects/object_link_child');
    }
  }

  private async patchMmAdultModel(modelInput: ResolvedPlayerModel | null, equipment: Map<string, EquipmentResolvedOverride>, persistentFootprintGrowth = 0, playerLimit?: number) {
    const vanilla = this.builder.fileByNameRequired('mm/objects/object_link_child');
    const adultTemplate = this.builder.fileByNameRequired('custom/mm_adult_link');
    const code = this.builder.fileByNameRequired('mm/code');
    const adultTables = this.builder.fileByNameRequired('custom/mm_age_model_tables');

    if (persistentFootprintGrowth > MM_COSMETIC_SHARED_EXPANSION) {
      throw new Error(
        `MM gameplay_keep equipment growth alone exceeds the V8.3 cosmetic expansion budget: ` +
        `0x${persistentFootprintGrowth.toString(16)} > 0x${MM_COSMETIC_SHARED_EXPANSION.toString(16)}`
      );
    }

    const adultExpansion = MM_COSMETIC_SHARED_EXPANSION - persistentFootprintGrowth;
    const stockAdultFootprint = align(adultTemplate.data.length, 16);
    const adultObjectBudget = Math.min(MM_ADULT_BASE_OBJECT_BUDGET + adultExpansion, playerLimit ?? Infinity);
    this.monitor.log(
      `MM adult cosmetic budget: stock reference 0x${stockAdultFootprint.toString(16)}, ` +
      `gameplay_keep growth 0x${persistentFootprintGrowth.toString(16)}, ` +
      `Adult Link cap 0x${adultObjectBudget.toString(16)}`
    );

    if (!modelInput) {
      if (!hasMmPlayerEquipment(equipment))
        return;
      let model = prepareStockMmAdultModel(adultTemplate.data, vanilla.data, code.data, equipment.has('mm:shield:mirror'));
      const equipmentResult = applyEquipmentOverridesToPreparedMmModel(model.data, equipment.values(), mmEquipmentKeepRoots(equipment.values()));
      model = { ...model, data: equipmentResult.data };
      const before = model.data.length;
      model = compactMmPlayerModel(model, vanilla.data, 'adult', adultObjectBudget, equipmentResult.preservedPieces, this.optimizeModels);
      if (model.compaction) {
        this.logCompaction('MM', 'adult', before, model.compaction.usedSize, model.compaction.replacedPieces, model.compaction.downsampledTextureCount);
        if (equipmentResult.preservedPieces.length > 0) {
          this.monitor.log(`MM adult custom equipment kept in final compacted Link object: ${equipmentResult.preservedPieces.join(', ')}.`);
        }
      }
      patchMmAdultModelTables(adultTables.data, model);
      this.patchDarkLink('mm', 'adult', model.data);
      this.replaceCustomObject('custom/mm_adult_link', model.data);
      return;
    }

    const crossGame = modelInput.sourceGame !== null && modelInput.sourceGame !== 'mm';
    let model = prepareMmModel(modelInput.data, vanilla.data, code.data, 'adult', crossGame, adultTemplate.data);
    if (model.firstPersonForearm && !this.symbols.mm.has('MM_ADULT_FPS_FOREARM')) {
      model.customFirstPerson = false;
      model.firstPersonForearm = 0;
    }
    const equipmentResult = applyEquipmentOverridesToPreparedMmModel(model.data, equipment.values(), mmEquipmentKeepRoots(equipment.values()));
    model = { ...model, data: equipmentResult.data };
    const before = model.data.length;
    model = compactMmPlayerModel(model, vanilla.data, 'adult', adultObjectBudget, equipmentResult.preservedPieces, this.optimizeModels);
    this.patchSymbol('MM_ADULT_FPS_FOREARM', toU32Buffer([model.firstPersonForearm ?? 0]), ['mm']);
    if (model.compaction) {
      this.logCompaction('MM', 'adult', before, model.compaction.usedSize, model.compaction.replacedPieces, model.compaction.downsampledTextureCount);
      if (equipmentResult.preservedPieces.length > 0) {
        this.monitor.log(`MM adult custom equipment kept in final compacted Link object: ${equipmentResult.preservedPieces.join(', ')}.`);
      }
    }

    patchMmAdultModelTables(adultTables.data, model);
    this.patchDarkLink('mm', 'adult', model.data);
    this.replaceCustomObject('custom/mm_adult_link', model.data);
  }

  private keepRangesMatch(table: Uint8Array, base: Uint8Array, patched: Uint8Array) {
    if (table.length < 16 || bufReadU32BE(table, 0) !== 0x454b5041) return false;
    const end = 16 + bufReadU32BE(table, 12) * 24;
    if (end > table.length) return false;
    for (let i = 16; i < end; i += 24) {
      if (bufReadU32BE(table, i) !== 0x1001) continue;
      const start = bufReadU32BE(table, i + 4);
      const stop = start + bufReadU32BE(table, i + 8);
      if (stop > base.length) return false;
      for (let j = start; j < stop; ++j) if (base[j] !== patched[j]) return false;
    }
    return true;
  }

  private patchMmGameplayKeepEquipment(equipment: Map<string, EquipmentResolvedOverride>): number {
    const keep = this.builder.fileByNameRequired('mm/objects/gameplay_keep');
    const patched = applyEquipmentOverridesToMmGameplayKeep(keep.data, equipment.values(), this.optimizeModels);
    if (patched === keep.data)
      return 0;

    const originalFootprint = (keep.data.length + 0x0f) & ~0x0f;
    const patchedFootprint = (patched.length + 0x0f) & ~0x0f;
    const growth = Math.max(0, patchedFootprint - originalFootprint);

    const code = this.builder.fileByNameRequired('mm/code');
    const foreign = this.optimizeModels && this.builder.fileByName('oot/enemy-keep-assets');
    if (this.optimizeModels && patched.length === keep.data.length &&
        (!foreign || this.keepRangesMatch(foreign.data, keep.data, patched))) {
      keep.data = patched;
    } else {
      const object = this.addNewFile(patched, true, 'custom/cosmetic_mm_gameplay_keep');
      code.data.set(toU32Buffer(object), 0x11cc80 + 8 * 0x01);
      if (!foreign) this.builder.removeFile('mm/objects/gameplay_keep');
    }

    this.monitor.log(
      `MM gameplay_keep equipment footprint: 0x${originalFootprint.toString(16)} -> ` +
      `0x${patchedFootprint.toString(16)} (growth 0x${growth.toString(16)}).`
    );
    return growth;
  }

  async applyMmModels(equipment?: Map<string, EquipmentResolvedOverride>): Promise<number> {
    const c = this.opts.cosmetics;
    if (!c.modelMmChildLink && !c.modelMmAdultLink && !c.equipmentMm.length)
      return 0;
    equipment ??= await this.resolveEquipmentCosmetics('mm', c.equipmentMm);
    const mmChildInput = await this.resolveModel(c.modelMmChildLink, 'mm', 'child');

    const mmAdultInput = await this.resolveModel(c.modelMmAdultLink, 'mm', 'adult');

    const mmModels = mergePlayerModelInputs(
      mmChildInput,
      mmAdultInput
    );
    for (const age of ['child', 'adult'] as const) {
      const model = mmModels[age];
      if (model)
        this.logWriter.write(`MM ${age} player — ${model.name}`);
    }
    this.patchSymbol('MM_CUSTOM_PLAYER_MODELS', new Uint8Array([Number(!!mmModels.child), Number(!!mmModels.adult)]));
    const stockHumanSize = Math.max(this.builder.fileByNameRequired('mm/objects/object_link_child').data.length,
      this.builder.fileByNameRequired('custom/mm_adult_link').data.length);
    const mmGameplayKeepGrowth = this.patchMmGameplayKeepEquipment(equipment);
    if (this.mmEnemyModelReserve !== undefined && mmGameplayKeepGrowth > this.mmEnemyModelReserve)
      throw new Error('MM equipment exceeds the model memory reserved by this enemy plan');
    this.patchSymbol('MM_STOCK_HUMAN_SIZE', toU32Buffer([align(stockHumanSize, 16)]));
    this.patchSymbol('MM_KEEP_GROWTH', toU32Buffer([mmGameplayKeepGrowth]));
    const direct = this.prepareDirectEquipment('mm', equipment);
    const playerLimit = this.mmEnemyModelReserve === undefined ? undefined
      : stockHumanSize + this.mmEnemyModelReserve - mmGameplayKeepGrowth - direct.growth;
    await this.patchMmAdultModel(mmModels.adult, equipment, mmGameplayKeepGrowth, playerLimit);
    await this.patchMmChildModel(mmModels.child, equipment, mmGameplayKeepGrowth, playerLimit);

    const spike = toU32Buffer([MM_LINK_OFFSETS.LUT_DL_HOOKSHOT_SPIKE]);
    if (mmModels.child)
      this.patchSymbol('MM_CHILD_HOOKSHOT_SPIKE_DL', spike, ['mm']);
    if (mmModels.adult || hasMmPlayerEquipment(equipment))
      this.patchSymbol('MM_ADULT_HOOKSHOT_SPIKE_DL', spike, ['mm']);

    const size = (base: string, replacement: string) =>
      align((this.builder.fileByName(replacement) ?? this.builder.fileByNameRequired(base)).data.length, 16);
    const child = size('mm/objects/object_link_child', 'custom/cosmetic_mm_link_child');
    const adult = size('custom/mm_adult_link', 'custom/mm_adult_link_runtime');
    this.patchDirectEquipment('mm', direct);
    const growth = direct.growth + mmGameplayKeepGrowth + Math.max(0, child - stockHumanSize, adult - stockHumanSize);
    if (this.mmEnemyModelReserve !== undefined && growth > this.mmEnemyModelReserve)
      throw new Error(`MM cosmetics need ${growth} extra bytes, but the enemy plan reserved ${this.mmEnemyModelReserve}`);
    return growth;
  }

  async run() {
    const c = this.opts.cosmetics;

    /* Create a random number generator */
    const random = new Random();
    await random.seed(randString());

    /* Resolve colors */
    const colorOotTunicKokiri = resolveColor(random, c.ootTunicKokiri);
    const colorOotTunicGoron = resolveColor(random, c.ootTunicGoron);
    const colorOotTunicZora = resolveColor(random, c.ootTunicZora);
    const colorMmTunicHuman = resolveColor(random, c.mmTunicHuman, () => colorOotTunicKokiri);
    const colorMmTunicDeku = resolveColor(random, c.mmTunicDeku, () => colorMmTunicHuman);
    const colorMmTunicGoron = resolveColor(random, c.mmTunicGoron, () => colorMmTunicHuman);
    const colorMmTunicZora = resolveColor(random, c.mmTunicZora, () => colorMmTunicHuman);
    const colorMmTunicFierceDeity = resolveColor(random, c.mmTunicFierceDeity);
    const colorOotShieldMirror = resolveColor(random, c.ootShieldMirror);
    const colorDpad = resolveColor(random, c.dpad);
    const colorFileSelect = resolveColor(random, c.fileSelect);

    /* Patch hold target */
    if (c.defaultHold) {
      this.patchSymbol('HOLD_TARGET', new Uint8Array([0x01]));
    }

    /* Patch human tunics */
    if (colorOotTunicKokiri !== null) {
      await this.patchOotTunic(0, colorOotTunicKokiri);
    }

    if (colorOotTunicGoron !== null) {
      await this.patchOotTunic(1, colorOotTunicGoron);
      this.patchSymbol('MM_COLOR_TUNIC_GORON', colorBufferRGB(colorOotTunicGoron));
    }

    if (colorOotTunicZora !== null) {
      await this.patchOotTunic(2, colorOotTunicZora);
      this.patchSymbol('MM_COLOR_TUNIC_ZORA', colorBufferRGB(colorOotTunicZora));
    }

    if (colorMmTunicHuman !== null) {
      this.patchSymbol('MM_COLOR_TUNIC_KOKIRI', colorBufferRGB(colorMmTunicHuman));
    }

    /* Forms */
    if (colorMmTunicDeku !== null) this.patchMmTunicDeku(colorMmTunicDeku);
    if (colorMmTunicGoron !== null) this.patchMmTunicGoron(colorMmTunicGoron);
    if (colorMmTunicZora !== null) this.patchMmTunicZora(colorMmTunicZora);
    if (colorMmTunicFierceDeity !== null) this.patchMmTunicFierceDeity(colorMmTunicFierceDeity);

    /* Patch OoT Mirror Shield */
    if (colorOotShieldMirror !== null) this.patchOotShieldMirror(colorOotShieldMirror);

    /* Patch D-Pad */
    if (c.dpadEquipment) {
      this.patchSymbol('DPAD_EQUIPMENT', new Uint8Array([0x01]));
    }
    if (colorDpad !== null) {
      this.patchSymbol('DPAD_COLOR', colorBufferRGB(colorDpad));
    }

    if (colorFileSelect !== null) this.patchFileSelect(colorFileSelect);

    if(c.nightBgm) {
      this.patchSymbol('NIGHT_BGM', new Uint8Array([0x01]));
    }

    const [equipmentOot, equipmentMm] = await Promise.all([
      this.resolveEquipmentCosmetics('oot', c.equipmentOot),
      this.resolveEquipmentCosmetics('mm', c.equipmentMm),
    ]);
    if (equipmentOot.size || equipmentMm.size || c.modelOotAdultLink || c.modelOotChildLink || c.modelMmAdultLink || c.modelMmChildLink) {
      this.logWriter.write('Custom models');
      this.logWriter.writeSectionHeader();
    }
    if (equipmentOot.size || equipmentMm.size) {
      this.monitor.log(`Resolved ${equipmentOot.size} OoT and ${equipmentMm.size} MM equipment cosmetic target(s); lower files won conflicts after remapping in each game.`);
    }

    const ootChildInput = await this.resolveModel(c.modelOotChildLink, 'oot', 'child');

    const ootAdultInput = await this.resolveModel(c.modelOotAdultLink, 'oot', 'adult');

    const ootModels = mergePlayerModelInputs(
      ootChildInput,
      ootAdultInput
    );
    for (const age of ['child', 'adult'] as const) {
      const model = ootModels[age];
      if (model)
        this.logWriter.write(`OoT ${age} player — ${model.name}`);
    }

    await this.patchOotChildModel(ootModels.child, equipmentOot);
    await this.patchOotAdultModel(ootModels.adult, equipmentOot);
    if ((c.modelMmChildLink || c.modelMmAdultLink || equipmentMm.size) && !this.symbols.mm.has('MM_STOCK_HUMAN_SIZE'))
      throw new Error('This patch predates MM custom model memory support');
    await this.applyMmModels(equipmentMm);
    this.patchDirectEquipment('oot', this.prepareDirectEquipment('oot', equipmentOot));
    for (const overrides of [equipmentOot, equipmentMm]) {
      for (const item of overrides.values()) {
        const file = item.sourceName.split(/[\\/]/).pop();
        const target = EQUIPMENT_TARGETS.find(t => t.id === item.targetId)!;
        const member = item.sourceId.split('::')[0];
        this.logWriter.write(`${target.game === 'oot' ? 'OoT' : 'MM'} ${target.label} — ${file} / ${member === 'asset' ? item.label : member}`);
      }
    }

    const hasVoiceInputs = c.voiceOotChildLink || c.voiceOotAdultLink || c.voiceMmChildLink || c.voiceMmAdultLink;
    if (hasVoiceInputs) {
      this.logWriter.write('Link audio');
      this.logWriter.writeSectionHeader();
    }
    const ootVoices = await this.resolveVoices('OoT', c.voiceOotChildLink, c.voiceOotAdultLink);
    const mmVoices = await this.resolveVoices('MM', c.voiceMmChildLink, c.voiceMmAdultLink);

    prepareLashVoices(this.builder, ootVoices, mmVoices);

    /* Custom music */
    if (c.music) {
      this.patchSymbol('MUSIC_CUSTOM', new Uint8Array([0x01]));
      const data = await this.getPathBuffer(c.music);
      if (data)
        await randomizeMusic(c, this.logWriter, this.monitor, this.builder, random, data);
    }
    if (c.musicNames) {
      this.patchSymbol('MUSIC_NAMES', new Uint8Array([0x01]));
    }

    if(c.noLowHealthBeep) {
      this.patchSymbol('NO_LOW_HEALTH_BEEP', new Uint8Array([0x01]));
    }

    if (c.gerudoTunic) {
      this.patchSymbol('GERUDO_TUNIC', new Uint8Array([0x01]));
    }

    const voices = hasVoiceInputs
      ? { oot: ootVoices, mm: mmVoices } : null;
    return { log: this.logWriter.emit() || null, voices };
  }
}

export async function cosmetics(monitor: Monitor, opts: Options, builder: RomBuilder, symbols: Record<Game, Map<string, number[]>>, mmEnemyModelReserve?: number, directRoots?: DirectEquipmentRoots, optimizeModels = false) {
  const x = new CosmeticsPass(monitor, opts, builder, mmEnemyModelReserve, symbols, directRoots, optimizeModels);
  return x.run();
}

export async function measureMmModelGrowth(monitor: Monitor, opts: Options, roms: DecompressedRoms, patch: Patchfile) {
  const c = opts.cosmetics;
  if (!c.modelMmChildLink && !c.modelMmAdultLink && !c.equipmentMm.length)
    return 0;
  const builder = new RomBuilder();
  for (const name of ['code', 'objects/gameplay_keep', 'objects/object_link_child']) {
    builder.addFile({ game: 'mm', name: 'mm/' + name, type: 'uncompressed', data: getDecompressedGameFile(roms, 'mm', name).slice() });
  }
  for (const name of ['mm_adult_link', 'object_table', 'mm_age_model_child_tables', 'mm_age_model_tables', ...Object.keys(patch.meta.directEquipmentRoots ?? {}).filter(name => MM_DIRECT_OBJECTS.has(name))]) {
    const file = patch.newFiles.find(f => f.name === 'custom/' + name);
    if (!file)
      throw new Error('Missing MM cosmetic input: ' + name);
    builder.addFile({ game: 'custom', name: file.name, vaddr: file.vrom, type: 'uncompressed', data: file.data.slice() });
  }
  return new CosmeticsPass(monitor, opts, builder, MM_MODEL_ENEMY_RESERVE, { oot: new Map(), mm: new Map() }, patch.meta.directEquipmentRoots, opts.settings.optimizeCollision).applyMmModels();
}
