import { ObjectEditor } from './object-editor';

export function buildGoronImpact(keep: Uint8Array) {
  const source = new DataView(keep.buffer, keep.byteOffset, keep.byteLength);
  const editor = new ObjectEditor(6);
  editor.loadSegment(4, keep);
  for (const list of [0x0406ab30, 0x0406c1e8, 0x0406c098, 0x0406bfe0])
    editor.submitListAddr(list);
  const mesh = editor.build();
  const materialStart = 0x6b620;
  const materialEnd = 0x6b750;
  const material = (mesh.data.length + 15) & ~15;
  const scales = material + materialEnd - materialStart;
  const data = new Uint8Array((scales + 23 * 9 * 2 + 15) & ~15);
  data.set(mesh.data);
  data.set(keep.subarray(materialStart, materialEnd), material);
  const out = new DataView(data.buffer);
  const offsets = [...mesh.offsets];
  const relocate = (address: number) => {
    const ptr = source.getUint32(address);
    if (!ptr) return 0;
    const target = ptr - 0x04000000;
    if (target < materialStart || target >= materialEnd)
      throw new Error('Invalid MM Goron crater material pointer');
    out.setUint32(material + address - materialStart, 0x06000000 + material + target - materialStart);
    return target;
  };
  for (const header of [0x6b6a0, 0x6b730]) {
    offsets.push(0x06000000 + material + header - materialStart);
    for (let i = 0; i < 3; ++i) {
      const params = relocate(header + 8 * i + 4);
      if (i < 2) for (const field of [4, 8, 12]) relocate(params + field);
    }
  }
  let keys = source.getUint32(0x6bb10) & 0xffffff;
  const counts = source.getUint32(0x6bb14) & 0xffffff;
  for (let channel = 0; channel < 9; ++channel) {
    const count = source.getUint16(counts + 2 * channel);
    let left = keys;
    const last = keys + 6 * (count - 1);
    for (let i = 0; i < 23; ++i) {
      const time = Math.min(41, 9 + 1.5 * i);
      while (left < last && source.getInt16(left + 6) <= time) left += 6;
      let value = source.getInt16(left + 2);
      if (left < last && time > source.getInt16(left)) {
        const duration = source.getInt16(left + 6) - source.getInt16(left);
        const t = (time - source.getInt16(left)) / duration;
        const blend = t * t * (3 - 2 * t);
        value += (source.getInt16(left + 8) - value) * blend
          + duration / 30 * (source.getInt16(left + 4) * t * (1 - t) ** 2
          + source.getInt16(left + 10) * t * t * (t - 1));
      }
      out.setInt16(scales + 2 * (i * 9 + channel), Math.round(value));
    }
    keys = last + 6;
  }
  offsets.push(0x06000000 + scales);
  return { data, offsets };
}
