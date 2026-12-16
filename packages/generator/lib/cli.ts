import type { OptionsInput } from '@ootmm/core';

import { promises as fs } from 'fs';
import YAML from 'yaml';

import { PRESETS, SETTINGS, generate, importSettings, makeSettings } from './combo';

function readFileUint8(path: string): Promise<Uint8Array> {
  return fs.readFile(path).then((x) => new Uint8Array(x.buffer, x.byteOffset, x.byteLength));
}

function parseSettings(data: any): any {
  const result = {} as any;
  for (const key in data) {
    if (['startingItems', 'tricks', 'junkLocations', 'specialConds', 'plando', 'hints', 'enemyShuffleWeights', 'enemyShuffleExcluded'].includes(key)) {
      result[key] = data[key];
      continue;
    }
    const setting = SETTINGS.find((x) => x.key === key);
    if (!setting) {
      console.log(`warn: Unknown setting: ${key}`);
      continue;
    }
    switch (setting.type) {
    case 'set':
      if (data[key] instanceof Array) {
        result[key] = { type: 'specific', values: Array.from(new Set(data[key])) };
      } else if (data[key] instanceof Object) {
        result[key] = { ...data[key] };
      } else {
        result[key] = { type: data[key] };
      }
      break;
    default:
      result[key] = data[key];
      break;
    }
  }
  return result;
}

const makeOptions = async (args: string[]): Promise<OptionsInput> => {
  const opts: OptionsInput = {};
  opts.settings = {};

  for (let i = 0; i < args.length; i++) {
    const opt = args[i];
    switch (opt) {
    case '--seed':
      opts.seed = args[++i];
      break;
    case '--random':
      opts.mode = 'random';
      break;
    case '--config': {
      const configFile = await fs.readFile(args[++i]);
      const config = YAML.parse(configFile.toString());
      const settingsVal = config.settings;
      if (settingsVal) {
        if (typeof settingsVal === 'string') {
          opts.settings = importSettings(settingsVal);
        } else {
          opts.settings = parseSettings(config.settings);
        }
      }
      if (config.cosmetics) {
        opts.cosmetics = config.cosmetics;
      }
      if (config.seed) {
        opts.seed = config.seed.toString().trim();
      }
      break;
    }
    case '--patch': {
      const patch = await readFileUint8(args[++i]);
      opts.patch = patch;
      opts.mode = 'patch';
      break;
    }
    case '--settings': {
      opts.settings = makeSettings(importSettings(args[++i]));
      break;
    }
    case '--preset': {
      const presetName = args[++i];
      const preset = PRESETS[presetName];
      if (!preset) {
        throw new Error(`Unknown preset: ${presetName}`);
      }
      opts.settings = preset;
      break;
    }
    default:
      throw new Error(`Unknown option: ${opt}`);
    }
  }
  return opts;
};

const main = async () => {
  const opts = await makeOptions(process.argv.slice(2));
  const [oot, mm] = await Promise.all([
    readFileUint8('../../roms/oot.z64'),
    readFileUint8('../../roms/mm.z64'),
  ]);
  const gen = generate({ oot, mm, opts });
  const { files } = await gen.run();
  await fs.mkdir('../../out', { recursive: true });
  return Promise.all(files.map(x => fs.writeFile(`../../out/${x.name}`, x.data)));
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
