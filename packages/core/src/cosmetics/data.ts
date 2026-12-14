import type { Game } from '@ootmm/data';

function hasGame(x: any, g: Game) {
  return x.games === g || x.games === 'ootmm';
}

const hasOoTMM = (x: any) => x.games === 'ootmm';
const hasOoT = (x: any) => hasGame(x, 'oot');
const hasMM = (x: any) => hasGame(x, 'mm');

export const COSMETICS = [{
  key: 'generateAssetDisk',
  name: 'Generate Asset Disk',
  description: 'Create a matching .z64.ndd file for extra storage. The ROM will need this disk to play. Leave this off for a standalone ROM.',
  type: 'boolean',
  default: false,
}, {
  key: 'defaultHold',
  name: 'Default Hold Target',
  description: 'If enabled the targetting setting will be set to "Hold"',
  type: 'boolean',
  default: false,
}, {
  key: 'externalDpad',
  name: 'External D-Pad texture (experimental, 32×32 PNG)',
  type: 'file',
  ext: 'png',
}, {
  key: 'dpadEquipment',
  name: 'Swords, Shields, and Tunics on the D-Pad',
  description: 'Adds swords, shields, and tunics to the D-Pad in both games. Masks, boots, the ocarina, and OoT trade items are available either way.',
  type: 'boolean',
  default: false,
}, {
  key: 'applyFreestandings',
  name: 'Apply Cosmetics to Freestanding Items',
  description: 'If enabled, items that are modified by cosmetics will also appear modified when they are freestanding in the world.<br>Currently only applies to tunics and mirror shield.',
  type: 'boolean',
  default: true,
}, {
  key: 'musicNames',
  name: 'Display Music Names',
  type: 'boolean',
  default: true,
}, {
  key: 'musicCategories',
  name: 'Music Categories',
  type: 'boolean',
  default: true,
}, {
  key: 'nightBgm',
  name: 'Enable Nighttime BGM (Experimental!)',
  description: 'Play background music at night. Enable Music Categories to use Night tracks from Custom Music.',
  type: 'boolean',
  default: false,
}, {
  key: 'noLowHealthBeep',
  name: 'Remove Low Health Beep',
  description: 'Disable the low health warning beep sound.',
  type: 'boolean',
  default: false,
}, {
  key: 'gerudoTunic',
  name: 'Gerudo Mask Tunic',
  description: 'If enabled, Link\'s default MM Human tunic will become purple while wearing the Gerudo Mask.',
  type: 'boolean',
  default: false,
  cond: (s: any) => hasMM(s) && s.gerudoMaskMm,
}, {
  key: 'ootTunicKokiri',
  name: 'OoT Kokiri Tunic',
  type: 'color',
}, {
  key: 'ootTunicGoron',
  name: 'OoT Goron Tunic',
  type: 'color',
}, {
  key: 'ootTunicZora',
  name: 'OoT Zora Tunic',
  type: 'color',
}, {
  key: 'ootShieldMirror',
  name: 'OoT Mirror Shield',
  type: 'color',
}, {
  key: 'mmTunicHuman',
  name: 'MM Human Tunic',
  type: 'color',
}, {
  key: 'mmTunicDeku',
  name: 'MM Deku Tunic',
  type: 'color',
}, {
  key: 'mmTunicGoron',
  name: 'MM Goron Tunic',
  type: 'color',
}, {
  key: 'mmTunicZora',
  name: 'MM Zora Tunic',
  type: 'color',
}, {
  key: 'mmTunicFierceDeity',
  name: 'MM Fierce Deity Tunic',
  type: 'color',
}, {
  key: 'dpad',
  name: 'D-Pad',
  type: 'color',
}, {
  key: 'fileSelect',
  name: 'File Select',
  type: 'color',
}, {
  key: 'modelOotChildLink',
  name: 'Player Model - Child Link (OoT)',
  type: 'file',
  ext: 'zobj,pak',
  cond: hasOoT,
}, {
  key: 'modelOotAdultLink',
  name: 'Player Model - Adult Link (OoT)',
  type: 'file',
  ext: 'zobj,pak',
  cond: hasOoT,
}, {
  key: 'modelMmChildLink',
  name: 'Player Model - Child Link (MM)',
  type: 'file',
  ext: 'zobj,pak',
  cond: hasMM,
}, {
  key: 'modelMmAdultLink',
  name: 'Player Model - Adult Link (MM)',
  type: 'file',
  ext: 'zobj,pak',
  cond: hasMM,
}, {
  key: 'voiceOotChildLink',
  name: 'Player Voice - Child Link (OoT)',
  type: 'file',
  ext: 'pak,zip',
  cond: hasOoT,
}, {
  key: 'voiceOotAdultLink',
  name: 'Player Voice - Adult Link (OoT)',
  type: 'file',
  ext: 'pak,zip',
  cond: hasOoT,
}, {
  key: 'voiceMmChildLink',
  name: 'Player Voice - Child Link (MM)',
  type: 'file',
  ext: 'pak,zip',
  cond: hasMM,
}, {
  key: 'voiceMmAdultLink',
  name: 'Player Voice - Adult Link (MM)',
  type: 'file',
  ext: 'pak,zip',
  cond: hasMM,
}, {
  key: 'music',
  name: 'Custom Music',
  description: 'Choose an .ootrs or .mmrs track, or a ZIP collection. Custom samples and night tracks can use the ROM or an asset disk.',
  type: 'file',
  ext: 'zip,ootrs,mmrs',
}, {
  key: 'nightMusic',
  name: 'Night Music',
  description: 'Add Night tracks to Custom Music and enable Music Categories and Nighttime BGM. Name a folder after a scene such as OOT_HYRULE_FIELD to pin a track there.',
  type: 'file',
  ext: 'zip,ootrs,mmrs',
},] as const;
