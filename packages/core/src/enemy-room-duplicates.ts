type RoomPlacement = { room: number; setup: number };

export function groupEnemyRoomDuplicates<T>(
  entries: readonly T[],
  key: (entry: T) => string | undefined,
  locations: (entry: T) => readonly RoomPlacement[],
  overlaps: (first: RoomPlacement, second: RoomPlacement) => boolean = () => true,
): T[][] {
  const buckets = new Map<string | symbol, T[]>();
  for (const entry of entries) {
    const identity = key(entry) ?? Symbol();
    const bucket = buckets.get(identity) ?? [];
    bucket.push(entry);
    buckets.set(identity, bucket);
  }
  return [...buckets.values()].flatMap(bucket => {
    const maps = bucket.map(locations);
    const owners = new Map<string, number>();
    for (const [i, rows] of maps.entries()) for (const row of rows) {
      const where = `${row.room}/${row.setup}`;
      const previous = owners.get(where);
      if (previous !== undefined && previous !== i)
        return bucket.map(entry => [entry]);
      owners.set(where, i);
    }
    const groups: T[][] = [];
    const used = new Set<number>();
    for (let i = 0; i < bucket.length; ++i) {
      if (used.has(i)) continue;
      const members = [i];
      used.add(i);
      for (const a of members) for (let b = 0; b < bucket.length; ++b) {
        if (used.has(b) || !maps[a].some(first => maps[b].some(second =>
          first.room !== second.room && overlaps(first, second)))) continue;
        used.add(b);
        members.push(b);
      }
      groups.push(members.sort((a, b) => a - b).map(index => bucket[index]));
    }
    return groups;
  });
}
