import { bufReadU32BE } from '../util/buffer';

/* G_SETTIMG supplies the source address for all three loads. G_SETTILE and
 * the optional RDP sync commands can precede either a texture or a TLUT. */
export function modelImageLoad(data: Uint8Array, command: number, end: number) {
  const image = bufReadU32BE(data, command);
  const bits = 4 << ((image >>> 19) & 3);
  const stride = (image & 0xfff) + 1;
  let renderBits = bits;
  let extent = 0;
  let tileSize = 0;
  for (let p = command + 8; p + 8 <= end; p += 8) {
    const op = data[p];
    if (op === 0xfd || op === 0xdf || op === 0xde) break;
    const arg = bufReadU32BE(data, p + 4);
    if (op === 0xf0) {
      const entries = ((arg >>> 14) & 0x3ff) + 1;
      return { palette: true, byteLength: entries * 2 };
    }
    if (op === 0xf3) {
      const texels = ((arg >>> 12) & 0xfff) + 1;
      extent = Math.max(extent, Math.ceil(texels * bits / 8));
    } else if (op === 0xf4) {
      /* Keep the source row stride when loading a rectangle from an atlas. */
      const lastTexel = ((arg >>> 2) & 0x3ff) * stride + ((arg >>> 14) & 0x3ff);
      extent = Math.max(extent, Math.ceil((lastTexel + 1) * bits / 8));
    } else if (op === 0xf5) {
      renderBits = 4 << ((bufReadU32BE(data, p) >>> 19) & 3);
    } else if (op === 0xf2) {
      const width = ((arg >>> 14) & 0x3ff) + 1;
      const height = ((arg >>> 2) & 0x3ff) + 1;
      tileSize = Math.ceil(width * height * renderBits / 8);
    }
  }
  if (extent || tileSize) return { palette: false, byteLength: Math.max(8, extent || tileSize) };
  throw new Error(`Unable to determine model image load at 0x${command.toString(16)}`);
}
