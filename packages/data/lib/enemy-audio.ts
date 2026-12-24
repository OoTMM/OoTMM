import type { Game } from './game';

export type SoundSequenceReference = {
  offset: number;
  width: 1 | 2;
  target: number;
  relative?: boolean;
};

type SoundInstruction = {
  size: number;
  next?: boolean;
  references?: SoundSequenceReference[];
  fonts?: number[];
  targetPrefix?: number;
  unsupportedOn?: Game[];
};

export type SoundSequenceNode = SoundInstruction & {
  offset: number;
  section: 'channel' | 'layer' | 'envelope' | 'array' | 'table' | 'filter';
  next: boolean;
  references: SoundSequenceReference[];
};

type AddSoundBlock = (section: SoundSequenceNode['section'], offset: number, instructions: (number | SoundInstruction)[]) => void;

function absoluteReference(offset: number, target: number): SoundSequenceReference {
  return { offset, width: 2, target };
}

function relativeReference(offset: number, target: number): SoundSequenceReference {
  return { offset, width: 1, target, relative: true };
}

function soundNodes(build: (addBlock: AddSoundBlock) => void): SoundSequenceNode[] {
  const nodes: SoundSequenceNode[] = [];
  build((section, offset, instructions) => {
    for (const instruction of instructions) {
      if (typeof instruction === 'number') {
        nodes.push({ offset, size: instruction, section, next: true, references: [] });
        offset += instruction;
      } else {
        const { size, next = true, references = [], ...metadata } = instruction;
        nodes.push({ offset, size, section, next, references, ...metadata });
        offset += size;
      }
    }
  });
  return nodes;
}

const endInstruction = { size: 1, next: false };

function withAbsoluteTarget(target: number, size = 3, offset = 1): SoundInstruction {
  return { size, references: [absoluteReference(offset, target)] };
}

function jump(reference: SoundSequenceReference): SoundInstruction {
  return { size: reference.offset + reference.width, next: false, references: [reference] };
}

export const ENEMY_SOUNDS_OOT = {
  game: 'oot' as const,
  'size': 27280,
  'crc32': 2871072284,
  nodes: soundNodes(addBlock => {
    addBlock('channel', 72, [
      withAbsoluteTarget(77, 4, 2),
      2, 1,
      withAbsoluteTarget(84, 4, 2),
      2, 1,
      { size: 2, references: [relativeReference(1, 94)] },
      withAbsoluteTarget(93, 4, 2),
      2, 1, 1, 1, 2,
      { size: 2, references: [relativeReference(1, 103)] },
      jump(relativeReference(1, 105)),
      1,
      endInstruction,
      1, 1, 1, 1, 1, 1, 1, 1,
      endInstruction,
    ]);
    addBlock('channel', 13636, [
      2,
      withAbsoluteTarget(26844),
      withAbsoluteTarget(13645),
      endInstruction,
    ]);
    addBlock('layer', 13645, [4, 3, endInstruction]);
    addBlock('channel', 13653, [withAbsoluteTarget(13657), endInstruction]);
    addBlock('layer', 13657, [2, 3, endInstruction]);
    addBlock('channel', 13663, [2, withAbsoluteTarget(13669), endInstruction]);
    addBlock('layer', 13669, [4, jump(relativeReference(1, 13669))]);
    addBlock('channel', 13675, [
      2,
      withAbsoluteTarget(13684),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 13684, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 13699, [
      2,
      withAbsoluteTarget(13711),
      withAbsoluteTarget(13713),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 13711, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 13728, [
      2,
      withAbsoluteTarget(26684),
      withAbsoluteTarget(13740),
      withAbsoluteTarget(13742),
      endInstruction,
    ]);
    addBlock('layer', 13740, [2, 4, 3, endInstruction]);
    addBlock('channel', 13750, [
      2,
      withAbsoluteTarget(13770),
      withAbsoluteTarget(13766),
      withAbsoluteTarget(13762),
      endInstruction,
    ]);
    addBlock('layer', 13762, [3, endInstruction, 3, endInstruction, 3, endInstruction]);
    addBlock('channel', 13774, [
      2,
      withAbsoluteTarget(13785),
      withAbsoluteTarget(13783),
      endInstruction,
    ]);
    addBlock('layer', 13783, [2, 4, jump(relativeReference(1, 13785))]);
    addBlock('channel', 13791, [2, withAbsoluteTarget(13797), endInstruction]);
    addBlock('layer', 13797, [3, endInstruction]);
    addBlock('channel', 13801, [
      2,
      withAbsoluteTarget(13813),
      withAbsoluteTarget(13815),
      withAbsoluteTarget(13830),
      endInstruction,
    ]);
    addBlock('layer', 13813, [
      2,
      withAbsoluteTarget(27100, 4),
      4, 3, 3,
      endInstruction,
      withAbsoluteTarget(27100, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 13842, [
      2,
      withAbsoluteTarget(13851),
      withAbsoluteTarget(13853),
      endInstruction,
    ]);
    addBlock('layer', 13851, [
      2,
      withAbsoluteTarget(27100, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 13865, [
      2,
      withAbsoluteTarget(13873),
      2,
      endInstruction,
    ]);
    addBlock('layer', 13873, [
      withAbsoluteTarget(26892, 4),
      4, 3,
      withAbsoluteTarget(26860, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 13896, [withAbsoluteTarget(13900), endInstruction]);
    addBlock('layer', 13900, [
      2,
      withAbsoluteTarget(26844, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 13914, [
      2,
      withAbsoluteTarget(26860),
      withAbsoluteTarget(13925),
      2,
      endInstruction,
    ]);
    addBlock('layer', 13925, [4, 3, endInstruction]);
    addBlock('channel', 13933, [
      2,
      withAbsoluteTarget(13942),
      withAbsoluteTarget(13944),
      endInstruction,
    ]);
    addBlock('layer', 13942, [2, 4, 3, endInstruction]);
    addBlock('channel', 13952, [
      2,
      withAbsoluteTarget(27020),
      withAbsoluteTarget(13963),
      2,
      endInstruction,
    ]);
    addBlock('layer', 13963, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 13975, [2, withAbsoluteTarget(13981), endInstruction]);
    addBlock('layer', 13981, [4, 3, endInstruction]);
    addBlock('channel', 13989, [2, withAbsoluteTarget(13995), endInstruction]);
    addBlock('layer', 13995, [4, 3, endInstruction]);
    addBlock('channel', 14003, [
      withAbsoluteTarget(18473),
      withAbsoluteTarget(14013),
      withAbsoluteTarget(14017),
      endInstruction,
    ]);
    addBlock('layer', 14013, [
      2,
      jump(relativeReference(1, 14019)),
      2, 4, 3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 14034, [withAbsoluteTarget(14038), endInstruction]);
    addBlock('layer', 14038, [2, 4, 3, 4, 3, 2, 4, 3, 2, 4, 3, endInstruction]);
    addBlock('channel', 14073, [
      withAbsoluteTarget(14080),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 14080, [2, 4, 3, 4, 3, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 14111, [
      2,
      withAbsoluteTarget(14120),
      withAbsoluteTarget(14124),
      endInstruction,
    ]);
    addBlock('layer', 14120, [3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 14130, [
      withAbsoluteTarget(14157),
      withAbsoluteTarget(14137),
      endInstruction,
    ]);
    addBlock('layer', 14137, [
      2, 1, 4, 3, 3, 3, 3,
      endInstruction,
      2, 1, 4, 3, 3, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 14183, [
      2,
      withAbsoluteTarget(14191),
      2,
      endInstruction,
    ]);
    addBlock('layer', 14191, [
      1,
      withAbsoluteTarget(26876, 4),
      4, 3, 3, 1, 2, 1,
      withAbsoluteTarget(26876, 4),
      4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 14235, [
      2,
      withAbsoluteTarget(14243),
      2,
      endInstruction,
    ]);
    addBlock('layer', 14243, [4, 3, endInstruction]);
    addBlock('channel', 14251, [withAbsoluteTarget(14255), endInstruction]);
    addBlock('layer', 14255, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 14272, [
      withAbsoluteTarget(14279),
      withAbsoluteTarget(14291),
      endInstruction,
    ]);
    addBlock('layer', 14279, [
      2, 2, 4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(26732, 4),
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 14307, [
      withAbsoluteTarget(14314),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 14314, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 14331, [
      withAbsoluteTarget(14345),
      withAbsoluteTarget(14338),
      endInstruction,
    ]);
    addBlock('layer', 14338, [2, 4, endInstruction, 2, 1, 4, 3, 4, 4, endInstruction]);
    addBlock('channel', 14364, [
      withAbsoluteTarget(14392),
      withAbsoluteTarget(14374),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 14374, [2, 1, 4, 3, 4, 3, endInstruction, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 14409, [
      2,
      withAbsoluteTarget(14420),
      withAbsoluteTarget(14418),
      endInstruction,
    ]);
    addBlock('layer', 14418, [2, 3, endInstruction]);
    addBlock('channel', 14424, [withAbsoluteTarget(14428), endInstruction]);
    addBlock('layer', 14428, [2, 3, endInstruction]);
    addBlock('channel', 14434, [withAbsoluteTarget(14438), endInstruction]);
    addBlock('layer', 14438, [2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 14477, [withAbsoluteTarget(14481), endInstruction]);
    addBlock('layer', 14481, [2, jump(relativeReference(1, 14461))]);
    addBlock('channel', 14485, [withAbsoluteTarget(14489), endInstruction]);
    addBlock('layer', 14489, [2, 3, 3, endInstruction]);
    addBlock('channel', 14498, [withAbsoluteTarget(14502), endInstruction]);
    addBlock('layer', 14502, [2, 3, 3, endInstruction]);
    addBlock('channel', 14511, [
      withAbsoluteTarget(14518),
      withAbsoluteTarget(14438),
      endInstruction,
    ]);
    addBlock('layer', 14518, [2, jump(relativeReference(1, 14438))]);
    addBlock('channel', 14522, [
      withAbsoluteTarget(14529),
      withAbsoluteTarget(14502),
      endInstruction,
    ]);
    addBlock('layer', 14529, [2, 2, jump(relativeReference(1, 14502))]);
    addBlock('channel', 14535, [2, withAbsoluteTarget(14541), endInstruction]);
    addBlock('layer', 14541, [3, endInstruction]);
    addBlock('channel', 14545, [2, withAbsoluteTarget(14551), endInstruction]);
    addBlock('layer', 14551, [4, 3, endInstruction]);
    addBlock('channel', 14559, [withAbsoluteTarget(14565), 2, endInstruction]);
    addBlock('layer', 14565, [2, 4, endInstruction]);
    addBlock('channel', 14572, [
      withAbsoluteTarget(14582),
      withAbsoluteTarget(14599),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 14582, [2, 4, 3, 4, 3, endInstruction, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 14614, [withAbsoluteTarget(14618), endInstruction]);
    addBlock('layer', 14618, [2, 4, 3, endInstruction]);
    addBlock('channel', 14628, [
      withAbsoluteTarget(14638),
      withAbsoluteTarget(14655),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 14638, [2, 4, 3, 4, 3, endInstruction, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 14670, [
      withAbsoluteTarget(14680),
      withAbsoluteTarget(14690),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 14680, [2, 4, 3, endInstruction, 2, 3, 3, endInstruction]);
    addBlock('channel', 14699, [
      withAbsoluteTarget(14704),
      jump(relativeReference(1, 14673)),
    ]);
    addBlock('layer', 14704, [2, jump(relativeReference(1, 14680))]);
    addBlock('channel', 14708, [
      withAbsoluteTarget(14724),
      withAbsoluteTarget(14743),
      withAbsoluteTarget(18473),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 14724, [2, 1, 4, 3, 4, 4, endInstruction, 2, 3, 3, endInstruction]);
    addBlock('channel', 14752, [
      withAbsoluteTarget(14757),
      jump(relativeReference(1, 14711)),
    ]);
    addBlock('layer', 14757, [2, jump(relativeReference(1, 14724))]);
    addBlock('channel', 14761, [
      withAbsoluteTarget(14757),
      endInstruction,
      withAbsoluteTarget(14769),
      endInstruction,
    ]);
    addBlock('layer', 14769, [2, 2, 3, endInstruction]);
    addBlock('channel', 14777, [withAbsoluteTarget(14781), endInstruction]);
    addBlock('layer', 14781, [2, 2, 3, 3, endInstruction]);
    addBlock('channel', 14792, [
      withAbsoluteTarget(14813),
      withAbsoluteTarget(14802),
      withAbsoluteTarget(14829),
      endInstruction,
    ]);
    addBlock('layer', 14802, [
      2, 2, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(26732, 4),
      2, 4, 3,
      endInstruction,
      2, 2, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 14846, [2, withAbsoluteTarget(14852), endInstruction]);
    addBlock('layer', 14852, [4, 3, endInstruction]);
    addBlock('channel', 14860, [
      2,
      withAbsoluteTarget(26892),
      withAbsoluteTarget(14872),
      withAbsoluteTarget(14894),
      endInstruction,
    ]);
    addBlock('layer', 14872, [
      3, 3, 3, 3, 3, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(27036, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 14912, [
      withAbsoluteTarget(14919),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 14919, [
      2,
      withAbsoluteTarget(27036, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 14937, [
      2,
      withAbsoluteTarget(27036),
      2,
      withAbsoluteTarget(14948),
      endInstruction,
    ]);
    addBlock('layer', 14948, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 14960, [
      withAbsoluteTarget(14969),
      withAbsoluteTarget(14983),
      2,
      endInstruction,
    ]);
    addBlock('layer', 14969, [
      2, 1, 4, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(26668, 4),
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 14995, [
      withAbsoluteTarget(15002),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 15002, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 15016, [
      2,
      withAbsoluteTarget(15028),
      withAbsoluteTarget(15039),
      withAbsoluteTarget(15050),
      endInstruction,
    ]);
    addBlock('layer', 15028, [
      3,
      withAbsoluteTarget(26764, 4),
      3,
      endInstruction,
      3,
      withAbsoluteTarget(26764, 4),
      3,
      endInstruction,
      3,
      withAbsoluteTarget(26764, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 15061, [
      2,
      withAbsoluteTarget(15070),
      withAbsoluteTarget(15081),
      endInstruction,
    ]);
    addBlock('layer', 15070, [
      3,
      withAbsoluteTarget(26764, 4),
      3,
      endInstruction,
      3,
      withAbsoluteTarget(26764, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 15092, [
      withAbsoluteTarget(15105),
      withAbsoluteTarget(15103),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15103, [2, 2, 4, jump(relativeReference(1, 15107))]);
    addBlock('channel', 15113, [
      2,
      withAbsoluteTarget(15124),
      withAbsoluteTarget(15122),
      endInstruction,
    ]);
    addBlock('layer', 15122, [2, 1, 4, 4, 4, jump(relativeReference(1, 15133))]);
    addBlock('channel', 15139, [
      2,
      withAbsoluteTarget(15150),
      withAbsoluteTarget(15152),
      2,
      endInstruction,
    ]);
    addBlock('layer', 15150, [2, 3, endInstruction]);
    addBlock('channel', 15156, [
      2,
      withAbsoluteTarget(26684),
      withAbsoluteTarget(15168),
      withAbsoluteTarget(15170),
      endInstruction,
    ]);
    addBlock('layer', 15168, [2, 1, 4, 3, 3, 1, jump(relativeReference(1, 15170))]);
    addBlock('channel', 15184, [2, withAbsoluteTarget(15190), endInstruction]);
    addBlock('layer', 15190, [4, jump(relativeReference(1, 15190))]);
    addBlock('channel', 15196, [2, withAbsoluteTarget(15202), endInstruction]);
    addBlock('layer', 15202, [3, endInstruction]);
    addBlock('channel', 15206, [withAbsoluteTarget(15210), endInstruction]);
    addBlock('layer', 15210, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 15222, [
      withAbsoluteTarget(15229),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 15229, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 15246, [
      withAbsoluteTarget(15257),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15257, [
      2,
      withAbsoluteTarget(27052, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 15275, [
      withAbsoluteTarget(15289),
      withAbsoluteTarget(19369),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15289, [2, jump(relativeReference(1, 15257))]);
    addBlock('channel', 15293, [2, withAbsoluteTarget(15299), endInstruction]);
    addBlock('layer', 15299, [3, endInstruction]);
    addBlock('channel', 15303, [withAbsoluteTarget(15307), endInstruction]);
    addBlock('layer', 15307, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 15319, [
      2,
      withAbsoluteTarget(26700),
      withAbsoluteTarget(15335),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15335, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 15347, [
      withAbsoluteTarget(15356),
      2,
      withAbsoluteTarget(26812),
      endInstruction,
    ]);
    addBlock('layer', 15356, [4, 3, endInstruction]);
    addBlock('channel', 15364, [
      withAbsoluteTarget(15371),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 15371, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 15388, [
      2,
      withAbsoluteTarget(15398),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15398, [4, jump(relativeReference(1, 15398))]);
    addBlock('channel', 15404, [2, withAbsoluteTarget(15410), endInstruction]);
    addBlock('layer', 15410, [4, 3, endInstruction]);
    addBlock('channel', 15418, [
      withAbsoluteTarget(15429),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15429, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 15446, [
      2,
      withAbsoluteTarget(15455),
      withAbsoluteTarget(15463),
      endInstruction,
    ]);
    addBlock('layer', 15455, [4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 15473, [
      2,
      withAbsoluteTarget(15482),
      withAbsoluteTarget(15490),
      endInstruction,
    ]);
    addBlock('layer', 15482, [4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 15500, [
      2,
      withAbsoluteTarget(27036),
      withAbsoluteTarget(15515),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15515, [3, endInstruction]);
    addBlock('channel', 15519, [withAbsoluteTarget(15523), endInstruction]);
    addBlock('layer', 15523, [2, 3, endInstruction]);
    addBlock('channel', 15529, [
      withAbsoluteTarget(15536),
      withAbsoluteTarget(15542),
      endInstruction,
    ]);
    addBlock('layer', 15536, [2, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 15548, [
      2,
      withAbsoluteTarget(27052),
      withAbsoluteTarget(15561),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15561, [4, jump(relativeReference(1, 15561))]);
    addBlock('channel', 15567, [
      2,
      withAbsoluteTarget(15577),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15577, [3, 2, jump(relativeReference(1, 15577))]);
    addBlock('channel', 15584, [
      2,
      withAbsoluteTarget(27068),
      withAbsoluteTarget(15597),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15597, [4, 4, endInstruction]);
    addBlock('channel', 15606, [
      2,
      withAbsoluteTarget(15616),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15616, [4, 4, endInstruction]);
    addBlock('channel', 15625, [
      2,
      withAbsoluteTarget(15636),
      withAbsoluteTarget(18473),
      2,
      endInstruction,
    ]);
    addBlock('layer', 15636, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 15651, [
      withAbsoluteTarget(15660),
      withAbsoluteTarget(18473),
      2,
      endInstruction,
    ]);
    addBlock('layer', 15660, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 15677, [
      withAbsoluteTarget(15687),
      withAbsoluteTarget(15698),
      withAbsoluteTarget(15709),
      endInstruction,
    ]);
    addBlock('layer', 15687, [
      2, 4, 4,
      endInstruction,
      2, 4, 4,
      endInstruction,
      2, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 15720, [
      2,
      withAbsoluteTarget(15733),
      withAbsoluteTarget(15731),
      2,
      endInstruction,
    ]);
    addBlock('layer', 15731, [2, 4, 4, endInstruction]);
    addBlock('channel', 15742, [
      withAbsoluteTarget(15796),
      withAbsoluteTarget(15759),
      withAbsoluteTarget(15761),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15759, [
      2, 2, 4, 3, 4, 2,
      withAbsoluteTarget(27100, 4),
      4, 3,
      withAbsoluteTarget(27196, 4),
      4,
      endInstruction,
      2,
      withAbsoluteTarget(27084, 4),
      4, 4,
      withAbsoluteTarget(27180, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 15823, [
      withAbsoluteTarget(15839),
      withAbsoluteTarget(15850),
      withAbsoluteTarget(15861),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15839, [
      2, 4, 4,
      endInstruction,
      2, 4, 4,
      endInstruction,
      2, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 15872, [
      2,
      withAbsoluteTarget(15887),
      withAbsoluteTarget(15889),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 15887, [2, 4, jump(relativeReference(1, 15889))]);
    addBlock('channel', 15895, [
      2,
      withAbsoluteTarget(26668),
      2,
      withAbsoluteTarget(15909),
      withAbsoluteTarget(15913),
      endInstruction,
    ]);
    addBlock('layer', 15909, [
      2,
      jump(relativeReference(1, 15915)),
      2, 3, 3, 3, 3, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 15940, [
      2,
      withAbsoluteTarget(26684),
      withAbsoluteTarget(15968),
      withAbsoluteTarget(15958),
      withAbsoluteTarget(15960),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 15958, [2, 4, 3, endInstruction, 4, 3, 3, endInstruction]);
    addBlock('channel', 15979, [withAbsoluteTarget(15983), endInstruction]);
    addBlock('layer', 15983, [
      2,
      withAbsoluteTarget(26732, 4),
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 15999, [
      withAbsoluteTarget(26748),
      withAbsoluteTarget(16019),
      withAbsoluteTarget(16021),
      withAbsoluteTarget(16052),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16019, [
      2, 2, 4, 3, 4, 2, 4, 3,
      withAbsoluteTarget(27196, 4),
      4,
      endInstruction,
      2,
      withAbsoluteTarget(27084, 4),
      4, 4,
      withAbsoluteTarget(27180, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 16079, [
      2,
      withAbsoluteTarget(16088),
      withAbsoluteTarget(16090),
      endInstruction,
    ]);
    addBlock('layer', 16088, [2, 4, 3, endInstruction]);
    addBlock('channel', 16098, [
      2,
      withAbsoluteTarget(16107),
      withAbsoluteTarget(16109),
      endInstruction,
    ]);
    addBlock('layer', 16107, [2, 4, 3, endInstruction]);
    addBlock('channel', 16117, [
      2,
      withAbsoluteTarget(16125),
      2,
      endInstruction,
    ]);
    addBlock('layer', 16125, [4, 3, endInstruction]);
    addBlock('channel', 16133, [
      withAbsoluteTarget(16140),
      withAbsoluteTarget(21280),
      endInstruction,
    ]);
    addBlock('layer', 16140, [2, 3, endInstruction]);
    addBlock('channel', 16146, [withAbsoluteTarget(16150), endInstruction]);
    addBlock('layer', 16150, [2, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 16169, [withAbsoluteTarget(16173), endInstruction]);
    addBlock('layer', 16173, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 16190, [
      withAbsoluteTarget(16201),
      withAbsoluteTarget(16203),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16201, [2, 2, 4, jump(relativeReference(1, 16205))]);
    addBlock('channel', 16211, [
      2,
      withAbsoluteTarget(26072),
      withAbsoluteTarget(16223),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 16223, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 16238, [
      withAbsoluteTarget(16248),
      withAbsoluteTarget(16265),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 16248, [2, 4, 3, 4, 3, endInstruction, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 16282, [
      2,
      withAbsoluteTarget(16295),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16295, [2, jump(relativeReference(1, 16223))]);
    addBlock('channel', 16300, [
      withAbsoluteTarget(16314),
      withAbsoluteTarget(16331),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16314, [
      2, 4, 3, 4, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 16265)),
    ]);
    addBlock('channel', 16336, [
      withAbsoluteTarget(18473),
      withAbsoluteTarget(16343),
      endInstruction,
    ]);
    addBlock('layer', 16343, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 16360, [
      withAbsoluteTarget(16343),
      endInstruction,
      2,
      withAbsoluteTarget(16370),
      endInstruction,
    ]);
    addBlock('layer', 16370, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 16385, [
      withAbsoluteTarget(16396),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16396, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 16410, [
      2,
      withAbsoluteTarget(26844),
      withAbsoluteTarget(16419),
      endInstruction,
    ]);
    addBlock('layer', 16419, [4, 3, endInstruction]);
    addBlock('channel', 16427, [
      2,
      withAbsoluteTarget(26860),
      withAbsoluteTarget(16440),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16440, [4, 3, endInstruction]);
    addBlock('channel', 16448, [
      withAbsoluteTarget(16459),
      withAbsoluteTarget(16471),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16459, [2, 2, 4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 16481, [
      withAbsoluteTarget(16491),
      withAbsoluteTarget(16503),
      withAbsoluteTarget(16513),
      endInstruction,
    ]);
    addBlock('layer', 16491, [
      2, 2, 4, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(26668, 4),
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 16525, [
      2,
      withAbsoluteTarget(26732),
      withAbsoluteTarget(16536),
      2,
      endInstruction,
    ]);
    addBlock('layer', 16536, [2, 4, 4, endInstruction]);
    addBlock('channel', 16547, [
      2,
      withAbsoluteTarget(27068),
      withAbsoluteTarget(16560),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16560, [4, 3, endInstruction]);
    addBlock('channel', 16568, [
      2,
      withAbsoluteTarget(16577),
      withAbsoluteTarget(16579),
      endInstruction,
    ]);
    addBlock('layer', 16577, [2, 4, endInstruction]);
    addBlock('channel', 16584, [
      2,
      withAbsoluteTarget(27132),
      withAbsoluteTarget(16595),
      2,
      endInstruction,
    ]);
    addBlock('layer', 16595, [4, 3, endInstruction]);
    addBlock('channel', 16603, [
      2,
      withAbsoluteTarget(16611),
      2,
      endInstruction,
    ]);
    addBlock('layer', 16611, [4, 3, endInstruction]);
    addBlock('channel', 16619, [
      2,
      withAbsoluteTarget(16632),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16632, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 16644, [
      withAbsoluteTarget(16655),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16655, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 16669, [
      2,
      withAbsoluteTarget(27148),
      withAbsoluteTarget(16678),
      endInstruction,
    ]);
    addBlock('layer', 16678, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 16690, [
      withAbsoluteTarget(16715),
      withAbsoluteTarget(16697),
      endInstruction,
    ]);
    addBlock('layer', 16697, [
      2,
      withAbsoluteTarget(27148, 4),
      1, 4, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(27148, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 16733, [
      2,
      withAbsoluteTarget(16761),
      2,
      withAbsoluteTarget(16762, 4, 2),
      withAbsoluteTarget(16755, 4, 2),
      2,
      withAbsoluteTarget(16761, 4, 2),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 16738)),
    ]);
    addBlock('layer', 16761, [3, jump(relativeReference(1, 16761))]);
    addBlock('channel', 16766, [
      2, 2,
      jump(relativeReference(1, 16735)),
      withAbsoluteTarget(18473),
      withAbsoluteTarget(16779),
      endInstruction,
    ]);
    addBlock('layer', 16779, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 16796, [
      withAbsoluteTarget(16806),
      withAbsoluteTarget(16824),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 16806, [
      2, 1, 4, 3, 4, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 16779)),
    ]);
    addBlock('channel', 16828, [withAbsoluteTarget(16832), endInstruction]);
    addBlock('layer', 16832, [
      2,
      withAbsoluteTarget(27164, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 16847, [
      2,
      withAbsoluteTarget(27084),
      withAbsoluteTarget(16864),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 16864, [4, 4, endInstruction]);
    addBlock('channel', 16873, [withAbsoluteTarget(16879), 2, endInstruction]);
    addBlock('layer', 16879, [2, 4, endInstruction]);
    addBlock('channel', 16886, [
      2,
      withAbsoluteTarget(16894),
      2,
      endInstruction,
    ]);
    addBlock('layer', 16894, [3, endInstruction]);
    addBlock('channel', 16898, [2, withAbsoluteTarget(16904), endInstruction]);
    addBlock('layer', 16904, [4, jump(relativeReference(1, 16904))]);
    addBlock('channel', 16910, [withAbsoluteTarget(16916), 2, endInstruction]);
    addBlock('layer', 16916, [2, 3, endInstruction]);
    addBlock('channel', 16922, [withAbsoluteTarget(16928), 2, endInstruction]);
    addBlock('layer', 16928, [2, 3, endInstruction]);
    addBlock('channel', 16934, [
      2,
      withAbsoluteTarget(16942),
      2,
      endInstruction,
    ]);
    addBlock('layer', 16942, [4, 3, endInstruction]);
    addBlock('channel', 16950, [
      withAbsoluteTarget(16958),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16958, [2, 1, 4, 4, jump(relativeReference(1, 16965))]);
    addBlock('channel', 16971, [
      withAbsoluteTarget(16982),
      withAbsoluteTarget(19250),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 16982, [2, 2, 1, jump(relativeReference(1, 16965))]);
    addBlock('channel', 16989, [withAbsoluteTarget(16993), endInstruction]);
    addBlock('layer', 16993, [2, 4, endInstruction]);
    addBlock('channel', 17000, [
      2,
      withAbsoluteTarget(27228),
      withAbsoluteTarget(17011),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17011, [4, endInstruction]);
    addBlock('channel', 17016, [
      2,
      withAbsoluteTarget(17024),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17024, [2, 3, 3, 3, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 17051, [
      2,
      withAbsoluteTarget(27036),
      withAbsoluteTarget(17066),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 17066, [4, 3, endInstruction]);
    addBlock('channel', 17074, [2, withAbsoluteTarget(17080), endInstruction]);
    addBlock('layer', 17080, [4, 3, endInstruction]);
    addBlock('channel', 17088, [
      2,
      withAbsoluteTarget(17129),
      withAbsoluteTarget(17117),
      withAbsoluteTarget(17108),
      2, 2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 17108, [
      4, 4,
      endInstruction,
      3, 4, 4,
      endInstruction,
      3, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 17141, [
      withAbsoluteTarget(17153),
      withAbsoluteTarget(17167),
      withAbsoluteTarget(18473),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17153, [2, 1, 4, 3, 3, endInstruction, 2, 1, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 17185, [
      withAbsoluteTarget(17192),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 17192, [2, jump(relativeReference(1, 17153))]);
    addBlock('channel', 17196, [
      withAbsoluteTarget(17211),
      withAbsoluteTarget(17226),
      withAbsoluteTarget(17228),
      withAbsoluteTarget(18473),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17211, [2, 1, 4, 3, 4, endInstruction, 2, 2, 4, endInstruction]);
    addBlock('channel', 17235, [
      withAbsoluteTarget(17242),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 17242, [2, jump(relativeReference(1, 17211))]);
    addBlock('channel', 17246, [
      2,
      withAbsoluteTarget(17260),
      2, 2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 17260, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 17272, [
      2,
      withAbsoluteTarget(17280),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17280, [4, endInstruction]);
    addBlock('channel', 17285, [
      2,
      withAbsoluteTarget(26860),
      withAbsoluteTarget(17294),
      endInstruction,
    ]);
    addBlock('layer', 17294, [4, 3, endInstruction]);
    addBlock('channel', 17302, [
      2,
      withAbsoluteTarget(26860),
      withAbsoluteTarget(17311),
      endInstruction,
    ]);
    addBlock('layer', 17311, [4, 3, endInstruction]);
    addBlock('channel', 17319, [
      withAbsoluteTarget(17326),
      withAbsoluteTarget(17328),
      endInstruction,
    ]);
    addBlock('layer', 17326, [2, 2, 3, endInstruction]);
    addBlock('channel', 17334, [2, withAbsoluteTarget(17340), endInstruction]);
    addBlock('layer', 17340, [4, 3, endInstruction]);
    addBlock('channel', 17348, [2, withAbsoluteTarget(17354), endInstruction]);
    addBlock('layer', 17354, [4, 3, endInstruction]);
    addBlock('channel', 17362, [withAbsoluteTarget(17366), endInstruction]);
    addBlock('layer', 17366, [2, 3, endInstruction]);
    addBlock('channel', 17372, [2, withAbsoluteTarget(17378), endInstruction]);
    addBlock('layer', 17378, [4, 3, endInstruction]);
    addBlock('channel', 17386, [2, withAbsoluteTarget(17392), endInstruction]);
    addBlock('layer', 17392, [4, 3, endInstruction]);
    addBlock('channel', 17400, [withAbsoluteTarget(17404), endInstruction]);
    addBlock('layer', 17404, [
      2,
      withAbsoluteTarget(26860, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 17414, [2, withAbsoluteTarget(17420), endInstruction]);
    addBlock('layer', 17420, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 17435, [
      withAbsoluteTarget(17443),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 17443, [2, 3, endInstruction]);
    addBlock('channel', 17449, [
      2,
      withAbsoluteTarget(27148),
      withAbsoluteTarget(17466),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 17466, [4, 3, endInstruction]);
    addBlock('channel', 17474, [
      2,
      withAbsoluteTarget(27148),
      withAbsoluteTarget(17491),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 17491, [4, 3, endInstruction]);
    addBlock('channel', 17499, [
      2,
      withAbsoluteTarget(17507),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17507, [4, 4, endInstruction]);
    addBlock('channel', 17516, [
      2,
      withAbsoluteTarget(17524),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17524, [4, 3, endInstruction]);
    addBlock('channel', 17532, [2, withAbsoluteTarget(17538), endInstruction]);
    addBlock('layer', 17538, [2, 3, endInstruction]);
    addBlock('channel', 17544, [
      2,
      withAbsoluteTarget(17552),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17552, [2, 3, endInstruction]);
    addBlock('channel', 17558, [2, withAbsoluteTarget(17564), endInstruction]);
    addBlock('layer', 17564, [4, 3, endInstruction]);
    addBlock('channel', 17572, [2, withAbsoluteTarget(17578), endInstruction]);
    addBlock('layer', 17578, [4, 3, endInstruction]);
    addBlock('channel', 17586, [
      withAbsoluteTarget(17593),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 17593, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 17607, [
      2,
      withAbsoluteTarget(17623),
      2, 2,
      withAbsoluteTarget(17623, 4, 2),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17623, [3, endInstruction]);
    addBlock('channel', 17627, [
      withAbsoluteTarget(17643),
      withAbsoluteTarget(17636),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17636, [2, 4, endInstruction, 2, 1, 4, 3, 4, 4, endInstruction]);
    addBlock('channel', 17662, [
      withAbsoluteTarget(17672),
      withAbsoluteTarget(17679),
      withAbsoluteTarget(17683),
      endInstruction,
    ]);
    addBlock('layer', 17672, [
      2, 4,
      endInstruction,
      2,
      jump(relativeReference(1, 17643)),
      2,
      jump(relativeReference(1, 17636)),
    ]);
    addBlock('channel', 17687, [
      withAbsoluteTarget(17714),
      withAbsoluteTarget(17700),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 17700, [2, 1, 4, 3, 3, endInstruction, 2, 1, 4, 3, 4, endInstruction]);
    addBlock('channel', 17729, [
      2, 2,
      withAbsoluteTarget(17737),
      endInstruction,
    ]);
    addBlock('layer', 17737, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 17749, [
      withAbsoluteTarget(17764),
      withAbsoluteTarget(17758),
      2,
      endInstruction,
    ]);
    addBlock('layer', 17758, [2, 3, endInstruction, 2, 1, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 17782, [
      withAbsoluteTarget(17792),
      withAbsoluteTarget(17764),
      withAbsoluteTarget(17796),
      endInstruction,
    ]);
    addBlock('layer', 17792, [
      2,
      jump(relativeReference(1, 17764)),
      2, 1, 4, 3, 4,
      endInstruction,
    ]);
    addBlock('channel', 17811, [
      withAbsoluteTarget(17824),
      withAbsoluteTarget(17836),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 17824, [
      2,
      withAbsoluteTarget(26804, 4),
      4,
      jump(relativeReference(1, 17830)),
      2, 4,
      jump(relativeReference(1, 17838)),
    ]);
    addBlock('channel', 17844, [2, withAbsoluteTarget(17850), endInstruction]);
    addBlock('layer', 17850, [4, 3, endInstruction]);
    addBlock('channel', 17858, [
      2,
      withAbsoluteTarget(17867),
      withAbsoluteTarget(17869),
      endInstruction,
    ]);
    addBlock('layer', 17867, [2, 4, endInstruction]);
    addBlock('channel', 17874, [
      withAbsoluteTarget(17881),
      withAbsoluteTarget(17887),
      endInstruction,
    ]);
    addBlock('layer', 17881, [2, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 17897, [
      2,
      withAbsoluteTarget(17909),
      withAbsoluteTarget(17911),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 17909, [2, 4, 3, endInstruction]);
    addBlock('channel', 17919, [
      2,
      withAbsoluteTarget(17931),
      withAbsoluteTarget(17933),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 17931, [2, 1, 4, 3, 4, endInstruction]);
    addBlock('channel', 17946, [
      2, 2,
      withAbsoluteTarget(17957),
      withAbsoluteTarget(17959),
      endInstruction,
    ]);
    addBlock('layer', 17957, [2, 3, endInstruction]);
    addBlock('channel', 17963, [
      2,
      withAbsoluteTarget(26732),
      withAbsoluteTarget(17972),
      endInstruction,
    ]);
    addBlock('layer', 17972, [4, 3, endInstruction]);
    addBlock('channel', 17980, [
      withAbsoluteTarget(17987),
      withAbsoluteTarget(18001),
      endInstruction,
    ]);
    addBlock('layer', 17987, [
      2,
      withAbsoluteTarget(26860, 4),
      4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(26924, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 18015, [
      2,
      withAbsoluteTarget(18027),
      withAbsoluteTarget(18029),
      withAbsoluteTarget(18031),
      endInstruction,
    ]);
    addBlock('layer', 18027, [2, 2, 3, endInstruction]);
    addBlock('channel', 18035, [2, withAbsoluteTarget(18041), endInstruction]);
    addBlock('layer', 18041, [4, 3, endInstruction]);
    addBlock('channel', 18049, [
      2,
      withAbsoluteTarget(18059),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18059, [
      withAbsoluteTarget(27212, 4),
      4,
      jump(relativeReference(1, 18063)),
    ]);
    addBlock('channel', 18069, [
      2,
      withAbsoluteTarget(18079),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18079, [
      withAbsoluteTarget(27180, 4),
      4, 4,
      jump(relativeReference(1, 18087)),
    ]);
    addBlock('channel', 18093, [
      2,
      withAbsoluteTarget(18103),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18103, [
      withAbsoluteTarget(27068, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 18119, [
      2,
      withAbsoluteTarget(18127),
      2,
      endInstruction,
    ]);
    addBlock('layer', 18127, [4, 3, endInstruction]);
    addBlock('channel', 18135, [
      2,
      withAbsoluteTarget(26876),
      withAbsoluteTarget(18144),
      endInstruction,
    ]);
    addBlock('layer', 18144, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 18159, [
      2,
      withAbsoluteTarget(18172),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18172, [4, 4, endInstruction]);
    addBlock('channel', 18181, [
      2,
      withAbsoluteTarget(18189),
      2,
      endInstruction,
    ]);
    addBlock('layer', 18189, [1, 4, 3, 3, jump(relativeReference(1, 18194))]);
    addBlock('channel', 18202, [
      2,
      withAbsoluteTarget(27164),
      withAbsoluteTarget(18218),
      withAbsoluteTarget(18220),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18218, [2, 4, 3, endInstruction]);
    addBlock('channel', 18228, [
      withAbsoluteTarget(18235),
      withAbsoluteTarget(18242),
      endInstruction,
    ]);
    addBlock('layer', 18235, [2, 4, endInstruction, 2, 1, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 18260, [
      withAbsoluteTarget(18305),
      withAbsoluteTarget(18333),
      2, 2, 2, 1, 1,
      withAbsoluteTarget(18313, 4, 2),
      withAbsoluteTarget(18316, 4, 2),
      withAbsoluteTarget(18325, 4, 2),
      withAbsoluteTarget(18328, 4, 2),
      2, 1, 2,
      { size: 2, references: [relativeReference(1, 18304)] },
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 18273)),
      endInstruction,
    ]);
    addBlock('layer', 18305, [
      2, 1, 4, 3, 3, 1, 1, 4, 3, 3, 1,
      jump(relativeReference(1, 18307)),
      2, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 18344, [2, withAbsoluteTarget(18350), endInstruction]);
    addBlock('layer', 18350, [1, 4, 3, 3, jump(relativeReference(1, 18355))]);
    addBlock('channel', 18363, [
      2,
      withAbsoluteTarget(27036),
      withAbsoluteTarget(18377),
      withAbsoluteTarget(18379),
      2,
      endInstruction,
    ]);
    addBlock('layer', 18377, [2, 4, 3, endInstruction]);
    addBlock('channel', 18387, [
      withAbsoluteTarget(18396),
      withAbsoluteTarget(18402),
      2,
      endInstruction,
    ]);
    addBlock('layer', 18396, [2, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 18412, [withAbsoluteTarget(18418), 2, endInstruction]);
    addBlock('layer', 18418, [2, 4, 3, endInstruction]);
    addBlock('channel', 18428, [withAbsoluteTarget(18432), endInstruction]);
    addBlock('layer', 18432, [2, 3, endInstruction]);
    addBlock('channel', 18438, [withAbsoluteTarget(18442), endInstruction]);
    addBlock('layer', 18442, [2, 2, 4, endInstruction]);
    addBlock('channel', 18451, [
      2,
      withAbsoluteTarget(18460),
      withAbsoluteTarget(20629),
      endInstruction,
    ]);
    addBlock('layer', 18460, [2, 4, 3, endInstruction]);
    addBlock('channel', 18470, [withAbsoluteTarget(18473)]);
    addBlock('layer', 18473, [2, 3, endInstruction]);
    addBlock('channel', 18489, [
      withAbsoluteTarget(18502),
      withAbsoluteTarget(18512),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18502, [2, 4, 3, endInstruction, 2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 18526, [
      2,
      withAbsoluteTarget(18544),
      2,
      withAbsoluteTarget(18544, 4, 2),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 18531)),
    ]);
    addBlock('layer', 18544, [3, jump(relativeReference(1, 18544))]);
    addBlock('channel', 18549, [
      2,
      withAbsoluteTarget(18559),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18559, [3, 3, endInstruction]);
    addBlock('channel', 18566, [
      withAbsoluteTarget(18582),
      withAbsoluteTarget(18596),
      withAbsoluteTarget(18473),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18582, [2, 1, 4, 3, 3, endInstruction, 2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 18610, [2, withAbsoluteTarget(18616), endInstruction]);
    addBlock('layer', 18616, [4, 3, 4, 3, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 18645, [
      withAbsoluteTarget(18661),
      withAbsoluteTarget(18596),
      withAbsoluteTarget(18473),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18661, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 18674, [
      withAbsoluteTarget(18684),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18684, [2, 4, 3, endInstruction]);
    addBlock('channel', 18694, [
      2,
      withAbsoluteTarget(18707),
      withAbsoluteTarget(18720),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18707, [
      4,
      withAbsoluteTarget(26796, 4),
      3,
      jump(relativeReference(1, 18707)),
      withAbsoluteTarget(26796, 4),
      3,
      jump(relativeReference(1, 18707)),
    ]);
    addBlock('channel', 18729, [
      2,
      withAbsoluteTarget(18737),
      2,
      endInstruction,
    ]);
    addBlock('layer', 18737, [2, 4, 3, endInstruction]);
    addBlock('channel', 18747, [
      withAbsoluteTarget(18777),
      withAbsoluteTarget(18761),
      withAbsoluteTarget(18763),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18761, [2, 2, 1, 4, 3, 3, endInstruction, 2, 4, 3, 3, endInstruction]);
    addBlock('channel', 18790, [withAbsoluteTarget(18794), endInstruction]);
    addBlock('layer', 18794, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 18811, [
      2,
      withAbsoluteTarget(18820),
      withAbsoluteTarget(18828),
      endInstruction,
    ]);
    addBlock('layer', 18820, [4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 18838, [
      2,
      withAbsoluteTarget(18847),
      withAbsoluteTarget(18855),
      endInstruction,
    ]);
    addBlock('layer', 18847, [4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 18865, [
      2,
      withAbsoluteTarget(27036),
      withAbsoluteTarget(18880),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18880, [4, 3, endInstruction]);
    addBlock('channel', 18888, [
      withAbsoluteTarget(18901),
      withAbsoluteTarget(18907),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18901, [2, 3, endInstruction, 2, 4, 4, endInstruction]);
    addBlock('channel', 18918, [
      2,
      withAbsoluteTarget(18928),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 18928, [1, 4, 4, 4, jump(relativeReference(1, 18937))]);
    addBlock('channel', 18943, [
      withAbsoluteTarget(18953),
      withAbsoluteTarget(18955),
      withAbsoluteTarget(18967),
      endInstruction,
    ]);
    addBlock('layer', 18953, [
      2, 2,
      withAbsoluteTarget(27260, 4),
      4,
      jump(relativeReference(1, 18961)),
      2,
      withAbsoluteTarget(27228, 4),
      4,
      endInstruction,
    ]);
    addBlock('channel', 18978, [2, withAbsoluteTarget(18984), endInstruction]);
    addBlock('layer', 18984, [1, 4, 2, 3, 2, 3, jump(relativeReference(1, 18996))]);
    addBlock('channel', 19001, [
      withAbsoluteTarget(19012),
      withAbsoluteTarget(19250),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19012, [2, 2, 1, jump(relativeReference(1, 18996))]);
    addBlock('channel', 19020, [
      2,
      withAbsoluteTarget(19030),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19030, [1, 4, 4, 4, jump(relativeReference(1, 19039))]);
    addBlock('channel', 19045, [
      2,
      withAbsoluteTarget(19092),
      withAbsoluteTarget(19094),
      withAbsoluteTarget(19102),
      2, 2, 2, 1, 2,
      withAbsoluteTarget(72),
      1,
      withAbsoluteTarget(19115, 4, 2),
      withAbsoluteTarget(19118, 4, 2),
      2, 1, 2,
      { size: 2, references: [relativeReference(1, 19091)] },
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 19068)),
      endInstruction,
    ]);
    addBlock('layer', 19092, [
      2,
      withAbsoluteTarget(26804, 4),
      2,
      jump(relativeReference(1, 19030)),
      2, 3, 2, 1, 4, 3, 3, 1, 1,
      endInstruction,
    ]);
    addBlock('channel', 19123, [
      2,
      withAbsoluteTarget(19135),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19135, [3, endInstruction]);
    addBlock('channel', 19139, [2, withAbsoluteTarget(19145), endInstruction]);
    addBlock('layer', 19145, [
      withAbsoluteTarget(26844, 4),
      4, 3,
      jump(relativeReference(1, 19149)),
    ]);
    addBlock('channel', 19158, [
      2,
      withAbsoluteTarget(26924),
      withAbsoluteTarget(19167),
      endInstruction,
    ]);
    addBlock('layer', 19167, [4, 3, endInstruction]);
    addBlock('channel', 19175, [
      withAbsoluteTarget(16993),
      withAbsoluteTarget(19182),
      endInstruction,
    ]);
    addBlock('layer', 19182, [2, 3, endInstruction]);
    addBlock('channel', 19188, [
      withAbsoluteTarget(16993),
      withAbsoluteTarget(19195),
      endInstruction,
    ]);
    addBlock('layer', 19195, [2, 3, endInstruction]);
    addBlock('channel', 19201, [
      withAbsoluteTarget(19211),
      withAbsoluteTarget(19218),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 19211, [2, 4, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 19224, [
      2,
      withAbsoluteTarget(19234),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19234, [
      withAbsoluteTarget(27100, 4),
      1, 4, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(27260, 4),
      4,
      jump(relativeReference(1, 19256)),
    ]);
    addBlock('channel', 19262, [
      withAbsoluteTarget(21019),
      withAbsoluteTarget(21017),
      2, 2,
      endInstruction,
      withAbsoluteTarget(19289),
      withAbsoluteTarget(19280),
      endInstruction,
    ]);
    addBlock('layer', 19280, [
      2, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(26844, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 19303, [
      withAbsoluteTarget(19313),
      withAbsoluteTarget(19323),
      withAbsoluteTarget(19335),
      endInstruction,
    ]);
    addBlock('layer', 19313, [
      2, 4, 3,
      endInstruction,
      2, 3, 3, 3,
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 19341, [
      withAbsoluteTarget(19355),
      withAbsoluteTarget(19369),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19355, [2, 1, 4, 3, 3, endInstruction, 2, 3, 3, endInstruction]);
    addBlock('channel', 19378, [
      withAbsoluteTarget(19383),
      jump(relativeReference(1, 19347)),
    ]);
    addBlock('layer', 19383, [2, jump(relativeReference(1, 19355))]);
    addBlock('channel', 19388, [withAbsoluteTarget(19392), endInstruction]);
    addBlock('layer', 19392, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 19406, [
      withAbsoluteTarget(18473),
      withAbsoluteTarget(19419),
      withAbsoluteTarget(19421),
      withAbsoluteTarget(19443),
      endInstruction,
    ]);
    addBlock('layer', 19419, [
      2, 2, 2, 4, 3, 4, 3, 3,
      endInstruction,
      2, 1, 2, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 19459, [
      jump(relativeReference(1, 19409)),
      withAbsoluteTarget(19323),
      endInstruction,
      2,
      withAbsoluteTarget(19471),
      endInstruction,
    ]);
    addBlock('layer', 19471, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 19483, [
      2,
      withAbsoluteTarget(19493),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19493, [4, 3, endInstruction]);
    addBlock('channel', 19501, [
      withAbsoluteTarget(19508),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 19508, [2, 4, 3, 4, 3, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 19539, [withAbsoluteTarget(19543), endInstruction]);
    addBlock('layer', 19543, [2, 2, jump(relativeReference(1, 19510))]);
    addBlock('channel', 19549, [
      2,
      withAbsoluteTarget(19562),
      withAbsoluteTarget(27036),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19562, [3, endInstruction]);
    addBlock('channel', 19566, [2, withAbsoluteTarget(19572), endInstruction]);
    addBlock('layer', 19572, [4, 3, endInstruction]);
    addBlock('channel', 19580, [
      2,
      withAbsoluteTarget(19593),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19593, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 19605, [
      2,
      withAbsoluteTarget(19618),
      withAbsoluteTarget(27100),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19618, [3, jump(relativeReference(1, 19618))]);
    addBlock('channel', 19623, [withAbsoluteTarget(19627), endInstruction]);
    addBlock('layer', 19627, [
      2,
      withAbsoluteTarget(26956, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 19645, [withAbsoluteTarget(19649), endInstruction]);
    addBlock('layer', 19649, [2, jump(relativeReference(1, 19627))]);
    addBlock('channel', 19654, [
      2,
      withAbsoluteTarget(19667),
      withAbsoluteTarget(27132),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19667, [1, 4, 3, 3, jump(relativeReference(1, 19667))]);
    addBlock('channel', 19680, [2, withAbsoluteTarget(19686), endInstruction]);
    addBlock('layer', 19686, [
      1,
      withAbsoluteTarget(26876, 4),
      4, 3, 3, 1, 2, 1,
      withAbsoluteTarget(26876, 4),
      4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 19720, [2, withAbsoluteTarget(19726), endInstruction]);
    addBlock('layer', 19726, [4, 3, endInstruction]);
    addBlock('channel', 19734, [
      withAbsoluteTarget(19747),
      withAbsoluteTarget(18953),
      withAbsoluteTarget(18955),
      withAbsoluteTarget(18967),
      endInstruction,
    ]);
    addBlock('layer', 19747, [2, endInstruction]);
    addBlock('channel', 19750, [2, withAbsoluteTarget(19756), endInstruction]);
    addBlock('layer', 19756, [2, 4, jump(relativeReference(1, 19758))]);
    addBlock('channel', 19764, [
      withAbsoluteTarget(19789),
      withAbsoluteTarget(19771),
      endInstruction,
    ]);
    addBlock('layer', 19771, [
      2, 3, 3, 3, 3, 3,
      endInstruction,
      2, 2,
      jump(relativeReference(1, 19771)),
    ]);
    addBlock('channel', 19795, [
      withAbsoluteTarget(19771),
      endInstruction,
      withAbsoluteTarget(19824),
      withAbsoluteTarget(19806),
      endInstruction,
    ]);
    addBlock('layer', 19806, [
      2, 3, 3, 3, 3, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 19806)),
    ]);
    addBlock('channel', 19828, [
      withAbsoluteTarget(19847),
      withAbsoluteTarget(19835),
      endInstruction,
    ]);
    addBlock('layer', 19835, [
      2, 3, 3, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 19835)),
    ]);
    addBlock('channel', 19851, [
      withAbsoluteTarget(19868),
      withAbsoluteTarget(19858),
      endInstruction,
    ]);
    addBlock('layer', 19858, [2, 4, 3, endInstruction, 2, 2, 3, endInstruction]);
    addBlock('channel', 19876, [
      withAbsoluteTarget(19883),
      withAbsoluteTarget(19899),
      endInstruction,
    ]);
    addBlock('layer', 19883, [
      2,
      withAbsoluteTarget(26972, 4),
      2, 3, 3, 1,
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 19905, [withAbsoluteTarget(19911), 2, endInstruction]);
    addBlock('layer', 19911, [2, 3, endInstruction]);
    addBlock('channel', 19917, [
      2,
      withAbsoluteTarget(19930),
      withAbsoluteTarget(19932),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19930, [2, 4, jump(relativeReference(1, 19932))]);
    addBlock('channel', 19938, [
      withAbsoluteTarget(19971),
      withAbsoluteTarget(19955),
      withAbsoluteTarget(19957),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19955, [2, 2, 4, 3, 4, endInstruction, 2, 4, 4, endInstruction]);
    addBlock('channel', 19982, [
      withAbsoluteTarget(19999),
      withAbsoluteTarget(19957),
      withAbsoluteTarget(20087),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 19999, [2, jump(relativeReference(1, 19971))]);
    addBlock('channel', 20003, [
      withAbsoluteTarget(20026),
      withAbsoluteTarget(20020),
      withAbsoluteTarget(20022),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20020, [
      2, 2,
      jump(relativeReference(1, 19959)),
      2,
      jump(relativeReference(1, 19971)),
    ]);
    addBlock('channel', 20030, [
      withAbsoluteTarget(20039),
      withAbsoluteTarget(20037),
      endInstruction,
    ]);
    addBlock('layer', 20037, [
      2, 2,
      withAbsoluteTarget(26956, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 20057, [
      withAbsoluteTarget(20085),
      withAbsoluteTarget(20087),
      withAbsoluteTarget(20070),
      withAbsoluteTarget(20072),
      endInstruction,
    ]);
    addBlock('layer', 20070, [2, 2, 4, 3, 3, endInstruction, 2, 2, 1, 4, 3, 4, endInstruction]);
    addBlock('channel', 20102, [
      withAbsoluteTarget(20070),
      withAbsoluteTarget(20072),
      endInstruction,
      withAbsoluteTarget(20116),
      withAbsoluteTarget(20126),
      endInstruction,
    ]);
    addBlock('layer', 20116, [2, 4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 20136, [
      2,
      withAbsoluteTarget(20151),
      withAbsoluteTarget(20149),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20149, [2, 4, endInstruction]);
    addBlock('channel', 20156, [
      2,
      withAbsoluteTarget(20166),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20166, [4, 3, endInstruction]);
    addBlock('channel', 20174, [
      2,
      withAbsoluteTarget(20184),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20184, [4, 3, endInstruction]);
    addBlock('channel', 20192, [
      withAbsoluteTarget(20212),
      withAbsoluteTarget(20202),
      withAbsoluteTarget(20217),
      endInstruction,
    ]);
    addBlock('layer', 20202, [
      2, 4, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 20202)),
    ]);
    addBlock('layer', 20217, [2, 4, 3, endInstruction]);
    addBlock('channel', 20227, [
      2,
      withAbsoluteTarget(20236),
      withAbsoluteTarget(26924),
      endInstruction,
    ]);
    addBlock('layer', 20236, [4, 3, 3, endInstruction]);
    addBlock('channel', 20247, [
      2,
      withAbsoluteTarget(20256),
      withAbsoluteTarget(26828),
      endInstruction,
    ]);
    addBlock('layer', 20256, [4, 3, endInstruction]);
    addBlock('channel', 20264, [
      2,
      withAbsoluteTarget(20274),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20274, [
      withAbsoluteTarget(27180, 4),
      4,
      jump(relativeReference(1, 20278)),
    ]);
    addBlock('channel', 20284, [
      withAbsoluteTarget(20292),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20292, [2, 4, 3, endInstruction]);
    addBlock('channel', 20302, [
      withAbsoluteTarget(20309),
      withAbsoluteTarget(20311),
      endInstruction,
    ]);
    addBlock('layer', 20309, [2, 2, 3, endInstruction]);
    addBlock('channel', 20317, [
      2,
      withAbsoluteTarget(20330),
      withAbsoluteTarget(20328),
      2,
      endInstruction,
    ]);
    addBlock('layer', 20328, [2, 3, endInstruction]);
    addBlock('channel', 20334, [
      2,
      withAbsoluteTarget(20347),
      withAbsoluteTarget(20345),
      2,
      endInstruction,
    ]);
    addBlock('layer', 20345, [2, 3, endInstruction]);
    addBlock('channel', 20351, [
      2,
      withAbsoluteTarget(20362),
      withAbsoluteTarget(20360),
      endInstruction,
    ]);
    addBlock('layer', 20360, [2, 4, 3, endInstruction]);
    addBlock('channel', 20370, [2, withAbsoluteTarget(20376), endInstruction]);
    addBlock('layer', 20376, [
      3, 3, 3, 3, 3, 3, 3,
      jump(relativeReference(1, 20376)),
    ]);
    addBlock('channel', 20399, [
      2,
      withAbsoluteTarget(13851),
      endInstruction,
      2,
      withAbsoluteTarget(20411),
      endInstruction,
    ]);
    addBlock('layer', 20411, [4, 3, endInstruction]);
    addBlock('channel', 20419, [
      withAbsoluteTarget(20446),
      withAbsoluteTarget(20433),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20433, [2, 4, 3, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 20456, [
      2,
      withAbsoluteTarget(20466),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20466, [
      withAbsoluteTarget(27180, 4),
      3,
      jump(relativeReference(1, 20470)),
    ]);
    addBlock('channel', 20475, [
      withAbsoluteTarget(20488),
      withAbsoluteTarget(20486),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20486, [
      2, 2,
      withAbsoluteTarget(27180, 4),
      3,
      jump(relativeReference(1, 20494)),
    ]);
    addBlock('channel', 20499, [2, withAbsoluteTarget(20505), endInstruction]);
    addBlock('layer', 20505, [4, 3, endInstruction]);
    addBlock('channel', 20513, [2, withAbsoluteTarget(20519), endInstruction]);
    addBlock('layer', 20519, [4, 3, endInstruction]);
    addBlock('channel', 20527, [2, withAbsoluteTarget(20533), endInstruction]);
    addBlock('layer', 20533, [4, 3, endInstruction]);
    addBlock('channel', 20541, [
      2,
      withAbsoluteTarget(20551),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20551, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 20565, [
      withAbsoluteTarget(20572),
      withAbsoluteTarget(20574),
      endInstruction,
    ]);
    addBlock('layer', 20572, [2, 2, 3, endInstruction]);
    addBlock('channel', 20580, [
      2,
      withAbsoluteTarget(20590),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20590, [3, endInstruction]);
    addBlock('channel', 20594, [
      2,
      withAbsoluteTarget(20611),
      withAbsoluteTarget(20609),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20609, [2, 4, jump(relativeReference(1, 20611))]);
    addBlock('channel', 20617, [
      withAbsoluteTarget(20629),
      withAbsoluteTarget(20627),
      withAbsoluteTarget(20643),
      endInstruction,
    ]);
    addBlock('layer', 20627, [
      2, 2,
      withAbsoluteTarget(26988, 4),
      4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(26988, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 20657, [2, withAbsoluteTarget(20663), endInstruction]);
    addBlock('layer', 20663, [4, 3, 3, endInstruction]);
    addBlock('channel', 20674, [
      withAbsoluteTarget(20691),
      withAbsoluteTarget(17700),
      withAbsoluteTarget(17714),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20691, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 20705, [
      withAbsoluteTarget(20691),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(20728),
      withAbsoluteTarget(20726),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20726, [2, 4, 4, endInstruction]);
    addBlock('channel', 20737, [
      2,
      withAbsoluteTarget(20747),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20747, [4, jump(relativeReference(1, 20747))]);
    addBlock('channel', 20753, [
      2,
      withAbsoluteTarget(20763),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20763, [4, jump(relativeReference(1, 20763))]);
    addBlock('channel', 20769, [2, withAbsoluteTarget(20775), endInstruction]);
    addBlock('layer', 20775, [4, jump(relativeReference(1, 20775))]);
    addBlock('channel', 20781, [
      withAbsoluteTarget(17887),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(20802),
      withAbsoluteTarget(20804),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20802, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 20815, [
      withAbsoluteTarget(20832),
      withAbsoluteTarget(20822),
      endInstruction,
    ]);
    addBlock('layer', 20822, [
      2, 4, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 20822)),
    ]);
    addBlock('channel', 20836, [
      withAbsoluteTarget(20844),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20844, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 20858, [
      withAbsoluteTarget(20872),
      withAbsoluteTarget(16779),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20872, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 20886, [2, withAbsoluteTarget(20892), endInstruction]);
    addBlock('layer', 20892, [
      2, 3, 3, 3, 1,
      withAbsoluteTarget(27004, 4),
      3, 3, 3, 3,
      jump(relativeReference(1, 20908)),
    ]);
    addBlock('channel', 20922, [2, withAbsoluteTarget(20928), endInstruction]);
    addBlock('layer', 20928, [3, endInstruction]);
    addBlock('channel', 20932, [
      withAbsoluteTarget(20939),
      withAbsoluteTarget(20953),
      endInstruction,
    ]);
    addBlock('layer', 20939, [
      2, 2,
      withAbsoluteTarget(27260, 4),
      4,
      jump(relativeReference(1, 20947)),
      2,
      jump(relativeReference(1, 20941)),
    ]);
    addBlock('channel', 20957, [2, withAbsoluteTarget(20963), endInstruction]);
    addBlock('layer', 20963, [4, 3, endInstruction]);
    addBlock('channel', 20971, [
      withAbsoluteTarget(20982),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 20982, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 20996, [
      withAbsoluteTarget(17153),
      endInstruction,
      withAbsoluteTarget(21019),
      withAbsoluteTarget(21017),
      withAbsoluteTarget(21030),
      withAbsoluteTarget(21032),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21017, [2, 2, 4, 4, endInstruction, 2, 2, 4, endInstruction]);
    addBlock('channel', 21039, [
      2,
      withAbsoluteTarget(21050),
      withAbsoluteTarget(21052),
      2,
      endInstruction,
    ]);
    addBlock('layer', 21050, [2, 4, jump(relativeReference(1, 21052))]);
    addBlock('channel', 21058, [
      2,
      withAbsoluteTarget(21067),
      withAbsoluteTarget(27004),
      endInstruction,
    ]);
    addBlock('layer', 21067, [3, 3, 3, 3, jump(relativeReference(1, 21067))]);
    addBlock('channel', 21081, [
      withAbsoluteTarget(17700),
      withAbsoluteTarget(17714),
      2, 2,
      endInstruction,
      withAbsoluteTarget(21111),
      withAbsoluteTarget(21109),
      withAbsoluteTarget(21126),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21109, [
      2, 2, 1, 4, 3, 4,
      endInstruction,
      2, 2,
      jump(relativeReference(1, 21113)),
    ]);
    addBlock('channel', 21132, [
      withAbsoluteTarget(21146),
      withAbsoluteTarget(21158),
      withAbsoluteTarget(21160),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21146, [
      2,
      withAbsoluteTarget(27260, 4),
      4,
      jump(relativeReference(1, 21152)),
      2, 2,
      jump(relativeReference(1, 21148)),
    ]);
    addBlock('channel', 21164, [
      withAbsoluteTarget(21180),
      withAbsoluteTarget(21188),
      withAbsoluteTarget(21178),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21178, [
      2, 2, 4,
      jump(relativeReference(1, 21182)),
      2, 4,
      jump(relativeReference(1, 21190)),
    ]);
    addBlock('channel', 21196, [2, withAbsoluteTarget(21202), endInstruction]);
    addBlock('layer', 21202, [2, 4, endInstruction]);
    addBlock('channel', 21209, [
      withAbsoluteTarget(16314),
      withAbsoluteTarget(20872),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
      withAbsoluteTarget(16248),
      withAbsoluteTarget(16396),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
      withAbsoluteTarget(16513),
      withAbsoluteTarget(21244),
      endInstruction,
    ]);
    addBlock('layer', 21244, [2, 3, endInstruction]);
    addBlock('channel', 21250, [
      withAbsoluteTarget(21257),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 21257, [2, 3, endInstruction]);
    addBlock('channel', 21263, [
      withAbsoluteTarget(21270),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 21270, [2, 3, endInstruction]);
    addBlock('channel', 21276, [withAbsoluteTarget(21280), endInstruction]);
    addBlock('layer', 21280, [2, 4, 3, endInstruction]);
    addBlock('channel', 21290, [
      withAbsoluteTarget(21301),
      withAbsoluteTarget(21308),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21301, [2, 4, endInstruction, 2, 1, 4, 3, 4, endInstruction]);
    addBlock('channel', 21323, [withAbsoluteTarget(21327), endInstruction]);
    addBlock('layer', 21327, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 21341, [
      withAbsoluteTarget(21349),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21349, [2, 1, 2, 4, 3, 3, endInstruction]);
    addBlock('channel', 21365, [
      withAbsoluteTarget(15002),
      withAbsoluteTarget(14690),
      withAbsoluteTarget(18473),
      endInstruction,
      withAbsoluteTarget(14919),
      withAbsoluteTarget(14690),
      withAbsoluteTarget(18473),
      endInstruction,
      withAbsoluteTarget(21389),
      endInstruction,
    ]);
    addBlock('layer', 21389, [
      2,
      withAbsoluteTarget(26804, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 21399, [
      2,
      withAbsoluteTarget(21407),
      2,
      endInstruction,
    ]);
    addBlock('layer', 21407, [4, 4, endInstruction]);
    addBlock('channel', 21416, [
      withAbsoluteTarget(21427),
      withAbsoluteTarget(18473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21427, [2, 3, endInstruction]);
    addBlock('channel', 21433, [
      withAbsoluteTarget(21440),
      withAbsoluteTarget(21427),
      endInstruction,
    ]);
    addBlock('layer', 21440, [2, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 21458, [
      withAbsoluteTarget(21440),
      endInstruction,
      withAbsoluteTarget(13900),
      withAbsoluteTarget(21427),
      endInstruction,
      withAbsoluteTarget(16928),
      withAbsoluteTarget(21476),
      endInstruction,
    ]);
    addBlock('layer', 21476, [2, 3, endInstruction]);
    addBlock('channel', 21482, [
      2,
      withAbsoluteTarget(20904),
      endInstruction,
      withAbsoluteTarget(20488),
      withAbsoluteTarget(21499),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21499, [2, 4, jump(relativeReference(1, 21501))]);
    addBlock('channel', 21507, [
      2, 1, 2,
      withAbsoluteTarget(21527, 4, 2),
      withAbsoluteTarget(21532),
      withAbsoluteTarget(21529, 4, 2),
      withAbsoluteTarget(21527),
      endInstruction,
    ]);
    addBlock('layer', 21527, [4, endInstruction]);
    addBlock('array', 21532, [{ size: 39, next: false }]);
    addBlock('channel', 21571, [
      withAbsoluteTarget(16928),
      withAbsoluteTarget(16916),
      endInstruction,
      withAbsoluteTarget(17226),
      withAbsoluteTarget(17228),
      endInstruction,
      withAbsoluteTarget(21592),
      withAbsoluteTarget(21600),
      endInstruction,
    ]);
    addBlock('layer', 21592, [2, 2, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 21606, [2, withAbsoluteTarget(21612), endInstruction]);
    addBlock('layer', 21612, [3, 3, 3, jump(relativeReference(1, 21612))]);
    addBlock('channel', 21623, [withAbsoluteTarget(21627), endInstruction]);
    addBlock('layer', 21627, [2, 3, endInstruction]);
    addBlock('channel', 21633, [
      withAbsoluteTarget(21640),
      withAbsoluteTarget(16513),
      endInstruction,
    ]);
    addBlock('layer', 21640, [2, 2, 3, endInstruction]);
    addBlock('channel', 21648, [
      withAbsoluteTarget(21662),
      withAbsoluteTarget(21664),
      withAbsoluteTarget(21678),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21662, [
      2, 2, 1, 4, 3, 3,
      endInstruction,
      2, 2,
      jump(relativeReference(1, 21666)),
    ]);
    addBlock('channel', 21684, [
      withAbsoluteTarget(21701),
      withAbsoluteTarget(21703),
      withAbsoluteTarget(21737),
      withAbsoluteTarget(21739),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21701, [
      2, 2, 2, 4, 4, 1, 4, 3, 3, 1, 1, 4, 4,
      endInstruction,
      2, 2, 2, 4, 4, 1, 4, 3, 3, 1, 1, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 21773, [
      withAbsoluteTarget(21787),
      withAbsoluteTarget(21789),
      withAbsoluteTarget(21795),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21787, [
      2, 2, 2,
      jump(relativeReference(1, 21715)),
      2, 2,
      jump(relativeReference(1, 21751)),
    ]);
    addBlock('channel', 21801, [2, withAbsoluteTarget(21807), endInstruction]);
    addBlock('layer', 21807, [4, 3, endInstruction]);
    addBlock('channel', 21815, [
      withAbsoluteTarget(21822),
      withAbsoluteTarget(16513),
      endInstruction,
    ]);
    addBlock('layer', 21822, [2, 4, 3, endInstruction]);
    addBlock('channel', 21832, [
      2,
      withAbsoluteTarget(21841),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 21841, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 21853, [
      2,
      withAbsoluteTarget(21862),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 21862, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 21874, [2, withAbsoluteTarget(21880), endInstruction]);
    addBlock('layer', 21880, [3, endInstruction]);
    addBlock('channel', 21884, [
      withAbsoluteTarget(21891),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 21891, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 21905, [
      withAbsoluteTarget(21912),
      withAbsoluteTarget(18473),
      endInstruction,
    ]);
    addBlock('layer', 21912, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 21926, [
      withAbsoluteTarget(21934),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21934, [2, 2, 3, 3, endInstruction]);
    addBlock('channel', 21945, [
      withAbsoluteTarget(21953),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21953, [2, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 21970, [2, withAbsoluteTarget(21976), endInstruction]);
    addBlock('layer', 21976, [4, 3, endInstruction]);
    addBlock('channel', 21984, [withAbsoluteTarget(21988), endInstruction]);
    addBlock('layer', 21988, [2, 2, 3, endInstruction]);
    addBlock('channel', 21996, [
      withAbsoluteTarget(22003),
      withAbsoluteTarget(22005),
      endInstruction,
    ]);
    addBlock('layer', 22003, [2, 2, 2, 3, endInstruction]);
    addBlock('channel', 22013, [
      withAbsoluteTarget(22020),
      withAbsoluteTarget(22022),
      endInstruction,
    ]);
    addBlock('layer', 22020, [2, 2, 1, 4, 3, 4, endInstruction]);
    addBlock('channel', 22037, [
      withAbsoluteTarget(22044),
      withAbsoluteTarget(22054),
      endInstruction,
    ]);
    addBlock('layer', 22044, [2, 4, 3, endInstruction, 2, 2, 2, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 22076, [
      withAbsoluteTarget(22083),
      withAbsoluteTarget(22087),
      endInstruction,
    ]);
    addBlock('layer', 22083, [
      2,
      jump(relativeReference(1, 22089)),
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 22095, [2, withAbsoluteTarget(22101), endInstruction]);
    addBlock('layer', 22101, [3, endInstruction]);
    addBlock('channel', 22105, [
      2,
      withAbsoluteTarget(22133),
      2,
      withAbsoluteTarget(22134, 4, 2),
      withAbsoluteTarget(22127, 4, 2),
      2,
      withAbsoluteTarget(22133, 4, 2),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 22110)),
    ]);
    addBlock('layer', 22133, [3, jump(relativeReference(1, 22133))]);
    addBlock('channel', 22138, [
      2,
      withAbsoluteTarget(22148),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 22148, [
      withAbsoluteTarget(27180, 4),
      4,
      jump(relativeReference(1, 22152)),
    ]);
    addBlock('channel', 22158, [
      withAbsoluteTarget(22166),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 22166, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 22178, [
      withAbsoluteTarget(22186),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 22186, [2, 3, endInstruction]);
    addBlock('channel', 22192, [endInstruction]);
    addBlock('channel', 24818, [
      withAbsoluteTarget(24882, 4, 2),
      withAbsoluteTarget(24850, 4, 2),
      2,
      withAbsoluteTarget(24878, 4, 2),
      withAbsoluteTarget(24881),
      1,
      { size: 2, references: [relativeReference(1, 24843)] },
      withAbsoluteTarget(24881),
      jump(relativeReference(1, 24854)),
      withAbsoluteTarget(24881),
      2, 1, 2,
      { size: 2, references: [relativeReference(1, 24854)] },
      1, 2, 2,
      withAbsoluteTarget(24941),
      withAbsoluteTarget(24877, 4, 2),
      1,
      withAbsoluteTarget(24945),
      withAbsoluteTarget(24879, 4, 2),
      withAbsoluteTarget(24877),
      endInstruction,
    ]);
    addBlock('layer', 24877, [3, endInstruction]);
    addBlock('channel', 24881, [
      2,
      endInstruction,
      1, 2,
      withAbsoluteTarget(24878, 4, 2),
      1,
      jump(relativeReference(1, 24858)),
    ]);
    addBlock('channel', 24925, [
      withAbsoluteTarget(24941),
      withAbsoluteTarget(24859),
      withAbsoluteTarget(24945),
      withAbsoluteTarget(24867),
      2,
      jump(relativeReference(1, 24818)),
    ]);
    addBlock('array', 24941, [{ size: 4, next: false }, { size: 4, next: false }]);
    addBlock('channel', 24949, [
      withAbsoluteTarget(24983),
      withAbsoluteTarget(24859),
      withAbsoluteTarget(24985),
      withAbsoluteTarget(24867),
      2,
      jump(relativeReference(1, 24884)),
    ]);
    addBlock('array', 24983, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 24987, [
      withAbsoluteTarget(25021),
      withAbsoluteTarget(24859),
      withAbsoluteTarget(25023),
      withAbsoluteTarget(24867),
      2,
      jump(relativeReference(1, 24884)),
    ]);
    addBlock('array', 25021, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 25066, [
      withAbsoluteTarget(25083),
      withAbsoluteTarget(24859),
      withAbsoluteTarget(25086),
      withAbsoluteTarget(24867),
      2,
      jump(absoluteReference(1, 24818)),
    ]);
    addBlock('array', 25083, [{ size: 3, next: false }, { size: 3, next: false }]);
    addBlock('channel', 25133, [
      withAbsoluteTarget(25150),
      withAbsoluteTarget(24859),
      withAbsoluteTarget(25152),
      withAbsoluteTarget(24867),
      2,
      jump(absoluteReference(1, 24884)),
    ]);
    addBlock('array', 25150, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 25199, [
      withAbsoluteTarget(25216),
      withAbsoluteTarget(24859),
      withAbsoluteTarget(25218),
      withAbsoluteTarget(24867),
      2,
      jump(absoluteReference(1, 24884)),
    ]);
    addBlock('array', 25216, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 25294, [
      1, 2, 1, 2,
      withAbsoluteTarget(25320),
      withAbsoluteTarget(25791, 4, 2),
      2,
      withAbsoluteTarget(25322),
      withAbsoluteTarget(25793, 4, 2),
      withAbsoluteTarget(25791),
      endInstruction,
    ]);
    addBlock('array', 25320, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 25519, [
      withAbsoluteTarget(25536),
      withAbsoluteTarget(24859),
      withAbsoluteTarget(25539),
      withAbsoluteTarget(24867),
      2,
      jump(absoluteReference(1, 24818)),
    ]);
    addBlock('array', 25536, [{ size: 3, next: false }, { size: 3, next: false }]);
    addBlock('channel', 25652, [
      withAbsoluteTarget(25669),
      withAbsoluteTarget(24859),
      withAbsoluteTarget(25671),
      withAbsoluteTarget(24867),
      2,
      jump(absoluteReference(1, 24884)),
    ]);
    addBlock('array', 25669, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('layer', 25791, [3, 2, endInstruction]);
    addBlock('envelope', 26072, [{ size: 16, next: false }]);
    addBlock('envelope', 26668, [
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 32, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 32, next: false },
      { size: 8, next: false },
      { size: 8, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 32, next: false },
      { size: 32, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 32, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 32, next: false },
      { size: 8, next: false },
    ]);
  }),
  'entries': {
    'NA_SE_EN_DODO_J_WALK': 13636,
    'NA_SE_EN_DODO_J_CRY': 13653,
    'NA_SE_EN_DODO_J_FIRE': 13663,
    'NA_SE_EN_DODO_J_DAMAGE': 13675,
    'NA_SE_EN_DODO_J_DEAD': 13699,
    'NA_SE_EN_DODO_K_CRY': 13728,
    'NA_SE_EN_DODO_K_DAMAGE': 15940,
    'NA_SE_EN_DODO_K_DEAD': 15742,
    'NA_SE_EN_DODO_K_WALK': 13750,
    'NA_SE_EN_DODO_K_FIRE': 13774,
    'NA_SE_EN_GOMA_WALK': 13914,
    'NA_SE_EN_GOMA_HIGH': 14111,
    'NA_SE_EN_GOMA_CLIM': 13933,
    'NA_SE_EN_GOMA_DOWN': 13801,
    'NA_SE_EN_GOMA_CRY1': 14331,
    'NA_SE_EN_GOMA_CRY2': 14409,
    'NA_SE_EN_GOMA_DAM1': 14364,
    'NA_SE_EN_GOMA_DAM2': 14130,
    'NA_SE_EN_GOMA_DEAD': 15999,
    'NA_SE_EN_GOMA_UNARI': 13952,
    'NA_SE_EN_GOMA_BJR_EGG1': 14183,
    'NA_SE_EN_GOMA_BJR_EGG2': 13791,
    'NA_SE_EN_GOMA_BJR_WALK': 13975,
    'NA_SE_EN_GOMA_BJR_CRY': 13989,
    'NA_SE_EN_GOMA_BJR_DAM1': 14003,
    'NA_SE_EN_GOMA_BJR_DAM2': 14034,
    'NA_SE_EN_GOMA_BJR_DEAD': 14073,
    'NA_SE_EN_GOMA_DEMO_EYE': 15720,
    'NA_SE_EN_GOMA_LAST': 16190,
    'NA_SE_EN_GOMA_UNARI2': 16427,
    'NA_SE_EN_GOMA_FAINT': 18694,
    'NA_SE_EN_GOMA_BJR_FREEZE': 19483,
    'NA_SE_EN_DODO_M_CRY': 14272,
    'NA_SE_EN_DODO_M_DEAD': 14307,
    'NA_SE_EN_DODO_M_MOVE': 14424,
    'NA_SE_EN_DODO_M_DOWN': 14434,
    'NA_SE_EN_DODO_M_UP': 14498,
    'NA_SE_EN_GANON_THROW_MASIC': 21571,
    'NA_SE_EN_DODO_M_EAT': 14535,
    'NA_SE_EN_GANON_DD_THUNDER': 21578,
    'NA_SE_EN_RIZA_ONGND': 14777,
    'NA_SE_EN_RIZA_CRY': 16448,
    'NA_SE_EN_RIZA_ATTACK': 16481,
    'NA_SE_EN_RIZA_DAMAGE': 14572,
    'NA_SE_EN_RIZA_WARAU': 14614,
    'NA_SE_EN_RIZA_DEAD': 14628,
    'NA_SE_EN_RIZA_WALK': 14765,
    'NA_SE_EN_RIZA_JUMP': 14792,
    'NA_SE_EN_STALKID_WALK': 21623,
    'NA_SE_EN_STALKID_ATTACK': 21633,
    'NA_SE_EN_STALKID_DAMAGE': 14699,
    'NA_SE_EN_STALKID_DEAD': 14752,
    'NA_SE_EN_FLOORMASTER_SLIDING': 19750,
    'NA_SE_EN_TEKU_WALK_WATER': 20527,
    'NA_SE_EN_LIGHT_ARROW_HIT': 21341,
    'NA_SE_EN_TUBOOCK_FLY': 21482,
    'NA_SE_EN_STAL_WARAU': 14559,
    'NA_SE_EN_STAL_SAKEBI': 14960,
    'NA_SE_EN_STAL_DAMAGE': 14670,
    'NA_SE_EN_STAL_DEAD': 14708,
    'NA_SE_EN_WOLFOS_APPEAR': 21801,
    'NA_SE_EN_STAL_WALK': 14545,
    'NA_SE_EN_WOLFOS_CRY': 21874,
    'NA_SE_EN_WOLFOS_ATTACK': 21815,
    'NA_SE_EN_FFLY_ATTACK': 14235,
    'NA_SE_EN_FFLY_FLY': 14251,
    'NA_SE_EN_FFLY_DEAD': 15364,
    'NA_SE_EN_WOLFOS_DAMAGE': 21832,
    'NA_SE_EN_AMOS_WALK': 14846,
    'NA_SE_EN_AMOS_WAVE': 14860,
    'NA_SE_EN_AMOS_DEAD': 14912,
    'NA_SE_EN_AMOS_DAMAGE': 14995,
    'NA_SE_EN_AMOS_VOICE': 14937,
    'NA_SE_EN_SHELL_MOUTH': 21585,
    'NA_SE_EN_SHELL_DEAD': 15275,
    'NA_SE_EN_WOLFOS_DEAD': 21853,
    'NA_SE_EN_DODO_K_COLI': 15016,
    'NA_SE_EN_DODO_K_COLI2': 15061,
    'NA_SE_EN_DODO_K_ROLL': 15092,
    'NA_SE_EN_DODO_K_BREATH': 15113,
    'NA_SE_EN_DODO_K_DRINK': 15139,
    'NA_SE_EN_DODO_K_DOWN': 15156,
    'NA_SE_EN_DODO_K_OTAKEBI': 15677,
    'NA_SE_EN_DODO_K_END': 15823,
    'NA_SE_EN_DODO_K_LAST': 15872,
    'NA_SE_EN_DODO_K_LAVA': 15895,
    'NA_SE_EN_GANON_FLOAT': 16898,
    'NA_SE_EN_GANON_DARKWAVE_M': 21488,
    'NA_SE_EN_DODO_J_BREATH': 15184,
    'NA_SE_EN_DODO_J_TAIL': 16525,
    'NA_SE_EN_WOLFOS_WALK': 21276,
    'NA_SE_EN_DODO_J_EAT': 14535,
    'NA_SE_EN_DEKU_MOUTH': 15196,
    'NA_SE_EN_DEKU_ATTACK': 15206,
    'NA_SE_EN_DEKU_DAMAGE': 15222,
    'NA_SE_EN_DEKU_DEAD': 15246,
    'NA_SE_EN_DEKU_JR_MOUTH': 15293,
    'NA_SE_EN_DEKU_JR_ATTACK': 15303,
    'NA_SE_EN_DEKU_JR_DEAD': 15319,
    'NA_SE_EN_DEKU_SCRAPE': 15347,
    'NA_SE_EN_TAIL_FLY': 15388,
    'NA_SE_EN_TAIL_CRY': 15404,
    'NA_SE_EN_TAIL_DEAD': 15418,
    'NA_SE_EN_GANON_SPARK': 16886,
    'NA_SE_EN_STALTU_DOWN': 15473,
    'NA_SE_EN_STALTU_UP': 15446,
    'NA_SE_EN_STALTU_LAUGH': 15500,
    'NA_SE_EN_STALTU_DAMAGE': 16336,
    'NA_SE_EN_STAL_JUMP': 15979,
    'NA_SE_EN_TEKU_DAMAGE': 16211,
    'NA_SE_EN_TEKU_DEAD': 16238,
    'NA_SE_EN_TEKU_WALK': 15519,
    'NA_SE_EN_PO_KANTERA': 15529,
    'NA_SE_EN_PO_FLY': 15548,
    'NA_SE_EN_PO_AWAY': 15567,
    'NA_SE_EN_PO_APPEAR': 15606,
    'NA_SE_EN_PO_DISAPPEAR': 15584,
    'NA_SE_EN_PO_DAMAGE': 15625,
    'NA_SE_EN_PO_DEAD': 15651,
    'NA_SE_EN_PO_DEAD2': 16547,
    'NA_SE_EN_EXTINCT': 16410,
    'NA_SE_EN_GOLON_LAND_BIG': 13842,
    'NA_SE_EN_RIZA_DOWN': 13865,
    'NA_SE_EN_DODO_M_GND': 13896,
    'NA_SE_EN_NUTS_UP': 16079,
    'NA_SE_EN_NUTS_DOWN': 16098,
    'NA_SE_EN_NUTS_THROW': 16117,
    'NA_SE_EN_NUTS_WALK': 16133,
    'NA_SE_EN_NUTS_DAMAGE': 16146,
    'NA_SE_EN_NUTS_DEAD': 16169,
    'NA_SE_EN_NUTS_FAINT': 18790,
    'NA_SE_EN_PO_BIG_GET': 19459,
    'NA_SE_EN_STALTU_ROLL': 16364,
    'NA_SE_EN_STALWALL_DEAD': 16385,
    'NA_SE_EN_PO_SISTER_DEAD': 19406,
    'NA_SE_EN_BARI_SPLIT': 19539,
    'NA_SE_EN_TEKU_REVERSE': 20789,
    'NA_SE_EN_VALVAISA_LAND2': 13801,
    'NA_SE_EN_TEKU_LAND_WATER': 17386,
    'NA_SE_EN_LAST_DAMAGE': 18729,
    'NA_SE_EN_STALWALL_ROLL': 18811,
    'NA_SE_EN_STALWALL_DASH': 18838,
    'NA_SE_EN_TEKU_JUMP_WATER': 20499,
    'NA_SE_EN_TEKU_LAND_WATER2': 20513,
    'NA_SE_EN_FALL_AIM': 16568,
    'NA_SE_EN_FALL_UP': 16584,
    'NA_SE_EN_FALL_CATCH': 20617,
    'NA_SE_EN_FALL_LAND': 14183,
    'NA_SE_EN_FALL_WALK': 16603,
    'NA_SE_EN_FALL_DAMAGE': 16619,
    'NA_SE_EN_FALL_DEAD': 16644,
    'NA_SE_EN_KAICHO_FLUTTER': 21970,
    'NA_SE_EN_BIRI_FLY': 16669,
    'NA_SE_EN_BIRI_JUMP': 16690,
    'NA_SE_EN_BIRI_SPARK': 16733,
    'NA_SE_EN_BIRI_DEAD': 16772,
    'NA_SE_EN_BIRI_BUBLE': 16828,
    'NA_SE_EN_BARI_ROLL': 19465,
    'NA_SE_EN_GOMA_JR_FREEZE': 19483,
    'NA_SE_EN_BARI_DEAD': 19501,
    'NA_SE_EN_GANON_FIRE': 16950,
    'NA_SE_EN_FANTOM_TRANSFORM': 16847,
    'NA_SE_EN_FANTOM_THUNDER': 16873,
    'NA_SE_EN_FANTOM_SPARK': 16886,
    'NA_SE_EN_FANTOM_FLOAT': 16898,
    'NA_SE_EN_FANTOM_MASIC1': 16910,
    'NA_SE_EN_FANTOM_MASIC2': 16922,
    'NA_SE_EN_FANTOM_FIRE': 16950,
    'NA_SE_EN_FANTOM_HIT_THUNDER': 16989,
    'NA_SE_EN_FANTOM_ATTACK': 17000,
    'NA_SE_EN_FANTOM_STICK': 17016,
    'NA_SE_EN_FANTOM_EYE': 17051,
    'NA_SE_EN_FANTOM_LAST': 17088,
    'NA_SE_EN_FANTOM_THUNDER_GND': 17074,
    'NA_SE_EN_FANTOM_DAMAGE': 17141,
    'NA_SE_EN_FANTOM_DEAD': 17196,
    'NA_SE_EN_FANTOM_LAUGH': 17272,
    'NA_SE_EN_FANTOM_DAMAGE2': 17246,
    'NA_SE_EN_FANTOM_VOICE': 16934,
    'NA_SE_EN_KAICHO_DAMAGE': 21884,
    'NA_SE_EN_GANON_ATTACK_DEMO': 19045,
    'NA_SE_EN_GANON_FIRE_DEMO': 19734,
    'NA_SE_EN_KAICHO_CRY': 21926,
    'NA_SE_EN_KAICHO_ATTACK': 21945,
    'NA_SE_EN_MORIBLIN_WALK': 17285,
    'NA_SE_EN_MORIBLIN_SLIDE': 17319,
    'NA_SE_EN_MORIBLIN_ATTACK': 17499,
    'NA_SE_EN_MORIBLIN_VOICE': 17516,
    'NA_SE_EN_MORIBLIN_SPEAR_AT': 17544,
    'NA_SE_EN_MORIBLIN_SPEAR_NORM': 17532,
    'NA_SE_EN_MORIBLIN_DEAD': 17586,
    'NA_SE_EN_MORIBLIN_DASH': 17302,
    'NA_SE_EN_OCTAROCK_ROCK': 17400,
    'NA_SE_EN_OCTAROCK_FLOAT': 17372,
    'NA_SE_EN_OCTAROCK_JUMP': 17334,
    'NA_SE_EN_OCTAROCK_LAND': 17386,
    'NA_SE_EN_OCTAROCK_SINK': 17348,
    'NA_SE_EN_OCTAROCK_BUBLE': 17362,
    'NA_SE_EN_OCTAROCK_DEAD1': 18159,
    'NA_SE_EN_OCTAROCK_DEAD2': 18135,
    'NA_SE_EN_BUBLE_WING': 14251,
    'NA_SE_EN_BUBLE_MOUTH': 17414,
    'NA_SE_EN_BUBLE_LAUGH': 17435,
    'NA_SE_EN_BUBLE_BITE': 19388,
    'NA_SE_EN_BUBLE_UP': 17449,
    'NA_SE_EN_BUBLE_DOWN': 17474,
    'NA_SE_EN_BUBLE_DEAD': 19341,
    'NA_SE_EN_BUBLEFALL_FIRE': 13663,
    'NA_SE_EN_VALVAISA_APPEAR': 17811,
    'NA_SE_EN_VALVAISA_ROAR': 17627,
    'NA_SE_EN_VALVAISA_MAHI1': 14130,
    'NA_SE_EN_VALVAISA_MAHI2': 17687,
    'NA_SE_EN_VALVAISA_KNOCKOUT': 17729,
    'NA_SE_EN_VALVAISA_DAMAGE1': 14364,
    'NA_SE_EN_VALVAISA_DAMAGE2': 17749,
    'NA_SE_EN_VALVAISA_ROCK': 17607,
    'NA_SE_EN_VALVAISA_SW_NAIL': 17844,
    'NA_SE_EN_VALVAISA_DEAD': 15999,
    'NA_SE_EN_VALVAISA_BURN': 15872,
    'NA_SE_EN_VALVAISA_FIRE': 13774,
    'NA_SE_EN_BARI_DAMAGE': 16772,
    'NA_SE_EN_MOFER_CORE_LAND': 13896,
    'NA_SE_EN_MOFER_CORE_MOVE_WT': 18363,
    'NA_SE_EN_MOFER_CORE_SMJUMP': 20527,
    'NA_SE_EN_MONBLIN_GNDWAVE': 21039,
    'NA_SE_EN_MONBLIN_HAM_DOWN': 17558,
    'NA_SE_EN_MONBLIN_HAM_UP': 17572,
    'NA_SE_EN_BUBLE_DAMAGE': 19378,
    'NA_SE_EN_REDEAD_CRY': 17858,
    'NA_SE_EN_REDEAD_AIM': 17874,
    'NA_SE_EN_REDEAD_DAMAGE': 17897,
    'NA_SE_EN_REDEAD_DEAD': 17919,
    'NA_SE_EN_REDEAD_ATTACK': 17980,
    'NA_SE_EN_NYU_MOVE': 21606,
    'NA_SE_EN_NYU_HIT_STOP': 22178,
    'NA_SE_EN_KAICHO_DEAD': 21905,
    'NA_SE_EN_PO_LAUGH': 17946,
    'NA_SE_EN_PO_CRY': 18035,
    'NA_SE_EN_PO_ROLL': 17963,
    'NA_SE_EN_PO_LAUGH2': 18015,
    'NA_SE_EN_MOFER_APPEAR': 18049,
    'NA_SE_EN_MOFER_ATTACK': 18069,
    'NA_SE_EN_MOFER_WAVE': 18093,
    'NA_SE_EN_MOFER_CATCH': 18119,
    'NA_SE_EN_MOFER_CUT': 18228,
    'NA_SE_EN_MOFER_MOVE_DEMO': 18181,
    'NA_SE_EN_MOFER_BUBLE_DEMO': 18202,
    'NA_SE_EN_MOFER_CORE_JUMP': 20499,
    'NA_SE_EN_MOFER_DEAD': 18260,
    'NA_SE_EN_MOFER_LASTVOICE': 18747,
    'NA_SE_EN_MOFER_CORE_ROLL': 18344,
    'NA_SE_EN_MOFER_CORE_FLY': 16910,
    'NA_SE_EN_GOLON_WAKE_UP': 18428,
    'NA_SE_EN_GOLON_SIT_DOWN': 18438,
    'NA_SE_EN_CHICKEN_FLUTTER': 22192,
    'NA_SE_EN_DEKU_WAKEUP': 19720,
    'NA_SE_EN_DEADHAND_BITE': 18387,
    'NA_SE_EN_DEADHAND_WALK': 18412,
    'NA_SE_EN_DEADHAND_GRIP': 18451,
    'NA_SE_EN_DEADHAND_HAND_AT': 20156,
    'NA_SE_EN_DAIOCTA_MAHI': 18489,
    'NA_SE_EN_DAIOCTA_SPLASH': 18526,
    'NA_SE_EN_DAIOCTA_VOICE': 18549,
    'NA_SE_EN_DAIOCTA_DAMAGE': 18566,
    'NA_SE_EN_DAIOCTA_SINK': 18610,
    'NA_SE_EN_DAIOCTA_DEAD': 18645,
    'NA_SE_EN_DAIOCTA_DEAD2': 18674,
    'NA_SE_EN_GANON_HIT_THUNDER': 16873,
    'NA_SE_EN_TWINROBA_APPEAR_MS': 18865,
    'NA_SE_EN_TWINROBA_TRANSFORM': 18888,
    'NA_SE_EN_TWINROBA_MS_FIRE': 18918,
    'NA_SE_EN_TWINROBA_FIRE_EXP': 18943,
    'NA_SE_EN_TWINROBA_POWERUP': 19262,
    'NA_SE_EN_TWINROBA_SHOOT_FREEZE': 18978,
    'NA_SE_EN_TWINROBA_MS_FREEZE': 19020,
    'NA_SE_EN_TWINROBA_MASIC_SET': 19123,
    'NA_SE_EN_TWINROBA_CUTBODY': 18470,
    'NA_SE_EN_GANON_HIT_GND_IMP': 15016,
    'NA_SE_EN_TWINROBA_DAMAGE_VOICE': 19175,
    'NA_SE_EN_TWINROBA_REFL_FIRE': 16971,
    'NA_SE_EN_TWINROBA_REFL_FREEZE': 19001,
    'NA_SE_EN_GANON_CUTBODY': 18470,
    'NA_SE_EN_TWINROBA_YOUNG_DAMAGE': 19188,
    'NA_SE_EN_TWINROBA_YOUNG_DEAD': 19201,
    'NA_SE_EN_GOLON_EYE_BIG': 21984,
    'NA_SE_EN_GOLON_GOOD_BIG': 21996,
    'NA_SE_EN_TWINROBA_FB_FLY': 19224,
    'NA_SE_EN_TWINROBA_FLY': 20456,
    'NA_SE_EN_TWINROBA_UNARI': 20475,
    'NA_SE_EN_TWINROBA_ROLL': 17963,
    'NA_SE_EN_TWINROBA_SHOOT_FIRE': 16950,
    'NA_SE_EN_TWINROBA_THROW_MASIC': 16922,
    'NA_SE_EN_DARUNIA_HIT_BREAST': 19139,
    'NA_SE_EN_DARUNIA_HIT_LINK': 19158,
    'NA_SE_EN_OWL_FLUTTER': 20351,
    'NA_SE_EN_VALVAISA_LAND': 13842,
    'NA_SE_EN_IRONNACK_WALK': 19273,
    'NA_SE_EN_IRONNACK_SWING_AXE': 19303,
    'NA_SE_EN_IRONNACK_ARMOR_DEMO': 19461,
    'NA_SE_EN_IRONNACK_STAGGER_DEMO': 19828,
    'NA_SE_EN_IRONNACK_ARMOR_OFF_DEMO': 19851,
    'NA_SE_EN_IRONNACK_ARMOR_LAND1_DEMO': 19799,
    'NA_SE_EN_IRONNACK_ARMOR_LAND2_DEMO': 19764,
    'NA_SE_EN_IRONNACK_ARMOR_LAND3_DEMO': 19795,
    'NA_SE_EN_FLOORMASTER_ATTACK': 19549,
    'NA_SE_EN_FLOORMASTER_SM_WALK': 19566,
    'NA_SE_EN_FLOORMASTER_SM_DEAD': 19580,
    'NA_SE_EN_FLOORMASTER_RESTORE': 19605,
    'NA_SE_EN_FLOORMASTER_EXPAND': 19623,
    'NA_SE_EN_FLOORMASTER_SPLIT': 19645,
    'NA_SE_EN_FLOORMASTER_SM_STICK': 19654,
    'NA_SE_EN_FLOORMASTER_SM_LAND': 19680,
    'NA_SE_EN_IRONNACK_WAVE_DEMO': 19876,
    'NA_SE_EN_IRONNACK_FINGER_DEMO': 19905,
    'NA_SE_EN_IRONNACK_ARMOR_HIT': 21416,
    'NA_SE_EN_NUTS_CUTBODY': 18470,
    'NA_SE_EN_BALINADE_LEVEL': 19917,
    'NA_SE_EN_BALINADE_DAMAGE': 19938,
    'NA_SE_EN_BALINADE_FAINT': 20003,
    'NA_SE_EN_BALINADE_BREAK': 20030,
    'NA_SE_EN_BALINADE_DEAD': 20057,
    'NA_SE_EN_BALINADE_STICK': 20109,
    'NA_SE_EN_BALINADE_THUNDER': 20136,
    'NA_SE_EN_BALINADE_BL_SPARK': 16733,
    'NA_SE_EN_BALINADE_BL_DEAD': 16772,
    'NA_SE_EN_BALINADE_BREAK2': 20102,
    'NA_SE_EN_BALINADE_HIT_RINK': 16989,
    'NA_SE_EN_GANON_WAVE_GND': 15092,
    'NA_SE_EN_AWA_BOUND': 20227,
    'NA_SE_EN_AWA_BREAK': 20192,
    'NA_SE_EN_BROB_WAVE': 20541,
    'NA_SE_EN_NYU_DEAD': 17400,
    'NA_SE_EN_EIER_DAMAGE': 16282,
    'NA_SE_EN_EIER_DEAD': 16300,
    'NA_SE_EN_EIER_FLUTTER': 20247,
    'NA_SE_EN_EIER_FLY': 20264,
    'NA_SE_EN_SHADEST_TAIKO_LOW': 20317,
    'NA_SE_EN_SHADEST_TAIKO_HIGH': 20334,
    'NA_SE_EN_SHADEST_CLAP': 20565,
    'NA_SE_EN_SHADEST_FLY_ATTACK': 20156,
    'NA_SE_EN_PIHAT_UP': 20405,
    'NA_SE_EN_PIHAT_FLY': 20370,
    'NA_SE_EN_PIHAT_DAMAGE': 20419,
    'NA_SE_EN_PIHAT_LAND': 20399,
    'NA_SE_EN_BALINADE_HAND_DOWN': 20156,
    'NA_SE_EN_BALINADE_HAND_UP': 20174,
    'NA_SE_EN_BALINADE_HAND_DAMAGE': 20419,
    'NA_SE_EN_BALINADE_HAND_DEAD': 19982,
    'NA_SE_EN_GOMA_JR_WALK': 13975,
    'NA_SE_EN_GOMA_JR_CRY': 13989,
    'NA_SE_EN_GOMA_JR_DAM1': 14003,
    'NA_SE_EN_GOMA_JR_DAM2': 14034,
    'NA_SE_EN_GOMA_JR_DEAD': 14073,
    'NA_SE_EN_GOMA_EGG1': 14183,
    'NA_SE_EN_GOMA_EGG2': 13791,
    'NA_SE_EN_GANON_BODY_SPARK': 16766,
    'NA_SE_EN_SHADEST_HAND_WAVE': 20580,
    'NA_SE_EN_SHADEST_CATCH': 20617,
    'NA_SE_EN_SHADEST_LAND': 13842,
    'NA_SE_EN_SHADEST_HAND_FLY': 20594,
    'NA_SE_EN_SHADEST_SHAKEHAND': 20657,
    'NA_SE_EN_SHADEST_DAMAGE': 20674,
    'NA_SE_EN_SHADEST_DAMAGE_HAND': 20705,
    'NA_SE_EN_SHADEST_DISAPPEAR': 20713,
    'NA_SE_EN_GANON_CHARGE_MASIC': 19045,
    'NA_SE_EN_GANON_THROW_BIG': 20136,
    'NA_SE_EN_SHADEST_FREEZE': 21081,
    'NA_SE_EN_SHADEST_DEAD': 21092,
    'NA_SE_EN_BIMOS_ROLL_HEAD': 20753,
    'NA_SE_EN_BIMOS_LAZER': 20737,
    'NA_SE_EN_BIMOS_LAZER_GND': 20769,
    'NA_SE_EN_BIMOS_AIM': 20781,
    'NA_SE_EN_BUBLEWALK_WALK': 20815,
    'NA_SE_EN_BUBLEWALK_AIM': 20836,
    'NA_SE_EN_BUBLEWALK_REVERSE': 20789,
    'NA_SE_EN_BUBLEWALK_DAMAGE': 16796,
    'NA_SE_EN_BUBLEWALK_DEAD': 20858,
    'NA_SE_EN_YUKABYUN_FLY': 20886,
    'NA_SE_EN_FLAME_DAMAGE': 20996,
    'NA_SE_EN_TWINROBA_FLY_DEMO': 20456,
    'NA_SE_EN_FLAME_KICK': 20922,
    'NA_SE_EN_FLAME_RUN': 21039,
    'NA_SE_EN_FLAME_ROLL': 20932,
    'NA_SE_EN_FLAME_MAN_RUN': 20957,
    'NA_SE_EN_FLAME_MAN_DAMAGE': 20971,
    'NA_SE_EN_FLAME_LAUGH': 21000,
    'NA_SE_EN_FLAME_MAN_SLIDE': 15347,
    'NA_SE_EN_FLAME_FIRE_ATTACK': 17811,
    'NA_SE_EN_PIHAT_SM_FLY': 21058,
    'NA_SE_EN_PIHAT_SM_DEAD': 15364,
    'NA_SE_EN_RIVA_APPEAR': 14522,
    'NA_SE_EN_AKINDONUTS_HIDE': 14511,
    'NA_SE_EN_RIVA_DAMAGE': 14364,
    'NA_SE_EN_RIVA_DEAD': 21223,
    'NA_SE_EN_RIVA_MOVE': 20541,
    'NA_SE_EN_FLAME_MAN_SURP': 14761,
    'NA_SE_EN_SHADEST_LAST': 21132,
    'NA_SE_EN_SHADEST_MOVE': 21164,
    'NA_SE_EN_SHADEST_PRAY': 21196,
    'NA_SE_EN_MGANON_ROAR': 17662,
    'NA_SE_EN_LIKE_WALK': 20815,
    'NA_SE_EN_LIKE_UNARI': 18119,
    'NA_SE_EN_LIKE_DRINK': 15139,
    'NA_SE_EN_LIKE_EAT': 15720,
    'NA_SE_EN_LIKE_THROW': 16117,
    'NA_SE_EN_LIKE_DAMAGE': 14364,
    'NA_SE_EN_LIKE_DEAD': 21209,
    'NA_SE_EN_MGANON_SWORD': 21469,
    'NA_SE_EN_GERUDOFT_ATTACK': 21237,
    'NA_SE_EN_GERUDOFT_DAMAGE': 21250,
    'NA_SE_EN_GERUDOFT_DEAD': 21263,
    'NA_SE_EN_MGANON_DAMAGE': 17782,
    'NA_SE_EN_ANUBIS_FIRE': 13663,
    'NA_SE_EN_ANUBIS_FIREBOMB': 21323,
    'NA_SE_EN_MGANON_DEAD1': 21773,
    'NA_SE_EN_ANUBIS_DEAD': 21290,
    'NA_SE_EN_MUSI_LAND': 21276,
    'NA_SE_EN_MGANON_DEAD2': 21684,
    'NA_SE_EN_EIER_ATTACK': 20284,
    'NA_SE_EN_EIER_CRY': 20302,
    'NA_SE_EN_FREEZAD_BREATH': 18978,
    'NA_SE_EN_FREEZAD_DAMAGE': 21365,
    'NA_SE_EN_FREEZAD_DEAD': 21375,
    'NA_SE_EN_DEADHAND_LAUGH': 21399,
    'NA_SE_EN_DEADHAND_HIDE': 21385,
    'NA_SE_EN_DEADHAND_DAMAGE': 17185,
    'NA_SE_EN_DEADHAND_HAND_DEAD': 15246,
    'NA_SE_EN_DEADHAND_DEAD': 17235,
    'NA_SE_EN_IRONNACK_BREAK_PILLAR2': 21458,
    'NA_SE_EN_IRONNACK_BREAK_PILLAR': 21433,
    'NA_SE_EN_IRONNACK_HIT_GND': 21462,
    'NA_SE_EN_MGANON_BREATH': 21648,
    'NA_SE_EN_TWINROBA_LAUGH': 21507,
    'NA_SE_EN_TWINROBA_LAUGH2': 21507,
    'NA_SE_EN_DUMMY434': 21507,
    'NA_SE_EN_TWINROBA_SHOOT_VOICE': 21507,
    'NA_SE_EN_TWINROBA_SENSE': 21507,
    'NA_SE_EN_TWINROBA_DIE': 21507,
    'NA_SE_EN_DUMMY438': 21507,
    'NA_SE_EN_TWINROBA_YOUNG_DAMAGE2': 21507,
    'NA_SE_EN_TWINROBA_YOUNG_SHOOTVC': 21507,
    'NA_SE_EN_TWINROBA_YOUNG_LAUGH': 21507,
    'NA_SE_EN_DUMMY442': 21507,
    'NA_SE_EN_TWINROBA_YOUNG_WINK': 21507,
    'NA_SE_EN_DUMMY444': 21507,
    'NA_SE_EN_DUMMY445': 21507,
    'NA_SE_EN_IRONNACK_DAMAGE': 21507,
    'NA_SE_EN_IRONNACK_DASH': 21507,
    'NA_SE_EN_IRONNACK_DEAD': 21507,
    'NA_SE_EN_IRONNACK_PULLOUT': 21507,
    'NA_SE_EN_IRONNACK_WAKEUP': 21507,
    'NA_SE_EN_DUMMY451': 21507,
    'NA_SE_EN_DUMMY452': 21507,
    'NA_SE_EN_DUMMY453': 21507,
    'NA_SE_EN_GERUDOFT_BREATH': 21507,
    'NA_SE_EN_GANON_LAUGH': 21507,
    'NA_SE_EN_GANON_VOICE_DEMO': 21507,
    'NA_SE_EN_GANON_THROW': 21507,
    'NA_SE_EN_GANON_AT_RETURN': 21507,
    'NA_SE_EN_GANON_HIT_GND': 21507,
    'NA_SE_EN_GANON_DAMAGE1': 21507,
    'NA_SE_EN_GANON_DAMAGE2': 21507,
    'NA_SE_EN_GANON_DOWN': 21507,
    'NA_SE_EN_GANON_RESTORE': 21507,
    'NA_SE_EN_GANON_DEAD': 21507,
    'NA_SE_EN_GANON_BREATH': 21507,
    'NA_SE_EN_GANON_TOKETU': 21507,
    'NA_SE_EN_GANON_CASBREAK': 21507,
    'NA_SE_EN_GANON_BIGMASIC': 21507,
    'NA_SE_EN_GANON_DARKWAVE': 21507,
    'NA_SE_EN_FANTOM_ST_LAUGH': 21507,
    'NA_SE_EN_MGANON_WALK': 13842,
    'NA_SE_EN_MGANON_STAND': 21385,
    'NA_SE_EN_MGANON_UNARI': 22013,
    'NA_SE_EN_STALGOLD_ROLL': 22037,
    'NA_SE_EN_KDOOR_WAVE': 20541,
    'NA_SE_EN_KDOOR_HIT': 14846,
    'NA_SE_EN_KDOOR_BREAK': 21458,
    'NA_SE_EN_KDOOR_HIT_GND': 14846,
    'NA_SE_EN_MGANON_SWDIMP': 22076,
    'NA_SE_EN_STALTU_WAVE': 20156,
    'NA_SE_EN_STALTU_DOWN_SET': 22095,
    'NA_SE_EN_DUMMY482': 19623,
    'NA_SE_EN_GOMA_BJR_LAND': 13896,
    'NA_SE_EN_GOMA_BJR_LAND2': 14545,
    'NA_SE_EN_GOMA_JR_LAND': 13896,
    'NA_SE_EN_GOMA_JR_LAND2': 14545,
    'NA_SE_EN_TWINROBA_FIGHT': 22105,
    'NA_SE_EN_PO_BIG_CRY': 22138,
    'NA_SE_EN_MUSI_SINK': 14477,
    'NA_SE_EN_STALGOLD_UP_CRY': 16360,
    'NA_SE_EN_GOLON_CRY': 22158,
    'NA_SE_EN_MOFER_CORE_DAMAGE': 14364,
    'NA_SE_EN_DAIOCTA_LAND_WATER': 17386,
    'NA_SE_EN_RIVA_BIG_APPEAR': 21385,
    'NA_SE_EN_MONBLIN_HAM_LAND': 13842,
    'NA_SE_EN_MUSI_WALK': 14485,
    'NA_SE_EN_MIMICK_BREATH': 18978,
    'NA_SE_EN_STALWALL_LAUGH': 15500,
    'NA_SE_VO_LI_DAMAGE_S': 25066,
    'NA_SE_VO_LI_TAKEN_AWAY': 25199,
    'NA_SE_VO_LI_AUTO_JUMP': 25294,
    'NA_SE_VO_LI_DAMAGE_S_KID': 25519,
    'NA_SE_VO_LI_TAKEN_AWAY_KID': 25652,
    'NA_SE_VO_BL_DOWN': 25133,
    'NA_SE_VO_LI_SWORD_N': 24925,
    'NA_SE_VO_LI_SWORD_L': 24949,
    'NA_SE_VO_LI_LASH': 24987,
  },
  'sounds': [
    { 'id': 14336, 'name': 'NA_SE_EN_DODO_J_WALK' },
    { 'id': 14337, 'name': 'NA_SE_EN_DODO_J_CRY' },
    { 'id': 14338, 'name': 'NA_SE_EN_DODO_J_FIRE' },
    { 'id': 14339, 'name': 'NA_SE_EN_DODO_J_DAMAGE' },
    { 'id': 14340, 'name': 'NA_SE_EN_DODO_J_DEAD' },
    { 'id': 14341, 'name': 'NA_SE_EN_DODO_K_CRY' },
    { 'id': 14342, 'name': 'NA_SE_EN_DODO_K_DAMAGE' },
    { 'id': 14343, 'name': 'NA_SE_EN_DODO_K_DEAD' },
    { 'id': 14344, 'name': 'NA_SE_EN_DODO_K_WALK' },
    { 'id': 14345, 'name': 'NA_SE_EN_DODO_K_FIRE' },
    { 'id': 14346, 'name': 'NA_SE_EN_GOMA_WALK' },
    { 'id': 14347, 'name': 'NA_SE_EN_GOMA_HIGH' },
    { 'id': 14348, 'name': 'NA_SE_EN_GOMA_CLIM' },
    { 'id': 14349, 'name': 'NA_SE_EN_GOMA_DOWN' },
    { 'id': 14350, 'name': 'NA_SE_EN_GOMA_CRY1' },
    { 'id': 14351, 'name': 'NA_SE_EN_GOMA_CRY2' },
    { 'id': 14352, 'name': 'NA_SE_EN_GOMA_DAM1' },
    { 'id': 14353, 'name': 'NA_SE_EN_GOMA_DAM2' },
    { 'id': 14354, 'name': 'NA_SE_EN_GOMA_DEAD' },
    { 'id': 14355, 'name': 'NA_SE_EN_GOMA_UNARI' },
    { 'id': 14356, 'name': 'NA_SE_EN_GOMA_BJR_EGG1' },
    { 'id': 14357, 'name': 'NA_SE_EN_GOMA_BJR_EGG2' },
    { 'id': 14358, 'name': 'NA_SE_EN_GOMA_BJR_WALK' },
    { 'id': 14359, 'name': 'NA_SE_EN_GOMA_BJR_CRY' },
    { 'id': 14360, 'name': 'NA_SE_EN_GOMA_BJR_DAM1' },
    { 'id': 14361, 'name': 'NA_SE_EN_GOMA_BJR_DAM2' },
    { 'id': 14362, 'name': 'NA_SE_EN_GOMA_BJR_DEAD' },
    { 'id': 14363, 'name': 'NA_SE_EN_GOMA_DEMO_EYE' },
    { 'id': 14364, 'name': 'NA_SE_EN_GOMA_LAST' },
    { 'id': 14365, 'name': 'NA_SE_EN_GOMA_UNARI2' },
    { 'id': 14366, 'name': 'NA_SE_EN_GOMA_FAINT' },
    { 'id': 14367, 'name': 'NA_SE_EN_GOMA_BJR_FREEZE' },
    { 'id': 14368, 'name': 'NA_SE_EN_DODO_M_CRY' },
    { 'id': 14369, 'name': 'NA_SE_EN_DODO_M_DEAD' },
    { 'id': 14370, 'name': 'NA_SE_EN_DODO_M_MOVE' },
    { 'id': 14371, 'name': 'NA_SE_EN_DODO_M_DOWN' },
    { 'id': 14372, 'name': 'NA_SE_EN_DODO_M_UP' },
    { 'id': 14373, 'name': 'NA_SE_EN_GANON_THROW_MASIC' },
    { 'id': 14374, 'name': 'NA_SE_EN_DODO_M_EAT' },
    { 'id': 14375, 'name': 'NA_SE_EN_GANON_DD_THUNDER' },
    { 'id': 14376, 'name': 'NA_SE_EN_RIZA_ONGND' },
    { 'id': 14377, 'name': 'NA_SE_EN_RIZA_CRY' },
    { 'id': 14378, 'name': 'NA_SE_EN_RIZA_ATTACK' },
    { 'id': 14379, 'name': 'NA_SE_EN_RIZA_DAMAGE' },
    { 'id': 14380, 'name': 'NA_SE_EN_RIZA_WARAU' },
    { 'id': 14381, 'name': 'NA_SE_EN_RIZA_DEAD' },
    { 'id': 14382, 'name': 'NA_SE_EN_RIZA_WALK' },
    { 'id': 14383, 'name': 'NA_SE_EN_RIZA_JUMP' },
    { 'id': 14384, 'name': 'NA_SE_EN_STALKID_WALK' },
    { 'id': 14385, 'name': 'NA_SE_EN_STALKID_ATTACK' },
    { 'id': 14386, 'name': 'NA_SE_EN_STALKID_DAMAGE' },
    { 'id': 14387, 'name': 'NA_SE_EN_STALKID_DEAD' },
    { 'id': 14388, 'name': 'NA_SE_EN_FLOORMASTER_SLIDING' },
    { 'id': 14389, 'name': 'NA_SE_EN_TEKU_WALK_WATER' },
    { 'id': 14390, 'name': 'NA_SE_EN_LIGHT_ARROW_HIT' },
    { 'id': 14391, 'name': 'NA_SE_EN_TUBOOCK_FLY' },
    { 'id': 14392, 'name': 'NA_SE_EN_STAL_WARAU' },
    { 'id': 14393, 'name': 'NA_SE_EN_STAL_SAKEBI' },
    { 'id': 14394, 'name': 'NA_SE_EN_STAL_DAMAGE' },
    { 'id': 14395, 'name': 'NA_SE_EN_STAL_DEAD' },
    { 'id': 14396, 'name': 'NA_SE_EN_WOLFOS_APPEAR' },
    { 'id': 14397, 'name': 'NA_SE_EN_STAL_WALK' },
    { 'id': 14398, 'name': 'NA_SE_EN_WOLFOS_CRY' },
    { 'id': 14399, 'name': 'NA_SE_EN_WOLFOS_ATTACK' },
    { 'id': 14400, 'name': 'NA_SE_EN_FFLY_ATTACK' },
    { 'id': 14401, 'name': 'NA_SE_EN_FFLY_FLY' },
    { 'id': 14402, 'name': 'NA_SE_EN_FFLY_DEAD' },
    { 'id': 14403, 'name': 'NA_SE_EN_WOLFOS_DAMAGE' },
    { 'id': 14404, 'name': 'NA_SE_EN_AMOS_WALK' },
    { 'id': 14405, 'name': 'NA_SE_EN_AMOS_WAVE' },
    { 'id': 14406, 'name': 'NA_SE_EN_AMOS_DEAD' },
    { 'id': 14407, 'name': 'NA_SE_EN_AMOS_DAMAGE' },
    { 'id': 14408, 'name': 'NA_SE_EN_AMOS_VOICE' },
    { 'id': 14409, 'name': 'NA_SE_EN_SHELL_MOUTH' },
    { 'id': 14410, 'name': 'NA_SE_EN_SHELL_DEAD' },
    { 'id': 14411, 'name': 'NA_SE_EN_WOLFOS_DEAD' },
    { 'id': 14412, 'name': 'NA_SE_EN_DODO_K_COLI' },
    { 'id': 14413, 'name': 'NA_SE_EN_DODO_K_COLI2' },
    { 'id': 14414, 'name': 'NA_SE_EN_DODO_K_ROLL' },
    { 'id': 14415, 'name': 'NA_SE_EN_DODO_K_BREATH' },
    { 'id': 14416, 'name': 'NA_SE_EN_DODO_K_DRINK' },
    { 'id': 14417, 'name': 'NA_SE_EN_DODO_K_DOWN' },
    { 'id': 14418, 'name': 'NA_SE_EN_DODO_K_OTAKEBI' },
    { 'id': 14419, 'name': 'NA_SE_EN_DODO_K_END' },
    { 'id': 14420, 'name': 'NA_SE_EN_DODO_K_LAST' },
    { 'id': 14421, 'name': 'NA_SE_EN_DODO_K_LAVA' },
    { 'id': 14422, 'name': 'NA_SE_EN_GANON_FLOAT' },
    { 'id': 14423, 'name': 'NA_SE_EN_GANON_DARKWAVE_M' },
    { 'id': 14424, 'name': 'NA_SE_EN_DODO_J_BREATH' },
    { 'id': 14425, 'name': 'NA_SE_EN_DODO_J_TAIL' },
    { 'id': 14426, 'name': 'NA_SE_EN_WOLFOS_WALK' },
    { 'id': 14427, 'name': 'NA_SE_EN_DODO_J_EAT' },
    { 'id': 14428, 'name': 'NA_SE_EN_DEKU_MOUTH' },
    { 'id': 14429, 'name': 'NA_SE_EN_DEKU_ATTACK' },
    { 'id': 14430, 'name': 'NA_SE_EN_DEKU_DAMAGE' },
    { 'id': 14431, 'name': 'NA_SE_EN_DEKU_DEAD' },
    { 'id': 14432, 'name': 'NA_SE_EN_DEKU_JR_MOUTH' },
    { 'id': 14433, 'name': 'NA_SE_EN_DEKU_JR_ATTACK' },
    { 'id': 14434, 'name': 'NA_SE_EN_DEKU_JR_DEAD' },
    { 'id': 14435, 'name': 'NA_SE_EN_DEKU_SCRAPE' },
    { 'id': 14436, 'name': 'NA_SE_EN_TAIL_FLY' },
    { 'id': 14437, 'name': 'NA_SE_EN_TAIL_CRY' },
    { 'id': 14438, 'name': 'NA_SE_EN_TAIL_DEAD' },
    { 'id': 14439, 'name': 'NA_SE_EN_GANON_SPARK' },
    { 'id': 14440, 'name': 'NA_SE_EN_STALTU_DOWN' },
    { 'id': 14441, 'name': 'NA_SE_EN_STALTU_UP' },
    { 'id': 14442, 'name': 'NA_SE_EN_STALTU_LAUGH' },
    { 'id': 14443, 'name': 'NA_SE_EN_STALTU_DAMAGE' },
    { 'id': 14444, 'name': 'NA_SE_EN_STAL_JUMP' },
    { 'id': 14445, 'name': 'NA_SE_EN_TEKU_DAMAGE' },
    { 'id': 14446, 'name': 'NA_SE_EN_TEKU_DEAD' },
    { 'id': 14447, 'name': 'NA_SE_EN_TEKU_WALK' },
    { 'id': 14448, 'name': 'NA_SE_EN_PO_KANTERA' },
    { 'id': 14449, 'name': 'NA_SE_EN_PO_FLY' },
    { 'id': 14450, 'name': 'NA_SE_EN_PO_AWAY' },
    { 'id': 14451, 'name': 'NA_SE_EN_PO_APPEAR' },
    { 'id': 14452, 'name': 'NA_SE_EN_PO_DISAPPEAR' },
    { 'id': 14453, 'name': 'NA_SE_EN_PO_DAMAGE' },
    { 'id': 14454, 'name': 'NA_SE_EN_PO_DEAD' },
    { 'id': 14455, 'name': 'NA_SE_EN_PO_DEAD2' },
    { 'id': 14456, 'name': 'NA_SE_EN_EXTINCT' },
    { 'id': 14457, 'name': 'NA_SE_EN_GOLON_LAND_BIG' },
    { 'id': 14458, 'name': 'NA_SE_EN_RIZA_DOWN' },
    { 'id': 14459, 'name': 'NA_SE_EN_DODO_M_GND' },
    { 'id': 14460, 'name': 'NA_SE_EN_NUTS_UP' },
    { 'id': 14461, 'name': 'NA_SE_EN_NUTS_DOWN' },
    { 'id': 14462, 'name': 'NA_SE_EN_NUTS_THROW' },
    { 'id': 14463, 'name': 'NA_SE_EN_NUTS_WALK' },
    { 'id': 14464, 'name': 'NA_SE_EN_NUTS_DAMAGE' },
    { 'id': 14465, 'name': 'NA_SE_EN_NUTS_DEAD' },
    { 'id': 14466, 'name': 'NA_SE_EN_NUTS_FAINT' },
    { 'id': 14467, 'name': 'NA_SE_EN_PO_BIG_GET' },
    { 'id': 14468, 'name': 'NA_SE_EN_STALTU_ROLL' },
    { 'id': 14469, 'name': 'NA_SE_EN_STALWALL_DEAD' },
    { 'id': 14470, 'name': 'NA_SE_EN_PO_SISTER_DEAD' },
    { 'id': 14471, 'name': 'NA_SE_EN_BARI_SPLIT' },
    { 'id': 14472, 'name': 'NA_SE_EN_TEKU_REVERSE' },
    { 'id': 14473, 'name': 'NA_SE_EN_VALVAISA_LAND2' },
    { 'id': 14474, 'name': 'NA_SE_EN_TEKU_LAND_WATER' },
    { 'id': 14475, 'name': 'NA_SE_EN_LAST_DAMAGE' },
    { 'id': 14476, 'name': 'NA_SE_EN_STALWALL_ROLL' },
    { 'id': 14477, 'name': 'NA_SE_EN_STALWALL_DASH' },
    { 'id': 14478, 'name': 'NA_SE_EN_TEKU_JUMP_WATER' },
    { 'id': 14479, 'name': 'NA_SE_EN_TEKU_LAND_WATER2' },
    { 'id': 14480, 'name': 'NA_SE_EN_FALL_AIM' },
    { 'id': 14481, 'name': 'NA_SE_EN_FALL_UP' },
    { 'id': 14482, 'name': 'NA_SE_EN_FALL_CATCH' },
    { 'id': 14483, 'name': 'NA_SE_EN_FALL_LAND' },
    { 'id': 14484, 'name': 'NA_SE_EN_FALL_WALK' },
    { 'id': 14485, 'name': 'NA_SE_EN_FALL_DAMAGE' },
    { 'id': 14486, 'name': 'NA_SE_EN_FALL_DEAD' },
    { 'id': 14487, 'name': 'NA_SE_EN_KAICHO_FLUTTER' },
    { 'id': 14488, 'name': 'NA_SE_EN_BIRI_FLY' },
    { 'id': 14489, 'name': 'NA_SE_EN_BIRI_JUMP' },
    { 'id': 14490, 'name': 'NA_SE_EN_BIRI_SPARK' },
    { 'id': 14491, 'name': 'NA_SE_EN_BIRI_DEAD' },
    { 'id': 14492, 'name': 'NA_SE_EN_BIRI_BUBLE' },
    { 'id': 14493, 'name': 'NA_SE_EN_BARI_ROLL' },
    { 'id': 14494, 'name': 'NA_SE_EN_GOMA_JR_FREEZE' },
    { 'id': 14495, 'name': 'NA_SE_EN_BARI_DEAD' },
    { 'id': 14496, 'name': 'NA_SE_EN_GANON_FIRE' },
    { 'id': 14497, 'name': 'NA_SE_EN_FANTOM_TRANSFORM' },
    { 'id': 14498, 'name': 'NA_SE_EN_FANTOM_THUNDER' },
    { 'id': 14499, 'name': 'NA_SE_EN_FANTOM_SPARK' },
    { 'id': 14500, 'name': 'NA_SE_EN_FANTOM_FLOAT' },
    { 'id': 14501, 'name': 'NA_SE_EN_FANTOM_MASIC1' },
    { 'id': 14502, 'name': 'NA_SE_EN_FANTOM_MASIC2' },
    { 'id': 14503, 'name': 'NA_SE_EN_FANTOM_FIRE' },
    { 'id': 14504, 'name': 'NA_SE_EN_FANTOM_HIT_THUNDER' },
    { 'id': 14505, 'name': 'NA_SE_EN_FANTOM_ATTACK' },
    { 'id': 14506, 'name': 'NA_SE_EN_FANTOM_STICK' },
    { 'id': 14507, 'name': 'NA_SE_EN_FANTOM_EYE' },
    { 'id': 14508, 'name': 'NA_SE_EN_FANTOM_LAST' },
    { 'id': 14509, 'name': 'NA_SE_EN_FANTOM_THUNDER_GND' },
    { 'id': 14510, 'name': 'NA_SE_EN_FANTOM_DAMAGE' },
    { 'id': 14511, 'name': 'NA_SE_EN_FANTOM_DEAD' },
    { 'id': 14512, 'name': 'NA_SE_EN_FANTOM_LAUGH' },
    { 'id': 14513, 'name': 'NA_SE_EN_FANTOM_DAMAGE2' },
    { 'id': 14514, 'name': 'NA_SE_EN_FANTOM_VOICE' },
    { 'id': 14515, 'name': 'NA_SE_EN_KAICHO_DAMAGE' },
    { 'id': 14516, 'name': 'NA_SE_EN_GANON_ATTACK_DEMO' },
    { 'id': 14517, 'name': 'NA_SE_EN_GANON_FIRE_DEMO' },
    { 'id': 14518, 'name': 'NA_SE_EN_KAICHO_CRY' },
    { 'id': 14519, 'name': 'NA_SE_EN_KAICHO_ATTACK' },
    { 'id': 14520, 'name': 'NA_SE_EN_MORIBLIN_WALK' },
    { 'id': 14521, 'name': 'NA_SE_EN_MORIBLIN_SLIDE' },
    { 'id': 14522, 'name': 'NA_SE_EN_MORIBLIN_ATTACK' },
    { 'id': 14523, 'name': 'NA_SE_EN_MORIBLIN_VOICE' },
    { 'id': 14524, 'name': 'NA_SE_EN_MORIBLIN_SPEAR_AT' },
    { 'id': 14525, 'name': 'NA_SE_EN_MORIBLIN_SPEAR_NORM' },
    { 'id': 14526, 'name': 'NA_SE_EN_MORIBLIN_DEAD' },
    { 'id': 14527, 'name': 'NA_SE_EN_MORIBLIN_DASH' },
    { 'id': 14528, 'name': 'NA_SE_EN_OCTAROCK_ROCK' },
    { 'id': 14529, 'name': 'NA_SE_EN_OCTAROCK_FLOAT' },
    { 'id': 14530, 'name': 'NA_SE_EN_OCTAROCK_JUMP' },
    { 'id': 14531, 'name': 'NA_SE_EN_OCTAROCK_LAND' },
    { 'id': 14532, 'name': 'NA_SE_EN_OCTAROCK_SINK' },
    { 'id': 14533, 'name': 'NA_SE_EN_OCTAROCK_BUBLE' },
    { 'id': 14534, 'name': 'NA_SE_EN_OCTAROCK_DEAD1' },
    { 'id': 14535, 'name': 'NA_SE_EN_OCTAROCK_DEAD2' },
    { 'id': 14536, 'name': 'NA_SE_EN_BUBLE_WING' },
    { 'id': 14537, 'name': 'NA_SE_EN_BUBLE_MOUTH' },
    { 'id': 14538, 'name': 'NA_SE_EN_BUBLE_LAUGH' },
    { 'id': 14539, 'name': 'NA_SE_EN_BUBLE_BITE' },
    { 'id': 14540, 'name': 'NA_SE_EN_BUBLE_UP' },
    { 'id': 14541, 'name': 'NA_SE_EN_BUBLE_DOWN' },
    { 'id': 14542, 'name': 'NA_SE_EN_BUBLE_DEAD' },
    { 'id': 14543, 'name': 'NA_SE_EN_BUBLEFALL_FIRE' },
    { 'id': 14544, 'name': 'NA_SE_EN_VALVAISA_APPEAR' },
    { 'id': 14545, 'name': 'NA_SE_EN_VALVAISA_ROAR' },
    { 'id': 14546, 'name': 'NA_SE_EN_VALVAISA_MAHI1' },
    { 'id': 14547, 'name': 'NA_SE_EN_VALVAISA_MAHI2' },
    { 'id': 14548, 'name': 'NA_SE_EN_VALVAISA_KNOCKOUT' },
    { 'id': 14549, 'name': 'NA_SE_EN_VALVAISA_DAMAGE1' },
    { 'id': 14550, 'name': 'NA_SE_EN_VALVAISA_DAMAGE2' },
    { 'id': 14551, 'name': 'NA_SE_EN_VALVAISA_ROCK' },
    { 'id': 14552, 'name': 'NA_SE_EN_VALVAISA_SW_NAIL' },
    { 'id': 14553, 'name': 'NA_SE_EN_VALVAISA_DEAD' },
    { 'id': 14554, 'name': 'NA_SE_EN_VALVAISA_BURN' },
    { 'id': 14555, 'name': 'NA_SE_EN_VALVAISA_FIRE' },
    { 'id': 14556, 'name': 'NA_SE_EN_BARI_DAMAGE' },
    { 'id': 14557, 'name': 'NA_SE_EN_MOFER_CORE_LAND' },
    { 'id': 14558, 'name': 'NA_SE_EN_MOFER_CORE_MOVE_WT' },
    { 'id': 14559, 'name': 'NA_SE_EN_MOFER_CORE_SMJUMP' },
    { 'id': 14560, 'name': 'NA_SE_EN_MONBLIN_GNDWAVE' },
    { 'id': 14561, 'name': 'NA_SE_EN_MONBLIN_HAM_DOWN' },
    { 'id': 14562, 'name': 'NA_SE_EN_MONBLIN_HAM_UP' },
    { 'id': 14563, 'name': 'NA_SE_EN_BUBLE_DAMAGE' },
    { 'id': 14564, 'name': 'NA_SE_EN_REDEAD_CRY' },
    { 'id': 14565, 'name': 'NA_SE_EN_REDEAD_AIM' },
    { 'id': 14566, 'name': 'NA_SE_EN_REDEAD_DAMAGE' },
    { 'id': 14567, 'name': 'NA_SE_EN_REDEAD_DEAD' },
    { 'id': 14568, 'name': 'NA_SE_EN_REDEAD_ATTACK' },
    { 'id': 14569, 'name': 'NA_SE_EN_NYU_MOVE' },
    { 'id': 14570, 'name': 'NA_SE_EN_NYU_HIT_STOP' },
    { 'id': 14571, 'name': 'NA_SE_EN_KAICHO_DEAD' },
    { 'id': 14572, 'name': 'NA_SE_EN_PO_LAUGH' },
    { 'id': 14573, 'name': 'NA_SE_EN_PO_CRY' },
    { 'id': 14574, 'name': 'NA_SE_EN_PO_ROLL' },
    { 'id': 14575, 'name': 'NA_SE_EN_PO_LAUGH2' },
    { 'id': 14576, 'name': 'NA_SE_EN_MOFER_APPEAR' },
    { 'id': 14577, 'name': 'NA_SE_EN_MOFER_ATTACK' },
    { 'id': 14578, 'name': 'NA_SE_EN_MOFER_WAVE' },
    { 'id': 14579, 'name': 'NA_SE_EN_MOFER_CATCH' },
    { 'id': 14580, 'name': 'NA_SE_EN_MOFER_CUT' },
    { 'id': 14581, 'name': 'NA_SE_EN_MOFER_MOVE_DEMO' },
    { 'id': 14582, 'name': 'NA_SE_EN_MOFER_BUBLE_DEMO' },
    { 'id': 14583, 'name': 'NA_SE_EN_MOFER_CORE_JUMP' },
    { 'id': 14584, 'name': 'NA_SE_EN_MOFER_DEAD' },
    { 'id': 14585, 'name': 'NA_SE_EN_MOFER_LASTVOICE' },
    { 'id': 14586, 'name': 'NA_SE_EN_MOFER_CORE_ROLL' },
    { 'id': 14587, 'name': 'NA_SE_EN_MOFER_CORE_FLY' },
    { 'id': 14588, 'name': 'NA_SE_EN_GOLON_WAKE_UP' },
    { 'id': 14589, 'name': 'NA_SE_EN_GOLON_SIT_DOWN' },
    { 'id': 14590, 'name': 'NA_SE_EN_CHICKEN_FLUTTER' },
    { 'id': 14591, 'name': 'NA_SE_EN_DEKU_WAKEUP' },
    { 'id': 14592, 'name': 'NA_SE_EN_DEADHAND_BITE' },
    { 'id': 14593, 'name': 'NA_SE_EN_DEADHAND_WALK' },
    { 'id': 14594, 'name': 'NA_SE_EN_DEADHAND_GRIP' },
    { 'id': 14595, 'name': 'NA_SE_EN_DEADHAND_HAND_AT' },
    { 'id': 14596, 'name': 'NA_SE_EN_DAIOCTA_MAHI' },
    { 'id': 14597, 'name': 'NA_SE_EN_DAIOCTA_SPLASH' },
    { 'id': 14598, 'name': 'NA_SE_EN_DAIOCTA_VOICE' },
    { 'id': 14599, 'name': 'NA_SE_EN_DAIOCTA_DAMAGE' },
    { 'id': 14600, 'name': 'NA_SE_EN_DAIOCTA_SINK' },
    { 'id': 14601, 'name': 'NA_SE_EN_DAIOCTA_DEAD' },
    { 'id': 14602, 'name': 'NA_SE_EN_DAIOCTA_DEAD2' },
    { 'id': 14603, 'name': 'NA_SE_EN_GANON_HIT_THUNDER' },
    { 'id': 14604, 'name': 'NA_SE_EN_TWINROBA_APPEAR_MS' },
    { 'id': 14605, 'name': 'NA_SE_EN_TWINROBA_TRANSFORM' },
    { 'id': 14606, 'name': 'NA_SE_EN_TWINROBA_MS_FIRE' },
    { 'id': 14607, 'name': 'NA_SE_EN_TWINROBA_FIRE_EXP' },
    { 'id': 14608, 'name': 'NA_SE_EN_TWINROBA_POWERUP' },
    { 'id': 14609, 'name': 'NA_SE_EN_TWINROBA_SHOOT_FREEZE' },
    { 'id': 14610, 'name': 'NA_SE_EN_TWINROBA_MS_FREEZE' },
    { 'id': 14611, 'name': 'NA_SE_EN_TWINROBA_MASIC_SET' },
    { 'id': 14612, 'name': 'NA_SE_EN_TWINROBA_CUTBODY' },
    { 'id': 14613, 'name': 'NA_SE_EN_GANON_HIT_GND_IMP' },
    { 'id': 14614, 'name': 'NA_SE_EN_TWINROBA_DAMAGE_VOICE' },
    { 'id': 14615, 'name': 'NA_SE_EN_TWINROBA_REFL_FIRE' },
    { 'id': 14616, 'name': 'NA_SE_EN_TWINROBA_REFL_FREEZE' },
    { 'id': 14617, 'name': 'NA_SE_EN_GANON_CUTBODY' },
    { 'id': 14618, 'name': 'NA_SE_EN_TWINROBA_YOUNG_DAMAGE' },
    { 'id': 14619, 'name': 'NA_SE_EN_TWINROBA_YOUNG_DEAD' },
    { 'id': 14620, 'name': 'NA_SE_EN_GOLON_EYE_BIG' },
    { 'id': 14621, 'name': 'NA_SE_EN_GOLON_GOOD_BIG' },
    { 'id': 14622, 'name': 'NA_SE_EN_TWINROBA_FB_FLY' },
    { 'id': 14623, 'name': 'NA_SE_EN_TWINROBA_FLY' },
    { 'id': 14624, 'name': 'NA_SE_EN_TWINROBA_UNARI' },
    { 'id': 14625, 'name': 'NA_SE_EN_TWINROBA_ROLL' },
    { 'id': 14626, 'name': 'NA_SE_EN_TWINROBA_SHOOT_FIRE' },
    { 'id': 14627, 'name': 'NA_SE_EN_TWINROBA_THROW_MASIC' },
    { 'id': 14628, 'name': 'NA_SE_EN_DARUNIA_HIT_BREAST' },
    { 'id': 14629, 'name': 'NA_SE_EN_DARUNIA_HIT_LINK' },
    { 'id': 14630, 'name': 'NA_SE_EN_OWL_FLUTTER' },
    { 'id': 14631, 'name': 'NA_SE_EN_VALVAISA_LAND' },
    { 'id': 14632, 'name': 'NA_SE_EN_IRONNACK_WALK' },
    { 'id': 14633, 'name': 'NA_SE_EN_IRONNACK_SWING_AXE' },
    { 'id': 14634, 'name': 'NA_SE_EN_IRONNACK_ARMOR_DEMO' },
    { 'id': 14635, 'name': 'NA_SE_EN_IRONNACK_STAGGER_DEMO' },
    { 'id': 14636, 'name': 'NA_SE_EN_IRONNACK_ARMOR_OFF_DEMO' },
    { 'id': 14637, 'name': 'NA_SE_EN_IRONNACK_ARMOR_LAND1_DEMO' },
    { 'id': 14638, 'name': 'NA_SE_EN_IRONNACK_ARMOR_LAND2_DEMO' },
    { 'id': 14639, 'name': 'NA_SE_EN_IRONNACK_ARMOR_LAND3_DEMO' },
    { 'id': 14640, 'name': 'NA_SE_EN_FLOORMASTER_ATTACK' },
    { 'id': 14641, 'name': 'NA_SE_EN_FLOORMASTER_SM_WALK' },
    { 'id': 14642, 'name': 'NA_SE_EN_FLOORMASTER_SM_DEAD' },
    { 'id': 14643, 'name': 'NA_SE_EN_FLOORMASTER_RESTORE' },
    { 'id': 14644, 'name': 'NA_SE_EN_FLOORMASTER_EXPAND' },
    { 'id': 14645, 'name': 'NA_SE_EN_FLOORMASTER_SPLIT' },
    { 'id': 14646, 'name': 'NA_SE_EN_FLOORMASTER_SM_STICK' },
    { 'id': 14647, 'name': 'NA_SE_EN_FLOORMASTER_SM_LAND' },
    { 'id': 14648, 'name': 'NA_SE_EN_IRONNACK_WAVE_DEMO' },
    { 'id': 14649, 'name': 'NA_SE_EN_IRONNACK_FINGER_DEMO' },
    { 'id': 14650, 'name': 'NA_SE_EN_IRONNACK_ARMOR_HIT' },
    { 'id': 14651, 'name': 'NA_SE_EN_NUTS_CUTBODY' },
    { 'id': 14652, 'name': 'NA_SE_EN_BALINADE_LEVEL' },
    { 'id': 14653, 'name': 'NA_SE_EN_BALINADE_DAMAGE' },
    { 'id': 14654, 'name': 'NA_SE_EN_BALINADE_FAINT' },
    { 'id': 14655, 'name': 'NA_SE_EN_BALINADE_BREAK' },
    { 'id': 14656, 'name': 'NA_SE_EN_BALINADE_DEAD' },
    { 'id': 14657, 'name': 'NA_SE_EN_BALINADE_STICK' },
    { 'id': 14658, 'name': 'NA_SE_EN_BALINADE_THUNDER' },
    { 'id': 14659, 'name': 'NA_SE_EN_BALINADE_BL_SPARK' },
    { 'id': 14660, 'name': 'NA_SE_EN_BALINADE_BL_DEAD' },
    { 'id': 14661, 'name': 'NA_SE_EN_BALINADE_BREAK2' },
    { 'id': 14662, 'name': 'NA_SE_EN_BALINADE_HIT_RINK' },
    { 'id': 14663, 'name': 'NA_SE_EN_GANON_WAVE_GND' },
    { 'id': 14664, 'name': 'NA_SE_EN_AWA_BOUND' },
    { 'id': 14665, 'name': 'NA_SE_EN_AWA_BREAK' },
    { 'id': 14666, 'name': 'NA_SE_EN_BROB_WAVE' },
    { 'id': 14667, 'name': 'NA_SE_EN_NYU_DEAD' },
    { 'id': 14668, 'name': 'NA_SE_EN_EIER_DAMAGE' },
    { 'id': 14669, 'name': 'NA_SE_EN_EIER_DEAD' },
    { 'id': 14670, 'name': 'NA_SE_EN_EIER_FLUTTER' },
    { 'id': 14671, 'name': 'NA_SE_EN_EIER_FLY' },
    { 'id': 14672, 'name': 'NA_SE_EN_SHADEST_TAIKO_LOW' },
    { 'id': 14673, 'name': 'NA_SE_EN_SHADEST_TAIKO_HIGH' },
    { 'id': 14674, 'name': 'NA_SE_EN_SHADEST_CLAP' },
    { 'id': 14675, 'name': 'NA_SE_EN_SHADEST_FLY_ATTACK' },
    { 'id': 14676, 'name': 'NA_SE_EN_PIHAT_UP' },
    { 'id': 14677, 'name': 'NA_SE_EN_PIHAT_FLY' },
    { 'id': 14678, 'name': 'NA_SE_EN_PIHAT_DAMAGE' },
    { 'id': 14679, 'name': 'NA_SE_EN_PIHAT_LAND' },
    { 'id': 14680, 'name': 'NA_SE_EN_BALINADE_HAND_DOWN' },
    { 'id': 14681, 'name': 'NA_SE_EN_BALINADE_HAND_UP' },
    { 'id': 14682, 'name': 'NA_SE_EN_BALINADE_HAND_DAMAGE' },
    { 'id': 14683, 'name': 'NA_SE_EN_BALINADE_HAND_DEAD' },
    { 'id': 14684, 'name': 'NA_SE_EN_GOMA_JR_WALK' },
    { 'id': 14685, 'name': 'NA_SE_EN_GOMA_JR_CRY' },
    { 'id': 14686, 'name': 'NA_SE_EN_GOMA_JR_DAM1' },
    { 'id': 14687, 'name': 'NA_SE_EN_GOMA_JR_DAM2' },
    { 'id': 14688, 'name': 'NA_SE_EN_GOMA_JR_DEAD' },
    { 'id': 14689, 'name': 'NA_SE_EN_GOMA_EGG1' },
    { 'id': 14690, 'name': 'NA_SE_EN_GOMA_EGG2' },
    { 'id': 14691, 'name': 'NA_SE_EN_GANON_BODY_SPARK' },
    { 'id': 14692, 'name': 'NA_SE_EN_SHADEST_HAND_WAVE' },
    { 'id': 14693, 'name': 'NA_SE_EN_SHADEST_CATCH' },
    { 'id': 14694, 'name': 'NA_SE_EN_SHADEST_LAND' },
    { 'id': 14695, 'name': 'NA_SE_EN_SHADEST_HAND_FLY' },
    { 'id': 14696, 'name': 'NA_SE_EN_SHADEST_SHAKEHAND' },
    { 'id': 14697, 'name': 'NA_SE_EN_SHADEST_DAMAGE' },
    { 'id': 14698, 'name': 'NA_SE_EN_SHADEST_DAMAGE_HAND' },
    { 'id': 14699, 'name': 'NA_SE_EN_SHADEST_DISAPPEAR' },
    { 'id': 14700, 'name': 'NA_SE_EN_GANON_CHARGE_MASIC' },
    { 'id': 14701, 'name': 'NA_SE_EN_GANON_THROW_BIG' },
    { 'id': 14702, 'name': 'NA_SE_EN_SHADEST_FREEZE' },
    { 'id': 14703, 'name': 'NA_SE_EN_SHADEST_DEAD' },
    { 'id': 14704, 'name': 'NA_SE_EN_BIMOS_ROLL_HEAD' },
    { 'id': 14705, 'name': 'NA_SE_EN_BIMOS_LAZER' },
    { 'id': 14706, 'name': 'NA_SE_EN_BIMOS_LAZER_GND' },
    { 'id': 14707, 'name': 'NA_SE_EN_BIMOS_AIM' },
    { 'id': 14708, 'name': 'NA_SE_EN_BUBLEWALK_WALK' },
    { 'id': 14709, 'name': 'NA_SE_EN_BUBLEWALK_AIM' },
    { 'id': 14710, 'name': 'NA_SE_EN_BUBLEWALK_REVERSE' },
    { 'id': 14711, 'name': 'NA_SE_EN_BUBLEWALK_DAMAGE' },
    { 'id': 14712, 'name': 'NA_SE_EN_BUBLEWALK_DEAD' },
    { 'id': 14713, 'name': 'NA_SE_EN_YUKABYUN_FLY' },
    { 'id': 14714, 'name': 'NA_SE_EN_FLAME_DAMAGE' },
    { 'id': 14715, 'name': 'NA_SE_EN_TWINROBA_FLY_DEMO' },
    { 'id': 14716, 'name': 'NA_SE_EN_FLAME_KICK' },
    { 'id': 14717, 'name': 'NA_SE_EN_FLAME_RUN' },
    { 'id': 14718, 'name': 'NA_SE_EN_FLAME_ROLL' },
    { 'id': 14719, 'name': 'NA_SE_EN_FLAME_MAN_RUN' },
    { 'id': 14720, 'name': 'NA_SE_EN_FLAME_MAN_DAMAGE' },
    { 'id': 14721, 'name': 'NA_SE_EN_FLAME_LAUGH' },
    { 'id': 14722, 'name': 'NA_SE_EN_FLAME_MAN_SLIDE' },
    { 'id': 14723, 'name': 'NA_SE_EN_FLAME_FIRE_ATTACK' },
    { 'id': 14724, 'name': 'NA_SE_EN_PIHAT_SM_FLY' },
    { 'id': 14725, 'name': 'NA_SE_EN_PIHAT_SM_DEAD' },
    { 'id': 14726, 'name': 'NA_SE_EN_RIVA_APPEAR' },
    { 'id': 14727, 'name': 'NA_SE_EN_AKINDONUTS_HIDE' },
    { 'id': 14728, 'name': 'NA_SE_EN_RIVA_DAMAGE' },
    { 'id': 14729, 'name': 'NA_SE_EN_RIVA_DEAD' },
    { 'id': 14730, 'name': 'NA_SE_EN_RIVA_MOVE' },
    { 'id': 14731, 'name': 'NA_SE_EN_FLAME_MAN_SURP' },
    { 'id': 14732, 'name': 'NA_SE_EN_SHADEST_LAST' },
    { 'id': 14733, 'name': 'NA_SE_EN_SHADEST_MOVE' },
    { 'id': 14734, 'name': 'NA_SE_EN_SHADEST_PRAY' },
    { 'id': 14735, 'name': 'NA_SE_EN_MGANON_ROAR' },
    { 'id': 14736, 'name': 'NA_SE_EN_LIKE_WALK' },
    { 'id': 14737, 'name': 'NA_SE_EN_LIKE_UNARI' },
    { 'id': 14738, 'name': 'NA_SE_EN_LIKE_DRINK' },
    { 'id': 14739, 'name': 'NA_SE_EN_LIKE_EAT' },
    { 'id': 14740, 'name': 'NA_SE_EN_LIKE_THROW' },
    { 'id': 14741, 'name': 'NA_SE_EN_LIKE_DAMAGE' },
    { 'id': 14742, 'name': 'NA_SE_EN_LIKE_DEAD' },
    { 'id': 14743, 'name': 'NA_SE_EN_MGANON_SWORD' },
    { 'id': 14744, 'name': 'NA_SE_EN_GERUDOFT_ATTACK' },
    { 'id': 14745, 'name': 'NA_SE_EN_GERUDOFT_DAMAGE' },
    { 'id': 14746, 'name': 'NA_SE_EN_GERUDOFT_DEAD' },
    { 'id': 14747, 'name': 'NA_SE_EN_MGANON_DAMAGE' },
    { 'id': 14748, 'name': 'NA_SE_EN_ANUBIS_FIRE' },
    { 'id': 14749, 'name': 'NA_SE_EN_ANUBIS_FIREBOMB' },
    { 'id': 14750, 'name': 'NA_SE_EN_MGANON_DEAD1' },
    { 'id': 14751, 'name': 'NA_SE_EN_ANUBIS_DEAD' },
    { 'id': 14752, 'name': 'NA_SE_EN_MUSI_LAND' },
    { 'id': 14753, 'name': 'NA_SE_EN_MGANON_DEAD2' },
    { 'id': 14754, 'name': 'NA_SE_EN_EIER_ATTACK' },
    { 'id': 14755, 'name': 'NA_SE_EN_EIER_CRY' },
    { 'id': 14756, 'name': 'NA_SE_EN_FREEZAD_BREATH' },
    { 'id': 14757, 'name': 'NA_SE_EN_FREEZAD_DAMAGE' },
    { 'id': 14758, 'name': 'NA_SE_EN_FREEZAD_DEAD' },
    { 'id': 14759, 'name': 'NA_SE_EN_DEADHAND_LAUGH' },
    { 'id': 14760, 'name': 'NA_SE_EN_DEADHAND_HIDE' },
    { 'id': 14761, 'name': 'NA_SE_EN_DEADHAND_DAMAGE' },
    { 'id': 14762, 'name': 'NA_SE_EN_DEADHAND_HAND_DEAD' },
    { 'id': 14763, 'name': 'NA_SE_EN_DEADHAND_DEAD' },
    { 'id': 14764, 'name': 'NA_SE_EN_IRONNACK_BREAK_PILLAR2' },
    { 'id': 14765, 'name': 'NA_SE_EN_IRONNACK_BREAK_PILLAR' },
    { 'id': 14766, 'name': 'NA_SE_EN_IRONNACK_HIT_GND' },
    { 'id': 14767, 'name': 'NA_SE_EN_MGANON_BREATH' },
    { 'id': 14768, 'name': 'NA_SE_EN_TWINROBA_LAUGH' },
    { 'id': 14769, 'name': 'NA_SE_EN_TWINROBA_LAUGH2' },
    { 'id': 14770, 'name': 'NA_SE_EN_DUMMY434' },
    { 'id': 14771, 'name': 'NA_SE_EN_TWINROBA_SHOOT_VOICE' },
    { 'id': 14772, 'name': 'NA_SE_EN_TWINROBA_SENSE' },
    { 'id': 14773, 'name': 'NA_SE_EN_TWINROBA_DIE' },
    { 'id': 14774, 'name': 'NA_SE_EN_DUMMY438' },
    { 'id': 14775, 'name': 'NA_SE_EN_TWINROBA_YOUNG_DAMAGE2' },
    { 'id': 14776, 'name': 'NA_SE_EN_TWINROBA_YOUNG_SHOOTVC' },
    { 'id': 14777, 'name': 'NA_SE_EN_TWINROBA_YOUNG_LAUGH' },
    { 'id': 14778, 'name': 'NA_SE_EN_DUMMY442' },
    { 'id': 14779, 'name': 'NA_SE_EN_TWINROBA_YOUNG_WINK' },
    { 'id': 14780, 'name': 'NA_SE_EN_DUMMY444' },
    { 'id': 14781, 'name': 'NA_SE_EN_DUMMY445' },
    { 'id': 14782, 'name': 'NA_SE_EN_IRONNACK_DAMAGE' },
    { 'id': 14783, 'name': 'NA_SE_EN_IRONNACK_DASH' },
    { 'id': 14784, 'name': 'NA_SE_EN_IRONNACK_DEAD' },
    { 'id': 14785, 'name': 'NA_SE_EN_IRONNACK_PULLOUT' },
    { 'id': 14786, 'name': 'NA_SE_EN_IRONNACK_WAKEUP' },
    { 'id': 14787, 'name': 'NA_SE_EN_DUMMY451' },
    { 'id': 14788, 'name': 'NA_SE_EN_DUMMY452' },
    { 'id': 14789, 'name': 'NA_SE_EN_DUMMY453' },
    { 'id': 14790, 'name': 'NA_SE_EN_GERUDOFT_BREATH' },
    { 'id': 14791, 'name': 'NA_SE_EN_GANON_LAUGH' },
    { 'id': 14792, 'name': 'NA_SE_EN_GANON_VOICE_DEMO' },
    { 'id': 14793, 'name': 'NA_SE_EN_GANON_THROW' },
    { 'id': 14794, 'name': 'NA_SE_EN_GANON_AT_RETURN' },
    { 'id': 14795, 'name': 'NA_SE_EN_GANON_HIT_GND' },
    { 'id': 14796, 'name': 'NA_SE_EN_GANON_DAMAGE1' },
    { 'id': 14797, 'name': 'NA_SE_EN_GANON_DAMAGE2' },
    { 'id': 14798, 'name': 'NA_SE_EN_GANON_DOWN' },
    { 'id': 14799, 'name': 'NA_SE_EN_GANON_RESTORE' },
    { 'id': 14800, 'name': 'NA_SE_EN_GANON_DEAD' },
    { 'id': 14801, 'name': 'NA_SE_EN_GANON_BREATH' },
    { 'id': 14802, 'name': 'NA_SE_EN_GANON_TOKETU' },
    { 'id': 14803, 'name': 'NA_SE_EN_GANON_CASBREAK' },
    { 'id': 14804, 'name': 'NA_SE_EN_GANON_BIGMASIC' },
    { 'id': 14805, 'name': 'NA_SE_EN_GANON_DARKWAVE' },
    { 'id': 14806, 'name': 'NA_SE_EN_FANTOM_ST_LAUGH' },
    { 'id': 14807, 'name': 'NA_SE_EN_MGANON_WALK' },
    { 'id': 14808, 'name': 'NA_SE_EN_MGANON_STAND' },
    { 'id': 14809, 'name': 'NA_SE_EN_MGANON_UNARI' },
    { 'id': 14810, 'name': 'NA_SE_EN_STALGOLD_ROLL' },
    { 'id': 14811, 'name': 'NA_SE_EN_KDOOR_WAVE' },
    { 'id': 14812, 'name': 'NA_SE_EN_KDOOR_HIT' },
    { 'id': 14813, 'name': 'NA_SE_EN_KDOOR_BREAK' },
    { 'id': 14814, 'name': 'NA_SE_EN_KDOOR_HIT_GND' },
    { 'id': 14815, 'name': 'NA_SE_EN_MGANON_SWDIMP' },
    { 'id': 14816, 'name': 'NA_SE_EN_STALTU_WAVE' },
    { 'id': 14817, 'name': 'NA_SE_EN_STALTU_DOWN_SET' },
    { 'id': 14818, 'name': 'NA_SE_EN_DUMMY482' },
    { 'id': 14819, 'name': 'NA_SE_EN_GOMA_BJR_LAND' },
    { 'id': 14820, 'name': 'NA_SE_EN_GOMA_BJR_LAND2' },
    { 'id': 14821, 'name': 'NA_SE_EN_GOMA_JR_LAND' },
    { 'id': 14822, 'name': 'NA_SE_EN_GOMA_JR_LAND2' },
    { 'id': 14823, 'name': 'NA_SE_EN_TWINROBA_FIGHT' },
    { 'id': 14824, 'name': 'NA_SE_EN_PO_BIG_CRY' },
    { 'id': 14825, 'name': 'NA_SE_EN_MUSI_SINK' },
    { 'id': 14826, 'name': 'NA_SE_EN_STALGOLD_UP_CRY' },
    { 'id': 14827, 'name': 'NA_SE_EN_GOLON_CRY' },
    { 'id': 14828, 'name': 'NA_SE_EN_MOFER_CORE_DAMAGE' },
    { 'id': 14829, 'name': 'NA_SE_EN_DAIOCTA_LAND_WATER' },
    { 'id': 14830, 'name': 'NA_SE_EN_RIVA_BIG_APPEAR' },
    { 'id': 14831, 'name': 'NA_SE_EN_MONBLIN_HAM_LAND' },
    { 'id': 14832, 'name': 'NA_SE_EN_MUSI_WALK' },
    { 'id': 14833, 'name': 'NA_SE_EN_MIMICK_BREATH' },
    { 'id': 14834, 'name': 'NA_SE_EN_STALWALL_LAUGH' },
  ],
  'sharedSounds': [
    { 'id': 26629, 'name': 'NA_SE_VO_LI_DAMAGE_S', 'fixed': true },
    { 'id': 26636, 'name': 'NA_SE_VO_LI_TAKEN_AWAY', 'fixed': true },
    { 'id': 26644, 'name': 'NA_SE_VO_LI_AUTO_JUMP', 'fixed': true },
    { 'id': 26661, 'name': 'NA_SE_VO_LI_DAMAGE_S_KID', 'fixed': true },
    { 'id': 26668, 'name': 'NA_SE_VO_LI_TAKEN_AWAY_KID', 'fixed': true },
    { 'id': 26653, 'name': 'NA_SE_VO_BL_DOWN', 'fixed': true },
    { 'id': 26624, 'name': 'NA_SE_VO_LI_SWORD_N', 'fixed': true },
    { 'id': 26625, 'name': 'NA_SE_VO_LI_SWORD_L', 'fixed': true },
    { 'id': 26626, 'name': 'NA_SE_VO_LI_LASH', 'fixed': true },
  ],
  'unavailableEntries': [],
};

export const ENEMY_SOUNDS_MM = {
  game: 'mm' as const,
  'size': 50848,
  'crc32': 3490754157,
  nodes: soundNodes(addBlock => {
    addBlock('channel', 0x4281, [withAbsoluteTarget(0x428a), withAbsoluteTarget(0x4295),
      { size: 3, next: false, unsupportedOn: ['oot'] }]);
    addBlock('layer', 0x428a, [withAbsoluteTarget(0x3f98), 3, 4, endInstruction]);
    addBlock('layer', 0x4295, [2, 2, withAbsoluteTarget(0xc1c0, 4), withAbsoluteTarget(0x425a),
      3, withAbsoluteTarget(0x425a), 4, endInstruction]);
    addBlock('layer', 0x3f98, [2, withAbsoluteTarget(0xc1c4, 4), endInstruction]);
    addBlock('layer', 0x425a, [{ size: 2, unsupportedOn: ['oot'] }, endInstruction]);
    addBlock('envelope', 0xc1c0, [{ size: 24, next: false }]);
    addBlock('channel', 0x4c1f, [withAbsoluteTarget(0x4c2a), withAbsoluteTarget(0x4c33), 2, 2, endInstruction]);
    addBlock('layer', 0x4c2a, [2, 1, 4, jump(relativeReference(1, 0x4c2d))]);
    addBlock('layer', 0x4c33, [2, withAbsoluteTarget(0xc070, 4), 4, 3, jump(relativeReference(1, 0x4c3d))]);
    addBlock('channel', 72, [
      withAbsoluteTarget(77, 4, 2),
      2,
      withAbsoluteTarget(126),
      1, 1, 1, 2,
      { size: 2, references: [relativeReference(1, 90)] },
      jump(relativeReference(1, 92)),
      1,
      endInstruction,
      1, 1, 1, 1, 1, 1, 1, 1,
      endInstruction,
    ]);
    addBlock('channel', 126, [
      1,
      { size: 2, references: [relativeReference(1, 135)] },
      withAbsoluteTarget(134, 4, 2),
      2,
      { size: 3, unsupportedOn: ['oot'] },
      { size: 2, references: [relativeReference(1, 151)] },
      withAbsoluteTarget(145, 4, 2),
      2, 2,
      { size: 3, unsupportedOn: ['oot'] },
      { size: 3, unsupportedOn: ['oot'] },
      { size: 2, references: [relativeReference(1, 162)] },
      withAbsoluteTarget(161, 4, 2),
      2,
      { size: 3, unsupportedOn: ['oot'] },
      { size: 2, references: [relativeReference(1, 173)] },
      withAbsoluteTarget(172, 4, 2),
      { size: 2, unsupportedOn: ['oot'] },
      { size: 3, unsupportedOn: ['oot'] },
      { size: 2, references: [relativeReference(1, 184)] },
      withAbsoluteTarget(183, 4, 2),
      2,
      { size: 3, unsupportedOn: ['oot'] },
      withAbsoluteTarget(193, 4, 2),
      4, 1,
      { size: 2, unsupportedOn: ['oot'] },
      endInstruction,
    ]);
    addBlock('channel', 1230, [withAbsoluteTarget(1236), endInstruction]);
    addBlock('layer', 1234, [2, 2, 3, endInstruction]);
    addBlock('layer', 1262, [2, 2, 3, endInstruction]);
    addBlock('layer', 1277, [2, 2, 3, endInstruction]);
    addBlock('layer', 1289, [2, 2, 4, 3, endInstruction]);
    addBlock('layer', 1305, [2, 2, 3, endInstruction]);
    addBlock('layer', 1317, [2, 2, 3, endInstruction]);
    addBlock('layer', 1329, [2, 2, 3, 2, 2, 3, endInstruction]);
    addBlock('layer', 1348, [2, 2, 3, 2, 3, 2, 4, 3, endInstruction]);
    addBlock('layer', 1374, [
      2, 2,
      withAbsoluteTarget(49204, 4),
      3,
      endInstruction,
    ]);
    addBlock('layer', 1390, [2, 2, 3, endInstruction]);
    addBlock('layer', 1402, [2, 2, 3, endInstruction]);
    addBlock('layer', 1414, [2, 2, 3, endInstruction]);
    addBlock('layer', 1429, [2, 2, 4, 3, 2, endInstruction]);
    addBlock('layer', 1447, [2, 2, 4, 3, endInstruction]);
    addBlock('layer', 1463, [2, 2, 3, endInstruction]);
    addBlock('layer', 1475, [2, 2, 3, endInstruction]);
    addBlock('layer', 1490, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 1537, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 1560, [2, 2, 4, 4, 2, endInstruction]);
    addBlock('layer', 1582, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 1602, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1620, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1638, [2, 2, 3, 2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1663, [2, 2, 3, 2, 3, 2, 4, 3, 2, 3, endInstruction]);
    addBlock('layer', 1697, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 1717, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 1737, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1755, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1773, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1791, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 1811, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 1831, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 1878, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1899, [2, 2, 4, 4, 2, endInstruction]);
    addBlock('layer', 1921, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1939, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1957, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 1975, [2, 2, 3, 2, 2, 3, 3, endInstruction]);
    addBlock('layer', 2000, [2, 2, 3, 2, 3, 3, 2, 4, 3, endInstruction]);
    addBlock('layer', 2032, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 2052, [2, 2, 3, 3, 2, endInstruction]);
    addBlock('layer', 2072, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 2090, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 2108, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 2126, [2, 2, 3, 3, endInstruction]);
    addBlock('layer', 2144, [2, 2, 3, 3, endInstruction]);
    addBlock('channel', 2244, [
      withAbsoluteTarget(2251),
      withAbsoluteTarget(2269),
      endInstruction,
    ]);
    addBlock('layer', 2251, [
      2,
      withAbsoluteTarget(49252, 4),
      3, 3, 2, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 2363, [2, withAbsoluteTarget(2369), endInstruction]);
    addBlock('layer', 2369, [
      withAbsoluteTarget(2380),
      4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49204, 4),
      endInstruction,
    ]);
    addBlock('channel', 2426, [
      2,
      withAbsoluteTarget(10792),
      withAbsoluteTarget(2369),
      withAbsoluteTarget(2438),
      endInstruction,
    ]);
    addBlock('layer', 2438, [withAbsoluteTarget(2380), 4, 3, endInstruction]);
    addBlock('channel', 3088, [
      2,
      withAbsoluteTarget(3097),
      withAbsoluteTarget(3107),
      endInstruction,
    ]);
    addBlock('layer', 3097, [2, 4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 3146, [withAbsoluteTarget(3150), endInstruction]);
    addBlock('layer', 3150, [
      2,
      withAbsoluteTarget(49264, 4),
      3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 3489, [withAbsoluteTarget(1234), endInstruction]);
    addBlock('layer', 3493, [2, 2, 2, 2, 4, 2, 3, 2, 3, endInstruction]);
    addBlock('channel', 3516, [
      withAbsoluteTarget(1262),
      endInstruction,
      withAbsoluteTarget(1277),
      endInstruction,
      withAbsoluteTarget(1289),
      endInstruction,
      withAbsoluteTarget(1305),
      endInstruction,
      withAbsoluteTarget(1317),
      endInstruction,
      withAbsoluteTarget(1329),
      endInstruction,
      withAbsoluteTarget(1348),
      endInstruction,
      withAbsoluteTarget(1374),
      endInstruction,
      withAbsoluteTarget(1390),
      endInstruction,
      withAbsoluteTarget(1402),
      endInstruction,
      withAbsoluteTarget(1414),
      endInstruction,
      withAbsoluteTarget(1429),
      withAbsoluteTarget(3493),
      endInstruction,
      withAbsoluteTarget(1447),
      withAbsoluteTarget(3493),
      endInstruction,
      withAbsoluteTarget(1463),
      withAbsoluteTarget(3493),
      endInstruction,
      withAbsoluteTarget(1475),
      endInstruction,
      2,
      withAbsoluteTarget(1490),
      withAbsoluteTarget(3594),
      endInstruction,
    ]);
    addBlock('layer', 3594, [2, 2, 2, 4, 2, 3, 2, 2, 3, endInstruction]);
    addBlock('channel', 3617, [
      withAbsoluteTarget(1537),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1560),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1582),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1602),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1620),
      endInstruction,
      withAbsoluteTarget(1638),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1663),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1697),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1717),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1737),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1755),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1773),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1791),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1811),
      withAbsoluteTarget(3594),
      endInstruction,
      withAbsoluteTarget(1831),
      withAbsoluteTarget(3719),
      endInstruction,
    ]);
    addBlock('layer', 3719, [2, 2, 2, 4, 2, 3, 2, 2, 3, endInstruction]);
    addBlock('channel', 3742, [
      withAbsoluteTarget(1878),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(1899),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(1921),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(1939),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(1957),
      endInstruction,
      withAbsoluteTarget(1975),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(2000),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(2032),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(2052),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(2072),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(2090),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(2108),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(2126),
      withAbsoluteTarget(3719),
      endInstruction,
      withAbsoluteTarget(2144),
      withAbsoluteTarget(3719),
      endInstruction,
    ]);
    addBlock('channel', 3987, [withAbsoluteTarget(3991), endInstruction]);
    addBlock('layer', 3991, [
      2,
      withAbsoluteTarget(49188, 4),
      3, 3, 1,
      withAbsoluteTarget(49280, 4),
      3,
      jump(relativeReference(1, 4008)),
    ]);
    addBlock('channel', 4362, [2, withAbsoluteTarget(4368), endInstruction]);
    addBlock('layer', 4368, [2, 2, 3, 4, 3, endInstruction]);
    addBlock('channel', 4383, [
      withAbsoluteTarget(4393),
      2, 4,
      endInstruction,
    ]);
    addBlock('layer', 4393, [2, 4, 3, endInstruction]);
    addBlock('channel', 4403, [
      withAbsoluteTarget(4435),
      withAbsoluteTarget(4421),
      withAbsoluteTarget(4413),
      endInstruction,
    ]);
    addBlock('layer', 4413, [
      2, 4,
      jump(relativeReference(1, 4415)),
      2, 2, 2, 4, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 4445, [
      withAbsoluteTarget(4479),
      withAbsoluteTarget(4455),
      withAbsoluteTarget(4461),
      endInstruction,
    ]);
    addBlock('layer', 4455, [
      2, 3,
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(48928, 4),
      4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49068, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 4541, [2, withAbsoluteTarget(4547), endInstruction]);
    addBlock('layer', 4547, [2, 4, 4, 3, endInstruction]);
    addBlock('channel', 4561, [2, withAbsoluteTarget(4567), endInstruction]);
    addBlock('layer', 4567, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 4579, [
      2,
      withAbsoluteTarget(4588),
      withAbsoluteTarget(4594),
      endInstruction,
    ]);
    addBlock('layer', 4588, [2, 3, endInstruction, 2, 2, 3, endInstruction]);
    addBlock('channel', 4646, [
      withAbsoluteTarget(4672),
      withAbsoluteTarget(4657),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 4657, [
      2, 2, 1, 4, 4,
      jump(relativeReference(1, 4666)),
      2, 2, 1, 4, 4,
      jump(relativeReference(1, 4681)),
    ]);
    addBlock('channel', 4687, [
      withAbsoluteTarget(4707),
      withAbsoluteTarget(7271),
      withAbsoluteTarget(4697),
      endInstruction,
    ]);
    addBlock('layer', 4697, [
      2, 4, 4, 2,
      withAbsoluteTarget(48996, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 4725, [
      withAbsoluteTarget(4732),
      withAbsoluteTarget(4752),
      endInstruction,
    ]);
    addBlock('layer', 4732, [
      2,
      withAbsoluteTarget(49280, 4),
      4, 4, 4,
      jump(relativeReference(1, 4742)),
      2, 2, 2, 1, 4, 4,
      jump(relativeReference(1, 4763)),
    ]);
    addBlock('channel', 4769, [withAbsoluteTarget(4773), endInstruction]);
    addBlock('layer', 4773, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 4785, [2, withAbsoluteTarget(4791), endInstruction]);
    addBlock('layer', 4791, [2, 4, 3, endInstruction]);
    addBlock('channel', 4801, [
      2,
      withAbsoluteTarget(6322),
      withAbsoluteTarget(4810),
      withAbsoluteTarget(1236),
      withAbsoluteTarget(4816),
      endInstruction,
    ]);
    addBlock('layer', 4816, [2, 4, 3, endInstruction]);
    addBlock('channel', 4826, [
      2,
      withAbsoluteTarget(6354),
      withAbsoluteTarget(4835),
      withAbsoluteTarget(1492),
      withAbsoluteTarget(4841),
      endInstruction,
    ]);
    addBlock('layer', 4841, [2, jump(relativeReference(1, 4816))]);
    addBlock('channel', 4845, [
      2, 2,
      withAbsoluteTarget(6386),
      withAbsoluteTarget(4856),
      withAbsoluteTarget(1833),
      withAbsoluteTarget(4862),
      endInstruction,
    ]);
    addBlock('layer', 4862, [2, jump(relativeReference(1, 4816))]);
    addBlock('channel', 4866, [
      2,
      withAbsoluteTarget(6322),
      3,
      withAbsoluteTarget(4878),
      withAbsoluteTarget(1236),
      withAbsoluteTarget(4886),
      endInstruction,
    ]);
    addBlock('layer', 4886, [2, 4, 3, endInstruction]);
    addBlock('channel', 4896, [
      2, 2,
      withAbsoluteTarget(6354),
      3,
      withAbsoluteTarget(4910),
      withAbsoluteTarget(1492),
      withAbsoluteTarget(4916),
      endInstruction,
    ]);
    addBlock('layer', 4916, [2, jump(relativeReference(1, 4886))]);
    addBlock('channel', 4920, [
      2, 2,
      withAbsoluteTarget(6386),
      3,
      withAbsoluteTarget(4934),
      withAbsoluteTarget(1833),
      withAbsoluteTarget(4940),
      endInstruction,
    ]);
    addBlock('layer', 4940, [2, jump(relativeReference(1, 4886))]);
    addBlock('channel', 4944, [
      2,
      withAbsoluteTarget(6322),
      3,
      withAbsoluteTarget(4956),
      withAbsoluteTarget(1236),
      withAbsoluteTarget(4962),
      endInstruction,
    ]);
    addBlock('layer', 4962, [2, 4, 3, endInstruction]);
    addBlock('channel', 4972, [
      2, 2,
      withAbsoluteTarget(6354),
      3,
      withAbsoluteTarget(4986),
      withAbsoluteTarget(1492),
      withAbsoluteTarget(4992),
      endInstruction,
    ]);
    addBlock('layer', 4992, [2, jump(relativeReference(1, 4962))]);
    addBlock('channel', 4996, [
      2, 2,
      withAbsoluteTarget(6386),
      3,
      withAbsoluteTarget(5010),
      withAbsoluteTarget(1833),
      withAbsoluteTarget(5016),
      endInstruction,
    ]);
    addBlock('layer', 5016, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 5029, [
      withAbsoluteTarget(6322),
      3,
      withAbsoluteTarget(5039),
      withAbsoluteTarget(1236),
      withAbsoluteTarget(5052),
      withAbsoluteTarget(15031),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 5052, [2, 2, 3, endInstruction]);
    addBlock('channel', 5060, [
      2,
      withAbsoluteTarget(6322),
      3,
      withAbsoluteTarget(5072),
      withAbsoluteTarget(1236),
      withAbsoluteTarget(5083),
      withAbsoluteTarget(5089),
      2,
      endInstruction,
    ]);
    addBlock('layer', 5083, [
      2, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49164, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 5099, [
      withAbsoluteTarget(5108),
      withAbsoluteTarget(5106),
      endInstruction,
    ]);
    addBlock('layer', 5106, [
      2, 2,
      withAbsoluteTarget(49144, 4),
      4, 3, 3, 2,
      withAbsoluteTarget(49144, 4),
      4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 5141, [
      { size: 2, unsupportedOn: ['oot'] },
      1, 2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(5174),
      withAbsoluteTarget(5160),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 5160, [
      2,
      withAbsoluteTarget(49176, 4),
      4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49176, 4),
      1, 4, 3,
      jump(relativeReference(1, 5185)),
    ]);
    addBlock('channel', 5190, [
      withAbsoluteTarget(5213),
      withAbsoluteTarget(5201),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 5201, [2, 2, 4, 3, endInstruction, 2, 2, 4, 3, endInstruction]);
    addBlock('channel', 5225, [
      withAbsoluteTarget(5259),
      withAbsoluteTarget(5239),
      withAbsoluteTarget(5279),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 5239, [
      2,
      withAbsoluteTarget(48928, 4),
      2, 1, 4, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(48928, 4),
      2, 1, 4, 3, 3,
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 5285, [
      withAbsoluteTarget(5300),
      withAbsoluteTarget(5296),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 5296, [
      2,
      jump(relativeReference(1, 5302)),
      2,
      withAbsoluteTarget(49012, 4),
      1, 2, 4, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 5352, [
      withAbsoluteTarget(5362),
      2,
      withAbsoluteTarget(5371, 4, 2),
      endInstruction,
    ]);
    addBlock('layer', 5362, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 5451, [
      withAbsoluteTarget(5468),
      withAbsoluteTarget(5458),
      endInstruction,
    ]);
    addBlock('layer', 5458, [
      2, 4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49068, 4),
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 5484, [
      withAbsoluteTarget(5504),
      2,
      withAbsoluteTarget(72),
      2, 1, 2,
      withAbsoluteTarget(72),
      2, 1,
      endInstruction,
    ]);
    addBlock('layer', 5504, [2, 2, 4, 3, 3, endInstruction]);
    addBlock('channel', 5557, [withAbsoluteTarget(5561), endInstruction]);
    addBlock('layer', 5561, [
      2,
      withAbsoluteTarget(49280, 4),
      1, 4, 4,
      jump(relativeReference(1, 5572)),
    ]);
    addBlock('channel', 5578, [withAbsoluteTarget(5582), endInstruction]);
    addBlock('layer', 5582, [2, 2, jump(absoluteReference(1, 3993))]);
    addBlock('channel', 5589, [
      withAbsoluteTarget(5596),
      withAbsoluteTarget(5611),
      endInstruction,
    ]);
    addBlock('layer', 5596, [
      2,
      withAbsoluteTarget(49568, 4),
      2, 1, 4,
      jump(relativeReference(1, 5605)),
      2, 1, 4,
      jump(relativeReference(1, 5614)),
    ]);
    addBlock('channel', 5620, [
      withAbsoluteTarget(5657),
      withAbsoluteTarget(1604),
      2, 4, 1, 2,
      withAbsoluteTarget(5671),
      withAbsoluteTarget(5665, 4, 2),
      withAbsoluteTarget(5667, 4, 2),
      1, 2,
      withAbsoluteTarget(5679),
      withAbsoluteTarget(5668, 4, 2),
      endInstruction,
    ]);
    addBlock('layer', 5657, [
      2,
      withAbsoluteTarget(48928, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('array', 5671, [{ size: 8, next: false }, { size: 8, next: false }]);
    addBlock('table', 6322, [
      {
        size: 32,
        next: false,
        references: [
          absoluteReference(0, 1236),
          absoluteReference(2, 1264),
          absoluteReference(4, 1279),
          absoluteReference(6, 1291),
          absoluteReference(8, 1307),
          absoluteReference(10, 1319),
          absoluteReference(12, 1331),
          absoluteReference(14, 1350),
          absoluteReference(16, 1376),
          absoluteReference(18, 1392),
          absoluteReference(20, 1404),
          absoluteReference(22, 1416),
          absoluteReference(24, 1431),
          absoluteReference(26, 1431),
          absoluteReference(28, 1465),
          absoluteReference(30, 1477),
        ],
        targetPrefix: 2,
      },
      {
        size: 32,
        next: false,
        references: [
          absoluteReference(0, 1492),
          absoluteReference(2, 1539),
          absoluteReference(4, 1562),
          absoluteReference(6, 1584),
          absoluteReference(8, 1604),
          absoluteReference(10, 1622),
          absoluteReference(12, 1640),
          absoluteReference(14, 1665),
          absoluteReference(16, 1699),
          absoluteReference(18, 1719),
          absoluteReference(20, 1739),
          absoluteReference(22, 1757),
          absoluteReference(24, 1757),
          absoluteReference(26, 1757),
          absoluteReference(28, 1793),
          absoluteReference(30, 1813),
        ],
        targetPrefix: 2,
      },
      {
        size: 32,
        next: false,
        references: [
          absoluteReference(0, 1833),
          absoluteReference(2, 1880),
          absoluteReference(4, 1901),
          absoluteReference(6, 1923),
          absoluteReference(8, 1941),
          absoluteReference(10, 1959),
          absoluteReference(12, 1977),
          absoluteReference(14, 2002),
          absoluteReference(16, 2034),
          absoluteReference(18, 2054),
          absoluteReference(20, 2074),
          absoluteReference(22, 2092),
          absoluteReference(24, 2092),
          absoluteReference(26, 2092),
          absoluteReference(28, 2128),
          absoluteReference(30, 2146),
        ],
        targetPrefix: 2,
      },
    ]);
    addBlock('layer', 6782, [2, 2, 4, 3, endInstruction]);
    addBlock('layer', 7271, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 8572, [
      withAbsoluteTarget(8595),
      withAbsoluteTarget(8599),
      withAbsoluteTarget(8582),
      endInstruction,
    ]);
    addBlock('layer', 8582, [
      2, 4, 3, 3,
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(49048, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 8609, [withAbsoluteTarget(8613), endInstruction]);
    addBlock('layer', 8613, [2, 4, 3, endInstruction]);
    addBlock('channel', 8623, [withAbsoluteTarget(8627), endInstruction]);
    addBlock('layer', 8627, [2, 3, 3, endInstruction]);
    addBlock('channel', 8636, [
      2,
      withAbsoluteTarget(49212),
      withAbsoluteTarget(8645),
      endInstruction,
    ]);
    addBlock('layer', 8645, [4, 3, endInstruction]);
    addBlock('channel', 8686, [withAbsoluteTarget(2251), endInstruction]);
    addBlock('channel', 8710, [
      withAbsoluteTarget(8719),
      withAbsoluteTarget(8717),
      endInstruction,
    ]);
    addBlock('layer', 8717, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 8729, [2, withAbsoluteTarget(8735), endInstruction]);
    addBlock('layer', 8735, [2, 3, 2, 3, 3, 3, endInstruction]);
    addBlock('channel', 8752, [
      withAbsoluteTarget(6782),
      withAbsoluteTarget(8759),
      endInstruction,
    ]);
    addBlock('layer', 8759, [
      2,
      withAbsoluteTarget(49048, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 8773, [withAbsoluteTarget(8777), endInstruction]);
    addBlock('layer', 8777, [2, 2, 1, 4, 4, 4, jump(relativeReference(1, 8790))]);
    addBlock('channel', 8844, [
      withAbsoluteTarget(8854),
      withAbsoluteTarget(8868),
      withAbsoluteTarget(8873),
      endInstruction,
    ]);
    addBlock('layer', 8854, [
      2,
      withAbsoluteTarget(49236, 4),
      3, 4,
      endInstruction,
      2,
      jump(absoluteReference(1, 11766)),
      2,
      jump(absoluteReference(1, 11753)),
    ]);
    addBlock('channel', 8895, [
      withAbsoluteTarget(8908),
      withAbsoluteTarget(8918),
      2, 4,
      endInstruction,
    ]);
    addBlock('layer', 8908, [
      2, 4, 3,
      endInstruction,
      { size: 3, unsupportedOn: ['oot'] },
      jump(absoluteReference(1, 2369)),
    ]);
    addBlock('layer', 10497, [4, 3, 4, 4, endInstruction]);
    addBlock('layer', 10792, [2, 2, 3, endInstruction]);
    addBlock('layer', 11738, [2, 3, endInstruction]);
    addBlock('layer', 11753, [
      2,
      withAbsoluteTarget(49028, 4),
      3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(48944, 4),
      3, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 14496, [
      withAbsoluteTarget(14504),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 14504, [
      2, 2,
      withAbsoluteTarget(49236, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('layer', 15031, [2, jump(relativeReference(1, 15037))]);
    addBlock('layer', 15037, [2, jump(relativeReference(1, 15045))]);
    addBlock('layer', 15045, [1, 2, 4, 3, jump(relativeReference(1, 15052))]);
    addBlock('channel', 16301, [
      2,
      withAbsoluteTarget(16313),
      withAbsoluteTarget(11738),
      withAbsoluteTarget(16322),
      endInstruction,
    ]);
    addBlock('layer', 16313, [
      2,
      withAbsoluteTarget(49176, 4),
      jump(absoluteReference(1, 10497)),
      2,
      withAbsoluteTarget(48964, 4),
      2,
      jump(absoluteReference(1, 10497)),
    ]);
    addBlock('channel', 16449, [
      withAbsoluteTarget(16459),
      withAbsoluteTarget(16462),
      withAbsoluteTarget(11738),
      endInstruction,
    ]);
    addBlock('layer', 16459, [
      2,
      endInstruction,
      2,
      withAbsoluteTarget(49176, 4),
      2,
      jump(absoluteReference(1, 10497)),
    ]);
    addBlock('channel', 16518, [withAbsoluteTarget(16524), endInstruction]);
    addBlock('layer', 16524, [2, 3, 3, endInstruction]);
    addBlock('channel', 16771, [
      2,
      withAbsoluteTarget(16787),
      withAbsoluteTarget(16783),
      withAbsoluteTarget(16799),
      endInstruction,
    ]);
    addBlock('layer', 16783, [
      2,
      jump(relativeReference(1, 16791)),
      2, 2,
      withAbsoluteTarget(48964, 4),
      3,
      endInstruction,
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 18049, [
      withAbsoluteTarget(18073),
      withAbsoluteTarget(18056),
      endInstruction,
    ]);
    addBlock('layer', 18056, [
      2,
      withAbsoluteTarget(49280, 4),
      1, 4, 4,
      jump(relativeReference(1, 18067)),
      2,
      withAbsoluteTarget(49280, 4),
      4, 4, 4, 4,
      jump(relativeReference(1, 18075)),
    ]);
    addBlock('channel', 21114, [
      2,
      withAbsoluteTarget(21127),
      withAbsoluteTarget(21142),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 21127, [
      2, 2, 2, 4, 3,
      jump(relativeReference(1, 21133)),
      2, 2, 2, 2, 4, 3,
      jump(relativeReference(1, 21150)),
    ]);
    addBlock('channel', 23618, [
      2,
      withAbsoluteTarget(50004),
      withAbsoluteTarget(23627),
      endInstruction,
    ]);
    addBlock('layer', 23627, [4, 3, endInstruction]);
    addBlock('channel', 23635, [
      2, 1, 2,
      withAbsoluteTarget(23655, 4, 2),
      withAbsoluteTarget(23660),
      withAbsoluteTarget(23657, 4, 2),
      withAbsoluteTarget(23655),
      endInstruction,
    ]);
    addBlock('layer', 23655, [4, endInstruction]);
    addBlock('array', 23660, [{ size: 11, next: false }]);
    addBlock('channel', 23671, [
      2,
      withAbsoluteTarget(23679),
      2,
      endInstruction,
    ]);
    addBlock('layer', 23679, [4, 3, endInstruction]);
    addBlock('channel', 23687, [
      withAbsoluteTarget(23700),
      withAbsoluteTarget(23694),
      endInstruction,
    ]);
    addBlock('layer', 23694, [2, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 23706, [
      withAbsoluteTarget(23718),
      withAbsoluteTarget(23732),
      withAbsoluteTarget(33591),
      2,
      endInstruction,
    ]);
    addBlock('layer', 23718, [2, 1, 4, 3, 3, endInstruction, 2, 1, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 23750, [
      2,
      withAbsoluteTarget(49988),
      withAbsoluteTarget(23759),
      endInstruction,
    ]);
    addBlock('layer', 23759, [4, 3, endInstruction]);
    addBlock('channel', 23767, [withAbsoluteTarget(23771), endInstruction]);
    addBlock('layer', 23771, [2, 3, endInstruction]);
    addBlock('channel', 23777, [2, withAbsoluteTarget(23783), endInstruction]);
    addBlock('layer', 23783, [4, jump(relativeReference(1, 23783))]);
    addBlock('channel', 23789, [
      2,
      withAbsoluteTarget(23798),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 23798, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 23813, [
      2,
      withAbsoluteTarget(23825),
      withAbsoluteTarget(23827),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 23825, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 23842, [
      2,
      withAbsoluteTarget(23854),
      withAbsoluteTarget(23856),
      withAbsoluteTarget(23871),
      endInstruction,
    ]);
    addBlock('layer', 23854, [
      2,
      withAbsoluteTarget(50164, 4),
      4, 3, 3,
      endInstruction,
      withAbsoluteTarget(50164, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 23883, [
      withAbsoluteTarget(23890),
      withAbsoluteTarget(23892),
      endInstruction,
    ]);
    addBlock('layer', 23890, [
      2,
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50164, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 23909, [
      2,
      withAbsoluteTarget(23917),
      2,
      endInstruction,
    ]);
    addBlock('layer', 23917, [
      withAbsoluteTarget(50036, 4),
      4, 3,
      withAbsoluteTarget(50004, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 23940, [withAbsoluteTarget(23944), endInstruction]);
    addBlock('layer', 23944, [
      2,
      withAbsoluteTarget(49988, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 23958, [
      2,
      withAbsoluteTarget(23966),
      2,
      endInstruction,
    ]);
    addBlock('layer', 23966, [
      1,
      withAbsoluteTarget(50020, 4),
      4, 3, 3, 1, 2, 1,
      withAbsoluteTarget(50020, 4),
      4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 24010, [
      2,
      withAbsoluteTarget(24018),
      2,
      endInstruction,
    ]);
    addBlock('layer', 24018, [4, 3, endInstruction]);
    addBlock('channel', 24026, [withAbsoluteTarget(24030), endInstruction]);
    addBlock('layer', 24030, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24047, [
      withAbsoluteTarget(24054),
      withAbsoluteTarget(24066),
      endInstruction,
    ]);
    addBlock('layer', 24054, [
      2, 2, 4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49948, 4),
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 24082, [
      withAbsoluteTarget(24089),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 24089, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24106, [
      withAbsoluteTarget(24134),
      withAbsoluteTarget(24116),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 24116, [2, 1, 4, 3, 4, 3, endInstruction, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24151, [withAbsoluteTarget(24155), endInstruction]);
    addBlock('layer', 24155, [2, 3, endInstruction]);
    addBlock('channel', 24161, [withAbsoluteTarget(24165), endInstruction]);
    addBlock('layer', 24165, [2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 24204, [withAbsoluteTarget(24208), endInstruction]);
    addBlock('layer', 24208, [2, jump(relativeReference(1, 24188))]);
    addBlock('channel', 24212, [withAbsoluteTarget(24216), endInstruction]);
    addBlock('layer', 24216, [2, 3, 3, endInstruction]);
    addBlock('channel', 24225, [withAbsoluteTarget(24229), endInstruction]);
    addBlock('layer', 24229, [2, 3, 3, endInstruction]);
    addBlock('channel', 24238, [
      withAbsoluteTarget(24245),
      withAbsoluteTarget(24165),
      endInstruction,
    ]);
    addBlock('layer', 24245, [2, jump(relativeReference(1, 24165))]);
    addBlock('channel', 24249, [
      withAbsoluteTarget(24256),
      withAbsoluteTarget(24229),
      endInstruction,
    ]);
    addBlock('layer', 24256, [2, 2, jump(relativeReference(1, 24229))]);
    addBlock('channel', 24262, [withAbsoluteTarget(24268), endInstruction]);
    addBlock('layer', 24266, [2, 2, 3, endInstruction]);
    addBlock('channel', 24274, [
      withAbsoluteTarget(24284),
      withAbsoluteTarget(24301),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 24284, [2, 4, 3, 4, 3, endInstruction, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 24316, [withAbsoluteTarget(24320), endInstruction]);
    addBlock('layer', 24320, [2, 4, 3, endInstruction]);
    addBlock('channel', 24330, [
      withAbsoluteTarget(24340),
      withAbsoluteTarget(24357),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 24340, [2, 4, 3, 4, 3, endInstruction, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 24372, [withAbsoluteTarget(24376), endInstruction]);
    addBlock('layer', 24376, [2, 2, 3, endInstruction]);
    addBlock('channel', 24384, [
      withAbsoluteTarget(24405),
      withAbsoluteTarget(24394),
      withAbsoluteTarget(24421),
      endInstruction,
    ]);
    addBlock('layer', 24394, [
      2, 2, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49948, 4),
      2, 4, 3,
      endInstruction,
      2, 2, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 24438, [
      2,
      withAbsoluteTarget(24449),
      withAbsoluteTarget(24451),
      2,
      endInstruction,
    ]);
    addBlock('layer', 24449, [2, 3, endInstruction]);
    addBlock('channel', 24455, [2, withAbsoluteTarget(24461), endInstruction]);
    addBlock('layer', 24461, [4, jump(relativeReference(1, 24461))]);
    addBlock('channel', 24467, [
      withAbsoluteTarget(24474),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 24474, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24491, [
      2,
      withAbsoluteTarget(24514),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 24501, [
      { size: 3, unsupportedOn: ['oot'] },
      2,
      jump(absoluteReference(1, 24514)),
      { size: 3, unsupportedOn: ['oot'] },
      2, 4,
      jump(relativeReference(1, 24514)),
    ]);
    addBlock('channel', 24520, [withAbsoluteTarget(24529), endInstruction]);
    addBlock('layer', 24524, [{ size: 3, unsupportedOn: ['oot'] }, 2, 2, 4, 3, endInstruction]);
    addBlock('channel', 24539, [
      withAbsoluteTarget(24550),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 24550, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24567, [
      2,
      withAbsoluteTarget(24576),
      withAbsoluteTarget(24584),
      endInstruction,
    ]);
    addBlock('layer', 24576, [4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 24594, [
      withAbsoluteTarget(24601),
      withAbsoluteTarget(24611),
      endInstruction,
    ]);
    addBlock('layer', 24601, [2, 4, 3, endInstruction, 2, 2, 4, 3, endInstruction]);
    addBlock('channel', 24623, [
      2,
      withAbsoluteTarget(50116),
      withAbsoluteTarget(24638),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 24638, [3, endInstruction]);
    addBlock('channel', 24642, [withAbsoluteTarget(24646), endInstruction]);
    addBlock('layer', 24646, [2, 3, endInstruction]);
    addBlock('channel', 24652, [
      withAbsoluteTarget(24659),
      withAbsoluteTarget(24665),
      endInstruction,
    ]);
    addBlock('layer', 24659, [2, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 24671, [
      2,
      withAbsoluteTarget(50132),
      withAbsoluteTarget(24684),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 24684, [4, jump(relativeReference(1, 24684))]);
    addBlock('channel', 24690, [
      2,
      withAbsoluteTarget(24700),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 24700, [3, 2, jump(relativeReference(1, 24700))]);
    addBlock('channel', 24707, [
      2,
      withAbsoluteTarget(50148),
      withAbsoluteTarget(24720),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 24720, [4, 4, endInstruction]);
    addBlock('channel', 24729, [
      2,
      withAbsoluteTarget(24739),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 24739, [4, 4, endInstruction]);
    addBlock('channel', 24748, [
      2,
      withAbsoluteTarget(24759),
      withAbsoluteTarget(33591),
      2,
      endInstruction,
    ]);
    addBlock('layer', 24759, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24774, [
      withAbsoluteTarget(24783),
      withAbsoluteTarget(33591),
      2,
      endInstruction,
    ]);
    addBlock('layer', 24783, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24800, [
      2,
      withAbsoluteTarget(24813),
      withAbsoluteTarget(24811),
      2,
      endInstruction,
    ]);
    addBlock('layer', 24811, [2, 4, 4, endInstruction]);
    addBlock('channel', 24822, [withAbsoluteTarget(24826), endInstruction]);
    addBlock('layer', 24826, [
      2,
      withAbsoluteTarget(49948, 4),
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 24842, [
      withAbsoluteTarget(24852),
      withAbsoluteTarget(24869),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 24852, [2, 4, 3, 4, 3, endInstruction, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('layer', 24900, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24922, [
      withAbsoluteTarget(33591),
      withAbsoluteTarget(24929),
      endInstruction,
    ]);
    addBlock('layer', 24929, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24946, [
      withAbsoluteTarget(24929),
      endInstruction,
      2,
      withAbsoluteTarget(24956),
      endInstruction,
    ]);
    addBlock('layer', 24956, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 24971, [
      withAbsoluteTarget(24982),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 24982, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 24996, [
      2,
      withAbsoluteTarget(49988),
      withAbsoluteTarget(25005),
      endInstruction,
    ]);
    addBlock('layer', 25005, [4, 3, endInstruction]);
    addBlock('channel', 25013, [
      withAbsoluteTarget(25024),
      withAbsoluteTarget(25036),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 25024, [2, 2, 4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 25046, [
      withAbsoluteTarget(25056),
      withAbsoluteTarget(25068),
      withAbsoluteTarget(25078),
      endInstruction,
    ]);
    addBlock('layer', 25056, [
      2, 2, 4, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49916, 4),
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 25090, [withAbsoluteTarget(25096), endInstruction]);
    addBlock('layer', 25094, [2, 2, 2, 3, 3, endInstruction]);
    addBlock('channel', 25107, [
      2,
      withAbsoluteTarget(49948),
      withAbsoluteTarget(25118),
      2,
      endInstruction,
    ]);
    addBlock('layer', 25118, [2, 4, 4, endInstruction]);
    addBlock('channel', 25129, [
      2,
      withAbsoluteTarget(50148),
      withAbsoluteTarget(25142),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 25142, [4, 3, endInstruction]);
    addBlock('channel', 25150, [
      2,
      withAbsoluteTarget(25159),
      withAbsoluteTarget(25161),
      endInstruction,
    ]);
    addBlock('layer', 25159, [2, 4, endInstruction]);
    addBlock('channel', 25166, [
      2,
      withAbsoluteTarget(50180),
      withAbsoluteTarget(25177),
      2,
      endInstruction,
    ]);
    addBlock('layer', 25177, [4, 3, endInstruction]);
    addBlock('channel', 25185, [
      2,
      withAbsoluteTarget(25193),
      2,
      endInstruction,
    ]);
    addBlock('layer', 25193, [4, 3, endInstruction]);
    addBlock('channel', 25201, [
      2,
      withAbsoluteTarget(25214),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 25214, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 25226, [
      withAbsoluteTarget(25237),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 25237, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 25251, [
      2,
      withAbsoluteTarget(50196),
      withAbsoluteTarget(25260),
      endInstruction,
    ]);
    addBlock('layer', 25260, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 25272, [
      withAbsoluteTarget(25297),
      withAbsoluteTarget(25279),
      endInstruction,
    ]);
    addBlock('layer', 25279, [
      2,
      withAbsoluteTarget(50196, 4),
      1, 4, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(50196, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 25315, [
      2,
      withAbsoluteTarget(25343),
      2,
      withAbsoluteTarget(25344, 4, 2),
      withAbsoluteTarget(25337, 4, 2),
      2,
      withAbsoluteTarget(25343, 4, 2),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 25320)),
    ]);
    addBlock('layer', 25343, [3, jump(relativeReference(1, 25343))]);
    addBlock('channel', 25348, [
      withAbsoluteTarget(33591),
      withAbsoluteTarget(25355),
      endInstruction,
    ]);
    addBlock('layer', 25355, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 25372, [
      withAbsoluteTarget(25382),
      withAbsoluteTarget(25400),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 25382, [
      2, 1, 4, 3, 4, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 25355)),
    ]);
    addBlock('channel', 25404, [withAbsoluteTarget(25408), endInstruction]);
    addBlock('layer', 25408, [
      2,
      withAbsoluteTarget(50212, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 25423, [2, withAbsoluteTarget(25429), endInstruction]);
    addBlock('layer', 25429, [4, 3, endInstruction]);
    addBlock('channel', 25437, [2, withAbsoluteTarget(25443), endInstruction]);
    addBlock('layer', 25443, [4, 3, endInstruction]);
    addBlock('channel', 25451, [withAbsoluteTarget(25457), endInstruction]);
    addBlock('layer', 25455, [2, 2, 3, endInstruction]);
    addBlock('channel', 25463, [2, withAbsoluteTarget(25469), endInstruction]);
    addBlock('layer', 25469, [4, 3, endInstruction]);
    addBlock('channel', 25477, [2, withAbsoluteTarget(25483), endInstruction]);
    addBlock('layer', 25483, [4, 3, endInstruction]);
    addBlock('channel', 25491, [withAbsoluteTarget(25495), endInstruction]);
    addBlock('layer', 25495, [
      2,
      withAbsoluteTarget(50004, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 25505, [2, withAbsoluteTarget(25511), endInstruction]);
    addBlock('layer', 25511, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 25526, [
      withAbsoluteTarget(25534),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 25534, [2, 3, endInstruction]);
    addBlock('channel', 25540, [
      2,
      withAbsoluteTarget(50196),
      withAbsoluteTarget(25557),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 25557, [4, 3, endInstruction]);
    addBlock('channel', 25565, [
      2,
      withAbsoluteTarget(50196),
      withAbsoluteTarget(25582),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 25582, [4, 3, endInstruction]);
    addBlock('channel', 25590, [
      2, 2,
      withAbsoluteTarget(25601),
      withAbsoluteTarget(25603),
      endInstruction,
    ]);
    addBlock('layer', 25601, [2, 3, endInstruction]);
    addBlock('channel', 25607, [
      2,
      withAbsoluteTarget(49948),
      withAbsoluteTarget(25616),
      endInstruction,
    ]);
    addBlock('layer', 25616, [4, 3, endInstruction]);
    addBlock('channel', 25624, [
      withAbsoluteTarget(25631),
      withAbsoluteTarget(25645),
      endInstruction,
    ]);
    addBlock('layer', 25631, [
      2,
      withAbsoluteTarget(50004, 4),
      4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(50052, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 25659, [
      2,
      withAbsoluteTarget(25671),
      withAbsoluteTarget(25673),
      withAbsoluteTarget(25675),
      endInstruction,
    ]);
    addBlock('layer', 25671, [2, 2, 3, endInstruction]);
    addBlock('channel', 25679, [2, withAbsoluteTarget(25685), endInstruction]);
    addBlock('layer', 25685, [4, 3, endInstruction]);
    addBlock('channel', 25693, [
      2,
      withAbsoluteTarget(25701),
      2,
      endInstruction,
    ]);
    addBlock('layer', 25701, [4, 3, endInstruction]);
    addBlock('channel', 25709, [
      2,
      withAbsoluteTarget(50020),
      withAbsoluteTarget(25718),
      endInstruction,
    ]);
    addBlock('layer', 25718, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 25733, [
      2,
      withAbsoluteTarget(25746),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 25746, [4, 4, endInstruction]);
    addBlock('channel', 25755, [withAbsoluteTarget(25759), endInstruction]);
    addBlock('layer', 25759, [2, 3, endInstruction]);
    addBlock('channel', 25765, [withAbsoluteTarget(25769), endInstruction]);
    addBlock('layer', 25769, [2, 2, 4, endInstruction]);
    addBlock('channel', 25778, [withAbsoluteTarget(25784), 2, endInstruction]);
    addBlock('layer', 25784, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 25796, [
      2,
      withAbsoluteTarget(25805),
      withAbsoluteTarget(25813),
      endInstruction,
    ]);
    addBlock('layer', 25805, [4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 25823, [
      2,
      withAbsoluteTarget(25832),
      withAbsoluteTarget(25840),
      endInstruction,
    ]);
    addBlock('layer', 25832, [4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 25850, [2, withAbsoluteTarget(25856), endInstruction]);
    addBlock('layer', 25856, [1, 4, 2, 3, 2, 3, jump(relativeReference(1, 25868))]);
    addBlock('channel', 25873, [
      withAbsoluteTarget(25889),
      withAbsoluteTarget(25880),
      endInstruction,
    ]);
    addBlock('layer', 25880, [
      2, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49988, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 25903, [
      withAbsoluteTarget(25913),
      withAbsoluteTarget(25923),
      withAbsoluteTarget(25935),
      endInstruction,
    ]);
    addBlock('layer', 25913, [
      2, 4, 3,
      endInstruction,
      2, 3, 3, 3,
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 25941, [
      withAbsoluteTarget(25955),
      withAbsoluteTarget(25979),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 25955, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 25969, [
      withAbsoluteTarget(25974),
      jump(relativeReference(1, 25947)),
    ]);
    addBlock('layer', 25974, [2, jump(relativeReference(1, 25955))]);
    addBlock('layer', 25979, [2, 3, 3, endInstruction]);
    addBlock('channel', 25988, [withAbsoluteTarget(25992), endInstruction]);
    addBlock('layer', 25992, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 26006, [
      withAbsoluteTarget(33591),
      withAbsoluteTarget(26019),
      withAbsoluteTarget(26021),
      withAbsoluteTarget(26043),
      endInstruction,
    ]);
    addBlock('layer', 26019, [
      2, 2, 2, 4, 3, 4, 3, 3,
      endInstruction,
      2, 1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 26057, [
      jump(relativeReference(1, 26009)),
      2,
      withAbsoluteTarget(26065),
      endInstruction,
    ]);
    addBlock('layer', 26065, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 26077, [
      2,
      withAbsoluteTarget(26087),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26087, [4, 3, endInstruction]);
    addBlock('channel', 26095, [
      withAbsoluteTarget(26102),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 26102, [2, 4, 3, 4, 3, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 26133, [withAbsoluteTarget(26137), endInstruction]);
    addBlock('layer', 26137, [2, 2, jump(relativeReference(1, 26104))]);
    addBlock('channel', 26143, [
      2,
      withAbsoluteTarget(26156),
      withAbsoluteTarget(50116),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26156, [3, endInstruction]);
    addBlock('channel', 26160, [2, withAbsoluteTarget(26166), endInstruction]);
    addBlock('layer', 26166, [4, 3, endInstruction]);
    addBlock('channel', 26174, [
      2,
      withAbsoluteTarget(26187),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26187, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 26199, [
      2,
      withAbsoluteTarget(26212),
      withAbsoluteTarget(50164),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26212, [3, jump(relativeReference(1, 26212))]);
    addBlock('channel', 26217, [withAbsoluteTarget(26221), endInstruction]);
    addBlock('layer', 26221, [
      2,
      withAbsoluteTarget(50068, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 26239, [withAbsoluteTarget(26243), endInstruction]);
    addBlock('layer', 26243, [2, jump(relativeReference(1, 26221))]);
    addBlock('channel', 26248, [
      2,
      withAbsoluteTarget(26261),
      withAbsoluteTarget(50180),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26261, [1, 4, 3, 3, jump(relativeReference(1, 26261))]);
    addBlock('channel', 26274, [2, withAbsoluteTarget(26280), endInstruction]);
    addBlock('layer', 26280, [
      1,
      withAbsoluteTarget(50020, 4),
      4, 3, 3, 1, 2, 1,
      withAbsoluteTarget(50020, 4),
      4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 26314, [2, withAbsoluteTarget(26320), endInstruction]);
    addBlock('layer', 26320, [4, 3, endInstruction]);
    addBlock('channel', 26328, [2, withAbsoluteTarget(26334), endInstruction]);
    addBlock('layer', 26334, [2, 4, jump(relativeReference(1, 26336))]);
    addBlock('channel', 26342, [
      2,
      withAbsoluteTarget(26361),
      withAbsoluteTarget(26351),
      endInstruction,
    ]);
    addBlock('layer', 26351, [2, 4, 3, endInstruction, 2, 2, 3, endInstruction]);
    addBlock('channel', 26369, [
      2,
      withAbsoluteTarget(26379),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26379, [4, 3, endInstruction]);
    addBlock('channel', 26387, [
      withAbsoluteTarget(26407),
      withAbsoluteTarget(26397),
      withAbsoluteTarget(26412),
      endInstruction,
    ]);
    addBlock('layer', 26397, [
      2, 4, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 26397)),
    ]);
    addBlock('layer', 26412, [2, 4, 3, endInstruction]);
    addBlock('channel', 26422, [
      2,
      withAbsoluteTarget(26431),
      withAbsoluteTarget(50052),
      endInstruction,
    ]);
    addBlock('layer', 26431, [4, 3, 3, endInstruction]);
    addBlock('channel', 26442, [
      2,
      withAbsoluteTarget(26453),
      withAbsoluteTarget(26451),
      endInstruction,
    ]);
    addBlock('layer', 26451, [2, 4, 3, endInstruction]);
    addBlock('channel', 26461, [
      withAbsoluteTarget(23890),
      endInstruction,
      2,
      withAbsoluteTarget(26471),
      endInstruction,
    ]);
    addBlock('layer', 26471, [4, 3, endInstruction]);
    addBlock('channel', 26479, [
      withAbsoluteTarget(26506),
      withAbsoluteTarget(26493),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26493, [2, 4, 3, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 26516, [2, withAbsoluteTarget(26522), endInstruction]);
    addBlock('layer', 26522, [4, 3, endInstruction]);
    addBlock('channel', 26530, [2, withAbsoluteTarget(26536), endInstruction]);
    addBlock('layer', 26536, [4, 3, endInstruction]);
    addBlock('channel', 26544, [2, withAbsoluteTarget(26550), endInstruction]);
    addBlock('layer', 26550, [4, 3, endInstruction]);
    addBlock('channel', 26558, [
      2,
      withAbsoluteTarget(26568),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26568, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 26582, [
      withAbsoluteTarget(26594),
      withAbsoluteTarget(26592),
      withAbsoluteTarget(26608),
      endInstruction,
    ]);
    addBlock('layer', 26592, [
      2, 2,
      withAbsoluteTarget(50084, 4),
      4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(50084, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 26622, [
      2,
      withAbsoluteTarget(26632),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26632, [4, jump(relativeReference(1, 26632))]);
    addBlock('channel', 26638, [
      2,
      withAbsoluteTarget(26648),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26648, [4, jump(relativeReference(1, 26648))]);
    addBlock('channel', 26654, [2, withAbsoluteTarget(26660), endInstruction]);
    addBlock('layer', 26660, [4, jump(relativeReference(1, 26660))]);
    addBlock('channel', 26666, [
      withAbsoluteTarget(38708),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(26687),
      withAbsoluteTarget(26689),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26687, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 26700, [
      withAbsoluteTarget(26717),
      withAbsoluteTarget(26707),
      endInstruction,
    ]);
    addBlock('layer', 26707, [
      2, 4, 3,
      endInstruction,
      2,
      jump(relativeReference(1, 26707)),
    ]);
    addBlock('channel', 26721, [
      withAbsoluteTarget(26729),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26729, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 26743, [
      withAbsoluteTarget(26757),
      withAbsoluteTarget(25355),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26757, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 26771, [2, withAbsoluteTarget(26777), endInstruction]);
    addBlock('layer', 26777, [
      3, 3, 3, 3, 3, 3, 3,
      jump(relativeReference(1, 26777)),
    ]);
    addBlock('channel', 26800, [
      2,
      withAbsoluteTarget(26809),
      withAbsoluteTarget(50100),
      endInstruction,
    ]);
    addBlock('layer', 26809, [3, 3, 3, 3, jump(relativeReference(1, 26809))]);
    addBlock('channel', 26823, [
      withAbsoluteTarget(24900),
      withAbsoluteTarget(26757),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(48928),
      withAbsoluteTarget(26849),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 26849, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 26864, [
      withAbsoluteTarget(24852),
      withAbsoluteTarget(24982),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
      withAbsoluteTarget(26886),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26886, [2, 1, 2, 4, 3, 3, endInstruction]);
    addBlock('channel', 26902, [
      withAbsoluteTarget(39617),
      withAbsoluteTarget(37285),
      withAbsoluteTarget(33591),
      endInstruction,
      withAbsoluteTarget(39569),
      withAbsoluteTarget(37285),
      withAbsoluteTarget(33591),
      endInstruction,
      withAbsoluteTarget(26926),
      endInstruction,
    ]);
    addBlock('layer', 26926, [
      2,
      withAbsoluteTarget(49964, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 26936, [
      withAbsoluteTarget(26947),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 26947, [2, 3, endInstruction]);
    addBlock('channel', 26953, [
      withAbsoluteTarget(23944),
      withAbsoluteTarget(26947),
      endInstruction,
      2,
      withAbsoluteTarget(26966),
      endInstruction,
    ]);
    addBlock('layer', 26966, [4, 3, endInstruction]);
    addBlock('channel', 26974, [
      withAbsoluteTarget(26981),
      withAbsoluteTarget(25078),
      endInstruction,
    ]);
    addBlock('layer', 26981, [2, 4, 3, endInstruction]);
    addBlock('channel', 26991, [
      2,
      withAbsoluteTarget(27000),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 27000, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 27012, [
      2,
      withAbsoluteTarget(27021),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 27021, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 27033, [2, withAbsoluteTarget(27039), endInstruction]);
    addBlock('layer', 27039, [3, endInstruction]);
    addBlock('channel', 27043, [
      withAbsoluteTarget(27050),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 27050, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 27064, [
      withAbsoluteTarget(27071),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 27071, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 27085, [
      withAbsoluteTarget(27093),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27093, [2, 2, 3, 3, endInstruction]);
    addBlock('channel', 27104, [
      withAbsoluteTarget(27112),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27112, [2, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 27129, [2, withAbsoluteTarget(27135), endInstruction]);
    addBlock('layer', 27135, [4, 3, endInstruction]);
    addBlock('channel', 27143, [withAbsoluteTarget(27147), endInstruction]);
    addBlock('layer', 27147, [2, 2, 3, endInstruction]);
    addBlock('channel', 27155, [
      withAbsoluteTarget(27162),
      withAbsoluteTarget(27164),
      endInstruction,
    ]);
    addBlock('layer', 27162, [2, 2, 2, 3, endInstruction]);
    addBlock('channel', 27172, [
      withAbsoluteTarget(27179),
      withAbsoluteTarget(27189),
      endInstruction,
    ]);
    addBlock('layer', 27179, [2, 4, 3, endInstruction, 2, 2, 2, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 27211, [2, withAbsoluteTarget(27217), endInstruction]);
    addBlock('layer', 27217, [3, endInstruction]);
    addBlock('channel', 27221, [
      2,
      withAbsoluteTarget(27231),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27231, [
      withAbsoluteTarget(50228, 4),
      4,
      jump(relativeReference(1, 27235)),
    ]);
    addBlock('channel', 27241, [
      withAbsoluteTarget(27249),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27249, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 27261, [withAbsoluteTarget(27265), endInstruction]);
    addBlock('layer', 27265, [2, 3, endInstruction]);
    addBlock('channel', 27271, [
      withAbsoluteTarget(27285),
      withAbsoluteTarget(27303),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27285, [2, 4, 3, 4, 4, endInstruction, 2, 1, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 27321, [
      2,
      { size: 2, unsupportedOn: ['oot'] },
      1,
      withAbsoluteTarget(27333),
      withAbsoluteTarget(27335),
      endInstruction,
    ]);
    addBlock('layer', 27333, [2, 1, 4, jump(relativeReference(1, 27336))]);
    addBlock('channel', 27342, [2, withAbsoluteTarget(27348), endInstruction]);
    addBlock('layer', 27348, [3, jump(relativeReference(1, 27348))]);
    addBlock('channel', 27353, [
      2,
      withAbsoluteTarget(27362),
      withAbsoluteTarget(27364),
      endInstruction,
    ]);
    addBlock('layer', 27362, [2, 4, endInstruction]);
    addBlock('channel', 27369, [
      withAbsoluteTarget(27385),
      withAbsoluteTarget(27399),
      withAbsoluteTarget(33591),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27385, [2, 1, 4, 3, 3, endInstruction, 2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 27413, [
      withAbsoluteTarget(27429),
      withAbsoluteTarget(27399),
      withAbsoluteTarget(33591),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27429, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 27442, [
      withAbsoluteTarget(27452),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27452, [2, 4, 3, endInstruction]);
    addBlock('channel', 27462, [endInstruction]);
    addBlock('channel', 27554, [
      2, 2,
      withAbsoluteTarget(27566),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27566, [2, 3, 4, 3, 3, 4, 3, endInstruction]);
    addBlock('channel', 27589, [
      2,
      withAbsoluteTarget(50132),
      2, 2, 2, 2,
      withAbsoluteTarget(24684),
      endInstruction,
      2, 1, 2, 2,
      withAbsoluteTarget(27639),
      withAbsoluteTarget(27650),
      2, 2, 2,
      withAbsoluteTarget(72),
      1,
      withAbsoluteTarget(27623),
      withAbsoluteTarget(27645),
      withAbsoluteTarget(27658),
      endInstruction,
    ]);
    addBlock('layer', 27639, [
      4,
      jump(relativeReference(1, 27639)),
      4,
      endInstruction,
      2, 4,
      jump(relativeReference(1, 27652)),
      4,
      endInstruction,
    ]);
    addBlock('channel', 27663, [2, withAbsoluteTarget(27669), endInstruction]);
    addBlock('layer', 27669, [2, 4, 3, endInstruction]);
    addBlock('channel', 27679, [
      2,
      withAbsoluteTarget(27688),
      withAbsoluteTarget(27698),
      endInstruction,
    ]);
    addBlock('layer', 27688, [2, 4, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 27704, [
      2,
      withAbsoluteTarget(27721),
      withAbsoluteTarget(33591),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 27721, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 27735, [
      2, 2,
      withAbsoluteTarget(27753),
      withAbsoluteTarget(27776),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27753, [
      2, 4, 3, 3, 3, 1, 3, 3,
      endInstruction,
      2, 2, 4, 3, 3, 3, 1, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 27801, [withAbsoluteTarget(27805), endInstruction]);
    addBlock('layer', 27805, [2, 3, endInstruction]);
    addBlock('channel', 27811, [
      withAbsoluteTarget(27823),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 27823, [2, 3, 2, 4, 3, endInstruction]);
    addBlock('channel', 27838, [
      withAbsoluteTarget(27850),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 27850, [2, 3, endInstruction]);
    addBlock('channel', 27856, [
      withAbsoluteTarget(27828),
      4, 4,
      endInstruction,
      withAbsoluteTarget(27872),
      endInstruction,
    ]);
    addBlock('layer', 27872, [2, 3, endInstruction]);
    addBlock('channel', 27878, [withAbsoluteTarget(27882), endInstruction]);
    addBlock('layer', 27882, [{ size: 3, unsupportedOn: ['oot'] }, 2, 3, endInstruction]);
    addBlock('channel', 27891, [
      withAbsoluteTarget(27303),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
      withAbsoluteTarget(27913),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27913, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 27930, [withAbsoluteTarget(27934), endInstruction]);
    addBlock('layer', 27934, [2, 4, endInstruction]);
    addBlock('channel', 27941, [withAbsoluteTarget(27945), endInstruction]);
    addBlock('layer', 27945, [2, 3, endInstruction]);
    addBlock('channel', 27951, [
      withAbsoluteTarget(27964),
      withAbsoluteTarget(27962),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 27962, [2, 2, 3, 3, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 27988, [
      2,
      withAbsoluteTarget(28003),
      withAbsoluteTarget(28001),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28001, [2, 2, 4, jump(relativeReference(1, 28005))]);
    addBlock('channel', 28012, [
      withAbsoluteTarget(28020),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28020, [2, 1, 4, jump(relativeReference(1, 28023))]);
    addBlock('channel', 28030, [2, withAbsoluteTarget(28036), endInstruction]);
    addBlock('layer', 28036, [4, 3, 3, endInstruction]);
    addBlock('channel', 28047, [
      withAbsoluteTarget(28055),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28055, [4, 2, 4, endInstruction]);
    addBlock('channel', 28066, [
      withAbsoluteTarget(28075),
      withAbsoluteTarget(28085),
      endInstruction,
    ]);
    addBlock('layer', 28073, [2, 2, 1, 4, jump(relativeReference(1, 28078))]);
    addBlock('layer', 28085, [2, 1, 4, jump(relativeReference(1, 28088))]);
    addBlock('channel', 28095, [withAbsoluteTarget(28099), endInstruction]);
    addBlock('layer', 28099, [2, 1, 4, jump(relativeReference(1, 28102))]);
    addBlock('channel', 28109, [withAbsoluteTarget(28113), endInstruction]);
    addBlock('layer', 28113, [2, 3, endInstruction]);
    addBlock('channel', 28119, [withAbsoluteTarget(28123), endInstruction]);
    addBlock('layer', 28123, [2, 4, endInstruction]);
    addBlock('channel', 28130, [
      withAbsoluteTarget(28137),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 28137, [2, 3, endInstruction]);
    addBlock('channel', 28143, [
      withAbsoluteTarget(28150),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 28150, [2, 3, 3, 3, 4, endInstruction]);
    addBlock('channel', 28166, [
      withAbsoluteTarget(28176),
      withAbsoluteTarget(28178),
      withAbsoluteTarget(28190),
      endInstruction,
    ]);
    addBlock('layer', 28176, [
      2, 2,
      withAbsoluteTarget(50260, 4),
      4,
      jump(relativeReference(1, 28184)),
      2,
      withAbsoluteTarget(50244, 4),
      4,
      endInstruction,
    ]);
    addBlock('channel', 28201, [withAbsoluteTarget(28205), endInstruction]);
    addBlock('layer', 28205, [2, 2, 4, endInstruction]);
    addBlock('channel', 28214, [
      2,
      withAbsoluteTarget(28224),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28224, [1, 4, jump(relativeReference(1, 28225))]);
    addBlock('channel', 28231, [
      withAbsoluteTarget(28242),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28242, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 28259, [
      withAbsoluteTarget(28270),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28270, [2, 4, 3, 4, 4, endInstruction]);
    addBlock('channel', 28288, [
      2,
      withAbsoluteTarget(28298),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28298, [3, endInstruction]);
    addBlock('channel', 28302, [2, withAbsoluteTarget(28308), endInstruction]);
    addBlock('layer', 28308, [{ size: 3, unsupportedOn: ['oot'] }, 3, endInstruction]);
    addBlock('channel', 28315, [
      2,
      withAbsoluteTarget(28324),
      withAbsoluteTarget(28328),
      endInstruction,
    ]);
    addBlock('layer', 28324, [3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 28334, [2, withAbsoluteTarget(28340), endInstruction]);
    addBlock('layer', 28340, [3, endInstruction]);
    addBlock('channel', 28344, [
      2, 2, 2,
      withAbsoluteTarget(28369),
      withAbsoluteTarget(28379),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      jump(absoluteReference(1, 28385)),
    ]);
    addBlock('layer', 28369, [
      1, 4, 4,
      endInstruction,
      3,
      jump(absoluteReference(1, 30785)),
    ]);
    addBlock('channel', 28385, [
      2, 2, 2,
      withAbsoluteTarget(28395),
      endInstruction,
    ]);
    addBlock('layer', 28395, [
      withAbsoluteTarget(50304, 4),
      3,
      withAbsoluteTarget(50228, 4),
      3,
      jump(relativeReference(1, 28406)),
    ]);
    addBlock('channel', 28411, [
      2, 2, 2,
      withAbsoluteTarget(28445),
      withAbsoluteTarget(28430),
      withAbsoluteTarget(28435),
      withAbsoluteTarget(28440),
      endInstruction,
    ]);
    addBlock('layer', 28430, [
      2,
      jump(absoluteReference(1, 29872)),
      2,
      jump(absoluteReference(1, 29876)),
      2,
      jump(absoluteReference(1, 29878)),
      2, 1, 4, 3, 4, 3, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3,
      3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
      3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 28569, [
      withAbsoluteTarget(28577),
      endInstruction,
      withAbsoluteTarget(28579),
      endInstruction,
    ]);
    addBlock('layer', 28577, [2, 2, 3, endInstruction]);
    addBlock('channel', 28585, [
      2, 2,
      withAbsoluteTarget(28593),
      endInstruction,
    ]);
    addBlock('layer', 28593, [3, endInstruction]);
    addBlock('channel', 28597, [
      2, 2, 2,
      withAbsoluteTarget(28610),
      withAbsoluteTarget(28616),
      endInstruction,
    ]);
    addBlock('layer', 28610, [2, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 28622, [
      2,
      withAbsoluteTarget(28631),
      withAbsoluteTarget(50100),
      endInstruction,
    ]);
    addBlock('layer', 28631, [3, 3, 3, 3, jump(relativeReference(1, 28631))]);
    addBlock('channel', 28645, [
      2,
      withAbsoluteTarget(28658),
      withAbsoluteTarget(28673),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28658, [
      { size: 3, unsupportedOn: ['oot'] },
      2, 3, 3, 3,
      endInstruction,
      { size: 3, unsupportedOn: ['oot'] },
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 28682, [
      2, 2,
      withAbsoluteTarget(28690),
      endInstruction,
    ]);
    addBlock('layer', 28690, [3, endInstruction]);
    addBlock('channel', 28694, [
      2, 2,
      withAbsoluteTarget(28702),
      endInstruction,
    ]);
    addBlock('layer', 28702, [3, endInstruction]);
    addBlock('channel', 28706, [
      2,
      withAbsoluteTarget(32991, 4, 2),
      withAbsoluteTarget(32976),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(31607),
      withAbsoluteTarget(37285),
      endInstruction,
      2,
      withAbsoluteTarget(33007, 4, 2),
      withAbsoluteTarget(32999),
      endInstruction,
      2,
      withAbsoluteTarget(28750),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28750, [2, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 28767, [
      2, 2, 2,
      withAbsoluteTarget(28799),
      withAbsoluteTarget(28803),
      withAbsoluteTarget(28818),
      withAbsoluteTarget(33591),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(28794),
      endInstruction,
    ]);
    addBlock('layer', 28794, [
      2,
      jump(absoluteReference(1, 28803)),
      2, 2, 2,
      withAbsoluteTarget(50560, 4),
      4, 4,
      endInstruction,
      2, 2, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 28835, [
      2,
      withAbsoluteTarget(28848),
      withAbsoluteTarget(28865),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 28848, [
      { size: 3, unsupportedOn: ['oot'] },
      2, 2, 3, 3, 3,
      endInstruction,
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 28873, [
      2, 2,
      withAbsoluteTarget(28886),
      withAbsoluteTarget(28884),
      endInstruction,
    ]);
    addBlock('layer', 28884, [2, 3, 3, endInstruction]);
    addBlock('channel', 28893, [
      2, 2, 2,
      withAbsoluteTarget(28934),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(28944),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(28946),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(28952),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 28899)),
    ]);
    addBlock('layer', 28934, [
      2, 4, 3,
      endInstruction,
      2, 2, 3,
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 28958, [
      withAbsoluteTarget(28965),
      withAbsoluteTarget(28975),
      endInstruction,
    ]);
    addBlock('layer', 28965, [2, 2, 2, 3, endInstruction, 2, 3, 3, endInstruction]);
    addBlock('channel', 28984, [
      withAbsoluteTarget(28991),
      withAbsoluteTarget(29000),
      endInstruction,
    ]);
    addBlock('layer', 28991, [2, 3, 3, endInstruction, 2, 2, 3, 3, endInstruction]);
    addBlock('channel', 29011, [
      withAbsoluteTarget(29018),
      withAbsoluteTarget(29027),
      endInstruction,
    ]);
    addBlock('layer', 29018, [2, 3, 3, endInstruction, 2, 2, 3, 3, endInstruction]);
    addBlock('channel', 29038, [
      2,
      withAbsoluteTarget(29047),
      withAbsoluteTarget(29055),
      endInstruction,
    ]);
    addBlock('layer', 29047, [
      2, 2,
      withAbsoluteTarget(29063),
      endInstruction,
      2, 2,
      withAbsoluteTarget(29063),
      endInstruction,
      3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 29073, [withAbsoluteTarget(29077), endInstruction]);
    addBlock('layer', 29077, [
      2, 2, 3, 3, 2, 3, 3, 2, 3, 3, 3, 2, 3, 3, 2, 3,
      3, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 29135, [
      withAbsoluteTarget(29144),
      withAbsoluteTarget(29188),
      endInstruction,
    ]);
    addBlock('layer', 29142, [
      2, 2, 3, 3, 3, 2, 2, 2, 3, 3, 2, 2, 3, 3, 2, 2,
      3, 3,
      endInstruction,
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 29196, [
      withAbsoluteTarget(37108),
      withAbsoluteTarget(29203),
      endInstruction,
    ]);
    addBlock('layer', 29203, [2, 3, 3, 3, 2, 2, 3, 3, endInstruction]);
    addBlock('channel', 29225, [
      withAbsoluteTarget(29144),
      endInstruction,
      withAbsoluteTarget(29233),
      endInstruction,
    ]);
    addBlock('layer', 29233, [2, 3, endInstruction]);
    addBlock('channel', 29239, [withAbsoluteTarget(29243), endInstruction]);
    addBlock('layer', 29243, [2, 2, 3, endInstruction]);
    addBlock('channel', 29251, [withAbsoluteTarget(29255), endInstruction]);
    addBlock('layer', 29255, [2, 3, 3, 3, 2, 2, 3, 3, 3, 2, 3, 3, 2, 3, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 29308, [withAbsoluteTarget(29312), endInstruction]);
    addBlock('layer', 29312, [2, 3, 3, 3, 2, 2, 3, 3, endInstruction]);
    addBlock('channel', 29334, [
      2, 2, 2, 2,
      withAbsoluteTarget(29352),
      withAbsoluteTarget(29360),
      withAbsoluteTarget(29368),
      endInstruction,
    ]);
    addBlock('layer', 29352, [
      2, 2,
      withAbsoluteTarget(29374),
      endInstruction,
      2, 2,
      withAbsoluteTarget(29374),
      endInstruction,
      2,
      withAbsoluteTarget(29374),
      endInstruction,
      3, 3,
      endInstruction,
    ]);
    addBlock('channel', 29381, [
      withAbsoluteTarget(37108),
      jump(absoluteReference(1, 37271)),
      withAbsoluteTarget(29394),
      withAbsoluteTarget(25078),
      endInstruction,
    ]);
    addBlock('layer', 29394, [2, 2, 3, endInstruction]);
    addBlock('channel', 29402, [withAbsoluteTarget(29406), endInstruction]);
    addBlock('layer', 29406, [2, 4, 3, endInstruction]);
    addBlock('channel', 29416, [
      withAbsoluteTarget(29424),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 29424, [2, 4, 4, endInstruction]);
    addBlock('channel', 29435, [withAbsoluteTarget(29439), endInstruction]);
    addBlock('layer', 29439, [2, 3, 3, endInstruction]);
    addBlock('channel', 29599, [
      { size: 2, fonts: [1] },
      withAbsoluteTarget(29615),
      withAbsoluteTarget(29617),
      withAbsoluteTarget(29619),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 29615, [2, 2, { size: 3, unsupportedOn: ['oot'] }, 2, 3, endInstruction]);
    addBlock('channel', 29628, [
      { size: 2, fonts: [1] },
      withAbsoluteTarget(29617),
      withAbsoluteTarget(29619),
      2, 2,
      endInstruction,
      { size: 2, fonts: [1] },
      withAbsoluteTarget(29142),
      withAbsoluteTarget(29617),
      withAbsoluteTarget(29619),
      2, 2,
      endInstruction,
      withAbsoluteTarget(25094),
      endInstruction,
      2, 1, 2,
      withAbsoluteTarget(29682),
      2,
      withAbsoluteTarget(72),
      1,
      withAbsoluteTarget(29669),
      withAbsoluteTarget(29688),
      endInstruction,
    ]);
    addBlock('layer', 29682, [
      1, 3,
      jump(relativeReference(1, 29683)),
      4, 4,
      jump(relativeReference(1, 29692)),
    ]);
    addBlock('channel', 29698, [
      withAbsoluteTarget(29714),
      2, 2,
      endInstruction,
      2, 2,
      withAbsoluteTarget(29716),
      endInstruction,
    ]);
    addBlock('layer', 29714, [2, 1, 2, 4, jump(relativeReference(1, 29717))]);
    addBlock('channel', 29726, [
      withAbsoluteTarget(29736),
      withAbsoluteTarget(29736),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 29736, [{ size: 3, unsupportedOn: ['oot'] }, 2, 2, 3, endInstruction]);
    addBlock('channel', 29747, [2, withAbsoluteTarget(29753), endInstruction]);
    addBlock('layer', 29753, [3, endInstruction]);
    addBlock('channel', 29757, [
      2,
      withAbsoluteTarget(29770),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 29770, [4, endInstruction]);
    addBlock('channel', 29775, [
      withAbsoluteTarget(29782),
      withAbsoluteTarget(29788),
      endInstruction,
    ]);
    addBlock('layer', 29782, [2, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 29794, [
      2,
      withAbsoluteTarget(29803),
      withAbsoluteTarget(29788),
      endInstruction,
    ]);
    addBlock('layer', 29803, [4, endInstruction]);
    addBlock('channel', 29808, [
      2,
      withAbsoluteTarget(29821),
      withAbsoluteTarget(29821),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 29821, [4, endInstruction]);
    addBlock('channel', 29826, [
      withAbsoluteTarget(29840),
      withAbsoluteTarget(29850),
      withAbsoluteTarget(29852),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 29840, [2, 4, 3, endInstruction, 2, 2, 3, endInstruction]);
    addBlock('channel', 29858, [
      withAbsoluteTarget(29872),
      withAbsoluteTarget(29876),
      withAbsoluteTarget(29878),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 29872, [
      2,
      jump(relativeReference(1, 29840)),
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 29884, [withAbsoluteTarget(29888), endInstruction]);
    addBlock('layer', 29888, [2, 3, endInstruction]);
    addBlock('channel', 29894, [
      2,
      withAbsoluteTarget(29903),
      withAbsoluteTarget(29903),
      endInstruction,
    ]);
    addBlock('layer', 29903, [1, 2, 3, jump(relativeReference(1, 29904))]);
    addBlock('channel', 29912, [
      2,
      withAbsoluteTarget(29927),
      withAbsoluteTarget(29925),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 29925, [2, 3, endInstruction]);
    addBlock('channel', 29931, [
      2,
      withAbsoluteTarget(29942),
      withAbsoluteTarget(29940),
      endInstruction,
    ]);
    addBlock('layer', 29940, [2, 3, endInstruction]);
    addBlock('channel', 29946, [
      2,
      withAbsoluteTarget(29955),
      withAbsoluteTarget(29955),
      endInstruction,
    ]);
    addBlock('layer', 29955, [4, jump(relativeReference(1, 29955))]);
    addBlock('channel', 29961, [
      2,
      withAbsoluteTarget(29970),
      withAbsoluteTarget(29970),
      endInstruction,
    ]);
    addBlock('layer', 29970, [4, jump(relativeReference(1, 29970))]);
    addBlock('channel', 29976, [
      2,
      withAbsoluteTarget(29985),
      withAbsoluteTarget(29985),
      endInstruction,
    ]);
    addBlock('layer', 29985, [3, jump(relativeReference(1, 29985))]);
    addBlock('channel', 29990, [
      2,
      withAbsoluteTarget(26087),
      withAbsoluteTarget(29736),
      withAbsoluteTarget(29736),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(30025),
      withAbsoluteTarget(30037),
      withAbsoluteTarget(30052),
      withAbsoluteTarget(30069),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 30025, [
      { size: 3, unsupportedOn: ['oot'] },
      2, 1, 4,
      jump(relativeReference(1, 30031)),
      2, 2, 2, 4, 3,
      jump(relativeReference(1, 30043)),
      2, 2, 2, 2, 4, 3,
      jump(relativeReference(1, 30060)),
      2, 2, 2, 2, 4, 3,
      jump(relativeReference(1, 30077)),
    ]);
    addBlock('channel', 30086, [
      2,
      withAbsoluteTarget(30102),
      withAbsoluteTarget(30179),
      withAbsoluteTarget(30241),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 30102, [
      2, 2, 2, 4, 3, 4, 3, 4, 3, 4, 3, 4, 3, 4, 3, 4,
      3, 4, 3, 4, 3, 4, 3,
      endInstruction,
      2, 2, 2, 2, 4, 3, 4, 3, 4, 3, 4, 3, 4, 3, 4, 3,
      4, 3, 4,
      endInstruction,
      2, 2, 2, 2, 4, 3, 4, 3, 4, 3, 4, 3, 4, 3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 30292, [
      2,
      withAbsoluteTarget(30301),
      withAbsoluteTarget(30307),
      endInstruction,
    ]);
    addBlock('layer', 30301, [
      2,
      withAbsoluteTarget(31041),
      endInstruction,
      2,
      withAbsoluteTarget(31041),
      endInstruction,
    ]);
    addBlock('channel', 30313, [
      2, 2, 1, 2,
      withAbsoluteTarget(30327),
      withAbsoluteTarget(30337),
      endInstruction,
    ]);
    addBlock('layer', 30327, [
      2, 2, 2,
      withAbsoluteTarget(30345),
      endInstruction,
      2, 2,
      withAbsoluteTarget(30345),
      endInstruction,
      1, 3, 3, 1, 2, 1, 3, 3, 1, 2, 1, 3, 3, 1,
      endInstruction,
    ]);
    addBlock('channel', 30374, [
      2, 2, 1, 2,
      withAbsoluteTarget(30388),
      withAbsoluteTarget(30398),
      endInstruction,
    ]);
    addBlock('layer', 30388, [
      2, 2, 2,
      withAbsoluteTarget(30406),
      endInstruction,
      2, 2,
      withAbsoluteTarget(30406),
      endInstruction,
      1, 3, 3, 1, 2, 1, 3, 3, 1, 2, 1, 3, 3, 1, 2, 1,
      3, 3, 1, 2, 1, 3, 3, 1, 2, 1, 3, 3, 1,
      endInstruction,
    ]);
    addBlock('channel', 30465, [
      2,
      withAbsoluteTarget(50316),
      2, 1, 2,
      withAbsoluteTarget(30500),
      withAbsoluteTarget(30510),
      withAbsoluteTarget(30520),
      withAbsoluteTarget(30530),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 30475)),
    ]);
    addBlock('layer', 30500, [
      2, 2, 2,
      withAbsoluteTarget(30538),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(30538),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(30538),
      endInstruction,
      2, 2,
      withAbsoluteTarget(30538),
      endInstruction,
      1, 3, 3, 1, 2, 1, 3, 3, 1, 2, 1, 3, 3, 1,
      endInstruction,
    ]);
    addBlock('channel', 30567, [
      2,
      withAbsoluteTarget(50316),
      withAbsoluteTarget(30646),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(30646),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(30646),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(50332),
      withAbsoluteTarget(30646),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(30646),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(30646),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(50288),
      withAbsoluteTarget(30646),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(30646),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(30646),
      endInstruction,
      1, 2, 1, 2,
      withAbsoluteTarget(30665),
      withAbsoluteTarget(30675),
      withAbsoluteTarget(30685),
      withAbsoluteTarget(30695),
      endInstruction,
    ]);
    addBlock('layer', 30665, [
      2, 2, 2,
      withAbsoluteTarget(30538),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(30538),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(30538),
      endInstruction,
      2, 2,
      withAbsoluteTarget(30538),
      endInstruction,
    ]);
    addBlock('channel', 30722, [withAbsoluteTarget(30728), endInstruction]);
    addBlock('layer', 30728, [2, 3, endInstruction]);
    addBlock('channel', 30734, [withAbsoluteTarget(30738), endInstruction]);
    addBlock('layer', 30738, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 30750, [
      withAbsoluteTarget(30757),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 30757, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 30774, [
      withAbsoluteTarget(30785),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 30785, [
      2,
      withAbsoluteTarget(50132, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 30803, [withAbsoluteTarget(30807), endInstruction]);
    addBlock('layer', 30807, [2, 3, endInstruction]);
    addBlock('channel', 30813, [withAbsoluteTarget(30817), endInstruction]);
    addBlock('layer', 30817, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 30829, [
      2,
      withAbsoluteTarget(49932),
      withAbsoluteTarget(30845),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 30845, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 30857, [
      withAbsoluteTarget(30866),
      2,
      withAbsoluteTarget(49972),
      endInstruction,
    ]);
    addBlock('layer', 30866, [4, 3, endInstruction]);
    addBlock('channel', 30874, [
      withAbsoluteTarget(49932),
      withAbsoluteTarget(30888),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 30888, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 30905, [
      withAbsoluteTarget(49932),
      withAbsoluteTarget(30919),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 30919, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 30932, [
      withAbsoluteTarget(49932),
      withAbsoluteTarget(30946),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 30946, [2, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 30964, [
      withAbsoluteTarget(30986),
      withAbsoluteTarget(31001),
      withAbsoluteTarget(30974),
      endInstruction,
    ]);
    addBlock('layer', 30974, [
      2, 2, 4, 3,
      endInstruction,
      2, 2, 4, 3, 3,
      endInstruction,
      2, 3, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 31019, [
      withAbsoluteTarget(30807),
      withAbsoluteTarget(31070),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(31041),
      withAbsoluteTarget(31054),
      2,
      endInstruction,
    ]);
    addBlock('layer', 31039, [
      2, 2, 4, 3,
      jump(relativeReference(1, 31043)),
      2, 2, 3, 3, 3, 3,
      jump(relativeReference(1, 31056)),
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 31080, [
      withAbsoluteTarget(31100),
      withAbsoluteTarget(30807),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(31039),
      withAbsoluteTarget(31052),
      endInstruction,
    ]);
    addBlock('layer', 31100, [2, 3, endInstruction]);
    addBlock('channel', 31106, [
      withAbsoluteTarget(31119),
      withAbsoluteTarget(31129),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31119, [
      2, 4, 3,
      endInstruction,
      2,
      { size: 3, unsupportedOn: ['oot'] },
      3, 3, 3, 3,
      jump(relativeReference(1, 31134)),
    ]);
    addBlock('channel', 31148, [
      withAbsoluteTarget(31160),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 31160, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 31172, [
      withAbsoluteTarget(31180),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31180, [2, 4, 3, endInstruction]);
    addBlock('channel', 31190, [withAbsoluteTarget(31194), endInstruction]);
    addBlock('layer', 31194, [
      2,
      withAbsoluteTarget(49988, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 31208, [withAbsoluteTarget(31212), endInstruction]);
    addBlock('layer', 31212, [
      2,
      withAbsoluteTarget(49988, 4),
      3, 2, 3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 31234, [
      2,
      withAbsoluteTarget(49988),
      withAbsoluteTarget(31252),
      withAbsoluteTarget(31260),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31250, [2, 4, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 31270, [
      2,
      withAbsoluteTarget(49988),
      withAbsoluteTarget(31250),
      withAbsoluteTarget(31286),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31286, [2, 4, 3, endInstruction]);
    addBlock('channel', 31296, [2, withAbsoluteTarget(31302), endInstruction]);
    addBlock('layer', 31302, [2, 4, endInstruction]);
    addBlock('channel', 31309, [2, withAbsoluteTarget(31315), endInstruction]);
    addBlock('layer', 31315, [2, 4, endInstruction]);
    addBlock('channel', 31322, [withAbsoluteTarget(31326), endInstruction]);
    addBlock('layer', 31326, [
      2,
      withAbsoluteTarget(49988, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 31340, [
      2,
      withAbsoluteTarget(31370),
      2,
      withAbsoluteTarget(31377, 4, 2),
      2,
      withAbsoluteTarget(31378, 4, 2),
      2,
      withAbsoluteTarget(31383, 4, 2),
      2,
      withAbsoluteTarget(31380, 4, 2),
      endInstruction,
    ]);
    addBlock('layer', 31370, [2, 2, 4, 4, 2, endInstruction]);
    addBlock('channel', 31385, [withAbsoluteTarget(31389), endInstruction]);
    addBlock('layer', 31389, [2, 3, 2, 3, endInstruction]);
    addBlock('channel', 31400, [withAbsoluteTarget(31404), endInstruction]);
    addBlock('layer', 31404, [2, 3, 3, endInstruction]);
    addBlock('channel', 31413, [
      withAbsoluteTarget(31421),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31421, [2, 2, 1, 4, 3, 4, 2, 3, endInstruction]);
    addBlock('channel', 31443, [withAbsoluteTarget(31447), endInstruction]);
    addBlock('layer', 31447, [2, 4, 4, endInstruction]);
    addBlock('channel', 31458, [
      2,
      withAbsoluteTarget(31471),
      withAbsoluteTarget(31473),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31471, [2, 2, 2, 4, endInstruction]);
    addBlock('channel', 31482, [
      2,
      withAbsoluteTarget(31495),
      withAbsoluteTarget(31497),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31495, [2, 2, 2, 4, endInstruction]);
    addBlock('channel', 31506, [
      2,
      withAbsoluteTarget(31519),
      withAbsoluteTarget(31521),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31519, [2, 2, 2, 4, 4, 3, jump(relativeReference(1, 31525))]);
    addBlock('channel', 31538, [
      withAbsoluteTarget(31553),
      withAbsoluteTarget(31545),
      endInstruction,
    ]);
    addBlock('layer', 31545, [
      2, 2,
      withAbsoluteTarget(31555),
      endInstruction,
      2, 2,
      withAbsoluteTarget(50664, 4),
      4, 3,
      jump(relativeReference(1, 31561)),
    ]);
    addBlock('channel', 31570, [withAbsoluteTarget(31574), endInstruction]);
    addBlock('layer', 31574, [2, 3, endInstruction]);
    addBlock('channel', 31580, [
      withAbsoluteTarget(31591),
      withAbsoluteTarget(31597),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31591, [
      2,
      withAbsoluteTarget(28075),
      endInstruction,
      2,
      withAbsoluteTarget(28085),
      endInstruction,
    ]);
    addBlock('channel', 31603, [withAbsoluteTarget(31607), endInstruction]);
    addBlock('layer', 31607, [{ size: 3, unsupportedOn: ['oot'] }, 2, 3, endInstruction]);
    addBlock('channel', 31616, [
      withAbsoluteTarget(31624),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31624, [2, 1, 3, jump(relativeReference(1, 31627))]);
    addBlock('channel', 31632, [
      withAbsoluteTarget(31656),
      withAbsoluteTarget(31642),
      withAbsoluteTarget(31666),
      endInstruction,
    ]);
    addBlock('layer', 31642, [
      2,
      withAbsoluteTarget(49988, 4),
      4, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 31674, [
      2,
      withAbsoluteTarget(31685),
      withAbsoluteTarget(31689),
      2,
      endInstruction,
    ]);
    addBlock('layer', 31685, [2, 2, 4, 4, endInstruction]);
    addBlock('channel', 31698, [
      2,
      withAbsoluteTarget(31709),
      withAbsoluteTarget(31713),
      2,
      endInstruction,
    ]);
    addBlock('layer', 31709, [2, 2, 4, 4, endInstruction]);
    addBlock('channel', 31722, [
      2,
      withAbsoluteTarget(31794),
      withAbsoluteTarget(31802),
      withAbsoluteTarget(31819),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(31762),
      withAbsoluteTarget(31754),
      withAbsoluteTarget(31748),
      endInstruction,
    ]);
    addBlock('layer', 31748, [
      2, 3,
      endInstruction,
      2, 2,
      withAbsoluteTarget(31770),
      endInstruction,
      2, 2,
      withAbsoluteTarget(31770),
      endInstruction,
      1, 3, 3, 3, 3, 3, 3, 4,
      endInstruction,
      2, 2,
      withAbsoluteTarget(31810),
      endInstruction,
      2, 2,
      withAbsoluteTarget(31810),
      endInstruction,
      4, 4,
      endInstruction,
      2, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 31830, [
      withAbsoluteTarget(31762),
      withAbsoluteTarget(31754),
      withAbsoluteTarget(31748),
      endInstruction,
      withAbsoluteTarget(31851),
      withAbsoluteTarget(31853),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31851, [
      2, 2,
      withAbsoluteTarget(50364, 4),
      2, 1, 4, 4, 4, 4,
      jump(relativeReference(1, 31861)),
    ]);
    addBlock('channel', 31880, [
      withAbsoluteTarget(31891),
      withAbsoluteTarget(31893),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31891, [
      2, 2,
      withAbsoluteTarget(50364, 4),
      1, 4, 4, 4, 4,
      jump(relativeReference(1, 31899)),
    ]);
    addBlock('channel', 31918, [
      withAbsoluteTarget(31938),
      withAbsoluteTarget(31932),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31932, [
      2,
      withAbsoluteTarget(31946),
      endInstruction,
      2, 2,
      withAbsoluteTarget(31946),
      endInstruction,
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 31954, [
      withAbsoluteTarget(31977),
      withAbsoluteTarget(31977),
      withAbsoluteTarget(31971),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 31971, [
      2,
      withAbsoluteTarget(31981),
      endInstruction,
      2, 2, 1, 4, 3, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 31998, [
      2,
      withAbsoluteTarget(32031),
      withAbsoluteTarget(32017),
      withAbsoluteTarget(32023),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32017, [
      2,
      withAbsoluteTarget(32035),
      endInstruction,
      2, 2,
      withAbsoluteTarget(32035),
      endInstruction,
      2, 2, 1, 4, 3, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 32052, [
      withAbsoluteTarget(32063),
      withAbsoluteTarget(32070),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32063, [
      2, 2,
      withAbsoluteTarget(32075),
      2,
      withAbsoluteTarget(32075),
      4, 4, 2,
      jump(relativeReference(1, 32083)),
    ]);
    addBlock('channel', 32087, [
      withAbsoluteTarget(32109),
      withAbsoluteTarget(32107),
      withAbsoluteTarget(32101),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32101, [
      2,
      withAbsoluteTarget(32109),
      endInstruction,
      2, 2,
      withAbsoluteTarget(50652, 4),
      1, 3,
      jump(relativeReference(1, 32116)),
    ]);
    addBlock('channel', 32122, [
      2,
      withAbsoluteTarget(28176),
      withAbsoluteTarget(28178),
      withAbsoluteTarget(32134),
      endInstruction,
    ]);
    addBlock('layer', 32134, [
      2,
      { size: 3, unsupportedOn: ['oot'] },
      withAbsoluteTarget(50244, 4),
      4,
      endInstruction,
    ]);
    addBlock('channel', 32148, [
      2, 2, 2,
      withAbsoluteTarget(28369),
      endInstruction,
      withAbsoluteTarget(32165),
      withAbsoluteTarget(30986),
      endInstruction,
    ]);
    addBlock('layer', 32165, [{ size: 3, unsupportedOn: ['oot'] }, 2, 3, endInstruction]);
    addBlock('channel', 32174, [
      2,
      withAbsoluteTarget(32188),
      withAbsoluteTarget(32183),
      endInstruction,
    ]);
    addBlock('layer', 32183, [4, endInstruction, 2, 4, endInstruction]);
    addBlock('channel', 32195, [
      withAbsoluteTarget(32202),
      withAbsoluteTarget(32212),
      endInstruction,
    ]);
    addBlock('layer', 32202, [2, 3, 4, endInstruction, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 32227, [
      2,
      withAbsoluteTarget(32165),
      withAbsoluteTarget(26687),
      withAbsoluteTarget(26689),
      withAbsoluteTarget(32246),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32246, [
      2,
      withAbsoluteTarget(50380, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 32256, [withAbsoluteTarget(32260), endInstruction]);
    addBlock('layer', 32260, [
      2,
      withAbsoluteTarget(49988, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 32274, [
      withAbsoluteTarget(32294),
      withAbsoluteTarget(32288),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32288, [
      2,
      withAbsoluteTarget(32302),
      endInstruction,
      2, 2,
      withAbsoluteTarget(32302),
      endInstruction,
      1, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 32311, [
      2,
      withAbsoluteTarget(32320),
      withAbsoluteTarget(32345),
      endInstruction,
    ]);
    addBlock('layer', 32320, [2, 1, 4, 3, 4, 3, 4, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 32351, [withAbsoluteTarget(32355), endInstruction]);
    addBlock('layer', 32355, [2, 3, 3, jump(relativeReference(1, 32357))]);
    addBlock('channel', 32365, [withAbsoluteTarget(32369), endInstruction]);
    addBlock('layer', 32369, [2, 3, 3, 2, jump(relativeReference(1, 32371))]);
    addBlock('channel', 32381, [
      withAbsoluteTarget(32389),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32389, [2, 3, 3, 3, endInstruction]);
    addBlock('channel', 32401, [
      withAbsoluteTarget(32418),
      withAbsoluteTarget(32457),
      withAbsoluteTarget(32436),
      withAbsoluteTarget(33611),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32418, [
      2,
      { size: 3, unsupportedOn: ['oot'] },
      3, 3, 3, 2,
      jump(relativeReference(1, 32423)),
      2,
      { size: 3, unsupportedOn: ['oot'] },
      3, 3, 3, 3, 2,
      jump(relativeReference(1, 32441)),
      { size: 3, unsupportedOn: ['oot'] },
      2, 3,
      jump(relativeReference(1, 32462)),
    ]);
    addBlock('channel', 32467, [
      withAbsoluteTarget(32478),
      withAbsoluteTarget(32496),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32478, [
      2,
      { size: 3, unsupportedOn: ['oot'] },
      2, 3, 3, 3,
      jump(relativeReference(1, 32483)),
      2,
      { size: 3, unsupportedOn: ['oot'] },
      2, 3, 3, 3, 3, 3,
      jump(relativeReference(1, 32501)),
    ]);
    addBlock('channel', 32520, [withAbsoluteTarget(32524), endInstruction]);
    addBlock('layer', 32524, [
      2, 3, 3, 2, 3, 3, 2, 3, 3, 2, 3, 3, 2, 3, 3, 2,
      3, 3, 3, 3, 3, 3, 3, 3,
      jump(relativeReference(1, 32572)),
    ]);
    addBlock('channel', 32592, [
      2,
      withAbsoluteTarget(32665),
      withAbsoluteTarget(32622),
      withAbsoluteTarget(32626),
      withAbsoluteTarget(32650),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(32648),
      withAbsoluteTarget(32650),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32622, [
      2, 2, 4, 3, 4, 3, 4, 3,
      endInstruction,
      2, 2,
      { size: 3, unsupportedOn: ['oot'] },
      3, 3, 3,
      endInstruction,
      { size: 3, unsupportedOn: ['oot'] },
      2, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 32680, [
      2, 2, 2,
      withAbsoluteTarget(32713),
      withAbsoluteTarget(32699),
      withAbsoluteTarget(32633),
      withAbsoluteTarget(32706),
      endInstruction,
    ]);
    addBlock('layer', 32699, [
      2, 2,
      jump(absoluteReference(1, 32633)),
      2, 2,
      jump(absoluteReference(1, 32633)),
      2,
      { size: 3, unsupportedOn: ['oot'] },
      2, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 32729, [
      withAbsoluteTarget(31794),
      withAbsoluteTarget(31802),
      endInstruction,
      2, 2,
      withAbsoluteTarget(32753),
      withAbsoluteTarget(32757),
      withAbsoluteTarget(32767),
      withAbsoluteTarget(32777),
      endInstruction,
    ]);
    addBlock('layer', 32753, [
      3,
      endInstruction,
      2, 4, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 32783, [
      2,
      withAbsoluteTarget(32804),
      withAbsoluteTarget(32811),
      withAbsoluteTarget(32824),
      withAbsoluteTarget(32834),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 32785)),
    ]);
    addBlock('layer', 32804, [
      3, 3,
      endInstruction,
      2, 4, 3, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
      2, 1, 3,
      jump(relativeReference(1, 32837)),
    ]);
    addBlock('channel', 32842, [
      2,
      withAbsoluteTarget(32865),
      withAbsoluteTarget(32861),
      withAbsoluteTarget(32871),
      withAbsoluteTarget(32881),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32861, [
      3,
      endInstruction,
      2, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 32891, [
      2,
      withAbsoluteTarget(32917),
      withAbsoluteTarget(32871),
      withAbsoluteTarget(32881),
      withAbsoluteTarget(32910),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 32910, [3, 3, endInstruction, 2, 3, 3, endInstruction]);
    addBlock('channel', 32926, [
      2,
      withAbsoluteTarget(32935),
      withAbsoluteTarget(32941),
      endInstruction,
    ]);
    addBlock('layer', 32935, [2, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 32947, [
      2, 2,
      withAbsoluteTarget(32753),
      withAbsoluteTarget(32757),
      withAbsoluteTarget(32767),
      withAbsoluteTarget(32777),
      endInstruction,
      2, 2,
      withAbsoluteTarget(32991, 4, 2),
      withAbsoluteTarget(32976),
      endInstruction,
    ]);
    addBlock('layer', 32976, [
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50396, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 32993, [2, withAbsoluteTarget(32999), endInstruction]);
    addBlock('layer', 32999, [
      2,
      withAbsoluteTarget(50396, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 33009, [
      2,
      withAbsoluteTarget(32935),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(33031),
      withAbsoluteTarget(33039),
      withAbsoluteTarget(33043),
      endInstruction,
    ]);
    addBlock('layer', 33031, [
      2, 2,
      withAbsoluteTarget(33043),
      endInstruction,
      2, 2, 2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 33053, [
      withAbsoluteTarget(25913),
      withAbsoluteTarget(25935),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(33193),
      withAbsoluteTarget(33217),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(33089),
      withAbsoluteTarget(33141),
      endInstruction,
    ]);
    addBlock('layer', 33089, [
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50396, 4),
      2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3,
      2,
      endInstruction,
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50396, 4),
      2, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2,
      3,
      endInstruction,
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50396, 4),
      2, 2, 2, 3, 2, 3,
      endInstruction,
      2, 4, 4, 4, 4, 4, 4, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 33252, [withAbsoluteTarget(33256), endInstruction]);
    addBlock('layer', 33256, [2, 4, 3, endInstruction]);
    addBlock('channel', 33266, [
      2, 2,
      withAbsoluteTarget(49900),
      withAbsoluteTarget(33283),
      withAbsoluteTarget(33293),
      withAbsoluteTarget(33303),
      endInstruction,
    ]);
    addBlock('layer', 33283, [
      2, 2, 2,
      withAbsoluteTarget(33309),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(33309),
      endInstruction,
      2,
      withAbsoluteTarget(33309),
      endInstruction,
      4,
      endInstruction,
    ]);
    addBlock('channel', 33314, [
      2, 2, 2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(33283),
      withAbsoluteTarget(33293),
      withAbsoluteTarget(33303),
      endInstruction,
      2, 2,
      withAbsoluteTarget(33347),
      withAbsoluteTarget(33357),
      withAbsoluteTarget(33367),
      endInstruction,
    ]);
    addBlock('layer', 33347, [
      2, 2, 2,
      withAbsoluteTarget(33457),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(33457),
      endInstruction,
      2,
      withAbsoluteTarget(33457),
      endInstruction,
    ]);
    addBlock('channel', 33373, [
      2, 2,
      withAbsoluteTarget(33387),
      withAbsoluteTarget(33397),
      withAbsoluteTarget(33407),
      endInstruction,
    ]);
    addBlock('layer', 33387, [
      2, 2, 2,
      withAbsoluteTarget(33457),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(33457),
      endInstruction,
      2, 2,
      withAbsoluteTarget(33457),
      endInstruction,
    ]);
    addBlock('channel', 33415, [
      2, 2,
      withAbsoluteTarget(33429),
      withAbsoluteTarget(33439),
      withAbsoluteTarget(33449),
      endInstruction,
    ]);
    addBlock('layer', 33429, [
      2, 2, 2,
      withAbsoluteTarget(33457),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(33457),
      endInstruction,
      2, 2,
      withAbsoluteTarget(33457),
      endInstruction,
      4,
      endInstruction,
    ]);
    addBlock('channel', 33462, [
      2, 2,
      withAbsoluteTarget(33479),
      withAbsoluteTarget(33503),
      withAbsoluteTarget(33527),
      withAbsoluteTarget(33551),
      endInstruction,
    ]);
    addBlock('layer', 33479, [
      withAbsoluteTarget(50436, 4),
      2, 1, 4, 4, 4, 4,
      endInstruction,
      withAbsoluteTarget(50452, 4),
      2, 1, 4, 4, 4, 4,
      endInstruction,
      withAbsoluteTarget(50408, 4),
      2, 1, 4, 4, 4, 4,
      endInstruction,
      withAbsoluteTarget(50420, 4),
      2, 1, 4, 4, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 33575, [withAbsoluteTarget(33579), endInstruction]);
    addBlock('layer', 33579, [2, 1, 3, jump(relativeReference(1, 33582))]);
    addBlock('channel', 33587, [withAbsoluteTarget(33591), endInstruction]);
    addBlock('layer', 33591, [
      { size: 3, unsupportedOn: ['oot'] },
      { size: 3, unsupportedOn: ['oot'] },
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 33603, [
      withAbsoluteTarget(33611),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 33611, [2, 4, 4, jump(relativeReference(1, 33613))]);
    addBlock('channel', 33623, [
      withAbsoluteTarget(23700),
      2,
      endInstruction,
      withAbsoluteTarget(33637),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 33637, [2, 1, 4, 4, jump(relativeReference(1, 33644))]);
    addBlock('channel', 33650, [withAbsoluteTarget(33656), 2, endInstruction]);
    addBlock('layer', 33656, [2, 4, endInstruction]);
    addBlock('channel', 33663, [
      2, 2, 2,
      withAbsoluteTarget(33673),
      endInstruction,
    ]);
    addBlock('layer', 33673, [1, 4, 4, jump(relativeReference(1, 33678))]);
    addBlock('channel', 33684, [withAbsoluteTarget(33688), endInstruction]);
    addBlock('layer', 33688, [2, 4, endInstruction]);
    addBlock('channel', 33695, [
      2,
      withAbsoluteTarget(33703),
      2,
      endInstruction,
    ]);
    addBlock('layer', 33703, [3, endInstruction]);
    addBlock('channel', 33707, [
      2, 2,
      withAbsoluteTarget(33720),
      withAbsoluteTarget(33718),
      endInstruction,
    ]);
    addBlock('layer', 33718, [
      2,
      withAbsoluteTarget(50712, 4),
      4, 3, 2, 3, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3,
      jump(relativeReference(1, 33756)),
    ]);
    addBlock('channel', 33767, [
      withAbsoluteTarget(33783),
      withAbsoluteTarget(33781),
      withAbsoluteTarget(33798),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 33781, [
      2, 2,
      withAbsoluteTarget(50640, 4),
      4, 4,
      endInstruction,
      2, 3,
      jump(relativeReference(1, 33800)),
    ]);
    addBlock('channel', 33805, [
      2,
      withAbsoluteTarget(28298),
      withAbsoluteTarget(31607),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(33831),
      withAbsoluteTarget(33835),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 33831, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 33843, [
      2,
      withAbsoluteTarget(33926),
      withAbsoluteTarget(33900),
      2, 2, 2, 2,
      withAbsoluteTarget(33911, 4, 2),
      2,
      withAbsoluteTarget(33919, 4, 2),
      2,
      withAbsoluteTarget(33914, 4, 2),
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(33922, 4, 2),
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 33857)),
    ]);
    addBlock('layer', 33900, [
      1, 4, 3, 4, 4, 4, 4,
      jump(relativeReference(1, 33908)),
      2, 1, 2, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 33942, [
      2,
      withAbsoluteTarget(33980, 4, 2),
      2,
      withAbsoluteTarget(33983, 4, 2),
      2,
      withAbsoluteTarget(33986, 4, 2),
      2,
      withAbsoluteTarget(33989, 4, 2),
      2,
      withAbsoluteTarget(33993),
      withAbsoluteTarget(33978),
      withAbsoluteTarget(34012),
      endInstruction,
    ]);
    addBlock('layer', 33978, [
      2, 3, 3, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(50004, 4),
      3, 3, 3, 3,
      endInstruction,
      2, 2, 3, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 34025, [
      2,
      withAbsoluteTarget(34044),
      withAbsoluteTarget(34046),
      withAbsoluteTarget(34075),
      withAbsoluteTarget(34048),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34044, [
      2, 2, 2,
      withAbsoluteTarget(50496, 4),
      1, 4, 3, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 34071, [withAbsoluteTarget(34077), endInstruction]);
    addBlock('layer', 34075, [
      2,
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50512, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 34095, [
      2,
      withAbsoluteTarget(34109),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(34075),
      endInstruction,
    ]);
    addBlock('layer', 34109, [2, 3, endInstruction]);
    addBlock('channel', 34115, [withAbsoluteTarget(34119), endInstruction]);
    addBlock('layer', 34119, [
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50528, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 34137, [
      withAbsoluteTarget(34161),
      withAbsoluteTarget(34159),
      withAbsoluteTarget(33591),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(34075),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34159, [
      2, 2,
      withAbsoluteTarget(50480, 4),
      1, 4, 3, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 34184, [
      2,
      withAbsoluteTarget(34077),
      withAbsoluteTarget(34205),
      withAbsoluteTarget(34203),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34203, [
      2, 2,
      withAbsoluteTarget(50544, 4),
      1, 4, 3, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 34228, [
      2,
      withAbsoluteTarget(34236),
      2,
      endInstruction,
    ]);
    addBlock('layer', 34236, [1, 4, 3, 3, jump(relativeReference(1, 34241))]);
    addBlock('channel', 34249, [
      2, 2,
      withAbsoluteTarget(50576),
      withAbsoluteTarget(34260),
      endInstruction,
    ]);
    addBlock('layer', 34260, [4, 4, endInstruction]);
    addBlock('channel', 34269, [2, withAbsoluteTarget(34275), endInstruction]);
    addBlock('layer', 34275, [
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50576, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 34293, [
      2,
      withAbsoluteTarget(28176),
      withAbsoluteTarget(28178),
      withAbsoluteTarget(28190),
      withAbsoluteTarget(28176),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(34327),
      withAbsoluteTarget(34333),
      withAbsoluteTarget(34339),
      withAbsoluteTarget(34333),
      endInstruction,
    ]);
    addBlock('layer', 34327, [
      2,
      withAbsoluteTarget(28178),
      endInstruction,
      2,
      withAbsoluteTarget(28178),
      endInstruction,
      2,
      withAbsoluteTarget(28190),
      endInstruction,
    ]);
    addBlock('channel', 34345, [
      withAbsoluteTarget(35380),
      endInstruction,
      withAbsoluteTarget(34362),
      withAbsoluteTarget(33591),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34362, [2, 4, 3, endInstruction]);
    addBlock('channel', 34372, [
      2,
      withAbsoluteTarget(34385),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34385, [2, 2, 4, 4, endInstruction]);
    addBlock('channel', 34398, [
      withAbsoluteTarget(34409),
      withAbsoluteTarget(34458),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34409, [
      2, 4, 3, 4, 3, 4, 4, 4, 4, 4, 4, 4, 4,
      endInstruction,
      2, 1, 4, 3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 34476, [
      withAbsoluteTarget(34500),
      2, 2,
      endInstruction,
      withAbsoluteTarget(34492),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34492, [2, 2, 3, endInstruction, 2, 2, 3, endInstruction]);
    addBlock('channel', 34508, [
      2,
      withAbsoluteTarget(34554),
      withAbsoluteTarget(34555, 4, 2),
      2,
      withAbsoluteTarget(34563),
      withAbsoluteTarget(34564, 4, 2),
      2, 2, 2,
      withAbsoluteTarget(34546),
      withAbsoluteTarget(34563),
      withAbsoluteTarget(34554),
      2, 2,
      endInstruction,
      withAbsoluteTarget(34554),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34554, [
      2,
      { size: 3, unsupportedOn: ['oot'] },
      3,
      endInstruction,
      2, 2,
      { size: 3, unsupportedOn: ['oot'] },
      3, 3, 3, 3,
      jump(relativeReference(1, 34570)),
    ]);
    addBlock('channel', 34584, [
      2,
      withAbsoluteTarget(34601),
      withAbsoluteTarget(34602, 4, 2),
      withAbsoluteTarget(34601),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 34601, [
      2, 2,
      withAbsoluteTarget(50592, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 34621, [
      2,
      withAbsoluteTarget(34555, 4, 2),
      withAbsoluteTarget(34602, 4, 2),
      withAbsoluteTarget(34564, 4, 2),
      endInstruction,
      2,
      withAbsoluteTarget(25455),
      withAbsoluteTarget(24266),
      withAbsoluteTarget(34648),
      endInstruction,
    ]);
    addBlock('layer', 34648, [2, 3, endInstruction]);
    addBlock('channel', 34654, [
      withAbsoluteTarget(34669),
      withAbsoluteTarget(34684),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(34699),
      endInstruction,
    ]);
    addBlock('layer', 34669, [
      2, 2, 4, 3, 3,
      endInstruction,
      2, 2, 3, 2, 2, 3,
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 34705, [
      withAbsoluteTarget(34959),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(34976),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(34684),
      withAbsoluteTarget(34669),
      endInstruction,
      withAbsoluteTarget(34735),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 34735, [2, 2, 4, 3, 4, 3, 3, 3, endInstruction]);
    addBlock('channel', 34760, [
      withAbsoluteTarget(34787),
      withAbsoluteTarget(34810),
      withAbsoluteTarget(33591),
      2, 2, 2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(34911),
      endInstruction,
    ]);
    addBlock('layer', 34787, [
      2, 1, 4, 4, 4, 4, 3,
      endInstruction,
      2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
      3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
      3, 3,
      endInstruction,
      2, 2, 4, 3, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 34931, [
      withAbsoluteTarget(34959),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(34691),
      endInstruction,
      withAbsoluteTarget(34959),
      2,
      withAbsoluteTarget(72),
      2, 2,
      withAbsoluteTarget(34976),
      endInstruction,
    ]);
    addBlock('layer', 34959, [
      { size: 3, unsupportedOn: ['oot'] },
      2, 4, 3, 2,
      endInstruction,
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 34982, [
      withAbsoluteTarget(35009),
      withAbsoluteTarget(34997),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 34997, [
      2, 4, 3,
      endInstruction,
      2,
      { size: 3, unsupportedOn: ['oot'] },
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 35018, [
      withAbsoluteTarget(35035),
      withAbsoluteTarget(35035),
      withAbsoluteTarget(33591),
      withAbsoluteTarget(35048),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35035, [
      { size: 3, unsupportedOn: ['oot'] },
      2, 3, 2,
      endInstruction,
      2, 2, 1, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 35059, [
      2,
      withAbsoluteTarget(49948),
      withAbsoluteTarget(34699),
      withAbsoluteTarget(35071),
      endInstruction,
    ]);
    addBlock('layer', 35071, [4, 3, 3, endInstruction]);
    addBlock('channel', 35082, [
      withAbsoluteTarget(35046),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(32991, 4, 2),
      withAbsoluteTarget(32976),
      withAbsoluteTarget(35114),
      4, 4,
      endInstruction,
    ]);
    addBlock('layer', 35114, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 35126, [
      withAbsoluteTarget(35140),
      withAbsoluteTarget(35148),
      withAbsoluteTarget(35154),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35140, [
      2, 2,
      withAbsoluteTarget(35160),
      endInstruction,
      2,
      withAbsoluteTarget(35160),
      endInstruction,
      2,
      withAbsoluteTarget(35160),
      endInstruction,
      2,
      withAbsoluteTarget(50212, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 35175, [
      withAbsoluteTarget(35189),
      withAbsoluteTarget(35197),
      withAbsoluteTarget(35203),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35189, [
      2, 2,
      withAbsoluteTarget(35205),
      endInstruction,
      2,
      withAbsoluteTarget(35205),
      endInstruction,
      2, 2,
      withAbsoluteTarget(50212, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 35220, [withAbsoluteTarget(35227), endInstruction]);
    addBlock('layer', 35227, [2, 2, 3, endInstruction]);
    addBlock('channel', 35235, [
      2,
      withAbsoluteTarget(34974),
      endInstruction,
      2,
      withAbsoluteTarget(35227),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(35227),
      endInstruction,
      withAbsoluteTarget(35007),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(35285),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(35285),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(35007),
      endInstruction,
    ]);
    addBlock('layer', 35285, [2, 2, 2, 3, 4, 3, 3, 4, 3, 2, endInstruction]);
    addBlock('channel', 35314, [
      withAbsoluteTarget(35322),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35322, [
      2,
      withAbsoluteTarget(50212, 4),
      4, 3, 4, 3,
      jump(relativeReference(1, 35328)),
    ]);
    addBlock('channel', 35344, [
      withAbsoluteTarget(35352),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35352, [2, 3, endInstruction]);
    addBlock('channel', 35358, [
      withAbsoluteTarget(35366),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35366, [2, 3, endInstruction]);
    addBlock('channel', 35372, [
      withAbsoluteTarget(35382),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35380, [2, 2, 3, endInstruction]);
    addBlock('channel', 35388, [
      withAbsoluteTarget(35402),
      withAbsoluteTarget(35408),
      withAbsoluteTarget(35410),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35402, [
      2,
      withAbsoluteTarget(35410),
      endInstruction,
      2, 2, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 35425, [withAbsoluteTarget(35437), endInstruction]);
    addBlock('layer', 35429, [
      { size: 3, unsupportedOn: ['oot'] },
      { size: 3, unsupportedOn: ['oot'] },
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 35443, [
      2,
      withAbsoluteTarget(35460),
      withAbsoluteTarget(35458),
      withAbsoluteTarget(23890),
      withAbsoluteTarget(23892),
      endInstruction,
    ]);
    addBlock('layer', 35458, [2, 2, 4, endInstruction]);
    addBlock('channel', 35467, [
      2,
      withAbsoluteTarget(35498),
      withAbsoluteTarget(35506),
      withAbsoluteTarget(35514),
      withAbsoluteTarget(35486),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35486, [
      2,
      { size: 3, unsupportedOn: ['oot'] },
      2, 4,
      endInstruction,
      2, 2,
      withAbsoluteTarget(35516),
      endInstruction,
      2, 2,
      withAbsoluteTarget(35516),
      endInstruction,
      2, 2,
      withAbsoluteTarget(50212, 4),
      4, 4,
      jump(relativeReference(1, 35522)),
    ]);
    addBlock('channel', 35532, [
      2,
      withAbsoluteTarget(35550),
      withAbsoluteTarget(35558),
      withAbsoluteTarget(35566),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35548, [
      2, 2, 2,
      withAbsoluteTarget(35205),
      endInstruction,
      2, 2,
      withAbsoluteTarget(35205),
      endInstruction,
      2,
      withAbsoluteTarget(35205),
      endInstruction,
    ]);
    addBlock('channel', 35572, [
      2,
      withAbsoluteTarget(35548),
      withAbsoluteTarget(35558),
      withAbsoluteTarget(35591),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35591, [
      2,
      withAbsoluteTarget(50608, 4),
      2, 1, 4, 4, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 35617, [
      2,
      withAbsoluteTarget(35550),
      withAbsoluteTarget(35558),
      withAbsoluteTarget(35636),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35636, [2, 2, 1, 4, 3, endInstruction]);
    addBlock('channel', 35649, [
      2, 2, 2,
      withAbsoluteTarget(35659),
      endInstruction,
    ]);
    addBlock('layer', 35659, [2, 3, endInstruction]);
    addBlock('channel', 35665, [
      2,
      withAbsoluteTarget(28073),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(35429),
      withAbsoluteTarget(35687),
      withAbsoluteTarget(35707),
      endInstruction,
    ]);
    addBlock('layer', 35687, [
      { size: 3, unsupportedOn: ['oot'] },
      { size: 3, unsupportedOn: ['oot'] },
      2, 2, 3, 3, 3,
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 35713, [
      withAbsoluteTarget(35723),
      withAbsoluteTarget(24601),
      withAbsoluteTarget(24611),
      endInstruction,
    ]);
    addBlock('layer', 35723, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 35735, [
      withAbsoluteTarget(35746),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35746, [2, 1, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 35764, [
      withAbsoluteTarget(35775),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35775, [2, 4, 4, endInstruction]);
    addBlock('channel', 35786, [
      2, 2,
      withAbsoluteTarget(35800),
      withAbsoluteTarget(24524),
      withAbsoluteTarget(35809),
      endInstruction,
    ]);
    addBlock('layer', 35800, [
      { size: 3, unsupportedOn: ['oot'] },
      2, 3,
      endInstruction,
      { size: 3, unsupportedOn: ['oot'] },
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 35822, [
      withAbsoluteTarget(35830),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 35830, [2, 2, 2, 3, 3, endInstruction]);
    addBlock('channel', 35843, [
      2,
      withAbsoluteTarget(35852),
      withAbsoluteTarget(35854),
      endInstruction,
    ]);
    addBlock('layer', 35852, [2, 4, 3, endInstruction]);
    addBlock('channel', 35862, [
      2,
      withAbsoluteTarget(35871),
      withAbsoluteTarget(35873),
      endInstruction,
    ]);
    addBlock('layer', 35871, [2, 4, 3, endInstruction]);
    addBlock('channel', 35881, [
      2,
      withAbsoluteTarget(35889),
      2,
      endInstruction,
    ]);
    addBlock('layer', 35889, [4, 3, endInstruction]);
    addBlock('channel', 35897, [
      withAbsoluteTarget(35904),
      withAbsoluteTarget(39161),
      endInstruction,
    ]);
    addBlock('layer', 35904, [2, 3, endInstruction]);
    addBlock('channel', 35910, [withAbsoluteTarget(35914), endInstruction]);
    addBlock('layer', 35914, [2, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 35933, [withAbsoluteTarget(35937), endInstruction]);
    addBlock('layer', 35937, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 35954, [withAbsoluteTarget(35958), endInstruction]);
    addBlock('layer', 35958, [2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 35975, [withAbsoluteTarget(35979), endInstruction]);
    addBlock('layer', 35979, [2, 2, 2, 4, 3, 4, 3, 4, 3, 2, 4, 3, 4, 3, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 36037, [
      2,
      withAbsoluteTarget(36064),
      withAbsoluteTarget(36052),
      withAbsoluteTarget(36080),
      withAbsoluteTarget(36088),
      endInstruction,
    ]);
    addBlock('layer', 36052, [
      2, 2, 4, 3,
      endInstruction,
      2, 2, 2, 3, 3, 3,
      endInstruction,
      2, 2, 3,
      endInstruction,
      2, 2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 36100, [
      2,
      withAbsoluteTarget(36117),
      withAbsoluteTarget(36109),
      endInstruction,
    ]);
    addBlock('layer', 36109, [2, 2, 3, endInstruction, 2, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 36134, [2, withAbsoluteTarget(36140), endInstruction]);
    addBlock('layer', 36140, [2, 2, 2, 3, 3, 3, endInstruction]);
    addBlock('channel', 36156, [2, withAbsoluteTarget(36162), endInstruction]);
    addBlock('layer', 36162, [2, 2, 2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 36181, [withAbsoluteTarget(36185), endInstruction]);
    addBlock('layer', 36185, [2, 3, 3, 4, 3, endInstruction]);
    addBlock('channel', 36201, [withAbsoluteTarget(36205), endInstruction]);
    addBlock('layer', 36205, [2, 3, 3, 4, 3, endInstruction]);
    addBlock('channel', 36221, [
      withAbsoluteTarget(36205),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(36205),
      endInstruction,
      withAbsoluteTarget(35904),
      withAbsoluteTarget(36240),
      endInstruction,
    ]);
    addBlock('layer', 36240, [2, 4, 3, endInstruction]);
    addBlock('channel', 36250, [
      withAbsoluteTarget(35904),
      endInstruction,
      withAbsoluteTarget(36258),
      endInstruction,
    ]);
    addBlock('layer', 36258, [2, 2, 4, 3, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 36284, [
      2, 2,
      withAbsoluteTarget(36292),
      endInstruction,
    ]);
    addBlock('layer', 36292, [2, 2, 4, 3, 2, 4, 3, endInstruction]);
    addBlock('channel', 36313, [
      2, 2,
      withAbsoluteTarget(36321),
      endInstruction,
    ]);
    addBlock('layer', 36321, [
      2,
      withAbsoluteTarget(50624, 4),
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 36337, [
      2,
      withAbsoluteTarget(36347),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36347, [2, 2, 4, 4, jump(relativeReference(1, 36351))]);
    addBlock('channel', 36361, [2, withAbsoluteTarget(36367), endInstruction]);
    addBlock('layer', 36367, [
      2, 3, 3, 2, 3, 3, 2,
      jump(relativeReference(1, 36369)),
    ]);
    addBlock('channel', 36387, [2, withAbsoluteTarget(36393), endInstruction]);
    addBlock('layer', 36393, [2, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 36411, [
      2,
      withAbsoluteTarget(36420),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 36420, [2, 3, 3, 3, 3, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 36450, [withAbsoluteTarget(36454), endInstruction]);
    addBlock('layer', 36454, [2, 3, endInstruction]);
    addBlock('channel', 36460, [withAbsoluteTarget(36464), endInstruction]);
    addBlock('layer', 36464, [2, 3, 3, 3, 3, jump(relativeReference(1, 36466))]);
    addBlock('channel', 36480, [withAbsoluteTarget(36484), endInstruction]);
    addBlock('layer', 36484, [2, { size: 3, unsupportedOn: ['oot'] }, 3, endInstruction]);
    addBlock('channel', 36493, [
      withAbsoluteTarget(36501),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36501, [2, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 36520, [
      withAbsoluteTarget(36528),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36528, [2, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 36547, [
      withAbsoluteTarget(36558),
      withAbsoluteTarget(36568),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36558, [
      2, 2,
      withAbsoluteTarget(36570),
      endInstruction,
    ]);
    addBlock('layer', 36568, [2, 2, 3, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 36588, [
      2, 2,
      withAbsoluteTarget(36605),
      withAbsoluteTarget(36616),
      withAbsoluteTarget(36629),
      withAbsoluteTarget(36635),
      endInstruction,
    ]);
    addBlock('layer', 36605, [
      2, 3, 3, 2,
      endInstruction,
      2, 2, 3, 2, 3,
      endInstruction,
      2, 3,
      endInstruction,
      2, 2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 36645, [
      withAbsoluteTarget(36653),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36653, [
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50680, 4),
      1, 3,
      jump(relativeReference(1, 36663)),
    ]);
    addBlock('channel', 36669, [
      2,
      withAbsoluteTarget(36679),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36679, [
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(50692, 4),
      1, 3,
      jump(relativeReference(1, 36689)),
    ]);
    addBlock('channel', 36695, [
      2, 2,
      withAbsoluteTarget(36719),
      withAbsoluteTarget(36713),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36713, [
      2,
      withAbsoluteTarget(36721),
      endInstruction,
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 36729, [
      2, 2,
      withAbsoluteTarget(36753),
      withAbsoluteTarget(36747),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36747, [
      2,
      withAbsoluteTarget(36755),
      endInstruction,
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 36763, [
      2,
      withAbsoluteTarget(36774),
      withAbsoluteTarget(36772),
      endInstruction,
    ]);
    addBlock('layer', 36772, [2, 1, 4, jump(relativeReference(1, 36775))]);
    addBlock('channel', 36782, [
      2,
      withAbsoluteTarget(36793),
      withAbsoluteTarget(36791),
      endInstruction,
    ]);
    addBlock('layer', 36791, [2, 4, endInstruction]);
    addBlock('channel', 36798, [
      withAbsoluteTarget(36807),
      withAbsoluteTarget(36805),
      endInstruction,
    ]);
    addBlock('layer', 36805, [2, 2, 4, endInstruction]);
    addBlock('channel', 36814, [
      2, 2,
      withAbsoluteTarget(36828),
      withAbsoluteTarget(36834),
      withAbsoluteTarget(36836),
      endInstruction,
    ]);
    addBlock('layer', 36828, [
      2,
      withAbsoluteTarget(36836),
      endInstruction,
      2, 2, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 36847, [
      2, 2,
      withAbsoluteTarget(49900),
      withAbsoluteTarget(33283),
      withAbsoluteTarget(33293),
      withAbsoluteTarget(33303),
      endInstruction,
      withAbsoluteTarget(36872),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36872, [2, 4, 3, endInstruction]);
    addBlock('channel', 36882, [
      withAbsoluteTarget(36890),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36890, [2, 4, 3, endInstruction]);
    addBlock('channel', 36900, [
      2,
      withAbsoluteTarget(49932),
      withAbsoluteTarget(33591),
      withAbsoluteTarget(36916),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36916, [2, 2, 4, 3, endInstruction]);
    addBlock('channel', 36928, [
      2,
      withAbsoluteTarget(49932),
      withAbsoluteTarget(33591),
      withAbsoluteTarget(36944),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 36944, [2, 2, 4, 3, 4, 3, endInstruction]);
    addBlock('channel', 36963, [
      2,
      withAbsoluteTarget(36979),
      withAbsoluteTarget(36977),
      withAbsoluteTarget(33591),
      2,
      endInstruction,
    ]);
    addBlock('layer', 36977, [2, 4, 3, endInstruction]);
    addBlock('channel', 36987, [
      2,
      withAbsoluteTarget(37007),
      withAbsoluteTarget(37005),
      withAbsoluteTarget(33591),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 37005, [2, 4, 4, endInstruction]);
    addBlock('channel', 37016, [
      2, 2,
      withAbsoluteTarget(37027),
      withAbsoluteTarget(37029),
      endInstruction,
    ]);
    addBlock('layer', 37027, [2, 4, endInstruction]);
    addBlock('channel', 37034, [
      2,
      withAbsoluteTarget(37044),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 37044, [2, 1, 4, jump(relativeReference(1, 37047))]);
    addBlock('channel', 37053, [
      withAbsoluteTarget(37064),
      withAbsoluteTarget(37074),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 37064, [
      2, 4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49988, 4),
      4, 3, 4, 3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 37102, [
      withAbsoluteTarget(37108),
      jump(absoluteReference(1, 37268)),
    ]);
    addBlock('layer', 37108, [
      { size: 3, unsupportedOn: ['oot'] },
      2,
      jump(absoluteReference(1, 37275)),
    ]);
    addBlock('channel', 37116, [
      withAbsoluteTarget(37122),
      jump(absoluteReference(1, 37297)),
    ]);
    addBlock('layer', 37122, [2, jump(absoluteReference(1, 37310))]);
    addBlock('channel', 37127, [withAbsoluteTarget(37131), endInstruction]);
    addBlock('layer', 37131, [2, 3, endInstruction]);
    addBlock('channel', 37137, [
      withAbsoluteTarget(37158),
      withAbsoluteTarget(37160),
      withAbsoluteTarget(37164),
      withAbsoluteTarget(37150),
      endInstruction,
    ]);
    addBlock('layer', 37150, [
      2, 2,
      withAbsoluteTarget(37164),
      endInstruction,
      2, 2, 2, 2, 4,
      endInstruction,
    ]);
    addBlock('channel', 37171, [2, withAbsoluteTarget(37177), endInstruction]);
    addBlock('layer', 37177, [3, endInstruction]);
    addBlock('channel', 37181, [
      2,
      withAbsoluteTarget(37190),
      withAbsoluteTarget(37192),
      endInstruction,
    ]);
    addBlock('layer', 37190, [2, 4, 3, 3, 3, endInstruction]);
    addBlock('channel', 37206, [
      withAbsoluteTarget(37229),
      withAbsoluteTarget(37218),
      withAbsoluteTarget(37216),
      endInstruction,
    ]);
    addBlock('layer', 37216, [
      2, 2,
      withAbsoluteTarget(50740, 4),
      1, 3,
      endInstruction,
      2, 1, 4,
      jump(relativeReference(1, 37232)),
    ]);
    addBlock('channel', 37238, [2, withAbsoluteTarget(37244), endInstruction]);
    addBlock('layer', 37244, [4, 3, endInstruction]);
    addBlock('channel', 37252, [withAbsoluteTarget(37258), 2, endInstruction]);
    addBlock('layer', 37258, [2, 4, endInstruction]);
    addBlock('channel', 37265, [
      withAbsoluteTarget(37275),
      withAbsoluteTarget(33591),
      withAbsoluteTarget(37285),
      endInstruction,
    ]);
    addBlock('layer', 37275, [2, 4, 3, endInstruction, 2, 3, 3, endInstruction]);
    addBlock('channel', 37294, [
      withAbsoluteTarget(37310),
      withAbsoluteTarget(37329),
      withAbsoluteTarget(33591),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 37310, [2, 1, 4, 3, 4, 4, endInstruction, 2, 3, 3, endInstruction]);
    addBlock('channel', 37338, [
      withAbsoluteTarget(37347),
      withAbsoluteTarget(37361),
      2,
      endInstruction,
    ]);
    addBlock('layer', 37347, [
      2, 1, 4, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49916, 4),
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 37373, [
      withAbsoluteTarget(37415),
      withAbsoluteTarget(37437),
      endInstruction,
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37437),
      endInstruction,
      withAbsoluteTarget(37415),
      withAbsoluteTarget(37465),
      endInstruction,
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37465),
      endInstruction,
      withAbsoluteTarget(37415),
      withAbsoluteTarget(37486),
      endInstruction,
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37486),
      endInstruction,
    ]);
    addBlock('layer', 37415, [
      2, 4, 3,
      endInstruction,
      2, 2, 4, 3,
      endInstruction,
      2, 2, 4, 3, 4, 3, 4, 3,
      endInstruction,
      2, 2, 2, 4, 3, 4, 3,
      endInstruction,
      2, 2, 2, 4, 3, 4, 3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 37512, [
      2, 2,
      withAbsoluteTarget(37590, 4, 2),
      2,
      withAbsoluteTarget(37595, 4, 2),
      withAbsoluteTarget(37605),
      withAbsoluteTarget(37584),
      withAbsoluteTarget(37625),
      endInstruction,
      2, 2,
      withAbsoluteTarget(37590, 4, 2),
      2,
      withAbsoluteTarget(37595, 4, 2),
      withAbsoluteTarget(37597),
      withAbsoluteTarget(37586),
      withAbsoluteTarget(37617),
      endInstruction,
      2, 2,
      withAbsoluteTarget(37590, 4, 2),
      2,
      withAbsoluteTarget(37595, 4, 2),
      withAbsoluteTarget(37603),
      withAbsoluteTarget(37586),
      withAbsoluteTarget(37623),
      endInstruction,
    ]);
    addBlock('layer', 37584, [
      2, 2, 3, 2, 3,
      endInstruction,
      2,
      withAbsoluteTarget(37605),
      endInstruction,
      2, 2, 4, 3, 2,
      endInstruction,
      2,
      withAbsoluteTarget(37625),
      endInstruction,
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 37631, [
      2,
      withAbsoluteTarget(37650),
      withAbsoluteTarget(37640),
      endInstruction,
    ]);
    addBlock('layer', 37640, [2, 4, 3, endInstruction, 4, 3, endInstruction]);
    addBlock('channel', 37658, [
      2,
      withAbsoluteTarget(37675),
      withAbsoluteTarget(37667),
      endInstruction,
    ]);
    addBlock('layer', 37667, [4, 3, endInstruction, 2, 2, 4, 3, endInstruction]);
    addBlock('channel', 37687, [withAbsoluteTarget(37691), endInstruction]);
    addBlock('layer', 37691, [
      2,
      withAbsoluteTarget(50728, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 37701, [
      2, 2, 1, 2,
      withAbsoluteTarget(37723, 4, 2),
      withAbsoluteTarget(37728),
      withAbsoluteTarget(37725, 4, 2),
      withAbsoluteTarget(37723),
      endInstruction,
    ]);
    addBlock('layer', 37723, [4, endInstruction]);
    addBlock('array', 37728, [{ size: 10, next: false }]);
    addBlock('channel', 37738, [
      2, 2, 1, 2,
      withAbsoluteTarget(37763, 4, 2),
      withAbsoluteTarget(37768),
      withAbsoluteTarget(37765, 4, 2),
      withAbsoluteTarget(37763),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 37763, [4, endInstruction]);
    addBlock('array', 37768, [{ size: 6, next: false }]);
    addBlock('channel', 37774, [
      2, 2, 1, 2,
      withAbsoluteTarget(37796, 4, 2),
      withAbsoluteTarget(37801),
      withAbsoluteTarget(37798, 4, 2),
      withAbsoluteTarget(37796),
      endInstruction,
    ]);
    addBlock('layer', 37796, [4, endInstruction]);
    addBlock('array', 37801, [{ size: 3, next: false }]);
    addBlock('channel', 37804, [2, withAbsoluteTarget(37810), endInstruction]);
    addBlock('layer', 37810, [
      2,
      withAbsoluteTarget(50756, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 37820, [2, withAbsoluteTarget(37826), endInstruction]);
    addBlock('layer', 37826, [2, 3, endInstruction]);
    addBlock('channel', 37832, [
      2,
      withAbsoluteTarget(37844),
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37465),
      endInstruction,
    ]);
    addBlock('layer', 37844, [2, 3, endInstruction]);
    addBlock('channel', 37850, [
      2,
      withAbsoluteTarget(37862),
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37465),
      endInstruction,
    ]);
    addBlock('layer', 37862, [
      2,
      withAbsoluteTarget(50772, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 37872, [
      2,
      withAbsoluteTarget(37862),
      endInstruction,
      2,
      withAbsoluteTarget(37890),
      withAbsoluteTarget(37415),
      withAbsoluteTarget(37465),
      endInstruction,
    ]);
    addBlock('layer', 37890, [2, 3, endInstruction]);
    addBlock('channel', 37896, [
      2,
      withAbsoluteTarget(37908),
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37486),
      endInstruction,
    ]);
    addBlock('layer', 37908, [2, 3, endInstruction]);
    addBlock('channel', 37914, [
      2, 2,
      withAbsoluteTarget(37928),
      withAbsoluteTarget(37415),
      withAbsoluteTarget(37486),
      endInstruction,
    ]);
    addBlock('layer', 37928, [2, 3, endInstruction]);
    addBlock('channel', 37934, [
      2,
      withAbsoluteTarget(37946),
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37437),
      endInstruction,
    ]);
    addBlock('layer', 37946, [2, 3, endInstruction]);
    addBlock('channel', 37952, [
      2,
      withAbsoluteTarget(37964),
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37437),
      endInstruction,
    ]);
    addBlock('layer', 37964, [2, 3, endInstruction]);
    addBlock('channel', 37970, [
      2,
      withAbsoluteTarget(37982),
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37437),
      endInstruction,
    ]);
    addBlock('layer', 37982, [2, 3, endInstruction]);
    addBlock('channel', 37988, [
      2,
      withAbsoluteTarget(38000),
      withAbsoluteTarget(37347),
      withAbsoluteTarget(37361),
      endInstruction,
    ]);
    addBlock('layer', 38000, [2, 3, endInstruction]);
    addBlock('channel', 38006, [
      2,
      withAbsoluteTarget(38018),
      withAbsoluteTarget(37347),
      withAbsoluteTarget(37361),
      endInstruction,
    ]);
    addBlock('layer', 38018, [2, 3, endInstruction]);
    addBlock('channel', 38024, [
      2,
      withAbsoluteTarget(38036),
      withAbsoluteTarget(37347),
      withAbsoluteTarget(37361),
      endInstruction,
    ]);
    addBlock('layer', 38036, [2, 3, endInstruction]);
    addBlock('channel', 38042, [withAbsoluteTarget(38046), endInstruction]);
    addBlock('layer', 38046, [2, 3, endInstruction]);
    addBlock('channel', 38052, [
      2, 2, 2,
      withAbsoluteTarget(25784),
      withAbsoluteTarget(38065),
      endInstruction,
    ]);
    addBlock('layer', 38065, [2, 3, endInstruction]);
    addBlock('channel', 38071, [
      2, 2,
      withAbsoluteTarget(38079),
      endInstruction,
    ]);
    addBlock('layer', 38079, [3, 3, endInstruction]);
    addBlock('channel', 38086, [
      2, 2,
      withAbsoluteTarget(38094),
      endInstruction,
    ]);
    addBlock('layer', 38094, [3, 3, endInstruction]);
    addBlock('channel', 38101, [
      withAbsoluteTarget(37425),
      withAbsoluteTarget(37463),
      endInstruction,
      withAbsoluteTarget(37425),
      withAbsoluteTarget(37484),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(38133),
      withAbsoluteTarget(38139),
      withAbsoluteTarget(38145),
      2,
      endInstruction,
    ]);
    addBlock('layer', 38133, [
      2,
      withAbsoluteTarget(24451),
      endInstruction,
      2,
      withAbsoluteTarget(24451),
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 38151, [
      2, 2, 2,
      withAbsoluteTarget(38169),
      withAbsoluteTarget(38175),
      withAbsoluteTarget(38181),
      2,
      endInstruction,
    ]);
    addBlock('layer', 38169, [
      2,
      withAbsoluteTarget(24451),
      endInstruction,
      2,
      withAbsoluteTarget(24451),
      endInstruction,
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 38187, [
      2,
      withAbsoluteTarget(24509),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(24501),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(38219),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 38219, [
      2,
      withAbsoluteTarget(50116, 4),
      3,
      endInstruction,
    ]);
    addBlock('channel', 38229, [
      2,
      withAbsoluteTarget(38241),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 38241, [
      2,
      withAbsoluteTarget(50116, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 38255, [
      2,
      withAbsoluteTarget(27265),
      withAbsoluteTarget(38264),
      endInstruction,
    ]);
    addBlock('layer', 38264, [2, 3, 3, 3, endInstruction]);
    addBlock('channel', 38276, [
      2,
      withAbsoluteTarget(38285),
      withAbsoluteTarget(38297),
      endInstruction,
    ]);
    addBlock('layer', 38285, [
      2, 3, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(27265),
      endInstruction,
    ]);
    addBlock('channel', 38303, [2, withAbsoluteTarget(38309), endInstruction]);
    addBlock('layer', 38309, [{ size: 3, unsupportedOn: ['oot'] }, 2, 3, 3, endInstruction]);
    addBlock('channel', 38321, [
      2, 2,
      withAbsoluteTarget(38335),
      withAbsoluteTarget(33591),
      withAbsoluteTarget(38345),
      endInstruction,
    ]);
    addBlock('layer', 38335, [4, 3, endInstruction]);
    addBlock('layer', 38345, [2, 3, 3, endInstruction]);
    addBlock('channel', 38354, [
      2,
      withAbsoluteTarget(38371),
      withAbsoluteTarget(38377),
      withAbsoluteTarget(38383),
      withAbsoluteTarget(38398),
      2,
      endInstruction,
    ]);
    addBlock('layer', 38371, [
      2,
      withAbsoluteTarget(24451),
      endInstruction,
      2,
      withAbsoluteTarget(24451),
      endInstruction,
      2, 2,
      { size: 3, unsupportedOn: ['oot'] },
      4, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 38408, [
      2, 2,
      withAbsoluteTarget(24449),
      withAbsoluteTarget(24451),
      withAbsoluteTarget(38433),
      withAbsoluteTarget(38431),
      2, 2, 2,
      endInstruction,
    ]);
    addBlock('layer', 38431, [2, 2, 3, endInstruction]);
    addBlock('channel', 38439, [
      2,
      withAbsoluteTarget(38458),
      withAbsoluteTarget(33591),
      withAbsoluteTarget(38470),
      withAbsoluteTarget(38468),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 38458, [
      2, 4, 3,
      endInstruction,
      2, 2,
      { size: 3, unsupportedOn: ['oot'] },
      3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 38486, [
      2,
      withAbsoluteTarget(38513),
      withAbsoluteTarget(38511),
      withAbsoluteTarget(38503),
      withAbsoluteTarget(38505),
      2,
      endInstruction,
    ]);
    addBlock('layer', 38503, [
      2, 2,
      withAbsoluteTarget(38513),
      endInstruction,
      2, 4,
      jump(relativeReference(1, 38513)),
    ]);
    addBlock('channel', 38519, [
      2,
      withAbsoluteTarget(38529),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 38529, [
      2,
      withAbsoluteTarget(50692, 4),
      1, 3,
      jump(relativeReference(1, 38536)),
    ]);
    addBlock('channel', 38542, [
      2, 2, 1, 2,
      withAbsoluteTarget(38564, 4, 2),
      withAbsoluteTarget(38569),
      withAbsoluteTarget(38566, 4, 2),
      withAbsoluteTarget(38564),
      endInstruction,
    ]);
    addBlock('layer', 38564, [4, endInstruction]);
    addBlock('array', 38569, [{ size: 5, next: false }]);
    addBlock('channel', 38574, [
      2, 2, 1, 2,
      withAbsoluteTarget(38599, 4, 2),
      withAbsoluteTarget(38604),
      withAbsoluteTarget(38601, 4, 2),
      withAbsoluteTarget(38599),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 38599, [4, endInstruction]);
    addBlock('array', 38604, [{ size: 3, next: false }]);
    addBlock('channel', 38607, [
      2,
      withAbsoluteTarget(38617),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 38617, [
      withAbsoluteTarget(50228, 4),
      4,
      jump(relativeReference(1, 38621)),
    ]);
    addBlock('channel', 38627, [
      2,
      withAbsoluteTarget(38640),
      withAbsoluteTarget(38654),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 38640, [
      2,
      withAbsoluteTarget(50148, 4),
      4, 3,
      endInstruction,
      { size: 3, unsupportedOn: ['oot'] },
      2,
      jump(absoluteReference(1, 37275)),
    ]);
    addBlock('channel', 38662, [withAbsoluteTarget(38666), endInstruction]);
    addBlock('layer', 38666, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 38679, [
      2,
      withAbsoluteTarget(38688),
      withAbsoluteTarget(38690),
      endInstruction,
    ]);
    addBlock('layer', 38688, [2, 4, endInstruction]);
    addBlock('channel', 38695, [
      withAbsoluteTarget(38702),
      withAbsoluteTarget(38708),
      endInstruction,
    ]);
    addBlock('layer', 38702, [2, 3, endInstruction, 2, 4, 3, endInstruction]);
    addBlock('channel', 38718, [
      2,
      withAbsoluteTarget(38730),
      withAbsoluteTarget(38732),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 38730, [2, 4, 3, endInstruction]);
    addBlock('channel', 38740, [
      2,
      withAbsoluteTarget(38752),
      withAbsoluteTarget(38754),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 38752, [2, 1, 4, 3, 4, endInstruction]);
    addBlock('channel', 38767, [
      2,
      withAbsoluteTarget(38752),
      withAbsoluteTarget(38754),
      endInstruction,
      2,
      withAbsoluteTarget(38730),
      withAbsoluteTarget(38732),
      endInstruction,
      2,
      withAbsoluteTarget(50788),
      2,
      withAbsoluteTarget(38828),
      withAbsoluteTarget(38836),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(38842),
      withAbsoluteTarget(38850),
      2,
      withAbsoluteTarget(38821, 4, 2),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 38792)),
    ]);
    addBlock('layer', 38828, [
      2, 2,
      withAbsoluteTarget(38732),
      endInstruction,
      2,
      withAbsoluteTarget(38732),
      endInstruction,
      2, 2,
      withAbsoluteTarget(38732),
      endInstruction,
      2,
      withAbsoluteTarget(38732),
      endInstruction,
    ]);
    addBlock('channel', 38856, [
      2,
      withAbsoluteTarget(38865),
      withAbsoluteTarget(38873),
      endInstruction,
    ]);
    addBlock('layer', 38865, [
      2, 2,
      withAbsoluteTarget(38754),
      endInstruction,
      2,
      withAbsoluteTarget(38754),
      endInstruction,
    ]);
    addBlock('channel', 38879, [
      2, 2,
      withAbsoluteTarget(38926),
      withAbsoluteTarget(38930),
      withAbsoluteTarget(38900),
      withAbsoluteTarget(38914),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 38900, [
      { size: 3, unsupportedOn: ['oot'] },
      { size: 3, unsupportedOn: ['oot'] },
      2, 2,
      withAbsoluteTarget(38754),
      endInstruction,
      { size: 3, unsupportedOn: ['oot'] },
      { size: 3, unsupportedOn: ['oot'] },
      2,
      withAbsoluteTarget(38754),
      endInstruction,
      2, 2, 2, 2, 4, 3, 4, 3, 4, 3, 4, 3,
      jump(relativeReference(1, 38941)),
    ]);
    addBlock('channel', 38964, [2, withAbsoluteTarget(38970), endInstruction]);
    addBlock('layer', 38970, [4, 3, endInstruction]);
    addBlock('channel', 38978, [
      2, 2, 1, 2,
      withAbsoluteTarget(39000, 4, 2),
      withAbsoluteTarget(39005),
      withAbsoluteTarget(39002, 4, 2),
      withAbsoluteTarget(39000),
      endInstruction,
    ]);
    addBlock('layer', 39000, [4, endInstruction]);
    addBlock('array', 39005, [{ size: 4, next: false }]);
    addBlock('channel', 39009, [
      2, 2, 1, 2,
      withAbsoluteTarget(39034, 4, 2),
      withAbsoluteTarget(39039),
      withAbsoluteTarget(39036, 4, 2),
      withAbsoluteTarget(39034),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 39034, [4, endInstruction]);
    addBlock('array', 39039, [{ size: 3, next: false }]);
    addBlock('channel', 39042, [
      2, 2,
      withAbsoluteTarget(39050),
      endInstruction,
    ]);
    addBlock('layer', 39050, [3, 2, 3, endInstruction]);
    addBlock('channel', 39059, [
      2, 2,
      withAbsoluteTarget(39067),
      endInstruction,
    ]);
    addBlock('layer', 39067, [3, 2, jump(relativeReference(1, 39067))]);
    addBlock('channel', 39074, [2, withAbsoluteTarget(39080), endInstruction]);
    addBlock('layer', 39080, [
      2, 3, 3, 2, 3, 3, 3, 2, 3,
      jump(relativeReference(1, 39082)),
    ]);
    addBlock('channel', 39106, [2, withAbsoluteTarget(39112), endInstruction]);
    addBlock('layer', 39112, [2, 3, endInstruction]);
    addBlock('channel', 39118, [
      withAbsoluteTarget(25078),
      withAbsoluteTarget(39125),
      endInstruction,
    ]);
    addBlock('layer', 39125, [2, 3, endInstruction]);
    addBlock('channel', 39131, [
      withAbsoluteTarget(39138),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 39138, [2, 3, endInstruction]);
    addBlock('channel', 39144, [
      withAbsoluteTarget(39151),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 39151, [2, 3, endInstruction]);
    addBlock('channel', 39157, [withAbsoluteTarget(39161), endInstruction]);
    addBlock('layer', 39161, [2, 4, 3, endInstruction]);
    addBlock('channel', 39171, [
      2, 1, 2,
      withAbsoluteTarget(39191, 4, 2),
      withAbsoluteTarget(39196),
      withAbsoluteTarget(39193, 4, 2),
      withAbsoluteTarget(39191),
      endInstruction,
    ]);
    addBlock('layer', 39191, [4, endInstruction]);
    addBlock('array', 39196, [{ size: 4, next: false }]);
    addBlock('channel', 39200, [
      2, 2,
      withAbsoluteTarget(39211),
      withAbsoluteTarget(39213),
      endInstruction,
    ]);
    addBlock('layer', 39211, [
      2,
      withAbsoluteTarget(50712, 4),
      4, 3, 2, 3, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 39259, [
      2, 2,
      withAbsoluteTarget(39270),
      withAbsoluteTarget(39272),
      endInstruction,
    ]);
    addBlock('layer', 39270, [
      2, 2,
      withAbsoluteTarget(50712, 4),
      4, 3, 2, 3, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 39320, [
      2, 2,
      withAbsoluteTarget(49900),
      withAbsoluteTarget(39354),
      withAbsoluteTarget(39364),
      withAbsoluteTarget(39374),
      endInstruction,
      2, 2,
      withAbsoluteTarget(49900),
      withAbsoluteTarget(39354),
      withAbsoluteTarget(39364),
      withAbsoluteTarget(39374),
      endInstruction,
    ]);
    addBlock('layer', 39354, [
      2, 2, 2,
      withAbsoluteTarget(33309),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(33309),
      endInstruction,
      2, 2,
      withAbsoluteTarget(33309),
      endInstruction,
    ]);
    addBlock('channel', 39382, [
      2, 2,
      withAbsoluteTarget(39407),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(39405),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 39386)),
    ]);
    addBlock('layer', 39405, [2, 2, 3, endInstruction]);
    addBlock('channel', 39413, [
      withAbsoluteTarget(39426),
      withAbsoluteTarget(39424),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 39424, [
      2, 2,
      withAbsoluteTarget(50640, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 39440, [
      withAbsoluteTarget(39453),
      withAbsoluteTarget(39451),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 39451, [
      2, 2,
      withAbsoluteTarget(50640, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 39467, [
      2,
      withAbsoluteTarget(39479),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 39477, [2, 1, 4, jump(relativeReference(1, 39480))]);
    addBlock('channel', 39486, [
      2,
      withAbsoluteTarget(39477),
      2, 2,
      endInstruction,
      2,
      withAbsoluteTarget(39502),
      endInstruction,
    ]);
    addBlock('layer', 39502, [4, 3, endInstruction]);
    addBlock('channel', 39510, [
      2,
      withAbsoluteTarget(50036),
      withAbsoluteTarget(39522),
      withAbsoluteTarget(39544),
      endInstruction,
    ]);
    addBlock('layer', 39522, [
      3, 3, 3, 3, 3, 3, 3,
      endInstruction,
      2,
      withAbsoluteTarget(50116, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 39562, [
      withAbsoluteTarget(39569),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 39569, [
      2,
      withAbsoluteTarget(50116, 4),
      1, 4, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 39587, [
      2,
      withAbsoluteTarget(50116),
      2,
      withAbsoluteTarget(39598),
      endInstruction,
    ]);
    addBlock('layer', 39598, [1, 4, 3, 3, endInstruction]);
    addBlock('channel', 39610, [
      withAbsoluteTarget(39617),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 39617, [2, 1, 4, 3, 3, endInstruction]);
    addBlock('channel', 39631, [
      2, 2,
      { size: 2, unsupportedOn: ['oot'] },
      1,
      withAbsoluteTarget(39651),
      withAbsoluteTarget(39653),
      withAbsoluteTarget(39655),
      withAbsoluteTarget(39657),
      endInstruction,
    ]);
    addBlock('layer', 39651, [
      2, 2, 2, 2,
      withAbsoluteTarget(50804, 4),
      2, 4,
      endInstruction,
    ]);
    addBlock('channel', 39670, [
      2, 2, 2,
      withAbsoluteTarget(39698),
      withAbsoluteTarget(39700),
      withAbsoluteTarget(39689),
      withAbsoluteTarget(39691),
      endInstruction,
    ]);
    addBlock('layer', 39689, [
      2, 3, 2,
      jump(relativeReference(1, 39691)),
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 39706, [
      withAbsoluteTarget(39730),
      4, 4, 2,
      withAbsoluteTarget(39738, 4, 2),
      2,
      withAbsoluteTarget(39740, 4, 2),
      endInstruction,
    ]);
    addBlock('layer', 39730, [2, 2, 3, 2, 2, endInstruction]);
    addBlock('channel', 39742, [
      2, 1, 2,
      withAbsoluteTarget(39776, 4, 2),
      withAbsoluteTarget(39781),
      withAbsoluteTarget(39778, 4, 2),
      withAbsoluteTarget(39772),
      withAbsoluteTarget(39774),
      withAbsoluteTarget(39776),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 39772, [2, 2, 4, endInstruction]);
    addBlock('array', 39781, [{ size: 3, next: false }]);
    addBlock('channel', 39784, [
      2, 1, 2,
      withAbsoluteTarget(39818, 4, 2),
      withAbsoluteTarget(39823),
      withAbsoluteTarget(39820, 4, 2),
      withAbsoluteTarget(39814),
      withAbsoluteTarget(39816),
      withAbsoluteTarget(39818),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 39814, [2, 2, 4, endInstruction]);
    addBlock('array', 39823, [{ size: 5, next: false }]);
    addBlock('channel', 39828, [
      2,
      withAbsoluteTarget(39844),
      withAbsoluteTarget(39846),
      withAbsoluteTarget(39848),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 39844, [2, 2, 2, 4, endInstruction]);
    addBlock('channel', 39855, [
      2, 1, 2,
      withAbsoluteTarget(39881, 4, 2),
      withAbsoluteTarget(39886),
      withAbsoluteTarget(39883, 4, 2),
      withAbsoluteTarget(39879),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 39879, [2, 4, endInstruction]);
    addBlock('array', 39886, [{ size: 3, next: false }]);
    addBlock('channel', 39889, [
      2,
      { size: 2, unsupportedOn: ['oot'] },
      1,
      withAbsoluteTarget(39907),
      withAbsoluteTarget(39909),
      withAbsoluteTarget(39911),
      withAbsoluteTarget(39913),
      endInstruction,
    ]);
    addBlock('layer', 39907, [2, 2, 2, 2, 4, endInstruction]);
    addBlock('channel', 39920, [
      2, 2,
      withAbsoluteTarget(39939),
      2,
      withAbsoluteTarget(72),
      { size: 2, unsupportedOn: ['oot'] },
      1,
      withAbsoluteTarget(39947),
      endInstruction,
    ]);
    addBlock('layer', 39939, [2, 2, 3, endInstruction, 2, 2, 3, endInstruction]);
    addBlock('channel', 39955, [
      2, 2,
      withAbsoluteTarget(39939),
      endInstruction,
    ]);
    addBlock('channel', 39971, [
      2,
      withAbsoluteTarget(49948),
      withAbsoluteTarget(39980),
      endInstruction,
    ]);
    addBlock('layer', 39980, [4, 3, 4, 3, endInstruction]);
    addBlock('channel', 39995, [
      2, 2, 2,
      withAbsoluteTarget(40005),
      endInstruction,
    ]);
    addBlock('layer', 40005, [
      1, 4, 4, 4, 4, 3, 4, 3, 4, 4, 3,
      jump(relativeReference(1, 40040)),
    ]);
    addBlock('channel', 40045, [withAbsoluteTarget(40049), endInstruction]);
    addBlock('layer', 40049, [2, 3, 4, 3, endInstruction]);
    addBlock('channel', 40062, [
      withAbsoluteTarget(40069),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 40069, [2, 3, 4, 3, endInstruction]);
    addBlock('channel', 40082, [
      withAbsoluteTarget(40093),
      withAbsoluteTarget(33591),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 40093, [2, 3, 4, 3, endInstruction]);
    addBlock('channel', 40106, [
      withAbsoluteTarget(40113),
      withAbsoluteTarget(40121),
      endInstruction,
    ]);
    addBlock('layer', 40113, [2, 2, 3, endInstruction, 2, 3, endInstruction]);
    addBlock('channel', 40127, [
      withAbsoluteTarget(29157),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(29439),
      endInstruction,
      withAbsoluteTarget(40184),
      withAbsoluteTarget(40182),
      2,
      withAbsoluteTarget(40198, 4, 2),
      2,
      withAbsoluteTarget(40209, 4, 2),
      2,
      withAbsoluteTarget(40189, 4, 2),
      2,
      withAbsoluteTarget(40200, 4, 2),
      2,
      withAbsoluteTarget(40192, 4, 2),
      2,
      withAbsoluteTarget(40203, 4, 2),
      endInstruction,
    ]);
    addBlock('layer', 40182, [2, 2, 2, 3, 3, 3, 2, 3, 3, 3, 2, endInstruction]);
    addBlock('channel', 40211, [
      2,
      withAbsoluteTarget(40248),
      withAbsoluteTarget(40220),
      endInstruction,
    ]);
    addBlock('layer', 40220, [
      2, 4, 3, 2, 4, 3, 2, 4, 3,
      endInstruction,
      2, 4, 3, 2, 4, 3, 2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 40276, [
      2,
      withAbsoluteTarget(40328, 4, 2),
      2,
      withAbsoluteTarget(40331, 4, 2),
      2,
      withAbsoluteTarget(40339, 4, 2),
      2,
      withAbsoluteTarget(40342, 4, 2),
      2,
      withAbsoluteTarget(40332, 4, 2),
      2,
      withAbsoluteTarget(40340, 4, 2),
      2,
      withAbsoluteTarget(40343, 4, 2),
      withAbsoluteTarget(40325),
      withAbsoluteTarget(40334),
      endInstruction,
    ]);
    addBlock('layer', 40325, [2, 3, 3, endInstruction, 2, 2, 3, 3, endInstruction]);
    addBlock('channel', 40345, [2, withAbsoluteTarget(40351), endInstruction]);
    addBlock('layer', 40351, [1, 4, 4, 3, jump(relativeReference(1, 40360))]);
    addBlock('channel', 40365, [
      2,
      withAbsoluteTarget(40382),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(40392),
      withAbsoluteTarget(40400),
      endInstruction,
    ]);
    addBlock('layer', 40382, [
      2,
      withAbsoluteTarget(50396, 4),
      3,
      endInstruction,
      2, 2,
      withAbsoluteTarget(40408),
      endInstruction,
      2, 2,
      withAbsoluteTarget(40408),
      endInstruction,
      3, 3, 3,
      endInstruction,
    ]);
    addBlock('channel', 40418, [2, withAbsoluteTarget(40424), endInstruction]);
    addBlock('layer', 40424, [2, 2, 3, endInstruction]);
    addBlock('channel', 40432, [
      2,
      withAbsoluteTarget(37605),
      withAbsoluteTarget(37625),
      withAbsoluteTarget(40444),
      endInstruction,
    ]);
    addBlock('layer', 40444, [{ size: 3, unsupportedOn: ['oot'] }, 2, 2, 3, endInstruction]);
    addBlock('channel', 40455, [
      2,
      withAbsoluteTarget(40464),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 40464, [2, 2, 3, endInstruction]);
    addBlock('channel', 40472, [
      2,
      withAbsoluteTarget(40481),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 40481, [2, 2, 3, endInstruction]);
    addBlock('channel', 40489, [
      2,
      withAbsoluteTarget(40501),
      withAbsoluteTarget(37427),
      withAbsoluteTarget(37437),
      endInstruction,
    ]);
    addBlock('layer', 40501, [2, 2, 3, endInstruction]);
    addBlock('channel', 40509, [
      2,
      withAbsoluteTarget(40501),
      endInstruction,
      2,
      withAbsoluteTarget(40527),
      withAbsoluteTarget(37415),
      withAbsoluteTarget(37437),
      endInstruction,
    ]);
    addBlock('layer', 40527, [2, 2, 3, endInstruction]);
    addBlock('channel', 40535, [
      2,
      withAbsoluteTarget(40547),
      withAbsoluteTarget(37347),
      withAbsoluteTarget(37361),
      endInstruction,
    ]);
    addBlock('layer', 40547, [2, 2, 3, endInstruction]);
    addBlock('channel', 40555, [
      2,
      withAbsoluteTarget(40570),
      withAbsoluteTarget(40578),
      withAbsoluteTarget(40586),
      withAbsoluteTarget(40592),
      endInstruction,
    ]);
    addBlock('layer', 40570, [
      2, 2,
      withAbsoluteTarget(40598),
      endInstruction,
      2, 2,
      withAbsoluteTarget(40598),
      endInstruction,
      2,
      withAbsoluteTarget(40598),
      endInstruction,
      2,
      withAbsoluteTarget(40598),
      endInstruction,
      2, 4, 3, 4, 3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 40622, [
      withAbsoluteTarget(29394),
      endInstruction,
      withAbsoluteTarget(37108),
      endInstruction,
      2,
      withAbsoluteTarget(40649),
      withAbsoluteTarget(40657),
      withAbsoluteTarget(40665),
      withAbsoluteTarget(40669),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 40649, [
      2, 2,
      withAbsoluteTarget(40669),
      endInstruction,
      2, 2,
      withAbsoluteTarget(40669),
      endInstruction,
      2, 2, 1, 3,
      jump(relativeReference(1, 40670)),
    ]);
    addBlock('channel', 40675, [
      2, 2, 2, 2,
      withAbsoluteTarget(40693),
      withAbsoluteTarget(40703),
      withAbsoluteTarget(40713),
      endInstruction,
    ]);
    addBlock('layer', 40693, [
      2, 2, 2,
      withAbsoluteTarget(40719),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(40719),
      endInstruction,
      2,
      withAbsoluteTarget(40719),
      endInstruction,
      4,
      endInstruction,
    ]);
    addBlock('channel', 40724, [
      2, 2, 2,
      withAbsoluteTarget(40740),
      withAbsoluteTarget(40750),
      withAbsoluteTarget(40760),
      endInstruction,
    ]);
    addBlock('layer', 40740, [
      2, 2, 2,
      withAbsoluteTarget(40766),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(40766),
      endInstruction,
      2,
      withAbsoluteTarget(40766),
      endInstruction,
      4,
      endInstruction,
    ]);
    addBlock('channel', 40771, [
      2, 2, 2,
      withAbsoluteTarget(40787),
      withAbsoluteTarget(40797),
      withAbsoluteTarget(40807),
      endInstruction,
    ]);
    addBlock('layer', 40787, [
      2, 2, 2,
      withAbsoluteTarget(40813),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(40813),
      endInstruction,
      2,
      withAbsoluteTarget(40813),
      endInstruction,
      4,
      jump(relativeReference(1, 40813)),
    ]);
    addBlock('channel', 40819, [
      2, 2,
      withAbsoluteTarget(49988),
      withAbsoluteTarget(40840),
      withAbsoluteTarget(31250),
      withAbsoluteTarget(31286),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 40840, [{ size: 3, unsupportedOn: ['oot'] }, 2, 3, endInstruction]);
    addBlock('channel', 40849, [
      withAbsoluteTarget(40860),
      withAbsoluteTarget(40862),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 40860, [2, 2, 1, 4, 4, 4, 4, endInstruction]);
    addBlock('channel', 40882, [
      withAbsoluteTarget(40899),
      withAbsoluteTarget(40901),
      withAbsoluteTarget(33591),
      withAbsoluteTarget(40915),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 40899, [
      2, 2,
      withAbsoluteTarget(49868, 4),
      4, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49852, 4),
      4, 3,
      endInstruction,
    ]);
    addBlock('channel', 40929, [
      2, 2,
      withAbsoluteTarget(40901),
      withAbsoluteTarget(33591),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(40962),
      withAbsoluteTarget(40964),
      withAbsoluteTarget(40968),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(40968),
      endInstruction,
    ]);
    addBlock('layer', 40962, [
      2, 2, 2, 2,
      withAbsoluteTarget(49884, 4),
      4, 4,
      endInstruction,
    ]);
    addBlock('channel', 40983, [
      withAbsoluteTarget(41001),
      withAbsoluteTarget(40999),
      withAbsoluteTarget(40997),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 40997, [2, 2, 2, 4, 3, endInstruction]);
    addBlock('channel', 41011, [
      2,
      withAbsoluteTarget(49820),
      withAbsoluteTarget(41034),
      withAbsoluteTarget(41023),
      endInstruction,
    ]);
    addBlock('layer', 41023, [2, 4, 4, endInstruction, 4, 3, endInstruction]);
    addBlock('channel', 41042, [
      withAbsoluteTarget(49932),
      withAbsoluteTarget(33591),
      withAbsoluteTarget(41056),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 41056, [2, 3, 3, 3, endInstruction]);
    addBlock('channel', 41068, [
      2,
      withAbsoluteTarget(41079),
      withAbsoluteTarget(41077),
      endInstruction,
    ]);
    addBlock('layer', 41077, [
      2, 2,
      withAbsoluteTarget(49788, 4),
      4, 3, 2,
      withAbsoluteTarget(49804, 4),
      4, 3, 2,
      endInstruction,
    ]);
    addBlock('channel', 41108, [
      2,
      withAbsoluteTarget(49772),
      withAbsoluteTarget(41120),
      withAbsoluteTarget(41122),
      endInstruction,
    ]);
    addBlock('layer', 41120, [2, 1, 4, 3, 4, endInstruction]);
    addBlock('channel', 41135, [
      2,
      withAbsoluteTarget(49772),
      withAbsoluteTarget(41120),
      withAbsoluteTarget(41122),
      2,
      withAbsoluteTarget(41153, 4, 2),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      jump(relativeReference(1, 41140)),
    ]);
    addBlock('channel', 41165, [
      2,
      withAbsoluteTarget(41174),
      withAbsoluteTarget(41176),
      endInstruction,
    ]);
    addBlock('layer', 41174, [2, 2, 4, 3, 2, 4, 3, 2, 4, 4, endInstruction]);
    addBlock('channel', 41205, [withAbsoluteTarget(41209), endInstruction]);
    addBlock('layer', 41209, [2, 2, 3, endInstruction]);
    addBlock('channel', 41217, [
      2,
      withAbsoluteTarget(41232),
      withAbsoluteTarget(41240),
      withAbsoluteTarget(41246),
      withAbsoluteTarget(41254),
      endInstruction,
    ]);
    addBlock('layer', 41232, [
      2, 2,
      withAbsoluteTarget(41262),
      endInstruction,
      2,
      withAbsoluteTarget(41268),
      endInstruction,
      2, 2,
      withAbsoluteTarget(41262),
      endInstruction,
      2, 2,
      withAbsoluteTarget(41268),
      endInstruction,
      2, 3,
      endInstruction,
      2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 41276, [withAbsoluteTarget(41280), endInstruction]);
    addBlock('layer', 41280, [2, 2, 3, endInstruction]);
    addBlock('channel', 41288, [
      withAbsoluteTarget(41295),
      withAbsoluteTarget(41303),
      endInstruction,
    ]);
    addBlock('layer', 41295, [2, 2, 3, endInstruction, 2, 2, 4, 3, endInstruction]);
    addBlock('channel', 41315, [
      2, 2,
      withAbsoluteTarget(49900),
      withAbsoluteTarget(41376),
      withAbsoluteTarget(41376),
      withAbsoluteTarget(31794),
      withAbsoluteTarget(31802),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(41379),
      withAbsoluteTarget(41389),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(41397),
      endInstruction,
      2, 2,
      withAbsoluteTarget(49900),
      withAbsoluteTarget(41379),
      withAbsoluteTarget(41389),
      2,
      withAbsoluteTarget(72),
      withAbsoluteTarget(41397),
      endInstruction,
    ]);
    addBlock('layer', 41376, [
      2,
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(41495),
      endInstruction,
      2, 2,
      withAbsoluteTarget(41495),
      endInstruction,
      2, 2,
      withAbsoluteTarget(41495),
      endInstruction,
    ]);
    addBlock('channel', 41405, [
      2, 2,
      withAbsoluteTarget(49900),
      withAbsoluteTarget(41422),
      withAbsoluteTarget(41432),
      withAbsoluteTarget(41440),
      endInstruction,
    ]);
    addBlock('layer', 41422, [
      2, 2, 2,
      withAbsoluteTarget(41513),
      endInstruction,
      2, 2,
      withAbsoluteTarget(41513),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(41513),
      endInstruction,
    ]);
    addBlock('channel', 41450, [
      2, 2,
      withAbsoluteTarget(49740),
      withAbsoluteTarget(41467),
      withAbsoluteTarget(41477),
      withAbsoluteTarget(41485),
      endInstruction,
    ]);
    addBlock('layer', 41467, [
      2, 2, 2,
      withAbsoluteTarget(41531),
      endInstruction,
      2, 2,
      withAbsoluteTarget(41531),
      endInstruction,
      2, 2, 2,
      withAbsoluteTarget(41531),
      endInstruction,
      1, 4, 4, 4, 4,
      endInstruction,
      1, 4, 4, 4, 4,
      endInstruction,
      1, 4, 4, 4, 4,
      endInstruction,
    ]);
    addBlock('channel', 41549, [withAbsoluteTarget(41553), endInstruction]);
    addBlock('layer', 41553, [2, 1, 3, 3, endInstruction]);
    addBlock('channel', 41563, [
      2,
      withAbsoluteTarget(50316),
      withAbsoluteTarget(30646),
      endInstruction,
      2, 2,
      withAbsoluteTarget(41586),
      withAbsoluteTarget(41594),
      withAbsoluteTarget(41602),
      endInstruction,
    ]);
    addBlock('layer', 41586, [
      2, 2,
      withAbsoluteTarget(41602),
      endInstruction,
      2, 2,
      withAbsoluteTarget(41602),
      endInstruction,
      2, 4,
      endInstruction,
    ]);
    addBlock('channel', 41609, [
      2, 1, 2,
      withAbsoluteTarget(41631, 4, 2),
      withAbsoluteTarget(41636),
      withAbsoluteTarget(41633, 4, 2),
      withAbsoluteTarget(41629),
      endInstruction,
    ]);
    addBlock('layer', 41629, [2, 4, endInstruction]);
    addBlock('array', 41636, [{ size: 10, next: false }]);
    addBlock('channel', 41646, [
      2,
      withAbsoluteTarget(41658),
      withAbsoluteTarget(41666),
      withAbsoluteTarget(41670),
      endInstruction,
    ]);
    addBlock('layer', 41658, [
      2, 2,
      withAbsoluteTarget(41670),
      endInstruction,
      2, 2, 2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 41678, [
      2,
      withAbsoluteTarget(41690),
      withAbsoluteTarget(41698),
      withAbsoluteTarget(41702),
      endInstruction,
    ]);
    addBlock('layer', 41690, [
      2, 2,
      withAbsoluteTarget(41702),
      endInstruction,
      2, 2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 41708, [
      2,
      withAbsoluteTarget(41720),
      withAbsoluteTarget(41728),
      withAbsoluteTarget(41732),
      endInstruction,
    ]);
    addBlock('layer', 41720, [
      2, 2,
      withAbsoluteTarget(41732),
      endInstruction,
      2, 2, 2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 41740, [
      2,
      withAbsoluteTarget(41752),
      withAbsoluteTarget(41760),
      withAbsoluteTarget(41764),
      endInstruction,
    ]);
    addBlock('layer', 41752, [
      2, 2,
      withAbsoluteTarget(41764),
      endInstruction,
      2, 2, 2, 3,
      endInstruction,
    ]);
    addBlock('channel', 41770, [withAbsoluteTarget(41774), endInstruction]);
    addBlock('layer', 41774, [2, 3, 3, 4, 3, 3, 3, 4, 3, endInstruction]);
    addBlock('channel', 41803, [
      2,
      withAbsoluteTarget(41789),
      endInstruction,
      2,
      withAbsoluteTarget(41825),
      withAbsoluteTarget(33591),
      endInstruction,
      withAbsoluteTarget(33591),
      withAbsoluteTarget(41832),
      endInstruction,
    ]);
    addBlock('layer', 41825, [
      { size: 3, unsupportedOn: ['oot'] },
      3,
      endInstruction,
      2,
      { size: 3, unsupportedOn: ['oot'] },
      3,
      endInstruction,
    ]);
    addBlock('channel', 41841, [
      withAbsoluteTarget(49932),
      withAbsoluteTarget(41852),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 41852, [2, 3, 3, 3, 3, endInstruction]);
    addBlock('channel', 41867, [
      2, 1, 2,
      withAbsoluteTarget(41890, 4, 2),
      withAbsoluteTarget(41895),
      withAbsoluteTarget(41892, 4, 2),
      withAbsoluteTarget(41890),
      withAbsoluteTarget(33591),
      endInstruction,
    ]);
    addBlock('layer', 41890, [4, endInstruction]);
    addBlock('array', 41895, [{ size: 2, next: false }]);
    addBlock('channel', 41897, [withAbsoluteTarget(41901), endInstruction]);
    addBlock('layer', 41901, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 41914, [
      2,
      withAbsoluteTarget(49724),
      withAbsoluteTarget(41927),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 41927, [4, endInstruction]);
    addBlock('channel', 41932, [withAbsoluteTarget(41936), endInstruction]);
    addBlock('layer', 41936, [2, 2, 3, endInstruction]);
    addBlock('channel', 41944, [
      2,
      withAbsoluteTarget(42005),
      withAbsoluteTarget(42007),
      withAbsoluteTarget(42011),
      2, 2, 2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      2,
      withAbsoluteTarget(72),
      2, 2,
      withAbsoluteTarget(49988),
      withAbsoluteTarget(42024),
      withAbsoluteTarget(42030),
      withAbsoluteTarget(42040),
      2, 2,
      endInstruction,
    ]);
    addBlock('layer', 42005, [
      2, 2, 2,
      withAbsoluteTarget(49836, 4),
      4, 4,
      endInstruction,
      2, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
      2, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 44441, [
      withAbsoluteTarget(44451),
      4, 2,
      endInstruction,
    ]);
    addBlock('layer', 44451, [
      2,
      withAbsoluteTarget(48928, 4),
      4, 3, 4, 3, 4, 3, 4, 3,
      endInstruction,
    ]);
    addBlock('channel', 44537, [
      2,
      withAbsoluteTarget(44546),
      withAbsoluteTarget(44558),
      endInstruction,
    ]);
    addBlock('layer', 44546, [
      2,
      withAbsoluteTarget(49308, 4),
      2, 3,
      endInstruction,
      2,
      withAbsoluteTarget(49300, 4),
      2, 3,
      endInstruction,
    ]);
    addBlock('channel', 46622, [
      1,
      endInstruction,
      withAbsoluteTarget(46690, 4, 2),
      withAbsoluteTarget(46656, 4, 2),
      2,
      withAbsoluteTarget(46686, 4, 2),
      withAbsoluteTarget(46689),
      1,
      { size: 2, references: [relativeReference(1, 46649)] },
      withAbsoluteTarget(46689),
      jump(relativeReference(1, 46660)),
      withAbsoluteTarget(46689),
      2, 1, 2,
      { size: 2, references: [relativeReference(1, 46660)] },
      1, 2, 2,
      withAbsoluteTarget(46752),
      withAbsoluteTarget(46685, 4, 2),
      1,
      withAbsoluteTarget(46756),
      withAbsoluteTarget(46687, 4, 2),
      withAbsoluteTarget(46683),
      endInstruction,
    ]);
    addBlock('layer', 46683, [2, 3, endInstruction]);
    addBlock('channel', 46689, [
      2,
      endInstruction,
      1, 2,
      withAbsoluteTarget(46686, 4, 2),
      1,
      jump(relativeReference(1, 46664)),
      2,
      withAbsoluteTarget(46686, 4, 2),
      1, 2, 1,
      withAbsoluteTarget(46685, 4, 2),
      2, 1,
      jump(relativeReference(1, 46675)),
      withAbsoluteTarget(46686, 4, 2),
      1, 2, 2, 1,
      jump(relativeReference(1, 46664)),
      withAbsoluteTarget(47227),
      withAbsoluteTarget(46752),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46756),
      withAbsoluteTarget(46673),
      2,
      jump(relativeReference(1, 46624)),
    ]);
    addBlock('array', 46752, [{ size: 4, next: false }, { size: 4, next: false }]);
    addBlock('channel', 46760, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(46797),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46799),
      withAbsoluteTarget(46673),
      2,
      jump(relativeReference(1, 46692)),
    ]);
    addBlock('array', 46797, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 46804, [
      withAbsoluteTarget(46838),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46840),
      withAbsoluteTarget(46673),
      2,
      jump(relativeReference(1, 46692)),
    ]);
    addBlock('array', 46838, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 46845, [
      withAbsoluteTarget(46862),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46864),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46721)),
    ]);
    addBlock('array', 46862, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 46869, [
      withAbsoluteTarget(46886),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46888),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 46886, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 46890, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(46910),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46913),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46624)),
    ]);
    addBlock('array', 46910, [{ size: 3, next: false }, { size: 3, next: false }]);
    addBlock('channel', 46916, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(46936),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46939),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46624)),
    ]);
    addBlock('array', 46936, [{ size: 3, next: false }, { size: 3, next: false }]);
    addBlock('channel', 46945, [
      withAbsoluteTarget(46962),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46964),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 46962, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 46966, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(46986),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(46988),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 46986, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 46990, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47010),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47012),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 47010, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47014, [withAbsoluteTarget(47018), endInstruction]);
    addBlock('layer', 47018, [3, endInstruction]);
    addBlock('channel', 47022, [withAbsoluteTarget(47026), endInstruction]);
    addBlock('layer', 47026, [2, 4, 3, 3, endInstruction]);
    addBlock('channel', 47039, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47059),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47061),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 47059, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47063, [
      jump(absoluteReference(1, 46890)),
      2,
      withAbsoluteTarget(72),
      endInstruction,
      2,
      withAbsoluteTarget(72),
      endInstruction,
      2,
      withAbsoluteTarget(72),
      endInstruction,
      2,
      withAbsoluteTarget(72),
      endInstruction,
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47099),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47099, [{ size: 2, next: false }]);
    addBlock('channel', 47101, [
      2,
      withAbsoluteTarget(47702, 4, 2),
      1, 2, 1, 2,
      withAbsoluteTarget(47133),
      withAbsoluteTarget(47703, 4, 2),
      2,
      withAbsoluteTarget(47135),
      withAbsoluteTarget(47705, 4, 2),
      withAbsoluteTarget(47701),
      endInstruction,
    ]);
    addBlock('array', 47133, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47137, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47146),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47146, [{ size: 2, next: false }]);
    addBlock('channel', 47148, [
      2,
      withAbsoluteTarget(72),
      endInstruction,
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47163),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47163, [{ size: 2, next: false }]);
    addBlock('channel', 47165, [2, withAbsoluteTarget(72), endInstruction]);
    addBlock('channel', 47174, [
      withAbsoluteTarget(47180),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47180, [{ size: 2, next: false }]);
    addBlock('channel', 47182, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47191),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47191, [{ size: 2, next: false }]);
    addBlock('channel', 47193, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47202),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47202, [{ size: 2, next: false }]);
    addBlock('channel', 47204, [
      2,
      withAbsoluteTarget(72),
      endInstruction,
      2,
      withAbsoluteTarget(72),
      endInstruction,
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47225),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47225, [{ size: 2, next: false }]);
    addBlock('channel', 47227, [2, withAbsoluteTarget(46684, 4, 2), endInstruction]);
    addBlock('channel', 47237, [
      withAbsoluteTarget(47254),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47258),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46624)),
    ]);
    addBlock('array', 47254, [{ size: 4, next: false }, { size: 4, next: false }]);
    addBlock('channel', 47265, [
      withAbsoluteTarget(47300),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47302),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 47300, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47333, [
      withAbsoluteTarget(47364, 4, 2),
      1, 2, 1, 2,
      withAbsoluteTarget(47371),
      withAbsoluteTarget(47365, 4, 2),
      2,
      withAbsoluteTarget(47373),
      withAbsoluteTarget(47367, 4, 2),
      withAbsoluteTarget(47363),
      endInstruction,
    ]);
    addBlock('layer', 47363, [2, 3, 2, endInstruction]);
    addBlock('array', 47371, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47378, [
      withAbsoluteTarget(47395),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47397),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 47395, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47399, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47419),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47422),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46624)),
    ]);
    addBlock('array', 47419, [{ size: 3, next: false }, { size: 3, next: false }]);
    addBlock('channel', 47428, [
      withAbsoluteTarget(47445),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47448),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46624)),
    ]);
    addBlock('array', 47445, [{ size: 3, next: false }, { size: 3, next: false }]);
    addBlock('channel', 47454, [
      withAbsoluteTarget(47471),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47473),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 47471, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47475, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47495),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47497),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 47495, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47502, [
      withAbsoluteTarget(47519),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47521),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 47519, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47531, [withAbsoluteTarget(47535), endInstruction]);
    addBlock('layer', 47535, [2, 3, 3, 3, endInstruction]);
    addBlock('channel', 47550, [
      withAbsoluteTarget(47567),
      withAbsoluteTarget(46665),
      withAbsoluteTarget(47569),
      withAbsoluteTarget(46673),
      2,
      jump(absoluteReference(1, 46692)),
    ]);
    addBlock('array', 47567, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47574, [
      withAbsoluteTarget(47580),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47580, [{ size: 2, next: false }]);
    addBlock('channel', 47582, [withAbsoluteTarget(47586), endInstruction]);
    addBlock('layer', 47586, [2, 4, 4, 4, 3, endInstruction]);
    addBlock('channel', 47604, [withAbsoluteTarget(47608), endInstruction]);
    addBlock('layer', 47608, [2, 4, 3, 4, endInstruction]);
    addBlock('channel', 47631, [withAbsoluteTarget(47635), endInstruction]);
    addBlock('layer', 47635, [2, 3, 4, 3, endInstruction]);
    addBlock('channel', 47648, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47657),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47657, [{ size: 2, next: false }]);
    addBlock('channel', 47659, [withAbsoluteTarget(47663), endInstruction]);
    addBlock('layer', 47663, [2, 3, endInstruction]);
    addBlock('channel', 47675, [
      1, 2, 1, 2,
      withAbsoluteTarget(47709),
      withAbsoluteTarget(47703, 4, 2),
      2,
      withAbsoluteTarget(47711),
      withAbsoluteTarget(47705, 4, 2),
      withAbsoluteTarget(47701),
      endInstruction,
    ]);
    addBlock('layer', 47701, [2, 3, 2, endInstruction]);
    addBlock('array', 47709, [{ size: 2, next: false }, { size: 2, next: false }]);
    addBlock('channel', 47713, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47722),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47722, [{ size: 2, next: false }]);
    addBlock('channel', 47734, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47743),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47743, [{ size: 2, next: false }]);
    addBlock('channel', 47748, [
      withAbsoluteTarget(47754),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47754, [{ size: 2, next: false }]);
    addBlock('channel', 47756, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47765),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47765, [{ size: 2, next: false }]);
    addBlock('channel', 47770, [
      withAbsoluteTarget(47776),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47776, [{ size: 2, next: false }]);
    addBlock('channel', 47778, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47787),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47787, [{ size: 2, next: false }]);
    addBlock('channel', 47789, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47798),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47798, [{ size: 2, next: false }]);
    addBlock('channel', 47800, [
      withAbsoluteTarget(47227),
      withAbsoluteTarget(47809),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 47809, [{ size: 2, next: false }]);
    addBlock('channel', 48222, [
      2,
      withAbsoluteTarget(46684, 4, 2),
      2, 2,
      endInstruction,
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47237)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47265)),
      withAbsoluteTarget(48228),
      2,
      jump(absoluteReference(1, 47333)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47378)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47402)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47428)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47454)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47478)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47502)),
      withAbsoluteTarget(48228),
      withAbsoluteTarget(48296),
      endInstruction,
    ]);
    addBlock('layer', 48296, [2, 3, endInstruction]);
    addBlock('channel', 48302, [
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47531)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47550)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47574)),
      withAbsoluteTarget(48228),
      withAbsoluteTarget(48327),
      endInstruction,
    ]);
    addBlock('layer', 48327, [2, 3, jump(relativeReference(1, 48329))]);
    addBlock('channel', 48334, [
      2,
      withAbsoluteTarget(47702, 4, 2),
      withAbsoluteTarget(48228),
      jump(absoluteReference(1, 47675)),
      withAbsoluteTarget(48222),
      withAbsoluteTarget(48353),
      endInstruction,
    ]);
    addBlock('layer', 48353, [2, 3, endInstruction]);
    addBlock('channel', 48359, [
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47748)),
      withAbsoluteTarget(48222),
      jump(absoluteReference(1, 47770)),
      2,
      withAbsoluteTarget(46684, 4, 2),
      2, 2,
      endInstruction,
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46736)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46763)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46804)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46845)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46869)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46893)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46919)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46945)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46969)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46993)),
      withAbsoluteTarget(48377),
      withAbsoluteTarget(48449),
      endInstruction,
    ]);
    addBlock('layer', 48449, [2, 3, endInstruction]);
    addBlock('channel', 48455, [
      withAbsoluteTarget(48371),
      withAbsoluteTarget(48462),
      endInstruction,
    ]);
    addBlock('layer', 48462, [2, 3, 3, 3, endInstruction]);
    addBlock('channel', 48474, [
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 47042)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 46893)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 47078)),
      withAbsoluteTarget(48377),
      2,
      withAbsoluteTarget(46684, 4, 2),
      jump(absoluteReference(1, 47107)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 47174)),
      withAbsoluteTarget(48371),
      jump(absoluteReference(1, 47196)),
      2,
      withAbsoluteTarget(46684, 4, 2),
      endInstruction,
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46736)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46763)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46845)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46869)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46893)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46919)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46945)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46969)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46993)),
      withAbsoluteTarget(48581),
      endInstruction,
    ]);
    addBlock('layer', 48581, [2, 3, endInstruction]);
    addBlock('channel', 48587, [withAbsoluteTarget(48591), endInstruction]);
    addBlock('layer', 48591, [2, 3, endInstruction]);
    addBlock('channel', 48597, [
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 47042)),
      withAbsoluteTarget(48516),
      jump(absoluteReference(1, 46893)),
      withAbsoluteTarget(48613),
      endInstruction,
    ]);
    addBlock('layer', 48613, [2, 3, jump(relativeReference(1, 48615))]);
    addBlock('channel', 48620, [
      withAbsoluteTarget(48516),
      withAbsoluteTarget(48629),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 48629, [{ size: 2, next: false }]);
    addBlock('channel', 48631, [
      withAbsoluteTarget(48516),
      withAbsoluteTarget(48640),
      jump(absoluteReference(1, 46702)),
    ]);
    addBlock('array', 48640, [{ size: 2, next: false }]);
    addBlock('envelope', 48928, [{ size: 16, next: false }, { size: 20, next: false }, { size: 16, next: false }]);
    addBlock('envelope', 48996, [
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 20, next: false },
      { size: 20, next: false },
      { size: 20, next: false },
    ]);
    addBlock('envelope', 49144, [{ size: 8, next: false }]);
    addBlock('envelope', 49164, [
      { size: 12, next: false },
      { size: 12, next: false },
      { size: 16, next: false },
      { size: 8, next: false },
      { size: 16, next: false },
    ]);
    addBlock('envelope', 49236, [{ size: 16, next: false }, { size: 12, next: false }, { size: 8, next: false }]);
    addBlock('envelope', 49280, [{ size: 8, next: false }]);
    addBlock('envelope', 49300, [{ size: 8, next: false }, { size: 8, next: false }]);
    addBlock('envelope', 49568, [{ size: 12, next: false }]);
    addBlock('envelope', 49724, [{ size: 16, next: false }, { size: 16, next: false }]);
    addBlock('envelope', 49772, [
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 8, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 8, next: false },
    ]);
    addBlock('envelope', 50288, [
      { size: 16, next: false },
      { size: 12, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
    ]);
    addBlock('envelope', 50364, [
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 12, next: false },
      { size: 12, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
    ]);
    addBlock('envelope', 50480, [
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 12, next: false },
      { size: 12, next: false },
      { size: 16, next: false },
      { size: 12, next: false },
      { size: 20, next: false },
      { size: 16, next: false },
      { size: 12, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
      { size: 16, next: false },
    ]);
  }),
  'entries': {
    'NA_SE_PL_CHANGE_ARMS': 2244,
    'NA_SE_PL_BODY_BOUND': 2363,
    'NA_SE_PL_BODY_HIT': 2426,
    'NA_SE_PL_BALL_TO_GORON': 4561,
    'NA_SE_PL_GORON_CHG_ROLL': 5029,
    'NA_SE_PL_DUMMY_385': 5029,
    'NA_SE_PL_DUMMY_386': 5029,
    'NA_SE_PL_DUMMY_387': 5029,
    'NA_SE_PL_DUMMY_388': 5029,
    'NA_SE_PL_DUMMY_389': 5029,
    'NA_SE_PL_DUMMY_390': 5029,
    'NA_SE_PL_DUMMY_391': 5029,
    'NA_SE_PL_DUMMY_392': 5029,
    'NA_SE_PL_DUMMY_393': 5029,
    'NA_SE_PL_DUMMY_394': 5029,
    'NA_SE_PL_DUMMY_395': 5029,
    'NA_SE_PL_DUMMY_396': 5029,
    'NA_SE_PL_DUMMY_397': 5029,
    'NA_SE_PL_DUMMY_398': 5029,
    'NA_SE_PL_GORON_CHG_ROLL_ICE': 5029,
    'NA_SE_PL_DUMMY_401': 5060,
    'NA_SE_PL_DUMMY_402': 5060,
    'NA_SE_PL_DUMMY_403': 5060,
    'NA_SE_PL_DUMMY_404': 5060,
    'NA_SE_PL_DUMMY_405': 5060,
    'NA_SE_PL_DUMMY_406': 5060,
    'NA_SE_PL_DUMMY_407': 5060,
    'NA_SE_PL_DUMMY_408': 5060,
    'NA_SE_PL_DUMMY_409': 5060,
    'NA_SE_PL_DUMMY_410': 5060,
    'NA_SE_PL_DUMMY_411': 5060,
    'NA_SE_PL_DUMMY_412': 5060,
    'NA_SE_PL_DUMMY_413': 5060,
    'NA_SE_PL_DUMMY_414': 5060,
    'NA_SE_PL_GORON_ROLL_ICE': 5060,
    'NA_SE_EV_LIGHTNING_HARD': 16771,
    'NA_SE_IT_GORON_ROLLING_REFLECTION': 8895,
    'NA_SE_PL_DEKUNUTS_IN_GRD': 4403,
    'NA_SE_PL_DEKUNUTS_BUD': 5099,
    'NA_SE_PL_DEKUNUTS_STRUGGLE': 5352,
    'NA_SE_IT_DEKUNUTS_FLOWER_CLOSE': 8623,
    'NA_SE_DUMMY_128': 3489,
    'NA_SE_DUMMY_129': 3516,
    'NA_SE_DUMMY_130': 3520,
    'NA_SE_PL_PULL_UP_RUTO': 3524,
    'NA_SE_DUMMY_132': 3528,
    'NA_SE_DUMMY_133': 3532,
    'NA_SE_DUMMY_134': 3536,
    'NA_SE_DUMMY_135': 3540,
    'NA_SE_DUMMY_136': 3544,
    'NA_SE_DUMMY_137': 3548,
    'NA_SE_DUMMY_138': 3552,
    'NA_SE_DUMMY_139': 3556,
    'NA_SE_DUMMY_140': 3560,
    'NA_SE_DUMMY_141': 3567,
    'NA_SE_DUMMY_142': 3574,
    'NA_SE_DUMMY_143': 3581,
    'NA_SE_DUMMY_144': 3585,
    'NA_SE_DUMMY_145': 3617,
    'NA_SE_DUMMY_146': 3624,
    'NA_SE_DUMMY_147': 3631,
    'NA_SE_DUMMY_148': 3638,
    'NA_SE_DUMMY_149': 3645,
    'NA_SE_DUMMY_150': 3649,
    'NA_SE_DUMMY_151': 3656,
    'NA_SE_DUMMY_152': 3663,
    'NA_SE_DUMMY_153': 3670,
    'NA_SE_DUMMY_154': 3677,
    'NA_SE_DUMMY_155': 3684,
    'NA_SE_DUMMY_156': 1230,
    'NA_SE_DUMMY_157': 3691,
    'NA_SE_DUMMY_158': 3698,
    'NA_SE_DUMMY_159': 3705,
    'NA_SE_DUMMY_160': 3712,
    'NA_SE_DUMMY_161': 3742,
    'NA_SE_DUMMY_162': 3749,
    'NA_SE_DUMMY_163': 3756,
    'NA_SE_DUMMY_164': 3763,
    'NA_SE_DUMMY_165': 3770,
    'NA_SE_DUMMY_166': 3774,
    'NA_SE_DUMMY_167': 3781,
    'NA_SE_DUMMY_168': 3788,
    'NA_SE_DUMMY_169': 3795,
    'NA_SE_DUMMY_170': 3802,
    'NA_SE_DUMMY_171': 3809,
    'NA_SE_DUMMY_172': 3489,
    'NA_SE_DUMMY_173': 3816,
    'NA_SE_DUMMY_174': 3823,
    'NA_SE_DUMMY_175': 3830,
    'NA_SE_PL_DUMMY_240': 4801,
    'NA_SE_PL_DUMMY_241': 4801,
    'NA_SE_PL_DUMMY_242': 4801,
    'NA_SE_PL_DUMMY_243': 4801,
    'NA_SE_PL_DUMMY_244': 4801,
    'NA_SE_PL_DUMMY_245': 4801,
    'NA_SE_PL_DUMMY_246': 4801,
    'NA_SE_PL_DUMMY_247': 4801,
    'NA_SE_PL_DUMMY_248': 4801,
    'NA_SE_PL_DUMMY_249': 4801,
    'NA_SE_PL_DUMMY_250': 4801,
    'NA_SE_PL_DUMMY_251': 4801,
    'NA_SE_PL_DUMMY_252': 4801,
    'NA_SE_PL_DUMMY_253': 4801,
    'NA_SE_PL_DUMMY_254': 4801,
    'NA_SE_PL_DUMMY_255': 4801,
    'NA_SE_PL_DUMMY_256': 4826,
    'NA_SE_PL_DUMMY_257': 4826,
    'NA_SE_PL_DUMMY_258': 4826,
    'NA_SE_PL_DUMMY_259': 4826,
    'NA_SE_PL_DUMMY_260': 4826,
    'NA_SE_PL_DUMMY_261': 4826,
    'NA_SE_PL_DUMMY_262': 4826,
    'NA_SE_PL_DUMMY_263': 4826,
    'NA_SE_PL_DUMMY_264': 4826,
    'NA_SE_PL_DUMMY_265': 4826,
    'NA_SE_PL_DUMMY_266': 4826,
    'NA_SE_PL_DUMMY_267': 4826,
    'NA_SE_PL_DUMMY_268': 4826,
    'NA_SE_PL_DUMMY_269': 4826,
    'NA_SE_PL_DUMMY_270': 4826,
    'NA_SE_PL_DUMMY_271': 4826,
    'NA_SE_PL_DUMMY_272': 4845,
    'NA_SE_PL_DUMMY_273': 4845,
    'NA_SE_PL_DUMMY_274': 4845,
    'NA_SE_PL_DUMMY_275': 4845,
    'NA_SE_PL_DUMMY_276': 4845,
    'NA_SE_PL_DUMMY_277': 4845,
    'NA_SE_PL_DUMMY_278': 4845,
    'NA_SE_PL_DUMMY_279': 4845,
    'NA_SE_PL_DUMMY_280': 4845,
    'NA_SE_PL_DUMMY_281': 4845,
    'NA_SE_PL_DUMMY_282': 4845,
    'NA_SE_PL_DUMMY_283': 4845,
    'NA_SE_PL_DUMMY_284': 1230,
    'NA_SE_PL_DUMMY_285': 4845,
    'NA_SE_PL_DUMMY_286': 4845,
    'NA_SE_PL_DUMMY_287': 4845,
    'NA_SE_PL_DUMMY_288': 4866,
    'NA_SE_PL_DUMMY_289': 4866,
    'NA_SE_PL_DUMMY_290': 4866,
    'NA_SE_PL_DUMMY_291': 4866,
    'NA_SE_PL_DUMMY_292': 4866,
    'NA_SE_PL_DUMMY_293': 4866,
    'NA_SE_PL_DUMMY_294': 4866,
    'NA_SE_PL_DUMMY_295': 4866,
    'NA_SE_PL_DUMMY_296': 4866,
    'NA_SE_PL_DUMMY_297': 4866,
    'NA_SE_PL_DUMMY_298': 4866,
    'NA_SE_PL_DUMMY_299': 4866,
    'NA_SE_PL_DUMMY_300': 4866,
    'NA_SE_PL_DUMMY_301': 4866,
    'NA_SE_PL_DUMMY_302': 4866,
    'NA_SE_PL_DUMMY_303': 4866,
    'NA_SE_PL_DUMMY_304': 4896,
    'NA_SE_PL_DUMMY_305': 4896,
    'NA_SE_PL_DUMMY_306': 4896,
    'NA_SE_PL_DUMMY_307': 4896,
    'NA_SE_PL_DUMMY_308': 4896,
    'NA_SE_PL_DUMMY_309': 4896,
    'NA_SE_PL_DUMMY_310': 4896,
    'NA_SE_PL_DUMMY_311': 4896,
    'NA_SE_PL_DUMMY_312': 4896,
    'NA_SE_PL_DUMMY_313': 4896,
    'NA_SE_PL_DUMMY_314': 4896,
    'NA_SE_PL_DUMMY_315': 4896,
    'NA_SE_PL_DUMMY_316': 4896,
    'NA_SE_PL_DUMMY_317': 4896,
    'NA_SE_PL_DUMMY_318': 4896,
    'NA_SE_PL_DUMMY_319': 4896,
    'NA_SE_PL_DUMMY_320': 4920,
    'NA_SE_PL_DUMMY_321': 4920,
    'NA_SE_PL_DUMMY_322': 4920,
    'NA_SE_PL_DUMMY_323': 4920,
    'NA_SE_PL_DUMMY_324': 4920,
    'NA_SE_PL_DUMMY_325': 4920,
    'NA_SE_PL_DUMMY_326': 4920,
    'NA_SE_PL_DUMMY_327': 4920,
    'NA_SE_PL_DUMMY_328': 4920,
    'NA_SE_PL_DUMMY_329': 4920,
    'NA_SE_PL_DUMMY_330': 4920,
    'NA_SE_PL_DUMMY_331': 4920,
    'NA_SE_PL_DUMMY_332': 4920,
    'NA_SE_PL_DUMMY_333': 4920,
    'NA_SE_PL_DUMMY_334': 4920,
    'NA_SE_PL_DUMMY_335': 4920,
    'NA_SE_PL_DUMMY_336': 4944,
    'NA_SE_PL_DUMMY_337': 4944,
    'NA_SE_PL_DUMMY_338': 4944,
    'NA_SE_PL_DUMMY_339': 4944,
    'NA_SE_PL_DUMMY_340': 4944,
    'NA_SE_PL_DUMMY_341': 4944,
    'NA_SE_PL_DUMMY_342': 4944,
    'NA_SE_PL_DUMMY_343': 4944,
    'NA_SE_PL_DUMMY_344': 4944,
    'NA_SE_PL_DUMMY_345': 4944,
    'NA_SE_PL_DUMMY_346': 4944,
    'NA_SE_PL_DUMMY_347': 4944,
    'NA_SE_PL_DUMMY_348': 4944,
    'NA_SE_PL_DUMMY_349': 4944,
    'NA_SE_PL_DUMMY_350': 4944,
    'NA_SE_PL_DUMMY_351': 4944,
    'NA_SE_EV_MARATHONMAN_RISE': 4972,
    'NA_SE_PL_DUMMY_353': 4972,
    'NA_SE_PL_DUMMY_354': 4972,
    'NA_SE_PL_DUMMY_355': 4972,
    'NA_SE_PL_DUMMY_356': 4972,
    'NA_SE_PL_DUMMY_357': 4972,
    'NA_SE_PL_DUMMY_358': 4972,
    'NA_SE_PL_DUMMY_359': 4972,
    'NA_SE_PL_DUMMY_360': 4972,
    'NA_SE_PL_DUMMY_361': 4972,
    'NA_SE_PL_DUMMY_362': 4972,
    'NA_SE_PL_DUMMY_363': 4972,
    'NA_SE_PL_DUMMY_364': 4972,
    'NA_SE_PL_DUMMY_365': 4972,
    'NA_SE_PL_DUMMY_366': 4972,
    'NA_SE_PL_DUMMY_367': 4972,
    'NA_SE_EV_MARATHONMAN_LAND': 4996,
    'NA_SE_PL_DUMMY_369': 4996,
    'NA_SE_PL_DUMMY_370': 4996,
    'NA_SE_PL_DUMMY_371': 4996,
    'NA_SE_PL_DUMMY_372': 4996,
    'NA_SE_PL_DUMMY_373': 4996,
    'NA_SE_PL_DUMMY_374': 4996,
    'NA_SE_PL_DUMMY_375': 4996,
    'NA_SE_PL_DUMMY_376': 4996,
    'NA_SE_PL_DUMMY_377': 4996,
    'NA_SE_PL_DUMMY378': 4996,
    'NA_SE_PL_DUMMY_379': 4996,
    'NA_SE_PL_DUMMY_380': 4996,
    'NA_SE_PL_DUMMY_381': 4996,
    'NA_SE_PL_DUMMY_382': 4996,
    'NA_SE_PL_DUMMY_383': 4996,
    'NA_SE_VO_LI_SWORD_N': 46733,
    'NA_SE_VO_LI_SWORD_L': 46760,
    'NA_SE_VO_LI_LASH': 46622,
    'NA_SE_VO_LI_HANG': 46622,
    'NA_SE_VO_LI_CLIMB_END': 46622,
    'NA_SE_VO_LI_FREEZE': 46916,
    'NA_SE_VO_LI_FALL_S': 46622,
    'NA_SE_VO_LI_FALL_L': 46966,
    'NA_SE_VO_LI_BREATH_REST': 46990,
    'NA_SE_VO_LI_BREATH_DRINK': 47014,
    'NA_SE_VO_LI_DOWN': 47022,
    'NA_SE_VO_LI_TAKEN_AWAY': 47039,
    'NA_SE_VO_LI_HELD': 47063,
    'NA_SE_VO_LI_SNEEZE': 47066,
    'NA_SE_VO_LI_SWEAT': 47072,
    'NA_SE_VO_LI_DRINK': 47078,
    'NA_SE_VO_LI_RELAX': 47084,
    'NA_SE_VO_LI_SWORD_PUTAWAY': 47090,
    'NA_SE_VO_LI_GROAN': 47659,
    'NA_SE_VO_LI_AUTO_JUMP': 47101,
    'NA_SE_VO_LI_MAGIC_NALE': 47137,
    'NA_SE_VO_LI_SURPRISE': 47148,
    'NA_SE_VO_LI_MAGIC_FROL': 47154,
    'NA_SE_VO_LI_PUSH': 47165,
    'NA_SE_VO_LI_HOOKSHOT_HANG': 47182,
    'NA_SE_VO_LI_LAND_DAMAGE_S': 47193,
    'NA_SE_VO_LI_MAGIC_START': 47204,
    'NA_SE_VO_LI_MAGIC_ATTACK': 47210,
    'NA_SE_VO_BL_DOWN': 46966,
    'NA_SE_VO_LI_DEMO_DAMAGE': 47216,
    'NA_SE_VO_LI_SWORD_N_copy30': 46733,
    'NA_SE_VO_DUMMY_128': 48233,
    'NA_SE_VO_DUMMY_129': 48239,
    'NA_SE_VO_DUMMY_130': 48233,
    'NA_SE_VO_DUMMY_131': 48245,
    'NA_SE_VO_DUMMY_132': 48253,
    'NA_SE_VO_DUMMY_134': 48265,
    'NA_SE_VO_DUMMY_135': 48271,
    'NA_SE_VO_DUMMY_136': 48277,
    'NA_SE_VO_DUMMY_137': 48283,
    'NA_SE_VO_DUMMY_138': 48289,
    'NA_SE_VO_DUMMY_139': 48302,
    'NA_SE_VO_DUMMY_140': 48308,
    'NA_SE_VO_DUMMY_141': 48314,
    'NA_SE_VO_DUMMY_142': 47582,
    'NA_SE_VO_DUMMY_143': 47604,
    'NA_SE_VO_DUMMY_144': 48320,
    'NA_SE_VO_DUMMY_145': 47631,
    'NA_SE_VO_DUMMY_146': 47648,
    'NA_SE_VO_DUMMY_147': 47659,
    'NA_SE_VO_DUMMY_148': 48334,
    'NA_SE_VO_DUMMY_149': 47713,
    'NA_SE_VO_DUMMY_150': 48346,
    'NA_SE_VO_DUMMY_151': 47734,
    'NA_SE_VO_DUMMY_152': 48359,
    'NA_SE_VO_DUMMY_153': 47756,
    'NA_SE_VO_DUMMY_154': 48365,
    'NA_SE_VO_DUMMY_155': 47778,
    'NA_SE_VO_DUMMY_156': 47789,
    'NA_SE_VO_DUMMY_157': 47475,
    'NA_SE_VO_DUMMY_158': 47800,
    'NA_SE_VO_DUMMY_159': 46733,
    'NA_SE_VO_DUMMY_160': 48382,
    'NA_SE_VO_DUMMY_161': 48388,
    'NA_SE_VO_DUMMY_162': 48394,
    'NA_SE_VO_DUMMY_163': 48400,
    'NA_SE_VO_DUMMY_164': 48406,
    'NA_SE_VO_DUMMY_166': 48418,
    'NA_SE_VO_DUMMY_167': 48424,
    'NA_SE_VO_DUMMY_168': 48430,
    'NA_SE_VO_DUMMY_169': 48436,
    'NA_SE_VO_DUMMY_170': 48442,
    'NA_SE_VO_DUMMY_171': 48455,
    'NA_SE_VO_DUMMY_172': 48474,
    'NA_SE_VO_DUMMY_173': 48480,
    'NA_SE_VO_DUMMY_174': 47066,
    'NA_SE_VO_DUMMY_175': 47072,
    'NA_SE_VO_DUMMY_176': 48486,
    'NA_SE_VO_DUMMY_177': 47084,
    'NA_SE_VO_DUMMY_178': 48382,
    'NA_SE_VO_DUMMY_179': 47659,
    'NA_SE_VO_DUMMY_180': 48492,
    'NA_SE_VO_DUMMY_181': 47137,
    'NA_SE_VO_DUMMY_182': 47148,
    'NA_SE_VO_DUMMY_183': 47154,
    'NA_SE_VO_DUMMY_184': 48504,
    'NA_SE_VO_DUMMY_185': 47182,
    'NA_SE_VO_DUMMY_186': 48510,
    'NA_SE_VO_DUMMY_187': 47204,
    'NA_SE_VO_DUMMY_188': 47210,
    'NA_SE_VO_DUMMY_189': 46966,
    'NA_SE_VO_DUMMY_190': 47216,
    'NA_SE_VO_DUMMY_191': 46733,
    'NA_SE_VO_DUMMY_192': 48523,
    'NA_SE_VO_DUMMY_193': 48529,
    'NA_SE_VO_DUMMY_194': 48523,
    'NA_SE_VO_DUMMY_195': 48535,
    'NA_SE_VO_DUMMY_196': 48541,
    'NA_SE_VO_DUMMY_198': 48553,
    'NA_SE_VO_DUMMY_199': 48559,
    'NA_SE_VO_DUMMY_200': 48565,
    'NA_SE_VO_DUMMY_201': 48571,
    'NA_SE_VO_DUMMY_202': 48577,
    'NA_SE_VO_DUMMY_203': 48587,
    'NA_SE_VO_DUMMY_204': 48597,
    'NA_SE_VO_DUMMY_205': 48603,
    'NA_SE_VO_DUMMY_206': 47066,
    'NA_SE_VO_DUMMY_207': 47072,
    'NA_SE_VO_DUMMY_208': 48609,
    'NA_SE_VO_DUMMY_209': 47084,
    'NA_SE_VO_DUMMY_210': 47090,
    'NA_SE_VO_DUMMY_211': 47659,
    'NA_SE_VO_DUMMY_212': 48559,
    'NA_SE_VO_DUMMY_213': 47137,
    'NA_SE_VO_DUMMY_214': 47148,
    'NA_SE_VO_DUMMY_215': 47154,
    'NA_SE_VO_DUMMY_216': 48620,
    'NA_SE_VO_DUMMY_217': 47182,
    'NA_SE_VO_DUMMY_218': 48631,
    'NA_SE_VO_DUMMY_219': 47204,
    'NA_SE_VO_DUMMY_220': 47210,
    'NA_SE_VO_DUMMY_221': 46966,
    'NA_SE_VO_DUMMY_222': 47216,
    'NA_SE_VO_DUMMY_223': 46733,
    'NA_SE_PL_FREEZE_S': 3088,
    'NA_SE_PL_PUT_OUT_ITEM': 3146,
    'NA_SE_PL_DEKUNUTS_FIRE': 4362,
    'NA_SE_PL_GORON_BALLJUMP': 4383,
    'NA_SE_PL_DEKUNUTS_OUT_GRD': 4445,
    'NA_SE_PL_GORON_TO_BALL': 4541,
    'NA_SE_PL_GORON_PUNCH': 4579,
    'NA_SE_PL_GORON_BALL_CHARGE': 4646,
    'NA_SE_PL_ZORA_SWIM_DASH': 4687,
    'NA_SE_PL_ZORA_SWIM_LV': 4725,
    'NA_SE_PL_ZORA_SWIM_ROLL': 4769,
    'NA_SE_PL_GORON_SQUAT': 4785,
    'NA_SE_PL_GORON_ROLL': 5060,
    'NA_SE_PL_DEKUNUTS_BUBLE_BREATH': 5141,
    'NA_SE_PL_GORON_BALL_CHARGE_DASH': 5225,
    'NA_SE_PL_FACE_CHANGE': 5285,
    'NA_SE_PL_DEKUNUTS_ATTACK': 5451,
    'NA_SE_PL_TRANSFORM_VOICE': 5484,
    'NA_SE_PL_DEKUNUTS_DROP_BOMB': 14496,
    'NA_SE_PL_ZORA_SPARK_BARRIER': 5589,
    'NA_SE_PL_DEKUNUTS_JUMP': 5620,
    'NA_SE_PL_DEKUNUTS_JUMP2': 5620,
    'NA_SE_PL_DEKUNUTS_JUMP3': 5620,
    'NA_SE_PL_DEKUNUTS_JUMP4': 5620,
    'NA_SE_PL_DEKUNUTS_JUMP5': 5620,
    'NA_SE_IT_DEKUNUTS_FLOWER_OPEN': 8572,
    'NA_SE_IT_DEKUNUTS_FLOWER_ROLL': 8609,
    'NA_SE_IT_DEKUNUTS_BUBLE_BROKEN': 8636,
    'NA_SE_IT_DEKUNUTS_BUBLE_VANISH': 8636,
    'NA_SE_IT_SET_TRANSFORM_MASK': 8686,
    'NA_SE_IT_GORON_PUNCH_SWING': 8710,
    'NA_SE_IT_TRANSFORM_MASK_BROKEN': 8729,
    'NA_SE_IT_ZORA_KICK_SWING': 8752,
    'NA_SE_IT_DEKUNUTS_BUBLE_SHOT_LEVEL': 8773,
    'NA_SE_PL_ROLL_DUST': 3987,
    'NA_SE_PL_GORON_BALL_CHARGE_FAILED': 5190,
    'NA_SE_PL_GORON_SLIP': 5557,
    'NA_SE_PL_ROLL_SNOW_DUST': 5578,
    'NA_SE_SY_DEKUNUTS_JUMP_FAILED': 44441,
    'NA_SE_SY_TRANSFORM_MASK_FLASH': 44537,
    'NA_SE_EN_DODO_J_WALK': 23750,
    'NA_SE_EN_DODO_J_CRY': 23767,
    'NA_SE_EN_DODO_J_FIRE': 23777,
    'NA_SE_EN_DODO_J_DAMAGE': 23789,
    'NA_SE_EN_DODO_J_DEAD': 23813,
    'NA_SE_EN_BAKUO_ROLL': 27988,
    'NA_SE_EN_MIZUBABA2_VOICE': 31080,
    'NA_SE_EN_MIZUBABA2_DAMAGE': 30905,
    'NA_SE_EN_MIBOSS_FALL_OLD_OLD': 29698,
    'NA_SE_EN_MIBOSS_DAMAGE_OLD': 29726,
    'NA_SE_EN_MIBOSS_DASH_OLD': 29747,
    'NA_SE_EN_MIBOSS_DEAD_OLD': 29757,
    'NA_SE_EN_MIBOSS_GND1_OLD': 29775,
    'NA_SE_EN_GOMA_DOWN': 23842,
    'NA_SE_EN_MIBOSS_GND2_OLD': 29794,
    'NA_SE_EN_MIBOSS_UNARI_OLD': 29808,
    'NA_SE_EN_MIBOSS_RHYTHM_OLD': 29894,
    'NA_SE_EN_MIBOSS_SWORD_OLD': 29826,
    'NA_SE_EN_ANSATSUSYA_ENTRY': 29858,
    'NA_SE_EN_MIBOSS_JUMP1': 29884,
    'NA_SE_EN_MIBOSS_JUMP2': 29706,
    'NA_SE_EN_MIBOSS_VOICE1_OLD': 29946,
    'NA_SE_EN_MIBOSS_VOICE2_OLD': 29961,
    'NA_SE_EN_MIBOSS_VOICE3_OLD': 29976,
    'NA_SE_EN_INBOSS_SAND_OLD': 36763,
    'NA_SE_EN_INBOSS_ROAR_OLD': 36782,
    'NA_SE_EN_INBOSS_DAMAGE_OLD': 36798,
    'NA_SE_EN_COMMON_WEAKENED': 33603,
    'NA_SE_EN_MIBOSS_FAINT_OLD': 29912,
    'NA_SE_EN_MIBOSS_ROLLING_OLD': 29931,
    'NA_SE_EN_MIZUBABA1_DAMAGE': 30874,
    'NA_SE_EN_MIZUBABA_DEAD': 30932,
    'NA_SE_EN_DODO_M_CRY': 24047,
    'NA_SE_EN_DODO_M_DEAD': 24082,
    'NA_SE_EN_DODO_M_MOVE': 24151,
    'NA_SE_EN_DODO_M_DOWN': 24161,
    'NA_SE_EN_DODO_M_UP': 24225,
    'NA_SE_EN_MIZUBABA_TRANSFORM': 30964,
    'NA_SE_EN_DODO_M_EAT': 24262,
    'NA_SE_EN_MIZUBABA2_WALK': 31019,
    'NA_SE_EN_BOMCHU_WALK': 25090,
    'NA_SE_EN_RIZA_CRY': 25013,
    'NA_SE_EN_RIZA_ATTACK': 25046,
    'NA_SE_EN_RIZA_DAMAGE': 24274,
    'NA_SE_EN_RIZA_WARAU': 24316,
    'NA_SE_EN_RIZA_DEAD': 24330,
    'NA_SE_EN_RIZA_WALK': 24372,
    'NA_SE_EN_RIZA_JUMP': 24384,
    'NA_SE_EN_STALKID_WALK': 37127,
    'NA_SE_EN_STALKID_ATTACK': 29387,
    'NA_SE_EN_STALKID_DAMAGE': 37102,
    'NA_SE_EN_STALKID_DEAD': 37116,
    'NA_SE_EN_FLOORMASTER_SLIDING': 26328,
    'NA_SE_EN_TEKU_WALK_WATER': 26544,
    'NA_SE_EN_LIGHT_ARROW_HIT': 26878,
    'NA_SE_EN_MIZUBABA2_ATTACK': 31106,
    'NA_SE_EN_STAL_WARAU': 37252,
    'NA_SE_EN_STAL_SAKEBI': 37338,
    'NA_SE_EN_STAL_DAMAGE': 37265,
    'NA_SE_EN_STAL_DEAD': 37294,
    'NA_SE_EN_WOLFOS_APPEAR': 26960,
    'NA_SE_EN_STAL_WALK': 37238,
    'NA_SE_EN_WOLFOS_CRY': 27033,
    'NA_SE_EN_WOLFOS_ATTACK': 26974,
    'NA_SE_EN_FFLY_ATTACK': 24010,
    'NA_SE_EN_FFLY_FLY': 24026,
    'NA_SE_EN_FFLY_DEAD': 24467,
    'NA_SE_EN_WOLFOS_DAMAGE': 26991,
    'NA_SE_EN_AMOS_WALK': 39496,
    'NA_SE_EN_AMOS_WAVE': 39510,
    'NA_SE_EN_EYEGOLE_DEAD': 39562,
    'NA_SE_EN_EYEGOLE_DAMAGE': 39610,
    'NA_SE_EN_AMOS_VOICE': 39587,
    'NA_SE_EN_KUSAMUSHI_VIBE': 33818,
    'NA_SE_EN_BEE_FLY': 33843,
    'NA_SE_EN_WOLFOS_DEAD': 27012,
    'NA_SE_EN_COMMON_E_BALL': 33629,
    'NA_SE_EN_COMMON_THUNDER_THR': 33650,
    'NA_SE_EN_COMMON_E_BALL_HIT': 33684,
    'NA_SE_EN_COMMON_ELEC_ARK': 33695,
    'NA_SE_EN_SUISEN_EAT': 27261,
    'NA_SE_EN_SUISEN_DEAD': 27271,
    'NA_SE_EN_COMMON_E_BALL_THR': 33623,
    'NA_SE_EN_UTSUBO_APPEAR': 35467,
    'NA_SE_EN_BOMCHU_VOICE': 37171,
    'NA_SE_EN_BOMCHU_AIM': 37181,
    'NA_SE_EN_BOMCHU_RUN': 37206,
    'NA_SE_EN_UTSUBO_BACK': 35532,
    'NA_SE_EN_DODO_J_BREATH': 24455,
    'NA_SE_EN_DODO_J_TAIL': 25107,
    'NA_SE_EN_WOLFOS_WALK': 39157,
    'NA_SE_EN_DODO_J_EAT': 24262,
    'NA_SE_EN_DEKU_MOUTH': 30722,
    'NA_SE_EN_DEKU_ATTACK': 30734,
    'NA_SE_EN_DEKU_DAMAGE': 30750,
    'NA_SE_EN_DEKU_DEAD': 30774,
    'NA_SE_EN_MIZUBABA1_MOUTH': 30803,
    'NA_SE_EN_MIZUBABA1_ATTACK': 30813,
    'NA_SE_EN_DEKU_JR_DEAD': 30829,
    'NA_SE_EN_DEKU_SCRAPE': 30857,
    'NA_SE_EN_TAIL_FLY': 24491,
    'NA_SE_EN_TAIL_CRY': 24520,
    'NA_SE_EN_TAIL_DEAD': 24539,
    'NA_SE_EN_GOLON_STAND_IMT': 31208,
    'NA_SE_EN_STALTU_DOWN': 24594,
    'NA_SE_EN_STALTU_UP': 24567,
    'NA_SE_EN_STALTU_LAUGH': 24623,
    'NA_SE_EN_STALTU_DAMAGE': 24922,
    'NA_SE_EN_TEKU_JUMP': 24822,
    'NA_SE_EN_TEKU_DAMAGE': 26837,
    'NA_SE_EN_TEKU_DEAD': 24842,
    'NA_SE_EN_TEKU_WALK': 24642,
    'NA_SE_EN_PO_KANTERA': 24652,
    'NA_SE_EN_PO_FLY': 24671,
    'NA_SE_EN_PO_AWAY': 24690,
    'NA_SE_EN_STALKIDS_APPEAR': 24729,
    'NA_SE_EN_PO_DISAPPEAR': 24707,
    'NA_SE_EN_PO_DAMAGE': 24748,
    'NA_SE_EN_PO_DEAD': 24774,
    'NA_SE_EN_WIZ_DISAPPEAR': 25129,
    'NA_SE_EN_EXTINCT': 24996,
    'NA_SE_EN_GOLON_LAND_BIG': 23883,
    'NA_SE_EN_GERUDOFT_DOWN': 23909,
    'NA_SE_EN_EYEGOLE_ATTACK': 23940,
    'NA_SE_EN_NUTS_UP': 35843,
    'NA_SE_EN_NUTS_DOWN': 35862,
    'NA_SE_EN_NUTS_THROW': 35881,
    'NA_SE_EN_NUTS_WALK': 35897,
    'NA_SE_EN_NUTS_DAMAGE': 35910,
    'NA_SE_EN_NUTS_DEAD': 35933,
    'NA_SE_EN_NUT_FAINT': 35954,
    'NA_SE_EN_PO_BIG_GET': 26057,
    'NA_SE_EN_STALTU_ROLL': 24950,
    'NA_SE_EN_STALTU_DEAD': 24971,
    'NA_SE_EN_PO_SISTER_DEAD': 26006,
    'NA_SE_EN_BARI_SPLIT': 26133,
    'NA_SE_EN_LAST1_GROW_HEAD': 26674,
    'NA_SE_EN_NUTS_VOICE': 35975,
    'NA_SE_EN_TEKU_LAND_WATER': 25477,
    'NA_SE_EN_LAST_DAMAGE': 25778,
    'NA_SE_EN_STALWALL_ROLL': 25796,
    'NA_SE_EN_STALWALL_DASH': 25823,
    'NA_SE_EN_TEKU_JUMP_WATER': 26516,
    'NA_SE_EN_TEKU_LAND_WATER2': 26530,
    'NA_SE_EN_FALL_AIM': 25150,
    'NA_SE_EN_FALL_UP': 25166,
    'NA_SE_EN_FALL_CATCH': 26582,
    'NA_SE_EN_FALL_LAND': 23958,
    'NA_SE_EN_FALL_WALK': 25185,
    'NA_SE_EN_FALL_DAMAGE': 25201,
    'NA_SE_EN_DAIOCTA_REVERSE': 25226,
    'NA_SE_EN_KAICHO_FLUTTER': 27129,
    'NA_SE_EN_BIRI_FLY': 25251,
    'NA_SE_EN_BIRI_JUMP': 25272,
    'NA_SE_EN_BIRI_SPARK': 25315,
    'NA_SE_EN_BIRI_DEAD': 25348,
    'NA_SE_EN_COMMON_WATER_DEEP': 25404,
    'NA_SE_EN_BARI_ROLL': 26059,
    'NA_SE_EN_COMMON_FREEZE': 26077,
    'NA_SE_EN_BARI_DEAD': 26095,
    'NA_SE_EN_BATTA_FLY': 28214,
    'NA_SE_EN_BATTA_ATTACK': 28288,
    'NA_SE_EN_BATTA_DAMAGE': 28231,
    'NA_SE_EN_BATTA_DEAD': 28259,
    'NA_SE_EN_WIZ_UNARI': 28047,
    'NA_SE_EN_WIZ_RUN': 28066,
    'NA_SE_EN_WIZ_VOICE': 28095,
    'NA_SE_EN_WIZ_LAUGH': 28109,
    'NA_SE_EN_WIZ_ATTACK': 28119,
    'NA_SE_EN_WIZ_DAMAGE': 28130,
    'NA_SE_EN_WIZ_DEAD': 28143,
    'NA_SE_EN_WIZ_EXP': 28166,
    'NA_SE_EN_DAIOCTA_DEAD': 27413,
    'NA_SE_EN_DAIOCTA_DEAD2': 27442,
    'NA_SE_EN_FANTOM_DAMAGE': 23706,
    'NA_SE_EN_DAIOCTA_DAMAGE': 27369,
    'NA_SE_EN_WIZ_LAUGH2': 28201,
    'NA_SE_EN_GOLON_SIT_IMT': 31190,
    'NA_SE_EN_FANTOM_VOICE': 23671,
    'NA_SE_EN_KAICHO_DAMAGE': 27043,
    'NA_SE_EN_GOLON_COLD': 31148,
    'NA_SE_EN_GOLON_JUMP': 31172,
    'NA_SE_EN_KAICHO_CRY': 27085,
    'NA_SE_EN_KAICHO_ATTACK': 27104,
    'NA_SE_EN_GOLON_WALK': 23618,
    'NA_SE_EN_SLIME_JUMP': 27811,
    'NA_SE_EN_SLIME_DAMAGE': 27891,
    'NA_SE_EN_SLIME_BREAK': 27878,
    'NA_SE_EN_KUROSUKE_MOVE': 28012,
    'NA_SE_EN_KUROSUKE_ATTACK': 28030,
    'NA_SE_EN_SLIME_DEAD': 27902,
    'NA_SE_EN_SLIME_DEFENCE': 27868,
    'NA_SE_EN_OCTAROCK_ROCK': 25491,
    'NA_SE_EN_COMMON_WATER_SLW': 25463,
    'NA_SE_EN_OCTAROCK_JUMP': 25423,
    'NA_SE_EN_DAIOCTA_LAND': 25477,
    'NA_SE_EN_DAIOCTA_SINK': 25437,
    'NA_SE_EN_COMMON_WATER_MID': 25451,
    'NA_SE_EN_OCTAROCK_DEAD1': 25733,
    'NA_SE_EN_OCTAROCK_DEAD2': 25709,
    'NA_SE_EN_BUBLE_WING': 24026,
    'NA_SE_EN_BUBLE_MOUTH': 25505,
    'NA_SE_EN_BUBLE_LAUGH': 25526,
    'NA_SE_EN_BUBLE_BITE': 25988,
    'NA_SE_EN_BUBLE_UP': 25540,
    'NA_SE_EN_BUBLE_DOWN': 25565,
    'NA_SE_EN_BUBLE_DEAD': 25941,
    'NA_SE_EN_BUBLEFALL_FIRE': 23777,
    'NA_SE_EN_UTSUBO_DEAD': 35572,
    'NA_SE_EN_UTSUBO_DAMAGE': 35617,
    'NA_SE_EN_FROG_REAL': 35220,
    'NA_SE_EN_FROG_DAMAGE': 34728,
    'NA_SE_EN_B_SLIME_EAT': 35372,
    'NA_SE_EN_B_SLIME_LAUGH': 34654,
    'NA_SE_EN_FROG_DEAD': 34760,
    'NA_SE_EN_UTSUBO_BITE': 35649,
    'NA_SE_EN_B_SLIME_REVERSE': 35425,
    'NA_SE_EN_SLIME_JUMP1': 27838,
    'NA_SE_EN_SLIME_JUMP2': 27856,
    'NA_SE_EN_B_SLIME_BREAK': 35443,
    'NA_SE_EN_BARI_DAMAGE': 25348,
    'NA_SE_EN_HIPLOOP_LAND': 23940,
    'NA_SE_EN_MOFER_CORE_MOVE_WT': 41932,
    'NA_SE_EN_MOFER_CORE_SMJUMP': 41217,
    'NA_SE_EN_MONBLIN_GNDWAVE': 40929,
    'NA_SE_EN_MONBLIN_HAM_DOWN': 38879,
    'NA_SE_EN_MONBLIN_HAM_UP': 35822,
    'NA_SE_EN_BUBLE_DAMAGE': 25969,
    'NA_SE_EN_REDEAD_CRY': 38679,
    'NA_SE_EN_REDEAD_AIM': 38695,
    'NA_SE_EN_REDEAD_DAMAGE': 38718,
    'NA_SE_EN_REDEAD_DEAD': 38740,
    'NA_SE_EN_REDEAD_ATTACK': 25624,
    'NA_SE_EN_GOLON_KID_SOB': 31385,
    'NA_SE_EN_GOLON_KID_CRY': 31340,
    'NA_SE_EN_KAICHO_DEAD': 27064,
    'NA_SE_EN_PO_LAUGH': 25590,
    'NA_SE_EN_PO_CRY': 25679,
    'NA_SE_EN_PO_ROLL': 25607,
    'NA_SE_EN_PO_LAUGH2': 25659,
    'NA_SE_EN_GOLON_ROLLING': 27321,
    'NA_SE_EN_GOLON_READY': 27342,
    'NA_SE_EN_GOLON_DASH': 27353,
    'NA_SE_EN_PAMET_VOICE': 28585,
    'NA_SE_EN_PAMET_ROLL': 28622,
    'NA_SE_EN_PAMET_WALK': 28597,
    'NA_SE_EN_PAMET_ROAR': 28682,
    'NA_SE_EN_PAMET_WAKEUP': 28694,
    'NA_SE_EN_PAMET_REVERSE': 28645,
    'NA_SE_EN_PAMET_DAMAGE': 28737,
    'NA_SE_EN_PAMET_DEAD': 28767,
    'NA_SE_EN_BAKUO_VOICE': 27941,
    'NA_SE_EN_GOLON_WAKE_UP': 25755,
    'NA_SE_EN_GOLON_SIT_DOWN': 25765,
    'NA_SE_EN_DAIGOLON_SLEEP3': 31506,
    'NA_SE_EN_CHICKEN_FLUTTER': 26314,
    'NA_SE_EN_KOUME_ILL': 28302,
    'NA_SE_EN_KOUME_REGAIN': 28334,
    'NA_SE_EN_KOUME_DRINK': 28315,
    'NA_SE_EN_KOUME_LAUGH': 28569,
    'NA_SE_EN_KOUME_FLY': 28385,
    'NA_SE_EN_KOUME_AWAY': 28411,
    'NA_SE_EN_KOUME_MAGIC': 28344,
    'NA_SE_EN_DAIGOLON_SLEEP2': 31482,
    'NA_SE_EN_STALKIDS_JUMP': 29402,
    'NA_SE_EN_STALKIDS_FADEOUT': 29416,
    'NA_SE_EN_STALKIDS_LAUGH': 29599,
    'NA_SE_EN_STALKIDS_SHAKEHEAD': 29435,
    'NA_SE_EN_STALKIDS_ONGND': 29657,
    'NA_SE_EN_STALKIDS_SURPRISED': 29135,
    'NA_SE_EN_STALKIDS_WALK': 28958,
    'NA_SE_EN_STALKIDS_REVERSE': 29073,
    'NA_SE_EN_STALKIDS_FLOAT': 29661,
    'NA_SE_EN_EYEGOLE_EYE': 31603,
    'NA_SE_EN_STALKIDS_CAUGHT': 29381,
    'NA_SE_EN_STALKIDS_MASK_ON': 28984,
    'NA_SE_EN_TWINROBA_CUTBODY': 33587,
    'NA_SE_EN_STALKIDS_MASK_OFF': 29011,
    'NA_SE_EN_STALKIDS_RIDE': 29038,
    'NA_SE_EN_DEKNUTS_DANCE': 30465,
    'NA_SE_EN_DEKNUTS_DANCE1': 30313,
    'NA_SE_EN_DEKNUTS_DANCE2': 30374,
    'NA_SE_EN_DEKNUTS_DANCE_BIG': 30567,
    'NA_SE_EN_EYEGOLE_BEAM': 31616,
    'NA_SE_EN_GOLON_EYE_BIG': 27143,
    'NA_SE_EN_GOLON_GOOD_BIG': 27155,
    'NA_SE_EN_STALKIDS_LAUGH_MID': 29628,
    'NA_SE_EN_STALKIDS_FLOAT_COPY': 29661,
    'NA_SE_EN_STALKIDS_TURN': 29225,
    'NA_SE_EN_STALKIDS_DAMAGE': 29196,
    'NA_SE_EN_STALKIDS_SCREAM': 29334,
    'NA_SE_EN_STALKIDS_OTEDAMA2': 29239,
    'NA_SE_EN_STALKIDS_STRETCH': 29251,
    'NA_SE_EN_STALKIDS_LAUGH_MD2': 29641,
    'NA_SE_EN_OWL_FLUTTER': 26442,
    'NA_SE_EN_VALVAISA_LAND': 23883,
    'NA_SE_EN_IRONNACK_WALK': 25873,
    'NA_SE_EN_IRONNACK_SWING_AXE': 25903,
    'NA_SE_EN_STALKIDS_OTEDAMA1': 29229,
    'NA_SE_EN_PAMET_CUTTER_ON': 28706,
    'NA_SE_EN_IRONNACK_ARMOR_OFF_DEMO': 26342,
    'NA_SE_EN_PAMET_CUTTER_OFF': 28727,
    'NA_SE_EN_B_SLIME_JUMP1': 35344,
    'NA_SE_EN_B_SLIME_JUMP2': 35358,
    'NA_SE_EN_FLOORMASTER_ATTACK': 26143,
    'NA_SE_EN_FLOORMASTER_SM_WALK': 26160,
    'NA_SE_EN_FLOORMASTER_SM_DEAD': 26174,
    'NA_SE_EN_FLOORMASTER_RESTORE': 26199,
    'NA_SE_EN_FLOORMASTER_EXPAND': 26217,
    'NA_SE_EN_KUSAMUSHI_HIDE': 26239,
    'NA_SE_EN_FLOORMASTER_SM_STICK': 26248,
    'NA_SE_EN_FLOORMASTER_SM_LAND': 26274,
    'NA_SE_EN_B_SLIME_COMBINE': 35388,
    'NA_SE_EN_B_SLIME_PUNCH_MOVE': 35314,
    'NA_SE_EN_IRONNACK_ARMOR_HIT': 26936,
    'NA_SE_EN_CUTBODY': 33587,
    'NA_SE_EN_LAST1_TRANSFORM': 32158,
    'NA_SE_EN_LAST1_DEMO_BREAK': 32174,
    'NA_SE_EN_LAST1_DEMO_WALL': 32195,
    'NA_SE_EN_B_PAMET_BREAK': 32227,
    'NA_SE_EN_KONB_DEMO_MOVE_OLD': 34228,
    'NA_SE_EN_KONB_JUMP_OLD': 34249,
    'NA_SE_EN_KONB_SINK_OLD': 34269,
    'NA_SE_EN_UTSUBO_EAT': 34345,
    'NA_SE_EN_YMAJIN_HOLD_SNOW': 38354,
    'NA_SE_EN_KONB_DAMAGE_OLD': 34349,
    'NA_SE_EN_KONB_DEAD_OLD': 34372,
    'NA_SE_EN_KONB_BOUND_OLD': 34508,
    'NA_SE_EN_AWA_BOUND': 26422,
    'NA_SE_EN_AWA_BREAK': 26387,
    'NA_SE_EN_ICEB_FOOTSTEP_OLD': 33942,
    'NA_SE_EN_COMMON_THUNDER': 33663,
    'NA_SE_EN_ICEB_CRY_OLD': 34025,
    'NA_SE_EN_ICEB_STEAM_LONG_OLD': 34071,
    'NA_SE_EN_ICEB_STEAMS_DEMO_OLD': 34095,
    'NA_SE_EN_ICEB_STEAM_DEMO_UP_OLD': 34115,
    'NA_SE_EN_ICEB_DEAD_OLD': 34137,
    'NA_SE_EN_ICEB_DAMAGE_OLD': 34184,
    'NA_SE_EN_KONB_INIT_OLD': 34621,
    'NA_SE_EN_KONB_DEAD2_OLD': 34398,
    'NA_SE_EN_PIHAT_UP': 26465,
    'NA_SE_EN_PIHAT_FLY': 26771,
    'NA_SE_EN_PIHAT_DAMAGE': 26479,
    'NA_SE_EN_PIHAT_LAND': 26461,
    'NA_SE_EN_KONB_BOUND2_OLD': 34584,
    'NA_SE_EN_KONB_DEAD_JUMP_OLD': 34476,
    'NA_SE_EN_KONB_DEAD_JUMP2_OLD': 34484,
    'NA_SE_EN_FROG_JUMP': 34931,
    'NA_SE_EN_FROG_GREET': 34654,
    'NA_SE_EN_FROG_HOLD_SLIME': 35093,
    'NA_SE_EN_FROG_THROW_SLIME': 34982,
    'NA_SE_EN_FROG_JUMP_MID': 34943,
    'NA_SE_EN_KONB_BITE_OLD': 34636,
    'NA_SE_EN_FROG_PUNCH1': 35018,
    'NA_SE_EN_FROG_PUNCH2': 35059,
    'NA_SE_EN_UTSUBO_APPEAR_TRG': 35126,
    'NA_SE_EN_FROG_DOWN': 35175,
    'NA_SE_EN_FROG_JUMP_ABOVE': 34705,
    'NA_SE_EN_FROG_KICK': 35082,
    'NA_SE_EN_YMAJIN_MINI_HOLD': 38115,
    'NA_SE_EN_YMAJIN_MINI_THROW': 38151,
    'NA_SE_EN_YMAJIN_MOVE': 38187,
    'NA_SE_EN_YMAJIN_MINI_MOVE': 38197,
    'NA_SE_EN_YMAJIN_SURFACE': 38207,
    'NA_SE_EN_YMAJIN_HIDE': 38229,
    'NA_SE_EN_YMAJIN_SPLIT': 38255,
    'NA_SE_EN_YMAJIN_UNITE': 38276,
    'NA_SE_EN_YMAJIN_DEAD_BREAK': 38303,
    'NA_SE_EN_BIMOS_ROLL_HEAD': 26638,
    'NA_SE_EN_BIMOS_LAZER': 26622,
    'NA_SE_EN_BIMOS_LAZER_GND': 26654,
    'NA_SE_EN_BIMOS_AIM': 26666,
    'NA_SE_EN_BUBLEWALK_WALK': 26700,
    'NA_SE_EN_BUBLEWALK_AIM': 26721,
    'NA_SE_EN_BUBLEWALK_REVERSE': 26674,
    'NA_SE_EN_BUBLEWALK_DAMAGE': 25372,
    'NA_SE_EN_BUBLEWALK_DEAD': 26743,
    'NA_SE_EN_HIPLOOP_RUN': 35665,
    'NA_SE_EN_HIPLOOP_PAUSE': 35786,
    'NA_SE_EN_HIPLOOP_MASC_OFF': 35671,
    'NA_SE_EN_HIPLOOP_FOOT': 35713,
    'NA_SE_EN_HIPLOOP_DAMAGE': 35735,
    'NA_SE_EN_HIPLOOP_DEAD': 35764,
    'NA_SE_EN_HIPLOOP_FOOTSTEP': 35822,
    'NA_SE_EN_DEKUHIME_WALK': 36037,
    'NA_SE_EN_DEKUHIME_TURN': 36100,
    'NA_SE_EN_DEKUHIME_GREET': 36134,
    'NA_SE_EN_DEKUHIME_GREET2': 36156,
    'NA_SE_EN_PIHAT_SM_FLY': 26800,
    'NA_SE_EN_PIHAT_SM_DEAD': 24467,
    'NA_SE_EN_STALKID_APPEAR': 24249,
    'NA_SE_EN_AKINDONUTS_HIDE': 24238,
    'NA_SE_EN_RIVA_DAMAGE': 24106,
    'NA_SE_EN_RIVA_DEAD': 26864,
    'NA_SE_EN_RIVA_MOVE': 26558,
    'NA_SE_EN_DEKUHIME_VOICE_SAD': 36181,
    'NA_SE_EN_DEKUHIME_VOICE_JOY': 36201,
    'NA_SE_EN_NUTS_JUMP': 36233,
    'NA_SE_EN_NUTS_CLOTHES': 36250,
    'NA_SE_EN_SITSUJI_VOICE': 36254,
    'NA_SE_EN_LIKE_WALK': 26700,
    'NA_SE_EN_LIKE_UNARI': 25693,
    'NA_SE_EN_SUISEN_DRINK': 24438,
    'NA_SE_EN_EYEGOLE_DEMO_EYE': 24800,
    'NA_SE_EN_SUISEN_THROW': 35881,
    'NA_SE_EN_LIKE_DAMAGE': 24106,
    'NA_SE_EN_LIKE_DEAD': 26823,
    'NA_SE_EN_MGANON_SWORD': 23687,
    'NA_SE_EN_PIRATE_ATTACK': 39118,
    'NA_SE_EN_PIRATE_DAMAGE': 39131,
    'NA_SE_EN_PIRATE_DEAD': 39144,
    'NA_SE_EN_MB_MOTH_FLY': 30006,
    'NA_SE_EN_MB_MOTH_DEAD': 30086,
    'NA_SE_EN_MB_INSECT_WALK': 30292,
    'NA_SE_EN_B_PAMET_ROLL': 28893,
    'NA_SE_EN_FROG_VOICE1': 35235,
    'NA_SE_EN_GERUDOFT_WALK': 39157,
    'NA_SE_EN_FROG_VOICE2': 35255,
    'NA_SE_EN_B_PAMET_VOICE': 28873,
    'NA_SE_EN_B_PAMET_REVERSE': 28835,
    'NA_SE_EN_FREEZAD_BREATH': 25850,
    'NA_SE_EN_FREEZAD_DAMAGE': 26902,
    'NA_SE_EN_FREEZAD_DEAD': 26912,
    'NA_SE_EN_DEKUHIMA_VOICE_HURY': 36221,
    'NA_SE_EN_KINGNUTS_VOICE': 36284,
    'NA_SE_EN_FROG_RUNAWAY': 35259,
    'NA_SE_EN_LAST3_DEAD_DEAD1_OLD': 33266,
    'NA_SE_EN_LAST3_DEAD_DEAD2_OLD': 33314,
    'NA_SE_EN_FROG_RUNAWAY2': 35241,
    'NA_SE_EN_DAIGOLON_SLEEP1': 31458,
    'NA_SE_EN_IRONNACK_HIT_GND': 26953,
    'NA_SE_EN_LAST3_DEAD_WIND1_OLD': 33333,
    'NA_SE_EN_TWINROBA_LAUGH': 23635,
    'NA_SE_EN_TWINROBA_LAUGH2': 23635,
    'NA_SE_EN_IRONNACK_PULLOUT': 23635,
    'NA_SE_EN_TWINROBA_SHOOT_VOICE': 23635,
    'NA_SE_EN_LAST3_DEAD_WIND2_OLD': 33373,
    'NA_SE_EN_LAST3_DEAD_WIND3_OLD': 33415,
    'NA_SE_EN_LAST3_DEAD_LIGHTS_OLD': 33462,
    'NA_SE_EN_PIRATE_BREATH': 23635,
    'NA_SE_EN_LAST3_DEAD_ROD': 33060,
    'NA_SE_EN_LAST2_SHOUT': 32729,
    'NA_SE_EN_LAST2_PUMP_UP_OLD': 32592,
    'NA_SE_EN_LAST2_GROW_HEAD_OLD': 32680,
    'NA_SE_EN_LAST2_HEARTBEAT_OLD': 32520,
    'NA_SE_EN_ANSATSUSYA_MOVING': 27589,
    'NA_SE_EN_ANSATSUSYA_DASH_2': 27606,
    'NA_SE_EN_LAST3_DEAD_FLOAT': 33252,
    'NA_SE_EN_ANSATSUSYA_CRYING': 27462,
    'NA_SE_EN_ANSATSUSYA_SKIP': 27554,
    'NA_SE_EN_STALTURA_APPEAR': 33805,
    'NA_SE_EN_ANSATSUSYA_JUMP': 27663,
    'NA_SE_EN_ANSATSUSYA_FALL': 27679,
    'NA_SE_EN_ANSATSUSYA_DAMAGE': 27704,
    'NA_SE_EN_ANSATSUSYA_DEAD': 27735,
    'NA_SE_EN_ANSATSUSYA_SWORD': 27801,
    'NA_SE_EN_BAKUO_DEAD': 27930,
    'NA_SE_EN_BAKUO_APPEAR': 27951,
    'NA_SE_EN_LAST3_ROD_WIND_OLD': 32736,
    'NA_SE_EN_LAST3_ROD_FLOOR_OLD': 32926,
    'NA_SE_EN_LAST3_ROD_DANCE_OLD': 32783,
    'NA_SE_EN_LAST3_ROD_HOP_OLD': 32842,
    'NA_SE_EN_LAST3_ROD_HOP2_OLD': 32891,
    'NA_SE_EN_GANON_RESTORE': 33053,
    'NA_SE_EN_GOLON_CIRCLE': 31234,
    'NA_SE_EN_GOLON_CIRCLE_OFF': 31270,
    'NA_SE_EN_LAST1_BLOW_OLD': 32148,
    'NA_SE_EN_LAST1_BEAM_OLD': 32087,
    'NA_SE_EN_LAST1_ATTACK_OLD': 31722,
    'NA_SE_EN_LAST1_DAMAGE1_OLD': 31918,
    'NA_SE_EN_LAST1_DAMAGE2_OLD': 31954,
    'NA_SE_EN_LAST1_FALL_OLD': 32052,
    'NA_SE_EN_MGANON_STAND': 32274,
    'NA_SE_EN_LAST2_FIRE_OLD': 32311,
    'NA_SE_EN_STALGOLD_ROLL': 27172,
    'NA_SE_EN_LAST2_WALK_OLD': 32351,
    'NA_SE_EN_LAST2_WAIT_OLD': 32365,
    'NA_SE_EN_LAST2_JUMP_OLD': 32381,
    'NA_SE_EN_LAST2_BIRD_OLD': 32401,
    'NA_SE_EN_LAST2_BIRD2_OLD': 32467,
    'NA_SE_EN_STALTU_WAVE': 26369,
    'NA_SE_EN_STALTU_DOWN_SET': 27211,
    'NA_SE_EN_DEKU_WAKEUP': 26217,
    'NA_SE_EN_LAST2_WALK2_OLD': 32256,
    'NA_SE_EN_LAST1_FLOAT_OLD': 31880,
    'NA_SE_EN_LAST1_ATTACK_2ND_OLD': 31830,
    'NA_SE_EN_LAST1_ROLLING_OLD': 31840,
    'NA_SE_EN_LAST3_GET_LINK_OLD': 33015,
    'NA_SE_EN_PO_BIG_CRY': 27221,
    'NA_SE_EN_STALTURA_BOUND': 24204,
    'NA_SE_EN_STALGOLD_UP_CRY': 24946,
    'NA_SE_EN_GOLON_CRY': 27241,
    'NA_SE_EN_LAST3_ROD_SOFT': 32964,
    'NA_SE_EN_LAST3_ROD_MID_OLD': 32993,
    'NA_SE_EN_RIVA_BIG_APPEAR': 26922,
    'NA_SE_EN_LAST3_ROD_HARD': 33009,
    'NA_SE_EN_MUSI_WALK': 24212,
    'NA_SE_EN_LAST3_COIL_ATTACK_OLD': 32947,
    'NA_SE_EN_STALWALL_LAUGH': 24623,
    'NA_SE_EN_PIRANHA_EXIST': 36361,
    'NA_SE_EN_PIRANHA_ATTACK': 36387,
    'NA_SE_EN_PIRANHA_DEAD': 36411,
    'NA_SE_EN_KINGNUTS_DAMAGE': 36313,
    'NA_SE_EN_COMMON_DEADLIGHT': 33767,
    'NA_SE_EN_GOLONKID_WALK': 31322,
    'NA_SE_EN_YMAJIN_MINI_DAMAGE': 38321,
    'NA_SE_EN_YMAJIN_DAMAGE': 38439,
    'NA_SE_EN_KOTAKE_SURPRISED': 36450,
    'NA_SE_EN_HANDW_GET': 36493,
    'NA_SE_EN_HANDW_RELEASE': 36520,
    'NA_SE_EN_SLIME_SURFACE': 36547,
    'NA_SE_EN_KOTAKE_SLEEP': 36460,
    'NA_SE_EN_KOTAKE_SURPRISED2': 36480,
    'NA_SE_EN_NEMURI_SLEEP': 36337,
    'NA_SE_EN_LAST1_DEAD_OLD': 31998,
    'NA_SE_EN_GOLON_SIRLOIN_ROLL': 31538,
    'NA_SE_EN_GOLON_VOICE_EATFULL': 31570,
    'NA_SE_EN_GOLON_SIRLOIN_EAT': 31580,
    'NA_SE_EN_EYEGOLE_WALK': 31632,
    'NA_SE_EN_EYEGOLE_STAND': 31674,
    'NA_SE_EN_EYEGOLE_SIT': 31698,
    'NA_SE_EN_INVADER_DEAD': 36588,
    'NA_SE_EN_FOLLOWERS_BEAM_PRE': 36645,
    'NA_SE_EN_FOLLOWERS_BEAM': 36669,
    'NA_SE_EN_FOLLOWERS_DAMAGE': 36695,
    'NA_SE_EN_FOLLOWERS_DEAD': 36729,
    'NA_SE_EN_INBOSS_DEAD_PRE2_OLD': 36814,
    'NA_SE_EN_IKURA_JUMP1': 36864,
    'NA_SE_EN_IKURA_JUMP2': 36882,
    'NA_SE_EN_IKURA_DAMAGE': 36900,
    'NA_SE_EN_IKURA_DEAD': 36928,
    'NA_SE_EN_ME_DAMAGE': 36963,
    'NA_SE_EN_ME_DEAD': 36987,
    'NA_SE_EN_ME_EXIST': 37034,
    'NA_SE_EN_ME_ATTACK': 37016,
    'NA_SE_EN_GOLONKID_SOB_TALK': 31400,
    'NA_SE_EN_GOLONKID_YAWN': 31413,
    'NA_SE_EN_GOLONKID_SNORE': 31443,
    'NA_SE_EN_GOLON_SNORE1': 31296,
    'NA_SE_EN_GOLON_SNORE2': 31309,
    'NA_SE_EN_BUBLEFALL_APPEAR': 37053,
    'NA_SE_EN_INBOSS_DEAD_OLD': 36847,
    'NA_SE_EN_LAST1_BEAM2_OLD': 32122,
    'NA_SE_EN_COMMON_EXTINCT_LEV': 33707,
    'NA_SE_EN_BOSU_HEAD_MID': 37373,
    'NA_SE_EN_BOSU_HEAD_SHORT': 37380,
    'NA_SE_EN_DEBU_HEAD_MID': 37387,
    'NA_SE_EN_DEBU_HEAD_SHORT': 37394,
    'NA_SE_EN_YASE_HEAD_MID': 37401,
    'NA_SE_EN_YASE_HEAD_SHORT': 37408,
    'NA_SE_EN_BOSU_WALK': 37512,
    'NA_SE_EN_DEBU_WALK': 37536,
    'NA_SE_EN_YASE_WALK': 37560,
    'NA_SE_EN_BOSU_SIT': 37631,
    'NA_SE_EN_BOSU_STAND': 37658,
    'NA_SE_EN_BOSU_HAND': 37687,
    'NA_SE_EN_LAST3_KOMA_OLD': 33575,
    'NA_SE_EN_KONB_PREATTACK_OLD': 34308,
    'NA_SE_EN_BOSU_SHOCK': 37804,
    'NA_SE_EN_BOSU_SHIT': 37820,
    'NA_SE_EN_BOSU_ATTACK': 37701,
    'NA_SE_EN_BOSU_CYNICAL': 37701,
    'NA_SE_EN_BOSU_LAUGH': 37701,
    'NA_SE_EN_BOSU_LAUGH_DEMO': 37701,
    'NA_SE_EN_DEBU_ATTACK': 37701,
    'NA_SE_EN_DEBU_LAUGH': 37701,
    'NA_SE_EN_DEBU_PAUSE': 37701,
    'NA_SE_EN_YASE_ATTACK': 37701,
    'NA_SE_EN_YASE_LAUGH': 37701,
    'NA_SE_EN_YASE_PAUSE': 37701,
    'NA_SE_EN_BOSU_DAMAGE': 37738,
    'NA_SE_EN_DEBU_DAMAGE': 37738,
    'NA_SE_EN_YASE_DAMAGE': 37738,
    'NA_SE_EN_BOSU_DEAD': 37738,
    'NA_SE_EN_DEBU_DEAD': 37738,
    'NA_SE_EN_YASE_DEAD': 37738,
    'NA_SE_EN_DEBU_PAUSE_K': 37832,
    'NA_SE_EN_DEBU_LAUGH_SHORT_K': 37850,
    'NA_SE_EN_DEBU_LAUGH_K': 37878,
    'NA_SE_EN_YASE_PAUSE_K': 37896,
    'NA_SE_EN_YASE_LAUGH_K': 37914,
    'NA_SE_EN_BOSU_LAUGH_DEMO_K': 37934,
    'NA_SE_EN_DEBU_LAUGH_SHORT': 37872,
    'NA_SE_EN_BOSU_LAUGH_K': 37952,
    'NA_SE_EN_DEBU_ATTACK_W': 37988,
    'NA_SE_EN_YASE_ATTACK_W': 38006,
    'NA_SE_EN_BOSU_ATTACK_W': 38024,
    'NA_SE_EN_STAL_FREEZE_LIGHTS': 38052,
    'NA_SE_EN_BOSU_ATTACK_K': 37970,
    'NA_SE_EN_BOSU_SWORD': 38042,
    'NA_SE_EN_KONB_JUMP_LEV_OLD': 34293,
    'NA_SE_EN_MIBOSS_FREEZE_OLD': 29990,
    'NA_SE_EN_YMAJIN_THROW': 38408,
    'NA_SE_EN_BOSU_HEAD_BITE': 38486,
    'NA_SE_EN_BOSU_HEAD_FLOAT': 38519,
    'NA_SE_EN_LAST3_VOICE_KICK_OLD': 38542,
    'NA_SE_EN_LAST3_VOICE_KOMA_OLD': 38542,
    'NA_SE_EN_LAST3_VOICE_ROD_OLD': 38542,
    'NA_SE_EN_LAST3_VOICE_THROW_OLD': 38542,
    'NA_SE_EN_LAST3_VOICE_LAUGH_OLD': 38542,
    'NA_SE_EN_LAST3_VOICE_DAMAGE_OLD': 38574,
    'NA_SE_EN_LAST3_VOICE_DAMAGE2_OLD': 38574,
    'NA_SE_EN_LAST3_VOICE_DEAD_OLD': 38574,
    'NA_SE_EN_BOSU_DEAD_VOICE': 37774,
    'NA_SE_EN_DEBU_DEAD_VOICE': 37774,
    'NA_SE_EN_YASE_DEAD_VOICE': 37774,
    'NA_SE_EN_LAST2_BALLET_OLD': 39059,
    'NA_SE_EN_LAST2_MOONWALK_OLD': 39074,
    'NA_SE_EN_SHARP_FLOAT': 38607,
    'NA_SE_EN_SHARP_REACTION': 38627,
    'NA_SE_EN_REDEAD_WEAKENED1': 38776,
    'NA_SE_EN_REDEAD_WEAKENED_L1': 38785,
    'NA_SE_EN_REDEAD_WEAKENED2': 38856,
    'NA_SE_EN_REDEAD_WEAKENED_L2': 38879,
    'NA_SE_EN_PIRATE_ONGND': 38662,
    'NA_SE_EN_FOLLOWERS_STAY': 38964,
    'NA_SE_EN_LAST2_VOICE_BALLET': 38978,
    'NA_SE_EN_LAST2_VOICE_UAUOO1_OLD': 38978,
    'NA_SE_EN_LAST2_VOICE_UAUOO2_OLD': 38978,
    'NA_SE_EN_LAST2_VOICE_SURPRISED_OLD': 38978,
    'NA_SE_EN_LAST2_DAMAGE_OLD': 39009,
    'NA_SE_EN_LAST2_DAMAGE2_OLD': 39009,
    'NA_SE_EN_LAST2_DEAD_OLD': 39009,
    'NA_SE_EN_LAST2_UAUOO_OLD': 39042,
    'NA_SE_EN_LAST2_GYM_B_OLD': 39106,
    'NA_SE_EN_PIRATE_COOL_LAUGH': 39171,
    'NA_SE_EN_PIRATE_CYNICAL': 39171,
    'NA_SE_EN_PIRATE_DAMM_BREATH': 39171,
    'NA_SE_EN_PIRATE_SHOUT': 39171,
    'NA_SE_EN_STAL01_LAUGH': 39742,
    'NA_SE_EN_STAL02_LAUGH_SHORT': 39742,
    'NA_SE_EN_STAL03_LAUGH_BIG': 39742,
    'NA_SE_EN_STAL04_ANGER': 39784,
    'NA_SE_EN_STAL05_CYNICAL': 39784,
    'NA_SE_EN_STAL06_SURPRISED': 39784,
    'NA_SE_EN_STAL07_ANTONISHED': 39784,
    'NA_SE_EN_STAL08_CRY_BIG': 39784,
    'NA_SE_EN_STAL09_SCREAM': 39828,
    'NA_SE_EN_STAL10_LAUGH_SHY': 39855,
    'NA_SE_EN_STAL11_LAUGH_SHY2': 39855,
    'NA_SE_EN_STAL12_LAUGH_KIDLY': 39955,
    'NA_SE_EN_STAL20_CALL_MOON': 39631,
    'NA_SE_EN_STAL20_CALL_MOON2': 39631,
    'NA_SE_EN_STAL21_PSYCHO_VOICE': 39670,
    'NA_SE_EN_STALKIDS_DOWN_K': 29308,
    'NA_SE_EN_AKINDO_FLY': 39382,
    'NA_SE_EN_NPC_APPEAR': 39200,
    'NA_SE_EN_NPC_FADEAWAY': 39259,
    'NA_SE_EN_DEBU_PAUSEx2': 38071,
    'NA_SE_EN_YASE_PAUSEx2': 38086,
    'NA_SE_EN_DEBU_HEAD_UP': 38101,
    'NA_SE_EN_YASE_HEAD_UP': 38108,
    'NA_SE_EN_STAL22_LAUGH_KID_L': 39920,
    'NA_SE_EN_EVIL_POWER': 39320,
    'NA_SE_NE_STAL23_COLD': 39706,
    'NA_SE_EN_STALKIDS_GASAGOSO': 37137,
    'NA_SE_EN_BOSU_TALK': 40106,
    'NA_SE_EN_FAMOS_REVERSE1': 39413,
    'NA_SE_EN_FAMOS_REVERSE2': 39440,
    'NA_SE_EN_FAMOS_FLOAT': 39467,
    'NA_SE_EN_FAMOS_FLOAT_REVERSE': 39486,
    'NA_SE_EN_KOTAKE_ROLL': 39971,
    'NA_SE_EN_KOTAKE_FLY': 39995,
    'NA_SE_EN_THIEFBIRD_VOICE': 40045,
    'NA_SE_EN_THIEFBIRD_DAMAGE': 40062,
    'NA_SE_EN_THIEFBIRD_DEAD': 40082,
    'NA_SE_EN_STALKIDS_BODY': 40127,
    'NA_SE_EN_STALKIDS_BODY_LEV': 40139,
    'NA_SE_EN_BOSU_STAND_RAPID': 40211,
    'NA_SE_EN_STAL24_SCREAM2': 39889,
    'NA_SE_EN_STALKIDS_EARTHQUAKE': 40276,
    'NA_SE_EN_MASK_FLOAT': 40345,
    'NA_SE_EN_STALKIDS_PULLED': 40365,
    'NA_SE_EN_KITA_SALUTE': 40418,
    'NA_SE_EN_KTIA_WALK': 40432,
    'NA_SE_EN_KTIA_PAUSE_K': 40489,
    'NA_SE_EN_KITA_LAUGH_K': 40515,
    'NA_SE_EN_KITA_DAMAGE': 40455,
    'NA_SE_EN_KITA_DEAD': 40472,
    'NA_SE_EN_STALBABY_LAUGH': 40622,
    'NA_SE_EN_STALBABY_SURPRISED': 40626,
    'NA_SE_EN_KITA_BREAK': 40555,
    'NA_SE_EN_KITA_ATTACK_W': 40535,
    'NA_SE_EN_KONB_WAIT_OLD': 40630,
    'NA_SE_EN_DEATH_SCYTHE': 40675,
    'NA_SE_EN_DEATH_ROLL': 40724,
    'NA_SE_EN_DEATH_SCYTHE_LEV': 40771,
    'NA_SE_EN_DEATH_SCYTHE_ONGND': 40819,
    'NA_SE_EN_DEATH_VOICE': 40849,
    'NA_SE_EN_DEATH_DAMAGE': 40882,
    'NA_SE_EN_DEATH_DEAD': 40929,
    'NA_SE_EN_DEATH_ATTACK': 40983,
    'NA_SE_EN_DEATH_APPEAR': 41944,
    'NA_SE_EN_DEATH_HEARTBREAK': 41011,
    'NA_SE_EN_KONB_MINI_DEAD': 41042,
    'NA_SE_EN_HALF_REDEAD_LOOP': 41068,
    'NA_SE_EN_HALF_REDEAD_SURPRISE': 41108,
    'NA_SE_EN_HALF_REDEAD_SCREAME': 41135,
    'NA_SE_EN_HALF_REDEAD_TRANS': 41165,
    'NA_SE_EN_GOLON_VOICE_GENERAL': 41205,
    'NA_SE_EN_IWAIGORON_EVERYBODY': 41217,
    'NA_SE_EN_IWAIGORON_SOLO': 41276,
    'NA_SE_EN_ROMANI_WALK': 41288,
    'NA_SE_EN_MOON_SCREAM1': 41315,
    'NA_SE_EN_MOON_SCREAM2': 41405,
    'NA_SE_EN_MOON_SCREAM3': 41354,
    'NA_SE_EN_MOON_SCREAM4': 41450,
    'NA_SE_EN_STALKIDS_HEADACHE': 41549,
    'NA_SE_EN_BIGNUTS_WALK': 41563,
    'NA_SE_EN_KITA_PAUSE': 40509,
    'NA_SE_EN_ANSATSUSYA_LAUGH': 41572,
    'NA_SE_EN__copy514': 41609,
    'NA_SE_EN__copy515': 41609,
    'NA_SE_EN__copy516': 41609,
    'NA_SE_EN__copy517': 41609,
    'NA_SE_EN__copy518': 41609,
    'NA_SE_EN__copy519': 28573,
    'NA_SE_EN_DALMANI_A': 41646,
    'NA_SE_EN_DALMANI_B': 41678,
    'NA_SE_EN_DALMANI_C': 41708,
    'NA_SE_EN_DALMANI_D': 41740,
    'NA_SE_EN__2d1': 41770,
    'NA_SE_EN__2d2': 41803,
    'NA_SE_EN_EVIL_POWER_PREDEMO': 39337,
    'NA_SE_EN_KOUME_DAMAGE': 41809,
    'NA_SE_EN_KOUME_DAMAGE2': 41818,
    'NA_SE_EN_KONB_MINI_APPEAR': 41841,
    'NA_SE_EN_IRONNACK_DAMAGE': 41867,
    'NA_SE_EN_IRONNACK_DEAD': 41867,
    'NA_SE_EN_ANSATSUSYA_ONGND': 41897,
    'NA_SE_EN_ANSATSUSYA_ROCK': 41914,
    'NA_SE_EN_REDEAD_REVERSE': 38767,
    'NA_SE_EN_STALKIDS_NOSE': 41932,
    'NA_SE_IT_BIG_BOMB_EXPLOSION': 8844,
    'NA_SE_EV_SNOWBALL_BROKEN': 16301,
    'NA_SE_EV_SMALL_SNOWBALL_BROKEN': 16449,
    'NA_SE_EV_WALK_WATER': 16518,
    'NA_SE_EV_ICE_MELT_LEVEL': 18049,
    'NA_SE_VO_LI_DAMAGE_S': 46890,
    'NA_SE_VO_DUMMY_37': 47399,
    'NA_SE_VO_DUMMY_133': 48259,
    'NA_SE_VO_DUMMY_165': 48412,
    'NA_SE_VO_DUMMY_197': 48547,
    'NA_SE_EV_SIGNAL_BIGBELL': 0x4281,
    'NA_SE_EV_MUJURA_FOLLOWERS_FLY': 0x4c1f,
    'NA_SE_EV_BAT_FLY': 21114,
  },
  'sounds': [
    { 'id': 14336, 'name': 'NA_SE_EN_DODO_J_WALK' },
    { 'id': 14337, 'name': 'NA_SE_EN_DODO_J_CRY' },
    { 'id': 14338, 'name': 'NA_SE_EN_DODO_J_FIRE' },
    { 'id': 14339, 'name': 'NA_SE_EN_DODO_J_DAMAGE' },
    { 'id': 14340, 'name': 'NA_SE_EN_DODO_J_DEAD' },
    { 'id': 14341, 'name': 'NA_SE_EN_BAKUO_ROLL' },
    { 'id': 14342, 'name': 'NA_SE_EN_MIZUBABA2_VOICE' },
    { 'id': 14343, 'name': 'NA_SE_EN_MIZUBABA2_DAMAGE' },
    { 'id': 14344, 'name': 'NA_SE_EN_MIBOSS_FALL_OLD_OLD' },
    { 'id': 14345, 'name': 'NA_SE_EN_MIBOSS_DAMAGE_OLD' },
    { 'id': 14346, 'name': 'NA_SE_EN_MIBOSS_DASH_OLD' },
    { 'id': 14347, 'name': 'NA_SE_EN_MIBOSS_DEAD_OLD' },
    { 'id': 14348, 'name': 'NA_SE_EN_MIBOSS_GND1_OLD' },
    { 'id': 14349, 'name': 'NA_SE_EN_GOMA_DOWN' },
    { 'id': 14350, 'name': 'NA_SE_EN_MIBOSS_GND2_OLD' },
    { 'id': 14351, 'name': 'NA_SE_EN_MIBOSS_UNARI_OLD' },
    { 'id': 14352, 'name': 'NA_SE_EN_MIBOSS_RHYTHM_OLD' },
    { 'id': 14353, 'name': 'NA_SE_EN_MIBOSS_SWORD_OLD' },
    { 'id': 14354, 'name': 'NA_SE_EN_ANSATSUSYA_ENTRY' },
    { 'id': 14355, 'name': 'NA_SE_EN_MIBOSS_JUMP1' },
    { 'id': 14356, 'name': 'NA_SE_EN_MIBOSS_JUMP2' },
    { 'id': 14357, 'name': 'NA_SE_EN_MIBOSS_VOICE1_OLD' },
    { 'id': 14358, 'name': 'NA_SE_EN_MIBOSS_VOICE2_OLD' },
    { 'id': 14359, 'name': 'NA_SE_EN_MIBOSS_VOICE3_OLD' },
    { 'id': 14360, 'name': 'NA_SE_EN_INBOSS_SAND_OLD' },
    { 'id': 14361, 'name': 'NA_SE_EN_INBOSS_ROAR_OLD' },
    { 'id': 14362, 'name': 'NA_SE_EN_INBOSS_DAMAGE_OLD' },
    { 'id': 14363, 'name': 'NA_SE_EN_COMMON_WEAKENED' },
    { 'id': 14364, 'name': 'NA_SE_EN_MIBOSS_FAINT_OLD' },
    { 'id': 14365, 'name': 'NA_SE_EN_MIBOSS_ROLLING_OLD' },
    { 'id': 14366, 'name': 'NA_SE_EN_MIZUBABA1_DAMAGE' },
    { 'id': 14367, 'name': 'NA_SE_EN_MIZUBABA_DEAD' },
    { 'id': 14368, 'name': 'NA_SE_EN_DODO_M_CRY' },
    { 'id': 14369, 'name': 'NA_SE_EN_DODO_M_DEAD' },
    { 'id': 14370, 'name': 'NA_SE_EN_DODO_M_MOVE' },
    { 'id': 14371, 'name': 'NA_SE_EN_DODO_M_DOWN' },
    { 'id': 14372, 'name': 'NA_SE_EN_DODO_M_UP' },
    { 'id': 14373, 'name': 'NA_SE_EN_MIZUBABA_TRANSFORM' },
    { 'id': 14374, 'name': 'NA_SE_EN_DODO_M_EAT' },
    { 'id': 14375, 'name': 'NA_SE_EN_MIZUBABA2_WALK' },
    { 'id': 14376, 'name': 'NA_SE_EN_BOMCHU_WALK' },
    { 'id': 14377, 'name': 'NA_SE_EN_RIZA_CRY' },
    { 'id': 14378, 'name': 'NA_SE_EN_RIZA_ATTACK' },
    { 'id': 14379, 'name': 'NA_SE_EN_RIZA_DAMAGE' },
    { 'id': 14380, 'name': 'NA_SE_EN_RIZA_WARAU' },
    { 'id': 14381, 'name': 'NA_SE_EN_RIZA_DEAD' },
    { 'id': 14382, 'name': 'NA_SE_EN_RIZA_WALK' },
    { 'id': 14383, 'name': 'NA_SE_EN_RIZA_JUMP' },
    { 'id': 14384, 'name': 'NA_SE_EN_STALKID_WALK' },
    { 'id': 14385, 'name': 'NA_SE_EN_STALKID_ATTACK' },
    { 'id': 14386, 'name': 'NA_SE_EN_STALKID_DAMAGE' },
    { 'id': 14387, 'name': 'NA_SE_EN_STALKID_DEAD' },
    { 'id': 14388, 'name': 'NA_SE_EN_FLOORMASTER_SLIDING' },
    { 'id': 14389, 'name': 'NA_SE_EN_TEKU_WALK_WATER' },
    { 'id': 14390, 'name': 'NA_SE_EN_LIGHT_ARROW_HIT' },
    { 'id': 14391, 'name': 'NA_SE_EN_MIZUBABA2_ATTACK' },
    { 'id': 14392, 'name': 'NA_SE_EN_STAL_WARAU' },
    { 'id': 14393, 'name': 'NA_SE_EN_STAL_SAKEBI' },
    { 'id': 14394, 'name': 'NA_SE_EN_STAL_DAMAGE' },
    { 'id': 14395, 'name': 'NA_SE_EN_STAL_DEAD' },
    { 'id': 14396, 'name': 'NA_SE_EN_WOLFOS_APPEAR' },
    { 'id': 14397, 'name': 'NA_SE_EN_STAL_WALK' },
    { 'id': 14398, 'name': 'NA_SE_EN_WOLFOS_CRY' },
    { 'id': 14399, 'name': 'NA_SE_EN_WOLFOS_ATTACK' },
    { 'id': 14400, 'name': 'NA_SE_EN_FFLY_ATTACK' },
    { 'id': 14401, 'name': 'NA_SE_EN_FFLY_FLY' },
    { 'id': 14402, 'name': 'NA_SE_EN_FFLY_DEAD' },
    { 'id': 14403, 'name': 'NA_SE_EN_WOLFOS_DAMAGE' },
    { 'id': 14404, 'name': 'NA_SE_EN_AMOS_WALK' },
    { 'id': 14405, 'name': 'NA_SE_EN_AMOS_WAVE' },
    { 'id': 14406, 'name': 'NA_SE_EN_EYEGOLE_DEAD' },
    { 'id': 14407, 'name': 'NA_SE_EN_EYEGOLE_DAMAGE' },
    { 'id': 14408, 'name': 'NA_SE_EN_AMOS_VOICE' },
    { 'id': 14409, 'name': 'NA_SE_EN_KUSAMUSHI_VIBE' },
    { 'id': 14410, 'name': 'NA_SE_EN_BEE_FLY' },
    { 'id': 14411, 'name': 'NA_SE_EN_WOLFOS_DEAD' },
    { 'id': 14412, 'name': 'NA_SE_EN_COMMON_E_BALL' },
    { 'id': 14413, 'name': 'NA_SE_EN_COMMON_THUNDER_THR' },
    { 'id': 14414, 'name': 'NA_SE_EN_COMMON_E_BALL_HIT' },
    { 'id': 14415, 'name': 'NA_SE_EN_COMMON_ELEC_ARK' },
    { 'id': 14416, 'name': 'NA_SE_EN_SUISEN_EAT' },
    { 'id': 14417, 'name': 'NA_SE_EN_SUISEN_DEAD' },
    { 'id': 14418, 'name': 'NA_SE_EN_COMMON_E_BALL_THR' },
    { 'id': 14419, 'name': 'NA_SE_EN_UTSUBO_APPEAR' },
    { 'id': 14420, 'name': 'NA_SE_EN_BOMCHU_VOICE' },
    { 'id': 14421, 'name': 'NA_SE_EN_BOMCHU_AIM' },
    { 'id': 14422, 'name': 'NA_SE_EN_BOMCHU_RUN' },
    { 'id': 14423, 'name': 'NA_SE_EN_UTSUBO_BACK' },
    { 'id': 14424, 'name': 'NA_SE_EN_DODO_J_BREATH' },
    { 'id': 14425, 'name': 'NA_SE_EN_DODO_J_TAIL' },
    { 'id': 14426, 'name': 'NA_SE_EN_WOLFOS_WALK' },
    { 'id': 14427, 'name': 'NA_SE_EN_DODO_J_EAT' },
    { 'id': 14428, 'name': 'NA_SE_EN_DEKU_MOUTH' },
    { 'id': 14429, 'name': 'NA_SE_EN_DEKU_ATTACK' },
    { 'id': 14430, 'name': 'NA_SE_EN_DEKU_DAMAGE' },
    { 'id': 14431, 'name': 'NA_SE_EN_DEKU_DEAD' },
    { 'id': 14432, 'name': 'NA_SE_EN_MIZUBABA1_MOUTH' },
    { 'id': 14433, 'name': 'NA_SE_EN_MIZUBABA1_ATTACK' },
    { 'id': 14434, 'name': 'NA_SE_EN_DEKU_JR_DEAD' },
    { 'id': 14435, 'name': 'NA_SE_EN_DEKU_SCRAPE' },
    { 'id': 14436, 'name': 'NA_SE_EN_TAIL_FLY' },
    { 'id': 14437, 'name': 'NA_SE_EN_TAIL_CRY' },
    { 'id': 14438, 'name': 'NA_SE_EN_TAIL_DEAD' },
    { 'id': 14439, 'name': 'NA_SE_EN_GOLON_STAND_IMT' },
    { 'id': 14440, 'name': 'NA_SE_EN_STALTU_DOWN' },
    { 'id': 14441, 'name': 'NA_SE_EN_STALTU_UP' },
    { 'id': 14442, 'name': 'NA_SE_EN_STALTU_LAUGH' },
    { 'id': 14443, 'name': 'NA_SE_EN_STALTU_DAMAGE' },
    { 'id': 14444, 'name': 'NA_SE_EN_TEKU_JUMP' },
    { 'id': 14445, 'name': 'NA_SE_EN_TEKU_DAMAGE' },
    { 'id': 14446, 'name': 'NA_SE_EN_TEKU_DEAD' },
    { 'id': 14447, 'name': 'NA_SE_EN_TEKU_WALK' },
    { 'id': 14448, 'name': 'NA_SE_EN_PO_KANTERA' },
    { 'id': 14449, 'name': 'NA_SE_EN_PO_FLY' },
    { 'id': 14450, 'name': 'NA_SE_EN_PO_AWAY' },
    { 'id': 14451, 'name': 'NA_SE_EN_STALKIDS_APPEAR' },
    { 'id': 14452, 'name': 'NA_SE_EN_PO_DISAPPEAR' },
    { 'id': 14453, 'name': 'NA_SE_EN_PO_DAMAGE' },
    { 'id': 14454, 'name': 'NA_SE_EN_PO_DEAD' },
    { 'id': 14455, 'name': 'NA_SE_EN_WIZ_DISAPPEAR' },
    { 'id': 14456, 'name': 'NA_SE_EN_EXTINCT' },
    { 'id': 14457, 'name': 'NA_SE_EN_GOLON_LAND_BIG' },
    { 'id': 14458, 'name': 'NA_SE_EN_GERUDOFT_DOWN' },
    { 'id': 14459, 'name': 'NA_SE_EN_EYEGOLE_ATTACK' },
    { 'id': 14460, 'name': 'NA_SE_EN_NUTS_UP' },
    { 'id': 14461, 'name': 'NA_SE_EN_NUTS_DOWN' },
    { 'id': 14462, 'name': 'NA_SE_EN_NUTS_THROW' },
    { 'id': 14463, 'name': 'NA_SE_EN_NUTS_WALK' },
    { 'id': 14464, 'name': 'NA_SE_EN_NUTS_DAMAGE' },
    { 'id': 14465, 'name': 'NA_SE_EN_NUTS_DEAD' },
    { 'id': 14466, 'name': 'NA_SE_EN_NUT_FAINT' },
    { 'id': 14467, 'name': 'NA_SE_EN_PO_BIG_GET' },
    { 'id': 14468, 'name': 'NA_SE_EN_STALTU_ROLL' },
    { 'id': 14469, 'name': 'NA_SE_EN_STALTU_DEAD' },
    { 'id': 14470, 'name': 'NA_SE_EN_PO_SISTER_DEAD' },
    { 'id': 14471, 'name': 'NA_SE_EN_BARI_SPLIT' },
    { 'id': 14472, 'name': 'NA_SE_EN_LAST1_GROW_HEAD' },
    { 'id': 14473, 'name': 'NA_SE_EN_NUTS_VOICE' },
    { 'id': 14474, 'name': 'NA_SE_EN_TEKU_LAND_WATER' },
    { 'id': 14475, 'name': 'NA_SE_EN_LAST_DAMAGE' },
    { 'id': 14476, 'name': 'NA_SE_EN_STALWALL_ROLL' },
    { 'id': 14477, 'name': 'NA_SE_EN_STALWALL_DASH' },
    { 'id': 14478, 'name': 'NA_SE_EN_TEKU_JUMP_WATER' },
    { 'id': 14479, 'name': 'NA_SE_EN_TEKU_LAND_WATER2' },
    { 'id': 14480, 'name': 'NA_SE_EN_FALL_AIM' },
    { 'id': 14481, 'name': 'NA_SE_EN_FALL_UP' },
    { 'id': 14482, 'name': 'NA_SE_EN_FALL_CATCH' },
    { 'id': 14483, 'name': 'NA_SE_EN_FALL_LAND' },
    { 'id': 14484, 'name': 'NA_SE_EN_FALL_WALK' },
    { 'id': 14485, 'name': 'NA_SE_EN_FALL_DAMAGE' },
    { 'id': 14486, 'name': 'NA_SE_EN_DAIOCTA_REVERSE' },
    { 'id': 14487, 'name': 'NA_SE_EN_KAICHO_FLUTTER' },
    { 'id': 14488, 'name': 'NA_SE_EN_BIRI_FLY' },
    { 'id': 14489, 'name': 'NA_SE_EN_BIRI_JUMP' },
    { 'id': 14490, 'name': 'NA_SE_EN_BIRI_SPARK' },
    { 'id': 14491, 'name': 'NA_SE_EN_BIRI_DEAD' },
    { 'id': 14492, 'name': 'NA_SE_EN_COMMON_WATER_DEEP' },
    { 'id': 14493, 'name': 'NA_SE_EN_BARI_ROLL' },
    { 'id': 14494, 'name': 'NA_SE_EN_COMMON_FREEZE' },
    { 'id': 14495, 'name': 'NA_SE_EN_BARI_DEAD' },
    { 'id': 14496, 'name': 'NA_SE_EN_BATTA_FLY' },
    { 'id': 14497, 'name': 'NA_SE_EN_BATTA_ATTACK' },
    { 'id': 14498, 'name': 'NA_SE_EN_BATTA_DAMAGE' },
    { 'id': 14499, 'name': 'NA_SE_EN_BATTA_DEAD' },
    { 'id': 14500, 'name': 'NA_SE_EN_WIZ_UNARI' },
    { 'id': 14501, 'name': 'NA_SE_EN_WIZ_RUN' },
    { 'id': 14502, 'name': 'NA_SE_EN_WIZ_VOICE' },
    { 'id': 14503, 'name': 'NA_SE_EN_WIZ_LAUGH' },
    { 'id': 14504, 'name': 'NA_SE_EN_WIZ_ATTACK' },
    { 'id': 14505, 'name': 'NA_SE_EN_WIZ_DAMAGE' },
    { 'id': 14506, 'name': 'NA_SE_EN_WIZ_DEAD' },
    { 'id': 14507, 'name': 'NA_SE_EN_WIZ_EXP' },
    { 'id': 14508, 'name': 'NA_SE_EN_DAIOCTA_DEAD' },
    { 'id': 14509, 'name': 'NA_SE_EN_DAIOCTA_DEAD2' },
    { 'id': 14510, 'name': 'NA_SE_EN_FANTOM_DAMAGE' },
    { 'id': 14511, 'name': 'NA_SE_EN_DAIOCTA_DAMAGE' },
    { 'id': 14512, 'name': 'NA_SE_EN_WIZ_LAUGH2' },
    { 'id': 14513, 'name': 'NA_SE_EN_GOLON_SIT_IMT' },
    { 'id': 14514, 'name': 'NA_SE_EN_FANTOM_VOICE' },
    { 'id': 14515, 'name': 'NA_SE_EN_KAICHO_DAMAGE' },
    { 'id': 14516, 'name': 'NA_SE_EN_GOLON_COLD' },
    { 'id': 14517, 'name': 'NA_SE_EN_GOLON_JUMP' },
    { 'id': 14518, 'name': 'NA_SE_EN_KAICHO_CRY' },
    { 'id': 14519, 'name': 'NA_SE_EN_KAICHO_ATTACK' },
    { 'id': 14520, 'name': 'NA_SE_EN_GOLON_WALK' },
    { 'id': 14521, 'name': 'NA_SE_EN_SLIME_JUMP' },
    { 'id': 14522, 'name': 'NA_SE_EN_SLIME_DAMAGE' },
    { 'id': 14523, 'name': 'NA_SE_EN_SLIME_BREAK' },
    { 'id': 14524, 'name': 'NA_SE_EN_KUROSUKE_MOVE' },
    { 'id': 14525, 'name': 'NA_SE_EN_KUROSUKE_ATTACK' },
    { 'id': 14526, 'name': 'NA_SE_EN_SLIME_DEAD' },
    { 'id': 14527, 'name': 'NA_SE_EN_SLIME_DEFENCE' },
    { 'id': 14528, 'name': 'NA_SE_EN_OCTAROCK_ROCK' },
    { 'id': 14529, 'name': 'NA_SE_EN_COMMON_WATER_SLW' },
    { 'id': 14530, 'name': 'NA_SE_EN_OCTAROCK_JUMP' },
    { 'id': 14531, 'name': 'NA_SE_EN_DAIOCTA_LAND' },
    { 'id': 14532, 'name': 'NA_SE_EN_DAIOCTA_SINK' },
    { 'id': 14533, 'name': 'NA_SE_EN_COMMON_WATER_MID' },
    { 'id': 14534, 'name': 'NA_SE_EN_OCTAROCK_DEAD1' },
    { 'id': 14535, 'name': 'NA_SE_EN_OCTAROCK_DEAD2' },
    { 'id': 14536, 'name': 'NA_SE_EN_BUBLE_WING' },
    { 'id': 14537, 'name': 'NA_SE_EN_BUBLE_MOUTH' },
    { 'id': 14538, 'name': 'NA_SE_EN_BUBLE_LAUGH' },
    { 'id': 14539, 'name': 'NA_SE_EN_BUBLE_BITE' },
    { 'id': 14540, 'name': 'NA_SE_EN_BUBLE_UP' },
    { 'id': 14541, 'name': 'NA_SE_EN_BUBLE_DOWN' },
    { 'id': 14542, 'name': 'NA_SE_EN_BUBLE_DEAD' },
    { 'id': 14543, 'name': 'NA_SE_EN_BUBLEFALL_FIRE' },
    { 'id': 14544, 'name': 'NA_SE_EN_UTSUBO_DEAD' },
    { 'id': 14545, 'name': 'NA_SE_EN_UTSUBO_DAMAGE' },
    { 'id': 14546, 'name': 'NA_SE_EN_FROG_REAL' },
    { 'id': 14547, 'name': 'NA_SE_EN_FROG_DAMAGE' },
    { 'id': 14548, 'name': 'NA_SE_EN_B_SLIME_EAT' },
    { 'id': 14549, 'name': 'NA_SE_EN_B_SLIME_LAUGH' },
    { 'id': 14550, 'name': 'NA_SE_EN_FROG_DEAD' },
    { 'id': 14551, 'name': 'NA_SE_EN_UTSUBO_BITE' },
    { 'id': 14552, 'name': 'NA_SE_EN_B_SLIME_REVERSE' },
    { 'id': 14553, 'name': 'NA_SE_EN_SLIME_JUMP1' },
    { 'id': 14554, 'name': 'NA_SE_EN_SLIME_JUMP2' },
    { 'id': 14555, 'name': 'NA_SE_EN_B_SLIME_BREAK' },
    { 'id': 14556, 'name': 'NA_SE_EN_BARI_DAMAGE' },
    { 'id': 14557, 'name': 'NA_SE_EN_HIPLOOP_LAND' },
    { 'id': 14558, 'name': 'NA_SE_EN_MOFER_CORE_MOVE_WT' },
    { 'id': 14559, 'name': 'NA_SE_EN_MOFER_CORE_SMJUMP' },
    { 'id': 14560, 'name': 'NA_SE_EN_MONBLIN_GNDWAVE' },
    { 'id': 14561, 'name': 'NA_SE_EN_MONBLIN_HAM_DOWN' },
    { 'id': 14562, 'name': 'NA_SE_EN_MONBLIN_HAM_UP' },
    { 'id': 14563, 'name': 'NA_SE_EN_BUBLE_DAMAGE' },
    { 'id': 14564, 'name': 'NA_SE_EN_REDEAD_CRY' },
    { 'id': 14565, 'name': 'NA_SE_EN_REDEAD_AIM' },
    { 'id': 14566, 'name': 'NA_SE_EN_REDEAD_DAMAGE' },
    { 'id': 14567, 'name': 'NA_SE_EN_REDEAD_DEAD' },
    { 'id': 14568, 'name': 'NA_SE_EN_REDEAD_ATTACK' },
    { 'id': 14569, 'name': 'NA_SE_EN_GOLON_KID_SOB' },
    { 'id': 14570, 'name': 'NA_SE_EN_GOLON_KID_CRY' },
    { 'id': 14571, 'name': 'NA_SE_EN_KAICHO_DEAD' },
    { 'id': 14572, 'name': 'NA_SE_EN_PO_LAUGH' },
    { 'id': 14573, 'name': 'NA_SE_EN_PO_CRY' },
    { 'id': 14574, 'name': 'NA_SE_EN_PO_ROLL' },
    { 'id': 14575, 'name': 'NA_SE_EN_PO_LAUGH2' },
    { 'id': 14576, 'name': 'NA_SE_EN_GOLON_ROLLING' },
    { 'id': 14577, 'name': 'NA_SE_EN_GOLON_READY' },
    { 'id': 14578, 'name': 'NA_SE_EN_GOLON_DASH' },
    { 'id': 14579, 'name': 'NA_SE_EN_PAMET_VOICE' },
    { 'id': 14580, 'name': 'NA_SE_EN_PAMET_ROLL' },
    { 'id': 14581, 'name': 'NA_SE_EN_PAMET_WALK' },
    { 'id': 14582, 'name': 'NA_SE_EN_PAMET_ROAR' },
    { 'id': 14583, 'name': 'NA_SE_EN_PAMET_WAKEUP' },
    { 'id': 14584, 'name': 'NA_SE_EN_PAMET_REVERSE' },
    { 'id': 14585, 'name': 'NA_SE_EN_PAMET_DAMAGE' },
    { 'id': 14586, 'name': 'NA_SE_EN_PAMET_DEAD' },
    { 'id': 14587, 'name': 'NA_SE_EN_BAKUO_VOICE' },
    { 'id': 14588, 'name': 'NA_SE_EN_GOLON_WAKE_UP' },
    { 'id': 14589, 'name': 'NA_SE_EN_GOLON_SIT_DOWN' },
    { 'id': 14590, 'name': 'NA_SE_EN_DAIGOLON_SLEEP3' },
    { 'id': 14591, 'name': 'NA_SE_EN_CHICKEN_FLUTTER' },
    { 'id': 14592, 'name': 'NA_SE_EN_KOUME_ILL' },
    { 'id': 14593, 'name': 'NA_SE_EN_KOUME_REGAIN' },
    { 'id': 14594, 'name': 'NA_SE_EN_KOUME_DRINK' },
    { 'id': 14595, 'name': 'NA_SE_EN_KOUME_LAUGH' },
    { 'id': 14596, 'name': 'NA_SE_EN_KOUME_FLY' },
    { 'id': 14597, 'name': 'NA_SE_EN_KOUME_AWAY' },
    { 'id': 14598, 'name': 'NA_SE_EN_KOUME_MAGIC' },
    { 'id': 14599, 'name': 'NA_SE_EN_DAIGOLON_SLEEP2' },
    { 'id': 14600, 'name': 'NA_SE_EN_STALKIDS_JUMP' },
    { 'id': 14601, 'name': 'NA_SE_EN_STALKIDS_FADEOUT' },
    { 'id': 14602, 'name': 'NA_SE_EN_STALKIDS_LAUGH' },
    { 'id': 14603, 'name': 'NA_SE_EN_STALKIDS_SHAKEHEAD' },
    { 'id': 14604, 'name': 'NA_SE_EN_STALKIDS_ONGND' },
    { 'id': 14605, 'name': 'NA_SE_EN_STALKIDS_SURPRISED' },
    { 'id': 14606, 'name': 'NA_SE_EN_STALKIDS_WALK' },
    { 'id': 14607, 'name': 'NA_SE_EN_STALKIDS_REVERSE' },
    { 'id': 14608, 'name': 'NA_SE_EN_STALKIDS_FLOAT' },
    { 'id': 14609, 'name': 'NA_SE_EN_EYEGOLE_EYE' },
    { 'id': 14610, 'name': 'NA_SE_EN_STALKIDS_CAUGHT' },
    { 'id': 14611, 'name': 'NA_SE_EN_STALKIDS_MASK_ON' },
    { 'id': 14612, 'name': 'NA_SE_EN_TWINROBA_CUTBODY' },
    { 'id': 14613, 'name': 'NA_SE_EN_STALKIDS_MASK_OFF' },
    { 'id': 14614, 'name': 'NA_SE_EN_STALKIDS_RIDE' },
    { 'id': 14615, 'name': 'NA_SE_EN_DEKNUTS_DANCE' },
    { 'id': 14616, 'name': 'NA_SE_EN_DEKNUTS_DANCE1' },
    { 'id': 14617, 'name': 'NA_SE_EN_DEKNUTS_DANCE2' },
    { 'id': 14618, 'name': 'NA_SE_EN_DEKNUTS_DANCE_BIG' },
    { 'id': 14619, 'name': 'NA_SE_EN_EYEGOLE_BEAM' },
    { 'id': 14620, 'name': 'NA_SE_EN_GOLON_EYE_BIG' },
    { 'id': 14621, 'name': 'NA_SE_EN_GOLON_GOOD_BIG' },
    { 'id': 14622, 'name': 'NA_SE_EN_STALKIDS_LAUGH_MID' },
    { 'id': 14623, 'name': 'NA_SE_EN_STALKIDS_FLOAT_COPY' },
    { 'id': 14624, 'name': 'NA_SE_EN_STALKIDS_TURN' },
    { 'id': 14625, 'name': 'NA_SE_EN_STALKIDS_DAMAGE' },
    { 'id': 14626, 'name': 'NA_SE_EN_STALKIDS_SCREAM' },
    { 'id': 14627, 'name': 'NA_SE_EN_STALKIDS_OTEDAMA2' },
    { 'id': 14628, 'name': 'NA_SE_EN_STALKIDS_STRETCH' },
    { 'id': 14629, 'name': 'NA_SE_EN_STALKIDS_LAUGH_MD2' },
    { 'id': 14630, 'name': 'NA_SE_EN_OWL_FLUTTER' },
    { 'id': 14631, 'name': 'NA_SE_EN_VALVAISA_LAND' },
    { 'id': 14632, 'name': 'NA_SE_EN_IRONNACK_WALK' },
    { 'id': 14633, 'name': 'NA_SE_EN_IRONNACK_SWING_AXE' },
    { 'id': 14634, 'name': 'NA_SE_EN_STALKIDS_OTEDAMA1' },
    { 'id': 14635, 'name': 'NA_SE_EN_PAMET_CUTTER_ON' },
    { 'id': 14636, 'name': 'NA_SE_EN_IRONNACK_ARMOR_OFF_DEMO' },
    { 'id': 14637, 'name': 'NA_SE_EN_PAMET_CUTTER_OFF' },
    { 'id': 14638, 'name': 'NA_SE_EN_B_SLIME_JUMP1' },
    { 'id': 14639, 'name': 'NA_SE_EN_B_SLIME_JUMP2' },
    { 'id': 14640, 'name': 'NA_SE_EN_FLOORMASTER_ATTACK' },
    { 'id': 14641, 'name': 'NA_SE_EN_FLOORMASTER_SM_WALK' },
    { 'id': 14642, 'name': 'NA_SE_EN_FLOORMASTER_SM_DEAD' },
    { 'id': 14643, 'name': 'NA_SE_EN_FLOORMASTER_RESTORE' },
    { 'id': 14644, 'name': 'NA_SE_EN_FLOORMASTER_EXPAND' },
    { 'id': 14645, 'name': 'NA_SE_EN_KUSAMUSHI_HIDE' },
    { 'id': 14646, 'name': 'NA_SE_EN_FLOORMASTER_SM_STICK' },
    { 'id': 14647, 'name': 'NA_SE_EN_FLOORMASTER_SM_LAND' },
    { 'id': 14648, 'name': 'NA_SE_EN_B_SLIME_COMBINE' },
    { 'id': 14649, 'name': 'NA_SE_EN_B_SLIME_PUNCH_MOVE' },
    { 'id': 14650, 'name': 'NA_SE_EN_IRONNACK_ARMOR_HIT' },
    { 'id': 14651, 'name': 'NA_SE_EN_CUTBODY' },
    { 'id': 14652, 'name': 'NA_SE_EN_LAST1_TRANSFORM' },
    { 'id': 14653, 'name': 'NA_SE_EN_LAST1_DEMO_BREAK' },
    { 'id': 14654, 'name': 'NA_SE_EN_LAST1_DEMO_WALL' },
    { 'id': 14655, 'name': 'NA_SE_EN_B_PAMET_BREAK' },
    { 'id': 14656, 'name': 'NA_SE_EN_KONB_DEMO_MOVE_OLD' },
    { 'id': 14657, 'name': 'NA_SE_EN_KONB_JUMP_OLD' },
    { 'id': 14658, 'name': 'NA_SE_EN_KONB_SINK_OLD' },
    { 'id': 14659, 'name': 'NA_SE_EN_UTSUBO_EAT' },
    { 'id': 14660, 'name': 'NA_SE_EN_YMAJIN_HOLD_SNOW' },
    { 'id': 14661, 'name': 'NA_SE_EN_KONB_DAMAGE_OLD' },
    { 'id': 14662, 'name': 'NA_SE_EN_KONB_DEAD_OLD' },
    { 'id': 14663, 'name': 'NA_SE_EN_KONB_BOUND_OLD' },
    { 'id': 14664, 'name': 'NA_SE_EN_AWA_BOUND' },
    { 'id': 14665, 'name': 'NA_SE_EN_AWA_BREAK' },
    { 'id': 14666, 'name': 'NA_SE_EN_ICEB_FOOTSTEP_OLD' },
    { 'id': 14667, 'name': 'NA_SE_EN_COMMON_THUNDER' },
    { 'id': 14668, 'name': 'NA_SE_EN_ICEB_CRY_OLD' },
    { 'id': 14669, 'name': 'NA_SE_EN_ICEB_STEAM_LONG_OLD' },
    { 'id': 14670, 'name': 'NA_SE_EN_ICEB_STEAMS_DEMO_OLD' },
    { 'id': 14671, 'name': 'NA_SE_EN_ICEB_STEAM_DEMO_UP_OLD' },
    { 'id': 14672, 'name': 'NA_SE_EN_ICEB_DEAD_OLD' },
    { 'id': 14673, 'name': 'NA_SE_EN_ICEB_DAMAGE_OLD' },
    { 'id': 14674, 'name': 'NA_SE_EN_KONB_INIT_OLD' },
    { 'id': 14675, 'name': 'NA_SE_EN_KONB_DEAD2_OLD' },
    { 'id': 14676, 'name': 'NA_SE_EN_PIHAT_UP' },
    { 'id': 14677, 'name': 'NA_SE_EN_PIHAT_FLY' },
    { 'id': 14678, 'name': 'NA_SE_EN_PIHAT_DAMAGE' },
    { 'id': 14679, 'name': 'NA_SE_EN_PIHAT_LAND' },
    { 'id': 14680, 'name': 'NA_SE_EN_KONB_BOUND2_OLD' },
    { 'id': 14681, 'name': 'NA_SE_EN_KONB_DEAD_JUMP_OLD' },
    { 'id': 14682, 'name': 'NA_SE_EN_KONB_DEAD_JUMP2_OLD' },
    { 'id': 14683, 'name': 'NA_SE_EN_FROG_JUMP' },
    { 'id': 14684, 'name': 'NA_SE_EN_FROG_GREET' },
    { 'id': 14685, 'name': 'NA_SE_EN_FROG_HOLD_SLIME' },
    { 'id': 14686, 'name': 'NA_SE_EN_FROG_THROW_SLIME' },
    { 'id': 14687, 'name': 'NA_SE_EN_FROG_JUMP_MID' },
    { 'id': 14688, 'name': 'NA_SE_EN_KONB_BITE_OLD' },
    { 'id': 14689, 'name': 'NA_SE_EN_FROG_PUNCH1' },
    { 'id': 14690, 'name': 'NA_SE_EN_FROG_PUNCH2' },
    { 'id': 14691, 'name': 'NA_SE_EN_UTSUBO_APPEAR_TRG' },
    { 'id': 14692, 'name': 'NA_SE_EN_FROG_DOWN' },
    { 'id': 14693, 'name': 'NA_SE_EN_FROG_JUMP_ABOVE' },
    { 'id': 14694, 'name': 'NA_SE_EN_FROG_KICK' },
    { 'id': 14695, 'name': 'NA_SE_EN_YMAJIN_MINI_HOLD' },
    { 'id': 14696, 'name': 'NA_SE_EN_YMAJIN_MINI_THROW' },
    { 'id': 14697, 'name': 'NA_SE_EN_YMAJIN_MOVE' },
    { 'id': 14698, 'name': 'NA_SE_EN_YMAJIN_MINI_MOVE' },
    { 'id': 14699, 'name': 'NA_SE_EN_YMAJIN_SURFACE' },
    { 'id': 14700, 'name': 'NA_SE_EN_YMAJIN_HIDE' },
    { 'id': 14701, 'name': 'NA_SE_EN_YMAJIN_SPLIT' },
    { 'id': 14702, 'name': 'NA_SE_EN_YMAJIN_UNITE' },
    { 'id': 14703, 'name': 'NA_SE_EN_YMAJIN_DEAD_BREAK' },
    { 'id': 14704, 'name': 'NA_SE_EN_BIMOS_ROLL_HEAD' },
    { 'id': 14705, 'name': 'NA_SE_EN_BIMOS_LAZER' },
    { 'id': 14706, 'name': 'NA_SE_EN_BIMOS_LAZER_GND' },
    { 'id': 14707, 'name': 'NA_SE_EN_BIMOS_AIM' },
    { 'id': 14708, 'name': 'NA_SE_EN_BUBLEWALK_WALK' },
    { 'id': 14709, 'name': 'NA_SE_EN_BUBLEWALK_AIM' },
    { 'id': 14710, 'name': 'NA_SE_EN_BUBLEWALK_REVERSE' },
    { 'id': 14711, 'name': 'NA_SE_EN_BUBLEWALK_DAMAGE' },
    { 'id': 14712, 'name': 'NA_SE_EN_BUBLEWALK_DEAD' },
    { 'id': 14713, 'name': 'NA_SE_EN_HIPLOOP_RUN' },
    { 'id': 14714, 'name': 'NA_SE_EN_HIPLOOP_PAUSE' },
    { 'id': 14715, 'name': 'NA_SE_EN_HIPLOOP_MASC_OFF' },
    { 'id': 14716, 'name': 'NA_SE_EN_HIPLOOP_FOOT' },
    { 'id': 14717, 'name': 'NA_SE_EN_HIPLOOP_DAMAGE' },
    { 'id': 14718, 'name': 'NA_SE_EN_HIPLOOP_DEAD' },
    { 'id': 14719, 'name': 'NA_SE_EN_HIPLOOP_FOOTSTEP' },
    { 'id': 14720, 'name': 'NA_SE_EN_DEKUHIME_WALK' },
    { 'id': 14721, 'name': 'NA_SE_EN_DEKUHIME_TURN' },
    { 'id': 14722, 'name': 'NA_SE_EN_DEKUHIME_GREET' },
    { 'id': 14723, 'name': 'NA_SE_EN_DEKUHIME_GREET2' },
    { 'id': 14724, 'name': 'NA_SE_EN_PIHAT_SM_FLY' },
    { 'id': 14725, 'name': 'NA_SE_EN_PIHAT_SM_DEAD' },
    { 'id': 14726, 'name': 'NA_SE_EN_STALKID_APPEAR' },
    { 'id': 14727, 'name': 'NA_SE_EN_AKINDONUTS_HIDE' },
    { 'id': 14728, 'name': 'NA_SE_EN_RIVA_DAMAGE' },
    { 'id': 14729, 'name': 'NA_SE_EN_RIVA_DEAD' },
    { 'id': 14730, 'name': 'NA_SE_EN_RIVA_MOVE' },
    { 'id': 14731, 'name': 'NA_SE_EN_DEKUHIME_VOICE_SAD' },
    { 'id': 14732, 'name': 'NA_SE_EN_DEKUHIME_VOICE_JOY' },
    { 'id': 14733, 'name': 'NA_SE_EN_NUTS_JUMP' },
    { 'id': 14734, 'name': 'NA_SE_EN_NUTS_CLOTHES' },
    { 'id': 14735, 'name': 'NA_SE_EN_SITSUJI_VOICE' },
    { 'id': 14736, 'name': 'NA_SE_EN_LIKE_WALK' },
    { 'id': 14737, 'name': 'NA_SE_EN_LIKE_UNARI' },
    { 'id': 14738, 'name': 'NA_SE_EN_SUISEN_DRINK' },
    { 'id': 14739, 'name': 'NA_SE_EN_EYEGOLE_DEMO_EYE' },
    { 'id': 14740, 'name': 'NA_SE_EN_SUISEN_THROW' },
    { 'id': 14741, 'name': 'NA_SE_EN_LIKE_DAMAGE' },
    { 'id': 14742, 'name': 'NA_SE_EN_LIKE_DEAD' },
    { 'id': 14743, 'name': 'NA_SE_EN_MGANON_SWORD' },
    { 'id': 14744, 'name': 'NA_SE_EN_PIRATE_ATTACK' },
    { 'id': 14745, 'name': 'NA_SE_EN_PIRATE_DAMAGE' },
    { 'id': 14746, 'name': 'NA_SE_EN_PIRATE_DEAD' },
    { 'id': 14747, 'name': 'NA_SE_EN_MB_MOTH_FLY' },
    { 'id': 14748, 'name': 'NA_SE_EN_MB_MOTH_DEAD' },
    { 'id': 14749, 'name': 'NA_SE_EN_MB_INSECT_WALK' },
    { 'id': 14750, 'name': 'NA_SE_EN_B_PAMET_ROLL' },
    { 'id': 14751, 'name': 'NA_SE_EN_FROG_VOICE1' },
    { 'id': 14752, 'name': 'NA_SE_EN_GERUDOFT_WALK' },
    { 'id': 14753, 'name': 'NA_SE_EN_FROG_VOICE2' },
    { 'id': 14754, 'name': 'NA_SE_EN_B_PAMET_VOICE' },
    { 'id': 14755, 'name': 'NA_SE_EN_B_PAMET_REVERSE' },
    { 'id': 14756, 'name': 'NA_SE_EN_FREEZAD_BREATH' },
    { 'id': 14757, 'name': 'NA_SE_EN_FREEZAD_DAMAGE' },
    { 'id': 14758, 'name': 'NA_SE_EN_FREEZAD_DEAD' },
    { 'id': 14759, 'name': 'NA_SE_EN_DEKUHIMA_VOICE_HURY' },
    { 'id': 14760, 'name': 'NA_SE_EN_KINGNUTS_VOICE' },
    { 'id': 14761, 'name': 'NA_SE_EN_FROG_RUNAWAY' },
    { 'id': 14762, 'name': 'NA_SE_EN_LAST3_DEAD_DEAD1_OLD' },
    { 'id': 14763, 'name': 'NA_SE_EN_LAST3_DEAD_DEAD2_OLD' },
    { 'id': 14764, 'name': 'NA_SE_EN_FROG_RUNAWAY2' },
    { 'id': 14765, 'name': 'NA_SE_EN_DAIGOLON_SLEEP1' },
    { 'id': 14766, 'name': 'NA_SE_EN_IRONNACK_HIT_GND' },
    { 'id': 14767, 'name': 'NA_SE_EN_LAST3_DEAD_WIND1_OLD' },
    { 'id': 14768, 'name': 'NA_SE_EN_TWINROBA_LAUGH' },
    { 'id': 14769, 'name': 'NA_SE_EN_TWINROBA_LAUGH2' },
    { 'id': 14770, 'name': 'NA_SE_EN_IRONNACK_PULLOUT' },
    { 'id': 14771, 'name': 'NA_SE_EN_TWINROBA_SHOOT_VOICE' },
    { 'id': 14772, 'name': 'NA_SE_EN_LAST3_DEAD_WIND2_OLD' },
    { 'id': 14773, 'name': 'NA_SE_EN_LAST3_DEAD_WIND3_OLD' },
    { 'id': 14774, 'name': 'NA_SE_EN_LAST3_DEAD_LIGHTS_OLD' },
    { 'id': 14775, 'name': 'NA_SE_EN_PIRATE_BREATH' },
    { 'id': 14776, 'name': 'NA_SE_EN_LAST3_DEAD_ROD' },
    { 'id': 14777, 'name': 'NA_SE_EN_LAST2_SHOUT' },
    { 'id': 14778, 'name': 'NA_SE_EN_LAST2_PUMP_UP_OLD' },
    { 'id': 14779, 'name': 'NA_SE_EN_LAST2_GROW_HEAD_OLD' },
    { 'id': 14780, 'name': 'NA_SE_EN_LAST2_HEARTBEAT_OLD' },
    { 'id': 14781, 'name': 'NA_SE_EN_ANSATSUSYA_MOVING' },
    { 'id': 14782, 'name': 'NA_SE_EN_ANSATSUSYA_DASH_2' },
    { 'id': 14783, 'name': 'NA_SE_EN_LAST3_DEAD_FLOAT' },
    { 'id': 14784, 'name': 'NA_SE_EN_ANSATSUSYA_CRYING' },
    { 'id': 14785, 'name': 'NA_SE_EN_ANSATSUSYA_SKIP' },
    { 'id': 14786, 'name': 'NA_SE_EN_STALTURA_APPEAR' },
    { 'id': 14787, 'name': 'NA_SE_EN_ANSATSUSYA_JUMP' },
    { 'id': 14788, 'name': 'NA_SE_EN_ANSATSUSYA_FALL' },
    { 'id': 14789, 'name': 'NA_SE_EN_ANSATSUSYA_DAMAGE' },
    { 'id': 14790, 'name': 'NA_SE_EN_ANSATSUSYA_DEAD' },
    { 'id': 14791, 'name': 'NA_SE_EN_ANSATSUSYA_SWORD' },
    { 'id': 14792, 'name': 'NA_SE_EN_BAKUO_DEAD' },
    { 'id': 14793, 'name': 'NA_SE_EN_BAKUO_APPEAR' },
    { 'id': 14794, 'name': 'NA_SE_EN_LAST3_ROD_WIND_OLD' },
    { 'id': 14795, 'name': 'NA_SE_EN_LAST3_ROD_FLOOR_OLD' },
    { 'id': 14796, 'name': 'NA_SE_EN_LAST3_ROD_DANCE_OLD' },
    { 'id': 14797, 'name': 'NA_SE_EN_LAST3_ROD_HOP_OLD' },
    { 'id': 14798, 'name': 'NA_SE_EN_LAST3_ROD_HOP2_OLD' },
    { 'id': 14799, 'name': 'NA_SE_EN_GANON_RESTORE' },
    { 'id': 14800, 'name': 'NA_SE_EN_GOLON_CIRCLE' },
    { 'id': 14801, 'name': 'NA_SE_EN_GOLON_CIRCLE_OFF' },
    { 'id': 14802, 'name': 'NA_SE_EN_LAST1_BLOW_OLD' },
    { 'id': 14803, 'name': 'NA_SE_EN_LAST1_BEAM_OLD' },
    { 'id': 14804, 'name': 'NA_SE_EN_LAST1_ATTACK_OLD' },
    { 'id': 14805, 'name': 'NA_SE_EN_LAST1_DAMAGE1_OLD' },
    { 'id': 14806, 'name': 'NA_SE_EN_LAST1_DAMAGE2_OLD' },
    { 'id': 14807, 'name': 'NA_SE_EN_LAST1_FALL_OLD' },
    { 'id': 14808, 'name': 'NA_SE_EN_MGANON_STAND' },
    { 'id': 14809, 'name': 'NA_SE_EN_LAST2_FIRE_OLD' },
    { 'id': 14810, 'name': 'NA_SE_EN_STALGOLD_ROLL' },
    { 'id': 14811, 'name': 'NA_SE_EN_LAST2_WALK_OLD' },
    { 'id': 14812, 'name': 'NA_SE_EN_LAST2_WAIT_OLD' },
    { 'id': 14813, 'name': 'NA_SE_EN_LAST2_JUMP_OLD' },
    { 'id': 14814, 'name': 'NA_SE_EN_LAST2_BIRD_OLD' },
    { 'id': 14815, 'name': 'NA_SE_EN_LAST2_BIRD2_OLD' },
    { 'id': 14816, 'name': 'NA_SE_EN_STALTU_WAVE' },
    { 'id': 14817, 'name': 'NA_SE_EN_STALTU_DOWN_SET' },
    { 'id': 14818, 'name': 'NA_SE_EN_DEKU_WAKEUP' },
    { 'id': 14819, 'name': 'NA_SE_EN_LAST2_WALK2_OLD' },
    { 'id': 14820, 'name': 'NA_SE_EN_LAST1_FLOAT_OLD' },
    { 'id': 14821, 'name': 'NA_SE_EN_LAST1_ATTACK_2ND_OLD' },
    { 'id': 14822, 'name': 'NA_SE_EN_LAST1_ROLLING_OLD' },
    { 'id': 14823, 'name': 'NA_SE_EN_LAST3_GET_LINK_OLD' },
    { 'id': 14824, 'name': 'NA_SE_EN_PO_BIG_CRY' },
    { 'id': 14825, 'name': 'NA_SE_EN_STALTURA_BOUND' },
    { 'id': 14826, 'name': 'NA_SE_EN_STALGOLD_UP_CRY' },
    { 'id': 14827, 'name': 'NA_SE_EN_GOLON_CRY' },
    { 'id': 14828, 'name': 'NA_SE_EN_LAST3_ROD_SOFT' },
    { 'id': 14829, 'name': 'NA_SE_EN_LAST3_ROD_MID_OLD' },
    { 'id': 14830, 'name': 'NA_SE_EN_RIVA_BIG_APPEAR' },
    { 'id': 14831, 'name': 'NA_SE_EN_LAST3_ROD_HARD' },
    { 'id': 14832, 'name': 'NA_SE_EN_MUSI_WALK' },
    { 'id': 14833, 'name': 'NA_SE_EN_LAST3_COIL_ATTACK_OLD' },
    { 'id': 14834, 'name': 'NA_SE_EN_STALWALL_LAUGH' },
    { 'id': 14835, 'name': 'NA_SE_EN_PIRANHA_EXIST' },
    { 'id': 14836, 'name': 'NA_SE_EN_PIRANHA_ATTACK' },
    { 'id': 14837, 'name': 'NA_SE_EN_PIRANHA_DEAD' },
    { 'id': 14838, 'name': 'NA_SE_EN_KINGNUTS_DAMAGE' },
    { 'id': 14839, 'name': 'NA_SE_EN_COMMON_DEADLIGHT' },
    { 'id': 14840, 'name': 'NA_SE_EN_GOLONKID_WALK' },
    { 'id': 14841, 'name': 'NA_SE_EN_YMAJIN_MINI_DAMAGE' },
    { 'id': 14842, 'name': 'NA_SE_EN_YMAJIN_DAMAGE' },
    { 'id': 14843, 'name': 'NA_SE_EN_KOTAKE_SURPRISED' },
    { 'id': 14844, 'name': 'NA_SE_EN_HANDW_GET' },
    { 'id': 14845, 'name': 'NA_SE_EN_HANDW_RELEASE' },
    { 'id': 14846, 'name': 'NA_SE_EN_SLIME_SURFACE' },
    { 'id': 14847, 'name': 'NA_SE_EN_KOTAKE_SLEEP' },
    { 'id': 14848, 'name': 'NA_SE_EN_KOTAKE_SURPRISED2' },
    { 'id': 14849, 'name': 'NA_SE_EN_NEMURI_SLEEP' },
    { 'id': 14850, 'name': 'NA_SE_EN_LAST1_DEAD_OLD' },
    { 'id': 14851, 'name': 'NA_SE_EN_GOLON_SIRLOIN_ROLL' },
    { 'id': 14852, 'name': 'NA_SE_EN_GOLON_VOICE_EATFULL' },
    { 'id': 14853, 'name': 'NA_SE_EN_GOLON_SIRLOIN_EAT' },
    { 'id': 14854, 'name': 'NA_SE_EN_EYEGOLE_WALK' },
    { 'id': 14855, 'name': 'NA_SE_EN_EYEGOLE_STAND' },
    { 'id': 14856, 'name': 'NA_SE_EN_EYEGOLE_SIT' },
    { 'id': 14857, 'name': 'NA_SE_EN_INVADER_DEAD' },
    { 'id': 14858, 'name': 'NA_SE_EN_FOLLOWERS_BEAM_PRE' },
    { 'id': 14859, 'name': 'NA_SE_EN_FOLLOWERS_BEAM' },
    { 'id': 14860, 'name': 'NA_SE_EN_FOLLOWERS_DAMAGE' },
    { 'id': 14861, 'name': 'NA_SE_EN_FOLLOWERS_DEAD' },
    { 'id': 14862, 'name': 'NA_SE_EN_INBOSS_DEAD_PRE2_OLD' },
    { 'id': 14863, 'name': 'NA_SE_EN_IKURA_JUMP1' },
    { 'id': 14864, 'name': 'NA_SE_EN_IKURA_JUMP2' },
    { 'id': 14865, 'name': 'NA_SE_EN_IKURA_DAMAGE' },
    { 'id': 14866, 'name': 'NA_SE_EN_IKURA_DEAD' },
    { 'id': 14867, 'name': 'NA_SE_EN_ME_DAMAGE' },
    { 'id': 14868, 'name': 'NA_SE_EN_ME_DEAD' },
    { 'id': 14869, 'name': 'NA_SE_EN_ME_EXIST' },
    { 'id': 14870, 'name': 'NA_SE_EN_ME_ATTACK' },
    { 'id': 14871, 'name': 'NA_SE_EN_GOLONKID_SOB_TALK' },
    { 'id': 14872, 'name': 'NA_SE_EN_GOLONKID_YAWN' },
    { 'id': 14873, 'name': 'NA_SE_EN_GOLONKID_SNORE' },
    { 'id': 14874, 'name': 'NA_SE_EN_GOLON_SNORE1' },
    { 'id': 14875, 'name': 'NA_SE_EN_GOLON_SNORE2' },
    { 'id': 14876, 'name': 'NA_SE_EN_BUBLEFALL_APPEAR' },
    { 'id': 14877, 'name': 'NA_SE_EN_INBOSS_DEAD_OLD' },
    { 'id': 14878, 'name': 'NA_SE_EN_LAST1_BEAM2_OLD' },
    { 'id': 14879, 'name': 'NA_SE_EN_COMMON_EXTINCT_LEV' },
    { 'id': 14880, 'name': 'NA_SE_EN_BOSU_HEAD_MID' },
    { 'id': 14881, 'name': 'NA_SE_EN_BOSU_HEAD_SHORT' },
    { 'id': 14882, 'name': 'NA_SE_EN_DEBU_HEAD_MID' },
    { 'id': 14883, 'name': 'NA_SE_EN_DEBU_HEAD_SHORT' },
    { 'id': 14884, 'name': 'NA_SE_EN_YASE_HEAD_MID' },
    { 'id': 14885, 'name': 'NA_SE_EN_YASE_HEAD_SHORT' },
    { 'id': 14886, 'name': 'NA_SE_EN_BOSU_WALK' },
    { 'id': 14887, 'name': 'NA_SE_EN_DEBU_WALK' },
    { 'id': 14888, 'name': 'NA_SE_EN_YASE_WALK' },
    { 'id': 14889, 'name': 'NA_SE_EN_BOSU_SIT' },
    { 'id': 14890, 'name': 'NA_SE_EN_BOSU_STAND' },
    { 'id': 14891, 'name': 'NA_SE_EN_BOSU_HAND' },
    { 'id': 14892, 'name': 'NA_SE_EN_LAST3_KOMA_OLD' },
    { 'id': 14893, 'name': 'NA_SE_EN_KONB_PREATTACK_OLD' },
    { 'id': 14894, 'name': 'NA_SE_EN_BOSU_SHOCK' },
    { 'id': 14895, 'name': 'NA_SE_EN_BOSU_SHIT' },
    { 'id': 14896, 'name': 'NA_SE_EN_BOSU_ATTACK' },
    { 'id': 14897, 'name': 'NA_SE_EN_BOSU_CYNICAL' },
    { 'id': 14898, 'name': 'NA_SE_EN_BOSU_LAUGH' },
    { 'id': 14899, 'name': 'NA_SE_EN_BOSU_LAUGH_DEMO' },
    { 'id': 14900, 'name': 'NA_SE_EN_DEBU_ATTACK' },
    { 'id': 14901, 'name': 'NA_SE_EN_DEBU_LAUGH' },
    { 'id': 14902, 'name': 'NA_SE_EN_DEBU_PAUSE' },
    { 'id': 14903, 'name': 'NA_SE_EN_YASE_ATTACK' },
    { 'id': 14904, 'name': 'NA_SE_EN_YASE_LAUGH' },
    { 'id': 14905, 'name': 'NA_SE_EN_YASE_PAUSE' },
    { 'id': 14906, 'name': 'NA_SE_EN_BOSU_DAMAGE' },
    { 'id': 14907, 'name': 'NA_SE_EN_DEBU_DAMAGE' },
    { 'id': 14908, 'name': 'NA_SE_EN_YASE_DAMAGE' },
    { 'id': 14909, 'name': 'NA_SE_EN_BOSU_DEAD' },
    { 'id': 14910, 'name': 'NA_SE_EN_DEBU_DEAD' },
    { 'id': 14911, 'name': 'NA_SE_EN_YASE_DEAD' },
    { 'id': 14912, 'name': 'NA_SE_EN_DEBU_PAUSE_K' },
    { 'id': 14913, 'name': 'NA_SE_EN_DEBU_LAUGH_SHORT_K' },
    { 'id': 14914, 'name': 'NA_SE_EN_DEBU_LAUGH_K' },
    { 'id': 14915, 'name': 'NA_SE_EN_YASE_PAUSE_K' },
    { 'id': 14916, 'name': 'NA_SE_EN_YASE_LAUGH_K' },
    { 'id': 14917, 'name': 'NA_SE_EN_BOSU_LAUGH_DEMO_K' },
    { 'id': 14918, 'name': 'NA_SE_EN_DEBU_LAUGH_SHORT' },
    { 'id': 14919, 'name': 'NA_SE_EN_BOSU_LAUGH_K' },
    { 'id': 14920, 'name': 'NA_SE_EN_DEBU_ATTACK_W' },
    { 'id': 14921, 'name': 'NA_SE_EN_YASE_ATTACK_W' },
    { 'id': 14922, 'name': 'NA_SE_EN_BOSU_ATTACK_W' },
    { 'id': 14923, 'name': 'NA_SE_EN_STAL_FREEZE_LIGHTS' },
    { 'id': 14924, 'name': 'NA_SE_EN_BOSU_ATTACK_K' },
    { 'id': 14925, 'name': 'NA_SE_EN_BOSU_SWORD' },
    { 'id': 14926, 'name': 'NA_SE_EN_KONB_JUMP_LEV_OLD' },
    { 'id': 14927, 'name': 'NA_SE_EN_MIBOSS_FREEZE_OLD' },
    { 'id': 14928, 'name': 'NA_SE_EN_YMAJIN_THROW' },
    { 'id': 14929, 'name': 'NA_SE_EN_BOSU_HEAD_BITE' },
    { 'id': 14930, 'name': 'NA_SE_EN_BOSU_HEAD_FLOAT' },
    { 'id': 14931, 'name': 'NA_SE_EN_LAST3_VOICE_KICK_OLD' },
    { 'id': 14932, 'name': 'NA_SE_EN_LAST3_VOICE_KOMA_OLD' },
    { 'id': 14933, 'name': 'NA_SE_EN_LAST3_VOICE_ROD_OLD' },
    { 'id': 14934, 'name': 'NA_SE_EN_LAST3_VOICE_THROW_OLD' },
    { 'id': 14935, 'name': 'NA_SE_EN_LAST3_VOICE_LAUGH_OLD' },
    { 'id': 14936, 'name': 'NA_SE_EN_LAST3_VOICE_DAMAGE_OLD' },
    { 'id': 14937, 'name': 'NA_SE_EN_LAST3_VOICE_DAMAGE2_OLD' },
    { 'id': 14938, 'name': 'NA_SE_EN_LAST3_VOICE_DEAD_OLD' },
    { 'id': 14939, 'name': 'NA_SE_EN_BOSU_DEAD_VOICE' },
    { 'id': 14940, 'name': 'NA_SE_EN_DEBU_DEAD_VOICE' },
    { 'id': 14941, 'name': 'NA_SE_EN_YASE_DEAD_VOICE' },
    { 'id': 14942, 'name': 'NA_SE_EN_LAST2_BALLET_OLD' },
    { 'id': 14943, 'name': 'NA_SE_EN_LAST2_MOONWALK_OLD' },
    { 'id': 14944, 'name': 'NA_SE_EN_SHARP_FLOAT' },
    { 'id': 14945, 'name': 'NA_SE_EN_SHARP_REACTION' },
    { 'id': 14946, 'name': 'NA_SE_EN_REDEAD_WEAKENED1' },
    { 'id': 14947, 'name': 'NA_SE_EN_REDEAD_WEAKENED_L1' },
    { 'id': 14948, 'name': 'NA_SE_EN_REDEAD_WEAKENED2' },
    { 'id': 14949, 'name': 'NA_SE_EN_REDEAD_WEAKENED_L2' },
    { 'id': 14950, 'name': 'NA_SE_EN_PIRATE_ONGND' },
    { 'id': 14951, 'name': 'NA_SE_EN_FOLLOWERS_STAY' },
    { 'id': 14952, 'name': 'NA_SE_EN_LAST2_VOICE_BALLET' },
    { 'id': 14953, 'name': 'NA_SE_EN_LAST2_VOICE_UAUOO1_OLD' },
    { 'id': 14954, 'name': 'NA_SE_EN_LAST2_VOICE_UAUOO2_OLD' },
    { 'id': 14955, 'name': 'NA_SE_EN_LAST2_VOICE_SURPRISED_OLD' },
    { 'id': 14956, 'name': 'NA_SE_EN_LAST2_DAMAGE_OLD' },
    { 'id': 14957, 'name': 'NA_SE_EN_LAST2_DAMAGE2_OLD' },
    { 'id': 14958, 'name': 'NA_SE_EN_LAST2_DEAD_OLD' },
    { 'id': 14959, 'name': 'NA_SE_EN_LAST2_UAUOO_OLD' },
    { 'id': 14960, 'name': 'NA_SE_EN_LAST2_GYM_B_OLD' },
    { 'id': 14961, 'name': 'NA_SE_EN_PIRATE_COOL_LAUGH' },
    { 'id': 14962, 'name': 'NA_SE_EN_PIRATE_CYNICAL' },
    { 'id': 14963, 'name': 'NA_SE_EN_PIRATE_DAMM_BREATH' },
    { 'id': 14964, 'name': 'NA_SE_EN_PIRATE_SHOUT' },
    { 'id': 14965, 'name': 'NA_SE_EN_STAL01_LAUGH' },
    { 'id': 14966, 'name': 'NA_SE_EN_STAL02_LAUGH_SHORT' },
    { 'id': 14967, 'name': 'NA_SE_EN_STAL03_LAUGH_BIG' },
    { 'id': 14968, 'name': 'NA_SE_EN_STAL04_ANGER' },
    { 'id': 14969, 'name': 'NA_SE_EN_STAL05_CYNICAL' },
    { 'id': 14970, 'name': 'NA_SE_EN_STAL06_SURPRISED' },
    { 'id': 14971, 'name': 'NA_SE_EN_STAL07_ANTONISHED' },
    { 'id': 14972, 'name': 'NA_SE_EN_STAL08_CRY_BIG' },
    { 'id': 14973, 'name': 'NA_SE_EN_STAL09_SCREAM' },
    { 'id': 14974, 'name': 'NA_SE_EN_STAL10_LAUGH_SHY' },
    { 'id': 14975, 'name': 'NA_SE_EN_STAL11_LAUGH_SHY2' },
    { 'id': 14976, 'name': 'NA_SE_EN_STAL12_LAUGH_KIDLY' },
    { 'id': 14977, 'name': 'NA_SE_EN_STAL20_CALL_MOON' },
    { 'id': 14978, 'name': 'NA_SE_EN_STAL20_CALL_MOON2' },
    { 'id': 14979, 'name': 'NA_SE_EN_STAL21_PSYCHO_VOICE' },
    { 'id': 14980, 'name': 'NA_SE_EN_STALKIDS_DOWN_K' },
    { 'id': 14981, 'name': 'NA_SE_EN_AKINDO_FLY' },
    { 'id': 14982, 'name': 'NA_SE_EN_NPC_APPEAR' },
    { 'id': 14983, 'name': 'NA_SE_EN_NPC_FADEAWAY' },
    { 'id': 14984, 'name': 'NA_SE_EN_DEBU_PAUSEx2' },
    { 'id': 14985, 'name': 'NA_SE_EN_YASE_PAUSEx2' },
    { 'id': 14986, 'name': 'NA_SE_EN_DEBU_HEAD_UP' },
    { 'id': 14987, 'name': 'NA_SE_EN_YASE_HEAD_UP' },
    { 'id': 14988, 'name': 'NA_SE_EN_STAL22_LAUGH_KID_L' },
    { 'id': 14989, 'name': 'NA_SE_EN_EVIL_POWER' },
    { 'id': 14990, 'name': 'NA_SE_NE_STAL23_COLD' },
    { 'id': 14991, 'name': 'NA_SE_EN_STALKIDS_GASAGOSO' },
    { 'id': 14992, 'name': 'NA_SE_EN_BOSU_TALK' },
    { 'id': 14993, 'name': 'NA_SE_EN_FAMOS_REVERSE1' },
    { 'id': 14994, 'name': 'NA_SE_EN_FAMOS_REVERSE2' },
    { 'id': 14995, 'name': 'NA_SE_EN_FAMOS_FLOAT' },
    { 'id': 14996, 'name': 'NA_SE_EN_FAMOS_FLOAT_REVERSE' },
    { 'id': 14997, 'name': 'NA_SE_EN_KOTAKE_ROLL' },
    { 'id': 14998, 'name': 'NA_SE_EN_KOTAKE_FLY' },
    { 'id': 14999, 'name': 'NA_SE_EN_THIEFBIRD_VOICE' },
    { 'id': 15000, 'name': 'NA_SE_EN_THIEFBIRD_DAMAGE' },
    { 'id': 15001, 'name': 'NA_SE_EN_THIEFBIRD_DEAD' },
    { 'id': 15002, 'name': 'NA_SE_EN_STALKIDS_BODY' },
    { 'id': 15003, 'name': 'NA_SE_EN_STALKIDS_BODY_LEV' },
    { 'id': 15004, 'name': 'NA_SE_EN_BOSU_STAND_RAPID' },
    { 'id': 15005, 'name': 'NA_SE_EN_STAL24_SCREAM2' },
    { 'id': 15006, 'name': 'NA_SE_EN_STALKIDS_EARTHQUAKE' },
    { 'id': 15007, 'name': 'NA_SE_EN_MASK_FLOAT' },
    { 'id': 15008, 'name': 'NA_SE_EN_STALKIDS_PULLED' },
    { 'id': 15009, 'name': 'NA_SE_EN_KITA_SALUTE' },
    { 'id': 15010, 'name': 'NA_SE_EN_KTIA_WALK' },
    { 'id': 15011, 'name': 'NA_SE_EN_KTIA_PAUSE_K' },
    { 'id': 15012, 'name': 'NA_SE_EN_KITA_LAUGH_K' },
    { 'id': 15013, 'name': 'NA_SE_EN_KITA_DAMAGE' },
    { 'id': 15014, 'name': 'NA_SE_EN_KITA_DEAD' },
    { 'id': 15015, 'name': 'NA_SE_EN_STALBABY_LAUGH' },
    { 'id': 15016, 'name': 'NA_SE_EN_STALBABY_SURPRISED' },
    { 'id': 15017, 'name': 'NA_SE_EN_KITA_BREAK' },
    { 'id': 15018, 'name': 'NA_SE_EN_KITA_ATTACK_W' },
    { 'id': 15019, 'name': 'NA_SE_EN_KONB_WAIT_OLD' },
    { 'id': 15020, 'name': 'NA_SE_EN_DEATH_SCYTHE' },
    { 'id': 15021, 'name': 'NA_SE_EN_DEATH_ROLL' },
    { 'id': 15022, 'name': 'NA_SE_EN_DEATH_SCYTHE_LEV' },
    { 'id': 15023, 'name': 'NA_SE_EN_DEATH_SCYTHE_ONGND' },
    { 'id': 15024, 'name': 'NA_SE_EN_DEATH_VOICE' },
    { 'id': 15025, 'name': 'NA_SE_EN_DEATH_DAMAGE' },
    { 'id': 15026, 'name': 'NA_SE_EN_DEATH_DEAD' },
    { 'id': 15027, 'name': 'NA_SE_EN_DEATH_ATTACK' },
    { 'id': 15028, 'name': 'NA_SE_EN_DEATH_APPEAR' },
    { 'id': 15029, 'name': 'NA_SE_EN_DEATH_HEARTBREAK' },
    { 'id': 15030, 'name': 'NA_SE_EN_KONB_MINI_DEAD' },
    { 'id': 15031, 'name': 'NA_SE_EN_HALF_REDEAD_LOOP' },
    { 'id': 15032, 'name': 'NA_SE_EN_HALF_REDEAD_SURPRISE' },
    { 'id': 15033, 'name': 'NA_SE_EN_HALF_REDEAD_SCREAME' },
    { 'id': 15034, 'name': 'NA_SE_EN_HALF_REDEAD_TRANS' },
    { 'id': 15035, 'name': 'NA_SE_EN_GOLON_VOICE_GENERAL' },
    { 'id': 15036, 'name': 'NA_SE_EN_IWAIGORON_EVERYBODY' },
    { 'id': 15037, 'name': 'NA_SE_EN_IWAIGORON_SOLO' },
    { 'id': 15038, 'name': 'NA_SE_EN_ROMANI_WALK' },
    { 'id': 15039, 'name': 'NA_SE_EN_MOON_SCREAM1' },
    { 'id': 15040, 'name': 'NA_SE_EN_MOON_SCREAM2' },
    { 'id': 15041, 'name': 'NA_SE_EN_MOON_SCREAM3' },
    { 'id': 15042, 'name': 'NA_SE_EN_MOON_SCREAM4' },
    { 'id': 15043, 'name': 'NA_SE_EN_STALKIDS_HEADACHE' },
    { 'id': 15044, 'name': 'NA_SE_EN_BIGNUTS_WALK' },
    { 'id': 15045, 'name': 'NA_SE_EN_KITA_PAUSE' },
    { 'id': 15046, 'name': 'NA_SE_EN_ANSATSUSYA_LAUGH' },
    { 'id': 15047, 'name': 'NA_SE_EN__copy514' },
    { 'id': 15048, 'name': 'NA_SE_EN__copy515' },
    { 'id': 15049, 'name': 'NA_SE_EN__copy516' },
    { 'id': 15050, 'name': 'NA_SE_EN__copy517' },
    { 'id': 15051, 'name': 'NA_SE_EN__copy518' },
    { 'id': 15052, 'name': 'NA_SE_EN__copy519' },
    { 'id': 15053, 'name': 'NA_SE_EN_DALMANI_A' },
    { 'id': 15054, 'name': 'NA_SE_EN_DALMANI_B' },
    { 'id': 15055, 'name': 'NA_SE_EN_DALMANI_C' },
    { 'id': 15056, 'name': 'NA_SE_EN_DALMANI_D' },
    { 'id': 15057, 'name': 'NA_SE_EN__2d1' },
    { 'id': 15058, 'name': 'NA_SE_EN__2d2' },
    { 'id': 15059, 'name': 'NA_SE_EN_EVIL_POWER_PREDEMO' },
    { 'id': 15060, 'name': 'NA_SE_EN_KOUME_DAMAGE' },
    { 'id': 15061, 'name': 'NA_SE_EN_KOUME_DAMAGE2' },
    { 'id': 15062, 'name': 'NA_SE_EN_KONB_MINI_APPEAR' },
    { 'id': 15063, 'name': 'NA_SE_EN_IRONNACK_DAMAGE' },
    { 'id': 15064, 'name': 'NA_SE_EN_IRONNACK_DEAD' },
    { 'id': 15065, 'name': 'NA_SE_EN_ANSATSUSYA_ONGND' },
    { 'id': 15066, 'name': 'NA_SE_EN_ANSATSUSYA_ROCK' },
    { 'id': 15067, 'name': 'NA_SE_EN_REDEAD_REVERSE' },
    { 'id': 15068, 'name': 'NA_SE_EN_STALKIDS_NOSE' },
    { 'id': 15069, 'name': 'NA_SE_EN_KITA_SNORE' },
    { 'id': 15070, 'name': 'NA_SE_EN_IRONNACK_DASH' },
    { 'id': 15071, 'name': 'NA_SE_EN_TUBOOCK_FLY' },
  ],
  'sharedSounds': [
    { 'id': 2101, 'name': 'NA_SE_PL_CHANGE_ARMS', 'form': true },
    { 'id': 2107, 'name': 'NA_SE_PL_BODY_BOUND', 'form': true },
    { 'id': 2110, 'name': 'NA_SE_PL_BODY_HIT', 'form': true },
    { 'id': 2279, 'name': 'NA_SE_PL_BALL_TO_GORON', 'form': true },
    { 'id': 2432, 'name': 'NA_SE_PL_GORON_CHG_ROLL', 'form': true },
    { 'id': 2433, 'name': 'NA_SE_PL_DUMMY_385', 'form': true },
    { 'id': 2434, 'name': 'NA_SE_PL_DUMMY_386', 'form': true },
    { 'id': 2435, 'name': 'NA_SE_PL_DUMMY_387', 'form': true },
    { 'id': 2436, 'name': 'NA_SE_PL_DUMMY_388', 'form': true },
    { 'id': 2437, 'name': 'NA_SE_PL_DUMMY_389', 'form': true },
    { 'id': 2438, 'name': 'NA_SE_PL_DUMMY_390', 'form': true },
    { 'id': 2439, 'name': 'NA_SE_PL_DUMMY_391', 'form': true },
    { 'id': 2440, 'name': 'NA_SE_PL_DUMMY_392', 'form': true },
    { 'id': 2441, 'name': 'NA_SE_PL_DUMMY_393', 'form': true },
    { 'id': 2442, 'name': 'NA_SE_PL_DUMMY_394', 'form': true },
    { 'id': 2443, 'name': 'NA_SE_PL_DUMMY_395', 'form': true },
    { 'id': 2444, 'name': 'NA_SE_PL_DUMMY_396', 'form': true },
    { 'id': 2445, 'name': 'NA_SE_PL_DUMMY_397', 'form': true },
    { 'id': 2446, 'name': 'NA_SE_PL_DUMMY_398', 'form': true },
    { 'id': 2447, 'name': 'NA_SE_PL_GORON_CHG_ROLL_ICE', 'form': true },
    { 'id': 2449, 'name': 'NA_SE_PL_DUMMY_401', 'form': true },
    { 'id': 2450, 'name': 'NA_SE_PL_DUMMY_402', 'form': true },
    { 'id': 2451, 'name': 'NA_SE_PL_DUMMY_403', 'form': true },
    { 'id': 2452, 'name': 'NA_SE_PL_DUMMY_404', 'form': true },
    { 'id': 2453, 'name': 'NA_SE_PL_DUMMY_405', 'form': true },
    { 'id': 2454, 'name': 'NA_SE_PL_DUMMY_406', 'form': true },
    { 'id': 2455, 'name': 'NA_SE_PL_DUMMY_407', 'form': true },
    { 'id': 2456, 'name': 'NA_SE_PL_DUMMY_408', 'form': true },
    { 'id': 2457, 'name': 'NA_SE_PL_DUMMY_409', 'form': true },
    { 'id': 2458, 'name': 'NA_SE_PL_DUMMY_410', 'form': true },
    { 'id': 2459, 'name': 'NA_SE_PL_DUMMY_411', 'form': true },
    { 'id': 2460, 'name': 'NA_SE_PL_DUMMY_412', 'form': true },
    { 'id': 2461, 'name': 'NA_SE_PL_DUMMY_413', 'form': true },
    { 'id': 2462, 'name': 'NA_SE_PL_DUMMY_414', 'form': true },
    { 'id': 2463, 'name': 'NA_SE_PL_GORON_ROLL_ICE', 'form': true },
    { 'id': 6238, 'name': 'NA_SE_IT_GORON_ROLLING_REFLECTION', 'form': true },
    { 'id': 10514, 'name': 'NA_SE_EV_LIGHTNING_HARD', 'form': true },
    { 'id': 2274, 'name': 'NA_SE_PL_DEKUNUTS_IN_GRD', 'form': true },
    { 'id': 2464, 'name': 'NA_SE_PL_DEKUNUTS_BUD', 'form': true },
    { 'id': 2470, 'name': 'NA_SE_PL_DEKUNUTS_STRUGGLE', 'form': true },
    { 'id': 6226, 'name': 'NA_SE_IT_DEKUNUTS_FLOWER_CLOSE', 'form': true },
    { 'id': 2176, 'name': 'NA_SE_DUMMY_128', 'form': true },
    { 'id': 2177, 'name': 'NA_SE_DUMMY_129', 'form': true },
    { 'id': 2178, 'name': 'NA_SE_DUMMY_130', 'form': true },
    { 'id': 2179, 'name': 'NA_SE_PL_PULL_UP_RUTO', 'form': true },
    { 'id': 2180, 'name': 'NA_SE_DUMMY_132', 'form': true },
    { 'id': 2181, 'name': 'NA_SE_DUMMY_133', 'form': true },
    { 'id': 2182, 'name': 'NA_SE_DUMMY_134', 'form': true },
    { 'id': 2183, 'name': 'NA_SE_DUMMY_135', 'form': true },
    { 'id': 2184, 'name': 'NA_SE_DUMMY_136', 'form': true },
    { 'id': 2185, 'name': 'NA_SE_DUMMY_137', 'form': true },
    { 'id': 2186, 'name': 'NA_SE_DUMMY_138', 'form': true },
    { 'id': 2187, 'name': 'NA_SE_DUMMY_139', 'form': true },
    { 'id': 2188, 'name': 'NA_SE_DUMMY_140', 'form': true },
    { 'id': 2189, 'name': 'NA_SE_DUMMY_141', 'form': true },
    { 'id': 2190, 'name': 'NA_SE_DUMMY_142', 'form': true },
    { 'id': 2191, 'name': 'NA_SE_DUMMY_143', 'form': true },
    { 'id': 2192, 'name': 'NA_SE_DUMMY_144', 'form': true },
    { 'id': 2193, 'name': 'NA_SE_DUMMY_145', 'form': true },
    { 'id': 2194, 'name': 'NA_SE_DUMMY_146', 'form': true },
    { 'id': 2195, 'name': 'NA_SE_DUMMY_147', 'form': true },
    { 'id': 2196, 'name': 'NA_SE_DUMMY_148', 'form': true },
    { 'id': 2197, 'name': 'NA_SE_DUMMY_149', 'form': true },
    { 'id': 2198, 'name': 'NA_SE_DUMMY_150', 'form': true },
    { 'id': 2199, 'name': 'NA_SE_DUMMY_151', 'form': true },
    { 'id': 2200, 'name': 'NA_SE_DUMMY_152', 'form': true },
    { 'id': 2201, 'name': 'NA_SE_DUMMY_153', 'form': true },
    { 'id': 2202, 'name': 'NA_SE_DUMMY_154', 'form': true },
    { 'id': 2203, 'name': 'NA_SE_DUMMY_155', 'form': true },
    { 'id': 2204, 'name': 'NA_SE_DUMMY_156', 'form': true },
    { 'id': 2205, 'name': 'NA_SE_DUMMY_157', 'form': true },
    { 'id': 2206, 'name': 'NA_SE_DUMMY_158', 'form': true },
    { 'id': 2207, 'name': 'NA_SE_DUMMY_159', 'form': true },
    { 'id': 2208, 'name': 'NA_SE_DUMMY_160', 'form': true },
    { 'id': 2209, 'name': 'NA_SE_DUMMY_161', 'form': true },
    { 'id': 2210, 'name': 'NA_SE_DUMMY_162', 'form': true },
    { 'id': 2211, 'name': 'NA_SE_DUMMY_163', 'form': true },
    { 'id': 2212, 'name': 'NA_SE_DUMMY_164', 'form': true },
    { 'id': 2213, 'name': 'NA_SE_DUMMY_165', 'form': true },
    { 'id': 2214, 'name': 'NA_SE_DUMMY_166', 'form': true },
    { 'id': 2215, 'name': 'NA_SE_DUMMY_167', 'form': true },
    { 'id': 2216, 'name': 'NA_SE_DUMMY_168', 'form': true },
    { 'id': 2217, 'name': 'NA_SE_DUMMY_169', 'form': true },
    { 'id': 2218, 'name': 'NA_SE_DUMMY_170', 'form': true },
    { 'id': 2219, 'name': 'NA_SE_DUMMY_171', 'form': true },
    { 'id': 2220, 'name': 'NA_SE_DUMMY_172', 'form': true },
    { 'id': 2221, 'name': 'NA_SE_DUMMY_173', 'form': true },
    { 'id': 2222, 'name': 'NA_SE_DUMMY_174', 'form': true },
    { 'id': 2223, 'name': 'NA_SE_DUMMY_175', 'form': true },
    { 'id': 2288, 'name': 'NA_SE_PL_DUMMY_240', 'form': true },
    { 'id': 2289, 'name': 'NA_SE_PL_DUMMY_241', 'form': true },
    { 'id': 2290, 'name': 'NA_SE_PL_DUMMY_242', 'form': true },
    { 'id': 2291, 'name': 'NA_SE_PL_DUMMY_243', 'form': true },
    { 'id': 2292, 'name': 'NA_SE_PL_DUMMY_244', 'form': true },
    { 'id': 2293, 'name': 'NA_SE_PL_DUMMY_245', 'form': true },
    { 'id': 2294, 'name': 'NA_SE_PL_DUMMY_246', 'form': true },
    { 'id': 2295, 'name': 'NA_SE_PL_DUMMY_247', 'form': true },
    { 'id': 2296, 'name': 'NA_SE_PL_DUMMY_248', 'form': true },
    { 'id': 2297, 'name': 'NA_SE_PL_DUMMY_249', 'form': true },
    { 'id': 2298, 'name': 'NA_SE_PL_DUMMY_250', 'form': true },
    { 'id': 2299, 'name': 'NA_SE_PL_DUMMY_251', 'form': true },
    { 'id': 2300, 'name': 'NA_SE_PL_DUMMY_252', 'form': true },
    { 'id': 2301, 'name': 'NA_SE_PL_DUMMY_253', 'form': true },
    { 'id': 2302, 'name': 'NA_SE_PL_DUMMY_254', 'form': true },
    { 'id': 2303, 'name': 'NA_SE_PL_DUMMY_255', 'form': true },
    { 'id': 2304, 'name': 'NA_SE_PL_DUMMY_256', 'form': true },
    { 'id': 2305, 'name': 'NA_SE_PL_DUMMY_257', 'form': true },
    { 'id': 2306, 'name': 'NA_SE_PL_DUMMY_258', 'form': true },
    { 'id': 2307, 'name': 'NA_SE_PL_DUMMY_259', 'form': true },
    { 'id': 2308, 'name': 'NA_SE_PL_DUMMY_260', 'form': true },
    { 'id': 2309, 'name': 'NA_SE_PL_DUMMY_261', 'form': true },
    { 'id': 2310, 'name': 'NA_SE_PL_DUMMY_262', 'form': true },
    { 'id': 2311, 'name': 'NA_SE_PL_DUMMY_263', 'form': true },
    { 'id': 2312, 'name': 'NA_SE_PL_DUMMY_264', 'form': true },
    { 'id': 2313, 'name': 'NA_SE_PL_DUMMY_265', 'form': true },
    { 'id': 2314, 'name': 'NA_SE_PL_DUMMY_266', 'form': true },
    { 'id': 2315, 'name': 'NA_SE_PL_DUMMY_267', 'form': true },
    { 'id': 2316, 'name': 'NA_SE_PL_DUMMY_268', 'form': true },
    { 'id': 2317, 'name': 'NA_SE_PL_DUMMY_269', 'form': true },
    { 'id': 2318, 'name': 'NA_SE_PL_DUMMY_270', 'form': true },
    { 'id': 2319, 'name': 'NA_SE_PL_DUMMY_271', 'form': true },
    { 'id': 2320, 'name': 'NA_SE_PL_DUMMY_272', 'form': true },
    { 'id': 2321, 'name': 'NA_SE_PL_DUMMY_273', 'form': true },
    { 'id': 2322, 'name': 'NA_SE_PL_DUMMY_274', 'form': true },
    { 'id': 2323, 'name': 'NA_SE_PL_DUMMY_275', 'form': true },
    { 'id': 2324, 'name': 'NA_SE_PL_DUMMY_276', 'form': true },
    { 'id': 2325, 'name': 'NA_SE_PL_DUMMY_277', 'form': true },
    { 'id': 2326, 'name': 'NA_SE_PL_DUMMY_278', 'form': true },
    { 'id': 2327, 'name': 'NA_SE_PL_DUMMY_279', 'form': true },
    { 'id': 2328, 'name': 'NA_SE_PL_DUMMY_280', 'form': true },
    { 'id': 2329, 'name': 'NA_SE_PL_DUMMY_281', 'form': true },
    { 'id': 2330, 'name': 'NA_SE_PL_DUMMY_282', 'form': true },
    { 'id': 2331, 'name': 'NA_SE_PL_DUMMY_283', 'form': true },
    { 'id': 2332, 'name': 'NA_SE_PL_DUMMY_284', 'form': true },
    { 'id': 2333, 'name': 'NA_SE_PL_DUMMY_285', 'form': true },
    { 'id': 2334, 'name': 'NA_SE_PL_DUMMY_286', 'form': true },
    { 'id': 2335, 'name': 'NA_SE_PL_DUMMY_287', 'form': true },
    { 'id': 2336, 'name': 'NA_SE_PL_DUMMY_288', 'form': true },
    { 'id': 2337, 'name': 'NA_SE_PL_DUMMY_289', 'form': true },
    { 'id': 2338, 'name': 'NA_SE_PL_DUMMY_290', 'form': true },
    { 'id': 2339, 'name': 'NA_SE_PL_DUMMY_291', 'form': true },
    { 'id': 2340, 'name': 'NA_SE_PL_DUMMY_292', 'form': true },
    { 'id': 2341, 'name': 'NA_SE_PL_DUMMY_293', 'form': true },
    { 'id': 2342, 'name': 'NA_SE_PL_DUMMY_294', 'form': true },
    { 'id': 2343, 'name': 'NA_SE_PL_DUMMY_295', 'form': true },
    { 'id': 2344, 'name': 'NA_SE_PL_DUMMY_296', 'form': true },
    { 'id': 2345, 'name': 'NA_SE_PL_DUMMY_297', 'form': true },
    { 'id': 2346, 'name': 'NA_SE_PL_DUMMY_298', 'form': true },
    { 'id': 2347, 'name': 'NA_SE_PL_DUMMY_299', 'form': true },
    { 'id': 2348, 'name': 'NA_SE_PL_DUMMY_300', 'form': true },
    { 'id': 2349, 'name': 'NA_SE_PL_DUMMY_301', 'form': true },
    { 'id': 2350, 'name': 'NA_SE_PL_DUMMY_302', 'form': true },
    { 'id': 2351, 'name': 'NA_SE_PL_DUMMY_303', 'form': true },
    { 'id': 2352, 'name': 'NA_SE_PL_DUMMY_304', 'form': true },
    { 'id': 2353, 'name': 'NA_SE_PL_DUMMY_305', 'form': true },
    { 'id': 2354, 'name': 'NA_SE_PL_DUMMY_306', 'form': true },
    { 'id': 2355, 'name': 'NA_SE_PL_DUMMY_307', 'form': true },
    { 'id': 2356, 'name': 'NA_SE_PL_DUMMY_308', 'form': true },
    { 'id': 2357, 'name': 'NA_SE_PL_DUMMY_309', 'form': true },
    { 'id': 2358, 'name': 'NA_SE_PL_DUMMY_310', 'form': true },
    { 'id': 2359, 'name': 'NA_SE_PL_DUMMY_311', 'form': true },
    { 'id': 2360, 'name': 'NA_SE_PL_DUMMY_312', 'form': true },
    { 'id': 2361, 'name': 'NA_SE_PL_DUMMY_313', 'form': true },
    { 'id': 2362, 'name': 'NA_SE_PL_DUMMY_314', 'form': true },
    { 'id': 2363, 'name': 'NA_SE_PL_DUMMY_315', 'form': true },
    { 'id': 2364, 'name': 'NA_SE_PL_DUMMY_316', 'form': true },
    { 'id': 2365, 'name': 'NA_SE_PL_DUMMY_317', 'form': true },
    { 'id': 2366, 'name': 'NA_SE_PL_DUMMY_318', 'form': true },
    { 'id': 2367, 'name': 'NA_SE_PL_DUMMY_319', 'form': true },
    { 'id': 2368, 'name': 'NA_SE_PL_DUMMY_320', 'form': true },
    { 'id': 2369, 'name': 'NA_SE_PL_DUMMY_321', 'form': true },
    { 'id': 2370, 'name': 'NA_SE_PL_DUMMY_322', 'form': true },
    { 'id': 2371, 'name': 'NA_SE_PL_DUMMY_323', 'form': true },
    { 'id': 2372, 'name': 'NA_SE_PL_DUMMY_324', 'form': true },
    { 'id': 2373, 'name': 'NA_SE_PL_DUMMY_325', 'form': true },
    { 'id': 2374, 'name': 'NA_SE_PL_DUMMY_326', 'form': true },
    { 'id': 2375, 'name': 'NA_SE_PL_DUMMY_327', 'form': true },
    { 'id': 2376, 'name': 'NA_SE_PL_DUMMY_328', 'form': true },
    { 'id': 2377, 'name': 'NA_SE_PL_DUMMY_329', 'form': true },
    { 'id': 2378, 'name': 'NA_SE_PL_DUMMY_330', 'form': true },
    { 'id': 2379, 'name': 'NA_SE_PL_DUMMY_331', 'form': true },
    { 'id': 2380, 'name': 'NA_SE_PL_DUMMY_332', 'form': true },
    { 'id': 2381, 'name': 'NA_SE_PL_DUMMY_333', 'form': true },
    { 'id': 2382, 'name': 'NA_SE_PL_DUMMY_334', 'form': true },
    { 'id': 2383, 'name': 'NA_SE_PL_DUMMY_335', 'form': true },
    { 'id': 2384, 'name': 'NA_SE_PL_DUMMY_336', 'form': true },
    { 'id': 2385, 'name': 'NA_SE_PL_DUMMY_337', 'form': true },
    { 'id': 2386, 'name': 'NA_SE_PL_DUMMY_338', 'form': true },
    { 'id': 2387, 'name': 'NA_SE_PL_DUMMY_339', 'form': true },
    { 'id': 2388, 'name': 'NA_SE_PL_DUMMY_340', 'form': true },
    { 'id': 2389, 'name': 'NA_SE_PL_DUMMY_341', 'form': true },
    { 'id': 2390, 'name': 'NA_SE_PL_DUMMY_342', 'form': true },
    { 'id': 2391, 'name': 'NA_SE_PL_DUMMY_343', 'form': true },
    { 'id': 2392, 'name': 'NA_SE_PL_DUMMY_344', 'form': true },
    { 'id': 2393, 'name': 'NA_SE_PL_DUMMY_345', 'form': true },
    { 'id': 2394, 'name': 'NA_SE_PL_DUMMY_346', 'form': true },
    { 'id': 2395, 'name': 'NA_SE_PL_DUMMY_347', 'form': true },
    { 'id': 2396, 'name': 'NA_SE_PL_DUMMY_348', 'form': true },
    { 'id': 2397, 'name': 'NA_SE_PL_DUMMY_349', 'form': true },
    { 'id': 2398, 'name': 'NA_SE_PL_DUMMY_350', 'form': true },
    { 'id': 2399, 'name': 'NA_SE_PL_DUMMY_351', 'form': true },
    { 'id': 2400, 'name': 'NA_SE_EV_MARATHONMAN_RISE', 'form': true },
    { 'id': 2401, 'name': 'NA_SE_PL_DUMMY_353', 'form': true },
    { 'id': 2402, 'name': 'NA_SE_PL_DUMMY_354', 'form': true },
    { 'id': 2403, 'name': 'NA_SE_PL_DUMMY_355', 'form': true },
    { 'id': 2404, 'name': 'NA_SE_PL_DUMMY_356', 'form': true },
    { 'id': 2405, 'name': 'NA_SE_PL_DUMMY_357', 'form': true },
    { 'id': 2406, 'name': 'NA_SE_PL_DUMMY_358', 'form': true },
    { 'id': 2407, 'name': 'NA_SE_PL_DUMMY_359', 'form': true },
    { 'id': 2408, 'name': 'NA_SE_PL_DUMMY_360', 'form': true },
    { 'id': 2409, 'name': 'NA_SE_PL_DUMMY_361', 'form': true },
    { 'id': 2410, 'name': 'NA_SE_PL_DUMMY_362', 'form': true },
    { 'id': 2411, 'name': 'NA_SE_PL_DUMMY_363', 'form': true },
    { 'id': 2412, 'name': 'NA_SE_PL_DUMMY_364', 'form': true },
    { 'id': 2413, 'name': 'NA_SE_PL_DUMMY_365', 'form': true },
    { 'id': 2414, 'name': 'NA_SE_PL_DUMMY_366', 'form': true },
    { 'id': 2415, 'name': 'NA_SE_PL_DUMMY_367', 'form': true },
    { 'id': 2416, 'name': 'NA_SE_EV_MARATHONMAN_LAND', 'form': true },
    { 'id': 2417, 'name': 'NA_SE_PL_DUMMY_369', 'form': true },
    { 'id': 2418, 'name': 'NA_SE_PL_DUMMY_370', 'form': true },
    { 'id': 2419, 'name': 'NA_SE_PL_DUMMY_371', 'form': true },
    { 'id': 2420, 'name': 'NA_SE_PL_DUMMY_372', 'form': true },
    { 'id': 2421, 'name': 'NA_SE_PL_DUMMY_373', 'form': true },
    { 'id': 2422, 'name': 'NA_SE_PL_DUMMY_374', 'form': true },
    { 'id': 2423, 'name': 'NA_SE_PL_DUMMY_375', 'form': true },
    { 'id': 2424, 'name': 'NA_SE_PL_DUMMY_376', 'form': true },
    { 'id': 2425, 'name': 'NA_SE_PL_DUMMY_377', 'form': true },
    { 'id': 2426, 'name': 'NA_SE_PL_DUMMY378', 'form': true },
    { 'id': 2427, 'name': 'NA_SE_PL_DUMMY_379', 'form': true },
    { 'id': 2428, 'name': 'NA_SE_PL_DUMMY_380', 'form': true },
    { 'id': 2429, 'name': 'NA_SE_PL_DUMMY_381', 'form': true },
    { 'id': 2430, 'name': 'NA_SE_PL_DUMMY_382', 'form': true },
    { 'id': 2431, 'name': 'NA_SE_PL_DUMMY_383', 'form': true },
    { 'id': 26624, 'name': 'NA_SE_VO_LI_SWORD_N', 'fixed': true },
    { 'id': 26625, 'name': 'NA_SE_VO_LI_SWORD_L', 'fixed': true },
    { 'id': 26626, 'name': 'NA_SE_VO_LI_LASH', 'fixed': true },
    { 'id': 26627, 'name': 'NA_SE_VO_LI_HANG', 'form': true },
    { 'id': 26628, 'name': 'NA_SE_VO_LI_CLIMB_END', 'form': true },
    { 'id': 26630, 'name': 'NA_SE_VO_LI_FREEZE', 'form': true },
    { 'id': 26631, 'name': 'NA_SE_VO_LI_FALL_S', 'form': true },
    { 'id': 26632, 'name': 'NA_SE_VO_LI_FALL_L', 'form': true },
    { 'id': 26633, 'name': 'NA_SE_VO_LI_BREATH_REST', 'form': true },
    { 'id': 26634, 'name': 'NA_SE_VO_LI_BREATH_DRINK', 'form': true },
    { 'id': 26635, 'name': 'NA_SE_VO_LI_DOWN', 'form': true },
    { 'id': 26636, 'name': 'NA_SE_VO_LI_TAKEN_AWAY', 'fixed': true },
    { 'id': 26637, 'name': 'NA_SE_VO_LI_HELD', 'form': true },
    { 'id': 26638, 'name': 'NA_SE_VO_LI_SNEEZE', 'form': true },
    { 'id': 26639, 'name': 'NA_SE_VO_LI_SWEAT', 'form': true },
    { 'id': 26640, 'name': 'NA_SE_VO_LI_DRINK', 'form': true },
    { 'id': 26641, 'name': 'NA_SE_VO_LI_RELAX', 'form': true },
    { 'id': 26642, 'name': 'NA_SE_VO_LI_SWORD_PUTAWAY', 'form': true },
    { 'id': 26643, 'name': 'NA_SE_VO_LI_GROAN', 'form': true },
    { 'id': 26644, 'name': 'NA_SE_VO_LI_AUTO_JUMP', 'fixed': true },
    { 'id': 26645, 'name': 'NA_SE_VO_LI_MAGIC_NALE', 'form': true },
    { 'id': 26646, 'name': 'NA_SE_VO_LI_SURPRISE', 'form': true },
    { 'id': 26647, 'name': 'NA_SE_VO_LI_MAGIC_FROL', 'form': true },
    { 'id': 26648, 'name': 'NA_SE_VO_LI_PUSH', 'form': true },
    { 'id': 26649, 'name': 'NA_SE_VO_LI_HOOKSHOT_HANG', 'form': true },
    { 'id': 26650, 'name': 'NA_SE_VO_LI_LAND_DAMAGE_S', 'form': true },
    { 'id': 26651, 'name': 'NA_SE_VO_LI_MAGIC_START', 'form': true },
    { 'id': 26652, 'name': 'NA_SE_VO_LI_MAGIC_ATTACK', 'form': true },
    { 'id': 26653, 'name': 'NA_SE_VO_BL_DOWN', 'fixed': true },
    { 'id': 26654, 'name': 'NA_SE_VO_LI_DEMO_DAMAGE', 'form': true },
    { 'id': 26655, 'name': 'NA_SE_VO_LI_SWORD_N_copy30', 'form': true },
    { 'id': 26752, 'name': 'NA_SE_VO_DUMMY_128', 'form': true },
    { 'id': 26753, 'name': 'NA_SE_VO_DUMMY_129', 'form': true },
    { 'id': 26754, 'name': 'NA_SE_VO_DUMMY_130', 'form': true },
    { 'id': 26755, 'name': 'NA_SE_VO_DUMMY_131', 'form': true },
    { 'id': 26756, 'name': 'NA_SE_VO_DUMMY_132', 'form': true },
    { 'id': 26758, 'name': 'NA_SE_VO_DUMMY_134', 'form': true },
    { 'id': 26759, 'name': 'NA_SE_VO_DUMMY_135', 'form': true },
    { 'id': 26760, 'name': 'NA_SE_VO_DUMMY_136', 'form': true },
    { 'id': 26761, 'name': 'NA_SE_VO_DUMMY_137', 'form': true },
    { 'id': 26762, 'name': 'NA_SE_VO_DUMMY_138', 'form': true },
    { 'id': 26763, 'name': 'NA_SE_VO_DUMMY_139', 'form': true },
    { 'id': 26764, 'name': 'NA_SE_VO_DUMMY_140', 'form': true },
    { 'id': 26765, 'name': 'NA_SE_VO_DUMMY_141', 'form': true },
    { 'id': 26766, 'name': 'NA_SE_VO_DUMMY_142', 'form': true },
    { 'id': 26767, 'name': 'NA_SE_VO_DUMMY_143', 'form': true },
    { 'id': 26768, 'name': 'NA_SE_VO_DUMMY_144', 'form': true },
    { 'id': 26769, 'name': 'NA_SE_VO_DUMMY_145', 'form': true },
    { 'id': 26770, 'name': 'NA_SE_VO_DUMMY_146', 'form': true },
    { 'id': 26771, 'name': 'NA_SE_VO_DUMMY_147', 'form': true },
    { 'id': 26772, 'name': 'NA_SE_VO_DUMMY_148', 'form': true },
    { 'id': 26773, 'name': 'NA_SE_VO_DUMMY_149', 'form': true },
    { 'id': 26774, 'name': 'NA_SE_VO_DUMMY_150', 'form': true },
    { 'id': 26775, 'name': 'NA_SE_VO_DUMMY_151', 'form': true },
    { 'id': 26776, 'name': 'NA_SE_VO_DUMMY_152', 'form': true },
    { 'id': 26777, 'name': 'NA_SE_VO_DUMMY_153', 'form': true },
    { 'id': 26778, 'name': 'NA_SE_VO_DUMMY_154', 'form': true },
    { 'id': 26779, 'name': 'NA_SE_VO_DUMMY_155', 'form': true },
    { 'id': 26780, 'name': 'NA_SE_VO_DUMMY_156', 'form': true },
    { 'id': 26781, 'name': 'NA_SE_VO_DUMMY_157', 'form': true },
    { 'id': 26782, 'name': 'NA_SE_VO_DUMMY_158', 'form': true },
    { 'id': 26783, 'name': 'NA_SE_VO_DUMMY_159', 'form': true },
    { 'id': 26784, 'name': 'NA_SE_VO_DUMMY_160', 'form': true },
    { 'id': 26785, 'name': 'NA_SE_VO_DUMMY_161', 'form': true },
    { 'id': 26786, 'name': 'NA_SE_VO_DUMMY_162', 'form': true },
    { 'id': 26787, 'name': 'NA_SE_VO_DUMMY_163', 'form': true },
    { 'id': 26788, 'name': 'NA_SE_VO_DUMMY_164', 'form': true },
    { 'id': 26790, 'name': 'NA_SE_VO_DUMMY_166', 'form': true },
    { 'id': 26791, 'name': 'NA_SE_VO_DUMMY_167', 'form': true },
    { 'id': 26792, 'name': 'NA_SE_VO_DUMMY_168', 'form': true },
    { 'id': 26793, 'name': 'NA_SE_VO_DUMMY_169', 'form': true },
    { 'id': 26794, 'name': 'NA_SE_VO_DUMMY_170', 'form': true },
    { 'id': 26795, 'name': 'NA_SE_VO_DUMMY_171', 'form': true },
    { 'id': 26796, 'name': 'NA_SE_VO_DUMMY_172', 'form': true },
    { 'id': 26797, 'name': 'NA_SE_VO_DUMMY_173', 'form': true },
    { 'id': 26798, 'name': 'NA_SE_VO_DUMMY_174', 'form': true },
    { 'id': 26799, 'name': 'NA_SE_VO_DUMMY_175', 'form': true },
    { 'id': 26800, 'name': 'NA_SE_VO_DUMMY_176', 'form': true },
    { 'id': 26801, 'name': 'NA_SE_VO_DUMMY_177', 'form': true },
    { 'id': 26802, 'name': 'NA_SE_VO_DUMMY_178', 'form': true },
    { 'id': 26803, 'name': 'NA_SE_VO_DUMMY_179', 'form': true },
    { 'id': 26804, 'name': 'NA_SE_VO_DUMMY_180', 'form': true },
    { 'id': 26805, 'name': 'NA_SE_VO_DUMMY_181', 'form': true },
    { 'id': 26806, 'name': 'NA_SE_VO_DUMMY_182', 'form': true },
    { 'id': 26807, 'name': 'NA_SE_VO_DUMMY_183', 'form': true },
    { 'id': 26808, 'name': 'NA_SE_VO_DUMMY_184', 'form': true },
    { 'id': 26809, 'name': 'NA_SE_VO_DUMMY_185', 'form': true },
    { 'id': 26810, 'name': 'NA_SE_VO_DUMMY_186', 'form': true },
    { 'id': 26811, 'name': 'NA_SE_VO_DUMMY_187', 'form': true },
    { 'id': 26812, 'name': 'NA_SE_VO_DUMMY_188', 'form': true },
    { 'id': 26813, 'name': 'NA_SE_VO_DUMMY_189', 'form': true },
    { 'id': 26814, 'name': 'NA_SE_VO_DUMMY_190', 'form': true },
    { 'id': 26815, 'name': 'NA_SE_VO_DUMMY_191', 'form': true },
    { 'id': 26816, 'name': 'NA_SE_VO_DUMMY_192', 'form': true },
    { 'id': 26817, 'name': 'NA_SE_VO_DUMMY_193', 'form': true },
    { 'id': 26818, 'name': 'NA_SE_VO_DUMMY_194', 'form': true },
    { 'id': 26819, 'name': 'NA_SE_VO_DUMMY_195', 'form': true },
    { 'id': 26820, 'name': 'NA_SE_VO_DUMMY_196', 'form': true },
    { 'id': 26822, 'name': 'NA_SE_VO_DUMMY_198', 'form': true },
    { 'id': 26823, 'name': 'NA_SE_VO_DUMMY_199', 'form': true },
    { 'id': 26824, 'name': 'NA_SE_VO_DUMMY_200', 'form': true },
    { 'id': 26825, 'name': 'NA_SE_VO_DUMMY_201', 'form': true },
    { 'id': 26826, 'name': 'NA_SE_VO_DUMMY_202', 'form': true },
    { 'id': 26827, 'name': 'NA_SE_VO_DUMMY_203', 'form': true },
    { 'id': 26828, 'name': 'NA_SE_VO_DUMMY_204', 'form': true },
    { 'id': 26829, 'name': 'NA_SE_VO_DUMMY_205', 'form': true },
    { 'id': 26830, 'name': 'NA_SE_VO_DUMMY_206', 'form': true },
    { 'id': 26831, 'name': 'NA_SE_VO_DUMMY_207', 'form': true },
    { 'id': 26832, 'name': 'NA_SE_VO_DUMMY_208', 'form': true },
    { 'id': 26833, 'name': 'NA_SE_VO_DUMMY_209', 'form': true },
    { 'id': 26834, 'name': 'NA_SE_VO_DUMMY_210', 'form': true },
    { 'id': 26835, 'name': 'NA_SE_VO_DUMMY_211', 'form': true },
    { 'id': 26836, 'name': 'NA_SE_VO_DUMMY_212', 'form': true },
    { 'id': 26837, 'name': 'NA_SE_VO_DUMMY_213', 'form': true },
    { 'id': 26838, 'name': 'NA_SE_VO_DUMMY_214', 'form': true },
    { 'id': 26839, 'name': 'NA_SE_VO_DUMMY_215', 'form': true },
    { 'id': 26840, 'name': 'NA_SE_VO_DUMMY_216', 'form': true },
    { 'id': 26841, 'name': 'NA_SE_VO_DUMMY_217', 'form': true },
    { 'id': 26842, 'name': 'NA_SE_VO_DUMMY_218', 'form': true },
    { 'id': 26843, 'name': 'NA_SE_VO_DUMMY_219', 'form': true },
    { 'id': 26844, 'name': 'NA_SE_VO_DUMMY_220', 'form': true },
    { 'id': 26845, 'name': 'NA_SE_VO_DUMMY_221', 'form': true },
    { 'id': 26846, 'name': 'NA_SE_VO_DUMMY_222', 'form': true },
    { 'id': 26847, 'name': 'NA_SE_VO_DUMMY_223', 'form': true },
    { 'id': 2164, 'name': 'NA_SE_PL_FREEZE_S', 'form': true },
    { 'id': 2167, 'name': 'NA_SE_PL_PUT_OUT_ITEM', 'form': true },
    { 'id': 2272, 'name': 'NA_SE_PL_DEKUNUTS_FIRE', 'form': true },
    { 'id': 2273, 'name': 'NA_SE_PL_GORON_BALLJUMP', 'form': true },
    { 'id': 2275, 'name': 'NA_SE_PL_DEKUNUTS_OUT_GRD', 'form': true },
    { 'id': 2278, 'name': 'NA_SE_PL_GORON_TO_BALL', 'form': true },
    { 'id': 2280, 'name': 'NA_SE_PL_GORON_PUNCH', 'form': true },
    { 'id': 2283, 'name': 'NA_SE_PL_GORON_BALL_CHARGE', 'form': true },
    { 'id': 2284, 'name': 'NA_SE_PL_ZORA_SWIM_DASH', 'form': true },
    { 'id': 2285, 'name': 'NA_SE_PL_ZORA_SWIM_LV', 'form': true },
    { 'id': 2286, 'name': 'NA_SE_PL_ZORA_SWIM_ROLL', 'form': true },
    { 'id': 2287, 'name': 'NA_SE_PL_GORON_SQUAT', 'form': true },
    { 'id': 2448, 'name': 'NA_SE_PL_GORON_ROLL', 'form': true },
    { 'id': 2465, 'name': 'NA_SE_PL_DEKUNUTS_BUBLE_BREATH', 'form': true },
    { 'id': 2467, 'name': 'NA_SE_PL_GORON_BALL_CHARGE_DASH', 'form': true },
    { 'id': 2468, 'name': 'NA_SE_PL_FACE_CHANGE', 'form': true },
    { 'id': 2473, 'name': 'NA_SE_PL_DEKUNUTS_ATTACK', 'form': true },
    { 'id': 2474, 'name': 'NA_SE_PL_TRANSFORM_VOICE', 'form': true },
    { 'id': 2476, 'name': 'NA_SE_PL_DEKUNUTS_DROP_BOMB', 'form': true },
    { 'id': 2479, 'name': 'NA_SE_PL_ZORA_SPARK_BARRIER', 'form': true },
    { 'id': 2480, 'name': 'NA_SE_PL_DEKUNUTS_JUMP', 'form': true },
    { 'id': 2481, 'name': 'NA_SE_PL_DEKUNUTS_JUMP2', 'form': true },
    { 'id': 2482, 'name': 'NA_SE_PL_DEKUNUTS_JUMP3', 'form': true },
    { 'id': 2483, 'name': 'NA_SE_PL_DEKUNUTS_JUMP4', 'form': true },
    { 'id': 2484, 'name': 'NA_SE_PL_DEKUNUTS_JUMP5', 'form': true },
    { 'id': 6224, 'name': 'NA_SE_IT_DEKUNUTS_FLOWER_OPEN', 'form': true },
    { 'id': 6225, 'name': 'NA_SE_IT_DEKUNUTS_FLOWER_ROLL', 'form': true },
    { 'id': 6227, 'name': 'NA_SE_IT_DEKUNUTS_BUBLE_BROKEN', 'form': true },
    { 'id': 6228, 'name': 'NA_SE_IT_DEKUNUTS_BUBLE_VANISH', 'form': true },
    { 'id': 6230, 'name': 'NA_SE_IT_SET_TRANSFORM_MASK', 'form': true },
    { 'id': 6231, 'name': 'NA_SE_IT_GORON_PUNCH_SWING', 'form': true },
    { 'id': 6232, 'name': 'NA_SE_IT_TRANSFORM_MASK_BROKEN', 'form': true },
    { 'id': 6233, 'name': 'NA_SE_IT_ZORA_KICK_SWING', 'form': true },
    { 'id': 6234, 'name': 'NA_SE_IT_DEKUNUTS_BUBLE_SHOT_LEVEL', 'form': true },
    { 'id': 2241, 'name': 'NA_SE_PL_ROLL_DUST', 'form': true },
    { 'id': 2466, 'name': 'NA_SE_PL_GORON_BALL_CHARGE_FAILED', 'form': true },
    { 'id': 2477, 'name': 'NA_SE_PL_GORON_SLIP', 'form': true },
    { 'id': 2478, 'name': 'NA_SE_PL_ROLL_SNOW_DUST', 'form': true },
    { 'id': 18509, 'name': 'NA_SE_SY_DEKUNUTS_JUMP_FAILED', 'form': true },
    { 'id': 18511, 'name': 'NA_SE_SY_TRANSFORM_MASK_FLASH', 'form': true },
    { 'id': 6236, 'name': 'NA_SE_IT_BIG_BOMB_EXPLOSION' },
    { 'id': 10485, 'name': 'NA_SE_EV_SNOWBALL_BROKEN' },
    { 'id': 10493, 'name': 'NA_SE_EV_SMALL_SNOWBALL_BROKEN' },
    { 'id': 10498, 'name': 'NA_SE_EV_WALK_WATER' },
    { 'id': 10564, 'name': 'NA_SE_EV_ICE_MELT_LEVEL' },
    { 'id': 26629, 'name': 'NA_SE_VO_LI_DAMAGE_S', 'fixed': true },
    { 'id': 26661, 'name': 'NA_SE_VO_DUMMY_37', 'fixed': true },
    { 'id': 26757, 'name': 'NA_SE_VO_DUMMY_133', 'fixed': true },
    { 'id': 26789, 'name': 'NA_SE_VO_DUMMY_165', 'fixed': true },
    { 'id': 26821, 'name': 'NA_SE_VO_DUMMY_197', 'fixed': true },
    { 'id': 0x2917, 'name': 'NA_SE_EV_SIGNAL_BIGBELL', 'fixed': true },
    { 'id': 0x2975, 'name': 'NA_SE_EV_MUJURA_FOLLOWERS_FLY', 'fixed': true },
    { 'id': 10663, 'name': 'NA_SE_EV_BAT_FLY', 'fixed': true },
  ],
  'unavailableEntries': ['NA_SE_EN_KITA_SNORE', 'NA_SE_EN_IRONNACK_DASH', 'NA_SE_EN_TUBOOCK_FLY'],
};

export const SFX_IDS = {
  'oot': {
    'NA_SE_VO_LI_DAMAGE_S': 26629,
    'NA_SE_VO_LI_AUTO_JUMP': 26644,
    'NA_SE_VO_BL_DOWN': 26653,
    'NA_SE_VO_LI_DAMAGE_S_KID': 26661,
    'NA_SE_VO_LI_TAKEN_AWAY': 26636,
    'NA_SE_VO_LI_TAKEN_AWAY_KID': 26668,
    'NA_SE_PL_WALK_GROUND': 2048,
    'NA_SE_PL_WALK_SAND': 2049,
    'NA_SE_PL_WALK_CONCRETE': 2050,
    'NA_SE_PL_WALK_DIRT': 2051,
    'NA_SE_PL_WALK_WATER0': 2052,
    'NA_SE_PL_WALK_WATER1': 2053,
    'NA_SE_PL_WALK_WATER2': 2054,
    'NA_SE_PL_WALK_MAGMA': 2055,
    'NA_SE_PL_WALK_GRASS': 2056,
    'NA_SE_PL_WALK_IRON': 2057,
    'NA_SE_PL_WALK_LADDER': 2058,
    'NA_SE_PL_WALK_GLASS': 2059,
    'NA_SE_PL_WALK_WALL': 2060,
    'NA_SE_PL_WALK_HEAVYBOOTS': 2061,
    'NA_SE_PL_DUMMY_14': 2062,
    'NA_SE_PL_WALK_ICE': 2063,
    'NA_SE_PL_JUMP': 2064,
    'NA_SE_PL_JUMP_SAND': 2065,
    'NA_SE_PL_JUMP_CONCRETE': 2066,
    'NA_SE_PL_JUMP_DIRT': 2067,
    'NA_SE_PL_JUMP_WATER0': 2068,
    'NA_SE_PL_JUMP_WATER1': 2069,
    'NA_SE_PL_JUMP_WATER2': 2070,
    'NA_SE_PL_JUMP_MAGMA': 2071,
    'NA_SE_PL_JUMP_GRASS': 2072,
    'NA_SE_PL_JUMP_IRON': 2073,
    'NA_SE_PL_JUMP_LADDER': 2074,
    'NA_SE_PL_JUMP_GLASS': 2075,
    'NA_SE_PL_DUMMY28': 2076,
    'NA_SE_PL_JUMP_HEAVYBOOTS': 2077,
    'NA_SE_PL_DUMMY30': 2078,
    'NA_SE_PL_JUMP_ICE': 2079,
    'NA_SE_PL_LAND': 2080,
    'NA_SE_PL_LAND_SAND': 2081,
    'NA_SE_PL_LAND_CONCRETE': 2082,
    'NA_SE_PL_LAND_DIRT': 2083,
    'NA_SE_PL_LAND_WATER0': 2084,
    'NA_SE_PL_LAND_WATER1': 2085,
    'NA_SE_PL_LAND_WATER2': 2086,
    'NA_SE_PL_LAND_MAGMA': 2087,
    'NA_SE_PL_LAND_GRASS': 2088,
    'NA_SE_PL_LAND_IRON': 2089,
    'NA_SE_PL_LAND_LADDER': 2090,
    'NA_SE_PL_LAND_GLASS': 2091,
    'NA_SE_PL_DUMMY_44': 2092,
    'NA_SE_PL_LAND_HEAVYBOOTS': 2093,
    'NA_SE_PL_DUMMY_46': 2094,
    'NA_SE_PL_LAND_ICE': 2095,
    'NA_SE_PL_SLIPDOWN': 2096,
    'NA_SE_PL_CLIMB_CLIFF': 2097,
    'NA_SE_PL_SIT_ON_HORSE': 2098,
    'NA_SE_PL_GET_OFF_HORSE': 2099,
    'NA_SE_PL_TAKE_OUT_SHIELD': 2100,
    'NA_SE_PL_CHANGE_ARMS': 2101,
    'NA_SE_PL_CATCH_BOOMERANG': 2102,
    'NA_SE_PL_DUMMY_55': 2103,
    'NA_SE_PL_DUMMY_56': 2104,
    'NA_SE_PL_SWIM': 2105,
    'NA_SE_PL_THROW': 2106,
    'NA_SE_PL_BODY_BOUND': 2107,
    'NA_SE_PL_ROLL': 2108,
    'NA_SE_PL_SKIP': 2109,
    'NA_SE_PL_BODY_HIT': 2110,
    'NA_SE_PL_DAMAGE': 2111,
    'NA_SE_PL_SLIP': 2112,
    'NA_SE_PL_SLIP_SAND': 2113,
    'NA_SE_PL_SLIP_CONCRETE': 2114,
    'NA_SE_PL_SLIP_DIRT': 2115,
    'NA_SE_PL_SLIP_WATER0': 2116,
    'NA_SE_PL_SLIP_WATER1': 2117,
    'NA_SE_PL_SLIP_WATER2': 2118,
    'NA_SE_PL_SLIP_MAGMA': 2119,
    'NA_SE_PL_SLIP_GRASS': 2120,
    'NA_SE_PL_SLIP_IRON': 2121,
    'NA_SE_PL_SLIP_LADDER': 2122,
    'NA_SE_PL_SLIP_GLASS': 2123,
    'NA_SE_PL_DUMMY76': 2124,
    'NA_SE_PL_SLIP_HEAVYBOOTS': 2125,
    'NA_SE_PL_DUMMY78': 2126,
    'NA_SE_PL_SLIP_ICE': 2127,
    'NA_SE_PL_BOUND': 2128,
    'NA_SE_PL_BOUND_SAND': 2129,
    'NA_SE_PL_BOUND_CONCRETE': 2130,
    'NA_SE_PL_BOUND_DIRT': 2131,
    'NA_SE_PL_BOUND_WATER0': 2132,
    'NA_SE_PL_BOUND_WATER1': 2133,
    'NA_SE_PL_BOUND_WATER2': 2134,
    'NA_SE_PL_BOUND_MAGMA': 2135,
    'NA_SE_PL_BOUND_GRASS': 2136,
    'NA_SE_PL_BOUND_IRON': 2137,
    'NA_SE_PL_BOUND_LADDER': 2138,
    'NA_SE_PL_BOUND_WOOD': 2139,
    'NA_SE_PL_DUMMY_92': 2140,
    'NA_SE_PL_BOUND_HEAVYBOOTS': 2141,
    'NA_SE_PL_DUMMY_94': 2142,
    'NA_SE_PL_BOUND_ICE': 2143,
    'NA_SE_PL_DUMMY_96': 2144,
    'NA_SE_PL_DUMMY_97': 2145,
    'NA_SE_PL_DUMMY_98': 2146,
    'NA_SE_PL_FACE_UP': 2147,
    'NA_SE_PL_DIVE_BUBBLE': 2148,
    'NA_SE_PL_MOVE_BUBBLE': 2149,
    'NA_SE_PL_METALEFFECT_KID': 2150,
    'NA_SE_PL_METALEFFECT_ADULT': 2151,
    'NA_SE_PL_SPARK': 2152,
    'NA_SE_PL_PULL_UP_PLANT': 2153,
    'NA_SE_PL_PULL_UP_ROCK': 2154,
    'NA_SE_PL_IN_BUBBLE': 2155,
    'NA_SE_PL_PULL_UP_BIGROCK': 2156,
    'NA_SE_PL_SWORD_CHARGE': 2157,
    'NA_SE_PL_FREEZE': 2158,
    'NA_SE_PL_PULL_UP_POT': 2159,
    'NA_SE_PL_KNOCK': 2160,
    'NA_SE_PL_CALM_HIT': 2161,
    'NA_SE_PL_CALM_PAT': 2162,
    'NA_SE_PL_SUBMERGE': 2163,
    'NA_SE_PL_FREEZE_S': 2164,
    'NA_SE_PL_ICE_BROKEN': 2165,
    'NA_SE_PL_SLIP_ICE_LELEL': 2166,
    'NA_SE_PL_PUT_OUT_ITEM': 2167,
    'NA_SE_PL_PULL_UP_WOODBOX': 2168,
    'NA_SE_PL_MAGIC_FIRE': 2169,
    'NA_SE_PL_MAGIC_WIND_NORMAL': 2170,
    'NA_SE_PL_MAGIC_WIND_WARP': 2171,
    'NA_SE_PL_MAGIC_SOUL_NORMAL': 2172,
    'NA_SE_PL_ARROW_CHARGE_FIRE': 2173,
    'NA_SE_PL_ARROW_CHARGE_ICE': 2174,
    'NA_SE_PL_ARROW_CHARGE_LIGHT': 2175,
    'NA_SE_PL_DUMMY_128': 2176,
    'NA_SE_PL_DUMMY_129': 2177,
    'NA_SE_PL_DUMMY_130': 2178,
    'NA_SE_PL_PULL_UP_RUTO': 2179,
    'NA_SE_PL_DUMMY_132': 2180,
    'NA_SE_PL_DUMMY_133': 2181,
    'NA_SE_PL_DUMMY_134': 2182,
    'NA_SE_PL_DUMMY_135': 2183,
    'NA_SE_PL_DUMMY_136': 2184,
    'NA_SE_PL_DUMMY_137': 2185,
    'NA_SE_PL_DUMMY_138': 2186,
    'NA_SE_PL_DUMMY_139': 2187,
    'NA_SE_PL_DUMMY_140': 2188,
    'NA_SE_PL_DUMMY_141': 2189,
    'NA_SE_PL_DUMMY_142': 2190,
    'NA_SE_PL_DUMMY_143': 2191,
    'NA_SE_PL_DUMMY_144': 2192,
    'NA_SE_PL_DUMMY_145': 2193,
    'NA_SE_PL_DUMMY_146': 2194,
    'NA_SE_PL_DUMMY_147': 2195,
    'NA_SE_PL_DUMMY_148': 2196,
    'NA_SE_PL_DUMMY_149': 2197,
    'NA_SE_PL_DUMMY_150': 2198,
    'NA_SE_PL_DUMMY_151': 2199,
    'NA_SE_PL_DUMMY_152': 2200,
    'NA_SE_PL_DUMMY_153': 2201,
    'NA_SE_PL_DUMMY_154': 2202,
    'NA_SE_PL_DUMMY_155': 2203,
    'NA_SE_PL_DUMMY_156': 2204,
    'NA_SE_PL_DUMMY_157': 2205,
    'NA_SE_PL_DUMMY_158': 2206,
    'NA_SE_PL_DUMMY_159': 2207,
    'NA_SE_PL_DUMMY_160': 2208,
    'NA_SE_PL_DUMMY_161': 2209,
    'NA_SE_PL_DUMMY_162': 2210,
    'NA_SE_PL_DUMMY_163': 2211,
    'NA_SE_PL_DUMMY_164': 2212,
    'NA_SE_PL_DUMMY_165': 2213,
    'NA_SE_PL_DUMMY_166': 2214,
    'NA_SE_PL_DUMMY_167': 2215,
    'NA_SE_PL_DUMMY_168': 2216,
    'NA_SE_PL_DUMMY_169': 2217,
    'NA_SE_PL_DUMMY_170': 2218,
    'NA_SE_PL_DUMMY_171': 2219,
    'NA_SE_PL_DUMMY_172': 2220,
    'NA_SE_PL_DUMMY_173': 2221,
    'NA_SE_PL_DUMMY_174': 2222,
    'NA_SE_PL_DUMMY_175': 2223,
    'NA_SE_PL_CRAWL': 2224,
    'NA_SE_PL_CRAWL_SAND': 2225,
    'NA_SE_PL_CRAWL_CONCRETE': 2226,
    'NA_SE_PL_CRAWL_DIRT': 2227,
    'NA_SE_PL_CRAWL_WATER0': 2228,
    'NA_SE_PL_DUMMY_181': 2229,
    'NA_SE_PL_DUMMY_182': 2230,
    'NA_SE_PL_DUMMY_183': 2231,
    'NA_SE_PL_DUMMY_184': 2232,
    'NA_SE_PL_DUMMY_185': 2233,
    'NA_SE_PL_DUMMY_186': 2234,
    'NA_SE_PL_CRAWL_WOOD': 2235,
    'NA_SE_PL_CRAWL_ICE': 2236,
    'NA_SE_PL_DUMMY_189': 2237,
    'NA_SE_PL_DUMMY_190': 2238,
    'NA_SE_PL_DUMMY_191': 2239,
    'NA_SE_PL_MAGIC_SOUL_FLASH': 2240,
    'NA_SE_PL_ROLL_DUST': 2241,
    'NA_SE_PL_DUMMY_192': 2242,
    'NA_SE_PL_MAGIC_SOUL_BALL': 2243,
    'NA_SE_PL_SPIRAL_HEAL_BEAM': 2244,
    'NA_SE_PL_BOUND_NOWEAPON': 2245,
    'NA_SE_PL_PLANT_GROW_UP': 2246,
    'NA_SE_PL_PLANT_TALLER': 2247,
    'NA_SE_PL_MAGIC_WIND_VANISH': 2248,
    'NA_SE_PL_HOBBERBOOTS_LV': 2249,
    'NA_SE_PL_PLANT_MOVE': 2250,
    'NA_SE_EV_WALL_MOVE_SP': 2251,
    'NA_SE_PL_DUMMY_204': 2252,
    'NA_SE_PL_DUMMY_205': 2253,
    'NA_SE_PL_DUMMY_206': 2254,
    'NA_SE_PL_DUMMY_207': 2255,
    'NA_SE_PL_SLIP_LEVEL': 2256,
    'NA_SE_PL_SLIP_SAND_LEVEL': 2257,
    'NA_SE_PL_SLIP_CONCRETE_LEVEL': 2258,
    'NA_SE_PL_SLIP_DIRT_LEVEL': 2259,
    'NA_SE_PL_SLIP_WATER0_LEVEL': 2260,
    'NA_SE_PL_SLIP_WATER1_LEVEL': 2261,
    'NA_SE_PL_SLIP_WATER2_LEVEL': 2262,
    'NA_SE_PL_SLIP_MAGMA_LEVEL': 2263,
    'NA_SE_PL_SLIP_GRASS_LEVEL': 2264,
    'NA_SE_PL_SLIP_IRON_LEVEL': 2265,
    'NA_SE_PL_SLIP_GLASS_LEVEL': 2266,
    'NA_SE_PL_SLIP_WOOD_LEVEL': 2267,
    'NA_SE_PL_DUMMY_220': 2268,
    'NA_SE_PL_DUMMY_221': 2269,
    'NA_SE_PL_SLIP_HEAVYBOOTS_LEVEL': 2270,
    'NA_SE_PL_SLIP_ICE_LEVEL': 2271,
    'NA_SE_IT_SWORD_IMPACT': 6144,
    'NA_SE_IT_SWORD_SWING': 6145,
    'NA_SE_IT_SWORD_PUTAWAY': 6146,
    'NA_SE_IT_SWORD_PICKOUT': 6147,
    'NA_SE_IT_ARROW_SHOT': 6148,
    'NA_SE_IT_BOOMERANG_THROW': 6149,
    'NA_SE_IT_SHIELD_BOUND': 6150,
    'NA_SE_IT_BOW_DRAW': 6151,
    'NA_SE_IT_SHIELD_REFLECT_SW': 6152,
    'NA_SE_IT_ARROW_STICK_HRAD': 6153,
    'NA_SE_IT_HAMMER_HIT': 6154,
    'NA_SE_IT_HOOKSHOT_CHAIN': 6155,
    'NA_SE_IT_SHIELD_REFLECT_MG': 6156,
    'NA_SE_IT_BOMB_IGNIT': 6157,
    'NA_SE_IT_BOMB_EXPLOSION': 6158,
    'NA_SE_IT_BOMB_UNEXPLOSION': 6159,
    'NA_SE_IT_BOOMERANG_FLY': 6160,
    'NA_SE_IT_SWORD_STRIKE': 6161,
    'NA_SE_IT_HAMMER_SWING': 6162,
    'NA_SE_IT_HOOKSHOT_REFLECT': 6163,
    'NA_SE_IT_ARROW_STICK_CRE': 6164,
    'NA_SE_IT_ARROW_STICK_OBJ': 6165,
    'NA_SE_IT_DUMMY': 6166,
    'NA_SE_IT_DUMMY2': 6167,
    'NA_SE_IT_SWORD_SWING_HARD': 6168,
    'NA_SE_IT_DUMMY3': 6169,
    'NA_SE_IT_WALL_HIT_HARD': 6170,
    'NA_SE_IT_WALL_HIT_SOFT': 6171,
    'NA_SE_IT_STONE_HIT': 6172,
    'NA_SE_IT_WOODSTICK_BROKEN': 6173,
    'NA_SE_IT_LASH': 6174,
    'NA_SE_IT_SHIELD_POSTURE': 6175,
    'NA_SE_IT_SLING_SHOT': 6176,
    'NA_SE_IT_SLING_DRAW': 6177,
    'NA_SE_IT_SWORD_CHARGE': 6178,
    'NA_SE_IT_ROLLING_CUT': 6179,
    'NA_SE_IT_SWORD_STRIKE_HARD': 6180,
    'NA_SE_IT_SLING_REFLECT': 6181,
    'NA_SE_IT_SHIELD_REMOVE': 6182,
    'NA_SE_IT_HOOKSHOT_READY': 6183,
    'NA_SE_IT_HOOKSHOT_RECEIVE': 6184,
    'NA_SE_IT_HOOKSHOT_STICK_OBJ': 6185,
    'NA_SE_IT_SWORD_REFLECT_MG': 6186,
    'NA_SE_IT_DEKU': 6187,
    'NA_SE_IT_WALL_HIT_BUYO': 6188,
    'NA_SE_IT_SWORD_PUTAWAY_STN': 6189,
    'NA_SE_IT_ROLLING_CUT_LV1': 6190,
    'NA_SE_IT_ROLLING_CUT_LV2': 6191,
    'NA_SE_IT_BOW_FLICK': 6192,
    'NA_SE_IT_BOMBCHU_MOVE': 6193,
    'NA_SE_IT_SHIELD_CHARGE_LV1': 6194,
    'NA_SE_IT_SHIELD_CHARGE_LV2': 6195,
    'NA_SE_IT_SHIELD_CHARGE_LV3': 6196,
    'NA_SE_IT_SLING_FLICK': 6197,
    'NA_SE_IT_SWORD_STICK_STN': 6198,
    'NA_SE_IT_REFLECTION_WOOD': 6199,
    'NA_SE_IT_SHIELD_REFLECT_MG2': 6200,
    'NA_SE_IT_MAGIC_ARROW_SHOT': 6201,
    'NA_SE_IT_EXPLOSION_FRAME': 6202,
    'NA_SE_IT_EXPLOSION_ICE': 6203,
    'NA_SE_IT_EXPLOSION_LIGHT': 6204,
    'NA_SE_IT_FISHING_REEL_SLOW': 6205,
    'NA_SE_IT_FISHING_REEL_HIGH': 6206,
    'NA_SE_IT_PULL_FISHING_ROD': 6207,
    'NA_SE_IT_DM_FLYING_GOD_PASS': 6208,
    'NA_SE_IT_DM_FLYING_GOD_DASH': 6209,
    'NA_SE_IT_DM_RING_EXPLOSION': 6210,
    'NA_SE_IT_DM_RING_GATHER': 6211,
    'NA_SE_IT_INGO_HORSE_NEIGH': 6212,
    'NA_SE_IT_EARTHQUAKE': 6213,
    'NA_SE_IT_DUMMY4': 6214,
    'NA_SE_IT_KAKASHI_JUMP': 6215,
    'NA_SE_IT_FLAME': 6216,
    'NA_SE_IT_SHIELD_BEAM': 6217,
    'NA_SE_IT_FISHING_HIT': 6218,
    'NA_SE_IT_GOODS_APPEAR': 6219,
    'NA_SE_IT_MAJIN_SWORD_BROKEN': 6220,
    'NA_SE_IT_HAND_CLAP': 6221,
    'NA_SE_IT_MASTER_SWORD_SWING': 6222,
    'NA_SE_IT_DUMMY5': 6223,
    'NA_SE_EV_DOOR_OPEN': 10240,
    'NA_SE_EV_DOOR_CLOSE': 10241,
    'NA_SE_EV_EXPLOSION': 10242,
    'NA_SE_EV_HORSE_WALK': 10243,
    'NA_SE_EV_HORSE_RUN': 10244,
    'NA_SE_EV_HORSE_NEIGH': 10245,
    'NA_SE_EV_RIVER_STREAM': 10246,
    'NA_SE_EV_WATER_WALL_BIG': 10247,
    'NA_SE_EV_OUT_OF_WATER': 10248,
    'NA_SE_EV_DIVE_WATER': 10249,
    'NA_SE_EV_ROCK_SLIDE': 10250,
    'NA_SE_EV_MAGMA_LEVEL': 10251,
    'NA_SE_EV_BRIDGE_OPEN': 10252,
    'NA_SE_EV_BRIDGE_CLOSE': 10253,
    'NA_SE_EV_BRIDGE_OPEN_STOP': 10254,
    'NA_SE_EV_BRIDGE_CLOSE_STOP': 10255,
    'NA_SE_EV_WALL_BROKEN': 10256,
    'NA_SE_EV_CHICKEN_CRY_N': 10257,
    'NA_SE_EV_CHICKEN_CRY_A': 10258,
    'NA_SE_EV_CHICKEN_CRY_M': 10259,
    'NA_SE_EV_SLIDE_DOOR_OPEN': 10260,
    'NA_SE_EV_FOOT_SWITCH': 10261,
    'NA_SE_EV_HORSE_GROAN': 10262,
    'NA_SE_EV_BOMB_DROP_WATER': 10263,
    'NA_SE_EV_HORSE_JUMP': 10264,
    'NA_SE_EV_HORSE_LAND': 10265,
    'NA_SE_EV_HORSE_SLIP': 10266,
    'NA_SE_EV_FAIRY_DASH': 10267,
    'NA_SE_EV_SLIDE_DOOR_CLOSE': 10268,
    'NA_SE_EV_STONE_BOUND': 10269,
    'NA_SE_EV_STONE_STATUE_OPEN': 10270,
    'NA_SE_EV_TBOX_UNLOCK': 10271,
    'NA_SE_EV_TBOX_OPEN': 10272,
    'NA_SE_SY_TIMER': 10273,
    'NA_SE_EV_FLAME_IGNITION': 10274,
    'NA_SE_EV_SPEAR_HIT': 10275,
    'NA_SE_EV_ELEVATOR_MOVE': 10276,
    'NA_SE_EV_WARP_HOLE': 10277,
    'NA_SE_EV_LINK_WARP': 10278,
    'NA_SE_EV_PILLAR_SINK': 10279,
    'NA_SE_EV_WATER_WALL': 10280,
    'NA_SE_EV_RIVER_STREAM_S': 10281,
    'NA_SE_EV_RIVER_STREAM_F': 10282,
    'NA_SE_EV_HORSE_LAND2': 10283,
    'NA_SE_EV_HORSE_SANDDUST': 10284,
    'NA_SE_EV_DUMMY45': 10285,
    'NA_SE_EV_LIGHTNING': 10286,
    'NA_SE_EV_BOMB_BOUND': 10287,
    'NA_SE_EV_WATERDROP': 10288,
    'NA_SE_EV_TORCH': 10289,
    'NA_SE_EV_MAGMA_LEVEL_M': 10290,
    'NA_SE_EV_FIRE_PILLAR': 10291,
    'NA_SE_EV_FIRE_PLATE': 10292,
    'NA_SE_EV_BLOCK_BOUND': 10293,
    'NA_SE_EV_METALDOOR_SLIDE': 10294,
    'NA_SE_EV_METALDOOR_STOP': 10295,
    'NA_SE_EV_BLOCK_SHAKE': 10296,
    'NA_SE_EV_BOX_BREAK': 10297,
    'NA_SE_EV_HAMMER_SWITCH': 10298,
    'NA_SE_EV_MAGMA_LEVEL_L': 10299,
    'NA_SE_EV_SPEAR_FENCE': 10300,
    'NA_SE_EV_GANON_HORSE_NEIGH': 10301,
    'NA_SE_EV_GANON_HORSE_GROAN': 10302,
    'NA_SE_EV_FANTOM_WARP_S': 10303,
    'NA_SE_EV_FANTOM_WARP_L': 10304,
    'NA_SE_EV_FOUNTAIN': 10305,
    'NA_SE_EV_KID_HORSE_WALK': 10306,
    'NA_SE_EV_KID_HORSE_RUN': 10307,
    'NA_SE_EV_KID_HORSE_NEIGH': 10308,
    'NA_SE_EV_KID_HORSE_GROAN': 10309,
    'NA_SE_EV_WHITE_OUT': 10310,
    'NA_SE_EV_LIGHT_GATHER': 10311,
    'NA_SE_EV_TREE_CUT': 10312,
    'NA_SE_EV_VOLCANO': 10313,
    'NA_SE_EV_GUILLOTINE_UP': 10314,
    'NA_SE_EV_GUILLOTINE_BOUND': 10315,
    'NA_SE_EV_ROLLCUTTER_MOTOR': 10316,
    'NA_SE_EV_CHINETRAP_DOWN': 10317,
    'NA_SE_EV_PLANT_BROKEN': 10318,
    'NA_SE_EV_SHIP_BELL': 10319,
    'NA_SE_EV_FLUTTER_FLAG': 10320,
    'NA_SE_EV_TRAP_BOUND': 10321,
    'NA_SE_EV_ROCK_BROKEN': 10322,
    'NA_SE_EV_FANTOM_WARP_S2': 10323,
    'NA_SE_EV_FANTOM_WARP_L2': 10324,
    'NA_SE_EV_COFFIN_CAP_OPEN': 10325,
    'NA_SE_EV_COFFIN_CAP_BOUND': 10326,
    'NA_SE_EV_WIND_TRAP': 10327,
    'NA_SE_EV_TRAP_OBJ_SLIDE': 10328,
    'NA_SE_EV_METALDOOR_OPEN': 10329,
    'NA_SE_EV_METALDOOR_CLOSE': 10330,
    'NA_SE_EV_BURN_OUT': 10331,
    'NA_SE_EV_BLOCKSINK': 10332,
    'NA_SE_EV_CROWD': 10333,
    'NA_SE_EV_WATER_LEVEL_DOWN': 10334,
    'NA_SE_EV_NAVY_VANISH': 10335,
    'NA_SE_EV_LADDER_DOUND': 10336,
    'NA_SE_EV_WEB_VIBRATION': 10337,
    'NA_SE_EV_WEB_BROKEN': 10338,
    'NA_SE_EV_ROLL_STAND': 10339,
    'NA_SE_EV_BUYODOOR_OPEN': 10340,
    'NA_SE_EV_BUYODOOR_CLOSE': 10341,
    'NA_SE_EV_WOODDOOR_OPEN': 10342,
    'NA_SE_EV_METALGATE_OPEN': 10343,
    'NA_SE_IT_SCOOP_UP_WATER': 10344,
    'NA_SE_EV_FISH_LEAP': 10345,
    'NA_SE_EV_KAKASHI_SWING': 10346,
    'NA_SE_EV_KAKASHI_ROLL': 10347,
    'NA_SE_EV_BOTTLE_CAP_OPEN': 10348,
    'NA_SE_EV_JABJAB_BREATHE': 10349,
    'NA_SE_EV_SPIRIT_STONE': 10350,
    'NA_SE_EV_TRIFORCE_FLASH': 10351,
    'NA_SE_EV_FALL_DOWN_DIRT': 10352,
    'NA_SE_EV_NAVY_FLY': 10353,
    'NA_SE_EV_NAVY_CRASH': 10354,
    'NA_SE_EV_WOOD_HIT': 10355,
    'NA_SE_EV_SCOOPUP_WATER': 10356,
    'NA_SE_EV_DROP_FALL': 10357,
    'NA_SE_EV_WOOD_GEAR': 10358,
    'NA_SE_EV_TREE_SWING': 10359,
    'NA_SE_EV_HORSE_RUN_LEVEL': 10360,
    'NA_SE_EV_ELEVATOR_MOVE2': 10361,
    'NA_SE_EV_ELEVATOR_STOP': 10362,
    'NA_SE_EV_TRE_BOX_APPEAR': 10363,
    'NA_SE_EV_CHAIN_KEY_UNLOCK': 10364,
    'NA_SE_EV_SPINE_TRAP_MOVE': 10365,
    'NA_SE_EV_HEALING': 10366,
    'NA_SE_EV_GREAT_FAIRY_APPEAR': 10367,
    'NA_SE_EV_GREAT_FAIRY_VANISH': 10368,
    'NA_SE_EV_RED_EYE': 10369,
    'NA_SE_EV_ROLL_STAND_2': 10370,
    'NA_SE_EV_WALL_SLIDE': 10371,
    'NA_SE_EV_TRE_BOX_FLASH': 10372,
    'NA_SE_EV_WINDMILL_LEVEL': 10373,
    'NA_SE_EV_GOTO_HEAVEN': 10374,
    'NA_SE_EV_POT_BROKEN': 10375,
    'NA_SE_PL_PUT_DOWN_POT': 10376,
    'NA_SE_EV_DIVE_INTO_WATER': 10377,
    'NA_SE_EV_JUMP_OUT_WATER': 10378,
    'NA_SE_EV_GOD_FLYING': 10379,
    'NA_SE_EV_TRIFORCE': 10380,
    'NA_SE_EV_AURORA': 10381,
    'NA_SE_EV_DEKU_DEATH': 10382,
    'NA_SE_EV_BUYOSTAND_RISING': 10383,
    'NA_SE_EV_BUYOSTAND_FALL': 10384,
    'NA_SE_EV_BUYOSHUTTER_OPEN': 10385,
    'NA_SE_EV_BUYOSHUTTER_CLOSE': 10386,
    'NA_SE_EV_STONEDOOR_STOP': 10387,
    'NA_SE_EV_S_STONE_REVIVAL': 10388,
    'NA_SE_EV_MEDAL_APPEAR_S': 10389,
    'NA_SE_EV_HUMAN_BOUND': 10390,
    'NA_SE_EV_MEDAL_APPEAR_L': 10391,
    'NA_SE_EV_EARTHQUAKE': 10392,
    'NA_SE_EV_SHUT_BY_CRYSTAL': 10393,
    'NA_SE_EV_GOD_LIGHTBALL_2': 10394,
    'NA_SE_EV_RUN_AROUND': 10395,
    'NA_SE_EV_CONSENTRATION': 10396,
    'NA_SE_EV_TIMETRIP_LIGHT': 10397,
    'NA_SE_EV_BUYOSTAND_STOP_A': 10398,
    'NA_SE_EV_BUYOSTAND_STOP_U': 10399,
    'NA_SE_EV_OBJECT_FALL': 10400,
    'NA_SE_EV_JUMP_CONC': 10401,
    'NA_SE_EV_ICE_MELT': 10402,
    'NA_SE_EV_FIRE_PILLAR_S': 10403,
    'NA_SE_EV_BLOCK_RISING': 10404,
    'NA_SE_EV_NABALL_VANISH': 10405,
    'NA_SE_EV_SARIA_MELODY': 10406,
    'NA_SE_EV_LINK_WARP_OUT': 10407,
    'NA_SE_EV_FIATY_HEAL': 10408,
    'NA_SE_EV_CHAIN_KEY_UNLOCK_B': 10409,
    'NA_SE_EV_WOODBOX_BREAK': 10410,
    'NA_SE_EV_PUT_DOWN_WOODBOX': 10411,
    'NA_SE_EV_LAND_DIRT': 10412,
    'NA_SE_EV_FLOOR_ROLLING': 10413,
    'NA_SE_EV_DOG_CRY_EVENING': 10414,
    'NA_SE_EV_JABJAB_HICCUP': 10415,
    'NA_SE_EV_NALE_MAGIC': 10416,
    'NA_SE_EV_FROG_JUMP': 10417,
    'NA_SE_EV_ICE_FREEZE': 10418,
    'NA_SE_EV_BURNING': 10419,
    'NA_SE_EV_WOODPLATE_BOUND': 10420,
    'NA_SE_EV_GORON_WATER_DROP': 10421,
    'NA_SE_EV_JABJAB_GROAN': 10422,
    'NA_SE_EV_DARUMA_VANISH': 10423,
    'NA_SE_EV_BIGBALL_ROLL': 10424,
    'NA_SE_EV_ELEVATOR_MOVE3': 10425,
    'NA_SE_EV_DIAMOND_SWITCH': 10426,
    'NA_SE_EV_FLAME_OF_FIRE': 10427,
    'NA_SE_EV_RAINBOW_SHOWER': 10428,
    'NA_SE_EV_FLYING_AIR': 10429,
    'NA_SE_EV_PASS_AIR': 10430,
    'NA_SE_EV_COME_UP_DEKU_JR': 10431,
    'NA_SE_EV_SAND_STORM': 10432,
    'NA_SE_EV_TRIFORCE_MARK': 10433,
    'NA_SE_EV_GRAVE_EXPLOSION': 10434,
    'NA_SE_EV_LURE_MOVE_W': 10435,
    'NA_SE_EV_POT_MOVE_START': 10436,
    'NA_SE_EV_DIVE_INTO_WATER_L': 10437,
    'NA_SE_EV_OUT_OF_WATER_L': 10438,
    'NA_SE_EV_GANON_MANTLE': 10439,
    'NA_SE_EV_DIG_UP': 10440,
    'NA_SE_EV_WOOD_BOUND': 10441,
    'NA_SE_EV_WATER_BUBBLE': 10442,
    'NA_SE_EV_ICE_BROKEN': 10443,
    'NA_SE_EV_FROG_GROW_UP': 10444,
    'NA_SE_EV_WATER_CONVECTION': 10445,
    'NA_SE_EV_GROUND_GATE_OPEN': 10446,
    'NA_SE_EV_FACE_BREAKDOWN': 10447,
    'NA_SE_EV_FACE_EXPLOSION': 10448,
    'NA_SE_EV_FACE_CRUMBLE_SLOW': 10449,
    'NA_SE_EV_ROUND_TRAP_MOVE': 10450,
    'NA_SE_EV_HIT_SOUND': 10451,
    'NA_SE_EV_ICE_SWING': 10452,
    'NA_SE_EV_DOWN_TO_GROUND': 10453,
    'NA_SE_EV_KENJA_ENVIROMENT_0': 10454,
    'NA_SE_EV_KENJA_ENVIROMENT_1': 10455,
    'NA_SE_EV_SMALL_DOG_BARK': 10456,
    'NA_SE_EV_ZELDA_POWER': 10457,
    'NA_SE_EV_RAIN': 10458,
    'NA_SE_EV_IRON_DOOR_OPEN': 10459,
    'NA_SE_EV_IRON_DOOR_CLOSE': 10460,
    'NA_SE_EV_WHIRLPOOL': 10461,
    'NA_SE_EV_TOWER_PARTS_BROKEN': 10462,
    'NA_SE_EV_COW_CRY': 10463,
    'NA_SE_EV_METAL_BOX_BOUND': 10464,
    'NA_SE_EV_ELECTRIC_EXPLOSION': 10465,
    'NA_SE_EV_HEAVY_THROW': 10466,
    'NA_SE_EV_FROG_CRY_0': 10467,
    'NA_SE_EV_FROG_CRY_1': 10468,
    'NA_SE_EV_COW_CRY_LV': 10469,
    'NA_SE_EV_RONRON_DOOR_CLOSE': 10470,
    'NA_SE_EV_BUTTERFRY_TO_FAIRY': 10471,
    'NA_SE_EV_FIVE_COUNT_LUPY': 10472,
    'NA_SE_EV_STONE_GROW_UP': 10473,
    'NA_SE_EV_STONE_LAUNCH': 10474,
    'NA_SE_EV_STONE_ROLLING': 10475,
    'NA_SE_EV_TOGE_STICK_ROLLING': 10476,
    'NA_SE_EV_TOWER_ENERGY': 10477,
    'NA_SE_EV_TOWER_BARRIER': 10478,
    'NA_SE_EV_CHIBI_WALK': 10479,
    'NA_SE_EV_KNIGHT_WALK': 10480,
    'NA_SE_EV_PILLAR_MOVE_STOP': 10481,
    'NA_SE_EV_ERUPTION_CLOUD': 10482,
    'NA_SE_EV_LINK_WARP_OUT_LV': 10483,
    'NA_SE_EV_LINK_WARP_IN': 10484,
    'NA_SE_EV_OCARINA_BMELO_0': 10485,
    'NA_SE_EV_OCARINA_BMELO_1': 10486,
    'NA_SE_EV_EXPLOSION_FOR_RENZOKU': 10487,
    'NA_SE_EN_DODO_J_WALK': 14336,
    'NA_SE_EN_DODO_J_CRY': 14337,
    'NA_SE_EN_DODO_J_FIRE': 14338,
    'NA_SE_EN_DODO_J_DAMAGE': 14339,
    'NA_SE_EN_DODO_J_DEAD': 14340,
    'NA_SE_EN_DODO_K_CRY': 14341,
    'NA_SE_EN_DODO_K_DAMAGE': 14342,
    'NA_SE_EN_DODO_K_DEAD': 14343,
    'NA_SE_EN_DODO_K_WALK': 14344,
    'NA_SE_EN_DODO_K_FIRE': 14345,
    'NA_SE_EN_GOMA_WALK': 14346,
    'NA_SE_EN_GOMA_HIGH': 14347,
    'NA_SE_EN_GOMA_CLIM': 14348,
    'NA_SE_EN_GOMA_DOWN': 14349,
    'NA_SE_EN_GOMA_CRY1': 14350,
    'NA_SE_EN_GOMA_CRY2': 14351,
    'NA_SE_EN_GOMA_DAM1': 14352,
    'NA_SE_EN_GOMA_DAM2': 14353,
    'NA_SE_EN_GOMA_DEAD': 14354,
    'NA_SE_EN_GOMA_UNARI': 14355,
    'NA_SE_EN_GOMA_BJR_EGG1': 14356,
    'NA_SE_EN_GOMA_BJR_EGG2': 14357,
    'NA_SE_EN_GOMA_BJR_WALK': 14358,
    'NA_SE_EN_GOMA_BJR_CRY': 14359,
    'NA_SE_EN_GOMA_BJR_DAM1': 14360,
    'NA_SE_EN_GOMA_BJR_DAM2': 14361,
    'NA_SE_EN_GOMA_BJR_DEAD': 14362,
    'NA_SE_EN_GOMA_DEMO_EYE': 14363,
    'NA_SE_EN_GOMA_LAST': 14364,
    'NA_SE_EN_GOMA_UNARI2': 14365,
    'NA_SE_EN_GOMA_FAINT': 14366,
    'NA_SE_EN_GOMA_BJR_FREEZE': 14367,
    'NA_SE_EN_DODO_M_CRY': 14368,
    'NA_SE_EN_DODO_M_DEAD': 14369,
    'NA_SE_EN_DODO_M_MOVE': 14370,
    'NA_SE_EN_DODO_M_DOWN': 14371,
    'NA_SE_EN_DODO_M_UP': 14372,
    'NA_SE_EN_GANON_THROW_MASIC': 14373,
    'NA_SE_EN_DODO_M_EAT': 14374,
    'NA_SE_EN_GANON_DD_THUNDER': 14375,
    'NA_SE_EN_RIZA_ONGND': 14376,
    'NA_SE_EN_RIZA_CRY': 14377,
    'NA_SE_EN_RIZA_ATTACK': 14378,
    'NA_SE_EN_RIZA_DAMAGE': 14379,
    'NA_SE_EN_RIZA_WARAU': 14380,
    'NA_SE_EN_RIZA_DEAD': 14381,
    'NA_SE_EN_RIZA_WALK': 14382,
    'NA_SE_EN_RIZA_JUMP': 14383,
    'NA_SE_EN_STALKID_WALK': 14384,
    'NA_SE_EN_STALKID_ATTACK': 14385,
    'NA_SE_EN_STALKID_DAMAGE': 14386,
    'NA_SE_EN_STALKID_DEAD': 14387,
    'NA_SE_EN_FLOORMASTER_SLIDING': 14388,
    'NA_SE_EN_TEKU_WALK_WATER': 14389,
    'NA_SE_EN_LIGHT_ARROW_HIT': 14390,
    'NA_SE_EN_TUBOOCK_FLY': 14391,
    'NA_SE_EN_STAL_WARAU': 14392,
    'NA_SE_EN_STAL_SAKEBI': 14393,
    'NA_SE_EN_STAL_DAMAGE': 14394,
    'NA_SE_EN_STAL_DEAD': 14395,
    'NA_SE_EN_WOLFOS_APPEAR': 14396,
    'NA_SE_EN_STAL_WALK': 14397,
    'NA_SE_EN_WOLFOS_CRY': 14398,
    'NA_SE_EN_WOLFOS_ATTACK': 14399,
    'NA_SE_EN_FFLY_ATTACK': 14400,
    'NA_SE_EN_FFLY_FLY': 14401,
    'NA_SE_EN_FFLY_DEAD': 14402,
    'NA_SE_EN_WOLFOS_DAMAGE': 14403,
    'NA_SE_EN_AMOS_WALK': 14404,
    'NA_SE_EN_AMOS_WAVE': 14405,
    'NA_SE_EN_AMOS_DEAD': 14406,
    'NA_SE_EN_AMOS_DAMAGE': 14407,
    'NA_SE_EN_AMOS_VOICE': 14408,
    'NA_SE_EN_SHELL_MOUTH': 14409,
    'NA_SE_EN_SHELL_DEAD': 14410,
    'NA_SE_EN_WOLFOS_DEAD': 14411,
    'NA_SE_EN_DODO_K_COLI': 14412,
    'NA_SE_EN_DODO_K_COLI2': 14413,
    'NA_SE_EN_DODO_K_ROLL': 14414,
    'NA_SE_EN_DODO_K_BREATH': 14415,
    'NA_SE_EN_DODO_K_DRINK': 14416,
    'NA_SE_EN_DODO_K_DOWN': 14417,
    'NA_SE_EN_DODO_K_OTAKEBI': 14418,
    'NA_SE_EN_DODO_K_END': 14419,
    'NA_SE_EN_DODO_K_LAST': 14420,
    'NA_SE_EN_DODO_K_LAVA': 14421,
    'NA_SE_EN_GANON_FLOAT': 14422,
    'NA_SE_EN_GANON_DARKWAVE_M': 14423,
    'NA_SE_EN_DODO_J_BREATH': 14424,
    'NA_SE_EN_DODO_J_TAIL': 14425,
    'NA_SE_EN_WOLFOS_WALK': 14426,
    'NA_SE_EN_DODO_J_EAT': 14427,
    'NA_SE_EN_DEKU_MOUTH': 14428,
    'NA_SE_EN_DEKU_ATTACK': 14429,
    'NA_SE_EN_DEKU_DAMAGE': 14430,
    'NA_SE_EN_DEKU_DEAD': 14431,
    'NA_SE_EN_DEKU_JR_MOUTH': 14432,
    'NA_SE_EN_DEKU_JR_ATTACK': 14433,
    'NA_SE_EN_DEKU_JR_DEAD': 14434,
    'NA_SE_EN_DEKU_SCRAPE': 14435,
    'NA_SE_EN_TAIL_FLY': 14436,
    'NA_SE_EN_TAIL_CRY': 14437,
    'NA_SE_EN_TAIL_DEAD': 14438,
    'NA_SE_EN_GANON_SPARK': 14439,
    'NA_SE_EN_STALTU_DOWN': 14440,
    'NA_SE_EN_STALTU_UP': 14441,
    'NA_SE_EN_STALTU_LAUGH': 14442,
    'NA_SE_EN_STALTU_DAMAGE': 14443,
    'NA_SE_EN_STAL_JUMP': 14444,
    'NA_SE_EN_TEKU_DAMAGE': 14445,
    'NA_SE_EN_TEKU_DEAD': 14446,
    'NA_SE_EN_TEKU_WALK': 14447,
    'NA_SE_EN_PO_KANTERA': 14448,
    'NA_SE_EN_PO_FLY': 14449,
    'NA_SE_EN_PO_AWAY': 14450,
    'NA_SE_EN_PO_APPEAR': 14451,
    'NA_SE_EN_PO_DISAPPEAR': 14452,
    'NA_SE_EN_PO_DAMAGE': 14453,
    'NA_SE_EN_PO_DEAD': 14454,
    'NA_SE_EN_PO_DEAD2': 14455,
    'NA_SE_EN_EXTINCT': 14456,
    'NA_SE_EN_GOLON_LAND_BIG': 14457,
    'NA_SE_EN_RIZA_DOWN': 14458,
    'NA_SE_EN_DODO_M_GND': 14459,
    'NA_SE_EN_NUTS_UP': 14460,
    'NA_SE_EN_NUTS_DOWN': 14461,
    'NA_SE_EN_NUTS_THROW': 14462,
    'NA_SE_EN_NUTS_WALK': 14463,
    'NA_SE_EN_NUTS_DAMAGE': 14464,
    'NA_SE_EN_NUTS_DEAD': 14465,
    'NA_SE_EN_NUTS_FAINT': 14466,
    'NA_SE_EN_PO_BIG_GET': 14467,
    'NA_SE_EN_STALTU_ROLL': 14468,
    'NA_SE_EN_STALWALL_DEAD': 14469,
    'NA_SE_EN_PO_SISTER_DEAD': 14470,
    'NA_SE_EN_BARI_SPLIT': 14471,
    'NA_SE_EN_TEKU_REVERSE': 14472,
    'NA_SE_EN_VALVAISA_LAND2': 14473,
    'NA_SE_EN_TEKU_LAND_WATER': 14474,
    'NA_SE_EN_LAST_DAMAGE': 14475,
    'NA_SE_EN_STALWALL_ROLL': 14476,
    'NA_SE_EN_STALWALL_DASH': 14477,
    'NA_SE_EN_TEKU_JUMP_WATER': 14478,
    'NA_SE_EN_TEKU_LAND_WATER2': 14479,
    'NA_SE_EN_FALL_AIM': 14480,
    'NA_SE_EN_FALL_UP': 14481,
    'NA_SE_EN_FALL_CATCH': 14482,
    'NA_SE_EN_FALL_LAND': 14483,
    'NA_SE_EN_FALL_WALK': 14484,
    'NA_SE_EN_FALL_DAMAGE': 14485,
    'NA_SE_EN_FALL_DEAD': 14486,
    'NA_SE_EN_KAICHO_FLUTTER': 14487,
    'NA_SE_EN_BIRI_FLY': 14488,
    'NA_SE_EN_BIRI_JUMP': 14489,
    'NA_SE_EN_BIRI_SPARK': 14490,
    'NA_SE_EN_BIRI_DEAD': 14491,
    'NA_SE_EN_BIRI_BUBLE': 14492,
    'NA_SE_EN_BARI_ROLL': 14493,
    'NA_SE_EN_GOMA_JR_FREEZE': 14494,
    'NA_SE_EN_BARI_DEAD': 14495,
    'NA_SE_EN_GANON_FIRE': 14496,
    'NA_SE_EN_FANTOM_TRANSFORM': 14497,
    'NA_SE_EN_FANTOM_THUNDER': 14498,
    'NA_SE_EN_FANTOM_SPARK': 14499,
    'NA_SE_EN_FANTOM_FLOAT': 14500,
    'NA_SE_EN_FANTOM_MASIC1': 14501,
    'NA_SE_EN_FANTOM_MASIC2': 14502,
    'NA_SE_EN_FANTOM_FIRE': 14503,
    'NA_SE_EN_FANTOM_HIT_THUNDER': 14504,
    'NA_SE_EN_FANTOM_ATTACK': 14505,
    'NA_SE_EN_FANTOM_STICK': 14506,
    'NA_SE_EN_FANTOM_EYE': 14507,
    'NA_SE_EN_FANTOM_LAST': 14508,
    'NA_SE_EN_FANTOM_THUNDER_GND': 14509,
    'NA_SE_EN_FANTOM_DAMAGE': 14510,
    'NA_SE_EN_FANTOM_DEAD': 14511,
    'NA_SE_EN_FANTOM_LAUGH': 14512,
    'NA_SE_EN_FANTOM_DAMAGE2': 14513,
    'NA_SE_EN_FANTOM_VOICE': 14514,
    'NA_SE_EN_KAICHO_DAMAGE': 14515,
    'NA_SE_EN_GANON_ATTACK_DEMO': 14516,
    'NA_SE_EN_GANON_FIRE_DEMO': 14517,
    'NA_SE_EN_KAICHO_CRY': 14518,
    'NA_SE_EN_KAICHO_ATTACK': 14519,
    'NA_SE_EN_MORIBLIN_WALK': 14520,
    'NA_SE_EN_MORIBLIN_SLIDE': 14521,
    'NA_SE_EN_MORIBLIN_ATTACK': 14522,
    'NA_SE_EN_MORIBLIN_VOICE': 14523,
    'NA_SE_EN_MORIBLIN_SPEAR_AT': 14524,
    'NA_SE_EN_MORIBLIN_SPEAR_NORM': 14525,
    'NA_SE_EN_MORIBLIN_DEAD': 14526,
    'NA_SE_EN_MORIBLIN_DASH': 14527,
    'NA_SE_EN_OCTAROCK_ROCK': 14528,
    'NA_SE_EN_OCTAROCK_FLOAT': 14529,
    'NA_SE_EN_OCTAROCK_JUMP': 14530,
    'NA_SE_EN_OCTAROCK_LAND': 14531,
    'NA_SE_EN_OCTAROCK_SINK': 14532,
    'NA_SE_EN_OCTAROCK_BUBLE': 14533,
    'NA_SE_EN_OCTAROCK_DEAD1': 14534,
    'NA_SE_EN_OCTAROCK_DEAD2': 14535,
    'NA_SE_EN_BUBLE_WING': 14536,
    'NA_SE_EN_BUBLE_MOUTH': 14537,
    'NA_SE_EN_BUBLE_LAUGH': 14538,
    'NA_SE_EN_BUBLE_BITE': 14539,
    'NA_SE_EN_BUBLE_UP': 14540,
    'NA_SE_EN_BUBLE_DOWN': 14541,
    'NA_SE_EN_BUBLE_DEAD': 14542,
    'NA_SE_EN_BUBLEFALL_FIRE': 14543,
    'NA_SE_EN_VALVAISA_APPEAR': 14544,
    'NA_SE_EN_VALVAISA_ROAR': 14545,
    'NA_SE_EN_VALVAISA_MAHI1': 14546,
    'NA_SE_EN_VALVAISA_MAHI2': 14547,
    'NA_SE_EN_VALVAISA_KNOCKOUT': 14548,
    'NA_SE_EN_VALVAISA_DAMAGE1': 14549,
    'NA_SE_EN_VALVAISA_DAMAGE2': 14550,
    'NA_SE_EN_VALVAISA_ROCK': 14551,
    'NA_SE_EN_VALVAISA_SW_NAIL': 14552,
    'NA_SE_EN_VALVAISA_DEAD': 14553,
    'NA_SE_EN_VALVAISA_BURN': 14554,
    'NA_SE_EN_VALVAISA_FIRE': 14555,
    'NA_SE_EN_BARI_DAMAGE': 14556,
    'NA_SE_EN_MOFER_CORE_LAND': 14557,
    'NA_SE_EN_MOFER_CORE_MOVE_WT': 14558,
    'NA_SE_EN_MOFER_CORE_SMJUMP': 14559,
    'NA_SE_EN_MONBLIN_GNDWAVE': 14560,
    'NA_SE_EN_MONBLIN_HAM_DOWN': 14561,
    'NA_SE_EN_MONBLIN_HAM_UP': 14562,
    'NA_SE_EN_BUBLE_DAMAGE': 14563,
    'NA_SE_EN_REDEAD_CRY': 14564,
    'NA_SE_EN_REDEAD_AIM': 14565,
    'NA_SE_EN_REDEAD_DAMAGE': 14566,
    'NA_SE_EN_REDEAD_DEAD': 14567,
    'NA_SE_EN_REDEAD_ATTACK': 14568,
    'NA_SE_EN_NYU_MOVE': 14569,
    'NA_SE_EN_NYU_HIT_STOP': 14570,
    'NA_SE_EN_KAICHO_DEAD': 14571,
    'NA_SE_EN_PO_LAUGH': 14572,
    'NA_SE_EN_PO_CRY': 14573,
    'NA_SE_EN_PO_ROLL': 14574,
    'NA_SE_EN_PO_LAUGH2': 14575,
    'NA_SE_EN_MOFER_APPEAR': 14576,
    'NA_SE_EN_MOFER_ATTACK': 14577,
    'NA_SE_EN_MOFER_WAVE': 14578,
    'NA_SE_EN_MOFER_CATCH': 14579,
    'NA_SE_EN_MOFER_CUT': 14580,
    'NA_SE_EN_MOFER_MOVE_DEMO': 14581,
    'NA_SE_EN_MOFER_BUBLE_DEMO': 14582,
    'NA_SE_EN_MOFER_CORE_JUMP': 14583,
    'NA_SE_EN_MOFER_DEAD': 14584,
    'NA_SE_EN_MOFER_LASTVOICE': 14585,
    'NA_SE_EN_MOFER_CORE_ROLL': 14586,
    'NA_SE_EN_MOFER_CORE_FLY': 14587,
    'NA_SE_EN_GOLON_WAKE_UP': 14588,
    'NA_SE_EN_GOLON_SIT_DOWN': 14589,
    'NA_SE_EN_CHICKEN_FLUTTER': 14590,
    'NA_SE_EN_DEKU_WAKEUP': 14591,
    'NA_SE_EN_DEADHAND_BITE': 14592,
    'NA_SE_EN_DEADHAND_WALK': 14593,
    'NA_SE_EN_DEADHAND_GRIP': 14594,
    'NA_SE_EN_DEADHAND_HAND_AT': 14595,
    'NA_SE_EN_DAIOCTA_MAHI': 14596,
    'NA_SE_EN_DAIOCTA_SPLASH': 14597,
    'NA_SE_EN_DAIOCTA_VOICE': 14598,
    'NA_SE_EN_DAIOCTA_DAMAGE': 14599,
    'NA_SE_EN_DAIOCTA_SINK': 14600,
    'NA_SE_EN_DAIOCTA_DEAD': 14601,
    'NA_SE_EN_DAIOCTA_DEAD2': 14602,
    'NA_SE_EN_GANON_HIT_THUNDER': 14603,
    'NA_SE_EN_TWINROBA_APPEAR_MS': 14604,
    'NA_SE_EN_TWINROBA_TRANSFORM': 14605,
    'NA_SE_EN_TWINROBA_MS_FIRE': 14606,
    'NA_SE_EN_TWINROBA_FIRE_EXP': 14607,
    'NA_SE_EN_TWINROBA_POWERUP': 14608,
    'NA_SE_EN_TWINROBA_SHOOT_FREEZE': 14609,
    'NA_SE_EN_TWINROBA_MS_FREEZE': 14610,
    'NA_SE_EN_TWINROBA_MASIC_SET': 14611,
    'NA_SE_EN_TWINROBA_CUTBODY': 14612,
    'NA_SE_EN_GANON_HIT_GND_IMP': 14613,
    'NA_SE_EN_TWINROBA_DAMAGE_VOICE': 14614,
    'NA_SE_EN_TWINROBA_REFL_FIRE': 14615,
    'NA_SE_EN_TWINROBA_REFL_FREEZE': 14616,
    'NA_SE_EN_GANON_CUTBODY': 14617,
    'NA_SE_EN_TWINROBA_YOUNG_DAMAGE': 14618,
    'NA_SE_EN_TWINROBA_YOUNG_DEAD': 14619,
    'NA_SE_EN_GOLON_EYE_BIG': 14620,
    'NA_SE_EN_GOLON_GOOD_BIG': 14621,
    'NA_SE_EN_TWINROBA_FB_FLY': 14622,
    'NA_SE_EN_TWINROBA_FLY': 14623,
    'NA_SE_EN_TWINROBA_UNARI': 14624,
    'NA_SE_EN_TWINROBA_ROLL': 14625,
    'NA_SE_EN_TWINROBA_SHOOT_FIRE': 14626,
    'NA_SE_EN_TWINROBA_THROW_MASIC': 14627,
    'NA_SE_EN_DARUNIA_HIT_BREAST': 14628,
    'NA_SE_EN_DARUNIA_HIT_LINK': 14629,
    'NA_SE_EN_OWL_FLUTTER': 14630,
    'NA_SE_EN_VALVAISA_LAND': 14631,
    'NA_SE_EN_IRONNACK_WALK': 14632,
    'NA_SE_EN_IRONNACK_SWING_AXE': 14633,
    'NA_SE_EN_IRONNACK_ARMOR_DEMO': 14634,
    'NA_SE_EN_IRONNACK_STAGGER_DEMO': 14635,
    'NA_SE_EN_IRONNACK_ARMOR_OFF_DEMO': 14636,
    'NA_SE_EN_IRONNACK_ARMOR_LAND1_DEMO': 14637,
    'NA_SE_EN_IRONNACK_ARMOR_LAND2_DEMO': 14638,
    'NA_SE_EN_IRONNACK_ARMOR_LAND3_DEMO': 14639,
    'NA_SE_EN_FLOORMASTER_ATTACK': 14640,
    'NA_SE_EN_FLOORMASTER_SM_WALK': 14641,
    'NA_SE_EN_FLOORMASTER_SM_DEAD': 14642,
    'NA_SE_EN_FLOORMASTER_RESTORE': 14643,
    'NA_SE_EN_FLOORMASTER_EXPAND': 14644,
    'NA_SE_EN_FLOORMASTER_SPLIT': 14645,
    'NA_SE_EN_FLOORMASTER_SM_STICK': 14646,
    'NA_SE_EN_FLOORMASTER_SM_LAND': 14647,
    'NA_SE_EN_IRONNACK_WAVE_DEMO': 14648,
    'NA_SE_EN_IRONNACK_FINGER_DEMO': 14649,
    'NA_SE_EN_IRONNACK_ARMOR_HIT': 14650,
    'NA_SE_EN_NUTS_CUTBODY': 14651,
    'NA_SE_EN_BALINADE_LEVEL': 14652,
    'NA_SE_EN_BALINADE_DAMAGE': 14653,
    'NA_SE_EN_BALINADE_FAINT': 14654,
    'NA_SE_EN_BALINADE_BREAK': 14655,
    'NA_SE_EN_BALINADE_DEAD': 14656,
    'NA_SE_EN_BALINADE_STICK': 14657,
    'NA_SE_EN_BALINADE_THUNDER': 14658,
    'NA_SE_EN_BALINADE_BL_SPARK': 14659,
    'NA_SE_EN_BALINADE_BL_DEAD': 14660,
    'NA_SE_EN_BALINADE_BREAK2': 14661,
    'NA_SE_EN_BALINADE_HIT_RINK': 14662,
    'NA_SE_EN_GANON_WAVE_GND': 14663,
    'NA_SE_EN_AWA_BOUND': 14664,
    'NA_SE_EN_AWA_BREAK': 14665,
    'NA_SE_EN_BROB_WAVE': 14666,
    'NA_SE_EN_NYU_DEAD': 14667,
    'NA_SE_EN_EIER_DAMAGE': 14668,
    'NA_SE_EN_EIER_DEAD': 14669,
    'NA_SE_EN_EIER_FLUTTER': 14670,
    'NA_SE_EN_EIER_FLY': 14671,
    'NA_SE_EN_SHADEST_TAIKO_LOW': 14672,
    'NA_SE_EN_SHADEST_TAIKO_HIGH': 14673,
    'NA_SE_EN_SHADEST_CLAP': 14674,
    'NA_SE_EN_SHADEST_FLY_ATTACK': 14675,
    'NA_SE_EN_PIHAT_UP': 14676,
    'NA_SE_EN_PIHAT_FLY': 14677,
    'NA_SE_EN_PIHAT_DAMAGE': 14678,
    'NA_SE_EN_PIHAT_LAND': 14679,
    'NA_SE_EN_BALINADE_HAND_DOWN': 14680,
    'NA_SE_EN_BALINADE_HAND_UP': 14681,
    'NA_SE_EN_BALINADE_HAND_DAMAGE': 14682,
    'NA_SE_EN_BALINADE_HAND_DEAD': 14683,
    'NA_SE_EN_GOMA_JR_WALK': 14684,
    'NA_SE_EN_GOMA_JR_CRY': 14685,
    'NA_SE_EN_GOMA_JR_DAM1': 14686,
    'NA_SE_EN_GOMA_JR_DAM2': 14687,
    'NA_SE_EN_GOMA_JR_DEAD': 14688,
    'NA_SE_EN_GOMA_EGG1': 14689,
    'NA_SE_EN_GOMA_EGG2': 14690,
    'NA_SE_EN_GANON_BODY_SPARK': 14691,
    'NA_SE_EN_SHADEST_HAND_WAVE': 14692,
    'NA_SE_EN_SHADEST_CATCH': 14693,
    'NA_SE_EN_SHADEST_LAND': 14694,
    'NA_SE_EN_SHADEST_HAND_FLY': 14695,
    'NA_SE_EN_SHADEST_SHAKEHAND': 14696,
    'NA_SE_EN_SHADEST_DAMAGE': 14697,
    'NA_SE_EN_SHADEST_DAMAGE_HAND': 14698,
    'NA_SE_EN_SHADEST_DISAPPEAR': 14699,
    'NA_SE_EN_GANON_CHARGE_MASIC': 14700,
    'NA_SE_EN_GANON_THROW_BIG': 14701,
    'NA_SE_EN_SHADEST_FREEZE': 14702,
    'NA_SE_EN_SHADEST_DEAD': 14703,
    'NA_SE_EN_BIMOS_ROLL_HEAD': 14704,
    'NA_SE_EN_BIMOS_LAZER': 14705,
    'NA_SE_EN_BIMOS_LAZER_GND': 14706,
    'NA_SE_EN_BIMOS_AIM': 14707,
    'NA_SE_EN_BUBLEWALK_WALK': 14708,
    'NA_SE_EN_BUBLEWALK_AIM': 14709,
    'NA_SE_EN_BUBLEWALK_REVERSE': 14710,
    'NA_SE_EN_BUBLEWALK_DAMAGE': 14711,
    'NA_SE_EN_BUBLEWALK_DEAD': 14712,
    'NA_SE_EN_YUKABYUN_FLY': 14713,
    'NA_SE_EN_FLAME_DAMAGE': 14714,
    'NA_SE_EN_TWINROBA_FLY_DEMO': 14715,
    'NA_SE_EN_FLAME_KICK': 14716,
    'NA_SE_EN_FLAME_RUN': 14717,
    'NA_SE_EN_FLAME_ROLL': 14718,
    'NA_SE_EN_FLAME_MAN_RUN': 14719,
    'NA_SE_EN_FLAME_MAN_DAMAGE': 14720,
    'NA_SE_EN_FLAME_LAUGH': 14721,
    'NA_SE_EN_FLAME_MAN_SLIDE': 14722,
    'NA_SE_EN_FLAME_FIRE_ATTACK': 14723,
    'NA_SE_EN_PIHAT_SM_FLY': 14724,
    'NA_SE_EN_PIHAT_SM_DEAD': 14725,
    'NA_SE_EN_RIVA_APPEAR': 14726,
    'NA_SE_EN_AKINDONUTS_HIDE': 14727,
    'NA_SE_EN_RIVA_DAMAGE': 14728,
    'NA_SE_EN_RIVA_DEAD': 14729,
    'NA_SE_EN_RIVA_MOVE': 14730,
    'NA_SE_EN_FLAME_MAN_SURP': 14731,
    'NA_SE_EN_SHADEST_LAST': 14732,
    'NA_SE_EN_SHADEST_MOVE': 14733,
    'NA_SE_EN_SHADEST_PRAY': 14734,
    'NA_SE_EN_MGANON_ROAR': 14735,
    'NA_SE_EN_LIKE_WALK': 14736,
    'NA_SE_EN_LIKE_UNARI': 14737,
    'NA_SE_EN_LIKE_DRINK': 14738,
    'NA_SE_EN_LIKE_EAT': 14739,
    'NA_SE_EN_LIKE_THROW': 14740,
    'NA_SE_EN_LIKE_DAMAGE': 14741,
    'NA_SE_EN_LIKE_DEAD': 14742,
    'NA_SE_EN_MGANON_SWORD': 14743,
    'NA_SE_EN_GERUDOFT_ATTACK': 14744,
    'NA_SE_EN_GERUDOFT_DAMAGE': 14745,
    'NA_SE_EN_GERUDOFT_DEAD': 14746,
    'NA_SE_EN_MGANON_DAMAGE': 14747,
    'NA_SE_EN_ANUBIS_FIRE': 14748,
    'NA_SE_EN_ANUBIS_FIREBOMB': 14749,
    'NA_SE_EN_MGANON_DEAD1': 14750,
    'NA_SE_EN_ANUBIS_DEAD': 14751,
    'NA_SE_EN_MUSI_LAND': 14752,
    'NA_SE_EN_MGANON_DEAD2': 14753,
    'NA_SE_EN_EIER_ATTACK': 14754,
    'NA_SE_EN_EIER_CRY': 14755,
    'NA_SE_EN_FREEZAD_BREATH': 14756,
    'NA_SE_EN_FREEZAD_DAMAGE': 14757,
    'NA_SE_EN_FREEZAD_DEAD': 14758,
    'NA_SE_EN_DEADHAND_LAUGH': 14759,
    'NA_SE_EN_DEADHAND_HIDE': 14760,
    'NA_SE_EN_DEADHAND_DAMAGE': 14761,
    'NA_SE_EN_DEADHAND_HAND_DEAD': 14762,
    'NA_SE_EN_DEADHAND_DEAD': 14763,
    'NA_SE_EN_IRONNACK_BREAK_PILLAR2': 14764,
    'NA_SE_EN_IRONNACK_BREAK_PILLAR': 14765,
    'NA_SE_EN_IRONNACK_HIT_GND': 14766,
    'NA_SE_EN_MGANON_BREATH': 14767,
    'NA_SE_EN_TWINROBA_LAUGH': 14768,
    'NA_SE_EN_TWINROBA_LAUGH2': 14769,
    'NA_SE_EN_DUMMY434': 14770,
    'NA_SE_EN_TWINROBA_SHOOT_VOICE': 14771,
    'NA_SE_EN_TWINROBA_SENSE': 14772,
    'NA_SE_EN_TWINROBA_DIE': 14773,
    'NA_SE_EN_DUMMY438': 14774,
    'NA_SE_EN_TWINROBA_YOUNG_DAMAGE2': 14775,
    'NA_SE_EN_TWINROBA_YOUNG_SHOOTVC': 14776,
    'NA_SE_EN_TWINROBA_YOUNG_LAUGH': 14777,
    'NA_SE_EN_DUMMY442': 14778,
    'NA_SE_EN_TWINROBA_YOUNG_WINK': 14779,
    'NA_SE_EN_DUMMY444': 14780,
    'NA_SE_EN_DUMMY445': 14781,
    'NA_SE_EN_IRONNACK_DAMAGE': 14782,
    'NA_SE_EN_IRONNACK_DASH': 14783,
    'NA_SE_EN_IRONNACK_DEAD': 14784,
    'NA_SE_EN_IRONNACK_PULLOUT': 14785,
    'NA_SE_EN_IRONNACK_WAKEUP': 14786,
    'NA_SE_EN_DUMMY451': 14787,
    'NA_SE_EN_DUMMY452': 14788,
    'NA_SE_EN_DUMMY453': 14789,
    'NA_SE_EN_GERUDOFT_BREATH': 14790,
    'NA_SE_EN_GANON_LAUGH': 14791,
    'NA_SE_EN_GANON_VOICE_DEMO': 14792,
    'NA_SE_EN_GANON_THROW': 14793,
    'NA_SE_EN_GANON_AT_RETURN': 14794,
    'NA_SE_EN_GANON_HIT_GND': 14795,
    'NA_SE_EN_GANON_DAMAGE1': 14796,
    'NA_SE_EN_GANON_DAMAGE2': 14797,
    'NA_SE_EN_GANON_DOWN': 14798,
    'NA_SE_EN_GANON_RESTORE': 14799,
    'NA_SE_EN_GANON_DEAD': 14800,
    'NA_SE_EN_GANON_BREATH': 14801,
    'NA_SE_EN_GANON_TOKETU': 14802,
    'NA_SE_EN_GANON_CASBREAK': 14803,
    'NA_SE_EN_GANON_BIGMASIC': 14804,
    'NA_SE_EN_GANON_DARKWAVE': 14805,
    'NA_SE_EN_FANTOM_ST_LAUGH': 14806,
    'NA_SE_EN_MGANON_WALK': 14807,
    'NA_SE_EN_MGANON_STAND': 14808,
    'NA_SE_EN_MGANON_UNARI': 14809,
    'NA_SE_EN_STALGOLD_ROLL': 14810,
    'NA_SE_EN_KDOOR_WAVE': 14811,
    'NA_SE_EN_KDOOR_HIT': 14812,
    'NA_SE_EN_KDOOR_BREAK': 14813,
    'NA_SE_EN_KDOOR_HIT_GND': 14814,
    'NA_SE_EN_MGANON_SWDIMP': 14815,
    'NA_SE_EN_STALTU_WAVE': 14816,
    'NA_SE_EN_STALTU_DOWN_SET': 14817,
    'NA_SE_EN_DUMMY482': 14818,
    'NA_SE_EN_GOMA_BJR_LAND': 14819,
    'NA_SE_EN_GOMA_BJR_LAND2': 14820,
    'NA_SE_EN_GOMA_JR_LAND': 14821,
    'NA_SE_EN_GOMA_JR_LAND2': 14822,
    'NA_SE_EN_TWINROBA_FIGHT': 14823,
    'NA_SE_EN_PO_BIG_CRY': 14824,
    'NA_SE_EN_MUSI_SINK': 14825,
    'NA_SE_EN_STALGOLD_UP_CRY': 14826,
    'NA_SE_EN_GOLON_CRY': 14827,
    'NA_SE_EN_MOFER_CORE_DAMAGE': 14828,
    'NA_SE_EN_DAIOCTA_LAND_WATER': 14829,
    'NA_SE_EN_RIVA_BIG_APPEAR': 14830,
    'NA_SE_EN_MONBLIN_HAM_LAND': 14831,
    'NA_SE_EN_MUSI_WALK': 14832,
    'NA_SE_EN_MIMICK_BREATH': 14833,
    'NA_SE_EN_STALWALL_LAUGH': 14834,
    'NA_SE_SY_WIN_OPEN': 18432,
    'NA_SE_SY_WIN_CLOSE': 18433,
    'NA_SE_SY_CORRECT_CHIME': 18434,
    'NA_SE_SY_GET_RUPY': 18435,
    'NA_SE_SY_MESSAGE_WOMAN': 18436,
    'NA_SE_SY_MESSAGE_MAN': 18437,
    'NA_SE_SY_ERROR': 18438,
    'NA_SE_SY_TRE_BOX_APPEAR': 18439,
    'NA_SE_SY_DECIDE': 18440,
    'NA_SE_SY_CURSOR': 18441,
    'NA_SE_SY_CANCEL': 18442,
    'NA_SE_SY_HP_RECOVER': 18443,
    'NA_SE_SY_ATTENTION_ON': 18444,
    'NA_SE_SY_DUMMY_13': 18445,
    'NA_SE_SY_DUMMY_14': 18446,
    'NA_SE_SY_LOCK_OFF': 18447,
    'NA_SE_SY_LOCK_ON_HUMAN': 18448,
    'NA_SE_SY_DUMMY_17': 18449,
    'NA_SE_SY_DUMMY_18': 18450,
    'NA_SE_SY_CAMERA_ZOOM_UP': 18451,
    'NA_SE_SY_CAMERA_ZOOM_DOWN': 18452,
    'NA_SE_SY_DUMMY_21': 18453,
    'NA_SE_SY_DUMMY_22': 18454,
    'NA_SE_SY_ATTENTION_ON_OLD': 18455,
    'NA_SE_SY_MESSAGE_PASS': 18456,
    'NA_SE_SY_WARNING_COUNT_N': 18457,
    'NA_SE_SY_WARNING_COUNT_E': 18458,
    'NA_SE_SY_HITPOINT_ALARM': 18459,
    'NA_SE_SY_DUMMY_28': 18460,
    'NA_SE_SY_DEMO_CUT': 18461,
    'NA_SE_SY_NAVY_CALL': 18462,
    'NA_SE_SY_GAUGE_UP': 18463,
    'NA_SE_SY_DUMMY_32': 18464,
    'NA_SE_SY_DUMMY_33': 18465,
    'NA_SE_SY_DUMMY_34': 18466,
    'NA_SE_SY_PIECE_OF_HEART': 18467,
    'NA_SE_SY_GET_ITEM': 18468,
    'NA_SE_SY_WIN_SCROLL_LEFT': 18469,
    'NA_SE_SY_WIN_SCROLL_RIGHT': 18470,
    'NA_SE_SY_OCARINA_ERROR': 18471,
    'NA_SE_SY_CAMERA_ZOOM_UP_2': 18472,
    'NA_SE_SY_CAMERA_ZOOM_DOWN_2': 18473,
    'NA_SE_SY_GLASSMODE_ON': 18474,
    'NA_SE_SY_GLASSMODE_OFF': 18475,
    'NA_SE_SY_FOUND': 18476,
    'NA_SE_SY_HIT_SOUND': 18477,
    'NA_SE_SY_MESSAGE_END': 18478,
    'NA_SE_SY_RUPY_COUNT': 18479,
    'NA_SE_SY_LOCK_ON': 18480,
    'NA_SE_SY_GET_BOXITEM': 18481,
    'NA_SE_SY_WHITE_OUT_L': 18482,
    'NA_SE_SY_WHITE_OUT_S': 18483,
    'NA_SE_SY_WHITE_OUT_T': 18484,
    'NA_SE_SY_START_SHOT': 18485,
    'NA_SE_SY_METRONOME': 18486,
    'NA_SE_SY_ATTENTION_URGENCY': 18487,
    'NA_SE_SY_METRONOME_LV': 18488,
    'NA_SE_SY_FSEL_CURSOR': 18489,
    'NA_SE_SY_FSEL_DECIDE_S': 18490,
    'NA_SE_SY_FSEL_DECIDE_L': 18491,
    'NA_SE_SY_FSEL_CLOSE': 18492,
    'NA_SE_SY_FSEL_ERROR': 18493,
    'NA_SE_SY_SET_FIRE_ARROW': 18494,
    'NA_SE_SY_SET_ICE_ARROW': 18495,
    'NA_SE_SY_SET_LIGHT_ARROW': 18496,
    'NA_SE_SY_SYNTH_MAGIC_ARROW': 18497,
    'NA_SE_SY_METRONOME_2': 18498,
    'NA_SE_SY_KINSTA_MARK_APPEAR': 18499,
    'NA_SE_SY_FIVE_COUNT_LUPY': 18500,
    'NA_SE_SY_CARROT_RECOVER': 18501,
    'NA_SE_EV_FAIVE_LUPY_COUNT': 18502,
    'NA_SE_SY_DUMMY_71': 18503,
    'NA_SE_OC_OCARINA': 22528,
    'NA_SE_OC_ABYSS': 22529,
    'NA_SE_OC_DOOR_OPEN': 22530,
    'NA_SE_OC_SECRET_WARP_IN': 22531,
    'NA_SE_OC_SECRET_WARP_OUT': 22532,
    'NA_SE_OC_SECRET_HOLE_OUT': 22533,
    'NA_SE_OC_REVENGE': 22534,
    'NA_SE_OC_HINT_MOVIE': 22535,
    'NA_SE_VO_LI_SWORD_N': 26624,
    'NA_SE_VO_LI_SWORD_L': 26625,
    'NA_SE_VO_LI_LASH': 26626,
  },
  'mm': {
    'NA_SE_NONE': 0,
    'NA_SE_PL_WALK_GROUND': 2048,
    'NA_SE_PL_WALK_SAND': 2049,
    'NA_SE_PL_WALK_CONCRETE': 2050,
    'NA_SE_PL_WALK_DIRT': 2051,
    'NA_SE_PL_WALK_WATER0': 2052,
    'NA_SE_PL_WALK_WATER1': 2053,
    'NA_SE_PL_WALK_WATER2': 2054,
    'NA_SE_PL_WALK_MAGMA': 2055,
    'NA_SE_PL_WALK_GRASS': 2056,
    'NA_SE_PL_WALK_IRON': 2057,
    'NA_SE_PL_WALK_LADDER': 2058,
    'NA_SE_PL_WALK_GLASS': 2059,
    'NA_SE_PL_WALK_METAL1': 2060,
    'NA_SE_PL_WALK_SNOW': 2062,
    'NA_SE_PL_WALK_ICE': 2063,
    'NA_SE_PL_JUMP_GROUND': 2064,
    'NA_SE_PL_JUMP_SAND': 2065,
    'NA_SE_PL_JUMP_CONCRETE': 2066,
    'NA_SE_PL_JUMP_DIRT': 2067,
    'NA_SE_PL_JUMP_WATER0': 2068,
    'NA_SE_PL_JUMP_WATER1': 2069,
    'NA_SE_PL_JUMP_WATER2': 2070,
    'NA_SE_PL_JUMP_MAGMA': 2071,
    'NA_SE_PL_JUMP_GRASS': 2072,
    'NA_SE_PL_JUMP_IRON': 2073,
    'NA_SE_PL_JUMP_LADDER': 2074,
    'NA_SE_PL_JUMP_GLASS': 2075,
    'NA_SE_PL_DUMMY_28': 2076,
    'NA_SE_PL_JUMP_HEAVYBOOTS': 2077,
    'NA_SE_PL_JUMP_SNOW': 2078,
    'NA_SE_PL_JUMP_ICE': 2079,
    'NA_SE_PL_LAND_GROUND': 2080,
    'NA_SE_PL_LAND_SAND': 2081,
    'NA_SE_PL_LAND_CONCRETE': 2082,
    'NA_SE_PL_LAND_DIRT': 2083,
    'NA_SE_PL_LAND_WATER0': 2084,
    'NA_SE_PL_LAND_WATER1': 2085,
    'NA_SE_PL_LAND_WATER2': 2086,
    'NA_SE_PL_LAND_MAGMA': 2087,
    'NA_SE_PL_LAND_GRASS': 2088,
    'NA_SE_PL_LAND_IRON': 2089,
    'NA_SE_PL_LAND_LADDER': 2090,
    'NA_SE_PL_LAND_GLASS': 2091,
    'NA_SE_PL_DUMMY_44': 2092,
    'NA_SE_PL_LAND_HEAVYBOOTS': 2093,
    'NA_SE_PL_LAND_SNOW': 2094,
    'NA_SE_PL_LAND_ICE': 2095,
    'NA_SE_PL_SLIPDOWN': 2096,
    'NA_SE_PL_CLIMB_CLIFF': 2097,
    'NA_SE_PL_SIT_ON_HORSE': 2098,
    'NA_SE_PL_GET_OFF_HORSE': 2099,
    'NA_SE_PL_TAKE_OUT_SHIELD': 2100,
    'NA_SE_PL_CHANGE_ARMS': 2101,
    'NA_SE_PL_CATCH_BOOMERANG': 2102,
    'NA_SE_PL_DIVE_INTO_WATER': 2103,
    'NA_SE_PL_JUMP_OUT_WATER': 2104,
    'NA_SE_PL_SWIM': 2105,
    'NA_SE_PL_THROW': 2106,
    'NA_SE_PL_BODY_BOUND': 2107,
    'NA_SE_PL_ROLL': 2108,
    'NA_SE_PL_SKIP': 2109,
    'NA_SE_PL_BODY_HIT': 2110,
    'NA_SE_PL_DAMAGE': 2111,
    'NA_SE_PL_SLIP': 2112,
    'NA_SE_PL_SLIP_SAND': 2113,
    'NA_SE_PL_SLIP_CONCRETE': 2114,
    'NA_SE_PL_SLIP_DIRT': 2115,
    'NA_SE_PL_SLIP_WATER0': 2116,
    'NA_SE_PL_SLIP_WATER1': 2117,
    'NA_SE_PL_SLIP_WATER2': 2118,
    'NA_SE_PL_SLIP_MAGMA': 2119,
    'NA_SE_PL_SLIP_GRASS': 2120,
    'NA_SE_PL_SLIP_IRON': 2121,
    'NA_SE_PL_SLIP_LADDER': 2122,
    'NA_SE_PL_SLIP_GLASS': 2123,
    'NA_SE_PL_DUMMY76': 2124,
    'NA_SE_PL_SLIP_HEAVYBOOTS': 2125,
    'NA_SE_PL_SLIP_SNOW': 2126,
    'NA_SE_PL_SLIP_ICE': 2127,
    'NA_SE_PL_BOUND': 2128,
    'NA_SE_PL_BOUND_SAND': 2129,
    'NA_SE_PL_BOUND_CONCRETE': 2130,
    'NA_SE_PL_BOUND_DIRT': 2131,
    'NA_SE_PL_BOUND_WATER0': 2132,
    'NA_SE_PL_BOUND_WATER1': 2133,
    'NA_SE_PL_BOUND_WATER2': 2134,
    'NA_SE_PL_BOUND_MAGMA': 2135,
    'NA_SE_PL_BOUND_GRASS': 2136,
    'NA_SE_PL_BOUND_IRON': 2137,
    'NA_SE_PL_BOUND_LADDER': 2138,
    'NA_SE_PL_BOUND_WOOD': 2139,
    'NA_SE_PL_DUMMY_92': 2140,
    'NA_SE_PL_BOUND_HEAVYBOOTS': 2141,
    'NA_SE_PL_BOUND_SNOW': 2142,
    'NA_SE_PL_BOUND_ICE': 2143,
    'NA_SE_PL_BOW_DRAW': 2144,
    'NA_SE_PL_MEATL_BOOTS_JUMP': 2145,
    'NA_SE_PL_DUMMY_98': 2146,
    'NA_SE_PL_FACE_UP': 2147,
    'NA_SE_PL_DIVE_BUBBLE': 2148,
    'NA_SE_PL_MOVE_BUBBLE': 2149,
    'NA_SE_PL_METALEFFECT_KID': 2150,
    'NA_SE_PL_METALEFFECT_ADULT': 2151,
    'NA_SE_PL_SPARK': 2152,
    'NA_SE_PL_PULL_UP_PLANT': 2153,
    'NA_SE_PL_PULL_UP_ROCK': 2154,
    'NA_SE_PL_IN_BUBBLE': 2155,
    'NA_SE_PL_PULL_UP_BIGROCK': 2156,
    'NA_SE_PL_SWORD_CHARGE': 2157,
    'NA_SE_PL_FREEZE': 2158,
    'NA_SE_PL_PULL_UP_POT': 2159,
    'NA_SE_PL_KNOCK': 2160,
    'NA_SE_PL_CALM_HIT': 2161,
    'NA_SE_PL_CALM_PAT': 2162,
    'NA_SE_PL_SUBMERGE': 2163,
    'NA_SE_PL_FREEZE_S': 2164,
    'NA_SE_PL_ICE_BROKEN': 2165,
    'NA_SE_PL_SLIP_ICE_LELEL': 2166,
    'NA_SE_PL_PUT_OUT_ITEM': 2167,
    'NA_SE_PL_PULL_UP_WOODBOX': 2168,
    'NA_SE_PL_MAGIC_FIRE': 2169,
    'NA_SE_PL_MAGIC_WIND_NORMAL': 2170,
    'NA_SE_PL_MAGIC_WIND_WARP': 2171,
    'NA_SE_PL_MAGIC_SOUL_NORMAL': 2172,
    'NA_SE_PL_ARROW_CHARGE_FIRE': 2173,
    'NA_SE_PL_ARROW_CHARGE_ICE': 2174,
    'NA_SE_PL_ARROW_CHARGE_LIGHT': 2175,
    'NA_SE_DUMMY_128': 2176,
    'NA_SE_DUMMY_129': 2177,
    'NA_SE_DUMMY_130': 2178,
    'NA_SE_PL_PULL_UP_RUTO': 2179,
    'NA_SE_DUMMY_132': 2180,
    'NA_SE_DUMMY_133': 2181,
    'NA_SE_DUMMY_134': 2182,
    'NA_SE_DUMMY_135': 2183,
    'NA_SE_DUMMY_136': 2184,
    'NA_SE_DUMMY_137': 2185,
    'NA_SE_DUMMY_138': 2186,
    'NA_SE_DUMMY_139': 2187,
    'NA_SE_DUMMY_140': 2188,
    'NA_SE_DUMMY_141': 2189,
    'NA_SE_DUMMY_142': 2190,
    'NA_SE_DUMMY_143': 2191,
    'NA_SE_DUMMY_144': 2192,
    'NA_SE_DUMMY_145': 2193,
    'NA_SE_DUMMY_146': 2194,
    'NA_SE_DUMMY_147': 2195,
    'NA_SE_DUMMY_148': 2196,
    'NA_SE_DUMMY_149': 2197,
    'NA_SE_DUMMY_150': 2198,
    'NA_SE_DUMMY_151': 2199,
    'NA_SE_DUMMY_152': 2200,
    'NA_SE_DUMMY_153': 2201,
    'NA_SE_DUMMY_154': 2202,
    'NA_SE_DUMMY_155': 2203,
    'NA_SE_DUMMY_156': 2204,
    'NA_SE_DUMMY_157': 2205,
    'NA_SE_DUMMY_158': 2206,
    'NA_SE_DUMMY_159': 2207,
    'NA_SE_DUMMY_160': 2208,
    'NA_SE_DUMMY_161': 2209,
    'NA_SE_DUMMY_162': 2210,
    'NA_SE_DUMMY_163': 2211,
    'NA_SE_DUMMY_164': 2212,
    'NA_SE_DUMMY_165': 2213,
    'NA_SE_DUMMY_166': 2214,
    'NA_SE_DUMMY_167': 2215,
    'NA_SE_DUMMY_168': 2216,
    'NA_SE_DUMMY_169': 2217,
    'NA_SE_DUMMY_170': 2218,
    'NA_SE_DUMMY_171': 2219,
    'NA_SE_DUMMY_172': 2220,
    'NA_SE_DUMMY_173': 2221,
    'NA_SE_DUMMY_174': 2222,
    'NA_SE_DUMMY_175': 2223,
    'NA_SE_PL_CRAWL': 2224,
    'NA_SE_PL_CRAWL_SAND': 2225,
    'NA_SE_PL_CRAWL_CONCRETE': 2226,
    'NA_SE_PL_CRAWL_DIRT': 2227,
    'NA_SE_PL_CRAWL_WATER0': 2228,
    'NA_SE_DUMMY_181': 2229,
    'NA_SE_DUMMY_182': 2230,
    'NA_SE_DUMMY_183': 2231,
    'NA_SE_DUMMY_184': 2232,
    'NA_SE_DUMMY_185': 2233,
    'NA_SE_DUMMY_186': 2234,
    'NA_SE_PL_CRAWL_WOOD': 2235,
    'NA_SE_DUMMY_188': 2236,
    'NA_SE_DUMMY_189': 2237,
    'NA_SE_DUMMY_190': 2238,
    'NA_SE_PL_CRAWL_ICE': 2239,
    'NA_SE_PL_MAGIC_SOUL_FLASH': 2240,
    'NA_SE_PL_ROLL_DUST': 2241,
    'NA_SE_DUMMY_194': 2242,
    'NA_SE_PL_MAGIC_SOUL_BALL': 2243,
    'NA_SE_PL_SPIRAL_HEAL_BEAM': 2244,
    'NA_SE_PL_BOUND_NOWEAPON': 2245,
    'NA_SE_PL_PLANT_GROW_UP': 2246,
    'NA_SE_PL_PLANT_TALLER': 2247,
    'NA_SE_PL_MAGIC_WIND_VANISH': 2248,
    'NA_SE_PL_HOBBERBOOTS_LV': 2249,
    'NA_SE_PL_PLANT_MOVE': 2250,
    'NA_SE_EV_WALL_MOVE_SP': 2251,
    'NA_SE_PL_PLANT_GROW_BIG': 2252,
    'NA_SE_PL_TELESCOPE_MOVEMENT': 2253,
    'NA_SE_PL_GIANT_WALK': 2254,
    'NA_SE_PL_CHIBI_FAIRY_HEAL': 2255,
    'NA_SE_PL_SLIP_LEVEL': 2256,
    'NA_SE_PL_SLIP_SAND_LEVEL': 2257,
    'NA_SE_PL_SLIP_CONCRETE_LEVEL': 2258,
    'NA_SE_PL_SLIP_DIRT_LEVEL': 2259,
    'NA_SE_PL_SLIP_WATER0_LEVEL': 2260,
    'NA_SE_PL_SLIP_WATER1_LEVEL': 2261,
    'NA_SE_PL_SLIP_WATER2_LEVEL': 2262,
    'NA_SE_PL_SLIP_MAGMA_LEVEL': 2263,
    'NA_SE_PL_SLIP_GRASS_LEVEL': 2264,
    'NA_SE_PL_SLIP_IRON_LEVEL': 2265,
    'NA_SE_PL_SLIP_LADDER_LEVEL': 2266,
    'NA_SE_PL_SLIP_GLASS_LEVEL': 2267,
    'NA_SE_PL_DUMMY_220': 2268,
    'NA_SE_PL_SLIP_HEAVYBOOTS_LEVEL': 2269,
    'NA_SE_PL_DUMMY_222': 2270,
    'NA_SE_PL_SLIP_ICE_LEVEL': 2271,
    'NA_SE_PL_DEKUNUTS_FIRE': 2272,
    'NA_SE_PL_GORON_BALLJUMP': 2273,
    'NA_SE_PL_DEKUNUTS_IN_GRD': 2274,
    'NA_SE_PL_DEKUNUTS_OUT_GRD': 2275,
    'NA_SE_PL_TRANSFORM': 2276,
    'NA_SE_PL_TRANSFORM_DEMO': 2277,
    'NA_SE_PL_GORON_TO_BALL': 2278,
    'NA_SE_PL_BALL_TO_GORON': 2279,
    'NA_SE_PL_GORON_PUNCH': 2280,
    'NA_SE_PL_SINK_ON_SAND': 2281,
    'NA_SE_PL_SINK_ON_SNOW': 2282,
    'NA_SE_PL_GORON_BALL_CHARGE': 2283,
    'NA_SE_PL_ZORA_SWIM_DASH': 2284,
    'NA_SE_PL_ZORA_SWIM_LV': 2285,
    'NA_SE_PL_ZORA_SWIM_ROLL': 2286,
    'NA_SE_PL_GORON_SQUAT': 2287,
    'NA_SE_PL_DUMMY_240': 2288,
    'NA_SE_PL_DUMMY_241': 2289,
    'NA_SE_PL_DUMMY_242': 2290,
    'NA_SE_PL_DUMMY_243': 2291,
    'NA_SE_PL_DUMMY_244': 2292,
    'NA_SE_PL_DUMMY_245': 2293,
    'NA_SE_PL_DUMMY_246': 2294,
    'NA_SE_PL_DUMMY_247': 2295,
    'NA_SE_PL_DUMMY_248': 2296,
    'NA_SE_PL_DUMMY_249': 2297,
    'NA_SE_PL_DUMMY_250': 2298,
    'NA_SE_PL_DUMMY_251': 2299,
    'NA_SE_PL_DUMMY_252': 2300,
    'NA_SE_PL_DUMMY_253': 2301,
    'NA_SE_PL_DUMMY_254': 2302,
    'NA_SE_PL_DUMMY_255': 2303,
    'NA_SE_PL_DUMMY_256': 2304,
    'NA_SE_PL_DUMMY_257': 2305,
    'NA_SE_PL_DUMMY_258': 2306,
    'NA_SE_PL_DUMMY_259': 2307,
    'NA_SE_PL_DUMMY_260': 2308,
    'NA_SE_PL_DUMMY_261': 2309,
    'NA_SE_PL_DUMMY_262': 2310,
    'NA_SE_PL_DUMMY_263': 2311,
    'NA_SE_PL_DUMMY_264': 2312,
    'NA_SE_PL_DUMMY_265': 2313,
    'NA_SE_PL_DUMMY_266': 2314,
    'NA_SE_PL_DUMMY_267': 2315,
    'NA_SE_PL_DUMMY_268': 2316,
    'NA_SE_PL_DUMMY_269': 2317,
    'NA_SE_PL_DUMMY_270': 2318,
    'NA_SE_PL_DUMMY_271': 2319,
    'NA_SE_PL_DUMMY_272': 2320,
    'NA_SE_PL_DUMMY_273': 2321,
    'NA_SE_PL_DUMMY_274': 2322,
    'NA_SE_PL_DUMMY_275': 2323,
    'NA_SE_PL_DUMMY_276': 2324,
    'NA_SE_PL_DUMMY_277': 2325,
    'NA_SE_PL_DUMMY_278': 2326,
    'NA_SE_PL_DUMMY_279': 2327,
    'NA_SE_PL_DUMMY_280': 2328,
    'NA_SE_PL_DUMMY_281': 2329,
    'NA_SE_PL_DUMMY_282': 2330,
    'NA_SE_PL_DUMMY_283': 2331,
    'NA_SE_PL_DUMMY_284': 2332,
    'NA_SE_PL_DUMMY_285': 2333,
    'NA_SE_PL_DUMMY_286': 2334,
    'NA_SE_PL_DUMMY_287': 2335,
    'NA_SE_PL_DUMMY_288': 2336,
    'NA_SE_PL_DUMMY_289': 2337,
    'NA_SE_PL_DUMMY_290': 2338,
    'NA_SE_PL_DUMMY_291': 2339,
    'NA_SE_PL_DUMMY_292': 2340,
    'NA_SE_PL_DUMMY_293': 2341,
    'NA_SE_PL_DUMMY_294': 2342,
    'NA_SE_PL_DUMMY_295': 2343,
    'NA_SE_PL_DUMMY_296': 2344,
    'NA_SE_PL_DUMMY_297': 2345,
    'NA_SE_PL_DUMMY_298': 2346,
    'NA_SE_PL_DUMMY_299': 2347,
    'NA_SE_PL_DUMMY_300': 2348,
    'NA_SE_PL_DUMMY_301': 2349,
    'NA_SE_PL_DUMMY_302': 2350,
    'NA_SE_PL_DUMMY_303': 2351,
    'NA_SE_PL_DUMMY_304': 2352,
    'NA_SE_PL_DUMMY_305': 2353,
    'NA_SE_PL_DUMMY_306': 2354,
    'NA_SE_PL_DUMMY_307': 2355,
    'NA_SE_PL_DUMMY_308': 2356,
    'NA_SE_PL_DUMMY_309': 2357,
    'NA_SE_PL_DUMMY_310': 2358,
    'NA_SE_PL_DUMMY_311': 2359,
    'NA_SE_PL_DUMMY_312': 2360,
    'NA_SE_PL_DUMMY_313': 2361,
    'NA_SE_PL_DUMMY_314': 2362,
    'NA_SE_PL_DUMMY_315': 2363,
    'NA_SE_PL_DUMMY_316': 2364,
    'NA_SE_PL_DUMMY_317': 2365,
    'NA_SE_PL_DUMMY_318': 2366,
    'NA_SE_PL_DUMMY_319': 2367,
    'NA_SE_PL_DUMMY_320': 2368,
    'NA_SE_PL_DUMMY_321': 2369,
    'NA_SE_PL_DUMMY_322': 2370,
    'NA_SE_PL_DUMMY_323': 2371,
    'NA_SE_PL_DUMMY_324': 2372,
    'NA_SE_PL_DUMMY_325': 2373,
    'NA_SE_PL_DUMMY_326': 2374,
    'NA_SE_PL_DUMMY_327': 2375,
    'NA_SE_PL_DUMMY_328': 2376,
    'NA_SE_PL_DUMMY_329': 2377,
    'NA_SE_PL_DUMMY_330': 2378,
    'NA_SE_PL_DUMMY_331': 2379,
    'NA_SE_PL_DUMMY_332': 2380,
    'NA_SE_PL_DUMMY_333': 2381,
    'NA_SE_PL_DUMMY_334': 2382,
    'NA_SE_PL_DUMMY_335': 2383,
    'NA_SE_PL_DUMMY_336': 2384,
    'NA_SE_PL_DUMMY_337': 2385,
    'NA_SE_PL_DUMMY_338': 2386,
    'NA_SE_PL_DUMMY_339': 2387,
    'NA_SE_PL_DUMMY_340': 2388,
    'NA_SE_PL_DUMMY_341': 2389,
    'NA_SE_PL_DUMMY_342': 2390,
    'NA_SE_PL_DUMMY_343': 2391,
    'NA_SE_PL_DUMMY_344': 2392,
    'NA_SE_PL_DUMMY_345': 2393,
    'NA_SE_PL_DUMMY_346': 2394,
    'NA_SE_PL_DUMMY_347': 2395,
    'NA_SE_PL_DUMMY_348': 2396,
    'NA_SE_PL_DUMMY_349': 2397,
    'NA_SE_PL_DUMMY_350': 2398,
    'NA_SE_PL_DUMMY_351': 2399,
    'NA_SE_EV_MARATHONMAN_RISE': 2400,
    'NA_SE_PL_DUMMY_353': 2401,
    'NA_SE_PL_DUMMY_354': 2402,
    'NA_SE_PL_DUMMY_355': 2403,
    'NA_SE_PL_DUMMY_356': 2404,
    'NA_SE_PL_DUMMY_357': 2405,
    'NA_SE_PL_DUMMY_358': 2406,
    'NA_SE_PL_DUMMY_359': 2407,
    'NA_SE_PL_DUMMY_360': 2408,
    'NA_SE_PL_DUMMY_361': 2409,
    'NA_SE_PL_DUMMY_362': 2410,
    'NA_SE_PL_DUMMY_363': 2411,
    'NA_SE_PL_DUMMY_364': 2412,
    'NA_SE_PL_DUMMY_365': 2413,
    'NA_SE_PL_DUMMY_366': 2414,
    'NA_SE_PL_DUMMY_367': 2415,
    'NA_SE_EV_MARATHONMAN_LAND': 2416,
    'NA_SE_PL_DUMMY_369': 2417,
    'NA_SE_PL_DUMMY_370': 2418,
    'NA_SE_PL_DUMMY_371': 2419,
    'NA_SE_PL_DUMMY_372': 2420,
    'NA_SE_PL_DUMMY_373': 2421,
    'NA_SE_PL_DUMMY_374': 2422,
    'NA_SE_PL_DUMMY_375': 2423,
    'NA_SE_PL_DUMMY_376': 2424,
    'NA_SE_PL_DUMMY_377': 2425,
    'NA_SE_PL_DUMMY378': 2426,
    'NA_SE_PL_DUMMY_379': 2427,
    'NA_SE_PL_DUMMY_380': 2428,
    'NA_SE_PL_DUMMY_381': 2429,
    'NA_SE_PL_DUMMY_382': 2430,
    'NA_SE_PL_DUMMY_383': 2431,
    'NA_SE_PL_GORON_CHG_ROLL': 2432,
    'NA_SE_PL_DUMMY_385': 2433,
    'NA_SE_PL_DUMMY_386': 2434,
    'NA_SE_PL_DUMMY_387': 2435,
    'NA_SE_PL_DUMMY_388': 2436,
    'NA_SE_PL_DUMMY_389': 2437,
    'NA_SE_PL_DUMMY_390': 2438,
    'NA_SE_PL_DUMMY_391': 2439,
    'NA_SE_PL_DUMMY_392': 2440,
    'NA_SE_PL_DUMMY_393': 2441,
    'NA_SE_PL_DUMMY_394': 2442,
    'NA_SE_PL_DUMMY_395': 2443,
    'NA_SE_PL_DUMMY_396': 2444,
    'NA_SE_PL_DUMMY_397': 2445,
    'NA_SE_PL_DUMMY_398': 2446,
    'NA_SE_PL_GORON_CHG_ROLL_ICE': 2447,
    'NA_SE_PL_GORON_ROLL': 2448,
    'NA_SE_PL_DUMMY_401': 2449,
    'NA_SE_PL_DUMMY_402': 2450,
    'NA_SE_PL_DUMMY_403': 2451,
    'NA_SE_PL_DUMMY_404': 2452,
    'NA_SE_PL_DUMMY_405': 2453,
    'NA_SE_PL_DUMMY_406': 2454,
    'NA_SE_PL_DUMMY_407': 2455,
    'NA_SE_PL_DUMMY_408': 2456,
    'NA_SE_PL_DUMMY_409': 2457,
    'NA_SE_PL_DUMMY_410': 2458,
    'NA_SE_PL_DUMMY_411': 2459,
    'NA_SE_PL_DUMMY_412': 2460,
    'NA_SE_PL_DUMMY_413': 2461,
    'NA_SE_PL_DUMMY_414': 2462,
    'NA_SE_PL_GORON_ROLL_ICE': 2463,
    'NA_SE_PL_DEKUNUTS_BUD': 2464,
    'NA_SE_PL_DEKUNUTS_BUBLE_BREATH': 2465,
    'NA_SE_PL_GORON_BALL_CHARGE_FAILED': 2466,
    'NA_SE_PL_GORON_BALL_CHARGE_DASH': 2467,
    'NA_SE_PL_FACE_CHANGE': 2468,
    'NA_SE_PL_FACE_UP_S': 2469,
    'NA_SE_PL_DEKUNUTS_STRUGGLE': 2470,
    'NA_SE_PL_WARP_PLATE': 2471,
    'NA_SE_PL_WARP_PLATE_OUT': 2472,
    'NA_SE_PL_DEKUNUTS_ATTACK': 2473,
    'NA_SE_PL_TRANSFORM_VOICE': 2474,
    'NA_SE_PL_FACE_RETURN': 2475,
    'NA_SE_PL_DEKUNUTS_DROP_BOMB': 2476,
    'NA_SE_PL_GORON_SLIP': 2477,
    'NA_SE_PL_ROLL_SNOW_DUST': 2478,
    'NA_SE_PL_ZORA_SPARK_BARRIER': 2479,
    'NA_SE_PL_DEKUNUTS_JUMP': 2480,
    'NA_SE_PL_DEKUNUTS_JUMP2': 2481,
    'NA_SE_PL_DEKUNUTS_JUMP3': 2482,
    'NA_SE_PL_DEKUNUTS_JUMP4': 2483,
    'NA_SE_PL_DEKUNUTS_JUMP5': 2484,
    'NA_SE_PL_DEKUNUTS_JUMP6': 2485,
    'NA_SE_PL_DEKUNUTS_JUMP7': 2486,
    'NA_SE_PL_DEKUNUTS_JUMP8': 2487,
    'NA_SE_PL_GORON_STOMACH_EXPLOSION': 2488,
    'NA_SE_PL_GORON_DRINK_BOMB': 2489,
    'NA_SE_PL_GET_UP': 2490,
    'NA_SE_PL_WARP_WING_OPEN': 2491,
    'NA_SE_PL_WARP_WING_CLOSE': 2492,
    'NA_SE_PL_WARP_WING_ROLL': 2493,
    'NA_SE_PL_WARP_WING_VANISH': 2494,
    'NA_SE_PL_DEKUNUTS_MISS_FIRE': 2495,
    'NA_SE_PL_FLYING_AIR': 2496,
    'NA_SE_PL_FIREWORKS': 2497,
    'NA_SE_PL_FIREWORKS_DUMMY': 2498,
    'NA_SE_PL_PULL_UP_SNOWBALL': 2499,
    'NA_SE_PL_WARP_WING_ROLL_2': 2500,
    'NA_SE_PL_TRANSFORM_GIANT': 2501,
    'NA_SE_PL_TRANSFORM_NORAML': 2502,
    'NA_SE_PL_LI_OKARINATORI': 2503,
    'NA_SE_PL_LI_FUTTOBI': 2504,
    'NA_SE_PL_LI_OP_OKIAGARI': 2505,
    'NA_SE_PL_LI_OP_TATIAGARI': 2506,
    'NA_SE_PL_JUMP_METAL': 2507,
    'NA_SE_PL_LAND_METAL': 2508,
    'NA_SE_PL_BOUND_METAL': 2509,
    'NA_SE_PL_WALK_WALL': 2510,
    'NA_SE_PL_WALK_WALL_DEKU': 2511,
    'NA_SE_IT_SWORD_IMPACT': 6144,
    'NA_SE_IT_SWORD_SWING': 6145,
    'NA_SE_IT_SWORD_PUTAWAY': 6146,
    'NA_SE_IT_SWORD_PICKOUT': 6147,
    'NA_SE_IT_ARROW_SHOT': 6148,
    'NA_SE_IT_BOOMERANG_THROW': 6149,
    'NA_SE_IT_SHIELD_BOUND': 6150,
    'NA_SE_IT_BOW_DRAW': 6151,
    'NA_SE_IT_SHIELD_REFLECT_SW': 6152,
    'NA_SE_IT_ARROW_STICK_HRAD': 6153,
    'NA_SE_IT_HAMMER_HIT': 6154,
    'NA_SE_IT_HOOKSHOT_CHAIN': 6155,
    'NA_SE_IT_SHIELD_REFLECT_MG': 6156,
    'NA_SE_IT_BOMB_IGNIT': 6157,
    'NA_SE_IT_BOMB_EXPLOSION': 6158,
    'NA_SE_IT_BOMB_UNEXPLOSION': 6159,
    'NA_SE_IT_BOOMERANG_FLY': 6160,
    'NA_SE_IT_SWORD_STRIKE': 6161,
    'NA_SE_IT_HAMMER_SWING': 6162,
    'NA_SE_IT_HOOKSHOT_REFLECT': 6163,
    'NA_SE_IT_HOOKSHOT_STICK_CRE': 6164,
    'NA_SE_IT_ARROW_STICK_OBJ': 6165,
    'NA_SE_IT_SWORD_SLASH': 6166,
    'NA_SE_IT_SWORD_SLASH_HARD': 6167,
    'NA_SE_IT_SWORD_SWING_HARD': 6168,
    'NA_SE_IT_BOMB_BOUND': 6169,
    'NA_SE_IT_WALL_HIT_HARD': 6170,
    'NA_SE_IT_WALL_HIT_SOFT': 6171,
    'NA_SE_IT_STONE_HIT': 6172,
    'NA_SE_IT_WOODSTICK_BROKEN': 6173,
    'NA_SE_IT_LASH': 6174,
    'NA_SE_IT_SHIELD_SWING': 6175,
    'NA_SE_IT_SLING_SHOT': 6176,
    'NA_SE_IT_SLING_DRAW': 6177,
    'NA_SE_IT_SWORD_CHARGE': 6178,
    'NA_SE_IT_ROLLING_CUT': 6179,
    'NA_SE_IT_SWORD_STRIKE_HARD': 6180,
    'NA_SE_IT_SLING_REFLECT': 6181,
    'NA_SE_IT_SHIELD_REMOVE': 6182,
    'NA_SE_IT_HOOKSHOT_READY': 6183,
    'NA_SE_IT_HOOKSHOT_RECEIVE': 6184,
    'NA_SE_IT_HOOKSHOT_STICK_OBJ': 6185,
    'NA_SE_IT_SWORD_REFLECT_MG': 6186,
    'NA_SE_IT_DEKU': 6187,
    'NA_SE_IT_WALL_HIT_BUYO': 6188,
    'NA_SE_IT_SWORD_PUTAWAY_STN': 6189,
    'NA_SE_IT_ROLLING_CUT_LV1': 6190,
    'NA_SE_IT_ROLLING_CUT_LV2': 6191,
    'NA_SE_IT_BOW_FLICK': 6192,
    'NA_SE_IT_BOMBCHU_MOVE': 6193,
    'NA_SE_IT_SHIELD_CHARGE_LV1': 6194,
    'NA_SE_IT_SHIELD_CHARGE_LV2': 6195,
    'NA_SE_IT_SHIELD_CHARGE_LV3': 6196,
    'NA_SE_IT_SLING_FLICK': 6197,
    'NA_SE_IT_SWORD_STICK_STN': 6198,
    'NA_SE_IT_REFLECTION_WOOD': 6199,
    'NA_SE_IT_SHIELD_REFLECT_MG2': 6200,
    'NA_SE_IT_MAGIC_ARROW_SHOT': 6201,
    'NA_SE_IT_EXPLOSION_FRAME': 6202,
    'NA_SE_IT_EXPLOSION_ICE': 6203,
    'NA_SE_IT_EXPLOSION_LIGHT': 6204,
    'NA_SE_IT_FISHING_REEL_SLOW': 6205,
    'NA_SE_IT_FISHING_REEL_HIGH': 6206,
    'NA_SE_IT_PULL_FISHING_ROD': 6207,
    'NA_SE_IT_DM_FLYING_GOD_PASS': 6208,
    'NA_SE_IT_DM_FLYING_GOD_DASH': 6209,
    'NA_SE_IT_DM_RING_EXPLOSION': 6210,
    'NA_SE_IT_DM_RING_GATHER': 6211,
    'NA_SE_IT_INGO_HORSE_NEIGH': 6212,
    'NA_SE_IT_EARTHQUAKE': 6213,
    'NA_SE_IT_ERUPTION_PILLAR': 6214,
    'NA_SE_IT_KAKASHI_JUMP': 6215,
    'NA_SE_IT_FLAME': 6216,
    'NA_SE_IT_SHIELD_BEAM': 6217,
    'NA_SE_IT_FISHING_HIT': 6218,
    'NA_SE_IT_GOODS_APPEAR': 6219,
    'NA_SE_IT_MAJIN_SWORD_BROKEN': 6220,
    'NA_SE_IT_HAND_CLAP': 6221,
    'NA_SE_IT_MASTER_SWORD_SWING': 6222,
    'NA_SE_IT_GORON_BALLFANG': 6223,
    'NA_SE_IT_DEKUNUTS_FLOWER_OPEN': 6224,
    'NA_SE_IT_DEKUNUTS_FLOWER_ROLL': 6225,
    'NA_SE_IT_DEKUNUTS_FLOWER_CLOSE': 6226,
    'NA_SE_IT_DEKUNUTS_BUBLE_BROKEN': 6227,
    'NA_SE_IT_DEKUNUTS_BUBLE_VANISH': 6228,
    'NA_SE_IT_DEKUNUTS_DROP_BOMB': 6229,
    'NA_SE_IT_SET_TRANSFORM_MASK': 6230,
    'NA_SE_IT_GORON_PUNCH_SWING': 6231,
    'NA_SE_IT_TRANSFORM_MASK_BROKEN': 6232,
    'NA_SE_IT_ZORA_KICK_SWING': 6233,
    'NA_SE_IT_DEKUNUTS_BUBLE_SHOT_LEVEL': 6234,
    'NA_SE_IT_BIG_BOMB_IGNIT': 6235,
    'NA_SE_IT_BIG_BOMB_EXPLOSION': 6236,
    'NA_SE_IT_REFLECTION_SNOW': 6237,
    'NA_SE_IT_GORON_ROLLING_REFLECTION': 6238,
    'NA_SE_IT_MASK_BOUND_0': 6239,
    'NA_SE_IT_MASK_BOUND_1': 6240,
    'NA_SE_IT_MASK_BOUND_SAND': 6241,
    'NA_SE_IT_REFLECTION_WATER': 6242,
    'NA_SE_IT_KYOJIN_BEARING': 6243,
    'NA_SE_FISHING_REEL_SLOW2': 6244,
    'NA_SE_IT_LURE_LAND1': 6245,
    'NA_SE_IT_ROD_THROW': 6246,
    'NA_SE_IT_REFLECT_BOSS': 6247,
    'NA_SE_IT_SHIELD_SWING_ZORA': 6248,
    'NA_SE_IT_SHIELD_REMOVE_ZORA': 6249,
    'NA_SE_IT_BOMB_EXPLOSION2': 6250,
    'NA_SE_IT_FISHING_REEL_REVERSE': 6251,
    'NA_SE_IT_FISHING_WORM_BOUND': 6252,
    'NA_SE_IT_DUMMY_109': 6253,
    'NA_SE_IT_DUMMY_110': 6254,
    'NA_SE_IT_DUMMY_111': 6255,
    'NA_SE_EV_DOOR_OPEN': 10240,
    'NA_SE_EV_DOOR_CLOSE': 10241,
    'NA_SE_EV_EXPLOSION': 10242,
    'NA_SE_EV_HORSE_WALK': 10243,
    'NA_SE_EV_HORSE_RUN': 10244,
    'NA_SE_EV_HORSE_NEIGH': 10245,
    'NA_SE_EV_RIVER_STREAM': 10246,
    'NA_SE_EV_WATER_WALL_BIG': 10247,
    'NA_SE_EV_OUT_OF_WATER': 10248,
    'NA_SE_EV_DIVE_WATER': 10249,
    'NA_SE_EV_ROCK_SLIDE': 10250,
    'NA_SE_EV_MAGMA_LEVEL': 10251,
    'NA_SE_EV_BRIDGE_OPEN': 10252,
    'NA_SE_EV_BRIDGE_CLOSE': 10253,
    'NA_SE_EV_BRIDGE_OPEN_STOP': 10254,
    'NA_SE_EV_BRIDGE_CLOSE_STOP': 10255,
    'NA_SE_EV_WALL_BROKEN': 10256,
    'NA_SE_EV_CHICKEN_CRY_N': 10257,
    'NA_SE_EV_CHICKEN_CRY_A': 10258,
    'NA_SE_EV_CHICKEN_CRY_M': 10259,
    'NA_SE_EV_SLIDE_DOOR_OPEN': 10260,
    'NA_SE_EV_FOOT_SWITCH': 10261,
    'NA_SE_EV_HORSE_GROAN': 10262,
    'NA_SE_EV_BOMB_DROP_WATER': 10263,
    'NA_SE_EV_HORSE_JUMP': 10264,
    'NA_SE_EV_HORSE_LAND': 10265,
    'NA_SE_EV_HORSE_SLIP': 10266,
    'NA_SE_EV_WHITE_FAIRY_DASH': 10267,
    'NA_SE_EV_SLIDE_DOOR_CLOSE': 10268,
    'NA_SE_EV_BIGWALL_BOUND': 10269,
    'NA_SE_EV_STONE_STATUE_OPEN': 10270,
    'NA_SE_EV_TBOX_UNLOCK': 10271,
    'NA_SE_EV_TBOX_OPEN': 10272,
    'NA_SE_SY_TIMER': 10273,
    'NA_SE_EV_FLAME_IGNITION': 10274,
    'NA_SE_EV_SPEAR_HIT': 10275,
    'NA_SE_EV_ELEVATOR_MOVE': 10276,
    'NA_SE_EV_WARP_HOLE': 10277,
    'NA_SE_EV_LINK_WARP': 10278,
    'NA_SE_EV_PILLAR_SINK': 10279,
    'NA_SE_EV_WATER_WALL': 10280,
    'NA_SE_EV_RIVER_STREAM_S': 10281,
    'NA_SE_EV_RIVER_STREAM_F': 10282,
    'NA_SE_EV_KID_HORSE_LAND2': 10283,
    'NA_SE_EV_KID_HORSE_SANDDUST': 10284,
    'NA_SE_EV_DUMMY_45': 10285,
    'NA_SE_EV_LIGHTNING': 10286,
    'NA_SE_EV_BOMB_BOUND': 10287,
    'NA_SE_EV_WATERDROP': 10288,
    'NA_SE_EV_TORCH': 10289,
    'NA_SE_EV_MAGMA_LEVEL_M': 10290,
    'NA_SE_EV_FIRE_PILLAR': 10291,
    'NA_SE_EV_FIRE_PLATE': 10292,
    'NA_SE_EV_BLOCK_BOUND': 10293,
    'NA_SE_EV_METALDOOR_SLIDE': 10294,
    'NA_SE_EV_METALDOOR_STOP': 10295,
    'NA_SE_EV_BLOCK_SHAKE': 10296,
    'NA_SE_EV_BOX_BREAK': 10297,
    'NA_SE_EV_HAMMER_SWITCH': 10298,
    'NA_SE_EV_MAGMA_LEVEL_L': 10299,
    'NA_SE_EV_SPEAR_FENCE': 10300,
    'NA_SE_EV_WATERDROP_GRD': 10301,
    'NA_SE_EV_EXPLSION_LONG': 10302,
    'NA_SE_EV_WATER_WALL_BIG_SILENT': 10303,
    'NA_SE_EV_DESERT_WARPHOLE': 10304,
    'NA_SE_EV_FOUNTAIN': 10305,
    'NA_SE_EV_KID_HORSE_WALK': 10306,
    'NA_SE_EV_KID_HORSE_RUN': 10307,
    'NA_SE_EV_KID_HORSE_NEIGH': 10308,
    'NA_SE_EV_KID_HORSE_GROAN': 10309,
    'NA_SE_EV_S_STONE_FLASH': 10310,
    'NA_SE_EV_LIGHT_GATHER': 10311,
    'NA_SE_EV_TREE_CUT': 10312,
    'NA_SE_EV_VOLCANO': 10313,
    'NA_SE_EV_POSTMAN_WALK': 10314,
    'NA_SE_EV_POSTMACHINE_HIT_OPEN': 10315,
    'NA_SE_EV_POSTMACHINE_OPEN': 10316,
    'NA_SE_EV_CHINETRAP_DOWN': 10317,
    'NA_SE_EV_PLANT_BROKEN': 10318,
    'NA_SE_EV_STONE_SWITCH_ON': 10319,
    'NA_SE_EV_FLUTTER_FLAG': 10320,
    'NA_SE_EV_TRAP_BOUND': 10321,
    'NA_SE_EV_ROCK_BROKEN': 10322,
    'NA_SE_EV_FANTOM_WARP_S2': 10323,
    'NA_SE_EV_FANTOM_WARP_L2': 10324,
    'NA_SE_EV_COFFIN_CAP_OPEN': 10325,
    'NA_SE_EV_TRE_BOX_BOUND': 10326,
    'NA_SE_EV_WIND_TRAP': 10327,
    'NA_SE_EV_TRAP_OBJ_SLIDE': 10328,
    'NA_SE_EV_METALDOOR_OPEN': 10329,
    'NA_SE_EV_METALDOOR_CLOSE': 10330,
    'NA_SE_EV_BURN_OUT': 10331,
    'NA_SE_EV_BLOCKSINK': 10332,
    'NA_SE_EV_CROWD': 10333,
    'NA_SE_EV_WATER_LEVEL_DOWN': 10334,
    'NA_SE_EV_NAVY_VANISH': 10335,
    'NA_SE_EV_STONE_SWITCH_OFF': 10336,
    'NA_SE_EV_WEB_VIBRATION': 10337,
    'NA_SE_EV_ICE_STAND_APPEAR': 10338,
    'NA_SE_EV_ROLL_STAND': 10339,
    'NA_SE_EV_SEESAW_WATER_BOUND': 10340,
    'NA_SE_EV_SECOM_CONVEYOR': 10341,
    'NA_SE_EV_WOODDOOR_OPEN': 10342,
    'NA_SE_EV_METALGATE_OPEN': 10343,
    'NA_SE_IT_SCOOP_UP_WATER': 10344,
    'NA_SE_EV_FISH_LEAP': 10345,
    'NA_SE_EV_KAKASHI_SWING': 10346,
    'NA_SE_EV_KAKASHI_ROLL': 10347,
    'NA_SE_EV_BOTTLE_CAP_OPEN': 10348,
    'NA_SE_EV_G_STONE_CRUSH': 10349,
    'NA_SE_EV_KAKASH_LONGI_ROLL': 10350,
    'NA_SE_EV_SUN_MARK_FLASH': 10351,
    'NA_SE_EV_FALL_DOWN_DIRT': 10352,
    'NA_SE_EV_SEESAW_BOUND': 10353,
    'NA_SE_EV_FAIRY_ATTACK': 10354,
    'NA_SE_EV_WOOD_HIT': 10355,
    'NA_SE_EV_SCOOPUP_WATER': 10356,
    'NA_SE_EV_DROP_FALL': 10357,
    'NA_SE_EV_WOOD_GEAR': 10358,
    'NA_SE_EV_TREE_SWING': 10359,
    'NA_SE_EV_AUTO_DOOR_CLOSE': 10360,
    'NA_SE_EV_NAVY_FLY_REBIRTH': 10361,
    'NA_SE_EV_CHAINLIFT_STOP': 10362,
    'NA_SE_EV_TRE_BOX_APPEAR': 10363,
    'NA_SE_EV_CHAIN_KEY_UNLOCK': 10364,
    'NA_SE_EV_SPINE_TRAP_MOVE': 10365,
    'NA_SE_EV_HEALING': 10366,
    'NA_SE_EV_GREAT_FAIRY_APPEAR': 10367,
    'NA_SE_EV_GREAT_FAIRY_VANISH': 10368,
    'NA_SE_EV_RED_EYE': 10369,
    'NA_SE_EV_ROLL_STAND_2': 10370,
    'NA_SE_EV_WALL_SLIDE': 10371,
    'NA_SE_EV_TRE_BOX_FLASH': 10372,
    'NA_SE_EV_WINDMILL_LEVEL': 10373,
    'NA_SE_EV_GOTO_HEAVEN': 10374,
    'NA_SE_EV_POT_BROKEN': 10375,
    'NA_SE_PL_PUT_DOWN_POT': 10376,
    'NA_SE_EV_DIVE_INTO_WATER': 10377,
    'NA_SE_EV_JUMP_OUT_WATER': 10378,
    'NA_SE_EV_ICE_PIECE': 10379,
    'NA_SE_EV_TRIFORCE': 10380,
    'NA_SE_EV_AURORA': 10381,
    'NA_SE_EV_CHIBI_FAIRY_SAVED': 10382,
    'NA_SE_EV_BUYOSTAND_RISING': 10383,
    'NA_SE_EV_BUYOSTAND_FALL': 10384,
    'NA_SE_EV_MILK_POT_BROKEN': 10385,
    'NA_SE_EV_CHAIR_ROLL': 10386,
    'NA_SE_EV_STONEDOOR_STOP': 10387,
    'NA_SE_EV_S_STONE_REVIVAL': 10388,
    'NA_SE_EV_WATER_TANK': 10389,
    'NA_SE_EV_HUMAN_BOUND': 10390,
    'NA_SE_EV_TOILET_WATER': 10391,
    'NA_SE_EV_EARTHQUAKE': 10392,
    'NA_SE_EV_SWEEP': 10393,
    'NA_SE_EV_GOD_LIGHTBALL_2': 10394,
    'NA_SE_EV_RUN_AROUND': 10395,
    'NA_SE_EV_CONSENTRATION': 10396,
    'NA_SE_EV_TIMETRIP_LIGHT': 10397,
    'NA_SE_EV_DOOR_BELL': 10398,
    'NA_SE_EV_BOUND_ON_MAGMA': 10399,
    'NA_SE_EV_HONEYCOMB_FALL': 10400,
    'NA_SE_EV_JUMP_CONC': 10401,
    'NA_SE_EV_ICE_MELT': 10402,
    'NA_SE_EV_FIRE_PILLAR_S': 10403,
    'NA_SE_EV_BLOCK_RISING': 10404,
    'NA_SE_EV_CHINCLE_SPELL_EFFECT': 10405,
    'NA_SE_EV_LINK_WARP_IN': 10406,
    'NA_SE_EV_LINK_WARP_OUT': 10407,
    'NA_SE_EV_FIATY_HEAL': 10408,
    'NA_SE_EV_CHAIN_KEY_UNLOCK_B': 10409,
    'NA_SE_EV_WOODBOX_BREAK': 10410,
    'NA_SE_EV_PUT_DOWN_WOODBOX': 10411,
    'NA_SE_EV_LAND_DIRT': 10412,
    'NA_SE_EV_FLOOR_ROLLING': 10413,
    'NA_SE_EV_DOG_CRY_EVENING': 10414,
    'NA_SE_EV_JABJAB_HICCUP': 10415,
    'NA_SE_EV_STICK_SWING': 10416,
    'NA_SE_EV_FROG_JUMP': 10417,
    'NA_SE_EV_ICE_FREEZE': 10418,
    'NA_SE_EV_BURNING': 10419,
    'NA_SE_EV_WOODPLATE_BOUND': 10420,
    'NA_SE_EV_MOON_CRY': 10421,
    'NA_SE_EV_JABJAB_GROAN': 10422,
    'NA_SE_EV_WAVE_S': 10423,
    'NA_SE_EV_BIGBALL_ROLL': 10424,
    'NA_SE_EV_ELEVATOR_MOVE3': 10425,
    'NA_SE_EV_DIAMOND_SWITCH': 10426,
    'NA_SE_EV_FLAME_OF_FIRE': 10427,
    'NA_SE_EV_FISH_GROW_UP': 10428,
    'NA_SE_EV_FLYING_AIR': 10429,
    'NA_SE_EV_PASS_AIR': 10430,
    'NA_SE_EV_COME_UP_DEKU_JR': 10431,
    'NA_SE_EV_SAND_STORM': 10432,
    'NA_SE_EV_BOILED_WATER_S': 10433,
    'NA_SE_EV_GRAVE_EXPLOSION': 10434,
    'NA_SE_EV_LURE_MOVE_W': 10435,
    'NA_SE_EV_POT_MOVE_START': 10436,
    'NA_SE_EV_DIVE_INTO_WATER_L': 10437,
    'NA_SE_EV_OUT_OF_WATER_L': 10438,
    'NA_SE_EV_BOILED_WATER_L': 10439,
    'NA_SE_EV_DIG_UP': 10440,
    'NA_SE_EV_WOOD_BOUND': 10441,
    'NA_SE_EV_WATER_BUBBLE': 10442,
    'NA_SE_EV_ICE_BROKEN': 10443,
    'NA_SE_EV_FROG_GROW_UP': 10444,
    'NA_SE_EV_WATER_CONVECTION': 10445,
    'NA_SE_EV_GROUND_GATE_OPEN': 10446,
    'NA_SE_EV_FACE_BREAKDOWN': 10447,
    'NA_SE_EV_TOILET_HAND_APPEAR': 10448,
    'NA_SE_EV_TOILET_HAND_VANISH': 10449,
    'NA_SE_EV_ROUND_TRAP_MOVE': 10450,
    'NA_SE_EV_HIT_SOUND': 10451,
    'NA_SE_EV_ICE_SWING': 10452,
    'NA_SE_EV_DOWN_TO_GROUND': 10453,
    'NA_SE_EV_BIG_TORTOISE_SWIM': 10454,
    'NA_SE_EV_TORTOISE_WAKE_UP': 10455,
    'NA_SE_EV_SMALL_DOG_BARK': 10456,
    'NA_SE_EV_RUPY_FALL': 10457,
    'NA_SE_EV_RAIN': 10458,
    'NA_SE_EV_IRON_DOOR_OPEN': 10459,
    'NA_SE_EV_IRON_DOOR_CLOSE': 10460,
    'NA_SE_EV_WHIRLPOOL': 10461,
    'NA_SE_EV_BIG_TORTOISE_ROLL': 10462,
    'NA_SE_EV_COW_CRY': 10463,
    'NA_SE_EV_METAL_BOX_BOUND': 10464,
    'NA_SE_EV_ELECTRIC_EXPLOSION': 10465,
    'NA_SE_EV_HEAVY_THROW': 10466,
    'NA_SE_EV_FROG_CRY_0': 10467,
    'NA_SE_EV_FROG_CRY_1': 10468,
    'NA_SE_EV_COW_CRY_LV': 10469,
    'NA_SE_EV_RONRON_DOOR_CLOSE': 10470,
    'NA_SE_EV_BUTTERFRY_TO_FAIRY': 10471,
    'NA_SE_EV_FIVE_COUNT_LUPY': 10472,
    'NA_SE_EV_STONE_GROW_UP': 10473,
    'NA_SE_EV_STONE_LAUNCH': 10474,
    'NA_SE_EV_STONE_ROLLING': 10475,
    'NA_SE_EV_TOGE_STICK_ROLLING': 10476,
    'NA_SE_EV_TOWER_ENERGY': 10477,
    'NA_SE_EV_MOON_LIGHT_PILLAR': 10478,
    'NA_SE_EV_MONKEY_WALK': 10479,
    'NA_SE_EV_KNIGHT_WALK': 10480,
    'NA_SE_EV_PILLAR_MOVE_STOP': 10481,
    'NA_SE_EV_WAVE': 10482,
    'NA_SE_EV_BIGBELL': 10483,
    'NA_SE_EV_NUTS_BROKEN': 10484,
    'NA_SE_EV_SNOWBALL_BROKEN': 10485,
    'NA_SE_EV_SMALLBALL_ROLL': 10486,
    'NA_SE_EV_FLOWERPETAL_MOVE': 10487,
    'NA_SE_EV_FLOWERPETAL_STOP': 10488,
    'NA_SE_EV_FLOWER_ROLLING': 10489,
    'NA_SE_EV_GLASSBROKEN_IMPACT': 10490,
    'NA_SE_EV_GLASSBROKEN_BOUND': 10491,
    'NA_SE_EV_BIGBALL_ROLL_SR': 10492,
    'NA_SE_EV_SMALL_SNOWBALL_BROKEN': 10493,
    'NA_SE_EV_STATUE_VANISH': 10494,
    'NA_SE_EV_BIGBALL_BOUND': 10495,
    'NA_SE_EV_MONKEY_VO_WALK': 10496,
    'NA_SE_EV_MONKEY_VO_JOY': 10497,
    'NA_SE_EV_WALK_WATER': 10498,
    'NA_SE_EV_PLATE_LIFT_LEVEL': 10499,
    'NA_SE_EV_BIGBALL_ROLL_2': 10500,
    'NA_SE_EV_BIGBALL_ROLL_SR_2': 10501,
    'NA_SE_EV_BIGBALL_ROLL_3': 10502,
    'NA_SE_EV_BIGBALL_ROLL_SR_3': 10503,
    'NA_SE_EV_BEAVER_SWIM_MOTOR': 10504,
    'NA_SE_EV_BEAVER_SWIM_HAND': 10505,
    'NA_SE_EV_SMALL_DOG_CRY': 10506,
    'NA_SE_EV_SMALL_DOG_GROAN': 10507,
    'NA_SE_EV_SMALL_DOG_ATK_BARK': 10508,
    'NA_SE_EV_ICE_PILLAR_RISING': 10509,
    'NA_SE_EV_ICE_PILLAR_FALL': 10510,
    'NA_SE_EV_GORON_CHEER': 10511,
    'NA_SE_EV_SMALL_DOG_ANG_BARK': 10512,
    'NA_SE_EV_COMICAL_JUMP': 10513,
    'NA_SE_EV_LIGHTNING_HARD': 10514,
    'NA_SE_EV_SMALL_DOG_WHINE': 10515,
    'NA_SE_EV_PANIC_IN_HOUSE': 10516,
    'NA_SE_EV_CLOCK_TOWER_BELL': 10517,
    'NA_SE_EV_CLOCK_TOWER_SECOND_HAND': 10518,
    'NA_SE_EV_SIGNAL_BIGBELL': 10519,
    'NA_SE_EV_DUMMY_280': 10520,
    'NA_SE_EV_BEAVER_VOICE_0': 10521,
    'NA_SE_EV_BEAVER_VOICE_1': 10522,
    'NA_SE_EV_WATERWHEEL_LEVEL': 10523,
    'NA_SE_EV_WOOD_GATE_OPEN_N': 10524,
    'NA_SE_EV_INVISIBLE_MONKEY': 10525,
    'NA_SE_EV_CRUISER': 10526,
    'NA_SE_EV_SECRET_CHEER': 10527,
    'NA_SE_EV_BOTTLE_WATERING': 10528,
    'NA_SE_EV_MONKEY_VO_SADNESS': 10529,
    'NA_SE_EV_SNOWSTORM_HARD': 10530,
    'NA_SE_EV_UNSKILLFUL_OCARINA': 10531,
    'NA_SE_EV_BLACK_FAIRY_DASH': 10532,
    'NA_SE_EV_FAIRY_SURPRISE': 10533,
    'NA_SE_EV_MONDO_SURPRISE': 10534,
    'NA_SE_EV_SPOT_LIGHT_OPEN': 10535,
    'NA_SE_EV_HOUSE_BROKEN': 10536,
    'NA_SE_EV_MOON_FALL': 10537,
    'NA_SE_EV_OCARINA_BOUND_0': 10538,
    'NA_SE_EV_OCARINA_BOUND_1': 10539,
    'NA_SE_EV_BOMBERS_WALK': 10540,
    'NA_SE_EV_BOMBERS_LAND': 10541,
    'NA_SE_EV_BOMBERS_SHOT_BREATH': 10542,
    'NA_SE_EV_BOMBERS_SHOT_EXPLOSUIN': 10543,
    'NA_SE_EV_BOMBERS_JUMP': 10544,
    'NA_SE_EV_SOLDIER_WALK': 10545,
    'NA_SE_EV_ROCK_CUBE_RISING': 10546,
    'NA_SE_EV_ROCK_CUBE_FALL': 10547,
    'NA_SE_EV_BELL_SPIT': 10548,
    'NA_SE_EV_BELL_SIGH': 10549,
    'NA_SE_EV_BELL_BRAKE': 10550,
    'NA_SE_EV_DOG_SWIM': 10551,
    'NA_SE_EV_CHIBI_FAIRY_HEAL_ORG': 10552,
    'NA_SE_EV_BOMBERS_CLIMB': 10553,
    'NA_SE_EV_WOODPLATE_BROKEN': 10554,
    'NA_SE_EV_WATER_LEVEL_DOWN_FIX': 10555,
    'NA_SE_EV_HONEYCOMB_BROKEN': 10556,
    'NA_SE_EV_CLOCK_TOWER_UP': 10557,
    'NA_SE_EV_CLOCK_TOWER_STOP': 10558,
    'NA_SE_EV_CLOCK_TOWER_FALL': 10559,
    'NA_SE_EV_CLOCK_TOWER_BOUND_0': 10560,
    'NA_SE_EV_CLOCK_TOWER_BOUND_1': 10561,
    'NA_SE_EV_CLOCK_TOWER_BOUND_2': 10562,
    'NA_SE_EV_STONEDOOR_OPEN_S': 10563,
    'NA_SE_EV_ICE_MELT_LEVEL': 10564,
    'NA_SE_EV_CLOCK_TOWER_STAIR_MOVE': 10565,
    'NA_SE_EV_DUMMY_326': 10566,
    'NA_SE_EV_OBJECT_STICK': 10567,
    'NA_SE_EV_CHICK_TO_CHICKEN': 10568,
    'NA_SE_EV_MUJURA_BALLOON_BROKEN': 10569,
    'NA_SE_EV_BALLOON_SWELL': 10570,
    'NA_SE_EV_SEAHORSE_OUT_BOTTLE': 10571,
    'NA_SE_EV_KYOJIN_VOICE_SUCCESS': 10572,
    'NA_SE_EV_KYOJIN_VOICE_FAIL': 10573,
    'NA_SE_EV_KYOJIN_WALK': 10574,
    'NA_SE_EV_MOON_FALL_LAST': 10575,
    'NA_SE_EV_EARTHQUAKE_LAST': 10576,
    'NA_SE_EV_SEAHORSE_SWIM': 10577,
    'NA_SE_EV_OPEN_AMBRELLA': 10578,
    'NA_SE_EV_BUTLER_FRY': 10579,
    'NA_SE_EV_PIRATE_SHIP': 10580,
    'NA_SE_EV_DRAIN': 10581,
    'NA_SE_EV_DORA_L': 10582,
    'NA_SE_EV_LOG_BOUND': 10583,
    'NA_SE_EV_CART_WHEEL': 10584,
    'NA_SE_EV_EARTHQUAKE_LAST2': 10585,
    'NA_SE_EV_DORA_S': 10586,
    'NA_SE_EV_ROCK_FALL': 10587,
    'NA_SE_EV_FREEZE_S': 10588,
    'NA_SE_EV_WOOD_BOUND_S': 10589,
    'NA_SE_EV_CLOSE_AMBRELLA': 10590,
    'NA_SE_EV_OBJECT_SLIDE': 10591,
    'NA_SE_EV_ROLL_AND_FALL': 10592,
    'NA_SE_EV_GORON_BOUND_0': 10593,
    'NA_SE_EV_GORON_BOUND_1': 10594,
    'NA_SE_EV_MONKEY_VO_DAMAGE': 10595,
    'NA_SE_EV_FORT_RISING': 10596,
    'NA_SE_EV_MONKEY_VO_REWARD': 10597,
    'NA_SE_EV_WATER_PURIFICATION': 10598,
    'NA_SE_EV_OWL_WARP_SWITCH_ON': 10599,
    'NA_SE_EV_BIG_WATER_WHEEL_RR': 10600,
    'NA_SE_EV_BIG_WATER_WHEEL_LR': 10601,
    'NA_SE_EV_SMALL_WATER_WHEEL': 10602,
    'NA_SE_EV_COCK_SWITCH_ROLL': 10603,
    'NA_SE_EV_COCK_SWITCH_STOP': 10604,
    'NA_SE_EV_PIPE_STREAM_START': 10605,
    'NA_SE_EV_WATER_PILLAR': 10606,
    'NA_SE_EV_SEESAW_INCLINE': 10607,
    'NA_SE_EV_ZORA_WALK': 10608,
    'NA_SE_EV_PIRATE_WALK': 10609,
    'NA_SE_EV_PILLAR_UP_FAST': 10610,
    'NA_SE_EV_DUMMY_WATER_WHEEL_RR': 10611,
    'NA_SE_EV_DUMMY_WATER_WHEEL_LR': 10612,
    'NA_SE_EV_MUJURA_FOLLOWERS_FLY': 10613,
    'NA_SE_EV_MAKE_TURRET': 10614,
    'NA_SE_EV_CHANDELIER_ROLL': 10615,
    'NA_SE_EV_CHANDELIER_BROKEN': 10616,
    'NA_SE_EV_SINK_WOOD_FLOOR': 10617,
    'NA_SE_EV_REBOUND_WOOD_FLOOR': 10618,
    'NA_SE_EV_UFO_APPEAR': 10619,
    'NA_SE_EV_UFO_DASH': 10620,
    'NA_SE_EV_TORNADE': 10621,
    'NA_SE_EV_MILK_POT_DAMAGE': 10622,
    'NA_SE_EV_DUMMY_383': 10623,
    'NA_SE_EV_KYOJIN_SIGN': 10624,
    'NA_SE_EV_KYOJIN_GRATITUDE0': 10625,
    'NA_SE_EV_KYOJIN_GRATITUDE1': 10626,
    'NA_SE_EV_KYOJIN_GRATITUDE2': 10627,
    'NA_SE_EV_IKANA_DOOR_OPEN': 10628,
    'NA_SE_EV_IKANA_DOOR_CLOSE': 10629,
    'NA_SE_EV_MOONSTONE_FALL': 10630,
    'NA_SE_EV_COMING_FIRE': 10631,
    'NA_SE_EV_FAIRY_GROUP_FRY': 10632,
    'NA_SE_EV_FAIRY_GROUP_HEAL': 10633,
    'NA_SE_EV_WOOD_DOOR_OPEN_SPEEDY': 10634,
    'NA_SE_EV_PAMERA_WALK': 10635,
    'NA_SE_EV_G_STONE_CHANGE_COLOR': 10636,
    'NA_SE_EV_CURTAIN_DOWN': 10637,
    'NA_SE_EV_GORON_HAND_HIT': 10638,
    'NA_SE_EV_SMALL_WOODPLATE_BOUND_0': 10639,
    'NA_SE_EV_GET_UP_ON_BED': 10640,
    'NA_SE_EV_LIE_DOWN_ON_BED': 10641,
    'NA_SE_EV_BANK_MAN_HAND_HIT': 10642,
    'NA_SE_EV_HANKO': 10643,
    'NA_SE_EV_CHICK_SONG': 10644,
    'NA_SE_EV_LAND_SAND': 10645,
    'NA_SE_EV_JUMP_SAND': 10646,
    'NA_SE_EV_SECRET_LADDER_APPEAR': 10647,
    'NA_SE_EV_CLAPPING_2P': 10648,
    'NA_SE_EV_DIVE_INTO_WEED': 10649,
    'NA_SE_EV_FAIRY_SHIVER': 10650,
    'NA_SE_EV_MASK_RISING': 10651,
    'NA_SE_EV_MOON_EYE_FLASH': 10652,
    'NA_SE_EV_SLIP_MOON': 10653,
    'NA_SE_EV_FALL_POWER': 10654,
    'NA_SE_EV_BELL_DASH_NORMAL': 10655,
    'NA_SE_EV_IKANA_BLOCK_MOVE_X': 10656,
    'NA_SE_EV_IKANA_BLOCK_MOVE_Z': 10657,
    'NA_SE_EV_IKANA_BLOCK_MOVE_Y': 10658,
    'NA_SE_EV_IKANA_BLOCK_STOP_C': 10659,
    'NA_SE_EV_IKANA_BLOCK_STOP_F': 10660,
    'NA_SE_EV_BELL_ANGER': 10661,
    'NA_SE_EV_IKANA_BLOCK_SWITCH': 10662,
    'NA_SE_EV_BAT_FLY': 10663,
    'NA_SE_EV_UFO_LIGHT_BEAM': 10664,
    'NA_SE_EV_DOOR_UNLOCK': 10665,
    'NA_SE_EV_WOOD_WATER_WHEEL': 10666,
    'NA_SE_EV_CONVEYOR_SHUTTER_OPEN': 10667,
    'NA_SE_EV_CONVEYOR_SHUTTER_CLOSE': 10668,
    'NA_SE_EV_ROOM_CARTAIN': 10669,
    'NA_SE_EV_ZORA_KIDS_BORN': 10670,
    'NA_SE_EV_ZORA_KIDS_SWIM_0': 10671,
    'NA_SE_EV_ZORA_KIDS_SWIM_1': 10672,
    'NA_SE_EV_MOON_EXPLOSION': 10673,
    'NA_SE_EV_RAINBOW': 10674,
    'NA_SE_EV_OMENYA_WALK': 10675,
    'NA_SE_EV_KYOJIN_GROAN': 10676,
    'NA_SE_EV_UFO_FLY': 10677,
    'NA_SE_EV_GRASS_WALL_BROKEN': 10678,
    'NA_SE_EV_WARP_HOLE_ENERGY': 10679,
    'NA_SE_EV_BOSS_WARP_HOLE': 10680,
    'NA_SE_EV_FIREWORKS_LAUNCH': 10681,
    'NA_SE_EV_IKANA_SOUL_LV': 10682,
    'NA_SE_EV_IKANA_PURIFICATION': 10683,
    'NA_SE_EV_ZORA_KIDS_SWIM_2': 10684,
    'NA_SE_EV_DARUMA_VANISH': 10685,
    'NA_SE_EV_IKANA_SOUL_TRANSFORM': 10686,
    'NA_SE_EV_ROMANI_BOW_FLICK': 10687,
    'NA_SE_EV_WHITE_FAIRY_SHOT_DASH': 10688,
    'NA_SE_EV_BLACK_FAIRY_SHOT_DASH': 10689,
    'NA_SE_EV_SWORD_FORGE': 10690,
    'NA_SE_EV_STONEDOOR_CLOSE_S': 10691,
    'NA_SE_EV_BOTTLE_CAP_CLOSE': 10692,
    'NA_SE_EV_PAMET_ROCK_CRASH': 10693,
    'NA_SE_EV_GUILLOTINE_UP': 10694,
    'NA_SE_EV_ROCK_BROKEN2': 10695,
    'NA_SE_EV_OBJECT_STICK2': 10696,
    'NA_SE_EV_WOODBOX_BOUND2': 10697,
    'NA_SE_EV_DEMO_KID_ATOZUSARI': 10698,
    'NA_SE_EV_UNDER_WATER': 10699,
    'NA_SE_EV_FREEZE2': 10700,
    'NA_SE_EV_DEMO_KID_SAGURU': 10701,
    'NA_SE_EV_WATER_WALL3': 10702,
    'NA_SE_EV_BOMBERS_TAORE': 10703,
    'NA_SE_EN_DODO_J_WALK': 14336,
    'NA_SE_EN_DODO_J_CRY': 14337,
    'NA_SE_EN_DODO_J_FIRE': 14338,
    'NA_SE_EN_DODO_J_DAMAGE': 14339,
    'NA_SE_EN_DODO_J_DEAD': 14340,
    'NA_SE_EN_BAKUO_ROLL': 14341,
    'NA_SE_EN_MIZUBABA2_VOICE': 14342,
    'NA_SE_EN_MIZUBABA2_DAMAGE': 14343,
    'NA_SE_EN_MIBOSS_FALL_OLD_OLD': 14344,
    'NA_SE_EN_MIBOSS_DAMAGE_OLD': 14345,
    'NA_SE_EN_MIBOSS_DASH_OLD': 14346,
    'NA_SE_EN_MIBOSS_DEAD_OLD': 14347,
    'NA_SE_EN_MIBOSS_GND1_OLD': 14348,
    'NA_SE_EN_GOMA_DOWN': 14349,
    'NA_SE_EN_MIBOSS_GND2_OLD': 14350,
    'NA_SE_EN_MIBOSS_UNARI_OLD': 14351,
    'NA_SE_EN_MIBOSS_RHYTHM_OLD': 14352,
    'NA_SE_EN_MIBOSS_SWORD_OLD': 14353,
    'NA_SE_EN_ANSATSUSYA_ENTRY': 14354,
    'NA_SE_EN_MIBOSS_JUMP1': 14355,
    'NA_SE_EN_MIBOSS_JUMP2': 14356,
    'NA_SE_EN_MIBOSS_VOICE1_OLD': 14357,
    'NA_SE_EN_MIBOSS_VOICE2_OLD': 14358,
    'NA_SE_EN_MIBOSS_VOICE3_OLD': 14359,
    'NA_SE_EN_INBOSS_SAND_OLD': 14360,
    'NA_SE_EN_INBOSS_ROAR_OLD': 14361,
    'NA_SE_EN_INBOSS_DAMAGE_OLD': 14362,
    'NA_SE_EN_COMMON_WEAKENED': 14363,
    'NA_SE_EN_MIBOSS_FAINT_OLD': 14364,
    'NA_SE_EN_MIBOSS_ROLLING_OLD': 14365,
    'NA_SE_EN_MIZUBABA1_DAMAGE': 14366,
    'NA_SE_EN_MIZUBABA_DEAD': 14367,
    'NA_SE_EN_DODO_M_CRY': 14368,
    'NA_SE_EN_DODO_M_DEAD': 14369,
    'NA_SE_EN_DODO_M_MOVE': 14370,
    'NA_SE_EN_DODO_M_DOWN': 14371,
    'NA_SE_EN_DODO_M_UP': 14372,
    'NA_SE_EN_MIZUBABA_TRANSFORM': 14373,
    'NA_SE_EN_DODO_M_EAT': 14374,
    'NA_SE_EN_MIZUBABA2_WALK': 14375,
    'NA_SE_EN_BOMCHU_WALK': 14376,
    'NA_SE_EN_RIZA_CRY': 14377,
    'NA_SE_EN_RIZA_ATTACK': 14378,
    'NA_SE_EN_RIZA_DAMAGE': 14379,
    'NA_SE_EN_RIZA_WARAU': 14380,
    'NA_SE_EN_RIZA_DEAD': 14381,
    'NA_SE_EN_RIZA_WALK': 14382,
    'NA_SE_EN_RIZA_JUMP': 14383,
    'NA_SE_EN_STALKID_WALK': 14384,
    'NA_SE_EN_STALKID_ATTACK': 14385,
    'NA_SE_EN_STALKID_DAMAGE': 14386,
    'NA_SE_EN_STALKID_DEAD': 14387,
    'NA_SE_EN_FLOORMASTER_SLIDING': 14388,
    'NA_SE_EN_TEKU_WALK_WATER': 14389,
    'NA_SE_EN_LIGHT_ARROW_HIT': 14390,
    'NA_SE_EN_MIZUBABA2_ATTACK': 14391,
    'NA_SE_EN_STAL_WARAU': 14392,
    'NA_SE_EN_STAL_SAKEBI': 14393,
    'NA_SE_EN_STAL_DAMAGE': 14394,
    'NA_SE_EN_STAL_DEAD': 14395,
    'NA_SE_EN_WOLFOS_APPEAR': 14396,
    'NA_SE_EN_STAL_WALK': 14397,
    'NA_SE_EN_WOLFOS_CRY': 14398,
    'NA_SE_EN_WOLFOS_ATTACK': 14399,
    'NA_SE_EN_FFLY_ATTACK': 14400,
    'NA_SE_EN_FFLY_FLY': 14401,
    'NA_SE_EN_FFLY_DEAD': 14402,
    'NA_SE_EN_WOLFOS_DAMAGE': 14403,
    'NA_SE_EN_AMOS_WALK': 14404,
    'NA_SE_EN_AMOS_WAVE': 14405,
    'NA_SE_EN_EYEGOLE_DEAD': 14406,
    'NA_SE_EN_EYEGOLE_DAMAGE': 14407,
    'NA_SE_EN_AMOS_VOICE': 14408,
    'NA_SE_EN_KUSAMUSHI_VIBE': 14409,
    'NA_SE_EN_BEE_FLY': 14410,
    'NA_SE_EN_WOLFOS_DEAD': 14411,
    'NA_SE_EN_COMMON_E_BALL': 14412,
    'NA_SE_EN_COMMON_THUNDER_THR': 14413,
    'NA_SE_EN_COMMON_E_BALL_HIT': 14414,
    'NA_SE_EN_COMMON_ELEC_ARK': 14415,
    'NA_SE_EN_SUISEN_EAT': 14416,
    'NA_SE_EN_SUISEN_DEAD': 14417,
    'NA_SE_EN_COMMON_E_BALL_THR': 14418,
    'NA_SE_EN_UTSUBO_APPEAR': 14419,
    'NA_SE_EN_BOMCHU_VOICE': 14420,
    'NA_SE_EN_BOMCHU_AIM': 14421,
    'NA_SE_EN_BOMCHU_RUN': 14422,
    'NA_SE_EN_UTSUBO_BACK': 14423,
    'NA_SE_EN_DODO_J_BREATH': 14424,
    'NA_SE_EN_DODO_J_TAIL': 14425,
    'NA_SE_EN_WOLFOS_WALK': 14426,
    'NA_SE_EN_DODO_J_EAT': 14427,
    'NA_SE_EN_DEKU_MOUTH': 14428,
    'NA_SE_EN_DEKU_ATTACK': 14429,
    'NA_SE_EN_DEKU_DAMAGE': 14430,
    'NA_SE_EN_DEKU_DEAD': 14431,
    'NA_SE_EN_MIZUBABA1_MOUTH': 14432,
    'NA_SE_EN_MIZUBABA1_ATTACK': 14433,
    'NA_SE_EN_DEKU_JR_DEAD': 14434,
    'NA_SE_EN_DEKU_SCRAPE': 14435,
    'NA_SE_EN_TAIL_FLY': 14436,
    'NA_SE_EN_TAIL_CRY': 14437,
    'NA_SE_EN_TAIL_DEAD': 14438,
    'NA_SE_EN_GOLON_STAND_IMT': 14439,
    'NA_SE_EN_STALTU_DOWN': 14440,
    'NA_SE_EN_STALTU_UP': 14441,
    'NA_SE_EN_STALTU_LAUGH': 14442,
    'NA_SE_EN_STALTU_DAMAGE': 14443,
    'NA_SE_EN_TEKU_JUMP': 14444,
    'NA_SE_EN_TEKU_DAMAGE': 14445,
    'NA_SE_EN_TEKU_DEAD': 14446,
    'NA_SE_EN_TEKU_WALK': 14447,
    'NA_SE_EN_PO_KANTERA': 14448,
    'NA_SE_EN_PO_FLY': 14449,
    'NA_SE_EN_PO_AWAY': 14450,
    'NA_SE_EN_STALKIDS_APPEAR': 14451,
    'NA_SE_EN_PO_DISAPPEAR': 14452,
    'NA_SE_EN_PO_DAMAGE': 14453,
    'NA_SE_EN_PO_DEAD': 14454,
    'NA_SE_EN_WIZ_DISAPPEAR': 14455,
    'NA_SE_EN_EXTINCT': 14456,
    'NA_SE_EN_GOLON_LAND_BIG': 14457,
    'NA_SE_EN_GERUDOFT_DOWN': 14458,
    'NA_SE_EN_EYEGOLE_ATTACK': 14459,
    'NA_SE_EN_NUTS_UP': 14460,
    'NA_SE_EN_NUTS_DOWN': 14461,
    'NA_SE_EN_NUTS_THROW': 14462,
    'NA_SE_EN_NUTS_WALK': 14463,
    'NA_SE_EN_NUTS_DAMAGE': 14464,
    'NA_SE_EN_NUTS_DEAD': 14465,
    'NA_SE_EN_NUT_FAINT': 14466,
    'NA_SE_EN_PO_BIG_GET': 14467,
    'NA_SE_EN_STALTU_ROLL': 14468,
    'NA_SE_EN_STALTU_DEAD': 14469,
    'NA_SE_EN_PO_SISTER_DEAD': 14470,
    'NA_SE_EN_BARI_SPLIT': 14471,
    'NA_SE_EN_LAST1_GROW_HEAD': 14472,
    'NA_SE_EN_NUTS_VOICE': 14473,
    'NA_SE_EN_TEKU_LAND_WATER': 14474,
    'NA_SE_EN_LAST_DAMAGE': 14475,
    'NA_SE_EN_STALWALL_ROLL': 14476,
    'NA_SE_EN_STALWALL_DASH': 14477,
    'NA_SE_EN_TEKU_JUMP_WATER': 14478,
    'NA_SE_EN_TEKU_LAND_WATER2': 14479,
    'NA_SE_EN_FALL_AIM': 14480,
    'NA_SE_EN_FALL_UP': 14481,
    'NA_SE_EN_FALL_CATCH': 14482,
    'NA_SE_EN_FALL_LAND': 14483,
    'NA_SE_EN_FALL_WALK': 14484,
    'NA_SE_EN_FALL_DAMAGE': 14485,
    'NA_SE_EN_DAIOCTA_REVERSE': 14486,
    'NA_SE_EN_KAICHO_FLUTTER': 14487,
    'NA_SE_EN_BIRI_FLY': 14488,
    'NA_SE_EN_BIRI_JUMP': 14489,
    'NA_SE_EN_BIRI_SPARK': 14490,
    'NA_SE_EN_BIRI_DEAD': 14491,
    'NA_SE_EN_COMMON_WATER_DEEP': 14492,
    'NA_SE_EN_BARI_ROLL': 14493,
    'NA_SE_EN_COMMON_FREEZE': 14494,
    'NA_SE_EN_BARI_DEAD': 14495,
    'NA_SE_EN_BATTA_FLY': 14496,
    'NA_SE_EN_BATTA_ATTACK': 14497,
    'NA_SE_EN_BATTA_DAMAGE': 14498,
    'NA_SE_EN_BATTA_DEAD': 14499,
    'NA_SE_EN_WIZ_UNARI': 14500,
    'NA_SE_EN_WIZ_RUN': 14501,
    'NA_SE_EN_WIZ_VOICE': 14502,
    'NA_SE_EN_WIZ_LAUGH': 14503,
    'NA_SE_EN_WIZ_ATTACK': 14504,
    'NA_SE_EN_WIZ_DAMAGE': 14505,
    'NA_SE_EN_WIZ_DEAD': 14506,
    'NA_SE_EN_WIZ_EXP': 14507,
    'NA_SE_EN_DAIOCTA_DEAD': 14508,
    'NA_SE_EN_DAIOCTA_DEAD2': 14509,
    'NA_SE_EN_FANTOM_DAMAGE': 14510,
    'NA_SE_EN_DAIOCTA_DAMAGE': 14511,
    'NA_SE_EN_WIZ_LAUGH2': 14512,
    'NA_SE_EN_GOLON_SIT_IMT': 14513,
    'NA_SE_EN_FANTOM_VOICE': 14514,
    'NA_SE_EN_KAICHO_DAMAGE': 14515,
    'NA_SE_EN_GOLON_COLD': 14516,
    'NA_SE_EN_GOLON_JUMP': 14517,
    'NA_SE_EN_KAICHO_CRY': 14518,
    'NA_SE_EN_KAICHO_ATTACK': 14519,
    'NA_SE_EN_GOLON_WALK': 14520,
    'NA_SE_EN_SLIME_JUMP': 14521,
    'NA_SE_EN_SLIME_DAMAGE': 14522,
    'NA_SE_EN_SLIME_BREAK': 14523,
    'NA_SE_EN_KUROSUKE_MOVE': 14524,
    'NA_SE_EN_KUROSUKE_ATTACK': 14525,
    'NA_SE_EN_SLIME_DEAD': 14526,
    'NA_SE_EN_SLIME_DEFENCE': 14527,
    'NA_SE_EN_OCTAROCK_ROCK': 14528,
    'NA_SE_EN_COMMON_WATER_SLW': 14529,
    'NA_SE_EN_OCTAROCK_JUMP': 14530,
    'NA_SE_EN_DAIOCTA_LAND': 14531,
    'NA_SE_EN_DAIOCTA_SINK': 14532,
    'NA_SE_EN_COMMON_WATER_MID': 14533,
    'NA_SE_EN_OCTAROCK_DEAD1': 14534,
    'NA_SE_EN_OCTAROCK_DEAD2': 14535,
    'NA_SE_EN_BUBLE_WING': 14536,
    'NA_SE_EN_BUBLE_MOUTH': 14537,
    'NA_SE_EN_BUBLE_LAUGH': 14538,
    'NA_SE_EN_BUBLE_BITE': 14539,
    'NA_SE_EN_BUBLE_UP': 14540,
    'NA_SE_EN_BUBLE_DOWN': 14541,
    'NA_SE_EN_BUBLE_DEAD': 14542,
    'NA_SE_EN_BUBLEFALL_FIRE': 14543,
    'NA_SE_EN_UTSUBO_DEAD': 14544,
    'NA_SE_EN_UTSUBO_DAMAGE': 14545,
    'NA_SE_EN_FROG_REAL': 14546,
    'NA_SE_EN_FROG_DAMAGE': 14547,
    'NA_SE_EN_B_SLIME_EAT': 14548,
    'NA_SE_EN_B_SLIME_LAUGH': 14549,
    'NA_SE_EN_FROG_DEAD': 14550,
    'NA_SE_EN_UTSUBO_BITE': 14551,
    'NA_SE_EN_B_SLIME_REVERSE': 14552,
    'NA_SE_EN_SLIME_JUMP1': 14553,
    'NA_SE_EN_SLIME_JUMP2': 14554,
    'NA_SE_EN_B_SLIME_BREAK': 14555,
    'NA_SE_EN_BARI_DAMAGE': 14556,
    'NA_SE_EN_HIPLOOP_LAND': 14557,
    'NA_SE_EN_MOFER_CORE_MOVE_WT': 14558,
    'NA_SE_EN_MOFER_CORE_SMJUMP': 14559,
    'NA_SE_EN_MONBLIN_GNDWAVE': 14560,
    'NA_SE_EN_MONBLIN_HAM_DOWN': 14561,
    'NA_SE_EN_MONBLIN_HAM_UP': 14562,
    'NA_SE_EN_BUBLE_DAMAGE': 14563,
    'NA_SE_EN_REDEAD_CRY': 14564,
    'NA_SE_EN_REDEAD_AIM': 14565,
    'NA_SE_EN_REDEAD_DAMAGE': 14566,
    'NA_SE_EN_REDEAD_DEAD': 14567,
    'NA_SE_EN_REDEAD_ATTACK': 14568,
    'NA_SE_EN_GOLON_KID_SOB': 14569,
    'NA_SE_EN_GOLON_KID_CRY': 14570,
    'NA_SE_EN_KAICHO_DEAD': 14571,
    'NA_SE_EN_PO_LAUGH': 14572,
    'NA_SE_EN_PO_CRY': 14573,
    'NA_SE_EN_PO_ROLL': 14574,
    'NA_SE_EN_PO_LAUGH2': 14575,
    'NA_SE_EN_GOLON_ROLLING': 14576,
    'NA_SE_EN_GOLON_READY': 14577,
    'NA_SE_EN_GOLON_DASH': 14578,
    'NA_SE_EN_PAMET_VOICE': 14579,
    'NA_SE_EN_PAMET_ROLL': 14580,
    'NA_SE_EN_PAMET_WALK': 14581,
    'NA_SE_EN_PAMET_ROAR': 14582,
    'NA_SE_EN_PAMET_WAKEUP': 14583,
    'NA_SE_EN_PAMET_REVERSE': 14584,
    'NA_SE_EN_PAMET_DAMAGE': 14585,
    'NA_SE_EN_PAMET_DEAD': 14586,
    'NA_SE_EN_BAKUO_VOICE': 14587,
    'NA_SE_EN_GOLON_WAKE_UP': 14588,
    'NA_SE_EN_GOLON_SIT_DOWN': 14589,
    'NA_SE_EN_DAIGOLON_SLEEP3': 14590,
    'NA_SE_EN_CHICKEN_FLUTTER': 14591,
    'NA_SE_EN_KOUME_ILL': 14592,
    'NA_SE_EN_KOUME_REGAIN': 14593,
    'NA_SE_EN_KOUME_DRINK': 14594,
    'NA_SE_EN_KOUME_LAUGH': 14595,
    'NA_SE_EN_KOUME_FLY': 14596,
    'NA_SE_EN_KOUME_AWAY': 14597,
    'NA_SE_EN_KOUME_MAGIC': 14598,
    'NA_SE_EN_DAIGOLON_SLEEP2': 14599,
    'NA_SE_EN_STALKIDS_JUMP': 14600,
    'NA_SE_EN_STALKIDS_FADEOUT': 14601,
    'NA_SE_EN_STALKIDS_LAUGH': 14602,
    'NA_SE_EN_STALKIDS_SHAKEHEAD': 14603,
    'NA_SE_EN_STALKIDS_ONGND': 14604,
    'NA_SE_EN_STALKIDS_SURPRISED': 14605,
    'NA_SE_EN_STALKIDS_WALK': 14606,
    'NA_SE_EN_STALKIDS_REVERSE': 14607,
    'NA_SE_EN_STALKIDS_FLOAT': 14608,
    'NA_SE_EN_EYEGOLE_EYE': 14609,
    'NA_SE_EN_STALKIDS_CAUGHT': 14610,
    'NA_SE_EN_STALKIDS_MASK_ON': 14611,
    'NA_SE_EN_TWINROBA_CUTBODY': 14612,
    'NA_SE_EN_STALKIDS_MASK_OFF': 14613,
    'NA_SE_EN_STALKIDS_RIDE': 14614,
    'NA_SE_EN_DEKNUTS_DANCE': 14615,
    'NA_SE_EN_DEKNUTS_DANCE1': 14616,
    'NA_SE_EN_DEKNUTS_DANCE2': 14617,
    'NA_SE_EN_DEKNUTS_DANCE_BIG': 14618,
    'NA_SE_EN_EYEGOLE_BEAM': 14619,
    'NA_SE_EN_GOLON_EYE_BIG': 14620,
    'NA_SE_EN_GOLON_GOOD_BIG': 14621,
    'NA_SE_EN_STALKIDS_LAUGH_MID': 14622,
    'NA_SE_EN_STALKIDS_FLOAT_COPY': 14623,
    'NA_SE_EN_STALKIDS_TURN': 14624,
    'NA_SE_EN_STALKIDS_DAMAGE': 14625,
    'NA_SE_EN_STALKIDS_SCREAM': 14626,
    'NA_SE_EN_STALKIDS_OTEDAMA2': 14627,
    'NA_SE_EN_STALKIDS_STRETCH': 14628,
    'NA_SE_EN_STALKIDS_LAUGH_MD2': 14629,
    'NA_SE_EN_OWL_FLUTTER': 14630,
    'NA_SE_EN_VALVAISA_LAND': 14631,
    'NA_SE_EN_IRONNACK_WALK': 14632,
    'NA_SE_EN_IRONNACK_SWING_AXE': 14633,
    'NA_SE_EN_STALKIDS_OTEDAMA1': 14634,
    'NA_SE_EN_PAMET_CUTTER_ON': 14635,
    'NA_SE_EN_IRONNACK_ARMOR_OFF_DEMO': 14636,
    'NA_SE_EN_PAMET_CUTTER_OFF': 14637,
    'NA_SE_EN_B_SLIME_JUMP1': 14638,
    'NA_SE_EN_B_SLIME_JUMP2': 14639,
    'NA_SE_EN_FLOORMASTER_ATTACK': 14640,
    'NA_SE_EN_FLOORMASTER_SM_WALK': 14641,
    'NA_SE_EN_FLOORMASTER_SM_DEAD': 14642,
    'NA_SE_EN_FLOORMASTER_RESTORE': 14643,
    'NA_SE_EN_FLOORMASTER_EXPAND': 14644,
    'NA_SE_EN_KUSAMUSHI_HIDE': 14645,
    'NA_SE_EN_FLOORMASTER_SM_STICK': 14646,
    'NA_SE_EN_FLOORMASTER_SM_LAND': 14647,
    'NA_SE_EN_B_SLIME_COMBINE': 14648,
    'NA_SE_EN_B_SLIME_PUNCH_MOVE': 14649,
    'NA_SE_EN_IRONNACK_ARMOR_HIT': 14650,
    'NA_SE_EN_CUTBODY': 14651,
    'NA_SE_EN_LAST1_TRANSFORM': 14652,
    'NA_SE_EN_LAST1_DEMO_BREAK': 14653,
    'NA_SE_EN_LAST1_DEMO_WALL': 14654,
    'NA_SE_EN_B_PAMET_BREAK': 14655,
    'NA_SE_EN_KONB_DEMO_MOVE_OLD': 14656,
    'NA_SE_EN_KONB_JUMP_OLD': 14657,
    'NA_SE_EN_KONB_SINK_OLD': 14658,
    'NA_SE_EN_UTSUBO_EAT': 14659,
    'NA_SE_EN_YMAJIN_HOLD_SNOW': 14660,
    'NA_SE_EN_KONB_DAMAGE_OLD': 14661,
    'NA_SE_EN_KONB_DEAD_OLD': 14662,
    'NA_SE_EN_KONB_BOUND_OLD': 14663,
    'NA_SE_EN_AWA_BOUND': 14664,
    'NA_SE_EN_AWA_BREAK': 14665,
    'NA_SE_EN_ICEB_FOOTSTEP_OLD': 14666,
    'NA_SE_EN_COMMON_THUNDER': 14667,
    'NA_SE_EN_ICEB_CRY_OLD': 14668,
    'NA_SE_EN_ICEB_STEAM_LONG_OLD': 14669,
    'NA_SE_EN_ICEB_STEAMS_DEMO_OLD': 14670,
    'NA_SE_EN_ICEB_STEAM_DEMO_UP_OLD': 14671,
    'NA_SE_EN_ICEB_DEAD_OLD': 14672,
    'NA_SE_EN_ICEB_DAMAGE_OLD': 14673,
    'NA_SE_EN_KONB_INIT_OLD': 14674,
    'NA_SE_EN_KONB_DEAD2_OLD': 14675,
    'NA_SE_EN_PIHAT_UP': 14676,
    'NA_SE_EN_PIHAT_FLY': 14677,
    'NA_SE_EN_PIHAT_DAMAGE': 14678,
    'NA_SE_EN_PIHAT_LAND': 14679,
    'NA_SE_EN_KONB_BOUND2_OLD': 14680,
    'NA_SE_EN_KONB_DEAD_JUMP_OLD': 14681,
    'NA_SE_EN_KONB_DEAD_JUMP2_OLD': 14682,
    'NA_SE_EN_FROG_JUMP': 14683,
    'NA_SE_EN_FROG_GREET': 14684,
    'NA_SE_EN_FROG_HOLD_SLIME': 14685,
    'NA_SE_EN_FROG_THROW_SLIME': 14686,
    'NA_SE_EN_FROG_JUMP_MID': 14687,
    'NA_SE_EN_KONB_BITE_OLD': 14688,
    'NA_SE_EN_FROG_PUNCH1': 14689,
    'NA_SE_EN_FROG_PUNCH2': 14690,
    'NA_SE_EN_UTSUBO_APPEAR_TRG': 14691,
    'NA_SE_EN_FROG_DOWN': 14692,
    'NA_SE_EN_FROG_JUMP_ABOVE': 14693,
    'NA_SE_EN_FROG_KICK': 14694,
    'NA_SE_EN_YMAJIN_MINI_HOLD': 14695,
    'NA_SE_EN_YMAJIN_MINI_THROW': 14696,
    'NA_SE_EN_YMAJIN_MOVE': 14697,
    'NA_SE_EN_YMAJIN_MINI_MOVE': 14698,
    'NA_SE_EN_YMAJIN_SURFACE': 14699,
    'NA_SE_EN_YMAJIN_HIDE': 14700,
    'NA_SE_EN_YMAJIN_SPLIT': 14701,
    'NA_SE_EN_YMAJIN_UNITE': 14702,
    'NA_SE_EN_YMAJIN_DEAD_BREAK': 14703,
    'NA_SE_EN_BIMOS_ROLL_HEAD': 14704,
    'NA_SE_EN_BIMOS_LAZER': 14705,
    'NA_SE_EN_BIMOS_LAZER_GND': 14706,
    'NA_SE_EN_BIMOS_AIM': 14707,
    'NA_SE_EN_BUBLEWALK_WALK': 14708,
    'NA_SE_EN_BUBLEWALK_AIM': 14709,
    'NA_SE_EN_BUBLEWALK_REVERSE': 14710,
    'NA_SE_EN_BUBLEWALK_DAMAGE': 14711,
    'NA_SE_EN_BUBLEWALK_DEAD': 14712,
    'NA_SE_EN_HIPLOOP_RUN': 14713,
    'NA_SE_EN_HIPLOOP_PAUSE': 14714,
    'NA_SE_EN_HIPLOOP_MASC_OFF': 14715,
    'NA_SE_EN_HIPLOOP_FOOT': 14716,
    'NA_SE_EN_HIPLOOP_DAMAGE': 14717,
    'NA_SE_EN_HIPLOOP_DEAD': 14718,
    'NA_SE_EN_HIPLOOP_FOOTSTEP': 14719,
    'NA_SE_EN_DEKUHIME_WALK': 14720,
    'NA_SE_EN_DEKUHIME_TURN': 14721,
    'NA_SE_EN_DEKUHIME_GREET': 14722,
    'NA_SE_EN_DEKUHIME_GREET2': 14723,
    'NA_SE_EN_PIHAT_SM_FLY': 14724,
    'NA_SE_EN_PIHAT_SM_DEAD': 14725,
    'NA_SE_EN_STALKID_APPEAR': 14726,
    'NA_SE_EN_AKINDONUTS_HIDE': 14727,
    'NA_SE_EN_RIVA_DAMAGE': 14728,
    'NA_SE_EN_RIVA_DEAD': 14729,
    'NA_SE_EN_RIVA_MOVE': 14730,
    'NA_SE_EN_DEKUHIME_VOICE_SAD': 14731,
    'NA_SE_EN_DEKUHIME_VOICE_JOY': 14732,
    'NA_SE_EN_NUTS_JUMP': 14733,
    'NA_SE_EN_NUTS_CLOTHES': 14734,
    'NA_SE_EN_SITSUJI_VOICE': 14735,
    'NA_SE_EN_LIKE_WALK': 14736,
    'NA_SE_EN_LIKE_UNARI': 14737,
    'NA_SE_EN_SUISEN_DRINK': 14738,
    'NA_SE_EN_EYEGOLE_DEMO_EYE': 14739,
    'NA_SE_EN_SUISEN_THROW': 14740,
    'NA_SE_EN_LIKE_DAMAGE': 14741,
    'NA_SE_EN_LIKE_DEAD': 14742,
    'NA_SE_EN_MGANON_SWORD': 14743,
    'NA_SE_EN_PIRATE_ATTACK': 14744,
    'NA_SE_EN_PIRATE_DAMAGE': 14745,
    'NA_SE_EN_PIRATE_DEAD': 14746,
    'NA_SE_EN_MB_MOTH_FLY': 14747,
    'NA_SE_EN_MB_MOTH_DEAD': 14748,
    'NA_SE_EN_MB_INSECT_WALK': 14749,
    'NA_SE_EN_B_PAMET_ROLL': 14750,
    'NA_SE_EN_FROG_VOICE1': 14751,
    'NA_SE_EN_GERUDOFT_WALK': 14752,
    'NA_SE_EN_FROG_VOICE2': 14753,
    'NA_SE_EN_B_PAMET_VOICE': 14754,
    'NA_SE_EN_B_PAMET_REVERSE': 14755,
    'NA_SE_EN_FREEZAD_BREATH': 14756,
    'NA_SE_EN_FREEZAD_DAMAGE': 14757,
    'NA_SE_EN_FREEZAD_DEAD': 14758,
    'NA_SE_EN_DEKUHIMA_VOICE_HURY': 14759,
    'NA_SE_EN_KINGNUTS_VOICE': 14760,
    'NA_SE_EN_FROG_RUNAWAY': 14761,
    'NA_SE_EN_LAST3_DEAD_DEAD1_OLD': 14762,
    'NA_SE_EN_LAST3_DEAD_DEAD2_OLD': 14763,
    'NA_SE_EN_FROG_RUNAWAY2': 14764,
    'NA_SE_EN_DAIGOLON_SLEEP1': 14765,
    'NA_SE_EN_IRONNACK_HIT_GND': 14766,
    'NA_SE_EN_LAST3_DEAD_WIND1_OLD': 14767,
    'NA_SE_EN_TWINROBA_LAUGH': 14768,
    'NA_SE_EN_TWINROBA_LAUGH2': 14769,
    'NA_SE_EN_IRONNACK_PULLOUT': 14770,
    'NA_SE_EN_TWINROBA_SHOOT_VOICE': 14771,
    'NA_SE_EN_LAST3_DEAD_WIND2_OLD': 14772,
    'NA_SE_EN_LAST3_DEAD_WIND3_OLD': 14773,
    'NA_SE_EN_LAST3_DEAD_LIGHTS_OLD': 14774,
    'NA_SE_EN_PIRATE_BREATH': 14775,
    'NA_SE_EN_LAST3_DEAD_ROD': 14776,
    'NA_SE_EN_LAST2_SHOUT': 14777,
    'NA_SE_EN_LAST2_PUMP_UP_OLD': 14778,
    'NA_SE_EN_LAST2_GROW_HEAD_OLD': 14779,
    'NA_SE_EN_LAST2_HEARTBEAT_OLD': 14780,
    'NA_SE_EN_ANSATSUSYA_MOVING': 14781,
    'NA_SE_EN_ANSATSUSYA_DASH_2': 14782,
    'NA_SE_EN_LAST3_DEAD_FLOAT': 14783,
    'NA_SE_EN_ANSATSUSYA_CRYING': 14784,
    'NA_SE_EN_ANSATSUSYA_SKIP': 14785,
    'NA_SE_EN_STALTURA_APPEAR': 14786,
    'NA_SE_EN_ANSATSUSYA_JUMP': 14787,
    'NA_SE_EN_ANSATSUSYA_FALL': 14788,
    'NA_SE_EN_ANSATSUSYA_DAMAGE': 14789,
    'NA_SE_EN_ANSATSUSYA_DEAD': 14790,
    'NA_SE_EN_ANSATSUSYA_SWORD': 14791,
    'NA_SE_EN_BAKUO_DEAD': 14792,
    'NA_SE_EN_BAKUO_APPEAR': 14793,
    'NA_SE_EN_LAST3_ROD_WIND_OLD': 14794,
    'NA_SE_EN_LAST3_ROD_FLOOR_OLD': 14795,
    'NA_SE_EN_LAST3_ROD_DANCE_OLD': 14796,
    'NA_SE_EN_LAST3_ROD_HOP_OLD': 14797,
    'NA_SE_EN_LAST3_ROD_HOP2_OLD': 14798,
    'NA_SE_EN_GANON_RESTORE': 14799,
    'NA_SE_EN_GOLON_CIRCLE': 14800,
    'NA_SE_EN_GOLON_CIRCLE_OFF': 14801,
    'NA_SE_EN_LAST1_BLOW_OLD': 14802,
    'NA_SE_EN_LAST1_BEAM_OLD': 14803,
    'NA_SE_EN_LAST1_ATTACK_OLD': 14804,
    'NA_SE_EN_LAST1_DAMAGE1_OLD': 14805,
    'NA_SE_EN_LAST1_DAMAGE2_OLD': 14806,
    'NA_SE_EN_LAST1_FALL_OLD': 14807,
    'NA_SE_EN_MGANON_STAND': 14808,
    'NA_SE_EN_LAST2_FIRE_OLD': 14809,
    'NA_SE_EN_STALGOLD_ROLL': 14810,
    'NA_SE_EN_LAST2_WALK_OLD': 14811,
    'NA_SE_EN_LAST2_WAIT_OLD': 14812,
    'NA_SE_EN_LAST2_JUMP_OLD': 14813,
    'NA_SE_EN_LAST2_BIRD_OLD': 14814,
    'NA_SE_EN_LAST2_BIRD2_OLD': 14815,
    'NA_SE_EN_STALTU_WAVE': 14816,
    'NA_SE_EN_STALTU_DOWN_SET': 14817,
    'NA_SE_EN_DEKU_WAKEUP': 14818,
    'NA_SE_EN_LAST2_WALK2_OLD': 14819,
    'NA_SE_EN_LAST1_FLOAT_OLD': 14820,
    'NA_SE_EN_LAST1_ATTACK_2ND_OLD': 14821,
    'NA_SE_EN_LAST1_ROLLING_OLD': 14822,
    'NA_SE_EN_LAST3_GET_LINK_OLD': 14823,
    'NA_SE_EN_PO_BIG_CRY': 14824,
    'NA_SE_EN_STALTURA_BOUND': 14825,
    'NA_SE_EN_STALGOLD_UP_CRY': 14826,
    'NA_SE_EN_GOLON_CRY': 14827,
    'NA_SE_EN_LAST3_ROD_SOFT': 14828,
    'NA_SE_EN_LAST3_ROD_MID_OLD': 14829,
    'NA_SE_EN_RIVA_BIG_APPEAR': 14830,
    'NA_SE_EN_LAST3_ROD_HARD': 14831,
    'NA_SE_EN_MUSI_WALK': 14832,
    'NA_SE_EN_LAST3_COIL_ATTACK_OLD': 14833,
    'NA_SE_EN_STALWALL_LAUGH': 14834,
    'NA_SE_EN_PIRANHA_EXIST': 14835,
    'NA_SE_EN_PIRANHA_ATTACK': 14836,
    'NA_SE_EN_PIRANHA_DEAD': 14837,
    'NA_SE_EN_KINGNUTS_DAMAGE': 14838,
    'NA_SE_EN_COMMON_DEADLIGHT': 14839,
    'NA_SE_EN_GOLONKID_WALK': 14840,
    'NA_SE_EN_YMAJIN_MINI_DAMAGE': 14841,
    'NA_SE_EN_YMAJIN_DAMAGE': 14842,
    'NA_SE_EN_KOTAKE_SURPRISED': 14843,
    'NA_SE_EN_HANDW_GET': 14844,
    'NA_SE_EN_HANDW_RELEASE': 14845,
    'NA_SE_EN_SLIME_SURFACE': 14846,
    'NA_SE_EN_KOTAKE_SLEEP': 14847,
    'NA_SE_EN_KOTAKE_SURPRISED2': 14848,
    'NA_SE_EN_NEMURI_SLEEP': 14849,
    'NA_SE_EN_LAST1_DEAD_OLD': 14850,
    'NA_SE_EN_GOLON_SIRLOIN_ROLL': 14851,
    'NA_SE_EN_GOLON_VOICE_EATFULL': 14852,
    'NA_SE_EN_GOLON_SIRLOIN_EAT': 14853,
    'NA_SE_EN_EYEGOLE_WALK': 14854,
    'NA_SE_EN_EYEGOLE_STAND': 14855,
    'NA_SE_EN_EYEGOLE_SIT': 14856,
    'NA_SE_EN_INVADER_DEAD': 14857,
    'NA_SE_EN_FOLLOWERS_BEAM_PRE': 14858,
    'NA_SE_EN_FOLLOWERS_BEAM': 14859,
    'NA_SE_EN_FOLLOWERS_DAMAGE': 14860,
    'NA_SE_EN_FOLLOWERS_DEAD': 14861,
    'NA_SE_EN_INBOSS_DEAD_PRE2_OLD': 14862,
    'NA_SE_EN_IKURA_JUMP1': 14863,
    'NA_SE_EN_IKURA_JUMP2': 14864,
    'NA_SE_EN_IKURA_DAMAGE': 14865,
    'NA_SE_EN_IKURA_DEAD': 14866,
    'NA_SE_EN_ME_DAMAGE': 14867,
    'NA_SE_EN_ME_DEAD': 14868,
    'NA_SE_EN_ME_EXIST': 14869,
    'NA_SE_EN_ME_ATTACK': 14870,
    'NA_SE_EN_GOLONKID_SOB_TALK': 14871,
    'NA_SE_EN_GOLONKID_YAWN': 14872,
    'NA_SE_EN_GOLONKID_SNORE': 14873,
    'NA_SE_EN_GOLON_SNORE1': 14874,
    'NA_SE_EN_GOLON_SNORE2': 14875,
    'NA_SE_EN_BUBLEFALL_APPEAR': 14876,
    'NA_SE_EN_INBOSS_DEAD_OLD': 14877,
    'NA_SE_EN_LAST1_BEAM2_OLD': 14878,
    'NA_SE_EN_COMMON_EXTINCT_LEV': 14879,
    'NA_SE_EN_BOSU_HEAD_MID': 14880,
    'NA_SE_EN_BOSU_HEAD_SHORT': 14881,
    'NA_SE_EN_DEBU_HEAD_MID': 14882,
    'NA_SE_EN_DEBU_HEAD_SHORT': 14883,
    'NA_SE_EN_YASE_HEAD_MID': 14884,
    'NA_SE_EN_YASE_HEAD_SHORT': 14885,
    'NA_SE_EN_BOSU_WALK': 14886,
    'NA_SE_EN_DEBU_WALK': 14887,
    'NA_SE_EN_YASE_WALK': 14888,
    'NA_SE_EN_BOSU_SIT': 14889,
    'NA_SE_EN_BOSU_STAND': 14890,
    'NA_SE_EN_BOSU_HAND': 14891,
    'NA_SE_EN_LAST3_KOMA_OLD': 14892,
    'NA_SE_EN_KONB_PREATTACK_OLD': 14893,
    'NA_SE_EN_BOSU_SHOCK': 14894,
    'NA_SE_EN_BOSU_SHIT': 14895,
    'NA_SE_EN_BOSU_ATTACK': 14896,
    'NA_SE_EN_BOSU_CYNICAL': 14897,
    'NA_SE_EN_BOSU_LAUGH': 14898,
    'NA_SE_EN_BOSU_LAUGH_DEMO': 14899,
    'NA_SE_EN_DEBU_ATTACK': 14900,
    'NA_SE_EN_DEBU_LAUGH': 14901,
    'NA_SE_EN_DEBU_PAUSE': 14902,
    'NA_SE_EN_YASE_ATTACK': 14903,
    'NA_SE_EN_YASE_LAUGH': 14904,
    'NA_SE_EN_YASE_PAUSE': 14905,
    'NA_SE_EN_BOSU_DAMAGE': 14906,
    'NA_SE_EN_DEBU_DAMAGE': 14907,
    'NA_SE_EN_YASE_DAMAGE': 14908,
    'NA_SE_EN_BOSU_DEAD': 14909,
    'NA_SE_EN_DEBU_DEAD': 14910,
    'NA_SE_EN_YASE_DEAD': 14911,
    'NA_SE_EN_DEBU_PAUSE_K': 14912,
    'NA_SE_EN_DEBU_LAUGH_SHORT_K': 14913,
    'NA_SE_EN_DEBU_LAUGH_K': 14914,
    'NA_SE_EN_YASE_PAUSE_K': 14915,
    'NA_SE_EN_YASE_LAUGH_K': 14916,
    'NA_SE_EN_BOSU_LAUGH_DEMO_K': 14917,
    'NA_SE_EN_DEBU_LAUGH_SHORT': 14918,
    'NA_SE_EN_BOSU_LAUGH_K': 14919,
    'NA_SE_EN_DEBU_ATTACK_W': 14920,
    'NA_SE_EN_YASE_ATTACK_W': 14921,
    'NA_SE_EN_BOSU_ATTACK_W': 14922,
    'NA_SE_EN_STAL_FREEZE_LIGHTS': 14923,
    'NA_SE_EN_BOSU_ATTACK_K': 14924,
    'NA_SE_EN_BOSU_SWORD': 14925,
    'NA_SE_EN_KONB_JUMP_LEV_OLD': 14926,
    'NA_SE_EN_MIBOSS_FREEZE_OLD': 14927,
    'NA_SE_EN_YMAJIN_THROW': 14928,
    'NA_SE_EN_BOSU_HEAD_BITE': 14929,
    'NA_SE_EN_BOSU_HEAD_FLOAT': 14930,
    'NA_SE_EN_LAST3_VOICE_KICK_OLD': 14931,
    'NA_SE_EN_LAST3_VOICE_KOMA_OLD': 14932,
    'NA_SE_EN_LAST3_VOICE_ROD_OLD': 14933,
    'NA_SE_EN_LAST3_VOICE_THROW_OLD': 14934,
    'NA_SE_EN_LAST3_VOICE_LAUGH_OLD': 14935,
    'NA_SE_EN_LAST3_VOICE_DAMAGE_OLD': 14936,
    'NA_SE_EN_LAST3_VOICE_DAMAGE2_OLD': 14937,
    'NA_SE_EN_LAST3_VOICE_DEAD_OLD': 14938,
    'NA_SE_EN_BOSU_DEAD_VOICE': 14939,
    'NA_SE_EN_DEBU_DEAD_VOICE': 14940,
    'NA_SE_EN_YASE_DEAD_VOICE': 14941,
    'NA_SE_EN_LAST2_BALLET_OLD': 14942,
    'NA_SE_EN_LAST2_MOONWALK_OLD': 14943,
    'NA_SE_EN_SHARP_FLOAT': 14944,
    'NA_SE_EN_SHARP_REACTION': 14945,
    'NA_SE_EN_REDEAD_WEAKENED1': 14946,
    'NA_SE_EN_REDEAD_WEAKENED_L1': 14947,
    'NA_SE_EN_REDEAD_WEAKENED2': 14948,
    'NA_SE_EN_REDEAD_WEAKENED_L2': 14949,
    'NA_SE_EN_PIRATE_ONGND': 14950,
    'NA_SE_EN_FOLLOWERS_STAY': 14951,
    'NA_SE_EN_LAST2_VOICE_BALLET': 14952,
    'NA_SE_EN_LAST2_VOICE_UAUOO1_OLD': 14953,
    'NA_SE_EN_LAST2_VOICE_UAUOO2_OLD': 14954,
    'NA_SE_EN_LAST2_VOICE_SURPRISED_OLD': 14955,
    'NA_SE_EN_LAST2_DAMAGE_OLD': 14956,
    'NA_SE_EN_LAST2_DAMAGE2_OLD': 14957,
    'NA_SE_EN_LAST2_DEAD_OLD': 14958,
    'NA_SE_EN_LAST2_UAUOO_OLD': 14959,
    'NA_SE_EN_LAST2_GYM_B_OLD': 14960,
    'NA_SE_EN_PIRATE_COOL_LAUGH': 14961,
    'NA_SE_EN_PIRATE_CYNICAL': 14962,
    'NA_SE_EN_PIRATE_DAMM_BREATH': 14963,
    'NA_SE_EN_PIRATE_SHOUT': 14964,
    'NA_SE_EN_STAL01_LAUGH': 14965,
    'NA_SE_EN_STAL02_LAUGH_SHORT': 14966,
    'NA_SE_EN_STAL03_LAUGH_BIG': 14967,
    'NA_SE_EN_STAL04_ANGER': 14968,
    'NA_SE_EN_STAL05_CYNICAL': 14969,
    'NA_SE_EN_STAL06_SURPRISED': 14970,
    'NA_SE_EN_STAL07_ANTONISHED': 14971,
    'NA_SE_EN_STAL08_CRY_BIG': 14972,
    'NA_SE_EN_STAL09_SCREAM': 14973,
    'NA_SE_EN_STAL10_LAUGH_SHY': 14974,
    'NA_SE_EN_STAL11_LAUGH_SHY2': 14975,
    'NA_SE_EN_STAL12_LAUGH_KIDLY': 14976,
    'NA_SE_EN_STAL20_CALL_MOON': 14977,
    'NA_SE_EN_STAL20_CALL_MOON2': 14978,
    'NA_SE_EN_STAL21_PSYCHO_VOICE': 14979,
    'NA_SE_EN_STALKIDS_DOWN_K': 14980,
    'NA_SE_EN_AKINDO_FLY': 14981,
    'NA_SE_EN_NPC_APPEAR': 14982,
    'NA_SE_EN_NPC_FADEAWAY': 14983,
    'NA_SE_EN_DEBU_PAUSEx2': 14984,
    'NA_SE_EN_YASE_PAUSEx2': 14985,
    'NA_SE_EN_DEBU_HEAD_UP': 14986,
    'NA_SE_EN_YASE_HEAD_UP': 14987,
    'NA_SE_EN_STAL22_LAUGH_KID_L': 14988,
    'NA_SE_EN_EVIL_POWER': 14989,
    'NA_SE_NE_STAL23_COLD': 14990,
    'NA_SE_EN_STALKIDS_GASAGOSO': 14991,
    'NA_SE_EN_BOSU_TALK': 14992,
    'NA_SE_EN_FAMOS_REVERSE1': 14993,
    'NA_SE_EN_FAMOS_REVERSE2': 14994,
    'NA_SE_EN_FAMOS_FLOAT': 14995,
    'NA_SE_EN_FAMOS_FLOAT_REVERSE': 14996,
    'NA_SE_EN_KOTAKE_ROLL': 14997,
    'NA_SE_EN_KOTAKE_FLY': 14998,
    'NA_SE_EN_THIEFBIRD_VOICE': 14999,
    'NA_SE_EN_THIEFBIRD_DAMAGE': 15000,
    'NA_SE_EN_THIEFBIRD_DEAD': 15001,
    'NA_SE_EN_STALKIDS_BODY': 15002,
    'NA_SE_EN_STALKIDS_BODY_LEV': 15003,
    'NA_SE_EN_BOSU_STAND_RAPID': 15004,
    'NA_SE_EN_STAL24_SCREAM2': 15005,
    'NA_SE_EN_STALKIDS_EARTHQUAKE': 15006,
    'NA_SE_EN_MASK_FLOAT': 15007,
    'NA_SE_EN_STALKIDS_PULLED': 15008,
    'NA_SE_EN_KITA_SALUTE': 15009,
    'NA_SE_EN_KTIA_WALK': 15010,
    'NA_SE_EN_KTIA_PAUSE_K': 15011,
    'NA_SE_EN_KITA_LAUGH_K': 15012,
    'NA_SE_EN_KITA_DAMAGE': 15013,
    'NA_SE_EN_KITA_DEAD': 15014,
    'NA_SE_EN_STALBABY_LAUGH': 15015,
    'NA_SE_EN_STALBABY_SURPRISED': 15016,
    'NA_SE_EN_KITA_BREAK': 15017,
    'NA_SE_EN_KITA_ATTACK_W': 15018,
    'NA_SE_EN_KONB_WAIT_OLD': 15019,
    'NA_SE_EN_DEATH_SCYTHE': 15020,
    'NA_SE_EN_DEATH_ROLL': 15021,
    'NA_SE_EN_DEATH_SCYTHE_LEV': 15022,
    'NA_SE_EN_DEATH_SCYTHE_ONGND': 15023,
    'NA_SE_EN_DEATH_VOICE': 15024,
    'NA_SE_EN_DEATH_DAMAGE': 15025,
    'NA_SE_EN_DEATH_DEAD': 15026,
    'NA_SE_EN_DEATH_ATTACK': 15027,
    'NA_SE_EN_DEATH_APPEAR': 15028,
    'NA_SE_EN_DEATH_HEARTBREAK': 15029,
    'NA_SE_EN_KONB_MINI_DEAD': 15030,
    'NA_SE_EN_HALF_REDEAD_LOOP': 15031,
    'NA_SE_EN_HALF_REDEAD_SURPRISE': 15032,
    'NA_SE_EN_HALF_REDEAD_SCREAME': 15033,
    'NA_SE_EN_HALF_REDEAD_TRANS': 15034,
    'NA_SE_EN_GOLON_VOICE_GENERAL': 15035,
    'NA_SE_EN_IWAIGORON_EVERYBODY': 15036,
    'NA_SE_EN_IWAIGORON_SOLO': 15037,
    'NA_SE_EN_ROMANI_WALK': 15038,
    'NA_SE_EN_MOON_SCREAM1': 15039,
    'NA_SE_EN_MOON_SCREAM2': 15040,
    'NA_SE_EN_MOON_SCREAM3': 15041,
    'NA_SE_EN_MOON_SCREAM4': 15042,
    'NA_SE_EN_STALKIDS_HEADACHE': 15043,
    'NA_SE_EN_BIGNUTS_WALK': 15044,
    'NA_SE_EN_KITA_PAUSE': 15045,
    'NA_SE_EN_ANSATSUSYA_LAUGH': 15046,
    'NA_SE_EN__copy514': 15047,
    'NA_SE_EN__copy515': 15048,
    'NA_SE_EN__copy516': 15049,
    'NA_SE_EN__copy517': 15050,
    'NA_SE_EN__copy518': 15051,
    'NA_SE_EN__copy519': 15052,
    'NA_SE_EN_DALMANI_A': 15053,
    'NA_SE_EN_DALMANI_B': 15054,
    'NA_SE_EN_DALMANI_C': 15055,
    'NA_SE_EN_DALMANI_D': 15056,
    'NA_SE_EN__2d1': 15057,
    'NA_SE_EN__2d2': 15058,
    'NA_SE_EN_EVIL_POWER_PREDEMO': 15059,
    'NA_SE_EN_KOUME_DAMAGE': 15060,
    'NA_SE_EN_KOUME_DAMAGE2': 15061,
    'NA_SE_EN_KONB_MINI_APPEAR': 15062,
    'NA_SE_EN_IRONNACK_DAMAGE': 15063,
    'NA_SE_EN_IRONNACK_DEAD': 15064,
    'NA_SE_EN_ANSATSUSYA_ONGND': 15065,
    'NA_SE_EN_ANSATSUSYA_ROCK': 15066,
    'NA_SE_EN_REDEAD_REVERSE': 15067,
    'NA_SE_EN_STALKIDS_NOSE': 15068,
    'NA_SE_EN_KITA_SNORE': 15069,
    'NA_SE_EN_IRONNACK_DASH': 15070,
    'NA_SE_EN_TUBOOCK_FLY': 15071,
    'NA_SE_SY_WIN_OPEN': 18432,
    'NA_SE_SY_WIN_CLOSE': 18433,
    'NA_SE_SY_CORRECT_CHIME': 18434,
    'NA_SE_SY_GET_RUPY': 18435,
    'NA_SE_SY_MESSAGE_WOMAN': 18436,
    'NA_SE_SY_MESSAGE_MAN': 18437,
    'NA_SE_SY_ERROR': 18438,
    'NA_SE_SY_TRE_BOX_APPEAR': 18439,
    'NA_SE_SY_DECIDE': 18440,
    'NA_SE_SY_CURSOR': 18441,
    'NA_SE_SY_CANCEL': 18442,
    'NA_SE_SY_HP_RECOVER': 18443,
    'NA_SE_SY_ATTENTION_ON': 18444,
    'NA_SE_SY_DUMMY_13': 18445,
    'NA_SE_SY_DUMMY_14': 18446,
    'NA_SE_SY_LOCK_OFF': 18447,
    'NA_SE_SY_LOCK_ON_HUMAN': 18448,
    'NA_SE_SY_DUMMY_17': 18449,
    'NA_SE_SY_DUMMY_18': 18450,
    'NA_SE_SY_CAMERA_ZOOM_UP': 18451,
    'NA_SE_SY_CAMERA_ZOOM_DOWN': 18452,
    'NA_SE_SY_DUMMY_21': 18453,
    'NA_SE_SY_DUMMY_22': 18454,
    'NA_SE_SY_ATTENTION_ON_OLD': 18455,
    'NA_SE_SY_MESSAGE_PASS': 18456,
    'NA_SE_SY_WARNING_COUNT_N': 18457,
    'NA_SE_SY_WARNING_COUNT_E': 18458,
    'NA_SE_SY_HITPOINT_ALARM': 18459,
    'NA_SE_SY_DUMMY_28': 18460,
    'NA_SE_SY_DEMO_CUT': 18461,
    'NA_SE_SY_NAVY_CALL': 18462,
    'NA_SE_SY_GAUGE_UP': 18463,
    'NA_SE_SY_DUMMY_32': 18464,
    'NA_SE_SY_DUMMY_33': 18465,
    'NA_SE_SY_DUMMY_34': 18466,
    'NA_SE_SY_PIECE_OF_HEART': 18467,
    'NA_SE_SY_GET_ITEM': 18468,
    'NA_SE_SY_WIN_SCROLL_LEFT': 18469,
    'NA_SE_SY_WIN_SCROLL_RIGHT': 18470,
    'NA_SE_SY_OCARINA_ERROR': 18471,
    'NA_SE_SY_CAMERA_ZOOM_UP_2': 18472,
    'NA_SE_SY_CAMERA_ZOOM_DOWN_2': 18473,
    'NA_SE_SY_GLASSMODE_ON': 18474,
    'NA_SE_SY_GLASSMODE_OFF': 18475,
    'NA_SE_SY_FOUND': 18476,
    'NA_SE_SY_HIT_SOUND': 18477,
    'NA_SE_SY_MESSAGE_END': 18478,
    'NA_SE_SY_RUPY_COUNT': 18479,
    'NA_SE_SY_LOCK_ON': 18480,
    'NA_SE_SY_GET_BOXITEM': 18481,
    'NA_SE_SY_WHITE_OUT_INTO_MOON': 18482,
    'NA_SE_SY_WHITE_OUT_S': 18483,
    'NA_SE_SY_WHITE_OUT_T': 18484,
    'NA_SE_SY_START_SHOT': 18485,
    'NA_SE_SY_METRONOME': 18486,
    'NA_SE_SY_ATTENTION_URGENCY': 18487,
    'NA_SE_SY_METRONOME_LV': 18488,
    'NA_SE_SY_FSEL_CURSOR': 18489,
    'NA_SE_SY_FSEL_DECIDE_S': 18490,
    'NA_SE_SY_FSEL_DECIDE_L': 18491,
    'NA_SE_SY_FSEL_CLOSE': 18492,
    'NA_SE_SY_FSEL_ERROR': 18493,
    'NA_SE_SY_SET_FIRE_ARROW': 18494,
    'NA_SE_SY_SET_ICE_ARROW': 18495,
    'NA_SE_SY_SET_LIGHT_ARROW': 18496,
    'NA_SE_SY_SYNTH_MAGIC_ARROW': 18497,
    'NA_SE_SY_METRONOME_2': 18498,
    'NA_SE_SY_KINSTA_MARK_APPEAR': 18499,
    'NA_SE_SY_FIVE_COUNT_LUPY': 18500,
    'NA_SE_SY_CARROT_RECOVER': 18501,
    'NA_SE_EV_FAIVE_LUPY_COUNT': 18502,
    'NA_SE_SY_METRONOME_TEMPO': 18503,
    'NA_SE_SY_COMICAL_SOUND0_0': 18504,
    'NA_SE_SY_COMICAL_SOUND0_1': 18505,
    'NA_SE_SY_COMICAL_SOUND0_LAST': 18506,
    'NA_SE_SY_SOUT_DEMO': 18507,
    'NA_SE_SY_TIMESIGNAL_BELL': 18508,
    'NA_SE_SY_DEKUNUTS_JUMP_FAILED': 18509,
    'NA_SE_SY_ATTENTION_SOUND': 18510,
    'NA_SE_SY_TRANSFORM_MASK_FLASH': 18511,
    'NA_SE_SY_CAMERA_SHUTTER': 18512,
    'NA_SE_SY_STALKIDS_PSYCHO': 18513,
    'NA_SE_SY_CHICK_JOIN_CHIME': 18514,
    'NA_SE_SY_HIT_SOUND_L': 18515,
    'NA_SE_SY_FAIRY_MASK_SUCCESS': 18516,
    'NA_SE_SY_SCHEDULE_WRITE': 18517,
    'NA_SE_SY_STOPWATCH_TIMER_3': 18518,
    'NA_SE_SY_STOPWATCH_TIMER_INF': 18519,
    'NA_SE_SY_EARTHQUAKE_OUTDOOR': 18520,
    'NA_SE_SY_SPIRAL_DASH': 18521,
    'NA_SE_SY_QUIZ_CORRECT': 18522,
    'NA_SE_SY_QUIZ_INCORRECT': 18523,
    'NA_SE_SY_DIZZY_EFFECT': 18524,
    'NA_SE_SY_TIME_CONTROL_SLOW': 18525,
    'NA_SE_SY_TIME_CONTROL_NORMAL': 18526,
    'NA_SE_SY_SECOM_WARNING': 18527,
    'NA_SE_OC_OCARINA': 22528,
    'NA_SE_OC_ABYSS': 22529,
    'NA_SE_OC_DOOR_OPEN': 22530,
    'NA_SE_OC_SECRET_WARP_IN': 22531,
    'NA_SE_OC_SECRET_WARP_OUT': 22532,
    'NA_SE_OC_SECRET_HOLE_OUT': 22533,
    'NA_SE_OC_REVENGE': 22534,
    'NA_SE_OC_TUNAMI': 22535,
    'NA_SE_OC_TELOP_IMPACT': 22536,
    'NA_SE_OC_WOOD_GATE_OPEN': 22537,
    'NA_SE_OC_FIREWORKS': 22538,
    'NA_SE_OC_WHITE_OUT_INTO_KYOJIN': 22539,
    'NA_SE_OC_12': 22540,
    'NA_SE_OC_13': 22541,
    'NA_SE_OC_14': 22542,
    'NA_SE_OC_15': 22543,
    'NA_SE_VO_LI_SWORD_N': 26624,
    'NA_SE_VO_LI_SWORD_L': 26625,
    'NA_SE_VO_LI_LASH': 26626,
    'NA_SE_VO_LI_HANG': 26627,
    'NA_SE_VO_LI_CLIMB_END': 26628,
    'NA_SE_VO_LI_DAMAGE_S': 26629,
    'NA_SE_VO_LI_FREEZE': 26630,
    'NA_SE_VO_LI_FALL_S': 26631,
    'NA_SE_VO_LI_FALL_L': 26632,
    'NA_SE_VO_LI_BREATH_REST': 26633,
    'NA_SE_VO_LI_BREATH_DRINK': 26634,
    'NA_SE_VO_LI_DOWN': 26635,
    'NA_SE_VO_LI_TAKEN_AWAY': 26636,
    'NA_SE_VO_LI_HELD': 26637,
    'NA_SE_VO_LI_SNEEZE': 26638,
    'NA_SE_VO_LI_SWEAT': 26639,
    'NA_SE_VO_LI_DRINK': 26640,
    'NA_SE_VO_LI_RELAX': 26641,
    'NA_SE_VO_LI_SWORD_PUTAWAY': 26642,
    'NA_SE_VO_LI_GROAN': 26643,
    'NA_SE_VO_LI_AUTO_JUMP': 26644,
    'NA_SE_VO_LI_MAGIC_NALE': 26645,
    'NA_SE_VO_LI_SURPRISE': 26646,
    'NA_SE_VO_LI_MAGIC_FROL': 26647,
    'NA_SE_VO_LI_PUSH': 26648,
    'NA_SE_VO_LI_HOOKSHOT_HANG': 26649,
    'NA_SE_VO_LI_LAND_DAMAGE_S': 26650,
    'NA_SE_VO_LI_MAGIC_START': 26651,
    'NA_SE_VO_LI_MAGIC_ATTACK': 26652,
    'NA_SE_VO_BL_DOWN': 26653,
    'NA_SE_VO_LI_DEMO_DAMAGE': 26654,
    'NA_SE_VO_LI_SWORD_N_copy30': 26655,
    'NA_SE_VO_DUMMY_32': 26656,
    'NA_SE_VO_DUMMY_33': 26657,
    'NA_SE_VO_DUMMY_34': 26658,
    'NA_SE_VO_DUMMY_35': 26659,
    'NA_SE_VO_DUMMY_36': 26660,
    'NA_SE_VO_DUMMY_37': 26661,
    'NA_SE_VO_DUMMY_38': 26662,
    'NA_SE_VO_DUMMY_39': 26663,
    'NA_SE_VO_NAVY_ENEMY': 26664,
    'NA_SE_VO_NAVY_HELLO': 26665,
    'NA_SE_VO_NAVY_HEAR': 26666,
    'NA_SE_VO_DUMMY_43': 26667,
    'NA_SE_VO_DUMMY_44': 26668,
    'NA_SE_VO_DUMMY_45': 26669,
    'NA_SE_VO_DUMMY_46': 26670,
    'NA_SE_VO_DUMMY_47': 26671,
    'NA_SE_VO_DUMMY_48': 26672,
    'NA_SE_VO_DUMMY_49': 26673,
    'NA_SE_VO_DUMMY_50': 26674,
    'NA_SE_VO_DUMMY_51': 26675,
    'NA_SE_VO_DUMMY_52': 26676,
    'NA_SE_VO_DUMMY_53': 26677,
    'NA_SE_VO_DUMMY_54': 26678,
    'NA_SE_VO_DUMMY_55': 26679,
    'NA_SE_VO_DUMMY_56': 26680,
    'NA_SE_VO_DUMMY_57': 26681,
    'NA_SE_VO_DUMMY_58': 26682,
    'NA_SE_VO_DUMMY_59': 26683,
    'NA_SE_VO_DUMMY_60': 26684,
    'NA_SE_VO_DUMMY_61': 26685,
    'NA_SE_VO_DUMMY_62': 26686,
    'NA_SE_VO_DUMMY_63': 26687,
    'NA_SE_VO_LK_WAKE_UP': 26688,
    'NA_SE_VO_LK_CATCH_DEMO': 26689,
    'NA_SE_VO_LK_DRAGGED_DAMAGE': 26690,
    'NA_SE_VO_NAVY_CALL': 26691,
    'NA_SE_VO_NA_HELLO_3': 26692,
    'NA_SE_VO_CHAT_MESSAGE_CALL': 26693,
    'NA_SE_VO_BELL_MESSAGE': 26694,
    'NA_SE_VO_MONDO_MESSAGE': 26695,
    'NA_SE_VO_LK_USING_UP_ENERGY': 26696,
    'NA_SE_VO_DUMMY_73': 26697,
    'NA_SE_VO_GO_SLEEP': 26698,
    'NA_SE_VO_NP_SLEEP_OUT': 26699,
    'NA_SE_VO_DUMMY_76': 26700,
    'NA_SE_VO_DUMMY_77': 26701,
    'NA_SE_VO_NP_DRINK': 26702,
    'NA_SE_VO_DUMMY_79': 26703,
    'NA_SE_VO_NARRATION_0': 26704,
    'NA_SE_VO_TA_SURPRISE': 26705,
    'NA_SE_VO_TA_CRY_0': 26706,
    'NA_SE_VO_TA_CRY_1': 26707,
    'NA_SE_VO_IN_CRY_0': 26708,
    'NA_SE_VO_IN_LOST': 26709,
    'NA_SE_VO_IN_LASH_0': 26710,
    'NA_SE_VO_IN_LASH_1': 26711,
    'NA_SE_VO_FR_LAUGH_0': 26712,
    'NA_SE_VO_FR_SMILE_0': 26713,
    'NA_SE_VO_NB_AGONY': 26714,
    'NA_SE_VO_NB_CRY_0': 26715,
    'NA_SE_VO_NB_NOTICE': 26716,
    'NA_SE_VO_NA_HELLO_0': 26717,
    'NA_SE_VO_NA_HELLO_1': 26718,
    'NA_SE_VO_NA_HELLO_2': 26719,
    'NA_SE_VO_RT_CRASH': 26720,
    'NA_SE_VO_RT_DISCOVER': 26721,
    'NA_SE_VO_RT_FALL': 26722,
    'NA_SE_VO_RT_LAUGH_0': 26723,
    'NA_SE_VO_RT_LIFT': 26724,
    'NA_SE_VO_RT_THROW': 26725,
    'NA_SE_VO_RT_UNBALLANCE': 26726,
    'NA_SE_VO_ST_DAMAGE': 26727,
    'NA_SE_VO_ST_ATTACK': 26728,
    'NA_SE_VO_Z0_HURRY': 26729,
    'NA_SE_VO_Z0_MEET': 26730,
    'NA_SE_VO_Z0_QUESTION': 26731,
    'NA_SE_VO_Z0_SIGH_0': 26732,
    'NA_SE_VO_Z0_SMILE_0': 26733,
    'NA_SE_VO_Z0_SURPRISE': 26734,
    'NA_SE_VO_Z0_THROW': 26735,
    'NA_SE_VO_SK_CRY_0': 26736,
    'NA_SE_VO_SK_CRY_1': 26737,
    'NA_SE_VO_SK_CRASH': 26738,
    'NA_SE_VO_NA_LISTEN': 26739,
    'NA_SE_VO_SK_SHOUT': 26740,
    'NA_SE_VO_Z1_CRY_0': 26741,
    'NA_SE_VO_Z1_CRY_1': 26742,
    'NA_SE_VO_Z1_OPENDOOR': 26743,
    'NA_SE_VO_FR_SMILE_1': 26744,
    'NA_SE_VO_FR_SMILE_2': 26745,
    'NA_SE_VO_KZ_MOVE': 26746,
    'NA_SE_VO_NB_LAUGH': 26747,
    'NA_SE_VO_IN_JOY0': 26748,
    'NA_SE_VO_IN_JOY1': 26749,
    'NA_SE_VO_IN_JOY2': 26750,
    'NA_SE_VO_DUMMY_127': 26751,
    'NA_SE_VO_DUMMY_128': 26752,
    'NA_SE_VO_DUMMY_129': 26753,
    'NA_SE_VO_DUMMY_130': 26754,
    'NA_SE_VO_DUMMY_131': 26755,
    'NA_SE_VO_DUMMY_132': 26756,
    'NA_SE_VO_DUMMY_133': 26757,
    'NA_SE_VO_DUMMY_134': 26758,
    'NA_SE_VO_DUMMY_135': 26759,
    'NA_SE_VO_DUMMY_136': 26760,
    'NA_SE_VO_DUMMY_137': 26761,
    'NA_SE_VO_DUMMY_138': 26762,
    'NA_SE_VO_DUMMY_139': 26763,
    'NA_SE_VO_DUMMY_140': 26764,
    'NA_SE_VO_DUMMY_141': 26765,
    'NA_SE_VO_DUMMY_142': 26766,
    'NA_SE_VO_DUMMY_143': 26767,
    'NA_SE_VO_DUMMY_144': 26768,
    'NA_SE_VO_DUMMY_145': 26769,
    'NA_SE_VO_DUMMY_146': 26770,
    'NA_SE_VO_DUMMY_147': 26771,
    'NA_SE_VO_DUMMY_148': 26772,
    'NA_SE_VO_DUMMY_149': 26773,
    'NA_SE_VO_DUMMY_150': 26774,
    'NA_SE_VO_DUMMY_151': 26775,
    'NA_SE_VO_DUMMY_152': 26776,
    'NA_SE_VO_DUMMY_153': 26777,
    'NA_SE_VO_DUMMY_154': 26778,
    'NA_SE_VO_DUMMY_155': 26779,
    'NA_SE_VO_DUMMY_156': 26780,
    'NA_SE_VO_DUMMY_157': 26781,
    'NA_SE_VO_DUMMY_158': 26782,
    'NA_SE_VO_DUMMY_159': 26783,
    'NA_SE_VO_DUMMY_160': 26784,
    'NA_SE_VO_DUMMY_161': 26785,
    'NA_SE_VO_DUMMY_162': 26786,
    'NA_SE_VO_DUMMY_163': 26787,
    'NA_SE_VO_DUMMY_164': 26788,
    'NA_SE_VO_DUMMY_165': 26789,
    'NA_SE_VO_DUMMY_166': 26790,
    'NA_SE_VO_DUMMY_167': 26791,
    'NA_SE_VO_DUMMY_168': 26792,
    'NA_SE_VO_DUMMY_169': 26793,
    'NA_SE_VO_DUMMY_170': 26794,
    'NA_SE_VO_DUMMY_171': 26795,
    'NA_SE_VO_DUMMY_172': 26796,
    'NA_SE_VO_DUMMY_173': 26797,
    'NA_SE_VO_DUMMY_174': 26798,
    'NA_SE_VO_DUMMY_175': 26799,
    'NA_SE_VO_DUMMY_176': 26800,
    'NA_SE_VO_DUMMY_177': 26801,
    'NA_SE_VO_DUMMY_178': 26802,
    'NA_SE_VO_DUMMY_179': 26803,
    'NA_SE_VO_DUMMY_180': 26804,
    'NA_SE_VO_DUMMY_181': 26805,
    'NA_SE_VO_DUMMY_182': 26806,
    'NA_SE_VO_DUMMY_183': 26807,
    'NA_SE_VO_DUMMY_184': 26808,
    'NA_SE_VO_DUMMY_185': 26809,
    'NA_SE_VO_DUMMY_186': 26810,
    'NA_SE_VO_DUMMY_187': 26811,
    'NA_SE_VO_DUMMY_188': 26812,
    'NA_SE_VO_DUMMY_189': 26813,
    'NA_SE_VO_DUMMY_190': 26814,
    'NA_SE_VO_DUMMY_191': 26815,
    'NA_SE_VO_DUMMY_192': 26816,
    'NA_SE_VO_DUMMY_193': 26817,
    'NA_SE_VO_DUMMY_194': 26818,
    'NA_SE_VO_DUMMY_195': 26819,
    'NA_SE_VO_DUMMY_196': 26820,
    'NA_SE_VO_DUMMY_197': 26821,
    'NA_SE_VO_DUMMY_198': 26822,
    'NA_SE_VO_DUMMY_199': 26823,
    'NA_SE_VO_DUMMY_200': 26824,
    'NA_SE_VO_DUMMY_201': 26825,
    'NA_SE_VO_DUMMY_202': 26826,
    'NA_SE_VO_DUMMY_203': 26827,
    'NA_SE_VO_DUMMY_204': 26828,
    'NA_SE_VO_DUMMY_205': 26829,
    'NA_SE_VO_DUMMY_206': 26830,
    'NA_SE_VO_DUMMY_207': 26831,
    'NA_SE_VO_DUMMY_208': 26832,
    'NA_SE_VO_DUMMY_209': 26833,
    'NA_SE_VO_DUMMY_210': 26834,
    'NA_SE_VO_DUMMY_211': 26835,
    'NA_SE_VO_DUMMY_212': 26836,
    'NA_SE_VO_DUMMY_213': 26837,
    'NA_SE_VO_DUMMY_214': 26838,
    'NA_SE_VO_DUMMY_215': 26839,
    'NA_SE_VO_DUMMY_216': 26840,
    'NA_SE_VO_DUMMY_217': 26841,
    'NA_SE_VO_DUMMY_218': 26842,
    'NA_SE_VO_DUMMY_219': 26843,
    'NA_SE_VO_DUMMY_220': 26844,
    'NA_SE_VO_DUMMY_221': 26845,
    'NA_SE_VO_DUMMY_222': 26846,
    'NA_SE_VO_DUMMY_223': 26847,
    'NA_SE_VO_LI_POO_WAIT': 26848,
    'NA_SE_VO_DUMMY_225': 26849,
    'NA_SE_VO_DUMMY_226': 26850,
    'NA_SE_VO_DUMMY_227': 26851,
    'NA_SE_VO_DUMMY_228': 26852,
    'NA_SE_VO_DUMMY_229': 26853,
    'NA_SE_VO_DUMMY_230': 26854,
    'NA_SE_VO_DUMMY_231': 26855,
    'NA_SE_VO_DUMMY_232': 26856,
    'NA_SE_VO_DUMMY_233': 26857,
    'NA_SE_VO_DUMMY_234': 26858,
    'NA_SE_VO_DUMMY_235': 26859,
    'NA_SE_VO_DUMMY_236': 26860,
    'NA_SE_VO_DUMMY_237': 26861,
    'NA_SE_VO_DUMMY_238': 26862,
    'NA_SE_VO_DUMMY_239': 26863,
    'NA_SE_VO_DUMMY_240': 26864,
    'NA_SE_VO_DUMMY_241': 26865,
    'NA_SE_VO_DUMMY_242': 26866,
    'NA_SE_VO_DUMMY_243': 26867,
    'NA_SE_VO_DUMMY_244': 26868,
    'NA_SE_VO_DUMMY_245': 26869,
    'NA_SE_VO_DUMMY_246': 26870,
    'NA_SE_VO_DUMMY_247': 26871,
    'NA_SE_VO_DUMMY_248': 26872,
    'NA_SE_VO_DUMMY_249': 26873,
    'NA_SE_VO_DUMMY_250': 26874,
    'NA_SE_VO_DUMMY_251': 26875,
    'NA_SE_VO_DUMMY_252': 26876,
    'NA_SE_VO_DUMMY_253': 26877,
    'NA_SE_VO_DUMMY_254': 26878,
    'NA_SE_VO_DUMMY_255': 26879,
    'NA_SE_VO_JMVO02': 26880,
    'NA_SE_VO_JMVO04': 26881,
    'NA_SE_VO_CDVO00': 26882,
    'NA_SE_VO_CDVO01': 26883,
    'NA_SE_VO_CDVO02': 26884,
    'NA_SE_VO_CDVO03': 26885,
    'NA_SE_VO_BBVO00': 26886,
    'NA_SE_VO_BBVO01': 26887,
    'NA_SE_VO_BBVO02': 26888,
    'NA_SE_VO_BBVO03': 26889,
    'NA_SE_VO_BBVO04': 26890,
    'NA_SE_VO_BBVO05': 26891,
    'NA_SE_VO_OBVO01': 26892,
    'NA_SE_VO_ARVO00': 26893,
    'NA_SE_VO_ARVO01': 26894,
    'NA_SE_VO_MMVO00': 26895,
    'NA_SE_VO_MMVO01': 26896,
    'NA_SE_VO_MMVO02': 26897,
    'NA_SE_VO_MMVO03': 26898,
    'NA_SE_VO_MMVO04': 26899,
    'NA_SE_VO_MMVO05': 26900,
    'NA_SE_VO_ABVO00': 26901,
    'NA_SE_VO_ABVO01': 26902,
    'NA_SE_VO_NPVO00': 26903,
    'NA_SE_VO_FPVO00': 26904,
    'NA_SE_VO_FPVO01': 26905,
    'NA_SE_VO_FPVO02': 26906,
    'NA_SE_VO_FPVO03': 26907,
    'NA_SE_VO_ROVO01': 26908,
    'NA_SE_VO_ROVO02': 26909,
    'NA_SE_VO_RYVO01': 26910,
    'NA_SE_VO_RYVO02': 26911,
    'NA_SE_VO_RYVO03': 26912,
    'NA_SE_VO_RYVO04': 26913,
    'NA_SE_VO_ANVO00': 26914,
    'NA_SE_VO_ANVO01': 26915,
    'NA_SE_VO_ANVO02': 26916,
    'NA_SE_VO_ANVO03': 26917,
    'NA_SE_VO_CRVO00': 26918,
    'NA_SE_VO_CRVO01': 26919,
    'NA_SE_VO_CRVO02': 26920,
    'NA_SE_VO_CRVO03': 26921,
    'NA_SE_VO_HNVO00': 26922,
    'NA_SE_VO_HNVO01': 26923,
    'NA_SE_VO_HNVO02': 26924,
    'NA_SE_VO_RMVO00': 26925,
    'NA_SE_VO_RMVO01': 26926,
    'NA_SE_VO_RMVO02': 26927,
    'NA_SE_VO_PMVO01': 26928,
    'NA_SE_VO_PMVO02': 26929,
    'NA_SE_VO_PMVO03': 26930,
    'NA_SE_VO_DHVO00': 26931,
    'NA_SE_VO_DHVO01': 26932,
    'NA_SE_VO_DHVO02': 26933,
    'NA_SE_VO_DHVO03': 26934,
    'NA_SE_VO_DHVO04': 26935,
    'NA_SE_VO_TFVO00': 26936,
    'NA_SE_VO_ANVO04': 26937,
    'NA_SE_VO_ANVO05': 26938,
    'NA_SE_VO_PMVO00': 26939,
    'NA_SE_VO_CHVO03': 26940,
    'NA_SE_VO_CHVO04': 26941,
    'NA_SE_VO_CHVO05': 26942,
    'NA_SE_VO_CHVO06': 26943,
    'NA_SE_VO_CHVO07': 26944,
    'NA_SE_VO_CHVO08': 26945,
    'NA_SE_VO_CHVO09': 26946,
    'NA_SE_VO_DPVO00': 26947,
    'NA_SE_VO_DPVO01': 26948,
    'NA_SE_VO_DPVO02': 26949,
    'NA_SE_VO_SKVO00': 26950,
    'NA_SE_VO_SKVO01': 26951,
    'NA_SE_VO_KHVO00': 26952,
    'NA_SE_VO_KHVO01': 26953,
    'NA_SE_VO_KHVO02': 26954,
    'NA_SE_VO_SHVO00': 26955,
    'NA_SE_VO_SHVO01': 26956,
    'NA_SE_VO_KAVO02': 26957,
    'NA_SE_VO_KAVO03': 26958,
    'NA_SE_VO_MTVO00': 26959,
    'NA_SE_VO_TTVO00': 26960,
    'NA_SE_VO_ITVO00': 26961,
    'NA_SE_VO_ITVO01': 26962,
    'NA_SE_VO_ITVO02': 26963,
    'NA_SE_VO_KMVO00': 26964,
    'NA_SE_VO_KMVO01': 26965,
    'NA_SE_VO_JOVO00': 26966,
    'NA_SE_VO_JYVO00': 26967,
    'NA_SE_VO_DTVO00': 26968,
    'NA_SE_VO_GUVO00': 26969,
    'NA_SE_VO_KTVO00': 26970,
    'NA_SE_VO_KTVO01': 26971,
    'NA_SE_VO_KTVO03': 26972,
    'NA_SE_VO_ZBVO00': 26973,
    'NA_SE_VO_ZBVO01': 26974,
    'NA_SE_VO_DAVO01': 26975,
    'NA_SE_VO_SHVO04': 26976,
    'NA_SE_VO_GBVO02': 26977,
    'NA_SE_VO_GBVO03': 26978,
    'NA_SE_VO_PFVO00': 26979,
    'NA_SE_VO_PFVO01': 26980,
    'NA_SE_VO_GAVO00': 26981,
    'NA_SE_VO_GAVO01': 26982,
    'NA_SE_VO_DJVO00': 26983,
    'NA_SE_VO_DJVO01': 26984,
    'NA_SE_VO_MSVO00': 26985,
    'NA_SE_VO_MSVO01': 26986,
    'NA_SE_VO_JPVO00': 26987,
    'NA_SE_VO_HYVO00': 26988,
    'NA_SE_VO_HYVO01': 26989,
    'NA_SE_VO_BAVO00': 26990,
    'NA_SE_VO_POVO00': 26991,
    'NA_SE_VO_DAVO00': 26992,
    'NA_SE_VO_DAVO02': 26993,
    'NA_SE_VO_MKVO00': 26994,
    'NA_SE_VO_MKVO01': 26995,
    'NA_SE_VO_MKVO02': 26996,
    'NA_SE_VO_MKVO03': 26997,
    'NA_SE_VO_MKVO04': 26998,
    'NA_SE_VO_TIVO00': 26999,
    'NA_SE_VO_TIVO01': 27000,
    'NA_SE_VO_TIVO02': 27001,
    'NA_SE_VO_TIVO03': 27002,
    'NA_SE_VO_TIVO04': 27003,
    'NA_SE_VO_TIVO05': 27004,
    'NA_SE_VO_OMVO00': 27005,
    'NA_SE_VO_OMVO01': 27006,
    'NA_SE_VO_OMVO02': 27007,
    'NA_SE_VO_OMVO03': 27008,
    'NA_SE_VO_OMVO04': 27009,
    'NA_SE_VO_OMVO05': 27010,
    'NA_SE_VO_OMVO06': 27011,
    'NA_SE_VO_DEMO_FALL2': 27012,
    'NA_SE_VO_DEMO_384': 27013,
    'NA_SE_VO_DEMO_385': 27014,
    'NA_SE_VO_DEMO_386': 27015,
    'NA_SE_VO_DEMO_387': 27016,
    'NA_SE_VO_DEMO_388': 27017,
    'NA_SE_VO_DEMO_389': 27018,
    'NA_SE_VO_DEMO_390': 27019,
    'NA_SE_VO_DEMO_391': 27020,
    'NA_SE_VO_DEMO_392': 27021,
    'NA_SE_VO_DEMO_393': 27022,
    'NA_SE_VO_DEMO_394': 27023,
  },
};
