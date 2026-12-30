import { MM_MASK_CACHE, MM_MASK_CACHE_SIZE, MM_OVERLAY_LOADER_SIZE, MM_RUNTIME } from '../config';
import { bufReadU32BE as read, bufWriteU32BE as write } from '../util/buffer';

export function prepareMmMaskCache(routine: Uint8Array, staticEnd: number, loader: number) {
  const legacy = 0x8077e440;
  const hi = (address: number) => 0x3c0d0000 + ((address + 0x8000) >>> 16);
  const lo = (address: number) => 0x258c0000 + (address & 0xffff);
  const resident = loader === MM_RUNTIME.loader;
  if (read(routine, 0x4c) !== 0x018d6021 ||
      !(resident ? [MM_RUNTIME.mask] : [legacy, MM_MASK_CACHE]).some(addr =>
        read(routine, 0x48) === hi(addr) && read(routine, 0x50) === lo(addr)))
    throw new Error('Unknown MM damage-mask cache address');
  if (resident) return true;

  const base = loader + MM_OVERLAY_LOADER_SIZE <= legacy ? legacy : MM_MASK_CACHE;
  if (base < staticEnd || (base < loader + MM_OVERLAY_LOADER_SIZE && base + MM_MASK_CACHE_SIZE > loader))
    return false;
  write(routine, 0x48, hi(base));
  write(routine, 0x50, lo(base));
  return true;
}
