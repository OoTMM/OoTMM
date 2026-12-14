import type { EquipmentSourceItem } from '@ootmm/generator';

export type Vertex = {
  x: number; y: number; z: number;
  u: number; v: number;
  r: number; g: number; b: number;
};

type Texture = {
  data: Uint8Array;
  paletteData: Uint8Array;
  address: number;
  palette: number;
  format: number;
  bits: number;
  width: number;
  height: number;
  wrapS: number;
  wrapT: number;
};

type Triangle = {
  a: Vertex; b: Vertex; c: Vertex;
  texture: Texture | null;
  color: number;
};

function previewRoots({ roles }: EquipmentSourceItem) {
  if (roles.main?.length)
    return roles.main;
  if (roles.hilt?.length || roles.blade?.length)
    return [...(roles.hilt ?? []), ...(roles.blade ?? [])];
  if (roles.body?.length || roles.face?.length)
    return [...(roles.body ?? []), ...(roles.face ?? [])];
  return Object.values(roles).find(group => group.length) ?? [];
}

export function equipmentMesh(item: EquipmentSourceItem, keep?: Uint8Array) {
  const data = item.sourceData;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const triangles: Triangle[] = [];
  let budget = 16384;

  for (const root of new Set(previewRoots(item))) {
    const vertices: Vertex[] = [];
    let color = 0xffffffff;
    let geometry = 0x20000;
    let enabled = true;
    let image = -1;
    let imageData = data;
    let textureData = data;
    let paletteData = data;
    let address = -1;
    let palette = -1;
    let tile = 0;
    let mode = 0;
    let width = 0;
    let height = 0;
    let texture: Texture | null = null;
    const reflective = () => (geometry & 0x40000) && (!texture || texture.format === 4);

    function updateTexture() {
      const bits = 4 << ((tile >>> 19) & 3);
      texture = !width || !height || address < 0 || address + width * height * bits / 8 > textureData.length ? null : {
        data: textureData, paletteData,
        address, palette, width, height, bits, format: (tile >>> 21) & 7,
        wrapS: (mode >>> 8) & 3, wrapT: (mode >>> 18) & 3,
      };
    }

    function triangle(word: number) {
      const a = vertices[(word >>> 17) & 127];
      const b = vertices[(word >>> 9) & 127];
      const c = vertices[(word >>> 1) & 127];
      if (a && b && c) {
        triangles.push({ a, b, c, texture: enabled && !reflective() ? texture : null, color });
      }
    }

    function scan(pointer: number, depth: number) {
      if (pointer >>> 24 !== 6 || depth > 32)
        return;
      for (let p = pointer & 0xffffff; p + 8 <= data.length && --budget >= 0; p += 8) {
        const w = view.getUint32(p);
        const arg = view.getUint32(p + 4);
        const offset = arg >>> 24 === 6 ? arg & 0xffffff : -1;
        switch (w >>> 24) {
        case 0xdf: return;
        case 0xde:
          scan(arg, depth + 1);
          if (w & 0x10000)
            return;
          break;
        case 0x01: {
          const n = (w >>> 12) & 255;
          const end = (w >>> 1) & 127;
          if (offset < 0 || offset + n * 16 > data.length || end < n || end > 32)
            return;
          for (let i = 0; i < n; ++i) {
            const pos = offset + i * 16;
            const nx = view.getInt8(pos + 12);
            const ny = view.getInt8(pos + 13);
            const nz = view.getInt8(pos + 14);
            const diffuse = Math.abs(nx * 0.3 + ny * 0.5 + nz * 0.8) / 127;
            const light = reflective() ? 0.75 + 1.35 * diffuse : 0.76 + 0.5 * diffuse;
            const lit = geometry & 0x20000;
            vertices[end - n + i] = {
              x: view.getInt16(pos), y: view.getInt16(pos + 2), z: view.getInt16(pos + 4),
              u: view.getInt16(pos + 8) / 32, v: view.getInt16(pos + 10) / 32,
              r: lit ? light : data[pos + 12] / 255,
              g: lit ? light : data[pos + 13] / 255,
              b: lit ? light : data[pos + 14] / 255,
            };
          }
          break;
        }
        case 0x05: triangle(w); break;
        case 0x06:
        case 0x07: triangle(w); triangle(arg); break;
        case 0xd9: geometry = (geometry & w) | arg; break;
        case 0xd7: enabled = !!(w & 0xfe); break;
        case 0xfa: color = arg; break;
        case 0xfd:
          imageData = arg >>> 24 === 4 && keep ? keep : data;
          image = arg >>> 24 === 4 && keep ? arg & 0xffffff : offset;
          break;
        case 0xf0:
          paletteData = imageData;
          palette = image;
          updateTexture();
          break;
        case 0xf3:
        case 0xf4:
          textureData = imageData;
          address = image;
          updateTexture();
          break;
        case 0xf5:
          if ((arg >>> 24 & 7) === 0) {
            tile = w;
            mode = arg;
            updateTexture();
          }
          break;
        case 0xf2:
          if ((arg >>> 24 & 7) === 0) {
            width = ((arg >>> 14) & 1023) + 1;
            height = ((arg >>> 2) & 1023) + 1;
            updateTexture();
          }
          break;
        }
      }
    }
    scan(root, 0);
  }
  return triangles;
}

function wrap(value: number, size: number, mode: number) {
  const pixel = Math.floor(value);
  if (mode & 2)
    return Math.min(size - 1, Math.max(0, pixel));
  const repeat = Math.floor(pixel / size);
  const local = pixel - repeat * size;
  return (mode & 1) && (repeat & 1) ? size - 1 - local : local;
}

export function sampleTexture(tex: Texture, u: number, v: number) {
  let data = tex.data;
  const x = wrap(u, tex.width, tex.wrapS);
  const y = wrap(v, tex.height, tex.wrapT);
  const index = y * tex.width + x;
  let p = tex.address + ((index * tex.bits) >>> 3);
  const value = tex.bits === 4 ? (data[p] >>> (index % 2 ? 0 : 4)) & 15 : data[p];
  if (tex.format === 2) {
    data = tex.paletteData;
    p = tex.palette + value * 2;
    if (tex.palette < 0 || p + 2 > data.length)
      return 0xffffff;
  } else if (tex.format === 3) {
    if (tex.bits === 4)
      return value & 1 ? (value >>> 1) * 36 * 0x10101 : -1;
    if (tex.bits === 8)
      return value & 15 ? (value >>> 4) * 17 * 0x10101 : -1;
    return data[p + 1] ? value * 0x10101 : -1;
  } else if (tex.format === 4) {
    return value * (tex.bits === 4 ? 17 : 1) * 0x10101;
  } else if (tex.format === 0 && tex.bits === 32) {
    return data[p + 3] ? (value << 16) | (data[p + 1] << 8) | data[p + 2] : -1;
  } else if (tex.format !== 0 || tex.bits !== 16) {
    return 0xffffff;
  }
  const rgba = (data[p] << 8) | data[p + 1];
  if (!(rgba & 1))
    return -1;
  const rgb = ((rgba & 0xf800) << 8) | ((rgba & 0x7c0) << 5) | ((rgba & 0x3e) << 2);
  return rgb | ((rgb >>> 5) & 0x070707);
}
