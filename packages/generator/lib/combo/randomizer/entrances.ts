import { DUNGEONS_BY_KEY, passageHomes, type LogicResult, type LogicResultWorld } from '@ootmm/logic';

import { GI } from '../data';
import { CHECKS_BY_LOCATION, ENTRANCES, REGIONS, SCENES } from '@ootmm/data';
import { padBuffer16, toU32Buffer } from '../util';

function entranceId(name: string) {
  const entr = ENTRANCES[name as keyof typeof ENTRANCES];
  if (entr === undefined) {
    throw new Error(`Unknown entrance ${name}`);
  }
  let data = entr.id;
  if (entr.game === 'mm') {
    data = (data | 0x80000000) >>> 0;
  }
  return data;
}

type RandomizerPatcherEntrancesContext = {
  worldId: number;
  logic: LogicResult;
};

export class RandomizerPatcherEntrances {
  private world: LogicResultWorld;

  constructor(ctx: RandomizerPatcherEntrancesContext) {
    this.world = ctx.logic.worlds[ctx.worldId];
  }

  public static run(ctx: RandomizerPatcherEntrancesContext) {
    return (new RandomizerPatcherEntrances(ctx)).execute();
  }

  private execute(): Uint8Array {
    const data: number[][] = [];
    for (const [src, dst] of this.world.entranceOverrides) {
      const srcId = entranceId(src);
      const dstId = entranceId(dst);
      data.push([srcId, dstId]);
      const from = ENTRANCES[src as keyof typeof ENTRANCES];
      if (srcId !== dstId && from.type !== 'door' && from.reverse)
        data.push([(0x50000000 | srcId) >>> 0, entranceId(from.reverse)]);
    }
    for (const [name, target] of this.world.bossPads ?? [])
      data.push([(entranceId(name) | 0x10000000) >>> 0, entranceId(target)]);
    const homes = new Map<number, { game: string; dungeon: number }>();
    for (const [name, home] of this.world.doorHomes ?? []) {
      const dungeon = DUNGEONS_BY_KEY.get(home);
      if (!dungeon) throw new Error('Unknown room home: ' + home);
      data.push([(entranceId(name) | 0x20000000) >>> 0, dungeon.id]);
      const door = ENTRANCES[name as keyof typeof ENTRANCES];
      if (door.type === 'door')
        homes.set(door.id, { game: door.game, dungeon: dungeon.id });
      if (door.type === 'door' && door.locked && !this.world.doorLocks?.has(door.from))
        data.push([(entranceId(name) | 0x40000000) >>> 0, 0xffff]);
    }
    for (const [id, home] of passageHomes(homes))
      data.push([(id | 0x20000000 | (home.game === 'mm' ? 0x80000000 : 0)) >>> 0, home.dungeon]);
    const locks = this.world.doorLocks;
    if (locks) {
      const slots = new Map<number, number>();
      const totals = new Map<number, Set<number>>();
      const doors = Object.entries(ENTRANCES).filter(([name, e]) => this.world.doorHomes?.has(name) && e.type === 'door' && locks.has(e.from));
      for (const [, e] of doors) {
        const { id } = locks.get(e.from)!;
        if (!slots.has(id))
          slots.set(id, slots.size);
      }
      if (slots.size > 128)
        throw new Error('Too many mixed dungeon locks');
      for (const [name, e] of doors) {
        const lock = locks.get(e.from)!;
        const slot = slots.get(lock.id);
        if (slot === undefined) continue;
        const param = GI[lock.key].addParam;
        const mm = lock.key.startsWith('MM_');
        const index = mm ? Number(param) : SCENES[param.replace(/^SCE_/, '') as keyof typeof SCENES];
        if (!Number.isInteger(index) || index < 0 || index >= (mm ? 10 : 14))
          throw new Error('Invalid home key: ' + lock.key);
        const pool = (mm ? 0x80 : 0) | index;
        const ids = totals.get(pool) ?? new Set<number>();
        ids.add(slot);
        totals.set(pool, ids);
        data.push([(entranceId(name) | 0x40000000) >>> 0, (slot << 8) | pool]);
      }
      for (const [pool, ids] of totals) {
        if (ids.size > 31)
          throw new Error('Too many locks in dungeon ' + pool);
        data.push([0x30000000 | pool, ids.size]);
      }
    }
    for (const [name, region] of this.world.checks.entranceRegions)
      data.push([(0x60000000 | entranceId(name)) >>> 0, region]);

    const scenes = new Map<string, number>();
    for (const id of this.world.locations) {
      const scene = CHECKS_BY_LOCATION[id].scene;
      const region = REGIONS[this.world.regions[id] as keyof typeof REGIONS];
      if (region && region < 0xfe)
        scenes.set(scene, scenes.has(scene) && scenes.get(scene) !== region ? 0 : region);
    }
    for (const [scene, id] of Object.entries(SCENES)) {
      const region = REGIONS[scene as keyof typeof REGIONS] || scenes.get(scene);
      if (region)
        data.push([((scene.startsWith('MM_') ? 0xe1000000 : 0x61000000) | id) >>> 0, region]);
    }
    /* Sort ascending */
    data.sort((a, b) => a[0] - b[0]);
    data.push([0xffffffff, 0xffffffff]);
    return padBuffer16(toU32Buffer(data.flat()));
  }
}
