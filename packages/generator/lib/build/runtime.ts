import { execFileSync } from 'node:child_process';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import path from 'node:path';
import { MM_LEGACY_RUNTIME, MM_RUNTIME, MM_OVERLAY_LOADER_SIZE } from '../combo/config';

import { checkRuntimeLayout } from './check-runtime';

type Symbols = Record<string, number>;

export function buildRuntime(compiler: string, buildDir: string, binDir: string, legacy = false) {
  const layout = legacy ? MM_LEGACY_RUNTIME : MM_RUNTIME;
  const hex = (addr: number) => '0x' + addr.toString(16);
  const mmFlags = [
    '-DMM_CRC_TABLE=' + hex(layout.crc),
    '-DMM_COMPACT=' + hex(layout.motion),
    '-DMM_SAMPLE=' + hex(layout.motion + 0x3f0),
    '-DMM_FLOOR_CHECK=' + hex(layout.tiles),
    '-DMM_ACTIVE=' + hex(layout.tiles + 0x828),
    '-DMM_BANDS=' + hex(layout.tiles + 0x830),
  ];
  const prefix = compiler.replace(/gcc$/, '');
  const src = path.resolve(import.meta.dirname, '../../optimizations/native');
  const cwd = path.join(buildDir, 'optimization');
  mkdirSync(cwd, { recursive: true });
  const parts: Record<string, string> = {};
  const symbols: Symbols = {};
  const run = (file: string, ...args: string[]) => execFileSync(file, args, { cwd, encoding: 'utf8' });

  function compile(name: string, game = 'mm', opt = '-Os', flags: string[] = []) {
    const target = name + '.o';
    run(compiler, '-EB', '-c', '-mabi=32', '-march=vr4300', '-mtune=vr4300',
      '-G0', '-fno-pic', '-mno-abicalls', '-ffp-contract=off', '-ffreestanding',
      '-fno-strict-aliasing', opt, '-D' + game.toUpperCase(), ...(game === 'mm' ? mmFlags : []), ...flags,
      ...(name.endsWith('.s') ? ['-x', 'assembler-with-cpp'] : []), path.join(src, name), '-o', target);
    return target;
  }

  function extract(obj: string, section: string, key: string) {
    run(prefix + 'objcopy', '-O', 'binary', '-j', '.' + section, obj, 'part');
    const bytes = readFileSync(path.join(cwd, 'part'));
    if (!bytes.length) throw new Error('Empty routine ' + key);
    parts[key] = bytes.toString('hex');
  }

  function addresses(file: string) {
    const result: Symbols = {};
    for (const line of run(prefix + 'nm', '--defined-only', file).trim().split('\n')) {
      const [addr, , name] = line.split(/\s+/);
      result[name] = parseInt(addr.slice(-8), 16);
    }
    return result;
  }

  function link(inputs: string[], script: string, sections: string, key = '') {
    writeFileSync(path.join(cwd, 'code.ld'), 'SECTIONS { ' + script + ' /DISCARD/ : { *(*) } }');
    run(prefix + 'ld', '-EB', '-T', 'code.ld', ...inputs, '-o', 'code.elf');
    for (const section of sections.split(' ')) extract('code.elf', section, key + section);
    return addresses('code.elf');
  }

  function assembly(name: string, sections: string, game?: string) {
    const obj = compile(name + '.s', game);
    for (const section of sections.split(' ')) extract(obj, section, (game ? game + '.' : '') + section);
  }

  assembly('mm-actor', 'actorDistance actorVectors vectorYaw matrixPut setupDL matrixAlloc actorCull project skinAlloc matrixGet', 'mm');
  for (const game of ['oot', 'mm'] as const) {
    const mm = game === 'mm';
    const key = game + '.';
    for (const [name, sections] of [['skeleton', mm ? 'rig copy standard opaqueLimb transformLimb' : 'rig copy'], ['posemath', 'rot'], ['matrix', 'matrix']])
      assembly(name, sections, game);
    const [seg, blend, cut, plane, wall] = mm ?
      ['8017d2fc', '80135448', '8017d220', '8017ba4c', '800c12a4'] :
      ['800a7fc8', '8008afb8', '800a7eec', '800a69a4', '8002c714'];
    link([compile('round.c', game, '-O2')],
      'cut = 0x' + cut + '; .seg 0x' + seg + ' : { *(.seg) } .blend 0x' + blend +
      ' : { *(.blend) *(.rodata*) . = 0x300; *(.lerp) }', 'seg blend', key);
    for (const [name, sections] of [['broad', 'fast ceiling'], ['mover', 'move'], ['bands', 'clearfast']])
      assembly(name, sections, game);
    const math = compile('math.c', game, '-O2', ['-fno-math-errno']);
    extract(math, 'cyl', 'cyl');
    link([math], '.plane 0x' + plane + ' : { *(.plane) *(.rodata*) }', 'plane', key);
    link([compile('sweep.c', game, '-Os', ['-fno-math-errno'])],
      '.wall 0x' + wall + ' : { *(.wall) *(.text*) *(.rodata*) }', 'wall', key);

    if (mm) {
      const lists = link([compile('mm-lists.s', game)], '.lists 0x800f4c14 : { *(.lists) } ' +
        '.writers 0x801748a8 : { *(.writers) } .meshFail 0x800c6944 : { *(.meshFail) }',
        'lists writers meshFail', key);
      for (const [label, addr] of Object.entries(lists)) symbols['mm.lists.' + label] = addr;
    } else {
      const lists = link([compile('oot-lists.s', game)], '.lists 0x8002cc80 : { *(.lists) } ' +
        '.writers 0x800ab850 : { *(.writers) } ' +
        '.oldOwners 0x8008b200 : { *(.oldOwners) } .oldUnlink 0x8008fc18 : { *(.oldUnlink) }',
        'lists writers oldOwners oldUnlink', key);
      for (const [label, addr] of Object.entries(lists)) symbols['oot.lists.' + label] = addr;
    }

    const payload = addresses(path.join(buildDir, game));
    checkRuntimeLayout(game, readFileSync(path.join(binDir, game + '_payload.bin')), payload);
    function address(name: string) {
      if (!payload[name]) throw new Error('Missing ' + game + ' symbol ' + name);
      return '0x' + payload[name].toString(16);
    }
    const flags = ['-DTRIM_ADDR=' + address(mm ? 'comboEnemyArenaTrimOverlay' : 'comboReleaseRelocations')];
    symbols[key + 'maskBuckets'] = Number(address('sMaskBucketMask'));
    if (mm) {
      flags.push('-DPLAY_ADDR=' + address('gPlay'), '-DALLOC_R=' + address('enemyArenaAllocR'));
      for (const name of ['comboEnemyDamageMask', 'comboCollisionAC', 'comboEnemyCrc32']) {
        symbols[name] = Number(address(name));
      }
      extract(compile('ac.s', game, '-Os', ['-DAC_LIST=' + address('sCollidersAC')]), 'text', 'ac');
      extract(compile('mask.s', game, '-Os', ['-DLOADED=' + address('sLoadedVrom'),
        '-DMASK_CACHE=' + layout.mask,
        '-DTABLES=' + address('gForeignEnemyDamageTablesVrom'),
        '-DMASK_BODY=' + (symbols.comboEnemyDamageMask + 8)]), 'text', 'mask');
    }
    const loader = link([compile('loader.c', game, '-Os', flags)],
      (mm ? '.text ' + hex(layout.loader) + ' : { *(.fix*) ' : '.fix 0x8008b0b0 : { *(.fix*) } .text 0x8008fa88 : { ') +
      '*(.text*) *(.rodata*) *(.data*) *(.bss*) }', mm ? 'text' : 'fix text', key);
    symbols[key + 'native'] = loader.native;
    symbols[key + 'oldLoader'] = Number(address(mm ? 'enemyActorOverlayLoad' : 'ActorLoadTrimmed'));
    if (mm) {
      symbols.route = loader.route;
      symbols['mm.loader'] = layout.loader;
    }
    if (parts[key + 'text'].length / 2 > (mm ? MM_OVERLAY_LOADER_SIZE : 528) || (!mm && parts['oot.fix'].length > 992))
      throw new Error('Oversize ' + game + ' overlay decoder');
  }

  for (const name of ['crc', 'yaz', 'ootyaz', 'dust', 'blend', 'affine', 'frame', 'interpolate', 'zx', 'miny'])
    extract(compile(name + '.s'), 'text', name === 'blend' ? 'blendFast' : name);
  assembly('query', 'water angle');
  link([compile('sound.s'), compile('playback.c', 'mm', '-O2')],
    '.book 0x801898b8 : { *(.book) } .sampleEffects 0x8018a170 : { *(.sampleEffects) } ' +
    '.envelope 0x8018a9d8 : { *(.envelope) } .block 0x8018ab60 : { *(.block) } ' +
    '.sampleState 0x80194930 : { *(.sampleState) *(.rodata*) } .channelOps 0x80194c40 : { *(.channelOps) } ' +
    '.channelSound 0x80196a00 : { *(.channelSound) } .channel 0x801992f4 : { *(.channel) }',
    'book sampleEffects envelope block sampleState channelOps channelSound channel');
  assembly('core', 'regslot updateSlots waterSlots');
  assembly('sine', 'sine');
  assembly('bands', 'bands');
  assembly('inner', 'sign');
  const small = ['-fno-guess-branch-probability'];
  link([compile('inner.c', 'mm', '-Os', small)], '.inner 0x800c1d7c : { *(.loop) } .below 0x800c1a80 : { *(.below) }', 'inner below');
  extract(compile('oot-decode.s', 'oot'), 'text', 'decoder');
  extract(compile('budget.s', 'oot'), 'text', 'budget');
  const dyna = compile('dyna.s');
  link([compile('hot.s'), dyna], '.scan 0x800c734c : { *(.scan) *(.flags) } ' +
    '.animation 0x80134654 : { *(.animation) }', 'animation');
  link([compile('floor.c', 'mm', '-O2', ['-fno-reorder-blocks']), dyna],
    '.floor ' + hex(layout.floor) + ' : { *(.floor) *(.rodata*) } .get 0x800c6248 : { *(.get) }', 'floor get');
  link([compile('ray.c', 'mm', '-Os', small)], '.ray 0x800c3d50 : { *(.ray) } .cell 0x800e263c : { *(.cell) } ' +
    '.soft 0x800e2560 : { *(.soft) } .far 0x800e665c : { *(.far) *(.rodata*) }', 'ray cell soft far');
  const motion = link([compile('compact.c', 'mm', '-Os', ['-DLEAN', ...small, '-fno-tree-forwprop']),
    compile('motion.s'), compile('sample.c', 'mm', '-Os', ['-DLEAN'])],
    '.motion ' + hex(layout.motion) + ' : { *(.entry) *(.dispatch) . = 0x3f0; *(.sample) *(.text*) *(.rodata*) *(.data*) ' +
    '*(.bss*) . = ALIGN(16); end = .; }', 'motion');
  const tileReturn = '. = 0x808; LONG(0x03e00008) LONG(0) ';
  const tiles = link([compile('tiles.c')], '.hooks 0x800c0e7c : { *(.initgrid) *(.walls) } ' +
    '.oldac 0x800e652c : { *(.shortline) } .edges 0x800e2748 : { *(.edges) } ' +
    '.guard 0x80135608 : { *(.guard) } .planes 0x800c1844 : { *(.planes) *(.outside) } .point 0x80144ca0 : { *(.point) *(.rodata*) } ' +
    '.body ' + hex(layout.tiles) + ' : { *(.floor) *(.fill) *(.edge) *(.text*) *(.rodata*) *(.data*) ' +
    tileReturn + '. = 0x824; *(.bss*) ' +
    '. = ALIGN(16); end = .; }', 'hooks oldac edges body point guard planes');
  for (const [section, bytes] of Object.entries({ 'mm.lists': 524, 'mm.writers': 408, 'mm.meshFail': 68,
    'mm.wall': 1440, inner: 652, below: 232, floor: 1472, ray: 496, planes: 572, point: 472 })) {
    if (parts[section].length > 2 * bytes) throw new Error('Oversize MM routine ' + section);
  }
  if (motion.sample !== layout.motion + 0x3f0 || motion.end > layout.tiles ||
      tiles.end > layout.tiles + 0x830 || tiles.active !== layout.tiles + 0x828 ||
      tiles.floorCheck !== layout.tiles || tiles.setup !== 0x800c0e7c || tiles.line !== 0x800e652c)
    throw new Error('Unexpected MM runtime layout');
  for (const name of ['walls', 'setup', 'line', 'floorCheck']) symbols[name] = tiles[name];
  symbols.dispatch = motion.dispatch;
  writeFileSync(path.join(binDir, legacy ? 'runtime-legacy.json' : 'runtime.json'), JSON.stringify({ parts, symbols }));
}
