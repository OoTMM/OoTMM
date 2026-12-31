import type { Settings } from '@ootmm/core';
import type { LogicResult, LogicResultWorld, ItemsCount } from '@ootmm/logic';

import { countMapAdd } from '@ootmm/core';
import { getPreActivatedOwlsLocations, locationsZelda, makePlayerLocations, ItemGroups, ItemHelpers } from '@ootmm/logic';
import { toU16Buffer } from '../util';
import { gi } from './util';

type RandomizerPatcherStartingItemsContext = {
  worldId: number;
  logic: LogicResult;
  settings: Settings;
};

export class RandomizerPatcherStartingItems {
  private world: LogicResultWorld;
  private startingChecks: number[] = [];
  private ctx: RandomizerPatcherStartingItemsContext;

  constructor(ctx: RandomizerPatcherStartingItemsContext) {
    this.ctx = ctx;
    this.world = ctx.logic.worlds[ctx.worldId];
  }

  public static run(ctx: RandomizerPatcherStartingItemsContext) {
    return (new RandomizerPatcherStartingItems(ctx)).execute();
  }

  private execute(): Uint8Array {
    const ids: number[] = [];
    const ids2: number[] = [];
    const items = this.effectiveStartingItems();
    for (const [item, count] of items.entries()) {
      const id = gi(this.ctx.settings, 'oot', item, false);
      if (id === undefined) {
        throw new Error(`Unknown item ${item.id}`);
      }
      /* Consumables need to be added late */
      if (ItemHelpers.isItemUnlimitedStarting(item)) {
        ids2.push(id);
        ids2.push(count);
      } else {
        ids.push(id);
        ids.push(count);
      }
    }
    return toU16Buffer([...ids, ...ids2, ...this.startingChecks, 0xffff, 0xffff]);
  }

  private effectiveStartingItems(): ItemsCount {
    const itemsCount: ItemsCount = new Map;
    for (const [pi, count] of this.ctx.logic.startingItems) {
      if (pi.player === this.ctx.worldId) {
        itemsCount.set(pi.item, count);
      }
    }

    if (this.ctx.settings.tingleShuffle === 'starting') {
      for (const item of ItemGroups.TINGLE_MAPS) {
        itemsCount.set(item, 1);
      }
    }

    if (this.ctx.settings.mapCompassShuffle === 'starting') {
      for (const item of [...ItemGroups.MAPS, ...ItemGroups.COMPASSES]) {
        if (ItemHelpers.mapCompassEnabled(item, this.ctx.settings))
          itemsCount.set(item, 1);
      }
    }

    if (this.ctx.settings.skipZelda) this.addStartingItemLocsWorld(locationsZelda(this.ctx.settings), itemsCount);
    if (this.ctx.settings.gerudoFortress === 'open') this.addStartingItemLocsWorld(['OOT Gerudo Member Card'], itemsCount);
    if (this.ctx.settings.mmPreActivatedOwls.type !== 'none') this.addStartingItemLocsWorld(getPreActivatedOwlsLocations(this.world.resolvedFlags), itemsCount);

    return itemsCount;
  }

  private addStartingItemLocsWorld(locs: string[], items: ItemsCount) {
    for (const id of locs) {
      const check = this.world.checks.locations.get(id);
      if (check)
        this.startingChecks.push(0x8000 | check.index, (check.region << 8) | check.dungeon);
    }
    const l = makePlayerLocations(this.ctx.settings, locs);
    const i = l.map(x => this.ctx.logic.items.get(x)!);

    for (const item of i) {
      if (item.player === this.ctx.worldId) {
        countMapAdd(items, item.item);
      }
    }
  }
}
