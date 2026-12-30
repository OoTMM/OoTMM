import type { Game } from '@ootmm/data';
import type { Patchfile } from '../patch-build/patchfile';
import type { RomBuilder } from '../rom-builder';
import { MM_LEGACY_RUNTIME, MM_RUNTIME, MM_RUNTIME_RANGES, MM_MASK_CACHE_SIZE, MM_OVERLAY_LOADER_SIZE } from '../config';
import { prepareMmMaskCache } from './mask-cache';
import { FileResolver } from '../file-resolver';
import CRC32 from 'crc-32';
import { bufReadU32BE as read, bufWriteU32BE as write } from '../util/buffer';

type Routines = { parts: Record<string, string>; symbols: Record<string, number> };
const jump = (address: number, link = false) => (link ? 0x0c000000 : 0x08000000) | ((address >>> 2) & 0x3ffffff);

function words(...values: number[]) {
  const data = new Uint8Array(4 * values.length);
  values.forEach((x, i) => write(data, 4 * i, x));
  return data;
}

function locate(data: Uint8Array, ...pattern: number[]) {
  let result = -1;
  for (let off = 0; off <= data.length - 4 * pattern.length; off += 4) {
    if (read(data, off) === pattern[0] && pattern.every((v, i) => v === read(data, off + i * 4))) {
      if (result !== -1) throw new Error('Ambiguous N64 routine signature');
      result = off;
    }
  }
  if (result < 0) throw new Error('Missing N64 routine signature 0x' + pattern[0].toString(16));
  return result;
}

const mmActorCode = [
  [0x800b6cd4, 408, 0x0a9ef8b9, 'actorVectors'],
  [0x800b963c,  76, 0x72e71dd0, 'actorDistance'],
  [0x800ffa60,  52, 0xb95d08f2, 'vectorYaw'],
  [0x8018020c,  40, 0xd852f97e, 'matrixPut'],
  [0x8012bf78,  32, 0xdadc2a78, 'setupDL'],
  [0x80181a40,  88, 0xbd76c21e, 'matrixAlloc'],
  [0x800ba2d8,  36, 0xfa4c4cec, 'actorCull'],
] as const;

const mmDrawCode = [
  [0x80133948, 500, 0xcd781a3d, 'opaqueLimb'],
  [0x8013a860, 672, 0x4bcef4b4, 'transformLimb'],
  [0x80134774, 540, 0x10a9d710, 'standard'],
  [0x80139c18,  72, 0xcfab5b1f, 'skinAlloc'],
  [0x801801e8,  36, 0xd30f4301, 'matrixGet'],
] as const;

function install(builder: RomBuilder, game: Game, routines: Routines, packed: boolean, collision: boolean, compact?: number) {
  const mm = game === 'mm';
  const code = builder.fileByNameRequired(game + '/code').data;
  const file = builder.fileByNameRequired(game + '/payload');
  const base = mm ? 0x800a5ac0 : 0x800110a0;
  const ram = mm ? 0x80700000 : 0x80400000;
  let payload = file.data;
  const staticEnd = ram + payload.length;
  const symbol = routines.symbols;
  const loader = symbol['mm.loader'] ?? 0x8077df10;
  const resident = loader === MM_RUNTIME.loader;
  const layout = resident ? MM_RUNTIME : MM_LEGACY_RUNTIME;

  function part(name: string) {
    const hex = routines.parts[game + '.' + name] ?? routines.parts[name];
    if (!hex) throw new Error('Missing VR4300 routine ' + name);
    return Uint8Array.from(hex.match(/../g)!, byte => parseInt(byte, 16));
  }
  function at(pc: number): [Uint8Array, number] {
    const [data, k] = pc >= ram ? [payload, pc - ram] : [code, pc - base];
    if (k < 0 || k + 4 > data.length || k % 4) throw Error('Bad VRAM address ' + pc.toString(16));
    return [data, k];
  }
  const get = (pc: number) => read(...at(pc));
  function check(pc: number, expected: number) {
    if (get(pc) !== expected)
      throw new Error(game + ' runtime mismatch at ' + pc.toString(16) + ', got ' + get(pc).toString(16));
  }
  function body(pc: number, capacity: number, blob: Uint8Array | string, expected?: number) {
    const [data, k] = at(pc);
    const bytes = typeof blob === 'string' ? part(blob) : blob;
    if (expected !== undefined) check(pc, expected);
    if (bytes.length > capacity || k + capacity > data.length) throw Error('Oversize routine at ' + pc.toString(16));
    data.fill(0, k, k + capacity);
    data.set(bytes, k);
  }
  const edit = (pc: number, old: number, value: number) => body(pc, 4, words(value), old);
  function spare(pc: number, capacity: number, blob: Uint8Array | string, old?: number) {
    if (get(pc - 8) >>> 26 !== 2) throw Error('Unredirected routine at ' + pc.toString(16));
    check(pc - 4, 0);
    body(pc, capacity, blob, old);
  }

  if (mm && resident) {
    for (const [pc, size, crc] of MM_RUNTIME_RANGES) {
      if ((CRC32.buf(code.subarray(pc - base, pc - base + size)) >>> 0) !== crc)
        throw Error('Unexpected MM code in runtime destination 0x' + pc.toString(16));
    }
  }

  const alloc = mm ? 0x80102c98 : 0x80066c48;
  check(alloc + 4, mm ? 0x24845100 : 0x2484bef0);
  if (get(alloc) >>> 26 !== 3 || get(alloc - 40) >>> 26 !== 3) throw Error('Unknown arena calls');
  body(alloc, 4, words(get(alloc - 40)));

  const blend = mm ? 0x80135448 : 0x8008afb8;
  body(blend, 0x360, 'blend', 0x27bdfff8);
  const push = mm ? 0x8018019c : 0x800aa6ec;
  body(blend + 0x400, 100, 'copy');
  body(push, 8, words(jump(blend + 0x400), 0), 0x27bdffe8);
  body(mm ? 0x80133cdc : 0x80089b1c, mm ? 588 : 624, 'rig', mm ? 0x27bdffa0 : 0x27bdff98);
  body(mm ? 0x801812fc : 0x800ab1bc, 852, 'rot', 0x27bdffd8);
  body(mm ? 0x801817fc : 0x800ab6bc, 540, 'matrix', 0x3c014780);
  const pack = mm ? 0x80181a18 : 0x800ab8d8;
  body(pack, 40, words(get(pack + 8), get(pack + 12), get(pack + 16) ^ 0x4000000, get(pack + 20)), 0x27bdffe8);

  const stride = mm ? 48 : 64;
  const lookup = ram + locate(payload, 0x14400006, 0x24430000 + 64 * stride, 0x03e00008, 0, 0x10a4fffd, 0, 0x24420000 + stride) - 8;
  const search = [0x10400000, 0x24430000 + 64 * stride];
  for (let i = 0; i < 8; ++i) search.push(0x8c450000 + i * stride, 0x50a40000, 0x24420000 + i * stride);
  search.push(0x24420000 + 8 * stride, 0x1443ffe6, 0, 0x00001025, 0x03e00008, 0);
  search.forEach((v, i) => {
    if (v === 0x10400000 || v === 0x50a40000) search[i] |= search.length - 3 - i;
  });
  body(blend + 0x360, 128, words(...search));
  body(lookup, 52, words(get(lookup), jump(blend + 0x360), get(lookup + 4)));

  if (mm && resident) {
    body(layout.motion, layout.tiles - layout.motion, 'motion');
    body(layout.tiles, layout.mask + MM_MASK_CACHE_SIZE - layout.tiles, 'body');
    body(layout.floor, 0x5c0, 'floor');
  } else if (mm) {
    if (loader !== layout.loader && loader !== 0x8077df10) throw Error('Unknown MM loader address');
    if (staticEnd > (packed ? loader : layout.floor)) throw Error('MM runtime no longer fits its reserved tail');
    const extended = new Uint8Array(0x7fff0);
    extended.set(payload);
    const motion = part('motion');
    const start = collision ? layout.motion : symbol.dispatch;
    extended.set(motion.subarray(start - layout.motion), start - ram);
    if (collision) {
      extended.set(part('floor'), layout.floor - ram);
      extended.set(part('body'), layout.tiles - ram);
    }
    file.data = payload = extended;
    if (file.vram?.mm) file.vram.mm = [ram, ram + extended.length];
  }
  if (mm) {
    body(0x80134648, 8, words(jump(symbol.dispatch), 0), 0x00002025);
    body(0x80134654, 188, part('animation').subarray(0, 188), 0x00603025);
  } else {
    body(0x80089ff0, 360, 'decoder', 0x3c0d8012);
    body(0x800813e8, 212, 'budget', 0x860200a4);
  }

  if (packed) {
    const boot = builder.fileByNameRequired(game + '/boot').data;
    const start = mm ? 0x80080ff0 - 0x80080060 : 0x800010ec - 0x80000460;
    const size = mm ? 392 : 360;
    const yaz = part(mm ? 'yaz' : 'ootyaz');
    if (read(boot, start) !== (mm ? 0x27bdffd0 : 0x27bdffc0) || yaz.length > size)
      throw new Error('Unexpected Yaz0 decoder in ' + game);
    boot.fill(0, start, start + size);
    boot.set(yaz, start);

    edit(mm ? 0x800badc8 : 0x8002520c, jump(symbol[game + '.oldLoader'], true), jump(symbol[game + '.native'], true));
    if (mm) {
      body(loader, MM_OVERLAY_LOADER_SIZE, 'text', resident ? undefined : 0);
      edit(0x800bad90, jump(0x80102c60, true), jump(symbol.route, true));
      const crc = part('crc');
      if (crc.length > 96 || get(symbol.comboEnemyCrc32) >>> 16 !== 0x3c07)
        throw new Error('Unknown enemy CRC routine');
      body(symbol.comboEnemyCrc32, crc.length, crc);
      const [table, offset] = at(layout.crc);
      for (let i = 0; i < 256; i++) {
        let n = i;
        for (let bit = 0; bit < 8; bit++) n = (n >>> 1) ^ ((n & 1) ? 0xedb88320 : 0);
        write(table, offset + 4 * i, n);
      }
      body(blend, 448, 'blendFast', 0x3c028013);
      check(0x801817fc, 0x3c084780);
      body(0x80139a00, 8, words(jump(0x801817fc), 0), 0x3c014780);
      body(0x80139a08, 232, 'dust');
      const dust = builder.fileByNameRequired('mm/actors/ovl_Effect_Ss_Dust').data;
      if (read(dust, 0x1d0) !== 0x0c04e5eb) throw new Error('Unknown dust effect');
      write(dust, 0x1d0, jump(0x80139a08, true));
      body(layout.affine, resident ? 0x370 : 960, 'affine', resident ? undefined : 0);
      const rig = code.subarray(0x80133cdc - base, 0x80133cdc - base + 588);
      edit(0x80133cdc + locate(rig, jump(0x801812fc, true)), jump(0x801812fc, true), jump(layout.affine, true));
      body(0x80134600, 292, 'frame', 0x27bdffd8);
      spare(0x80144a9c, 516, 'interpolate');
      edit(0x80136f2c, jump(0x80134600, true), jump(0x80144a9c, true));

      if (routines.parts.channel) {
        check(0x80189620, 0x27bdfea8);
        check(0x8018a360, 0x92d80003);
        check(0x8018acc4, 0x27bdffe0);
        check(0x80194db0, 0x3c014000);
        check(0x80196bc8, 0x27bdffd0);
        check(0x801993e0, 0x92a90000);
        check(0x801d61a0, 0x81008100);
        check(0x801d61c4, 0x00000142);
        check(0x801d61f0, 0x00010101);
        check(0x801d61f4, 0x01810000);
        body(0x801898b8, 176, 'book', 0x8fb90148);
        body(0x8018a170, 496, 'sampleEffects', 0x8e590000);
        body(0x8018a9d8, 392, 'envelope', 0x03e06825);
        body(0x8018ab60, 356, 'block', 0x87a7005e);
        body(0x80194930, 784, 'sampleState', 0x27bdffb8);
        body(0x80194c40, 368, 'channelOps', 0x8fa80024);
        body(0x80196a00, 456, 'channelSound', 0x8c820000);
        body(0x801992f4, 236, 'channel', 0x0c065fca);
      }
    } else {
      check(0x800ab6bc, 0x3c084780);
      body(0x8008b0b0, 496, 'fix', 0);
      edit(0x8008fa80, 0x3c014780, jump(0x800ab6bc));
      edit(0x8008fa84, 0x44810000, 0);
      body(0x8008fa88, 528, 'text');
    }
  }

  if (!mm && compact) {
    if (compact < ram) throw Error('Invalid OoT collision compactor');
    at(compact);
    edit(0x8002f01c, jump(0x8002e70c, true), jump(compact, true));
  }
  if (!collision) return;

  if (packed && symbol[game + '.maskBuckets'])
    edit(symbol[game + '.maskBuckets'], 0, 31);
  const init = mm ? 0x800c6058 : 0x80031290;
  edit(init, 0x240e0001, 0x240e0101);
  const store = mm ? 0xa20e0000 : 0xa0ae0000;
  edit(init + 4, store, store + 0x04000000);
  const register = mm ? 0x800c619c : 0x800313b8;
  body(register, 92, 'regslot', 0x4825);
  check(register + 92, 0x03192021);
  const limits = mm
    ? [[0x800c7b4c, 288], [0x800c878c, 160], [0x800c8b80, 136], [0x800c9068, 160]]
    : [[0x8003266c, 288], [0x80033204, 160], [0x80033a1c, 152]];
  for (const [pc, frameSize] of limits)
    edit(pc, 0x24010032, 0x93a10000 | frameSize);

  const cyl = mm ? 0x8017f47c : 0x800a9dd0;
  body(cyl, 192, 'cyl', 0x27bdffe8);
  body(cyl + 192, 32, 'ceiling');
  if (mm) {
    check(0x800c8ab4, 0x00008825);
    edit(0x800c8ab0, 0x0000b025, jump(cyl + 192));
    body(cyl + 224, 48, 'updateSlots');
    body(cyl + 272, 48, 'waterSlots');
  } else {
    check(0x80033504, 0x8fb70098);
    body(0x80033500, 8, words(jump(cyl + 192), 0), 0x241e0032);
  }
  body(cyl + 320, 144, 'fast');
  body(mm ? 0x800c79a8 : 0x800324d4, 8, words(jump(cyl + 320), 0x8e060004), 0x8e060004);
  body(mm ? 0x800c734c : 0x80032024, 152, 'clearfast');
  body(mm ? 0x8017ba4c : 0x800a69a4, 132, 'plane', 0x27bdffd8);
  body(mm ? 0x8017d2fc : 0x800a7fc8, 264, 'seg', 0x27bdffd8);
  body(mm ? 0x80179e3c : 0x800a4e70, 76, words(jump(blend + 0x300), 0), 0x27bdffd8);
  const mask = ram + locate(payload, 0x90e20011, 0x30430001, 0x5060ffef, 0x26100001);
  const update = mm ? 0x8d030138 : 0x8d030130;
  check(mask + 28, update);
  body(mask, 60, words(0x90e20011, 0x90c30010, 0x00434824, 0x31290038, 0x5120ffed,
    0x26100001, 0x30420001, 0x5040ffea, 0x26100001, 0x8ce80000, 0x11000004, 0,
    update - 0x10000, 0x5040ffe4, 0x26100001));

  const oc = mm ? 0x800e7308 : 0x80050118;
  const sinLookup = oc + 8;
  const sine = part('sine');
  if (!mm) {
    write(sine, 20, 0x3c038010);
    write(sine, 28, 0x846254a0);
    body(0x800cf630, 112, sine, 0x308effff);
  }
  const sin = mm ? 0x800fed84 : 0x800636c4;
  const fastSin = new Uint8Array(80);
  fastSin.set(sine.subarray(0, sine.length - 8));
  fastSin.set(words(...[28,32,36,40,56,48].map(i => get(sin + i))), sine.length - 8);
  spare(sinLookup, 80, fastSin, mm ? 0xafb10018 : 0xafb1001c);
  body(sin - 64, 64, words(jump(sinLookup), 0x24844000), 0x27bdffe8);
  body(sin, 64, words(jump(sinLookup), 0), 0x27bdffe8);

  const move = mm ? 0x800e7c6c : 0x80050970;
  spare(move, 316, 'move', 0xafb7003c);
  body(mm ? 0x800c8580 : 0x8003300c, 8, words(jump(move), 0), 0x27bdff60);
  body(mm ? 0x800c8eec : 0x800338a8, 8, words(jump(move + 72), 0), mm ? 0x27bdff60 : 0x27bdff68);
  function label(name: string) {
    const addr = symbol[game + '.lists.' + name];
    const valid = mm ? (addr >= 0x800f4c14 && addr < 0x800f4e20 || addr >= 0x801748a8 && addr < 0x80174a40)
      : (addr >= 0x8002cc80 && addr < 0x8002cfa8 || addr >= 0x800ab850 && addr < 0x800ab8d8);
    if (!valid) throw Error('Invalid ' + game + ' list label ' + name);
    return addr;
  }
  function guardList(pc: number, name: string, first: number, second: number, delay = second) {
    check(pc + 4, second);
    body(pc, 8, words(jump(label(name)), delay), first);
  }
  function protectOwners(target: (name: string) => number) {
    const enter = ram + locate(payload, 0x8c500000, 0xafbf0024, 0xafb30020, 0xafb10018,
      mm ? 0x56000008 : 0x5600000c, 0x8e020004);
    const leave = ram + locate(payload, 0x8c500000, 0xafbf001c, 0xafb20018, mm ? 0x56000007 : 0x5600000b, 0x8e020004);
    body(enter, 8, words(0xafbf0024, jump(target('owner_enter_init'), true)));
    body(enter + 16, 8, words(jump(target('owner_enter'), true), 0x27a80028));
    body(leave, 8, words(0xafbf001c, jump(target('owner_leave_init'), true)));
    body(leave + 12, 8, words(jump(target('owner_leave'), true), 0x27a80020));
    const unlink = ram + locate(payload, 0x8c430000, 0x54640005, 0x24620024, 0x8c640024, 0xac440000);
    const free = get(unlink + 20);
    if (free >>> 26 !== 2) throw Error('Unknown ' + game + ' collider release');
    edit(target('owner_free'), jump(0x80000000), free);
    body(unlink, 8, words(jump(target('owner_unlink')), 0));
  }

  const allocator = mm ? 0x800bfccc : 0x8002b4ac;
  const allocatorExit = mm ? 0x800bfc50 : 0x8002b430;
  check(allocator - 0xb4, jump(allocator, true));
  check(allocator + 0x18, 0xac8e0004);
  check(allocatorExit, 0x8fbf0014);
  edit(allocator + 0x10, 0x006f082a, 0x004f082b);
  edit(allocator + 0x14, 0x14200003, 0x54200003);
  edit(allocator + 0x1c, 0x03e00008, jump(allocatorExit));

  if (!mm) {
    const start = 0x8002cc80;
    body(0x8002c714, start - 0x8002c714, 'wall', 0x27bdfef8);
    body(start, 0x8002cfa8 - start, 'lists');
    if (part('matrix').length > 0x194) throw Error('OoT matrix routine overlaps collision writers');
    body(0x800ab850, 0x88, 'writers', 0);
    const epoch = get(0x8002d204);
    if (epoch >>> 26 !== 2) throw Error('Missing OoT polygon epoch hook');
    edit(label('line_epoch'), jump(0x80000000), epoch);

    if (packed && compact && get(compact + 0x334) === 0x1000ffa4) {
      check(compact + 0x1c8, 0x55a20041);
      check(compact + 0x26c, 0x8fbf0034);
      check(compact + 0x338, 0x02e03025);
      if (part('fix').length > 336 || part('text').length > 400)
        throw Error('Legacy OoT loader overlaps collision checks');
      body(0x8008b200, 160, 'oldOwners', 0);
      body(0x8008fc18, 128, 'oldUnlink', 0);
      const legacy = (name: string) => {
        const addr = symbol['oot.lists.' + name];
        if (!(addr >= 0x8008b200 && addr < 0x8008b2a0 || addr >= 0x8008fc18 && addr < 0x8008fc98))
          throw Error('Unknown legacy collision check ' + name);
        return addr;
      };
      body(compact + 0x334, 8, words(jump(legacy('compact_link'), true), 0));

      protectOwners(legacy);
    }

    guardList(0x8002d1f8, 'line_start', 0x27b30084, 0x00af8821);
    guardList(0x8002d200, 'line_node', 0x86220000, epoch, 0);
    guardList(0x8002c39c, 'floor_start', 0x00ae8821, 0x8cc80018);
    guardList(0x8002c3a4, 'floor_node', 0x86220000, 0x32d80001, 0);
    guardList(0x8002d04c, 'ceiling_start', 0x01cf8821, 0x8f040018);
    guardList(0x8002d054, 'ceiling_node', 0x86220000, 0x02e02825, 0);
    guardList(0x8002d590, 'sphere_start', 0x8c520010, 0x0100b825);
    guardList(0x8002d598, 'sphere_node', 0x86220000, 0x00021900, 0);
    guardList(0x8002f240, 'empty_cell', 0x1000fff0, 0xe7b0009c);
    guardList(0x8002f284, 'occupied_cell', 0x1000ffdf, 0xe7a6009c);

    guardList(0x80032344, 'dyn_floor', 0x86020000, 0x32ea0006, 0x0200c025);
    guardList(0x800329e4, 'dyn_wall_z', 0x86220000, 0x8e4d13f0, 0x0220c025);
    guardList(0x80032cdc, 'dyn_wall_x', 0x86220000, 0x8e4b13f0, 0x0220c025);
    guardList(0x80033308, 'dyn_ceiling', 0x86220000, 0x02e02825, 0x0220c025);
    guardList(0x8003366c, 'dyn_line', 0x86420000, 0x0002c100, 0x0240c025);
    guardList(0x80033acc, 'dyn_sphere', 0x86020000, 0x02a03025, 0x0200c025);

    guardList(0x8002c078, 'insert_start', 0x340cffff, 0x8fae002c);
    guardList(0x8002c16c, 'insert_next', 0x95230002, 0x26240044);
    guardList(0x800317ac, 'dynamic_mesh', 0x92af0000, 0x31f80001, 0x92af0000);

    return;
  }
  spare(0x800f4c14, 524, 'lists');
  spare(0x801748a8, 408, 'writers');
  if (packed && symbol['mm.maskBuckets']) {
    const mask = symbol['mm.maskBuckets'];
    const hi = (mask + 0x8000) >>> 16;
    const lo = mask & 0xffff;
    for (const [lui, load, next] of [[0x3c030000, 0x8c650000, 0x00021902], [0x3c030000, 0x8c640000, 0xac500004],
      [0x3c020000, 0x8c430000, 0xafb2001c], [0x3c020000, 0x8c430000, 0xafb10014]]) {
      const pc = ram + locate(payload, lui + hi, load + lo, next);
      body(pc, 8, words(0, 0x2400001f | (load & 0x1f0000)));
    }
    protectOwners(label);
  }
  guardList(0x800c1c10, 'ceiling_start', 0x01f88821, 0x8f240018);
  guardList(0x800c1c18, 'ceiling_node', 0x86220000, 0x00024100, 0);
  guardList(0x800c215c, 'sphere_start', 0x8c520010, 0x01004825);
  guardList(0x800c2164, 'sphere_node', 0x86220000, 0x00022100, 0);
  guardList(0x800c0bdc, 'insert_start', 0x340cffff, 0x8fae002c);
  guardList(0x800c0cd0, 'insert_next', 0x95230002, 0x26240044);
  guardList(0x800c777c, 'dyn_floor', 0x86220000, 0x00029100, 0x0220c025);
  guardList(0x800c7ee0, 'dyn_wall_z', 0x86220000, 0x8e4d13f0, 0x0220c025);
  guardList(0x800c8214, 'dyn_wall_x', 0x86220000, 0x8e4913f0, 0x0220c025);
  guardList(0x800c8890, 'dyn_ceiling', 0x86220000, 0x00025100, 0x0220c025);
  guardList(0x800c8c68, 'dyn_line', 0x86220000, 0x8c6c13f0, 0x0220c025);
  guardList(0x800c9130, 'dyn_sphere', 0x86220000, 0x0002c900, 0x0220c025);

  check(0x800c690c, 0xafad0074);
  check(0x800c693c, 0x14200012);
  check(0x800c69a8, 0x10200010);
  check(0x800c6a0c, 0x50200010);
  check(0x800c7318, 0x8fbf005c);
  body(0x800c6944, 68, 'meshFail', 0x3c05801e);
  body(0x800c69b0, 8 + 0x2c, words(jump(0x800c6944), 0), 0x3c05801e);
  body(0x800c6a14, 8, words(jump(0x800c6944), 0), 0x0c021e29);

  edit(0x800c9ecc, 0xafa40000, 0x00807825);
  check(0x800c9f04, 0x3c0a0002);
  body(0x800c9f00, 8, words(jump(cyl + 272), 0), 0x8faf0000);
  if (routines.parts.water && routines.parts.angle) {
    check(0x800ca05c, 0x948e0012);
    body(0x800ca000, 92, 'water', 0x00004025);
    edit(0x800ca198, 0x1506ff9b, 0x1506ff9c);
    check(0x8017feb0, 0x460e6103);
    check(0x801d1dd0, 0x20000000);
    body(0x8017fee4, 488, 'angle', 0x27bdffc8);
  }
  body(0x800c6248, 116, 'get', 0x27bdffe8);
  body(0x800c0e74, 8, words(jump(layout.floor), 0), 0x27bdff70);
  body(0x800c0e7c, 640, 'hooks');
  if (!packed) spare(0x80144a9c, 516, new Uint8Array());
  body(0x80144ca0, 472, 'point');
  body(0x800c12a4, 1440, 'wall', 0x27bdfef0);
  body(0x80135608, 320, 'guard');
  body(0x800c1844, routines.parts.below ? 572 : 804, 'planes');
  if (routines.parts.below) body(0x800c1a80, 232, 'below');
  spare(0x800e2748, 212, 'edges');
  spare(0x800e652c, 296, 'oldac', 0xafb20020);
  for (const [site, old, dest] of [[0x800c3bc4, 0x800c3334, symbol.setup],
    [0x800c3e44, 0x800c10fc, symbol.floorCheck], [0x800c4b18, 0x800c12a4, symbol.walls],
    [0x800c53b0, 0x800c2008, symbol.line]])
    edit(site, jump(old, true), jump(dest, true));
  body(0x800c3d50, 496, 'ray', 0x27bdff48);
  spare(0x800e263c, 260, 'cell', 0x00a08025);
  spare(0x800e2560, 212, 'soft', 0xafa40018);
  spare(0x800e665c, 200, 'far', 0xafb1001c);
  const hook = 0x80000000 + ((get(0x800c1dec) & 0x3ffffff) << 2);
  check(hook + 4, jump(0x800c1df4));
  const inner = part('inner');
  const hi = 0x3c021076;
  const lo = 0x90425432;
  write(inner, locate(inner, hi), (hi & 0xffff0000) | (get(hook) & 0xffff));
  write(inner, locate(inner, lo), (lo & 0xffff0000) | (get(hook + 8) & 0xffff));
  body(0x800c1d7c, 652, inner, 0x27bdff70);
  body(0x800c07f0, 264, 'sign', 0x27bdffb0);
  spare(0x800e2824, 260, 'bands', 0x00a08025);
  body(0x800c7540, 8, words(jump(0x800e2824), 0x02602025), 0x8fbf003c);
  body(0x800c741c, 32, words(jump(cyl + 224), 0x2671000c, 0x2408ffff, 0xa6280002,
    0xae280004, 0x2610ffff, 0x1600fffc, 0x26310064), 0x00008025);
  edit(0x800c74c4, 0x2a410032, 0);
  edit(0x800c74cc, 0x1420ffdf, 0x1657ffdf);
  edit(0x800c74e8, 0x24170032, 0);
  if (packed) {
    const matches = ([pc, size, crc, name]: readonly [number, number, number, string]) =>
      routines.parts['mm.' + name] && (CRC32.buf(code.subarray(pc - base, pc - base + size)) >>> 0) === crc;
    if (mmActorCode.every(matches)) {
      for (const [pc, size, , name] of mmActorCode) body(pc, size, name);
    }
    if (mmDrawCode.every(matches) && get(0x80181804) === 0x00a01025) {
      for (const [pc, size, , name] of mmDrawCode) {
        body(pc, size, name);
        if (name === 'opaqueLimb' || name === 'transformLimb') {
          const limb = code.subarray(pc - base, pc - base + size);
          const rotate = jump(0x801812fc, true);
          edit(pc + locate(limb, rotate), rotate, jump(layout.affine, true));
        }
      }
    }
    if (routines.parts['mm.project'] && routines.parts.water && routines.parts.angle &&
        part('angle').length <= 0x8017ffa0 - 0x8017fee4 && get(0x800ba4e0) === jump(0x80138ba0, true) &&
        get(0x800ba4d8) === 0x26050024 && get(0x800ba4dc) === 0x260600ec && get(0x800ba4e4) === 0x260700f8) {
      body(0x8017ffa0, 0x801800cc - 0x8017ffa0, 'project');
      body(0x800ba4e0, 4, words(jump(0x8017ffa0, true)));
    }
    body(symbol.comboCollisionAC, 280, 'ac', 0x3c020001);
    const maskRoutine = part('mask');
    if (prepareMmMaskCache(maskRoutine, staticEnd, loader)) {
      body(0x80139af0, 296, maskRoutine);
      check(symbol.comboEnemyDamageMask + 4, 0);
      edit(symbol.comboEnemyDamageMask, 0x1080001b, jump(0x80139af0));
    }
    body(0x8017a304, 308, 'zx', 0xafa7000c);
    body(0x800bffc4, 120, 'miny', 0x24090006);
  }
}

export async function installRuntime(builder: RomBuilder, patch: Patchfile) {
  const config = patch.meta.runtimeOptimizations;
  if (config?.version !== 1 && config?.version !== 2) return;
  const ootCollision = (config.ootCollision ?? config.collision) === true;
  const mmCollision = (config.mmCollision ?? config.collision) === true;
  const compact = (config.ootCompactCollision ?? ootCollision) === true
    ? patch.symbols.oot.get('OOT_COMPACT_COLLISION')?.[0] : undefined;
  let bundle: Routines | undefined;
  const filename = config.routines?.symbols['mm.loader'] === MM_RUNTIME.loader ? 'runtime.json' : 'runtime-legacy.json';
  const bundled = async (): Promise<Routines> =>
    bundle ??= JSON.parse(new TextDecoder().decode(await new FileResolver('optimized/').fetch(filename)));
  let routines: Routines = config.routines ?? await bundled();

  if ((ootCollision || mmCollision) && !routines.parts.updateSlots) {
    const current = await bundled();
    const parts = { ...routines.parts };
    for (const key of ['regslot', 'updateSlots', 'waterSlots', 'bands', 'ray', 'cell', 'soft', 'far',
      'oot.fast', 'oot.move', 'oot.ceiling', 'oot.clearfast',
      'mm.fast', 'mm.move', 'mm.ceiling', 'mm.clearfast'])
      parts[key] = current.parts[key];
    routines = { ...routines, parts };
  }
  if (ootCollision && !routines.parts['oot.lists']) {
    const current = await bundled();
    const parts = { ...routines.parts };
    const symbols = { ...routines.symbols };
    for (const key of ['oot.wall', 'oot.lists', 'oot.writers', 'oot.oldOwners', 'oot.oldUnlink']) parts[key] = current.parts[key];
    for (const [name, addr] of Object.entries(current.symbols))
      if (name.startsWith('oot.lists.')) symbols[name] = addr;
    routines = { parts, symbols };
  }
  if (mmCollision && !routines.parts['mm.lists']) {
    const current = await bundled();
    const parts = { ...routines.parts };
    const symbols = { ...routines.symbols };
    for (const key of ['mm.lists', 'mm.writers', 'mm.meshFail', 'mm.wall', 'inner', 'below', 'floor', 'get',
      'ray', 'cell', 'soft', 'far', 'motion', 'hooks', 'oldac', 'edges', 'body', 'guard', 'planes', 'point'])
      parts[key] = current.parts[key];
    for (const [name, addr] of Object.entries(current.symbols))
      if (name.startsWith('mm.lists.') || ['dispatch', 'walls', 'setup', 'line', 'floorCheck'].includes(name))
        symbols[name] = addr;
    routines = { parts, symbols };
  }
  if (mmCollision && config.version === 2 && routines.parts.body?.length === 0x830 * 2 &&
      (CRC32.str(routines.parts.body) >>> 0) === 0xb6fd75a0) {
    const current = await bundled();
    if (current.symbols.floorCheck === routines.symbols.floorCheck &&
        current.parts.edges === routines.parts.edges && current.parts.planes === routines.parts.planes &&
        current.parts.guard === routines.parts.guard && current.parts.point === routines.parts.point) {
      routines = { ...routines, parts: { ...routines.parts, body: current.parts.body } };
    }
  }
  const actorParts = [...mmActorCode, ...mmDrawCode].map(entry => 'mm.' + entry[3]);
  actorParts.push('mm.project');
  if (mmCollision && config.version === 2 && actorParts.some(key => !routines.parts[key])) {
    const current = await bundled();
    const parts = { ...routines.parts };
    for (const key of actorParts) parts[key] ??= current.parts[key];
    routines = { ...routines, parts };
  }
  install(builder, 'oot', routines, config.version === 2, ootCollision, compact);
  install(builder, 'mm', routines, config.version === 2, mmCollision);
}
