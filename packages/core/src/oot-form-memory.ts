import { OOT_DEKU_FLOWERS } from '@ootmm/data';
import { OOT_GAMEPLAY_MEMORY } from './oot-gameplay-memory-data';
import type { Settings } from './settings';

export type OotFormOptions = Partial<Pick<Settings,
  'games' | 'dekuMaskOot' | 'goronMaskOot' | 'zoraMaskOot' | 'fierceDeityMaskOot' | 'fastMasks'>>;

export const OOT_FORM_BANKS = [
  { name: 'Deku', bytes: 62288 },
  { name: 'Goron', bytes: 48336 },
  { name: 'Zora', bytes: 65376 },
  { name: 'Fierce_Deity', bytes: 20880 },
] as const;

export const OOT_FORM_ACTORS = [
  { name: 'Form_Strike', id: 0x7e, overlay: 0, instance: 1772 },
  { name: 'Form_Transform_Fx', id: 0x83, overlay: 8368, instance: 576 },
  { name: 'Deku_Bubble', id: 0x79, overlay: 3296, instance: 484 },
  { name: 'En_M_Fire1', id: 0x56, overlay: 416, instance: 396 },
  { name: 'Goron_Impact', id: 0xa0, overlay: 2032, instance: 1120 },
  { name: 'Zora_Fin', id: 0x7a, overlay: 3120, instance: 492 },
  { name: 'Sword_Beam', id: 0x7f, overlay: 2240, instance: 432 },
  { name: 'Deku_Flower', id: 0x7b, overlay: 3344, instance: 496 },
] as const;

const nativeActors = OOT_GAMEPLAY_MEMORY.actors;
const nativeSlots = nativeActors.filter(actor => actor.allocationType !== 1).reduce((sum, actor) => sum + actor.count, 0) +
  Math.max(0, ...nativeActors.filter(actor => actor.allocationType === 1).map(actor => actor.count));

export function ootFormMemory(options: OotFormOptions, rooms: 1 | 2) {
  const enabled = [!!options.dekuMaskOot && options.dekuMaskOot !== 'off', !!options.goronMaskOot,
    !!options.zoraMaskOot, !!options.fierceDeityMaskOot].map(on => on && options.games !== 'mm');
  const [deku, goron, zora, deity] = enabled;
  const bankBytes = Math.max(...OOT_FORM_BANKS.map((bank, i) => enabled[i] ? bank.bytes : 0));
  const sharedBytes = bankBytes ? 0x260 : 0;
  const flowers = deku && options.dekuMaskOot === 'flowers' ? Math.max(4, OOT_DEKU_FLOWERS.maxPerRoom) * rooms : 0;
  const counts = [bankBytes ? 1 : 0, bankBytes && !options.fastMasks ? 1 : 0, deku ? 6 : 0,
    flowers ? 2 : 0, goron ? 4 : 0, zora ? 2 : 0, deity ? 4 : 0, flowers];
  const charge = (size: number) => size ? Math.ceil(size / 16) * 16 + 48 : 0;
  const actors = OOT_FORM_ACTORS.map((actor, i) => ({ ...actor, count: counts[i],
    overlayCharge: charge(actor.overlay), instanceCharge: charge(actor.instance) }));
  const bytes = actors.reduce((sum, actor) => sum + (actor.count ? actor.overlayCharge +
    actor.count * actor.instanceCharge : 0), bankBytes + sharedBytes);
  const attackSlots = Math.min(12, actors.slice(2, 7).reduce((sum, actor) => sum + actor.count, 0));
  const slots = counts[0] + counts[1] + flowers + attackSlots;
  const reservedSlots = Math.max(OOT_GAMEPLAY_MEMORY.policy.actorSlots, nativeSlots + slots);
  return { reservedSlots, enabled, bankBytes, sharedBytes, actors, bytes, slots, flowers, attackSlots };
}
