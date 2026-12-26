import { bufReadU32BE as read } from '../combo/util/buffer';
import { PAYLOAD_LAYOUT } from '../combo/config';
import { prepareOcRegisters } from '../combo/optimizations/oc-registers';

export function checkRuntimeLayout(game: 'oot' | 'mm', code: Uint8Array, symbols: Record<string, number>) {
  const base = PAYLOAD_LAYOUT[game].vram;
  const mm = game === 'mm';
  function check(name: string, offset: number, expected: number, mask = 0xffffffff) {
    const pos = symbols[name] - base + offset;
    if (!Number.isInteger(pos) || pos < 0 || pos + 4 > code.length ||
        (read(code, pos) & mask) !== (expected & mask))
      throw new Error(`${game} optimized runtime mismatch at ${name}+0x${offset.toString(16)}`);
  }

  check('nativePlacementState', 0, 0x3c020000, 0xffff0000);
  check('nativePlacementState', 4, 0x8c420000, 0xffff0000);

  const ac = 'comboCollisionAC';
  const oc = 'comboCollisionOC';
  function checkList(name: string, offset: number, list: string, indirect: boolean) {
    const addr = symbols[list];
    if (!addr || addr < base || addr + (indirect ? 4 : 512 * 4) > base + code.length)
      throw new Error(`${game} invalid collider storage for ${list}`);
    check(name, offset, (indirect ? 0x3c020000 : 0x3c110000) + ((addr + 0x8000) >>> 16));
    check(name, offset + 4, (indirect ? 0x8c520000 : 0x26310000) + (addr & 0xffff));
  }

  checkList(ac, 0x28, 'sCollidersAC', false);
  check(ac, 0x68, 0x8c470000);
  check(ac, 0x70, 0x26100001);
  check(ac, 0x74, 0x90e20011);

  check(oc, 8, 0x27bdffd0);
  check(oc, 0x34, mm ? 0x3c13801c : 0x3c13800f);
  check(oc, 0x3c, mm ? 0x2673a420 : 0x2673fb4c);
  check(oc, 0x70, 0x8c460000);
  check(oc, 0x78, 0x26100001);
  checkList(oc, 0x2c, mm ? 'sOcList' : 'sCollidersOC', mm);
  const start = symbols[oc] - base;
  prepareOcRegisters(new Uint8Array(code.subarray(start, start + 0x90)), 0);

  if (mm) {
    check('comboEnemyCollisionEnter', 0, 0x27bdffd8);
    check('comboEnemyCollisionLeave', 0, 0x27bdffe0);
  }
}
