import type { Game } from '@ootmm/data';
import type { Expr } from './expr';
import type { World } from './world/types';
import { canonicalExpr } from './expr/compile';
import { AGE_ADULT } from './age';
import { exprAnd, exprEvent, exprFalse, exprOr, exprTrue } from './expr';
import { MAP_CONTROLS } from './world/dungeon-controls';

const common = [
  'END', 'FALSE', 'TRUE', 'ADULT', 'CHILD', 'ARROWS', 'STICKS', 'BOMBS', 'BOMBCHU',
  'MAGIC', 'SPELL_MAGIC', 'SPELL_FIRE', 'HOOKSHOT', 'HAMMER', 'MASK_GORON', 'MASK_BLAST', 'OCARINA', 'OCARINA_2', 'ARROW_FIRE',
];
const oot = [
  'SLINGSHOT', 'SEEDS', 'BOOMERANG', 'STRENGTH', 'MASK_ZORA', 'MASK_DEKU', 'MASK_FIERCE_DEITY',
  'SWORD_KOKIRI', 'SWORD_MASTER', 'SWORD_GORON', 'SWORD_GREAT_FAIRY', 'BUGS', 'FISH', 'TIME_TRAVEL',
  'BUTTON_A', 'BUTTON_C_LEFT', 'BUTTON_C_RIGHT', 'BUTTON_C_UP', 'BUTTON_C_DOWN',
  'SONG_ZELDA', 'SONG_EPONA', 'SONG_SARIA', 'SONG_STORMS', 'SONG_SUN', 'SONG_TIME',
  'SONG_TP_FOREST', 'SONG_TP_FIRE', 'SONG_TP_WATER', 'SONG_TP_SPIRIT', 'SONG_TP_SHADOW', 'SONG_TP_LIGHT',
  'SONG_HEALING', 'SONG_SOARING', 'SONG_AWAKENING', 'SONG_GORON', 'SONG_GORON_HALF', 'SONG_ZORA', 'SONG_EMPTINESS', 'SONG_ORDER',
  'WATER_LEVEL_LOW', 'WATER_LEVEL_MID',
];
const mm = [
  'BOOTS_HOVER', 'HOOKSHOT_2', 'MASK_ADULT', 'SPELL_WIND', 'HOT_WATER',
  'SCARECROW', 'GB_PIPE_RED', 'GB_PIPE_RED2',
];

const opcodes = (game: Game) => Object.fromEntries([...common, ...(game === 'oot' ? oot : mm)].map((name, i) => [name, i]));
const ops = { oot: opcodes('oot'), mm: opcodes('mm') };
export const DUNGEON_CONTROL_DEFS = {
  ...ops.oot,
  ...ops.mm,
  ...Object.fromEntries(MAP_CONTROLS.map(([preset], i) => [preset.slice('PRESET_'.length), i])),
  OPERAND: 0x3f,
  AND: 0x40,
  OR: 0x80,
  SIZE: 256,
};

function combine(type: 'and' | 'or', terms: Expr[]): Expr {
  const join = type === 'and' ? exprAnd : exprOr;
  const factor = type === 'and' ? exprOr : exprAnd;
  const expr = join(terms.flatMap(term => term.type === type ? term.exprs : [term]));
  if (expr.type !== type)
    return expr;

  const groups = new Map<Expr, Expr[]>();
  for (const term of expr.exprs) {
    const parts = term.type === 'and' || term.type === 'or' ? term.exprs : [term];
    for (const part of parts) {
      const group = groups.get(part);
      if (group)
        group.push(term);
      else
        groups.set(part, [term]);
    }
  }
  for (const [part, group] of groups) {
    if (group.length < 2)
      continue;
    const rest = expr.exprs.filter(term => !group.includes(term));
    const others = group.map(term => factor('exprs' in term ? term.exprs.filter(x => x !== part) : []));
    return combine(type, [...rest, factor([part, combine(type, others)])]);
  }
  return expr;
}

function liveChecks(world: World, game: Game) {
  const parser = world.exprParsers[game];
  const bindings = new Map<Expr, Expr>();
  const parse = (name: string) => canonicalExpr(parser.parse(name));
  const magic = parse('has_magic');
  const spells = new Set([parse('can_use_din_raw'), parse('can_use_farore_raw')]);
  function bind(macro: string, name: string, age?: string) {
    const source = parse(macro);
    if (source.type === 'true' || source.type === 'false')
      return;
    const check = exprEvent(name);
    bindings.set(source, age && game === 'mm' ? exprAnd([simplify(parser.parse(age)), check]) : check);
  }
  bind('has_arrows', 'ARROWS', 'age_bow');
  bind('has_sticks', 'STICKS', 'age_stick');
  bind('has_bombs', 'BOMBS', 'age_bomb');
  bind('has_bombchu', 'BOMBCHU', 'age_bombchu');
  bind('has_magic', 'MAGIC');
  if (game === 'oot') {
    bind('has_slingshot_ammo', 'SEEDS');
    bind('has_bugs', 'BUGS');
    bind('has_fish', 'FISH');
    for (const name of oot.filter(x => x.startsWith('SONG_') || x.startsWith('SWORD_')))
      bind('has_' + name.toLowerCase(), name);
  } else {
    bind('has_hot_water_any', 'HOT_WATER');
  }

  function simplify(e: Expr): Expr {
    e = canonicalExpr(e);
    const bound = bindings.get(e);
    if (bound)
      return bound;
    switch (e.type) {
      case 'true': case 'false': return e;
      case 'age': return exprEvent(e.age === AGE_ADULT ? 'ADULT' : 'CHILD');
      case 'item': return exprEvent(e.item.id.replace(/^(OOT|MM|SHARED)_/, '') + (e.count === 1 ? '' : '_' + e.count));
      case 'song-event-oot': return world.songEventsOot[e.songId] === e.cmp ? exprTrue() : exprFalse();
      case 'song-event-mm': return world.songEventsMm[e.songId] === e.cmp ? exprTrue() : exprFalse();
      case 'event': {
        const source = world.dungeonControlRules![e.event];
        if (source && !e.event.startsWith('OOT_WATER_LEVEL_'))
          return simplify(source);
        return exprEvent(e.event.replace(/^(OOT|MM)_/, ''));
      }
      case 'and':
      case 'or': {
        const terms = e.exprs.map(sub => spells.has(e) && sub === magic ? exprEvent('SPELL_MAGIC') : simplify(sub));
        return combine(e.type, terms);
      }
      default: throw new Error('Unsupported dungeon control condition: ' + e.type);
    }
  }
  return simplify;
}

export function dungeonControlProgram(world: World) {
  const rules = world.dungeonControlRules;
  if (!rules)
    return undefined;

  const bytes = new Uint8Array(DUNGEON_CONTROL_DEFS.SIZE);
  let cursor = MAP_CONTROLS.length;
  const offsets = new Map<Expr, number>();
  function emit(game: Game, e: Expr, depth = 0) {
    if (depth >= 32)
      throw new Error('Dungeon control expression stack exhausted');
    if (e.type === 'and' || e.type === 'or') {
      const first = e.exprs.find(sub => sub.type === 'and' || sub.type === 'or') ?? e.exprs[0];
      emit(game, first, depth);
      for (const sub of e.exprs) {
        if (sub === first)
          continue;
        emit(game, sub, depth + 1);
        const op = e.type === 'and' ? DUNGEON_CONTROL_DEFS.AND : DUNGEON_CONTROL_DEFS.OR;
        if (bytes[cursor - 1] <= DUNGEON_CONTROL_DEFS.OPERAND)
          bytes[cursor - 1] |= op;
        else
          bytes[cursor++] = op;
      }
    } else {
      const key = e.type === 'event' ? e.event : e.type.toUpperCase();
      if (!Object.hasOwn(ops[game], key) || ops[game][key] > DUNGEON_CONTROL_DEFS.OPERAND)
        throw new Error('Unknown dungeon control check: ' + key);
      bytes[cursor++] = ops[game][key];
    }
  }

  for (const game of ['oot', 'mm'] as const) {
    const parser = world.exprParsers[game];
    parser.withMacroCache(() => {
      const simplify = liveChecks(world, game);
      offsets.clear();
      for (const [index, [, ...events]] of MAP_CONTROLS.entries()) {
        const id = events.find(x => x.startsWith(game.toUpperCase() + '_') && rules[x]);
        if (!id)
          continue;
        const expr = simplify(rules[id]);
        if (!offsets.has(expr)) {
          offsets.set(expr, cursor);
          emit(game, expr);
          bytes[cursor++] = ops[game].END;
        }
        bytes[index] = offsets.get(expr)!;
      }
    });
  }
  if (cursor > bytes.length)
    throw new Error('Dungeon control program too large: ' + cursor);
  return bytes;
}
