import type { EquipmentSourceItem } from '@ootmm/generator';
import { equipmentMesh, sampleTexture, type Vertex } from './equipment-mesh';

// Local axes depend on which hand, limb or head the object attaches to.
function camera(item: EquipmentSourceItem, turn: number) {
  const mask = item.semantic.startsWith('mask-');
  const shield = item.family === 'shield';
  const slingshot = item.semantic === 'slingshot';
  const roll = item.family === 'sword' || ['hammer', 'bow'].includes(item.semantic) ? Math.PI / 4 :
    slingshot || item.semantic.startsWith('boots-') ? Math.PI / 2 : 0;
  const yaw = turn + 0.18;
  const cos = Math.cos(yaw);
  const sin = Math.sin(yaw);
  const rollCos = Math.cos(roll);
  const rollSin = Math.sin(roll);
  return (vertex: Vertex) => {
    const { x, y, z } = vertex;
    const [right, up, front] = mask ? [z, -y, x] : shield ? [y, x, -z] :
      slingshot ? [x, z, -y] : [x, y, z];
    const horizontal = right * cos + front * sin;
    const depth = front * cos - right * sin;
    const vertical = up - depth * 0.14;
    return {
      ...vertex,
      x: horizontal * rollCos - vertical * rollSin,
      y: -horizontal * rollSin - vertical * rollCos,
      z: depth + up * 0.14,
    };
  };
}

// Small orthographic software render, shared by the thumbnail and detail view.
// A depth buffer keeps intersecting parts visible without a WebGL context per row.
export function renderEquipment(item: EquipmentSourceItem, size: number, turn = 0) {
  const triangles = equipmentMesh(item);
  if (!triangles.length)
    return null;

  const project = camera(item, turn);
  const points = new Map<Vertex, Vertex>();
  let left = Infinity, top = Infinity, right = -Infinity, bottom = -Infinity;
  for (const { a, b, c } of triangles) {
    for (const vertex of [a, b, c]) {
      if (points.has(vertex))
        continue;
      const point = project(vertex);
      points.set(vertex, point);
      left = Math.min(left, point.x);
      top = Math.min(top, point.y);
      right = Math.max(right, point.x);
      bottom = Math.max(bottom, point.y);
    }
  }
  const extent = Math.max(right - left, bottom - top);
  if (!extent)
    return null;
  const scale = (size * 0.88) / extent;
  for (const point of points.values()) {
    point.x = (point.x - (left + right) / 2) * scale + size / 2;
    point.y = (point.y - (top + bottom) / 2) * scale + size / 2;
  }

  const pixels = new Uint8ClampedArray(size * size * 4);
  const depth = new Float32Array(size * size).fill(-Infinity);
  let visible = false;
  // Bound overdraw from unusually large or repeated display lists.
  let budget = size * size * 64;
  for (const triangle of triangles) {
    const a = points.get(triangle.a)!;
    const b = points.get(triangle.b)!;
    const c = points.get(triangle.c)!;
    const { texture, color } = triangle;
    const area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (Math.abs(area) < 0.001)
      continue;
    const x0 = Math.ceil(Math.min(a.x, b.x, c.x));
    const x1 = Math.floor(Math.max(a.x, b.x, c.x));
    const y0 = Math.ceil(Math.min(a.y, b.y, c.y));
    const y1 = Math.floor(Math.max(a.y, b.y, c.y));
    budget -= (x1 - x0 + 1) * (y1 - y0 + 1);
    if (budget < 0)
      return null;

    for (let y = y0; y <= y1; ++y) {
      for (let x = x0; x <= x1; ++x) {
        const wa = ((b.x - x) * (c.y - y) - (b.y - y) * (c.x - x)) / area;
        const wb = ((c.x - x) * (a.y - y) - (c.y - y) * (a.x - x)) / area;
        const wc = 1 - wa - wb;
        if (wa < 0 || wb < 0 || wc < 0)
          continue;
        const index = y * size + x;
        // Match the buffer precision so coplanar decals consistently win.
        const z = Math.fround(wa * a.z + wb * b.z + wc * c.z);
        if (z < depth[index])
          continue;
        const rgb = texture ? sampleTexture(item.sourceData, texture,
          wa * a.u + wb * b.u + wc * c.u, wa * a.v + wb * b.v + wc * c.v) : 0xffffff;
        if (rgb < 0)
          continue;
        depth[index] = z;
        visible = true;
        const p = index * 4;
        pixels[p] = (rgb >>> 16) * (color >>> 24) / 255 * (wa * a.r + wb * b.r + wc * c.r);
        pixels[p + 1] = (rgb >>> 8 & 255) * (color >>> 16 & 255) / 255 * (wa * a.g + wb * b.g + wc * c.g);
        pixels[p + 2] = (rgb & 255) * (color >>> 8 & 255) / 255 * (wa * a.b + wb * b.b + wc * c.b);
        pixels[p + 3] = 255;
      }
    }
  }
  return visible ? pixels : null;
}
