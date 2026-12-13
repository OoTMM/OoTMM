import { isPlainDoor } from './door-rooms';
import type { Settings } from '@ootmm/core';
import { ENTRANCES, type Entrance } from '@ootmm/data';
import { itemByID, type Item } from '../items';
import type { RoomExchange } from './doors';
import type { World, WorldArea } from './types';

export const keyHome = (d: string) => d === 'IST' ? 'ST' : d === 'Tower' ? 'Ganon' : d;
const oot = ['DT', 'DC', 'JJ', 'Forest', 'Fire', 'Water', 'Spirit', 'Shadow', 'BotW', 'IC', 'GTG', 'Ganon'];
const mm = ['WF', 'SH', 'GB', 'ST', 'SSH', 'OSH', 'BtW', 'ACoI', 'SS'];
const bossHomes = new Set([...oot.slice(1, 8), ...mm.slice(0, 4)]);
const keyless = new Set(['DT', 'DC', 'JJ']);

export const homeKeys = new Map([...oot, ...mm].map(home => {
  const isMm = mm.includes(home);
  const item = (kind: string) => itemByID((isMm ? 'MM_' : 'OOT_') + kind + '_' + home.toUpperCase());
  return [home, {
    isMm, key: item('SMALL_KEY'), ring: item('KEY_RING'), boss: bossHomes.has(home) ? item('BOSS_KEY') : undefined,
  }] as const;
}));

export function needsBossKey(physical: string, home: string, settings: Settings) {
  const keys = homeKeys.get(keyHome(home));
  return keys?.boss && !keyless.has(physical) && (keys.isMm ? settings.bossKeyShuffleMm : settings.bossKeyShuffleOot) !== 'removed'
    ? keys.boss : undefined;
}

export function homeKeyPlan(world: World, pairs: RoomExchange[], settings: Settings, layout?: World) {
  const homes = new Map<Entrance, string>();
  const approaches = new Map<string, string>();
  function assign(room: RoomExchange[0], home: string) {
    for (const id of room.doors)
      homes.set(id, keyHome(home));
    if (room.boss)
      approaches.set(keyHome(home), room.dungeon);
  }
  for (const [a, b] of pairs) {
    assign(a, b.dungeon);
    assign(b, a.dungeon);
  }
  const locks = new Map<string, WorldArea['doorLock']>();
  const ids = new Map<string, Set<number>>();
  const partner = (door: Entrance) => {
    const target = layout?.entranceOverrides.get(door) as Entrance | undefined;
    return ENTRANCES[target ?? door].reverse;
  };
  for (const [name, area] of Object.entries(world.areas)) {
    if (!area.doorLock || !area.dungeon)
      continue;
    const door = doorNames.get(name)!;
    const home = homes.get(door) ?? keyHome(area.dungeon);
    const keys = homeKeys.get(home);
    if (!keys)
      continue;
    if ((keys.isMm ? settings.smallKeyShuffleMm : settings.smallKeyShuffleOot) === 'removed') {
      locks.set(name, undefined);
      continue;
    }
    const e = ENTRANCES[door];
    let id = e.id;
    const reverse = layout && partner(door);
    if (reverse && partner(reverse) === door) {
      const end = ENTRANCES[reverse];
      const other = world.areas[end.from];
      if (other?.dungeon && (homes.get(reverse) ?? keyHome(other.dungeon)) === home) {
        if (!other.doorLock && !isPlainDoor(end.id)) {
          locks.set(name, undefined);
          continue;
        }
        id = Math.min(id, end.id);
        if (!other.doorLock) {
          const room = Object.keys(other.exits).find(exit => exit !== end.to)!;
          locks.set(end.from, { id, room, key: keys.key, ring: keys.ring });
        }
      }
    }
    locks.set(name, { id, room: area.doorLock.room, key: keys.key, ring: keys.ring });
    const set = ids.get(home) ?? new Set<number>();
    set.add(id);
    ids.set(home, set);
  }
  const counts = new Map<Item, number>();
  for (const [home, keys] of homeKeys) {
    const count = ids.get(home)?.size ?? 0;
    const ring = (keys.isMm ? world.resolvedFlags.smallKeyRingMm : world.resolvedFlags.smallKeyRingOot).has(home);
    counts.set(keys.key, ring ? 0 : count);
    counts.set(keys.ring, ring && count ? 1 : 0);
    if (keys.boss)
      counts.set(keys.boss, world.dungeons[home] && needsBossKey(approaches.get(home) ?? home, home, settings) ? 1 : 0);
  }
  return { locks, counts, ids };
}

const doorNames = new Map((Object.keys(ENTRANCES) as Entrance[]).filter(id => ENTRANCES[id].type === 'door').map(id => [ENTRANCES[id].from, id]));
