export type EquipmentGame = 'oot' | 'mm';
export type EquipmentFamily = 'sword' | 'shield' | 'equipment';

export type EquipmentTargetInfo = {
  id: string;
  game: EquipmentGame;
  label: string;
  family: EquipmentFamily;
  semantic: string;
};

export const EQUIPMENT_TARGETS: EquipmentTargetInfo[] = [
  { id: 'oot:sword:kokiri', game: 'oot', label: 'Kokiri Sword', family: 'sword', semantic: 'kokiri-sword' },
  { id: 'oot:sword:master', game: 'oot', label: 'Master Sword', family: 'sword', semantic: 'master-sword' },
  { id: 'oot:sword:biggoron', game: 'oot', label: 'Biggoron Sword / Giant\'s Knife', family: 'sword', semantic: 'biggoron-sword' },
  { id: 'oot:sword:biggoron-broken', game: 'oot', label: 'Broken Giant\'s Knife', family: 'sword', semantic: 'biggoron-broken' },
  { id: 'oot:shield:deku', game: 'oot', label: 'Deku Shield', family: 'shield', semantic: 'deku-shield' },
  { id: 'oot:shield:hylian', game: 'oot', label: 'Hylian Shield', family: 'shield', semantic: 'hylian-shield' },
  { id: 'oot:shield:mirror', game: 'oot', label: 'Mirror Shield', family: 'shield', semantic: 'mirror-shield' },
  { id: 'oot:hammer', game: 'oot', label: 'Megaton Hammer', family: 'equipment', semantic: 'hammer' },
  { id: 'oot:bow', game: 'oot', label: 'Fairy Bow', family: 'equipment', semantic: 'bow' },
  { id: 'oot:hookshot', game: 'oot', label: 'Hookshot / Longshot', family: 'equipment', semantic: 'hookshot' },
  { id: 'oot:slingshot', game: 'oot', label: 'Fairy Slingshot', family: 'equipment', semantic: 'slingshot' },
  { id: 'oot:boomerang', game: 'oot', label: 'Boomerang', family: 'equipment', semantic: 'boomerang' },
  { id: 'oot:ocarina-fairy', game: 'oot', label: 'Fairy Ocarina', family: 'equipment', semantic: 'ocarina-fairy' },
  { id: 'oot:ocarina-time', game: 'oot', label: 'Ocarina of Time', family: 'equipment', semantic: 'ocarina-time' },
  { id: 'oot:deku-stick', game: 'oot', label: 'Deku Stick', family: 'equipment', semantic: 'deku-stick' },
  { id: 'oot:boots-iron', game: 'oot', label: 'Iron Boots', family: 'equipment', semantic: 'boots-iron' },
  { id: 'oot:boots-hover', game: 'oot', label: 'Hover Boots', family: 'equipment', semantic: 'boots-hover' },
  { id: 'oot:gauntlets', game: 'oot', label: 'Silver / Golden Gauntlets', family: 'equipment', semantic: 'gauntlets' },
  { id: 'oot:mask-bunny', game: 'oot', label: 'Bunny Hood', family: 'equipment', semantic: 'mask-bunny' },
  { id: 'oot:mask-skull', game: 'oot', label: 'Skull Mask', family: 'equipment', semantic: 'mask-skull' },
  { id: 'oot:mask-spooky', game: 'oot', label: 'Spooky Mask', family: 'equipment', semantic: 'mask-spooky' },
  { id: 'oot:mask-gerudo', game: 'oot', label: 'Gerudo Mask', family: 'equipment', semantic: 'mask-gerudo' },
  { id: 'oot:mask-goron', game: 'oot', label: 'Goron Mask', family: 'equipment', semantic: 'mask-goron' },
  { id: 'oot:mask-keaton', game: 'oot', label: 'Keaton Mask', family: 'equipment', semantic: 'mask-keaton' },
  { id: 'oot:mask-truth', game: 'oot', label: 'Mask of Truth', family: 'equipment', semantic: 'mask-truth' },
  { id: 'oot:mask-zora', game: 'oot', label: 'Zora Mask', family: 'equipment', semantic: 'mask-zora' },

  { id: 'mm:sword:kokiri', game: 'mm', label: 'Kokiri Sword', family: 'sword', semantic: 'kokiri-sword' },
  { id: 'mm:sword:razor', game: 'mm', label: 'Razor Sword', family: 'sword', semantic: 'razor-sword' },
  { id: 'mm:sword:gilded', game: 'mm', label: 'Gilded Sword', family: 'sword', semantic: 'gilded-sword' },
  { id: 'mm:sword:great-fairy', game: 'mm', label: 'Great Fairy Sword', family: 'sword', semantic: 'great-fairy-sword' },
  { id: 'mm:shield:hero', game: 'mm', label: 'Hero\'s Shield', family: 'shield', semantic: 'hero-shield' },
  { id: 'mm:shield:mirror', game: 'mm', label: 'Mirror Shield', family: 'shield', semantic: 'mirror-shield' },
  { id: 'mm:bow', game: 'mm', label: 'Hero\'s Bow', family: 'equipment', semantic: 'bow' },
  { id: 'mm:hookshot', game: 'mm', label: 'Hookshot', family: 'equipment', semantic: 'hookshot' },
  { id: 'mm:ocarina-time', game: 'mm', label: 'Ocarina of Time', family: 'equipment', semantic: 'ocarina-time' },
  { id: 'oot:sword:razor', game: 'oot', label: 'Razor Sword', family: 'sword', semantic: 'razor-sword' },
  { id: 'oot:sword:gilded', game: 'oot', label: 'Gilded Sword', family: 'sword', semantic: 'gilded-sword' },
  { id: 'oot:sword:great-fairy', game: 'oot', label: 'Great Fairy Sword', family: 'sword', semantic: 'great-fairy-sword' },
  { id: 'oot:shield:hero', game: 'oot', label: 'Hero\'s Shield', family: 'shield', semantic: 'hero-shield' },
  { id: 'mm:sword:master', game: 'mm', label: 'Master Sword', family: 'sword', semantic: 'master-sword' },
  { id: 'mm:sword:biggoron', game: 'mm', label: 'Biggoron Sword / Giant\'s Knife', family: 'sword', semantic: 'biggoron-sword' },
  { id: 'mm:sword:biggoron-broken', game: 'mm', label: 'Broken Giant\'s Knife', family: 'sword', semantic: 'biggoron-broken' },
  { id: 'mm:shield:deku', game: 'mm', label: 'Deku Shield', family: 'shield', semantic: 'deku-shield' },
  { id: 'mm:shield:hylian', game: 'mm', label: 'Hylian Shield', family: 'shield', semantic: 'hylian-shield' },
  { id: 'mm:hammer', game: 'mm', label: 'Megaton Hammer', family: 'equipment', semantic: 'hammer' },
  { id: 'mm:slingshot', game: 'mm', label: 'Fairy Slingshot', family: 'equipment', semantic: 'slingshot' },
  { id: 'mm:boomerang', game: 'mm', label: 'Boomerang', family: 'equipment', semantic: 'boomerang' },
  { id: 'mm:ocarina-fairy', game: 'mm', label: 'Fairy Ocarina', family: 'equipment', semantic: 'ocarina-fairy' },
  { id: 'mm:deku-stick', game: 'mm', label: 'Deku Stick', family: 'equipment', semantic: 'deku-stick' },
  { id: 'mm:boots-iron', game: 'mm', label: 'Iron Boots', family: 'equipment', semantic: 'boots-iron' },
  { id: 'mm:boots-hover', game: 'mm', label: 'Hover Boots', family: 'equipment', semantic: 'boots-hover' },
  { id: 'mm:gauntlets', game: 'mm', label: 'Silver / Golden Gauntlets', family: 'equipment', semantic: 'gauntlets' },
  { id: 'mm:mask-skull', game: 'mm', label: 'Skull Mask', family: 'equipment', semantic: 'mask-skull' },
  { id: 'mm:mask-spooky', game: 'mm', label: 'Spooky Mask', family: 'equipment', semantic: 'mask-spooky' },
  { id: 'mm:mask-gerudo', game: 'mm', label: 'Gerudo Mask', family: 'equipment', semantic: 'mask-gerudo' },
];

export type EquipmentRule = { sourceId: string; targetId: string | null };
type EquipmentItem = Pick<EquipmentTargetInfo, 'family' | 'semantic'>;

export function normalizeEquipmentName(value: string) {
  return value.trim().toLowerCase().replace(/[_-]+/g, ' ').replace(/\s+/g, ' ');
}

export function equipmentTargetOptions(item: EquipmentItem, game: EquipmentGame) {
  return EQUIPMENT_TARGETS.filter(target => target.game === game && target.family === item.family &&
    (item.family !== 'equipment' || target.semantic === item.semantic));
}

export function defaultEquipmentTarget(item: EquipmentItem, game: EquipmentGame) {
  const options = equipmentTargetOptions(item, game);
  return options.find(target => target.semantic === item.semantic)?.id ?? null;
}

export function equipmentTargetOwners(items: readonly (EquipmentItem & { sourceId: string })[], game: EquipmentGame,
  rules?: readonly EquipmentRule[]) {
  const selections = new Map<string, (string | null)[]>();
  for (const { sourceId, targetId } of rules ?? []) {
    const list = selections.get(sourceId);
    if (list)
      list.push(targetId);
    else
      selections.set(sourceId, [targetId]);
  }
  const owners = new Map<string, string>();
  for (const item of items) {
    const targets = selections.get(item.sourceId) ?? (rules === undefined ? [defaultEquipmentTarget(item, game)] : []);
    for (const target of targets) {
      if (target !== null)
        owners.set(target, item.sourceId);
    }
  }
  return owners;
}

export function equipmentUpdateTargetSelection(owners: ReadonlyMap<string, string>,
  item: EquipmentItem & { sourceId: string }, game: EquipmentGame, targetId: string, checked: boolean) {
  const next = new Map(owners);
  if (!checked) {
    if (next.get(targetId) === item.sourceId)
      next.delete(targetId);
    return next;
  }
  if (next.has(targetId) && next.get(targetId) !== item.sourceId)
    return next;
  const defaultId = defaultEquipmentTarget(item, game);
  if (item.family === 'sword' && defaultId !== null && defaultId !== targetId &&
      next.get(defaultId) === item.sourceId &&
      [...next.values()].filter(owner => owner === item.sourceId).length === 1) {
    next.delete(defaultId);
  }
  next.set(targetId, item.sourceId);
  return next;
}

export function equipmentFileRules(items: readonly { sourceId: string }[], owners: ReadonlyMap<string, string>): EquipmentRule[] {
  const rules: EquipmentRule[] = [];
  const assigned = new Set<string>();
  for (const [targetId, sourceId] of owners) {
    rules.push({ sourceId, targetId });
    assigned.add(sourceId);
  }
  for (const { sourceId } of items) {
    if (!assigned.has(sourceId))
      rules.push({ sourceId, targetId: null });
  }
  return rules;
}
