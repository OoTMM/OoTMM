import { alignJabuRoom } from './jabu-room';
import { compactOverlays } from './optimizations/overlays';
import { budgetObjects, reserveMmPauseSpace } from './optimizations/budget';
import { compactAssets } from './optimizations/assets';
import { installRuntime } from "./optimizations/runtime";
import type { Game } from '@ootmm/data';
import type { Options } from '@ootmm/core';
import type { DecompressedRoms } from './decompress';
import type { GameAddresses } from './addresses';

import { GAMES, FILES } from '@ootmm/data';
import { mmPatchModelReserve, Monitor } from '@ootmm/core';

import { CONFIG } from './config';
import { cosmetics } from './cosmetics';
import { patchPlayerVoices } from './cosmetics/voice';
import { bufReadU32BE } from './util/buffer';
import { DmaData } from './dma';
import { Patchfile } from './patch-build/patchfile';
import { RomBuilder, RomCapacityError } from './rom-builder';
import { applyWholeFileDedupe } from './compact';
import { applyAnimationStorageDedupe } from './animation-dedupe';
import { applyAudioOnlyDedupe } from './audio-dedupe';
import { forceSelectiveKeepSourcesRaw } from './enemies/overlay';
import { prepareSoulPreviewSources } from './enemies/soul-preview';

/* Files to alias (will use the OoT version) */
const ALIASES_OOT = [
  'kanji',
  'icon_item_gameover_static',
  'message_texture_static',
  'objects/object_wallmaster',
  'objects/object_firefly',
  'objects/object_dodongo',
  'objects/object_niw',
  'objects/object_tite',
  'objects/object_peehat',
  'objects/object_zl1',
  'objects/object_bubble',
  'objects/object_bombf',
  'objects/object_dekubaba',
  'objects/object_b_heart',
  'objects/object_Bb',
  'objects/object_hata',
  'objects/object_vm',
  'objects/object_efc_star_field',
  'objects/object_efc_tw',
  'objects/object_ru2',
  'objects/object_gi_purse',
  'objects/object_rr',
  'objects/object_mastergolon',
  'objects/object_masterzoora',
  'objects/object_cne',
  'objects/object_bob',
  'objects/object_yabusame_point',
  'objects/object_d_hsblock',
  'objects/object_toryo',
  'objects/object_ms',
  'objects/object_hs',
  'objects/object_lightswitch',
  'objects/object_kusa',
  'objects/object_tsubo',
  'objects/object_fu',
  'objects/object_gi_soldout',
  'objects/object_zg',
  'objects/object_ds2',
  'objects/object_bigokuta',
  'objects/object_hintnuts',
  'objects/object_gs',
  'objects/object_crow',
  'objects/object_cow',
  'misc/elf_message_field',
  'misc/elf_message_ydan',
  'dummy/bump_texture_static',
];

function extractFiles(game: Game, roms: DecompressedRoms, romBuilder: RomBuilder, optimized: boolean) {
  const config = CONFIG[game];
  const rom = roms[game].rom;
  const compressedDma = new DmaData(roms[game].dma);
  const uncompressedDma = new DmaData(rom.subarray(config.dmaAddr, config.dmaAddr + config.dmaCount * 0x10));

  for (let i = 0; i < config.dmaCount; ++i) {
    const uncompressedEntry = uncompressedDma.read(i);
    const compressedEntry = compressedDma.read(i);
    const name = `${game}/${FILES[game][i]}`;
    if (compressedEntry.physEnd === 0xffffffff) {
      romBuilder.addFile({ type: 'dummy', data: new Uint8Array(0), name, game, index: i, vaddr: uncompressedEntry.virtStart, vsize: uncompressedEntry.virtEnd - uncompressedEntry.virtStart, vram: {} });
      continue;
    }
    const source = rom.subarray(uncompressedEntry.virtStart, uncompressedEntry.virtEnd);
    const runtimeEdit = optimized && (name === 'oot/code' || name === game + '/boot' || name === 'mm/actors/ovl_Effect_Ss_Dust');
    const data = name === 'mm/code' || runtimeEdit ? new Uint8Array(source) : source;
    const type = compressedEntry.physEnd === 0 ? 'uncompressed' : 'compressed';
    const legacyPaddr = ['Audiobank', 'Audioseq', 'Audiotable'].includes(FILES[game][i])
      ? NATIVE_AUDIO_PHYSICAL_BASE[game] + uncompressedEntry.virtStart : undefined;
    romBuilder.addFile({ type, data, name, game, index: i, vaddr: uncompressedEntry.virtStart, legacyPaddr });
  }
}

const NATIVE_AUDIO_PHYSICAL_BASE = { oot: 0, mm: 0x4d9f40 } as const;

function validateOverlayRelocations(name: string, data: Uint8Array, base: number, end: number): number {
  const fail = (reason: string): never => {
    throw new Error(`Invalid overlay ${name}: ${reason}`);
  };
  if (data.length < 24 || data.length % 4 || end <= base)
    fail('invalid extent');
  const tail = bufReadU32BE(data, data.length - 4);
  if (tail < 24 || tail > data.length || tail % 4)
    fail('invalid relocation footer');
  const footer = data.length - tail;
  const sizes = [0, bufReadU32BE(data, footer), bufReadU32BE(data, footer + 4), bufReadU32BE(data, footer + 8)];
  const starts = [0, 0, sizes[1], sizes[1] + sizes[2]];
  const count = bufReadU32BE(data, footer + 16);
  if (sizes.some(size => size % 4) || sizes[1] + sizes[2] + sizes[3] !== footer || count > (tail - 24) / 4)
    fail('invalid relocation sections');
  const highs = new Map<number, number>();
  let active = 0;
  for (let i = 0; i < count; ++i) {
    const entry = bufReadU32BE(data, footer + 20 + i * 4);
    if (!entry)
      continue;
    const section = entry >>> 30, type = (entry >>> 24) & 63, offset = entry & 0xffffff;
    if (!section || offset % 4 || offset + 4 > sizes[section])
      fail(`relocation ${i} is outside its section`);
    const at = starts[section] + offset, word = bufReadU32BE(data, at);
    const site = `site 0x${(base + at).toString(16)}, entry 0x${(base + footer + 20 + i * 4).toString(16)}`;
    let target: number | undefined;
    switch (type) {
    case 2:
      if (!(word & 0x0f000000))
        target = word;
      break;
    case 4:
      if (word >>> 26 !== 2 && word >>> 26 !== 3)
        fail(`${site}: stale jump relocation on a non-jump`);
      target = (0x80000000 | ((word & 0x03ffffff) << 2)) >>> 0;
      break;
    case 5:
      if (word >>> 26 !== 15)
        fail(`${site}: HI16 is not LUI`);
      highs.set((word >>> 16) & 31, word);
      break;
    case 6: {
      const high = highs.get((word >>> 21) & 31);
      if (high === undefined)
        fail(`${site}: unpaired LO16`);
      const value = (((high! & 0xffff) << 16) + ((word << 16) >> 16)) >>> 0;
      if (!(value & 0x0f000000))
        target = value;
      break;
    }
    default:
      fail(`${site}: unsupported relocation ${type}`);
    }

    if (target !== undefined && (target < base || target > end))
      fail(`${site}: target 0x${target.toString(16)} is outside this overlay; remove the stale relocation`);
    ++active;
  }
  return active;
}

function verifyNativeAudioPhysicalLayout(builder: Pick<RomBuilder, 'fileByNameRequired'>, compacted = false): void {
  for (const game of ['oot', 'mm'] as const) {
    for (const name of ['Audiobank', 'Audioseq', 'Audiotable']) {
      const file = builder.fileByNameRequired(game + '/' + name);
      if (file.type !== 'uncompressed' || file.alias || !file.injected || file.vaddr === undefined ||
        file.paddr === undefined || ((!compacted || game === 'oot') &&
          file.paddr !== NATIVE_AUDIO_PHYSICAL_BASE[game] + file.vaddr) || !file.dma ||
        file.dma.physStart !== file.paddr || file.dma.physEnd !== 0 || file.dma.virtStart !== file.vaddr ||
        file.dma.virtEnd - file.dma.virtStart !== file.data.length) {
        throw new Error('Native audio file must retain its fixed physical ROM placement: ' + game + '/' + name);
      }
    }
  }
}

async function injectFirst(game: Game, romBuilder: RomBuilder, count: number) {
  for (let i = 0; i < count; ++i) {
    const file = romBuilder.fileByIndex(game, i);
    await romBuilder.inject(file!);
  }
}

type PackArgs = {
  opts: Options;
  monitor: Monitor;
  roms: DecompressedRoms;
  patchfile: Patchfile;
  addresses: GameAddresses;
};

type PackOutput = {
  rom: Uint8Array;
  cosmeticLog: string | null;
}

export function prepareRomFiles(args: Pick<PackArgs, 'monitor' | 'roms' | 'patchfile'>) {
  const { monitor, roms, patchfile } = args;
  const romBuilder = new RomBuilder();
  const runtime = patchfile.meta.runtimeOptimizations?.version;
  const optimized = runtime === 1 || runtime === 2;

  monitor.log("Pack: Building ROM");

  /* Extract every file */
  for (const game of GAMES) {
    extractFiles(game, roms, romBuilder, optimized);
  }

  /* Dummy out removed files */
  for (const f of patchfile.removedFiles) {
    romBuilder.removeFile(f);
  }

  forceSelectiveKeepSourcesRaw(romBuilder, patchfile, 'original');

  /* Apply patches */
  for (const [filename, patchList] of Object.entries(patchfile.patches)) {
    const f = romBuilder.fileByNameRequired(filename);
    for (const patch of patchList) {
      try {
        f.data.set(patch.data, patch.addr);
      } catch (e) {
        monitor.log(`Failed to apply patch to ${filename} at 0x${patch.addr.toString(16)}: ${e}`);
        throw e;
      }
    }
  }

  forceSelectiveKeepSourcesRaw(romBuilder, patchfile, 'patched');

  /* Add the extra files */
  for (const newFile of patchfile.newFiles) {
    const type = newFile.compressed ? 'compressed' : 'uncompressed';
    const data = new Uint8Array(newFile.data);
    const vaddr = newFile.vrom;
    let name = newFile.name;
    if (name === null) {
      name = `unk/${vaddr.toString(16)}`;
    }
    romBuilder.addFile({ type, data, name, game: 'custom', vaddr, vram: newFile.vram });
  }

  /* Alias everything */
  for (const a of ALIASES_OOT) {
    romBuilder.alias(`oot/${a}`, `mm/${a}`);
  }

  /* Inject a unique player ID */
  const playerId = new Uint8Array(16);
  crypto.getRandomValues(playerId);
  patchfile.addSymbolPatch('MULTI_PLAYER_ID', playerId);

  /* Apply sympatches */
  for (const [sym, data] of patchfile.symPatches.entries()) {
    for (const game of GAMES) {
      const addrs = patchfile.symbols[game].get(sym);
      if (addrs) {
        for (const addr of addrs) {
          const file = romBuilder.fileByVRAM(game, addr);
          if (file === null) {
            throw new Error(`Failed to find file for symbol ${sym} in ${game}`);
          }
          const offset = addr - file.vram![game]![0];
          file.data.set(data, offset);
        }
      }
    }
  }

  return { romBuilder, runtime, optimized };
}

export async function pack(args: PackArgs): Promise<PackOutput> {
  const { monitor, roms, patchfile } = args;
  const { romBuilder, runtime, optimized } = prepareRomFiles(args);

  prepareSoulPreviewSources(romBuilder, patchfile);
  let compactedSizes: ReadonlyMap<string, number> | undefined;

  async function prepareStorage(builder: RomBuilder, log?: (message: string) => void) {
    prepareSoulPreviewSources(builder, patchfile, compactedSizes);
    const audioDedupe = process.env.OOTMM_DISABLE_AUDIO_DEDUPE ? null : applyAudioOnlyDedupe(roms, builder);
    if (audioDedupe) {
      for (const row of audioDedupe.savings)
        log?.(`Pack: ${row.name} dedupe saved ${row.bytes.toLocaleString()} bytes`);
      log?.(`Pack: Audio dedupe saved ${audioDedupe.savedBytes.toLocaleString()} bytes`);
    }
    await injectFirst('oot', builder, 6);
    await injectFirst('mm', builder, 6);
    audioDedupe?.finalizePhysicalTables();
    verifyNativeAudioPhysicalLayout(builder, audioDedupe !== null);
    for (const game of GAMES) {
      for (const name of ['makerom', 'boot', 'dmadata']) {
        const file = builder.fileByNameRequired(`${game}/${name}`);
        if (file.vaddr === undefined || file.paddr !== NATIVE_AUDIO_PHYSICAL_BASE[game] + file.vaddr)
          throw new Error(`Fixed boot/DMA file moved: ${game}/${name}`);
      }
    }
    if (!process.env.OOTMM_DISABLE_ANIMATION_DEDUPE) {
      const animations = await applyAnimationStorageDedupe(builder, patchfile);
      if (animations)
        log?.(`Pack: Address-preserving animation dedupe saved ${animations.savedBytes.toLocaleString()} bytes (${animations.tableBytes} bytes of map, ${animations.ranges.join('/')} ranges)`);
    }
    applyWholeFileDedupe(builder);
  }

  if (optimized) {
    compactedSizes = await compactAssets(romBuilder, message => monitor.log(message));
    const scenes = budgetObjects(romBuilder, 'mm');
    monitor.log(`Sized object buffers for ${scenes} mm scenes`);
  }

  const jabu = romBuilder.fileByName('oot/scenes/bdan_room_2');
  if (jabu && jabu.type !== 'dummy')
    jabu.data = alignJabuRoom(jabu.data);

  /* Apply cosmetics */
  monitor.log("Pack: Cosmetics");
  const modelReserve = mmPatchModelReserve(patchfile.meta.enemyMemoryBudget, patchfile.meta.enemyObjectBufferBudgets?.verified);
  const { log: cosmeticLog, voices } = await cosmetics(monitor, args.opts, romBuilder, patchfile.symbols, modelReserve, patchfile.meta.directEquipmentRoots, optimized);
  reserveMmPauseSpace(romBuilder);

  const removed = new Set(patchfile.removedFiles);
  for (const game of GAMES) {
    for (const entry of args.addresses[game].overlayRanges()) {
      if (removed.has(entry.name))
        continue;
      const file = romBuilder.fileByNameRequired(entry.name);
      validateOverlayRelocations(entry.name, file.data, entry.vstart, entry.vend);
    }
  }
  for (const entry of patchfile.newFiles) {
    if (!entry.name?.endsWith('.zovlx'))
      continue;
    const file = romBuilder.fileByNameRequired(entry.name);
    for (const game of GAMES) {
      const range = entry.vram?.[game];
      if (range)
        validateOverlayRelocations(entry.name, file.data, range[0], range[1]);
    }
  }

  if (optimized) {
    romBuilder.optimalYaz0 = runtime === 2;
    await installRuntime(romBuilder, patchfile);
    if (runtime === 2) {
      for (const game of GAMES) monitor.log(compactOverlays(romBuilder, game));
    }
    const scenes = budgetObjects(romBuilder, 'oot');
    monitor.log(`Sized object buffers for ${scenes} oot scenes`);
  }

  async function finish() {
    let voiceBudget = Infinity;
    for (;;) {
      const builder = voices ? romBuilder.cloneForPlanning() : romBuilder;
      if (voices) {
        builder.setHeadroomEstimator(async exclude => {
          const planning = builder.cloneForPlanning();
          await prepareStorage(planning);
          return (await planning.measurePackedSize(exclude)).headroom;
        });
        await patchPlayerVoices(builder, voices.oot, voices.mm, voiceBudget);
      }
      await prepareStorage(builder, message => monitor.log(message));
      monitor.log("Pack: Finishing up ROM");
      try {
        return { builder, ...await builder.run() };
      } catch (error) {
        if (!voices || !(error instanceof RomCapacityError))
          throw error;
        const { headroom } = await builder.measurePackedSize();
        const bankBytes = ['oot', 'mm'].reduce((sum, game) =>
          sum + (builder.fileByName(`custom/${game}_human_voice_bank`)?.data.length ?? 0), 0);
        const next = bankBytes + headroom;
        if (headroom >= 0 || next <= 0 || next >= voiceBudget)
          throw error;
        voiceBudget = next;
        monitor.log(`Pack: Adjusting voice quality to recover ${(-headroom).toLocaleString()} bytes`);
      }
    }
  }
  const { rom, size, builder } = await finish();
  const sizeMB = (size / 1024 / 1024).toFixed(2);
  monitor.debug(`Pack: ROM size: ${sizeMB}MiB`);


  /* Log biggest files */
  if (process.env.DEBUG_LOG_LARGE_FILES) {
    let unkId = 0;
    const sizes: [string, number][] = [];
    for (const file of builder.allFiles()) {
      if (file.alias)
        continue;
      let size: number | null = null;
      let name: string;
      if (file.type === 'uncompressed') {
        size = file.data.length;
      }
      if (file.type === 'compressed') {
        size = file.dma!.physEnd - file.dma!.physStart;
      }

      if (!size)
        continue;

      if (file.name) {
        name = file.name;
      } else {
        name = `unk_${unkId++}`;
      }

      sizes.push([name, size]);
    }

    sizes.sort((a, b) => b[1] - a[1]);
    for (let i = 0; i < 50 && i < sizes.length; ++i) {
      monitor.log(`Pack: Largest files: ${sizes[i][0]}: 0x${sizes[i][1].toString(16)}`);
    }
  }

  return { rom, cosmeticLog };
}
