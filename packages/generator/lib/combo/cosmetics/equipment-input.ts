import CRC32 from 'crc-32';
import { align16 } from '../util';
import { modelImageLoad } from '../image';
import {
  normalizeEquipmentName,
  equipmentTargetOptions,
  equipmentTargetOwners,
  type EquipmentRule,
  EQUIPMENT_TARGETS,
  type EquipmentGame,
  type EquipmentFamily,
} from '@ootmm/core';
import { mat4, quat, vec3 } from 'gl-matrix';
export { EQUIPMENT_TARGETS, type EquipmentGame, type EquipmentFamily, type EquipmentTargetInfo } from '@ootmm/core';
import { bufMatches, bufReadU32BE, bufWriteU32BE } from '../util/buffer';
import {
  ootPartMaterial,
  OOT_LINK_ADULT_OFFSETS,
  OOT_LINK_CHILD_OFFSETS,
  PlayerModelGraphCompactor,
  classifyPlayerModel,
  equipmentMatrixSlots,
  isPlayerModelPak,
  readPakZobjs,
} from './player-model';
import { MM_LINK_OFFSETS } from './mm-model-loader';
import { patchOotSwordMetalHighlight } from './equipment-material';

import { ootEquipmentBackMatrix } from './oot-model-loader';

const encoder = new TextEncoder();
const decoder = new TextDecoder();
const PLAYAS_MAGIC = encoder.encode('!PlayAsManifest0');
const MODEL_MAGIC = encoder.encode('MODLOADER64');
const PREPARED_OOT_MAGIC = encoder.encode('HEYLOOKHERE');
const EQUIP_MAGIC = encoder.encode('EQUIPMANIFEST');
const EQUIP_CATEGORY_MAGIC = encoder.encode('EQUIPMENTCAT');
const CONFIG_MAGIC = encoder.encode('OOTMMEQCFG1');
const SEG_SOURCE = 0x06;
const SEG_PLAYER = 0x06;
const SEG_MM_KEEP = 0x04;
const BASE = 0x06000000;

const hylianHandToChildBack = mat4.fromValues(
  -0.7996, -0.4123, -0.0232, 0,
  0.4129, -0.7977, -0.0549, 0,
  0.0046, -0.0594,  0.8979, 0,
  543.2,  -4.45,   -7.88,   1,
);

function n64Matrix(matrix: mat4) {
  const bytes = new Uint8Array(0x40);
  const view = new DataView(bytes.buffer);
  for (let i = 0; i < 16; i++) {
    const fixed = Math.round(matrix[i] * 65536);
    view.setInt16(i * 2, fixed >> 16);
    view.setUint16(0x20 + i * 2, fixed & 0xffff);
  }
  return bytes;
}

const HYLIAN_HAND_TO_CHILD_BACK = n64Matrix(hylianHandToChildBack);
const HYLIAN_CHILD_BACK_TO_HAND = n64Matrix(mat4.invert(mat4.create(), hylianHandToChildBack)!);

class EquipmentObjectEditor {
  private matrixSlots?: number[];
  private readonly segments = new Map<number, Uint8Array>();
  private readonly seenLists = new Map<number, number>();
  private readonly seenSwordLists = new Map<number, number>();
  private readonly reflectedLists = new Set<number>();
  private readonly seenData = new Map<string, number>();
  private readonly chunks: { offset: number; data: Uint8Array }[] = [];
  private outSize = 0;
  private readonly gaps: { start: number; end: number }[] = [];

  constructor(
    private readonly outSegment: number,
    private readonly outBase: number,
    private readonly publicEntries: readonly number[] = [],
  ) {}

  importedShield = false;
  flightBounds?: { min: number[]; max: number[] };

  loadSegment(segment: number, data: Uint8Array | null) {
    if (segment === SEG_SOURCE && this.segments.get(segment) !== data)
      this.matrixSlots = undefined;
    if (data === null)
      this.segments.delete(segment);
    else
      this.segments.set(segment, data);
  }

  private append(data: Uint8Array) {
    const gap = this.gaps.find(range => range.end - range.start >= data.length);
    let offset = this.outSize;
    if (gap) {
      offset = gap.start;
      gap.start = align16(offset + data.length);
    } else {
      for (const entry of this.publicEntries) {
        if (offset < entry + 8 && offset + data.length > entry) {
          if (offset < entry)
            this.gaps.push({ start: offset, end: entry });
          offset = align16(entry + 8);
        }
      }
      this.outSize = align16(offset + data.length);
    }
    this.chunks.push({ offset, data: new Uint8Array(data) });
    return ((this.outSegment << 24) | (this.outBase + offset)) >>> 0;
  }

  private segmentData(address: number, size?: number) {
    const segment = address >>> 24;
    const offset = address & 0x00ffffff;
    const source = this.segments.get(segment);
    if (!source || offset > source.length)
      return null;
    if (size === undefined)
      return source.subarray(offset);
    if (offset + size > source.length) {
      throw new Error(
        `Equipment pointer 0x${address.toString(16)}+0x${size.toString(16)} is out of range`
      );
    }
    return source.subarray(offset, offset + size);
  }

  private listSize(address: number) {
    const data = this.segmentData(address);
    if (!data)
      return 0;
    for (let size = 8; size <= data.length; size += 8) {
      const word = bufReadU32BE(data, size - 8);
      const op = word >>> 24;
      const op2 = (word >>> 16) & 0xff;
      if (op === 0xdf || (op === 0xde && op2 === 0x01))
        return size;
    }
    throw new Error(`Unterminated equipment display list at 0x${address.toString(16)}`);
  }

  private listData(address: number) {
    const size = this.listSize(address);
    return size ? this.segmentData(address, size) : null;
  }

  private copy(address: number, size: number) {
    if (!this.segments.has(address >>> 24))
      return address;
    const key = `${address >>> 0}:${size}`;
    const cached = this.seenData.get(key);
    if (cached !== undefined)
      return cached;
    const data = this.segmentData(address, size);
    if (!data)
      return address;
    const output = this.append(data);
    this.seenData.set(key, output);
    return output;
  }

  processListAddr(address: number, normalizeSwordMetal = false): number {
    if (!this.segments.has(address >>> 24))
      return address;
    const cache = normalizeSwordMetal ? this.seenSwordLists : this.seenLists;
    const cached = cache.get(address >>> 0);
    if (cached !== undefined)
      return cached;
    const data = this.listData(address);
    if (!data)
      return address;
    const output = this.processList(data, normalizeSwordMetal);
    cache.set(address >>> 0, output);
    return output;
  }

  processList(input: Uint8Array, normalizeSwordMetal = false): number {
    const source = normalizeSwordMetal ? this.segments.get(SEG_SOURCE) : undefined;
    const corrected = source ? patchOotSwordMetalHighlight(input, source) : input;
    let reflected = corrected !== input;
    const list = new Uint8Array(corrected);

    for (let offset = 0; offset + 8 <= list.length; offset += 8) {
      const word = bufReadU32BE(list, offset);
      const op = word >>> 24;
      const address = bufReadU32BE(list, offset + 4);

      if (this.importedShield && word === 0xe200001c && address === 0x00507878 &&
        offset + 32 <= list.length && bufReadU32BE(list, offset + 8) === 0xfc119604 &&
        bufReadU32BE(list, offset + 12) === 0xff13ffff && list[offset + 16] === 0xfa &&
        list[offset + 23] === 0xff && list[offset + 24] === 0xd9 &&
        !(bufReadU32BE(list, offset + 28) & 0x10000)) {
        bufWriteU32BE(list, offset + 4, 0x0c193078);
      }
      if (op === 0x01) {
        const count = (word >>> 12) & 0xff;
        if (count) {
          if (this.flightBounds) {
            const vertices = this.segmentData(address, count * 16);
            if (vertices) {
              const view = new DataView(vertices.buffer, vertices.byteOffset, vertices.byteLength);
              for (let v = 0; v < count; v++) {
                for (let axis = 0; axis < 3; axis++) {
                  const value = view.getInt16(v * 16 + axis * 2);
                  this.flightBounds.min[axis] = Math.min(this.flightBounds.min[axis], value);
                  this.flightBounds.max[axis] = Math.max(this.flightBounds.max[axis], value);
                }
              }
            }
          }
          bufWriteU32BE(list, offset + 4, this.copy(address, count * 0x10));
        }
      } else if (op === 0xda && (address >>> 24) === 0x0d && !(address & 0x3f)) {
        const model = this.segments.get(SEG_SOURCE);
        if (model) {
          const slots = this.matrixSlots ??= equipmentMatrixSlots(model);
          const slot = slots[(address & 0xffffff) >>> 6];
          if (slot >= 0)
            bufWriteU32BE(list, offset + 4, 0x0d000000 | (slot << 6));
        }
      } else if (op === 0xda) {
        bufWriteU32BE(list, offset + 4, this.copy(address, 0x40));
      } else if (op === 0xde) {
        const target = this.processListAddr(address, normalizeSwordMetal);
        reflected ||= this.reflectedLists.has(target);
        bufWriteU32BE(list, offset + 4, target);
      } else if (op === 0xfd && this.segments.has(address >>> 24)) {
        const image = modelImageLoad(list, offset, list.length);
        bufWriteU32BE(list, offset + 4, this.copy(address, image.byteLength));
      }
    }

    const output = this.append(list);
    if (reflected)
      this.reflectedLists.add(output);
    return output;
  }

  private appendCommands(words: number[]) {
    const list = new Uint8Array(words.length * 4);
    words.forEach((word, i) => bufWriteU32BE(list, i * 4, word));
    return this.append(list);
  }

  importMesh(item: EquipmentSourceItem, roots: number[], game: EquipmentGame, role: string) {
    const lists = roots.map(root => {
      const normalizeSwordMetal = game === 'oot' && item.family === 'sword' &&
        (role === 'blade' || (role === 'main' && (item.roles.blade?.includes(root) ||
          (!item.roles.blade?.length && item.roles.main?.includes(root)))));
      const address = this.processListAddr(root, normalizeSwordMetal);
      const setup = game === 'oot' || (item.nativeGame === 'oot' && item.family === 'sword')
        ? ootPartMaterial(item.sourceData, root) : [];
      if (this.reflectedLists.has(address)) {
        return this.appendCommands([...setup, 0xde000000, address,
          0xd9f3ffff, 0, 0xd7000002, 0xffffffff, 0xdf000000, 0]);
      }
      return setup.length ? this.appendCommands([...setup, 0xde010000, address]) : address;
    });
    const mesh = lists.length === 1 ? lists[0] : this.append(this.combineListsAddrs(lists));
    if (role === 'childBack' && !item.roles.childBack?.length)
      return this.transformedMesh(mesh, HYLIAN_HAND_TO_CHILD_BACK);
    if (role !== 'childBack' && item.roles.childBack?.length)
      return this.transformedMesh(mesh, HYLIAN_CHILD_BACK_TO_HAND);
    return mesh;
  }

  mmBowWithHandMaterial(mesh: number) {
    return this.appendCommands([
      0xde000000, mesh, 0xe7000000, 0, 0xd7000002, 0xffffffff,
      0xe3001001, 0x00008000, 0xfc127e60, 0xfffff3f8, 0xe200001c, 0xc8112078,
      0xfa000080, 0xffffffff, 0xd9000000, 0x00230405, 0xdf000000, 0,
    ]);
  }

  orientBoomerangForFlight(mesh: number) {
    const bounds = this.flightBounds;
    if (!bounds || !Number.isFinite(bounds.min[0]))
      return mesh;
    const [x, y, z] = bounds.min.map((min, i) => Math.round((min + bounds.max[i]) / 2));
    const matrix = new Uint8Array(0x40);
    const integers = new DataView(matrix.buffer);
    [0, 0, -1, 0, 1, 0, 0, 0, 0, -1, 0, 0, -y, z, x, 1].forEach((n, i) => integers.setInt16(i * 2, n));
    return this.transformedMesh(mesh, matrix);
  }

  transformedMesh(mesh: number, matrix: Uint8Array) {
    const words = [0xda380000, this.append(matrix), 0xde000000, mesh, 0xd8380002, 0x40, 0xdf000000, 0];
    return this.appendCommands(words);
  }

  combineListsAddrs(lists: number[]) {
    const data = new Uint8Array(lists.length * 8);
    for (let i = 0; i < lists.length; ++i) {
      bufWriteU32BE(
        data,
        i * 8,
        (0xde000000 | (i === lists.length - 1 ? 0x00010000 : 0)) >>> 0,
      );
      bufWriteU32BE(data, i * 8 + 4, lists[i]);
    }
    return data;
  }

  build() {
    const data = new Uint8Array(Math.max(this.outSize, ...this.publicEntries.map(offset => align16(offset + 8))));
    for (const chunk of this.chunks)
      data.set(chunk.data, chunk.offset);
    return { data };
  }
}

export type EquipmentAge = 'child' | 'adult';

export type { EquipmentRule } from '@ootmm/core';

export type EquipmentFileConfig = {
  version: 1;
  game: EquipmentGame;
  rules: EquipmentRule[];
};

export type EquipmentSourceItem = {
  sourceId: string;
  sourcePath?: string;
  label: string;
  family: EquipmentFamily;
  semantic: string;
  nativeGame: EquipmentGame | null;
  sourceData: Uint8Array;
  roles: Record<string, number[]>;
};

export type EquipmentResolvedOverride = EquipmentSourceItem & {
  targetId: string;
  sourceName: string;
  stackOrder?: number;
};

const TARGET_BY_ID = new Map(EQUIPMENT_TARGETS.map((target) => [target.id, target]));

function findBytes(data: Uint8Array, value: Uint8Array, start = 0) {
  for (let i = Math.max(0, start); i + value.length <= data.length; ++i) {
    if (bufMatches(data, i, value))
      return i;
  }
  return -1;
}

function readCString(data: Uint8Array, offset: number, max = data.length) {
  let end = offset;
  while (end < max && data[end] !== 0 && data[end] !== 0xff)
    ++end;
  return decoder.decode(data.subarray(offset, end)).trim();
}

function componentKey(value: string) {
  return value.trim().toLowerCase().replace(/[ .-]+/g, '_');
}

export function stripEquipmentConfig(data: Uint8Array): { data: Uint8Array; config: EquipmentFileConfig | null } {
  if (data.length < CONFIG_MAGIC.length + 4)
    return { data, config: null };
  const magicOffset = data.length - CONFIG_MAGIC.length;
  if (!bufMatches(data, magicOffset, CONFIG_MAGIC))
    return { data, config: null };
  const lenOffset = magicOffset - 4;
  if (lenOffset < 0)
    return { data, config: null };
  const jsonLength = bufReadU32BE(data, lenOffset);
  const jsonOffset = lenOffset - jsonLength;
  if (jsonOffset < 0)
    throw new Error('Invalid equipment cosmetic configuration trailer');
  let parsed: unknown;
  try {
    parsed = JSON.parse(decoder.decode(data.subarray(jsonOffset, lenOffset)));
  } catch {
    throw new Error('Invalid equipment cosmetic configuration JSON');
  }
  if (!parsed || typeof parsed !== 'object')
    throw new Error('Invalid equipment cosmetic configuration');
  const obj = parsed as Partial<EquipmentFileConfig>;
  if (obj.version !== 1 || (obj.game !== 'oot' && obj.game !== 'mm') || !Array.isArray(obj.rules)) {
    throw new Error('Unsupported equipment cosmetic configuration');
  }
  const rules: EquipmentRule[] = obj.rules.filter((rule): rule is EquipmentRule => {
    return !!rule && typeof rule === 'object' && typeof (rule as EquipmentRule).sourceId === 'string' &&
      ((rule as EquipmentRule).targetId === null || typeof (rule as EquipmentRule).targetId === 'string');
  });
  return { data: data.subarray(0, jsonOffset), config: { version: 1, game: obj.game, rules } };
}

function parsePlayAsManifest(data: Uint8Array) {
  const start = findBytes(data, PLAYAS_MAGIC);
  if (start === -1)
    return null;
  const header = start + PLAYAS_MAGIC.length;
  if (header + 2 > data.length || data[header] !== 0)
    throw new Error('Invalid PlayAs manifest');
  const count = data[header + 1];
  const entries = new Map<string, number>();
  let offset = header + 2;
  for (let i = 0; i < count; ++i) {
    let end = offset;
    while (end < data.length && data[end] !== 0)
      ++end;
    if (end >= data.length || end + 5 > data.length)
      throw new Error('Invalid PlayAs manifest entry');
    const name = decoder.decode(data.subarray(offset, end));
    const pointer = bufReadU32BE(data, end + 1) & 0x00ffffff;
    if (pointer < data.length)
      entries.set(name, (SEG_SOURCE << 24) | pointer);
    offset = end + 5;
  }
  return { entries, ...classifyPlayerModel(data) };
}

function roots(entries: Map<string, number>, ...names: string[]) {
  return names.flatMap((name) => {
    const value = entries.get(name);
    return value === undefined ? [] : [value];
  });
}

function meshBounds(data: Uint8Array, root: number, minX = -Infinity, maxX = Infinity) {
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const min = vec3.fromValues(Infinity, Infinity, Infinity);
  const max = vec3.fromValues(-Infinity, -Infinity, -Infinity);
  for (let p = root & 0xffffff; p + 8 <= data.length; p += 8) {
    const op = data[p];
    if (op === 0xdf)
      return Number.isFinite(min[0]) ? { min, max } : null;
    if (op === 0xda || op === 0xde || (op >= 0x02 && op <= 0x04))
      return null;
    if (op !== 0x01)
      continue;
    const address = bufReadU32BE(data, p + 4);
    const start = address & 0xffffff;
    const count = (bufReadU32BE(data, p) >>> 12) & 0xff;
    if ((address >>> 24) !== SEG_SOURCE || start + count * 16 > data.length)
      return null;
    for (let i = 0; i < count; i++) {
      const v = start + i * 16;
      const x = view.getInt16(v);
      if (x < minX || x > maxX)
        continue;
      for (let axis = 0; axis < 3; axis++) {
        const value = view.getInt16(v + axis * 2);
        min[axis] = Math.min(min[axis], value);
        max[axis] = Math.max(max[axis], value);
      }
    }
  }
  return null;
}

function isMarkerMesh(data: Uint8Array, root: number) {
  if (data[root & 0xffffff] === 0xdf)
    return true;
  const bounds = meshBounds(data, root);
  return !!bounds && [0, 1, 2].every(axis => bounds.max[axis] - bounds.min[axis] <= 2);
}

function childSwordBackMatrix({ semantic, roles, sourceData }: EquipmentSourceItem) {
  if (semantic !== 'kokiri-sword' || roles.main?.length !== 1 || roles.hilt?.length || roles.blade?.length ||
    !roles.sheath?.every(ptr => isMarkerMesh(sourceData, ptr)))
    return;
  const root = roles.main[0];
  const bounds = meshBounds(sourceData, root);
  if (!bounds || bounds.min[0] >= 0 || bounds.max[0] <= 0)
    return;
  const { min, max } = bounds;
  const span = (max[0] - min[0]) / 8;
  const base = meshBounds(sourceData, root, min[0], min[0] + span)!;
  const end = meshBounds(sourceData, root, max[0] - span, max[0])!;
  const grip = vec3.lerp(vec3.create(), base.min, base.max, 0.5);
  const tip = vec3.lerp(vec3.create(), end.min, end.max, 0.5);
  const axis = vec3.subtract(vec3.create(), tip, grip);
  const origin = vec3.scaleAndAdd(vec3.create(), grip, axis, -grip[0] / axis[0]);
  const rotation = quat.rotationTo(quat.create(), vec3.normalize(axis, axis), [1, 0, 0]);
  const matrix = mat4.fromRotationTranslation(mat4.create(), rotation, [-440, 0, 0]);
  return n64Matrix(mat4.translate(matrix, matrix, vec3.negate(origin, origin)));
}

function addItem(out: EquipmentSourceItem[], part: string, data: Uint8Array, game: EquipmentGame | null,
  localId: string, label: string, family: EquipmentFamily, semantic: string,
  roles: Record<string, number[]>, required: string) {
  if (!(roles[required]?.length))
    return;
  if (game === 'oot' && family === 'sword' && roles.blade?.length &&
    roles.hilt?.length === 1 && roles.sheath?.length === 1 &&
    isMarkerMesh(data, roles.hilt[0]) && isMarkerMesh(data, roles.sheath[0])) {
    roles = { main: roles.blade, sheath: roles.sheath };
  }
  out.push({
    sourceId: `${part}::${localId}`,
    label,
    family,
    semantic,
    nativeGame: game,
    sourceData: data,
    roles,
  });
}

function detectPlayAs(data: Uint8Array, part: string): EquipmentSourceItem[] {
  const manifest = parsePlayAsManifest(data);
  if (!manifest)
    return [];
  const e = manifest.entries;
  const g = manifest.game;
  const out: EquipmentSourceItem[] = [];

  if (g !== 'mm') {
    addItem(out, part, data, 'oot', 'oot-kokiri-sword', 'Kokiri Sword', 'sword', 'kokiri-sword', { hilt: roots(e, 'Hilt.1'), sheath: roots(e, 'Sheath'), blade: roots(e, 'Blade.1') }, 'blade');
    addItem(out, part, data, 'oot', 'oot-master-sword', 'Master Sword', 'sword', 'master-sword', { hilt: roots(e, 'Hilt.2'), sheath: roots(e, 'Sheath'), blade: roots(e, 'Blade.2') }, 'blade');
    addItem(out, part, data, 'oot', 'oot-biggoron-sword', 'Biggoron Sword', 'sword', 'biggoron-sword', { hilt: roots(e, 'Hilt.3'), sheath: roots(e, 'Sheath'), blade: roots(e, 'Blade.3') }, 'blade');
    addItem(out, part, data, 'oot', 'oot-biggoron-broken', 'Broken Biggoron Sword', 'sword', 'biggoron-broken', { hilt: roots(e, 'Hilt.3'), sheath: roots(e, 'Sheath'), blade: roots(e, 'Broken.Blade.3') }, 'blade');
    addItem(out, part, data, 'oot', 'oot-deku-shield', 'Deku Shield', 'shield', 'deku-shield', { main: roots(e, 'Shield.1') }, 'main');
    const hylianRole = manifest.age === 'child' ? 'childBack' : 'main';
    addItem(out, part, data, 'oot', 'oot-hylian-shield', 'Hylian Shield', 'shield', 'hylian-shield', { [hylianRole]: roots(e, 'Shield.2') }, hylianRole);
    addItem(out, part, data, 'oot', 'oot-mirror-shield', 'Mirror Shield', 'shield', 'mirror-shield', { main: roots(e, 'Shield.3') }, 'main');
    addItem(out, part, data, 'oot', 'oot-hammer', 'Megaton Hammer', 'equipment', 'hammer', { main: roots(e, 'Hammer') }, 'main');
    addItem(out, part, data, 'oot', 'oot-bow', 'Fairy Bow', 'equipment', 'bow', { main: roots(e, 'Bow'), string: roots(e, 'Bow.String') }, 'main');
    addItem(out, part, data, 'oot', 'oot-hookshot', 'Hookshot', 'equipment', 'hookshot', { main: roots(e, 'Hookshot'), spike: roots(e, 'Hookshot.Spike'), chain: roots(e, 'Hookshot.Chain'), reticle: roots(e, 'Hookshot.Aiming.Reticule'), fps: roots(e, 'FPS.Hookshot') }, 'main');
    addItem(out, part, data, 'oot', 'oot-slingshot', 'Fairy Slingshot', 'equipment', 'slingshot', { main: roots(e, 'Slingshot'), string: roots(e, 'Slingshot.String') }, 'main');
    addItem(out, part, data, 'oot', 'oot-boomerang', 'Boomerang', 'equipment', 'boomerang', { main: roots(e, 'Boomerang') }, 'main');
    addItem(out, part, data, 'oot', 'oot-ocarina-fairy', 'Fairy Ocarina', 'equipment', 'ocarina-fairy', { main: roots(e, 'Ocarina.1') }, 'main');
    addItem(out, part, data, 'oot', 'oot-ocarina-time', 'Ocarina of Time', 'equipment', 'ocarina-time', { main: roots(e, 'Ocarina.2') }, 'main');
    addItem(out, part, data, 'oot', 'oot-deku-stick', 'Deku Stick', 'equipment', 'deku-stick', { main: roots(e, 'DekuStick') }, 'main');
    addItem(out, part, data, 'oot', 'oot-iron-boots', 'Iron Boots', 'equipment', 'boots-iron', { left: roots(e, 'Foot.2.L'), right: roots(e, 'Foot.2.R') }, 'left');
    addItem(out, part, data, 'oot', 'oot-hover-boots', 'Hover Boots', 'equipment', 'boots-hover', { left: roots(e, 'Foot.3.L'), right: roots(e, 'Foot.3.R') }, 'left');
    addItem(out, part, data, 'oot', 'oot-gauntlets', 'Gauntlets', 'equipment', 'gauntlets', {
      lforearm: roots(e, 'Gauntlet.Forearm.L'), lhand: roots(e, 'Gauntlet.Hand.L'), lfist: roots(e, 'Gauntlet.Fist.L'),
      rforearm: roots(e, 'Gauntlet.Forearm.R'), rhand: roots(e, 'Gauntlet.Hand.R'), rfist: roots(e, 'Gauntlet.Fist.R'),
    }, 'lforearm');
    const masks: [string, string, string][] = [
      ['Bunny', 'Bunny Hood', 'mask-bunny'], ['Skull', 'Skull Mask', 'mask-skull'], ['Spooky', 'Spooky Mask', 'mask-spooky'],
      ['Gerudo', 'Gerudo Mask', 'mask-gerudo'], ['Goron', 'Goron Mask', 'mask-goron'], ['Keaton', 'Keaton Mask', 'mask-keaton'],
      ['Truth', 'Mask of Truth', 'mask-truth'], ['Zora', 'Zora Mask', 'mask-zora'],
    ];
    for (const [manifestName, label, semantic] of masks) {
      addItem(out, part, data, 'oot', `oot-${semantic}`, label, 'equipment', semantic, { main: roots(e, `Mask.${manifestName}`) }, 'main');
    }
  }

  if (g === 'mm') {
    addItem(out, part, data, 'mm', 'mm-kokiri-sword', 'Kokiri Sword', 'sword', 'kokiri-sword', { hilt: roots(e, 'Hilt.1'), sheath: roots(e, 'Sheath.1'), blade: roots(e, 'Blade.1') }, 'blade');
    addItem(out, part, data, 'mm', 'mm-razor-sword', 'Razor Sword', 'sword', 'razor-sword', { hilt: roots(e, 'Hilt.2'), sheath: roots(e, 'Sheath.2'), blade: roots(e, 'Blade.2') }, 'blade');
    addItem(out, part, data, 'mm', 'mm-gilded-sword', 'Gilded Sword', 'sword', 'gilded-sword', { hilt: roots(e, 'Hilt.3'), sheath: roots(e, 'Sheath.3'), blade: roots(e, 'Blade.3') }, 'blade');
    addItem(out, part, data, 'mm', 'mm-great-fairy-sword', 'Great Fairy Sword', 'sword', 'great-fairy-sword', { main: roots(e, 'Sword.4') }, 'main');
    addItem(out, part, data, 'mm', 'mm-hero-shield', 'Hero\'s Shield', 'shield', 'hero-shield', { main: roots(e, 'Shield.1') }, 'main');
    addItem(out, part, data, 'mm', 'mm-mirror-shield', 'Mirror Shield', 'shield', 'mirror-shield', { body: roots(e, 'Shield.2'), face: roots(e, 'Shield.2.Face') }, 'body');
    addItem(out, part, data, 'mm', 'mm-bow', 'Hero\'s Bow', 'equipment', 'bow', { main: roots(e, 'Bow'), string: roots(e, 'Bow.String') }, 'main');
    addItem(out, part, data, 'mm', 'mm-hookshot', 'Hookshot', 'equipment', 'hookshot', { main: roots(e, 'Hookshot'), spike: roots(e, 'Hookshot.Spike') }, 'main');
    addItem(out, part, data, 'mm', 'mm-ocarina-time', 'Ocarina of Time', 'equipment', 'ocarina-time', { main: roots(e, 'Ocarina.2') }, 'main');
  }

  return out;
}

type Dedicated = { category: string; game: EquipmentGame | null; components: Map<string, number[]>; roots: number[] };

function collectDedicatedComponents(value: unknown, rootTable: number[]) {
  const components = new Map<string, number[]>();
  let oot = false;
  let mm = false;
  const visit = (item: unknown, path: string[]) => {
    if (!item || typeof item !== 'object' || Array.isArray(item))
      return;
    for (const [key, child] of Object.entries(item as Record<string, unknown>)) {
      const nextPath = [...path, key];
      if (/^\d+$/.test(key) && typeof child === 'string') {
        const index = Number(key);
        if (index >= 0 && index < rootTable.length) {
          const name = componentKey(child);
          const list = components.get(name) ?? [];
          if (!list.includes(rootTable[index]))
            list.push(rootTable[index]);
          components.set(name, list);
          if (nextPath.some((p) => p.toUpperCase() === 'OOT'))
            oot = true;
          if (nextPath.some((p) => p.toUpperCase() === 'MM'))
            mm = true;
        }
      } else
        visit(child, nextPath);
    }
  };
  visit(value, []);
  return { components, game: oot && !mm ? 'oot' as const : mm && !oot ? 'mm' as const : null };
}

function parseDedicated(data: Uint8Array): Dedicated | null {
  const manifestOffset = findBytes(data, EQUIP_MAGIC);
  if (manifestOffset === -1)
    return null;
  let modelOffset = -1;
  for (let pos = 0; ;) {
    const next = findBytes(data, MODEL_MAGIC, pos);
    if (next === -1 || next >= manifestOffset)
      break;
    modelOffset = next;
    pos = next + 1;
  }
  if (modelOffset === -1 || modelOffset + 0x10 > data.length)
    throw new Error('Equipment zobj has no MODLOADER64 root table');
  const count = bufReadU32BE(data, modelOffset + 0x0c);
  if (count > 0x100 || modelOffset + 0x10 + count * 8 > data.length)
    throw new Error('Invalid equipment root table');
  const rootTable: number[] = [];
  for (let i = 0; i < count; ++i) {
    const entry = modelOffset + 0x10 + i * 8;
    const pointer = bufReadU32BE(data, entry + 4);
    if (data[entry] !== 0xde || (pointer >>> 24) !== SEG_SOURCE || (pointer & 0xffffff) >= data.length)
      throw new Error('Invalid equipment root pointer');
    rootTable.push(pointer);
  }
  const jsonStart = findBytes(data, encoder.encode('{'), manifestOffset + EQUIP_MAGIC.length);
  if (jsonStart === -1)
    throw new Error('Equipment manifest JSON missing');
  let jsonEnd = jsonStart;
  while (jsonEnd < data.length && data[jsonEnd] !== 0 && data[jsonEnd] !== 0xff)
    ++jsonEnd;
  let json: unknown;
  try { json = JSON.parse(decoder.decode(data.subarray(jsonStart, jsonEnd))); }
  catch { throw new Error('Invalid EQUIPMANIFEST JSON'); }
  const categoryOffset = findBytes(data, EQUIP_CATEGORY_MAGIC, jsonEnd);
  const category = categoryOffset === -1 ? '' : readCString(data, categoryOffset + 0x10, Math.min(data.length, categoryOffset + 0x100));
  const collected = collectDedicatedComponents(json, rootTable);
  return { category, game: collected.game, components: collected.components, roots: rootTable };
}

function dedicatedKind(eq: Dedicated) {
  const category = normalizeEquipmentName(eq.category);
  const components = normalizeEquipmentName([...eq.components.keys()].join(' '));
  const tests: [RegExp, EquipmentFamily, string, string][] = [
    [/broken.*(biggoron|giant)|broken.*sword/, 'sword', 'biggoron-broken', 'Broken Biggoron Sword'],
    [/biggoron|giant.*knife|sword2/, 'sword', 'biggoron-sword', 'Biggoron Sword'],
    [/master.*sword|sword1/, 'sword', 'master-sword', 'Master Sword'],
    [/kokiri.*sword/, 'sword', 'kokiri-sword', 'Kokiri Sword'],
    [/razor.*sword/, 'sword', 'razor-sword', 'Razor Sword'],
    [/gilded.*sword/, 'sword', 'gilded-sword', 'Gilded Sword'],
    [/great.*fairy.*sword|gfsword/, 'sword', 'great-fairy-sword', 'Great Fairy Sword'],
    [/deku.*shield/, 'shield', 'deku-shield', 'Deku Shield'],
    [/hylian.*shield/, 'shield', 'hylian-shield', 'Hylian Shield'],
    [/hero.*shield/, 'shield', 'hero-shield', 'Hero\'s Shield'],
    [/mirror.*shield|shield.*mirror/, 'shield', 'mirror-shield', 'Mirror Shield'],
    [/hammer/, 'equipment', 'hammer', 'Megaton Hammer'], [/boomerang/, 'equipment', 'boomerang', 'Boomerang'],
    [/slingshot/, 'equipment', 'slingshot', 'Fairy Slingshot'], [/hookshot|longshot/, 'equipment', 'hookshot', 'Hookshot'],
    [/bow/, 'equipment', 'bow', 'Bow'], [/fairy.*ocarina/, 'equipment', 'ocarina-fairy', 'Fairy Ocarina'],
    [/ocarina/, 'equipment', 'ocarina-time', 'Ocarina of Time'], [/deku.*stick/, 'equipment', 'deku-stick', 'Deku Stick'],
    [/iron.*boot/, 'equipment', 'boots-iron', 'Iron Boots'], [/hover.*boot/, 'equipment', 'boots-hover', 'Hover Boots'],
    [/gauntlet/, 'equipment', 'gauntlets', 'Gauntlets'],
  ];
  const test = tests.find(([re]) => re.test(category)) ?? tests.find(([re]) => re.test(components));
  if (test)
    return { family: test[1], semantic: test[2], label: test[3] };
  return null;
}

function dedicatedRoles(eq: Dedicated, family: EquipmentFamily) {
  const roles: Record<string, number[]> = {};
  const add = (role: string, root: number) => { (roles[role] ??= []).push(root); };
  for (const [name, values] of eq.components) {
    let role = 'main';
    if (family === 'sword') {
      if (/sheath|scabbard/.test(name))
        role = 'sheath';
      else if (/hilt|handle/.test(name))
        role = 'hilt';
      else if (/blade/.test(name))
        role = 'blade';
    } else if (family === 'shield') {
      if (/face/.test(name))
        role = 'face';
      else
        role = 'body';
    } else {
      if (eq.category.toLowerCase().includes('boomerang') && /flight|flying|thrown/.test(name))
        role = 'flight';
      else if (/string/.test(name))
        role = 'string';
      else if (/spike|hook/.test(name) && !/hookshot$/.test(name))
        role = 'spike';
      else if (/chain/.test(name))
        role = 'chain';
      else if (/retic/.test(name))
        role = 'reticle';
      else if (/fps|first_person|firstperson/.test(name))
        role = 'fps';
      else if (/_l$|left/.test(name))
        role = 'left';
      else if (/_r$|right/.test(name))
        role = 'right';
    }
    for (const root of values)
      add(role, root);
  }
  if (Object.keys(roles).length === 0 && eq.roots.length)
    roles.main = [...eq.roots];
  return roles;
}

function detectDedicated(data: Uint8Array, part: string) {
  const eq = parseDedicated(data);
  if (!eq)
    return [];
  const kind = dedicatedKind(eq);
  if (!kind)
    return [];
  return [{
    sourceId: `${part}::dedicated-${kind.semantic}`,
    label: eq.category || kind.label,
    family: kind.family,
    semantic: kind.semantic,
    nativeGame: eq.game,
    sourceData: data,
    roles: dedicatedRoles(eq, kind.family),
  } satisfies EquipmentSourceItem];
}

function preparedLutRoot(data: Uint8Array, lut: number | undefined) {
  if (lut === undefined)
    return null;
  const offset = lut & 0x00ffffff;
  if (offset < 0 || offset + 8 > data.length)
    return null;

  const command = bufReadU32BE(data, offset);
  const pointer = bufReadU32BE(data, offset + 4);
  const opcode = command >>> 24;
  const rootOffset = pointer & 0x00ffffff;

  if (opcode !== 0xde || (pointer >>> 24) !== SEG_SOURCE || rootOffset >= data.length)
    return null;
  if (rootOffset + 8 <= data.length && data[rootOffset] === 0xdf)
    return null;

  return pointer;
}

function detectPreparedPlayerModel(data: Uint8Array, part: string): EquipmentSourceItem[] {
  if (!preparedPlayerModel(data))
    return [];

  const classified = classifyPlayerModel(data);
  if (classified.game !== 'oot' && classified.game !== 'mm')
    return [];

  const patches = classified.game === 'oot' ? OOT_PATCHES : MM_PLAYER_PATCHES;
  const grouped = new Map<string, EquipmentSourceItem>();

  for (const patch of patches) {
    if (patch.game !== classified.game)
      continue;
    if (patch.age && classified.age && patch.age !== classified.age)
      continue;

    const target = TARGET_BY_ID.get(patch.id);
    if (!target)
      continue;

    let item = grouped.get(patch.id);
    if (!item) {
      item = {
        sourceId: `${part}::prepared-${patch.id.replace(/:/g, '-')}`,
        label: target.label,
        family: target.family,
        semantic: target.semantic,
        nativeGame: classified.game,
        sourceData: data,
        roles: {},
      };
      grouped.set(patch.id, item);
    }

    for (const slot of patch.slots) {
      const root = preparedLutRoot(data, slot.lut);
      if (root === null)
        continue;
      const list = item.roles[slot.role] ?? [];
      if (!list.includes(root))
        list.push(root);
      item.roles[slot.role] = list;
    }
  }

  if (classified.game === 'oot') {
    const offsets = classified.age === 'child' ? OOT_LINK_CHILD_OFFSETS : OOT_LINK_ADULT_OFFSETS;
    const sheath = preparedLutRoot(data, offsets.LUT_DL_SWORD_SHEATH);
    for (const item of grouped.values()) {
      if (sheath && item.family === 'sword')
        item.roles.sheath = [sheath];
    }
  }

  return [...grouped.values()].filter((item) =>
    Object.entries(item.roles).some(([role, list]) => role !== 'sheath' && list.length > 0)
  );
}

async function detectZobj(data: Uint8Array, part: string) {
  const dedicated = detectDedicated(data, part);
  if (dedicated.length)
    return dedicated;

  const playAs = detectPlayAs(data, part);
  if (playAs.length)
    return playAs;

  return detectPreparedPlayerModel(data, part);
}

export { equipmentTargetOptions as targetsForSourceItem, defaultEquipmentTarget as defaultTargetForSourceItem } from '@ootmm/core';

async function inspectRawEquipment(data: Uint8Array): Promise<EquipmentSourceItem[]> {
  if (!isPlayerModelPak(data))
    return detectZobj(data, 'asset');
  const out: EquipmentSourceItem[] = [];
  for (const zobj of await readPakZobjs(data)) {
    for (const item of await detectZobj(zobj.data, zobj.name))
      out.push({ ...item, sourcePath: zobj.name });
  }
  return out;
}

export async function inspectEquipmentInput(data: Uint8Array) {
  const stripped = stripEquipmentConfig(data);
  return { items: await inspectRawEquipment(stripped.data), config: stripped.config };
}

export async function resolveEquipmentInput(data: Uint8Array, sourceName: string): Promise<EquipmentResolvedOverride[]> {
  const stripped = stripEquipmentConfig(data);
  const items = await inspectRawEquipment(stripped.data);
  if (!items.length)
    throw new Error(`${sourceName} contains no supported equipment`);
  const config = stripped.config;
  const game = config?.game ?? items.find((item) => item.nativeGame)?.nativeGame ?? null;
  if (!game)
    throw new Error(`${sourceName} is game-ambiguous; add it from the OoT or MM equipment section so it gets a game configuration`);

  const out: EquipmentResolvedOverride[] = [];
  const sources = new Map(items.map(item => [item.sourceId, item]));
  for (const rule of config?.rules ?? []) {
    if (rule.targetId !== null && !sources.has(rule.sourceId))
      throw new Error(`${sourceName}: equipment assignment ${rule.sourceId} no longer matches the model; remove/re-add the file and select its targets again`);
  }
  for (const [targetId, sourceId] of equipmentTargetOwners(items, game, config?.rules)) {
    const item = sources.get(sourceId)!;
    const target = TARGET_BY_ID.get(targetId);
    if (!target || target.game !== game)
      throw new Error(`${sourceName}: invalid equipment target ${targetId}`);
    const allowed = equipmentTargetOptions(item, game).some((candidate) => candidate.id === targetId);
    if (!allowed)
      throw new Error(`${sourceName}: ${item.label} cannot target ${target.label}`);
    out.push({ ...item, targetId, sourceName });
  }
  return out;
}

function writeCall(data: Uint8Array, offset: number, target: number, push = false) {
  if (offset < 0 || offset + 8 > data.length)
    throw new Error(`Equipment target offset out of range: 0x${offset.toString(16)}`);
  bufWriteU32BE(data, offset, push ? 0xde000000 : 0xde010000);
  bufWriteU32BE(data, offset + 4, target);
}

function preparedPlayerModel(data: Uint8Array) {
  return data.length > 0x500b &&
    (bufMatches(data, 0x5000, MODEL_MAGIC) || bufMatches(data, 0x5000, PREPARED_OOT_MAGIC));
}

type Slot = { role: string; piece?: string; lut?: number; raw?: number; rawResume?: number };
type TargetPatch = { id: string; game: EquipmentGame; age?: EquipmentAge; slots: Slot[] };

const OOT_PATCHES: TargetPatch[] = [
  { id: 'oot:sword:kokiri', game: 'oot', age: 'child', slots: [
      { role: 'hilt', piece: 'Hilt.1', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_SWORD_HILT, raw: 0x14048, rawResume: 0x14110 },
      { role: 'blade', piece: 'Blade.1', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_SWORD_BLADE, raw: 0x14110 },
    ] },
  { id: 'oot:sword:master', game: 'oot', age: 'adult', slots: [
      { role: 'hilt', piece: 'Hilt.2', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_SWORD_HILT, raw: 0x22060 },
      { role: 'blade', piece: 'Blade.2', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_SWORD_BLADE, raw: 0x21f78 },
    ] },
  { id: 'oot:sword:master', game: 'oot', age: 'child', slots: [
      { role: 'main', piece: 'Blade.2', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_MASTER_SWORD, raw: 0x15698 },
    ] },
  { id: 'oot:sword:biggoron', game: 'oot', age: 'adult', slots: [
      { role: 'hilt', piece: 'Hilt.3', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_LONGSWORD_HILT, raw: 0x238c8 },
      { role: 'blade', piece: 'Blade.3', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_LONGSWORD_BLADE, raw: 0x23a28 },
    ] },
  { id: 'oot:sword:biggoron-broken', game: 'oot', age: 'adult', slots: [
      { role: 'hilt', piece: 'Hilt.3', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_LONGSWORD_HILT, raw: 0x238c8 },
      { role: 'blade', piece: 'Broken.Blade.3', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_LONGSWORD_BROKEN, raw: 0x23eb0 },
    ] },
  { id: 'oot:shield:deku', game: 'oot', age: 'child', slots: [
      { role: 'main', piece: 'Shield.1', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_SHIELD_DEKU, raw: 0x14440 },
    ] },
  { id: 'oot:shield:hylian', game: 'oot', age: 'adult', slots: [
      { role: 'main', piece: 'Shield.2', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_SHIELD_HYLIAN, raw: 0x22970 },
    ] },
  { id: 'oot:shield:hylian', game: 'oot', age: 'child', slots: [
      { role: 'childBack', piece: 'Shield.2', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_SHIELD_HYLIAN_BACK, raw: 0x14c30 },
    ] },
  { id: 'oot:shield:mirror', game: 'oot', age: 'adult', slots: [
      { role: 'main', piece: 'Shield.3', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_SHIELD_MIRROR, raw: 0x241c0 },
    ] },
  { id: 'oot:hammer', game: 'oot', age: 'adult', slots: [
      { role: 'main', piece: 'Hammer', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_HAMMER, raw: 0x233e0 },
    ] },
  { id: 'oot:bow', game: 'oot', age: 'adult', slots: [
      { role: 'main', piece: 'Bow', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_BOW, raw: 0x22da8 },
      { role: 'string', piece: 'Bow.String', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_BOW_STRING, raw: 0x2b108 },
    ] },
  { id: 'oot:hookshot', game: 'oot', age: 'adult', slots: [
      { role: 'main', piece: 'Hookshot', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_HOOKSHOT, raw: 0x24d70 },
      { role: 'spike', piece: 'Hookshot.Spike', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_HOOKSHOT_HOOK, raw: 0x2b288 },
      { role: 'chain', piece: 'Hookshot.Chain', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_HOOKSHOT_CHAIN, raw: 0x2aff0 },
      { role: 'reticle', piece: 'Hookshot.Aiming.Reticule', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_HOOKSHOT_AIM, raw: 0x2cb48 },
      { role: 'fps', piece: 'FPS.Hookshot', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_FPS_HOOKSHOT, raw: 0x2a738 },
    ] },
  { id: 'oot:slingshot', game: 'oot', age: 'child', slots: [
      { role: 'main', piece: 'Slingshot', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_SLINGSHOT, raw: 0x15f08 },
      { role: 'string', piece: 'Slingshot.String', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_SLINGSHOT_STRING, raw: 0x221a8 },
    ] },
  { id: 'oot:boomerang', game: 'oot', age: 'child', slots: [
      { role: 'main', piece: 'Boomerang', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_BOOMERANG, raw: 0x14660 },
    ] },
  { id: 'oot:ocarina-fairy', game: 'oot', age: 'child', slots: [
      { role: 'main', piece: 'Ocarina.1', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_OCARINA_FAIRY, raw: 0x15ba8 },
    ] },
  { id: 'oot:ocarina-time', game: 'oot', age: 'child', slots: [
      { role: 'main', piece: 'Ocarina.2', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_OCARINA_TIME, raw: 0x15ab8 },
    ] },
  { id: 'oot:ocarina-time', game: 'oot', age: 'adult', slots: [
      { role: 'main', piece: 'Ocarina.2', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_OCARINA_TIME, raw: 0x248d8 },
    ] },
  { id: 'oot:deku-stick', game: 'oot', age: 'child', slots: [
      { role: 'main', piece: 'DekuStick', lut: OOT_LINK_CHILD_OFFSETS.LUT_DL_DEKU_STICK, raw: 0x06cc0 },
    ] },
  { id: 'oot:boots-iron', game: 'oot', age: 'adult', slots: [
      { role: 'left', piece: 'Foot.2.L', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_BOOT_LIRON, raw: 0x25918 },
      { role: 'right', piece: 'Foot.2.R', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_BOOT_RIRON, raw: 0x25a60 },
    ] },
  { id: 'oot:boots-hover', game: 'oot', age: 'adult', slots: [
      { role: 'left', piece: 'Foot.3.L', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_BOOT_LHOVER, raw: 0x25ba8 },
      { role: 'right', piece: 'Foot.3.R', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_BOOT_RHOVER, raw: 0x25db0 },
    ] },
  { id: 'oot:gauntlets', game: 'oot', age: 'adult', slots: [
      { role: 'lforearm', piece: 'Gauntlet.Forearm.L', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_UPGRADE_LFOREARM, raw: 0x25218 },
      { role: 'lhand', piece: 'Gauntlet.Hand.L', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_UPGRADE_LHAND, raw: 0x252d8 },
      { role: 'lfist', piece: 'Gauntlet.Fist.L', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_UPGRADE_LFIST, raw: 0x25438 },
      { role: 'rforearm', piece: 'Gauntlet.Forearm.R', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_UPGRADE_RFOREARM, raw: 0x25598 },
      { role: 'rhand', piece: 'Gauntlet.Hand.R', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_UPGRADE_RHAND, raw: 0x25658 },
      { role: 'rfist', piece: 'Gauntlet.Fist.R', lut: OOT_LINK_ADULT_OFFSETS.LUT_DL_UPGRADE_RFIST, raw: 0x257b8 },
    ] },
  ...([
    ['oot:mask-bunny', OOT_LINK_CHILD_OFFSETS.LUT_DL_MASK_BUNNY, 0x2ca38, 'Mask.Bunny'],
    ['oot:mask-skull', OOT_LINK_CHILD_OFFSETS.LUT_DL_MASK_SKULL, 0x2ad40, 'Mask.Skull'],
    ['oot:mask-spooky', OOT_LINK_CHILD_OFFSETS.LUT_DL_MASK_SPOOKY, 0x2af70, 'Mask.Spooky'],
    ['oot:mask-gerudo', OOT_LINK_CHILD_OFFSETS.LUT_DL_MASK_GERUDO, 0x2b788, 'Mask.Gerudo'],
    ['oot:mask-goron', OOT_LINK_CHILD_OFFSETS.LUT_DL_MASK_GORON, 0x2b350, 'Mask.Goron'],
    ['oot:mask-keaton', OOT_LINK_CHILD_OFFSETS.LUT_DL_MASK_KEATON, 0x2b060, 'Mask.Keaton'],
    ['oot:mask-truth', OOT_LINK_CHILD_OFFSETS.LUT_DL_MASK_TRUTH, 0x2b1f0, 'Mask.Truth'],
    ['oot:mask-zora', OOT_LINK_CHILD_OFFSETS.LUT_DL_MASK_ZORA, 0x2b580, 'Mask.Zora'],
  ] as [string, number, number, string][]).map(([id, lut, raw, piece]) => ({
    id, game: 'oot' as const, age: 'child' as const, slots: [{ role: 'main', piece, lut, raw }],
  })),
];

const OOT_RAW_PATCHES: TargetPatch[] = [
  ...OOT_PATCHES,
  { id: 'oot:sword:kokiri', game: 'oot', age: 'child', slots: [
      { role: 'hilt', raw: 0x17738, rawResume: 0x177e8 },
      { role: 'blade', raw: 0x177e8 },
    ] },
];

const MM_PLAYER_PATCHES: TargetPatch[] = [
  { id: 'mm:sword:kokiri', game: 'mm', slots: [
      { role: 'sheath', piece: 'Sheath.1', lut: MM_LINK_OFFSETS.LUT_DL_SHEATH_KOKIRI, raw: 0x017700 },
    ] },
  { id: 'mm:sword:razor', game: 'mm', slots: [
      { role: 'sheath', piece: 'Sheath.2', lut: MM_LINK_OFFSETS.LUT_DL_SHEATH_RAZOR, raw: 0x017338 },
    ] },
  { id: 'mm:sword:gilded', game: 'mm', slots: [
      { role: 'sheath', piece: 'Sheath.3', lut: MM_LINK_OFFSETS.LUT_DL_SHEATH_GILDED, raw: 0x016b80 },
      { role: 'hilt', piece: 'Hilt.3', lut: MM_LINK_OFFSETS.LUT_DL_HILT_GILDED, raw: 0x017058 },
      { role: 'blade', piece: 'Blade.3', lut: MM_LINK_OFFSETS.LUT_DL_BLADE_GILDED, raw: 0x017310 },
    ] },
  { id: 'mm:sword:great-fairy', game: 'mm', slots: [
      { role: 'main', piece: 'Sword.4', lut: MM_LINK_OFFSETS.LUT_DL_BLADE_GFSWORD_RAW, raw: 0x016898 },
    ] },
  { id: 'mm:shield:hero', game: 'mm', slots: [
      { role: 'main', piece: 'Shield.1', lut: MM_LINK_OFFSETS.LUT_DL_SHIELD_HERO, raw: 0x017458 },
    ] },
  { id: 'mm:shield:mirror', game: 'mm', slots: [
      { role: 'body', piece: 'Shield.2', lut: MM_LINK_OFFSETS.LUT_DL_SHIELD_MIRROR, raw: 0x016480 },
      { role: 'face', piece: 'Shield.2.Face', lut: MM_LINK_OFFSETS.LUT_DL_SHIELD_MIRROR_FACE, raw: 0x015f98 },
    ] },
  { id: 'mm:bow', game: 'mm', slots: [
      { role: 'main', piece: 'Bow', lut: MM_LINK_OFFSETS.LUT_DL_BOW, raw: 0x0181c8 },
      { role: 'string', piece: 'Bow.String', lut: MM_LINK_OFFSETS.LUT_DL_BOW_STRING, raw: 0x017818 },
    ] },
  { id: 'mm:hookshot', game: 'mm', slots: [
      { role: 'main', piece: 'Hookshot', lut: MM_LINK_OFFSETS.LUT_DL_HOOKSHOT, raw: 0x017858 },
      { role: 'spike', piece: 'Hookshot.Spike', lut: MM_LINK_OFFSETS.LUT_DL_HOOKSHOT_SPIKE, raw: 0x01d960 },
    ] },
  { id: 'mm:ocarina-time', game: 'mm', slots: [
      { role: 'main', piece: 'Ocarina.2', lut: MM_LINK_OFFSETS.LUT_DL_OCARINA_TIME, raw: 0x010448 },
    ] },
];

const MM_KEEP_PATCHES: TargetPatch[] = [
  { id: 'mm:deku-stick', game: 'mm', slots: [{ role: 'main', raw: 0x32b0 }] },
  { id: 'mm:sword:kokiri', game: 'mm', slots: [{ role: 'hilt', raw: 0x21a8 }, { role: 'blade', raw: 0x28c0 }] },
  { id: 'mm:sword:razor', game: 'mm', slots: [{ role: 'hilt', raw: 0x1d00 }, { role: 'blade', raw: 0x2168 }] },
];

type RootPlan = number[] | 'empty' | null;
function rootPlan(item: EquipmentResolvedOverride, role: string): RootPlan {
  const r = item.roles;
  if (role === 'sheath') {
    const meshes = r.sheath?.filter(ptr => item.sourceData[ptr & 0xffffff] !== 0xdf);
    return meshes?.length ? meshes : null;
  }
  if (r[role]?.length)
    return r[role];
  if (role === 'fps' && item.semantic === 'hookshot')
    return r.main?.length ? r.main : null;
  if (role === 'flight')
    return r.main?.length ? r.main : null;
  if (item.family === 'sword') {
    if (role === 'main') {
      if (r.main?.length)
        return r.main;
      const pieces = [...(r.hilt ?? []), ...(r.blade ?? [])];
      return pieces.length ? pieces : null;
    }
    if ((role === 'hilt' || role === 'blade') && r.main?.length) {
      const wholeSlot = item.targetId.startsWith('mm:') && !r.hilt?.length && !r.blade?.length ? 'hilt' : 'blade';
      return role === wholeSlot ? r.main : 'empty';
    }
  }
  if (item.family === 'shield') {
    const main = r.main?.length ? r.main : r.childBack;
    if (role === 'main' || role === 'childBack') {
      if (main?.length)
        return main;
      const pieces = [...(r.body ?? []), ...(r.face ?? [])];
      return pieces.length ? pieces : null;
    }
    if (role === 'body')
      return r.body?.length ? r.body : main?.length ? main : r.face?.length ? r.face : null;
    if (role === 'face')
      return r.face?.length ? r.face : (main?.length || r.body?.length) ? 'empty' : null;
  }
  return null;
}

function sortedOverrides(overrides: Iterable<EquipmentResolvedOverride>) {
  return [...overrides].sort((a, b) => (a.stackOrder ?? 0) - (b.stackOrder ?? 0));
}

type SlotAction = {
  override: EquipmentResolvedOverride;
  target: TargetPatch;
  slot: Slot;
  plan: Exclude<RootPlan, null>;
};

export type PreparedEquipmentApplication = {
  data: Uint8Array;
  preservedPieces: string[];
};

function planKey(plan: Exclude<RootPlan, null>) {
  return plan === 'empty' ? 'empty' : plan.map((x) => x >>> 0).join(',');
}

export function mmEquipmentKeepRoots(overrides: Iterable<EquipmentResolvedOverride>) {
  const roots = new Map<Uint8Array, Map<string, number>>();
  for (const { override, plan, slot } of collectActions('mm', undefined, overrides, MM_KEEP_PATCHES)) {
    if (slot.raw === undefined)
      continue;
    const byPlan = roots.get(override.sourceData) ?? new Map<string, number>();
    byPlan.set(planKey(plan), (SEG_MM_KEEP << 24) | slot.raw);
    roots.set(override.sourceData, byPlan);
  }
  return roots;
}

function applyMmShieldBackMatrix(data: Uint8Array, { slot, override }: SlotAction) {
  const offset = slot.piece === 'Shield.2' ? 0x5010 : slot.piece === 'Shield.1' ? 0x5050 : 0;
  if (!offset || data[0x500b] !== 0x68 || override.nativeGame !== 'oot')
    return;
  const source = override.sourceData;
  if (classifyPlayerModel(source).age !== 'adult')
    return;
  data.set(ootEquipmentBackMatrix('adult', true), offset);
  if (!preparedPlayerModel(source) || source.length < 0x5090)
    return;

  const matrix = source.subarray(0x5050, 0x5090);
  if (matrix.subarray(0, 24).some(Boolean) || matrix.subarray(32, 56).some(Boolean)) {
    data.set(matrix, offset);
  } else if (matrix.subarray(24, 30).some(Boolean) || matrix.subarray(56, 62).some(Boolean)) {
    data.set(matrix.subarray(24, 30), offset + 24);
    data.set(matrix.subarray(56, 62), offset + 56);
  }
}

function applyActionsGrouped(
  data: Uint8Array,
  actions: SlotAction[],
  outSegment: number,
  processed: boolean,
  resident?: ReturnType<typeof mmEquipmentKeepRoots>,
): PreparedEquipmentApplication {
  if (actions.length === 0)
    return { data, preservedPieces: [] };

  let out = data;
  const preserved = new Set<string>();
  const groups = new Map<Uint8Array, SlotAction[]>();

  for (const action of actions) {
    const source = action.override.sourceData;
    const group = groups.get(source) ?? [];
    group.push(action);
    groups.set(source, group);
    if (processed && action.slot.piece)
      preserved.add(action.slot.piece);
  }

  for (const [sourceData, group] of groups) {
    const base = align16(out.length);
    const editor = new EquipmentObjectEditor(outSegment, base);
    editor.loadSegment(SEG_SOURCE, sourceData);

    const imported = new Map<string, number>();
    const writes: { action: SlotAction; address: number }[] = [];

    for (const action of group) {
      editor.importedShield = action.override.family === 'shield';
      const key = planKey(action.plan);
      const importKey = key + (action.slot.role === 'childBack' ? ':back' : action.override.roles.childBack?.length ? ':held' : '') +
        (action.target.game === 'oot' && action.override.family === 'sword' ? ':' + action.slot.role : '');
      let address = resident?.get(sourceData)?.get(key) ?? imported.get(importKey);
      if (address === undefined) {
        if (action.plan === 'empty') {
          address = editor.processList(new Uint8Array([0xdf, 0, 0, 0, 0, 0, 0, 0]));
        } else {
          address = editor.importMesh(action.override, action.plan, action.target.game, action.slot.role);
        }
        imported.set(importKey, address);
      }
      if (action.target.id === 'mm:bow' && action.slot.role === 'main')
        address = editor.mmBowWithHandMaterial(address);
      writes.push({ action, address });
    }

    const built = editor.build().data;
    const expanded = new Uint8Array(base + built.length);
    expanded.set(out);
    expanded.set(built, base);
    out = expanded;

    for (const { action, address } of writes) {
      if (address !== 0 && (address >>> 24) === outSegment) {
        const offset = address & 0x00ffffff;
        if (offset < base || offset >= base + built.length) {
          throw new Error(
            `Imported equipment root 0x${address.toString(16)} is outside its appended range ` +
            `0x${base.toString(16)}..0x${(base + built.length).toString(16)}`
          );
        }
      }
      const slot = action.slot;
      if (processed) {
        if (slot.lut === undefined) {
          throw new Error(`No processed player-model LUT slot for ${action.target.id}/${slot.role}`);
        }
        writeCall(out, slot.lut - BASE, address);
        if (action.target.game === 'mm' && action.override.family === 'shield')
          applyMmShieldBackMatrix(out, action);
      } else {
        if (slot.raw === undefined) {
          throw new Error(`No vanilla player-model slot for ${action.target.id}/${slot.role}`);
        }
        writeCall(out, slot.raw, address, slot.rawResume !== undefined);
        if (slot.rawResume !== undefined)
          writeCall(out, slot.raw + 8, (outSegment << 24) | slot.rawResume);
      }
    }
  }

  return { data: out, preservedPieces: [...preserved] };
}

function collectActions(
  game: EquipmentGame,
  age: EquipmentAge | undefined,
  overrides: Iterable<EquipmentResolvedOverride>,
  targets: TargetPatch[],
): SlotAction[] {
  const actions: SlotAction[] = [];
  for (const override of sortedOverrides(overrides)) {
    if (!override.targetId.startsWith(`${game}:`))
      continue;
    for (const target of targets) {
      if (target.id !== override.targetId)
        continue;
      if (age !== undefined && target.age !== undefined && target.age !== age)
        continue;
      for (const slot of target.slots) {
        const plan = rootPlan(override, slot.role);
        if (plan !== null)
          actions.push({ override, target, slot, plan });
      }
    }
  }
  return actions;
}

const DIRECT_EQUIPMENT: Record<string, [string, ...string[]]> = {
  boots_iron: ['boots-iron', 'left', 'right'],
  boots_hover: ['boots-hover', 'left', 'right'],
  gauntlets: ['gauntlets', 'lforearm', 'lhand', 'lfist', 'rforearm', 'rhand', 'rfist'],
  mask_oot_skull: ['mask-skull', 'main'],
  mask_oot_spooky: ['mask-spooky', 'main'],
  mask_oot_gerudo: ['mask-gerudo', 'main'],
  mask_oot_keaton: ['mask-keaton', 'main'],
  mask_oot_truth: ['mask-truth', 'main'],
  mask_oot_goron: ['mask-goron', 'main'],
  mask_oot_zora: ['mask-zora', 'main'],
  mask_oot_bunny: ['mask-bunny', 'main'],
  eq_kokiri_sword: ['sword:kokiri', 'main'],
  eq_razor_sword: ['sword:razor', 'main'],
  eq_gilded_sword: ['sword:gilded', 'main'],
  eq_great_fairy_sword: ['sword:great-fairy', 'main'],
  eq_master_sword: ['sword:master', 'main'],
  eq_biggoron_sword: ['sword:biggoron', 'main'],
  eq_biggoron_sword_broken: ['sword:biggoron-broken', 'main'],
  eq_boomerang: ['boomerang', 'main'],
  eq_boomerang_flight: ['boomerang', 'flight'],
  eq_hammer: ['hammer', 'main'],
  eq_deku_stick: ['deku-stick', 'main'],
  eq_ocarina_fairy: ['ocarina-fairy', 'main'],
  eq_bow: ['bow', 'main', 'string', 'main'],
  eq_slingshot: ['slingshot', 'main', 'string', 'main'],
  eq_hookshot: ['hookshot', 'spike', 'chain', 'reticle', 'fps', 'main'],
  eq_shield_deku: ['shield:deku', '', 'shieldBack', 'main'],
  eq_shield_hylian_adult: ['shield:hylian', '', 'main'],
  eq_shield_mirror: ['shield:mirror', 'main'],
  eq_shield_hero: ['shield:hero', 'main'],
};

export type DirectEquipmentRoots = Record<string, number[]>;

export function directEquipmentObject(game: EquipmentGame, name: string, roots: number[], stock: Uint8Array,
  equipment: ReadonlyMap<string, EquipmentResolvedOverride>) {
  const mapping = DIRECT_EQUIPMENT[name];
  if (!mapping)
    return;
  const [id, ...roles] = mapping;
  const item = equipment.get(game + ':' + id);
  if (!item)
    return;
  const plans = roles.map(role => role ? rootPlan(item, role === 'shieldBack' ? 'main' : role) : null);
  if (!plans.some(Boolean))
    return;
  if (roots.length < plans.length || roots.some(root => root >>> 24 !== 0x0a || (root & 0xffffff) + 8 > stock.length))
    throw new Error('Invalid standalone equipment roots for ' + name);
  const offsets = roots.map(root => root & 0xffffff);
  const editor = new EquipmentObjectEditor(0x0a, 0, [...offsets].sort((a, b) => a - b));
  if (name === 'eq_boomerang_flight' && !item.roles.flight?.length)
    editor.flightBounds = { min: [Infinity, Infinity, Infinity], max: [-Infinity, -Infinity, -Infinity] };
  const entries = roots.map((root, i) => {
    const plan = plans[i];
    editor.importedShield = !!plan && item.family === 'shield';
    editor.loadSegment(0x0a, plan ? null : stock);
    editor.loadSegment(SEG_SOURCE, plan ? item.sourceData : null);
    if (!plan)
      return editor.processListAddr(root);
    if (plan === 'empty')
      return 0;
    const mesh = editor.importMesh(item, plan, game, 'main');
    return roles[i] === 'shieldBack' ? editor.transformedMesh(mesh, ootEquipmentBackMatrix('child', true)) : mesh;
  });
  if (editor.flightBounds)
    entries[0] = editor.orientBoomerangForFlight(entries[0]);
  let backRoot = 0;
  const sheath = item.family === 'sword' ? rootPlan(item, 'sheath') : null;
  let sheathRoot = 0;
  if (item.family === 'sword' || (item.family === 'shield' && (game === 'oot' || id === 'shield:hylian'))) {
    const plan = item.roles.hilt?.length ? item.roles.hilt : rootPlan(item, 'main');
    if (Array.isArray(plan)) {
      editor.loadSegment(0x0a, null);
      editor.loadSegment(SEG_SOURCE, item.sourceData);
      backRoot = editor.importMesh(item, plan, game, 'main');
      if (Array.isArray(sheath))
        sheathRoot = editor.importMesh(item, sheath, game, 'sheath');
    }
  }
  let { data } = editor.build();
  if (backRoot) {
    const base = data.length;
    const extended = new Uint8Array(base + 0xc0 + (sheathRoot ? 0x30 : 0));
    extended.set(data);
    const childTransform = id === 'shield:hylian' ? HYLIAN_HAND_TO_CHILD_BACK : childSwordBackMatrix(item);
    for (const [index, age] of (['child', 'adult'] as const).entries()) {
      const matrix = base + index * 0x40;
      const transform = age === 'child' && childTransform ? childTransform : ootEquipmentBackMatrix(age, id.startsWith('shield:'));
      extended.set(transform, matrix);
      const list = extended.length - 0x40 + index * 0x20;
      if (sheathRoot) {
        const empty = base + 0x80;
        writeCall(extended, empty, sheathRoot);
        extended.set(editor.combineListsAddrs([sheathRoot, 0x0a000000 + list]), empty + 0x10 + index * 0x10);
      }
      const words = [0xda380000, 0x0a000000 + matrix, 0xde000000, backRoot, 0xd8380002, 0x40, 0xdf000000, 0];
      words.forEach((word, n) => bufWriteU32BE(extended, list + n * 4, word));
    }
    data = extended;
  }
  entries.forEach((entry, i) => {
    if (entry)
      writeCall(data, offsets[i], entry);
    else
      data[offsets[i]] = 0xdf;
  });
  return { data, hasSheath: !!sheathRoot };
}

export function applyEquipmentOverridesToPreparedOotModel(
  data: Uint8Array,
  age: EquipmentAge,
  overrides: Iterable<EquipmentResolvedOverride>,
): PreparedEquipmentApplication {
  if (!preparedPlayerModel(data)) {
    throw new Error(`OoT ${age} equipment replacement expected a prepared player model`);
  }
  return applyActionsGrouped(data, collectActions('oot', age, overrides, OOT_PATCHES), SEG_PLAYER, true);
}

export function applyEquipmentOverridesToOotModel(
  data: Uint8Array,
  age: EquipmentAge,
  overrides: Iterable<EquipmentResolvedOverride>,
  optimize = false,
): Uint8Array {
  const processed = preparedPlayerModel(data);
  const targets = processed ? OOT_PATCHES : OOT_RAW_PATCHES;
  const actions = collectActions('oot', age, overrides, targets);
  const applied = applyActionsGrouped(data, actions, SEG_PLAYER, processed).data;
  if (!optimize || processed || applied === data) return applied;

  const holes: EquipmentHole[] = [];
  function reuseLists(offsets: number[], checksum: number) {
    const end = offsets[offsets.length - 1];
    if (end > data.length || (CRC32.buf(data.subarray(offsets[0], end)) >>> 0) !== checksum)
      return;
    for (let i = 0; i + 1 < offsets.length; i++) {
      const start = offsets[i];
      if (jumpsToEquipment(applied, start, SEG_PLAYER, data.length))
        holes.push({ start: start + 8, end: offsets[i + 1] });
    }
  }
  if (age === 'child') {
    reuseLists([0x14440, 0x14660], 0xa3d311a6);
    reuseLists([0x15ba8, 0x15df0], 0x6fee66e8);
  } else {
    reuseLists([0x241c0, 0x24698], 0x19713d02);
    reuseLists([0x25218, 0x252d8, 0x25438, 0x25598, 0x25658, 0x257b8,
      0x25918, 0x25a60, 0x25ba8, 0x25db0, 0x25fb8], 0x83d00898);
  }
  const packed = compactEquipmentTail(applied, data.length, actions, SEG_PLAYER, holes);
  return packed.length < applied.length ? packed : applied;
}

export function hasMmPlayerEquipment(equipment: ReadonlyMap<string, EquipmentResolvedOverride>) {
  return collectActions('mm', undefined, equipment.values(), MM_PLAYER_PATCHES).length > 0;
}

export function applyEquipmentOverridesToPreparedMmModel(
  data: Uint8Array,
  overrides: Iterable<EquipmentResolvedOverride>,
  resident?: ReturnType<typeof mmEquipmentKeepRoots>,
): PreparedEquipmentApplication {
  if (!preparedPlayerModel(data)) {
    throw new Error('MM equipment replacement expected a prepared player model');
  }
  return applyActionsGrouped(data, collectActions('mm', undefined, overrides, MM_PLAYER_PATCHES), SEG_PLAYER, true, resident);
}

export function applyEquipmentOverridesToMmModel(
  data: Uint8Array,
  overrides: Iterable<EquipmentResolvedOverride>,
  optimize = false,
): Uint8Array {
  const processed = preparedPlayerModel(data);
  const actions = collectActions('mm', undefined, overrides, MM_PLAYER_PATCHES);
  const applied = applyActionsGrouped(data, actions, SEG_PLAYER, processed).data;
  if (!optimize || processed) return applied;

  const hole = (CRC32.buf(data.subarray(0x17458, 0x17700)) >>> 0) === 0xbedaa8c6 &&
    jumpsToEquipment(applied, 0x17458, SEG_PLAYER, data.length)
      ? { start: 0x17460, end: 0x17700 } : undefined;
  const packed = compactEquipmentTail(applied, data.length, actions, SEG_PLAYER, hole ? [hole] : []);
  return packed.length < applied.length ? packed : applied;
}

function jumpsToEquipment(data: Uint8Array, offset: number, segment: number, base: number) {
  if (offset + 8 > base || bufReadU32BE(data, offset) !== 0xde010000) return false;
  const address = bufReadU32BE(data, offset + 4);
  const target = address & 0xffffff;
  return (address >>> 24) === segment && target >= base && target + 8 <= data.length;
}

type EquipmentHole = { start: number; end: number };

function compactEquipmentTail(
  source: Uint8Array,
  preserveBefore: number,
  actions: SlotAction[],
  segment: number,
  holes: EquipmentHole[],
): Uint8Array {
  if (source.length <= preserveBefore || actions.length === 0)
    return source;

  const reservedPreservedRanges: EquipmentHole[] = [];
  let cursor = 0;
  for (const { start, end } of holes) {
    if (start < cursor || end <= start || end > preserveBefore)
      throw new Error('Invalid equipment storage range');
    reservedPreservedRanges.push({ start: cursor, end: start });
    cursor = end;
  }
  reservedPreservedRanges.push({ start: cursor, end: preserveBefore });

  const graph = new PlayerModelGraphCompactor(source, preserveBefore, {
    segment,
    quantizeCi8ToCi4: false,
    reduceIntensityTextures: false,
    downsampleTextureLevels: 0,
    deduplicate: true,
    packIntoPreservedHoles: holes.length > 0,
    reservedPreservedRanges,
  });

  const roots: { slot: Slot; address: number }[] = [];
  for (const action of actions) {
    const raw = action.slot.raw;
    if (raw === undefined || raw < 0 || raw + 8 > source.length)
      continue;
    const address = bufReadU32BE(source, raw + 4);
    if (address !== 0 && (address >>> 24) === segment) {
      graph.addDisplayListRoot(address, {
        preserveCi8: true,
        preserveTextureDimensions: true,
        preserveGeometry: true,
      });
      roots.push({ slot: action.slot, address });
    }
  }

  if (roots.length === 0)
    return source;

  const packed = graph.build(preserveBefore, segment === SEG_PLAYER);
  const usedSize = align16(preserveBefore + packed.data.length);
  const output = new Uint8Array(usedSize);
  output.set(source.subarray(0, preserveBefore), 0);
  output.set(packed.data, preserveBefore);

  for (const patch of packed.fixedDataPatches) {
    output.set(patch.data, patch.offset);
  }
  for (const patch of packed.fixedPointerPatches) {
    bufWriteU32BE(output, patch.offset, patch.value);
  }
  for (const { slot, address } of roots) {
    if (slot.raw !== undefined) {
      bufWriteU32BE(output, slot.raw + 4, packed.mapAddress(address));
    }
  }

  return output;
}

export function applyEquipmentOverridesToMmGameplayKeep(
  data: Uint8Array,
  overrides: Iterable<EquipmentResolvedOverride>,
  optimize = false,
): Uint8Array {
  const actions = collectActions('mm', undefined, overrides, MM_KEEP_PATCHES);
  if (actions.length === 0)
    return data;

  const preserveBefore = data.length;
  const applied = applyActionsGrouped(data, actions, SEG_MM_KEEP, false).data;
  const layout = optimize ? CRC32.buf(data.subarray(0xd90, 0x2908)) >>> 0 : 0;
  const reuseSwords = (layout === 0x2a467749 || layout === 0x3f26bbd2) &&
    [0x1d00, 0x2168, 0x21a8, 0x28c0].every(off => jumpsToEquipment(applied, off, SEG_MM_KEEP, preserveBefore));
  return compactEquipmentTail(applied, preserveBefore, actions, SEG_MM_KEEP,
    reuseSwords ? [{ start: 0xd90, end: 0x19b0 }] : []);
}
