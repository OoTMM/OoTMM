import type { Settings } from '@ootmm/core';
import type {Item, PlayerItems} from '../items';

import { Monitor, Random, sample, countMapAdd, countMapRemove } from '@ootmm/core';
import { ItemGroups, Items, itemByID, makePlayerItem } from '../items';
import { mustStartWithMasterSword } from '../helpers';

type LogicPassConfigState = {
  monitor: Monitor,
  settings: Settings,
  random: Random,
};

function startingItemsWithMaskAliases(settings: Settings) {
  const items = { ...settings.startingItems };
  const masks = [
    ['DEKU', settings.dekuMaskOot !== 'off', settings.sharedMaskDeku],
    ['GORON', true, settings.sharedMaskGoron],
    ['ZORA', true, settings.sharedMaskZora],
    ['FIERCE_DEITY', settings.fierceDeityMaskOot, settings.sharedMaskFierceDeity],
  ] as const;

  for (const [mask, availableInOot, shared] of masks) {
    const ootId = `OOT_MASK_${mask}`;
    const mmId = `MM_MASK_${mask}`;
    const sharedId = `SHARED_MASK_${mask}`;

    if (settings.games === 'ootmm' && availableInOot && shared) {
      const count = Math.max(items[ootId] ?? 0, items[mmId] ?? 0, items[sharedId] ?? 0);
      if (count > 0)
        items[sharedId] = count;
      delete items[ootId];
      delete items[mmId];
    } else {
      delete items[sharedId];
      if (settings.games === 'mm' || !availableInOot)
        delete items[ootId];
      if (settings.games === 'oot')
        delete items[mmId];
    }
  }

  return items;
}

class LogicPassConfig {
  private startingItems: PlayerItems;

  constructor(
    private readonly state: LogicPassConfigState,
  ) {
    /* Starting items */
    this.startingItems = new Map;

    for (const [itemId, count] of Object.entries(startingItemsWithMaskAliases(state.settings))) {
      let randomBottleGroup: Set<Item> | undefined;

      switch (itemId) {
        case 'OOT_BOTTLE_RANDOM':
          randomBottleGroup = ItemGroups.BOTTLES_OOT;
          break;
        case 'MM_BOTTLE_RANDOM':
          randomBottleGroup = ItemGroups.BOTTLES_MM;
          break;
        case 'SHARED_BOTTLE_RANDOM':
          randomBottleGroup = ItemGroups.BOTTLES_SHARED;
          break;
      }

      if (randomBottleGroup) {
        for (let playerId = 0; playerId < this.state.settings.players; ++playerId) {
          for (let i = 0; i < count; ++i) {
            const item = sample(this.state.random, randomBottleGroup);
            const pi = makePlayerItem(item, playerId);
            countMapAdd(this.startingItems, pi);
          }
        }
        continue;
      }

      const item = itemByID(itemId);
      for (let playerId = 0; playerId < this.state.settings.players; ++playerId) {
        const pi = makePlayerItem(item, playerId);
        countMapAdd(this.startingItems, pi, count);
      }
    }
  }

  private startingFairies() {
    const { settings } = this.state;

    for (let playerId = 0; playerId < this.state.settings.players; ++playerId) {
      const piWf = makePlayerItem(Items.MM_STRAY_FAIRY_WF, playerId);
      const piSh = makePlayerItem(Items.MM_STRAY_FAIRY_SH, playerId);
      const piGb = makePlayerItem(Items.MM_STRAY_FAIRY_GB, playerId);
      const piSt = makePlayerItem(Items.MM_STRAY_FAIRY_ST, playerId);

      if (settings.strayFairyChestShuffle === 'starting') {
        countMapAdd(this.startingItems, piWf, 3);
        countMapAdd(this.startingItems, piSh, 7);
        countMapAdd(this.startingItems, piGb, 6);
        countMapAdd(this.startingItems, piSt, 15);
      }

      if (['starting', 'removed'].includes(settings.strayFairyOtherShuffle)) {
        countMapAdd(this.startingItems, piWf, 12);
        countMapAdd(this.startingItems, piSh, 8);
        countMapAdd(this.startingItems, piGb, 9);
      }
    }
  }

  run() {
    this.state.monitor.log('Logic: Config');

    for (let playerId = 0; playerId < this.state.settings.players; ++playerId) {
      const piSword = makePlayerItem(Items.OOT_SWORD, playerId);
      const piSwordMaster = makePlayerItem(Items.OOT_SWORD_MASTER, playerId);

      if (mustStartWithMasterSword(this.state.settings)) {
        if (this.state.settings.progressiveSwordsOot === 'progressive') {
          if ((this.startingItems.get(piSword) || 0) > 1) {
            countMapRemove(this.startingItems, piSword, 1);
          }
        } else {
          if (this.startingItems.has(piSwordMaster)) {
            countMapRemove(this.startingItems, piSwordMaster, 1);
          }
        }
      }
    }

    /* Handle fairies */
    this.startingFairies();

    /* Handle MM clocks */
    if (this.state.settings.clocksMm && this.state.settings.progressiveClocks === 'separate') {
      for (let playerId = 0; playerId < this.state.settings.players; ++playerId) {
        /* Check if the player already has a clock */
        let hasClock = false;
        for (const c of ItemGroups.CLOCKS) {
          const pi = makePlayerItem(c, playerId);
          if (this.startingItems.has(pi)) {
            hasClock = true;
            break;
          }
        }

        if (hasClock)
          continue;

        /* Player doesn't have a clock, assign one at random */
        const c = sample(this.state.random, ItemGroups.CLOCKS);
        const pi = makePlayerItem(c, playerId);
        countMapAdd(this.startingItems, pi);
      }
    }

    return { startingItems: this.startingItems };
  }
}

export function logicPassConfig(state: LogicPassConfigState) {
  return new LogicPassConfig(state).run();
}
