import { useMemo, useState } from 'react';
import { FaXmark } from 'react-icons/fa6';
import {
  enemyDefinition, enemyPlandoSlotIds, enemyPlandoTargets, enemySceneName, spawnEncounter,
  ENEMIES, ENEMY_GOLD_SKULLTULA_SOURCES, MM_GENERIC_GROTTOS, type Settings,
} from '@ootmm/core';
import { useStore } from '../store';
import { Button, Card, Select } from './ui';

const games = { oot: 'OoT', mm: 'MM' };
type Game = keyof typeof games;

const collator = new Intl.Collator('en', { numeric: true });
const byLabel = (a: { label: string }, b: { label: string }) => collator.compare(a.label, b.label);

function slotLabel(id: string) {
  const { game, locations, sourceKey, sharedController } = spawnEncounter(id);
  const source = enemyDefinition(sourceKey!);
  const gold = ENEMY_GOLD_SKULLTULA_SOURCES.find(row => row.key === sourceKey);
  if (gold)
    return `${games[game]} · ${gold.location} · Gold Skulltula`;

  const [, layout, scene, room, setup, slot] = (id.includes('/named/') ? locations[0] : id).split('/');
  const grotto = MM_GENERIC_GROTTOS.find(g => layout === 'grotto-' + g.id);
  const area = grotto ? grotto.name + ' Grotto' : enemySceneName(game, +scene)?.replace(/^Temple (.+)$/, '$1 Temple') ?? `Scene ${scene}`;
  const name = source.name.startsWith(game + '-')
    ? ENEMIES.find(row => row.key === source.name + '-foreign')?.name ??
      source.name.slice(game.length + 1).replace(/-restored$/, '').replaceAll('-', ' ').replace(/\b\w/g, ch => ch.toUpperCase())
    : source.name.replace(/([a-z])([A-Z])/g, '$1 $2').replace('Re Dead', 'ReDead');
  const where = sharedController ? 'Shared encounter' : id.includes('/named/')
    ? `Spawn ${source.key.split('-').at(-1)}`
    : `Room ${room}${+setup ? ' · Setup ' + setup : ''} · Slot ${slot}`;
  return `${games[game]} · ${area}${layout === 'mq' && !id.includes('/named/') ? ' MQ' : ''} · ${where} · ${name}`;
}

function targetOptions(settings: Settings, host: Game) {
  const options = enemyPlandoTargets(settings, host).map(enemy => {
    const donor = enemy.donor ?? enemy.game;
    return {
      value: enemy.key,
      label: enemy.name + (donor === host ? '' : ` (${games[donor]})`),
      params: enemy.spawnParams,
    };
  });
  const names = new Set<string>();
  const duplicates = new Set<string>();
  for (const { label } of options) {
    if (names.has(label))
      duplicates.add(label);
    names.add(label);
  }
  return options.map(({ value, label, params }) => ({
    value, label: duplicates.has(label) ? `${label} [0x${params.toString(16)}]` : label,
  })).sort(byLabel);
}

export function EnemyPlando() {
  const settings = useStore(state => state.settings);
  const patchSettings = useStore(state => state.patchSettings);
  const placements = settings.plando.enemies ?? {};
  const [slot, setSlot] = useState<string | null>(null);
  const [enemy, setEnemy] = useState<string | null>(null);
  const slots = useMemo(() => enemyPlandoSlotIds(settings).map(value => ({
    value, label: slotLabel(value),
  })).sort(byLabel), [settings]);
  const rosters = useMemo(() => ({ oot: targetOptions(settings, 'oot'), mm: targetOptions(settings, 'mm') }), [settings]);
  const selected = slots.find(option => option.value === slot);
  const targets = selected ? rosters[spawnEncounter(selected.value).game] : [];
  const canPlace = !!selected && targets.some(option => option.value === enemy);
  const entries = Object.entries(placements).map(([id, key]) => {
    const option = slots.find(option => option.value === id);
    const game = id.startsWith('oot/') ? 'oot' : 'mm';
    const target = rosters[game].find(option => option.value === key);
    return { id, label: option?.label ?? slotLabel(id), name: target?.label ?? enemyDefinition(key).name, active: !!option && !!target };
  }).sort(byLabel);

  const place = () => {
    if (!selected || !enemy || !canPlace)
      return;
    patchSettings({ plando: { enemies: { [selected.value]: enemy } } });
    setSlot(null);
    setEnemy(null);
  };

  return (
    <main className="flex h-full flex-col gap-4">
      <p className="text-sm">
        Cross-game enemies and minibosses follow your shuffle settings. Manual placements ignore exclusions,
        weights and room rules, so some combinations may cause crashes or make the seed unbeatable.
      </p>
      <nav className="flex flex-wrap items-end gap-2">
        <div className="min-w-64 flex-[2]">
          <label htmlFor="enemy-slot" className="text-sm font-semibold">Enemy slot</label>
          <Select id="enemy-slot" searcheable clearable placeholder="Search by area, room, slot or original enemy"
            options={slots} value={selected?.value ?? null} onSelect={id => {
              setSlot(id);
              setEnemy(null);
            }} onClear={() => { setSlot(null); setEnemy(null); }}/>
        </div>
        <div className="min-w-48 flex-1">
          <label htmlFor="enemy-target" className="text-sm font-semibold">Replacement</label>
          <Select id="enemy-target" searcheable placeholder={selected ? 'Search enemies' : 'Choose a slot first'}
            options={targets} value={enemy} onSelect={setEnemy}/>
        </div>
        <Button disabled={!canPlace} onClick={place}>{selected && placements[selected.value] ? 'Replace' : 'Add'}</Button>
        <Button variant="danger" disabled={!entries.length}
          onClick={() => patchSettings({ plando: { enemies: null } })}>Remove All</Button>
      </nav>
      <Card className="flex-1 overflow-y-auto">
        {!entries.length && <div className="m-auto text-3xl text-gray-500">No Plando Enemies</div>}
        {entries.map(({ id, label, name, active }) => (
          <div key={id} className="flex items-center gap-2">
            <button aria-label={`Remove ${label}`} className="cursor-pointer p-1 hover:text-red-500"
              onClick={() => patchSettings({ plando: { enemies: { [id]: null } } })}><FaXmark/></button>
            <span>{label} → <strong>{name}</strong>{!active && ' (inactive with current settings)'}</span>
          </div>
        ))}
      </Card>
    </main>
  );
}
