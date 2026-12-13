import type { Settings } from '@ootmm/core';
import type { LogicResult } from '@ootmm/logic';
import { OOT_DEKU_FLOWERS } from '@ootmm/data';

import { Patchfile } from '../patch-build/patchfile';

import { RandomizerPatcherConfig } from './config';
import { RandomizerPatcherStartingItems } from './starting-items';
import { RandomizerPatcherHints } from './hints';
import { RandomizerPatcherEntrances } from './entrances';
import { RandomizerPatcherChecks } from './checks';
import { toU8Buffer, toU16Buffer } from '../util';
import { RandomizerPatcherXflags } from './xflags';

export function patchRandomizer(worldId: number, logic: LogicResult, settings: Settings, patchfile: Patchfile) {
  const bufConfig = RandomizerPatcherConfig.run({ worldId, logic, settings });
  const bufStartingItems = RandomizerPatcherStartingItems.run({ worldId, logic, settings });
  const bufChecks = RandomizerPatcherChecks.run({ worldId, logic, settings });
  const bufXflags = RandomizerPatcherXflags.run();
  const bufHintsOot = RandomizerPatcherHints.run({ worldId, logic, settings, game: 'oot' });
  const bufHintsMm = RandomizerPatcherHints.run({ worldId, logic, settings, game: 'mm' });
  const bufEntrances = RandomizerPatcherEntrances.run({ worldId, logic });

  patchfile.addSymbolPatch('MULTI_WORLD_ID', toU8Buffer([worldId + 1]));
  patchfile.addNewFile({ vrom: 0xf0200000, data: bufConfig, compressed: true });
  patchfile.addNewFile({ vrom: 0xf0300000, data: bufStartingItems, compressed: false });
  patchfile.addNewFile({ vrom: 0xf0400000, data: bufChecks, compressed: false });
  patchfile.addNewFile({ vrom: 0xf0500000, data: bufXflags, compressed: false });
  patchfile.addNewFile({ vrom: 0xf0600000, data: bufHintsOot, compressed: true });
  patchfile.addNewFile({ vrom: 0xf0700000, data: bufHintsMm, compressed: true });
  patchfile.addNewFile({ vrom: 0xf0800000, data: bufEntrances, compressed: false });
  if (settings.dekuMaskOot === 'flowers') {
    const flowers = OOT_DEKU_FLOWERS.placements.flatMap(({ scene, room, x, y, z, type }) =>
      [scene, room, 0x7b, x, y, z, 0, 0, 0, type === 'gold' ? 0x100 : 0]);
    flowers.push(-1, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    patchfile.addNewFile({ vrom: 0xf0900000, data: toU16Buffer(flowers), compressed: false });
  }
}
