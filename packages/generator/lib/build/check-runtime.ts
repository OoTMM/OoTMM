import { bufReadU32BE as read } from '../combo/util/buffer';
import { PAYLOAD_LAYOUT } from '../combo/config';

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
  function listAddress(list: string, indirect: boolean) {
    const addr = symbols[list];
    if (!addr || addr < base || addr + (indirect ? 4 : 512 * 4) > base + code.length)
      throw new Error(`${game} invalid collider storage for ${list}`);
    return addr;
  }

  listAddress(mm ? 'sOcList' : 'sCollidersOC', mm);
  const addr = listAddress('sCollidersAC', false);
  check(ac, 0x28, 0x3c110000 + ((addr + 0x8000) >>> 16));
  check(ac, 0x2c, 0x26310000 + (addr & 0xffff));
  check(ac, 0x68, 0x8c470000);
  check(ac, 0x70, 0x26100001);
  check(ac, 0x74, 0x90e20011);

  if (mm) {
    check('comboEnemyCollisionEnter', 0, 0x27bdffd8);
    check('comboEnemyCollisionLeave', 0, 0x27bdffe0);
  }
}
