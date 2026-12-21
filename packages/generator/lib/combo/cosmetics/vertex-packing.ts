import { bufReadU32BE, bufWriteU32BE } from '../util/buffer';
import { align16 } from '../util';

type Load = {
  listOffset: number;
  commandOffset: number;
  address: number;
  count: number;
  v0: number;
};

type Range = { start: number; end: number };
type Batch = {
  load: Load;
  indices: number[];
  vertices: string[];
  free: Set<string>;
  links: { next: Batch; common: string[] }[];
};

export function shareVertexBatches(source: Uint8Array, preserveBefore: number,
  lists: ReadonlyMap<number, number>, loads: Load[], ranges: Range[]) {
  if (loads.length < 2 || loads.length > 512) return source;
  const byCommand = new Map(loads.map(load => [load.commandOffset, load]));
  const pinned = new Set<Load>();
  const batches: Batch[] = [];
  const offsets = loads.map(load => {
    const start = load.address & 0xffffff;
    return { start, end: start + load.count * 16 };
  });
  const overlaps = (a: Range, b: Range) => a.start < b.end && b.start < a.end;
  for (const [i, range] of offsets.entries()) {
    if (range.start < preserveBefore || range.end > source.length ||
        offsets.some(other => other !== range && overlaps(range, other)) ||
        ranges.some(other => overlaps(range, other))) pinned.add(loads[i]);
  }

  const called = new Set<number>();
  for (const [start, size] of lists) {
    for (let i = start; i < start + size; i += 8) {
      if (source[i] === 0xde && source[i + 1] === 0)
        called.add(bufReadU32BE(source, i + 4) & 0xffffff);
    }
  }

  for (const start of called) {
    const size = lists.get(start);
    if (!size) continue;
    const tail = start + size - 8;
    if (source[tail] === 0xde) called.add(bufReadU32BE(source, tail + 4) & 0xffffff);
  }

  nextList: for (const [start, size] of lists) {
    const end = start + size;
    if (start < preserveBefore || called.has(start) || offsets.some(r => overlaps(r, { start, end })) ||
        ranges.some(r => (r.start !== start || r.end !== end) && overlaps(r, { start, end }))) continue;
    const local: Batch[] = [];
    const cache: (Batch | undefined)[] = [];
    let current: Batch | undefined;
    for (let i = start; i < end; i += 8) {
      const op = source[i];
      if (op === 1) {
        const load = byCommand.get(i);
        if (!load || load.listOffset !== start) continue nextList;
        const vertices: string[] = [];
        for (let j = 0; j < load.count; ++j) {
          const p = (load.address & 0xffffff) + j * 16;
          vertices.push(String.fromCharCode(...source.subarray(p, p + 16)));
        }
        current = { load, indices: [], vertices, free: new Set(vertices), links: [] };
        if (current.free.size !== load.count) pinned.add(load);
        local.push(current);
        for (let j = 0; j < load.count; ++j) cache[load.v0 + j] = current;
      } else if (op === 5 || op === 6) {
        for (const j of op === 5 ? [1, 2, 3] : [1, 2, 3, 5, 6, 7]) {
          const batch = cache[source[i + j] >>> 1];
          if (!batch || (source[i + j] & 1)) continue nextList;
          if (batch !== current) pinned.add(batch.load);
          else batch.indices.push(i + j);
        }
      } else if (op !== 0 && (op < 0xd7 || op === 0xdd || op === 0xde)) {
        continue nextList;
      }
    }
    for (const batch of local) if (!pinned.has(batch.load)) batches.push(batch);
  }

  const pairs: { a: Batch; b: Batch; count: number }[] = [];
  for (const [i, a] of batches.entries()) {
    for (let j = 0; j < i; ++j) {
      const b = batches[j];
      let count = 0;
      for (const v of a.vertices) if (b.free.has(v)) count++;
      if (count) pairs.push({ a, b, count });
    }
  }
  const opposite = new Map(batches.map(b => [b, b]));
  let saved = 0;
  for (const { a, b } of pairs.sort((x, y) => y.count - x.count)) {
    if (a.links.length === 2 || b.links.length === 2 || opposite.get(a) === b) continue;
    const common = a.vertices.filter(v => a.free.has(v) && b.free.has(v));
    if (!common.length) continue;
    const left = opposite.get(a)!, right = opposite.get(b)!;
    opposite.set(left, right);
    opposite.set(right, left);
    a.links.push({ next: b, common });
    b.links.push({ next: a, common });
    for (const v of common) {
      a.free.delete(v);
      b.free.delete(v);
    }
    saved += common.length;
  }
  if (!saved) return source;

  const total = batches.reduce((n, b) => n + (b.links.length ? b.load.count : 0), 0);
  let cursor = align16(source.length);
  const size = cursor + 16 * (total - saved);
  if (size > 0x1000000) return source;
  const out = new Uint8Array(size);
  out.set(source);
  const seen = new Set<Batch>();
  for (const first of batches) {
    if (first.links.length !== 1 || seen.has(first)) continue;
    let batch: Batch | undefined = first;
    let prefix: string[] = [];
    while (batch) {
      seen.add(batch);
      const link: Batch['links'][number] | undefined = batch.links.find(l => !seen.has(l.next));
      const { load, vertices, free, indices } = batch;
      const order: string[] = [...prefix, ...free, ...(link?.common ?? [])];
      const start = cursor - prefix.length * 16;
      for (let i = prefix.length; i < order.length; ++i) {
        const off = (load.address & 0xffffff) + vertices.indexOf(order[i]) * 16;
        out.set(source.subarray(off, off + 16), cursor);
        cursor += 16;
      }
      for (const i of indices) {
        const vertex = vertices[(source[i] >>> 1) - load.v0];
        out[i] = (load.v0 + order.indexOf(vertex)) * 2;
      }
      load.address = ((load.address & 0xff000000) | start) >>> 0;
      bufWriteU32BE(out, load.commandOffset + 4, load.address);
      prefix = link?.common ?? [];
      batch = link?.next;
    }
  }
  if (cursor !== size) throw new Error('Invalid shared vertex layout');
  return out;
}
