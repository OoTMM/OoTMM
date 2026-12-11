import type { Settings } from '@ootmm/core';
import type { World, WorldArea } from './types';

import { ENTRANCES, gameId } from '@ootmm/data';
import { exprTrue } from '../expr';
import { itemByID } from '../items';

const doors = new Map(Object.values(ENTRANCES).filter(e => e.type === 'door').map(e => [e.from, e]));

export function buildDoorAreas(world: World, settings: Settings) {
  for (const [room, parent] of Object.entries(world.areas)) {
    for (const [exit, requirement] of Object.entries(parent.exits)) {
      const door = doors.get(exit);
      if (!door)
        continue;
      if (world.areas[exit] || door.game !== parent.game)
        throw new Error(`Invalid or duplicate door exit: ${exit}`);

      const node: WorldArea = {
        ...parent, boss: false, locations: {}, events: {}, gossip: {},
        exits: { [room]: exprTrue(), [door.to]: requirement },
      };
      world.areas[exit] = node;
      parent.exits[exit] = exprTrue();

      const shuffle = door.game === 'oot' ? settings.smallKeyShuffleOot : settings.smallKeyShuffleMm;
      const locked = door.locked === 'always' || (door.locked === 'anywhere' ?
        shuffle === 'anywhere' : door.locked === true && shuffle !== 'removed');
      if (locked) {
        if (!parent.dungeon)
          throw new Error(`No key pool for ${exit}`);
        const pool = parent.dungeon === 'IST' ? 'ST' : parent.dungeon.toUpperCase();
        const key = itemByID(gameId(door.game, 'SMALL_KEY_' + pool, '_'));
        const ring = itemByID(gameId(door.game, 'KEY_RING_' + pool, '_'));
        node.doorLock = { id: door.id & ~1, room, key, ring };
      }
    }
  }
}
