import type { Game } from '@ootmm/data';
import type { Patchfile } from '../patch-build/patchfile';
import type { RomBuilder } from '../rom-builder';
import { MM_OVERLAY_LOADER, MM_STATIC_LIMIT } from '../config';
import { FileResolver } from '../file-resolver';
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

function install(builder: RomBuilder, game: Game, routines: Routines, collision: boolean, compact: number, packed: boolean) {
  const mm = game === 'mm';
  const code = builder.fileByNameRequired(game + '/code').data;
  const file = builder.fileByNameRequired(game + '/payload');
  const base = mm ? 0x800a5ac0 : 0x800110a0;
  const ram = mm ? 0x80700000 : 0x80400000;
  let payload = file.data;
  const symbol = routines.symbols;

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

  if (mm) {
    if (payload.length > (packed ? MM_STATIC_LIMIT : 0x7ed00)) throw Error('MM runtime no longer fits its reserved tail');
    const extended = new Uint8Array(0x7fff0);
    extended.set(payload);
    const motion = part('motion');
    const start = collision ? 0x8077f2c0 : symbol.dispatch;
    extended.set(motion.subarray(start - 0x8077f2c0), start - ram);
    if (collision) {
      extended.set(part('floor'), 0x7ed00);
      extended.set(part('body'), 0x7f790);
    }
    file.data = payload = extended;
    if (file.vram?.mm) file.vram.mm = [ram, ram + extended.length];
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
      body(MM_OVERLAY_LOADER, 0x530, 'text', 0);
      edit(0x800bad90, jump(0x80102c60, true), jump(symbol.route, true));
      const crc = part('crc');
      if (crc.length > 96 || get(symbol.comboEnemyCrc32) >>> 16 !== 0x3c07)
        throw new Error('Unknown enemy CRC routine');
      body(symbol.comboEnemyCrc32, crc.length, crc);
      for (let i = 0; i < 256; i++) {
        let n = i;
        for (let bit = 0; bit < 8; bit++) n = (n >>> 1) ^ ((n & 1) ? 0xedb88320 : 0);
        write(payload, 0x7e8c0 + 4 * i, n);
      }
      body(blend, 448, 'blendFast', 0x3c028013);
      check(0x801817fc, 0x3c084780);
      body(0x80139a00, 8, words(jump(0x801817fc), 0), 0x3c014780);
      body(0x80139a08, 232, 'dust');
      const dust = builder.fileByNameRequired('mm/actors/ovl_Effect_Ss_Dust').data;
      if (read(dust, 0x1d0) !== 0x0c04e5eb) throw new Error('Unknown dust effect');
      write(dust, 0x1d0, jump(0x80139a08, true));
      body(0x8077e500, 960, 'affine', 0);
      const rig = code.subarray(0x80133cdc - base, 0x80133cdc - base + 588);
      edit(0x80133cdc + locate(rig, jump(0x801812fc, true)), jump(0x801812fc, true), jump(0x8077e500, true));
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
  const loops = mm ? [[0x800c7b4c, 6], [0x800c878c, 21], [0x800c8b80, 19], [0x800c9068, 20]]
    : [[0x8003266c, 6], [0x80033204, 21], [0x80033500, 19], [0x80033a1c, 20]];
  for (const [pc, src] of loops) {
    const dst = pc === 0x80033500 ? 30 : 1;
    edit(pc, 0x24000032 + (dst << 16), 0x90000051 + (dst << 16) + (src << 21));
  }
  const cyl = mm ? 0x8017f47c : 0x800a9dd0;
  body(cyl, 464, 'cyl', 0x27bdffe8);
  body(cyl + 320, 144, part('fast').subarray(0, 92));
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
  const entry = 0x80000000 + ((get(oc) & 0x3ffffff) << 2);
  const pair = part('pair');
  if (!mm) write(pair, 48, 0);
  pair.set(words(jump(entry + 0x40), 0), pair.length - 8);
  spare(oc + 8, 0x160, pair, mm ? 0xafb10018 : 0xafb1001c);
  body(entry + 0x8c, 216, words(jump(oc + 8), 0), 0x8ca201c0);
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
  body(entry + 0x94, 80, fastSin);
  body(sin - 64, 64, words(jump(entry + 0x94), 0x24844000), 0x27bdffe8);
  body(sin, 64, words(jump(entry + 0x94), 0), 0x27bdffe8);

  const move = mm ? 0x800e7c6c : 0x80050970;
  spare(move, 316, 'move', 0xafb7003c);
  body(mm ? 0x800c8580 : 0x8003300c, 8, words(jump(move), 0), 0x27bdff60);
  body(mm ? 0x800c8eec : 0x800338a8, 8, words(jump(move + 48), 0), mm ? 0x27bdff60 : 0x27bdff68);
  if (!mm) {
    at(compact);
    edit(0x8002f01c, 0x0c00b9c3, jump(compact, true));
    body(0x8002c714, 2196, 'wall', 0x27bdfef8);
    return;
  }
  edit(0x800c9ecc, 0xafa40000, 0x00807825);
  edit(0x800c9f00, 0x8faf0000, 0x90a60051);
  if (routines.parts.water && routines.parts.angle) {
    check(0x800ca05c, 0x948e0012);
    body(0x800ca000, 92, 'water', 0x00004025);
    edit(0x800ca198, 0x1506ff9b, 0x1506ff9c);
    check(0x8017feb0, 0x460e6103);
    check(0x801d1dd0, 0x20000000);
    body(0x8017fee4, 488, 'angle', 0x27bdffc8);
  }
  body(0x800c6248, 116, 'get', 0x27bdffe8);
  body(0x800c0e74, 8, words(jump(0x8077ed00), 0), 0x27bdff70);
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
  const hi = routines.parts.below ? 0x3c021076 : 0x3c041076;
  const lo = routines.parts.below ? 0x90555432 : 0x90945432;
  write(inner, locate(inner, hi), (hi & 0xffff0000) | (get(hook) & 0xffff));
  write(inner, locate(inner, lo), (lo & 0xffff0000) | (get(hook + 8) & 0xffff));
  body(0x800c1d7c, 652, inner, 0x27bdff70);
  body(0x800c07f0, 264, 'sign', 0x27bdffb0);
  spare(0x800e2824, 260, 'bands', 0x00a08025);
  body(0x800c7540, 8, words(jump(0x800e2824), 0x02602025), 0x8fbf003c);
  body(0x800c741c, 32, words(0x92700001, 0x2671000c, 0x2408ffff, 0xa6280002,
    0xae280004, 0x2610ffff, 0x1600fffc, 0x26310064), 0x00008025);
  edit(0x800c74c4, 0x2a410032, 0x92610001);
  edit(0x800c74cc, 0x1420ffdf, 0x1641ffdf);
  edit(0x800c74e8, 0x24170032, 0x92770001);
  if (packed) {
    body(symbol.comboCollisionAC, 280, 'ac', 0x3c020001);
    body(0x80139af0, 296, 'mask');
    check(symbol.comboEnemyDamageMask + 4, 0);
    edit(symbol.comboEnemyDamageMask, 0x1080001b, jump(0x80139af0));
    body(0x8017a304, 308, 'zx', 0xafa7000c);
    body(0x800bffc4, 120, 'miny', 0x24090006);
  }
}

export async function installRuntime(builder: RomBuilder, patch: Patchfile) {
  const config = patch.meta.runtimeOptimizations;
  if (config?.version !== 1 && config?.version !== 2) return;
  const routines: Routines = config.routines ??
    JSON.parse(new TextDecoder().decode(await new FileResolver('optimized/').fetch('runtime.json')));
  for (const game of ['oot', 'mm'] as const)
    install(builder, game, routines, config.collision === true, patch.symbols.oot.get('OOT_COMPACT_COLLISION')?.[0] ?? 0, config.version === 2);
}
