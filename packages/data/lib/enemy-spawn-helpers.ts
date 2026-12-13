import type { EnemySpawnRoom } from './enemy-spawn-rules';

export const fail = (where: string): never => { throw new Error('Invalid enemy spawn policy: ' + where); };
export const record = (value: unknown, where: string): Record<string, unknown> => {
  if (!value || typeof value !== 'object' || Array.isArray(value))
    return fail(where + ': expected mapping');
  const result = value as Record<string, unknown>;
  if (Object.keys(result).some(key => !key.trim() || ['__proto__', 'prototype', 'constructor'].includes(key)))
    fail(where + ': invalid mapping key');
  return result;
};
export const object = (value: unknown, keys: readonly string[], where: string): Record<string, unknown> => {
  const result = record(value, where);
  for (const key of Object.keys(result))
    if (!keys.includes(key))
      fail(where + ': unknown field ' + key);
  return result;
};
export const integer = (value: unknown, max: number, where: string): number => {
  if (!Number.isInteger(value) || (value as number) < 0 || (value as number) > max)
    fail(where + ': invalid integer');
  return value as number;
};
export const numberList = (value: unknown, max: number, where: string, empty = true): number[] => {
  if (!Array.isArray(value) || (!empty && !value.length))
    return fail(where + ': expected number list');
  value.forEach(entry => integer(entry, max, where));
  if (new Set(value).size !== value.length)
    fail(where + ': duplicate number');
  return value as number[];
};
export const stringList = (value: unknown, where: string): string[] => {
  if (!Array.isArray(value) || value.some(entry => typeof entry !== 'string' || !entry.trim()))
    return fail(where + ': expected name list');
  if (new Set(value).size !== value.length)
    fail(where + ': duplicate name');
  return value as string[];
};

export function pointId(point: Omit<EnemySpawnRoom, 'slots'> & { slot?: number }): string {
  const layout = point.game === 'oot' ? (point.mq ? 'mq' : 'vanilla') : (point.grotto === undefined ? 'normal' : `grotto-${point.grotto}`);
  return `${point.game}/${layout}/${point.scene ?? '-'}/${point.room ?? '-'}/${point.setup ?? '-'}/${point.slot ?? '-'}`;
}
