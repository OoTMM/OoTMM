import { loadYaml } from './helpers';

export const parseScenes = () => loadYaml('defs/scenes.yml');
export const parseNpcs = () => loadYaml('defs/npc.yml');
export const parseRegions = () => loadYaml('defs/regions.yml');
export const parseHints = () => loadYaml('defs/hints.yml');
export const parseEntrances = () => loadYaml('defs/entrances.yml');
export const parseGi = () => loadYaml('defs/gi.yml');
export const parseDrawGi = () => loadYaml('defs/drawgi.yml');
export const parseLinkAnimations = () => loadYaml('defs/link-animations.yml');

export async function parseOotDekuFlowers() {
  const filename = 'defs/oot-deku-flowers.yml';
  const rows = await loadYaml(filename);
  if (!Array.isArray(rows))
    throw new Error(`${filename}: expected a list of placements`);

  const roomsByScene = new Map<number, Map<number, number>>();
  const placements = rows.map((row, index) => {
    function integer(field: string, min: number, max: number): number {
      const value = row?.[field];
      if (!Number.isInteger(value) || value < min || value > max)
        throw new Error(`${filename} entry ${index + 1}: ${field} must be an integer from ${min} to ${max}`);
      return value;
    }

    const scene = integer('scene', 0, 255);
    const room = integer('room', -1, 127);
    const x = integer('x', -32768, 32767);
    const y = integer('y', -32768, 32767);
    const z = integer('z', -32768, 32767);
    if (row.type !== 'pink' && row.type !== 'gold')
      throw new Error(`${filename} entry ${index + 1}: type must be pink or gold`);

    const counts = roomsByScene.get(scene) ?? new Map<number, number>();
    counts.set(room, (counts.get(room) ?? 0) + 1);
    roomsByScene.set(scene, counts);
    return { scene, room, x, y, z, type: row.type };
  });

  let maxPerRoom = 0;
  for (const counts of roomsByScene.values()) {
    const sceneWide = counts.get(-1) ?? 0;
    counts.delete(-1);
    maxPerRoom = Math.max(maxPerRoom, sceneWide + Math.max(0, ...counts.values()));
  }
  return { placements, maxPerRoom };
}
