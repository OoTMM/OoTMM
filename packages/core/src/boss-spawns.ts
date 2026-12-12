import type { Game } from '@ootmm/data';
import type { EnemyDefinition } from './enemies';

export const BOSS_REMAINS = 0xea;
export const ODOLWA_BUG = 0xeb;
export const BIG_OCTO = 0xf2;

export const bossRemainsPreviewId = (params: number) => BOSS_REMAINS | (params << 10);

export const bossSpawnForms = (['oot', 'mm'] as const).flatMap(game => {
  const octoModel = game === 'oot' ? 0x15f : 0x19e;
  const form = (key: string, name: string, donor: Game, actorId: number, objectId: number,
    habitat: EnemyDefinition['habitat'], spawnParams: number, soul: string): EnemyDefinition => ({
    key: game + '-' + key, name, game, donor, actorId, objectId, habitat, spawnParams, params: [],
    nativeOnly: true, logicMacros: [], killMacro: 'can_kill_' + soul, soulMacro: 'soul_' + soul,
    soulItem: 'SOUL_ENEMY_' + soul.toUpperCase(),
  });
  return [
    ...['Odolwa', 'Gyorg', 'Goht', 'Twinmold'].map((name, index) =>
      form('remains-' + name.toLowerCase(), name + ' Remains', 'mm', BOSS_REMAINS, 0x205c, 'air', index, 'boss_remains')),
    form('odolwa-bug', 'Odolwa Bug', 'mm', ODOLWA_BUG, 0x205d, 'ground', 0, 'odolwa_bug'),
    form('swamp-big-octo', 'Swamp Big Octo', 'mm', BIG_OCTO, octoModel, 'water-surface', 0, 'swamp_big_octo'),
    { ...form('jabu-big-octo', 'Jabu Big Octo', 'oot', BIG_OCTO, octoModel, 'ground', 1, 'jabu_big_octo'), miniboss: true },
  ];
});

export const isSwampBigOcto = (actorId: number, params: number) => actorId === BIG_OCTO && params === 0;
