import type { Cosmetics } from './cosmetics';
import type { OptionRandomSettings } from './random-settings';
import type { Settings } from './settings';

import { applyEnemySpawnPreset } from './enemies';
import { randString } from './random';
import { makeSettings } from './settings';
import { makeCosmetics } from './cosmetics';
import { makeRandomSettings } from './random-settings';

export type Options = {
  mode: 'create' | 'random' | 'patch';
  seed: string;
  settings: Settings;
  cosmetics: Cosmetics;
  random: OptionRandomSettings;
  patch?: Uint8Array;
};

export type OptionsInput =
  Partial<
    Pick<Options, 'mode' | 'seed' | 'patch'>
    & { settings: Partial<Settings> }
    & { cosmetics: Partial<Cosmetics> }
    & { random: Partial<OptionRandomSettings> }
  >;

export const options = (opts: OptionsInput): Options => {
  const newOpts: Partial<Options> = {};

  newOpts.mode = opts.mode || 'create';
  newOpts.patch = opts.patch;

  if (opts.seed) {
    newOpts.seed = opts.seed.trim();
  } else {
    newOpts.seed = randString();
  }

  newOpts.settings = applyEnemySpawnPreset(makeSettings(opts.settings || {}));
  newOpts.cosmetics = makeCosmetics(opts.cosmetics || {});
  newOpts.random = makeRandomSettings(opts.random || {});

  return newOpts as Options;
};
