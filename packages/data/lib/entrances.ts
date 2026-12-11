import { default as DATA_ENTRANCES } from '../dist/lib/data-entrances.json';

/* TODO: Refactor this file */
export type EntranceData = {
  game: 'oot' | 'mm';
  id: number;
  reverse?: Entrance;
  locked?: boolean | 'always' | 'anywhere' | 'never';
  type: 'none' | 'door' | 'boss' | 'dungeon' | 'dungeon-exit' | 'region' | 'region-extra' | 'overworld' | 'one-way-statue' | 'wallmaster' | 'spawn';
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
