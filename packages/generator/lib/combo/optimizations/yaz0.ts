export function encodeYaz0(src: Uint8Array) {
  const size = src.length;
  const heads = new Int32Array(65536).fill(-1);
  const previous = new Int32Array(size).fill(-1);
  for (let i = 0; i + 2 < size; i++) {
    const hash = Math.imul((src[i] * 257 + src[i + 1]) * 257 + src[i + 2], 2654435761) >>> 16;
    previous[i] = heads[hash];
    heads[hash] = i;
  }

  const cost = new Uint32Array(size + 1);
  const back = new Uint16Array(size);
  const length = new Uint16Array(size);
  for (let i = size - 1; i >= 0; i--) {
    const stop = Math.min(size - i, 273);
    let best = 2;
    for (let j = previous[i]; j >= 0 && i - j <= 4096 && best < stop; j = previous[j]) {
      if (src[j + best] !== src[i + best] || src[j] !== src[i] || src[j + 1] !== src[i + 1]) continue;
      let n = 2;
      while (n < stop && src[i + n] === src[j + n]) n++;
      if (n > best) {
        best = n;
        back[i] = i - j - 1;
      }
    }
    let bits = 9 + cost[i + 1];
    let use = 1;
    for (let n = best; n >= 3; n--) {
      const trial = cost[i + n] + (n >= 18 ? 25 : 17);
      if (trial < bits) {
        bits = trial;
        use = n;
      }
    }
    cost[i] = bits;
    length[i] = use;
  }

  const out = new Uint8Array(16 + Math.ceil(cost[0] / 8));
  out.set([0x59, 0x61, 0x7a, 0x30, size >>> 24, size >>> 16, size >>> 8, size]);
  let end = 16;
  for (let i = 0; i < size;) {
    const control = end++;
    for (let bit = 128; bit && i < size; bit >>>= 1) {
      const n = length[i];
      const d = back[i];
      if (n === 1) {
        out[control] |= bit;
        out[end++] = src[i];
      } else {
        out[end++] = (n >= 18 ? 0 : (n - 2) << 4) | (d >>> 8);
        out[end++] = d;
        if (n >= 18) out[end++] = n - 18;
      }
      i += n;
    }
  }
  return out;
}
