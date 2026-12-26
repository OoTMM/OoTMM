import { default as DATA_ENTRANCES } from '../dist/lib/data-entrances.json';
import WORLD from '../dist/lib/data-world.json';
import { gameId } from './game';

/* TODO: Refactor this file */
export type EntranceData = {
  game: 'oot' | 'mm';
  id: number;
  reverse?: Entrance;
  passage?: 'vertical' | 'horizontal' | 'stairs';
  locked?: boolean | 'always' | 'anywhere' | 'never';
  type: 'none' | 'door' | 'boss' | 'dungeon' | 'dungeon-exit' | 'region' | 'region-extra' | 'overworld' | 'one-way-statue' | 'wallmaster' | 'spawn' | 'grotto' | 'grotto-exit';
  from: string;
  to: string;
  flags: string[];
  debug?: any;
  fromMap: string;
  toMap: string;
  fromSubmap: string;
  toSubmap: string;
};

export type Entrance = keyof typeof DATA_ENTRANCES;

export const ENTRANCES = Object.fromEntries(Object.entries(DATA_ENTRANCES).map(([k, e]) => {
  const data = Object.assign({}, e) as any;
  if (data.flags === undefined) {
    data.flags = [];
  }
  if (data.areas) {
    data.from = data.areas[0];
    data.to = data.areas[1];
    delete data.areas;
  } else {
    data.from = 'NONE';
    data.to = 'NONE';
  }
  if (data.maps) {
    data.fromMap = data.maps[0];
    data.toMap = data.maps[1];
    delete data.maps;
  } else {
    data.fromMap = 'NONE';
    data.toMap = 'NONE';
  }

  if (data.submaps) {
    data.fromSubmap = data.submaps[0];
    data.toSubmap = data.submaps[1];
    delete data.submaps;
  } else {
    data.fromSubmap = 'NONE';
    data.toSubmap = 'NONE';
  }
  return [k, data];
})) as Record<Entrance, EntranceData>;

export function entranceRustyKeys() {
  const sides = new Map<string, string>();
  type Room = Record<string, unknown> & { exits?: Record<string, string>; transitions?: Record<string, string> };
  for (const [layout, sets] of Object.entries(WORLD)) {
    const game = layout === 'oot' || layout === 'mq' ? 'oot' : 'mm';
    for (const rooms of Object.values(sets)) {
      for (const [room, { transitions, exits }] of Object.entries<Room>(rooms)) {
        for (const [target, rule] of Object.entries({ ...exits, ...transitions })) {
          const key = /\brusty_key\(\s*(RUSTY_KEY_\w+)\s*\)/.exec(rule)?.[1];
          if (!key) continue;
          const to = gameId(game, target, ' ');
          const side = transitions?.[target] === undefined ? gameId(game, room, ' ') + ' -> ' + to : to;
          sides.set(side, gameId(game, key, '_'));
        }
      }
    }
  }
  const keys = new Map<string, string>();
  for (const [id, e] of Object.entries(ENTRANCES)) {
    const key = sides.get(e.type === 'door' ? e.from : e.from + ' -> ' + e.to);
    if (key) keys.set(id, key);
  }
  return keys;
}

/* Safety */
const ids = new Map<string, Entrance>();
for (const name of Object.keys(ENTRANCES) as Entrance[]) {
  const e = ENTRANCES[name];
  const key = e.game + '/' + e.id;
  const previous = ids.get(key);
  if (previous)
    throw new Error('Duplicate entrance id: ' + previous + ' and ' + name + ' (' + e.id.toString(16) + ')');
  ids.set(key, name);
  const reverse = e.reverse && ENTRANCES[e.reverse];
  if (e.reverse && (!reverse || reverse.reverse !== name))
    throw new Error('Invalid reverse entrance for ' + name);
  if (e.type === 'door' && (!reverse || reverse.game !== e.game || reverse.type !== 'door' ||
      reverse.id !== (e.id ^ 1) || reverse.locked !== e.locked || reverse.from !== e.to || reverse.to !== e.from))
    throw new Error('Inconsistent door pair for ' + name);
}
