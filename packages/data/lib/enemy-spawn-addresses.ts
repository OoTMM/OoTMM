import type { EnemySpawnEncounter } from './enemy-spawn-rules';

const scriptSlots: Record<string, number> = {
  'oot-dark-link-encounter': -1,
  'oot-dead-hand-encounter': -1,
  'oot-gerudo-fighter-restored': -1,
  'oot-colossus-leever-0': -1,
  'oot-colossus-leever-1': -2,
  'oot-colossus-leever-2': -3,
  'oot-colossus-leever-3': -4,
  'oot-colossus-leever-4': -5,
  'oot-wasteland-leever-0': -1,
  'oot-wasteland-leever-1': -2,
  'oot-wasteland-leever-2': -3,
  'mm-keeta-guards': -1,
  'mm-poe-hut-amy': -1,
  'mm-poe-hut-beth': -2,
  'mm-poe-hut-joelle': -3,
  'mm-poe-hut-meg': -4,
};

export function* enemySpawnAddresses(registry: Record<string, EnemySpawnEncounter>) {
  for (const [id, entry] of Object.entries(registry)) {
    const source = id.includes('/named/') ? entry.sourceKey : undefined;
    for (const location of entry.locations) {
      const [, layout, scene, room, setup, rawSlot] = location.split('/');
      const slot = (source ? scriptSlots[source] : undefined) ?? Number(rawSlot);
      if (![slot, +scene, +room].every(Number.isInteger))
        throw new Error('Missing enemy logic address for ' + id);
      yield {
        id, source, game: entry.game, mq: layout === 'mq',
        scene: +scene, room: +room, slot,
        setup: setup === '-' ? 0 : +setup,
        grotto: layout.startsWith('grotto-') ? Number(layout.slice(7)) : undefined,
      };
    }
  }
}
