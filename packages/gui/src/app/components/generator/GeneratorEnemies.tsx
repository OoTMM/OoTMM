import { useState } from 'react';
import { LuSettings, LuWrench } from 'react-icons/lu';
import { defaultEnemyShuffleWeight, enemyShuffleEnabled, enemyShuffleRoster } from '@ootmm/core';
import { useStore } from '@/app/store';
import { EnemyPlando } from '../EnemyPlando';
import { TabView } from '../nav';
import { Setting } from '../settings/Setting';
import { SettingsGroup } from '../settings/SettingsGroup';
import { Card, Input, Tooltip } from '../ui';

const gameLabels = { oot: 'OoT', mm: 'MM' };

type Game = keyof typeof gameLabels;

function sortedRoster(game: Game) {
  return enemyShuffleRoster(game, true)
    .map(row => {
      const origin = row.key === 'oot:oot-alien' ? 'mm' : row.donor;
      return { ...row, label: origin === game ? row.name : `${row.name} (${gameLabels[origin]})` };
    })
    .sort((a, b) => a.label.localeCompare(b.label));
}

const rosters = { oot: sortedRoster('oot'), mm: sortedRoster('mm') };

const minEnemyWeight = 0.01;

const maxEnemyWeight = 1000;

function EnemyWeightInput({ name, weight, disabled, onChange }: {
  name: string;
  weight: number;
  disabled: boolean;
  onChange: (weight: number) => void;
}) {
  return (
    <input type="number" min={0} max={maxEnemyWeight} step="any"
      className="w-20 rounded border px-2 py-1" aria-label={name + ' weight'}
      key={weight} defaultValue={weight} disabled={disabled}
      onKeyDown={event => {
        if (event.key === 'Enter')
          event.currentTarget.blur();
      }}
      onBlur={event => {
        const value = event.currentTarget.valueAsNumber;
        if (value === 0 || (value >= minEnemyWeight && value <= maxEnemyWeight))
          onChange(value);
        else
          event.currentTarget.value = String(weight);
      }} />
  );
}

const headerClass = 'sticky top-0 z-20 border-b border-gray-300 bg-white p-2 dark:border-gray-700 dark:bg-gray-900';

function EnemyTable({ game, query }: { game: Game; query: string }) {
  const settings = useStore(state => state.settings);
  const patchSettings = useStore(state => state.patchSettings);
  const enabled = enemyShuffleEnabled(settings, game);
  const otherRoster = rosters[game === 'oot' ? 'mm' : 'oot'];
  const legacyPrefix = game + ':';
  const rows = rosters[game].filter(row => row.label.toLowerCase().includes(query));

  return (
    <section className="flex min-w-0 flex-col gap-3" aria-label={gameLabels[game]}>
      <h2 className="text-lg font-bold">{gameLabels[game]}</h2>
      <Card className="overflow-hidden p-0">
        <div className="isolate max-h-[36rem] overflow-auto">
          <table className="w-full border-separate border-spacing-0 text-left text-sm">
            <thead>
              <tr className="ux-border-b">
                <th scope="col" className={headerClass}>Enemy</th>
                <th scope="col" className={headerClass + ' text-center'}>
                  <span className="inline-flex items-center gap-1">
                    Exclude
                    <Tooltip>Prevent this enemy from being chosen as a replacement.</Tooltip>
                  </span>
                </th>
                <th scope="col" className={headerClass}>
                  <span className="inline-flex items-center gap-1">
                    Weight
                    <Tooltip>Weight controls how often an eligible enemy type is chosen. A weight of 0 excludes it from replacements. Variants under one entry share that weight.</Tooltip>
                  </span>
                </th>
              </tr>
            </thead>
            <tbody>
              {rows.length === 0 && <tr><td colSpan={3} className="p-2 text-center">No matching enemies</td></tr>}
              {rows.map(row => {
                const disabled = settings.enemyShuffleVanillaWeights || !enabled || (row.donor !== game && !settings.crossGameEnemies && !(game === 'oot' ? settings.enemyShuffleOotMinibossOnly : settings.enemyShuffleMmMinibossOnly)) ||
                  (row.miniboss && !settings.enemyShuffleMinibosses && !(game === 'oot' ? settings.enemyShuffleOotMinibossOnly : settings.enemyShuffleMmMinibossOnly)) ||
                  (!row.miniboss && (game === 'oot' ? settings.enemyShuffleOotMinibossOnly : settings.enemyShuffleMmMinibossOnly));
                const keys = settings.enemyShuffleExcluded.filter(key =>
                  key === row.key || row.legacyKeys.includes(key) ||
                  (key.startsWith(legacyPrefix) && row.legacyKeys.includes(key.slice(legacyPrefix.length))),
                );
                const defaultWeight = defaultEnemyShuffleWeight(row.miniboss, row.name);
                const weight = settings.enemyShuffleWeights[row.key] ?? defaultWeight;
                const excluded = keys.length > 0;
                const muted = disabled || excluded || weight === 0;
                return (
                  <tr key={row.key} className={'ux-border-b last:border-b-0' + (muted ? ' opacity-50 grayscale' : '')}>
                    <td className="p-2">{row.label}</td>
                    <td className="p-2 text-center">
                      <input type="checkbox" checked={excluded} disabled={disabled}
                        aria-label={'Exclude ' + row.label}
                        onChange={event => {
                          if (event.currentTarget.checked) {
                            patchSettings({ enemyShuffleExcluded: { add: [row.key] } });
                            return;
                          }
                          const removed = new Set(keys);
                          const preserve = otherRoster.filter(other => other.legacyKeys.some(key => removed.has(key)));
                          patchSettings({
                            enemyShuffleExcluded: {
                              set: [
                                ...settings.enemyShuffleExcluded.filter(key => !removed.has(key)),
                                ...preserve.map(other => other.key),
                              ]
                            }
                          });
                        }} />
                    </td>
                    <td className="p-2">
                      <EnemyWeightInput name={row.label} weight={weight} disabled={disabled} onChange={value => {
                        if (value === weight)
                          return;
                        const weights = { ...settings.enemyShuffleWeights };
                        if (value === defaultWeight)
                          delete weights[row.key];
                        else
                          weights[row.key] = value;
                        patchSettings({ enemyShuffleWeights: weights });
                      }} />
                    </td>
                  </tr>
                );
              })}
            </tbody>
          </table>
        </div>
      </Card>
    </section>
  );
}

function EnemySettings() {
  const preset = useStore(state => state.settings.enemyShuffleVanillaWeights);
  const locked = preset ? 'pointer-events-none opacity-50' : '';
  return (
    <div className="grid grid-cols-1 gap-5 xl:grid-cols-2">
      <SettingsGroup title="Ocarina of Time">
        <div className="grid grid-cols-2 gap-4">
          <Setting setting="enemyShuffleOot" label="Shuffle enemies" />
          <fieldset disabled={preset} className={locked}>
            <Setting setting="enemyShuffleOotMinibossOnly" label="Minibosses only" />
          </fieldset>
        </div>
        <fieldset disabled={preset} className={'grid gap-4 ' + locked}>
          <Setting setting="enemyShuffleOotMode" label="Enemy placement" />
          <Setting setting="enemyShuffleOotExcludeScriptedSpawns" label="Keep Hyrule Field and desert spawns vanilla" />
        </fieldset>
      </SettingsGroup>

      <SettingsGroup title="Majora's Mask">
        <div className="grid grid-cols-2 gap-4">
          <Setting setting="enemyShuffleMm" label="Shuffle enemies" />
          <fieldset disabled={preset} className={locked}>
            <Setting setting="enemyShuffleMmMinibossOnly" label="Minibosses only" />
          </fieldset>
        </div>
        <fieldset disabled={preset} className={'grid gap-4 ' + locked}>
          <Setting setting="enemyShuffleMmMode" label="Enemy placement" />
          <Setting setting="enemyShuffleMmPoeHut" label="Shuffle Poe Hut" />
          <Setting setting="enemyShuffleLaggySpawns" label="Shuffle dense enemy groups (may cause lag)" />
        </fieldset>
      </SettingsGroup>

      <SettingsGroup title="Shared options">
        <Setting setting="crossGameEnemies" label="Cross-game enemies" />
        <fieldset disabled={preset} className={'grid grid-cols-2 items-center gap-4 ' + locked}>
          <Setting setting="enemyShuffleGoldSkulltulas" label="Shuffle Gold Skulltulas" />
          <Setting setting="enemyShuffleBari" label="Shuffle Bari splits" />
          <Setting setting="enemyShuffleEeno" label="Shuffle Eeno splits" />
        </fieldset>
        <Setting setting="enemyShuffleEasyTakkuri" label="Easy Takkuri's" />
        <Setting setting="enemyShuffleInfiniteRange" label="Infinite enemy engagement range" />
        <Setting setting="soulsEnemyLens" label="Enemy Soul ghosts" />
      </SettingsGroup>

      <SettingsGroup title="Miniboss encounters">
        <fieldset disabled={preset} className={'grid gap-4 ' + locked}>
          <Setting setting="enemyShuffleMinibosses" label="Allow minibosses as replacements" />
          <Setting setting="enemyShufflePreserveMinibosses" label="Keep original miniboss encounters vanilla" />
          <Setting setting="enemyShuffleAdditionalMinibossEncounters" />
          <Setting setting="enemyShuffleMinibossType" label="Miniboss placement" />
        </fieldset>
      </SettingsGroup>
    </div>
  );
}

function EnemyShuffle() {
  const [search, setSearch] = useState('');
  const query = search.trim().toLowerCase();

  return (
    <main className="flex flex-col gap-8 p-4">
      <Setting setting="enemyShuffleVanillaWeights" />
      <EnemySettings />
      <div className="flex flex-col gap-4">
        <h1 className="text-xl font-bold">Enemy Pool</h1>
        <Input type="search" aria-label="Search enemies" placeholder="Search enemies"
          value={search} onChange={setSearch} />
        <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
          <EnemyTable game="oot" query={query} />
          <EnemyTable game="mm" query={query} />
        </div>
      </div>
    </main>
  );
}

export function GeneratorEnemies() {
  const enabled = useStore(({ settings }) => enemyShuffleEnabled(settings, 'oot') || enemyShuffleEnabled(settings, 'mm'));
  return (
    <TabView key={String(enabled)} routes={[
      { name: 'Enemy Shuffle', icon: LuSettings, component: EnemyShuffle },
      { name: 'Enemy Plando', icon: LuWrench, component: EnemyPlando, disabled: !enabled },
    ]}/>
  );
}
