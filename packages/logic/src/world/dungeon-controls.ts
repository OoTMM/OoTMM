import type { Expr } from '../expr';
import type { ExprMap, World } from './types';
import { exprAnd, exprEvent, exprFalse, exprOr } from '../expr';
import { exprTransform } from './optimizer';

export const MAP_CONTROLS = [
  ['PRESET_WATER_LOW', 'OOT_WATER_LEVEL_LOW'],
  ['PRESET_WATER_MEDIUM', 'OOT_WATER_LEVEL_MIDDLE', 'OOT_WATER_LEVEL_MID'],
  ['PRESET_WATER_HIGH', 'OOT_WATER_LEVEL_RESET', 'OOT_WATER_LEVEL_HIGH'],
  ['PRESET_FOREST_WEST', 'OOT_FOREST_TWISTED_HALL'],
  ['PRESET_FOREST_EAST', 'OOT_FOREST_SECOND_TWIST', 'OOT_FOREST_MQ_SPINNING_RED_POOLS_FROZEN_EYE'],
  ['PRESET_GB_WHEEL', 'MM_GB_WATER_WHEEL'],
  ['PRESET_SH_PILLAR', 'MM_SNOWHEAD_RAISE_PILLAR'],
] as const;

const controlEvents = new Set<string>([
  ...MAP_CONTROLS.flatMap(([, ...events]) => events),
  'OOT_TIME_TRAVEL_AT_WILL',
]);

const westSwitch = 'OOT_FOREST_TWISTED_HALL';
const approaches = ['CLOSE', 'EARLY', 'FAR'].map(side => 'OOT_FOREST_MQ_CLIMBING_BLOCK_ROOM_ALCOVE_SWITCH_' + side);

function forestWestRule(world: World, shuffleDoors: boolean) {
  const shared = exprEvent(westSwitch);
  const triggers: Expr[] = [];
  for (const [name, area] of Object.entries(world.areas)) {
    const local = approaches.filter(id => area.events[id]);
    if (local.length) {
      area.events[westSwitch] = exprOr(local.map(exprEvent));
      for (const id of local)
        triggers.push(exprTransform(area.events[id], e => e.type === 'event' && approaches.includes(e.event) ? exprFalse() : null));
    }
    if (shuffleDoors && name.startsWith('OOT Forest Temple Western Twisting Hallway ')) {
      for (const rules of [area.exits, area.locations]) {
        for (const [id, rule] of Object.entries(rules))
          rules[id] = exprTransform(rule, e => e.type === 'event' && approaches.includes(e.event) ? shared : null);
      }
    }
  }
  return exprOr(triggers);
}

export function buildDungeonControls(world: World, shuffleDoors: boolean) {
  const rules: ExprMap = {};
  for (const area of Object.values(world.areas)) {
    for (const [id, rule] of Object.entries(area.events)) {
      if (controlEvents.has(id))
        rules[id] = rules[id] ? exprOr([rules[id], rule]) : rule;
    }
  }
  if (world.resolvedFlags.mqDungeons.has('Forest') && world.areas['OOT Forest Temple Western Twisting Hallway Block Push Side'])
    rules[westSwitch] = forestWestRule(world, shuffleDoors);
  if (rules.OOT_WATER_LEVEL_MIDDLE)
    rules.OOT_WATER_LEVEL_MIDDLE = rules.OOT_WATER_LEVEL_LOW;
  if (rules.OOT_WATER_LEVEL_RESET)
    rules.OOT_WATER_LEVEL_RESET = rules.OOT_WATER_LEVEL_LOW;
  if (rules.OOT_WATER_LEVEL_HIGH)
    rules.OOT_WATER_LEVEL_HIGH = exprAnd([rules.OOT_WATER_LEVEL_HIGH, exprEvent('OOT_WATER_LEVEL_MID')]);
  world.dungeonControlRules = rules;
}
