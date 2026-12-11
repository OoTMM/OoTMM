import type { Cosmetics } from '@ootmm/generator';

export type ModelSlot = Extract<keyof Cosmetics, `model${string}`>;
export const equipmentModelSlots = new WeakMap<File, readonly ModelSlot[]>();

export function isModelSlot(key: keyof Cosmetics): key is ModelSlot {
  return key.startsWith('model');
}

export function setModelEquipment(files: Cosmetics['equipmentOot'], slot: ModelSlot, selected: File | null) {
  let changed = false;
  const next = files.filter(file => {
    if (!(file instanceof File))
      return true;
    const slots = equipmentModelSlots.get(file);
    if (!slots)
      return true;
    const wanted = file === selected;
    if (slots.includes(slot) === wanted)
      return true;
    changed = true;
    const owners = wanted ? [...slots, slot] : slots.filter(key => key !== slot);
    if (owners.length)
      equipmentModelSlots.set(file, owners);
    else
      equipmentModelSlots.delete(file);
    return owners.length > 0;
  });
  if (selected && !next.includes(selected)) {
    equipmentModelSlots.set(selected, [slot]);
    next.push(selected);
    return next;
  }
  return changed ? next : files;
}
