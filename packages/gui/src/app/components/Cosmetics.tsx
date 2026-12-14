import { equipmentFileRules, equipmentTargetOwners, equipmentUpdateTargetSelection } from '@ootmm/core';
import type { Cosmetics } from '@ootmm/generator';

import { COLORS, COSMETICS } from '@ootmm/generator';
import { type DragEvent, useEffect, useMemo, useRef, useState } from 'react';
import { CheckboxField } from './ui/CheckboxField';
import { EquipmentPreview } from './EquipmentPreview';
import { FileSelectField, FileUploadTile, SelectField } from './ui';
import {
  configureEquipmentFile,
  equipmentFromPlayerModel,
  inspectEquipmentFile,
  targetsForItem,
  type EquipmentGame,
  type EquipmentInspection,
} from './equipment-cosmetic';

import ootmmLogo from '../../assets/logo.png';
import { cosmeticFilesReady, useStore } from '../store';
import { equipmentModelSlots, isModelSlot, setModelEquipment, type ModelSlot } from '../model-equipment';
import { SettingAvailability } from './settings/Setting';

const COLOR_OPTIONS: { label: string, value: string }[] = [{ value: 'default', label: 'Default' }, { value: 'auto', label: 'Auto' }, { value: 'random', label: 'Random' }, ...Object.entries(COLORS).map(([key, x]) => ({ label: x.name, value: key }))];

function CosmeticTooltips({ cosmetic }: { cosmetic: string }) {
  const data = COSMETICS.find(x => x.key === cosmetic)!;
  const description = (data as any).description;

  let defaultValue = '';

  if (!description) {
    return null;
  }

  switch (data.type) {
    case 'boolean':
      defaultValue = data.default ? 'true' : 'false';
      break;
    case 'color':
      defaultValue = 'Default';
      break;
  }

  return <>
    <pre className="whitespace-pre-line flex flex-col gap-4">
      {description.split('<br>').join('\n')}
      <span>Default: <strong>{defaultValue}</strong></span>
    </pre>
  </>;
}

const pendingModels = new Map<ModelSlot, File>();

async function setPlayerModel(slot: ModelSlot, file: File | null) {
  await cosmeticFilesReady;
  const game = slot.startsWith('modelOot') ? 'oot' : 'mm';
  const key = game === 'oot' ? 'equipmentOot' : 'equipmentMm';
  const apply = (equipment: File | null) => useStore.setState(({ cosmetics }) => ({
    cosmetics: { ...cosmetics, [slot]: file, [key]: setModelEquipment(cosmetics[key], slot, equipment) },
  }));

  if (!file) {
    pendingModels.delete(slot);
    apply(null);
    return;
  }

  pendingModels.set(slot, file);
  if (!useStore.getState().cosmetics[slot])
    useStore.getState().setCosmetic(slot, file);
  try {
    const equipment = await equipmentFromPlayerModel(file, game);
    while (pendingModels.get(slot) === file) {
      if (!equipment) {
        apply(null);
        break;
      }
      const current = useStore.getState().cosmetics[key];
      const matches = await Promise.all(current.map(entry => entry instanceof File && equipment.matches(entry)));
      if (pendingModels.get(slot) !== file)
        return;
      if (current !== useStore.getState().cosmetics[key])
        continue;
      const match = current.find((entry, i) => matches[i] && entry instanceof File && equipmentModelSlots.has(entry))
        ?? current[matches.indexOf(true)];
      apply(match instanceof File ? match : equipment.file);
      break;
    }
  } catch (error) {
    if (pendingModels.get(slot) === file) {
      apply(null);
      throw error;
    }
  } finally {
    if (pendingModels.get(slot) === file)
      pendingModels.delete(slot);
  }
}

function Cosmetic({ cosmetic }: { cosmetic: keyof Cosmetics }) {
  const cosmetics = useStore(state => state.cosmetics);
  const setCosmetic = useStore(state => state.setCosmetic);
  const data = COSMETICS.find(x => x.key === cosmetic)!;
  const [equipmentError, setEquipmentError] = useState('');

  switch (data.type) {
  case 'color': {
      const selectedColorKey = cosmetics[cosmetic] as string;
      const colorValue = selectedColorKey && selectedColorKey !== 'default' && selectedColorKey !== 'auto' && selectedColorKey !== 'random'
        ? COLORS[selectedColorKey as keyof typeof COLORS]?.value
        : null;

      return (
        <SelectField
          key={cosmetic}
          value={selectedColorKey}
          label={data.name}
          color={colorValue}
          options={COLOR_OPTIONS}
          tooltip={(data as any).description && <CosmeticTooltips cosmetic={cosmetic} />}
          onSelect={v => setCosmetic(cosmetic, v)}
        />
      );
  }
    case 'file':
      return (
      <div><FileSelectField
          imageSrc={ootmmLogo}
          label={data.name}
        accept={data.ext.split(',').map(ext => `.${ext.trim()}`).join(',')}
          file={cosmetics[cosmetic] as File | null}
        onInput={f => {
          setEquipmentError('');
          if (isModelSlot(cosmetic)) {
            void setPlayerModel(cosmetic, f).catch(error => {
              if (f && useStore.getState().cosmetics[cosmetic] === f)
                setEquipmentError(`Could not inspect equipment in ${f.name}: ${errorMessage(error)}`);
            });
          } else {
            setCosmetic(cosmetic, f);
          }
        }}
      />{equipmentError && <div role="alert" className="text-sm text-red-400">{equipmentError}</div>}</div>
      );
    case 'boolean':
      return (
        <CheckboxField
          label={data.name}
          checked={!!(cosmetics[cosmetic])}
          tooltip={(data as any).description && <CosmeticTooltips cosmetic={cosmetic} />}
          onChange={(v) => setCosmetic(cosmetic, v)}
        />
      );
    default:
      return null;
  }
}

type Inspected = { inspection?: EquipmentInspection; error?: string };

function errorMessage(error: unknown) {
  return error instanceof Error ? error.message : String(error);
}

function EquipmentFileRow({
  file,
  globalIndex,
  localIndex,
  localCount,
  game,
  info,
  earlierOwners,
  onRemove,
  onMove,
  onReplace,
}: {
  file: File;
  globalIndex: number;
  localIndex: number;
  localCount: number;
  game: EquipmentGame;
  info?: Inspected;
  earlierOwners: ReadonlyMap<string, string>;
  onRemove: (globalIndex: number) => void;
  onMove: (localIndex: number, delta: number) => void;
  onReplace: (original: File, file: File, info: Inspected) => void;
}) {
  const [busy, setBusy] = useState(false);
  const [updateError, setUpdateError] = useState<string | null>(null);
  const inspection = info?.inspection;

  const owners = equipmentTargetOwners(inspection?.items ?? [], game, inspection?.config?.rules);

  const updateRule = async (sourceId: string, targetId: string, checked: boolean) => {
    if (!inspection || busy)
      return;
    const item = inspection.items.find(item => item.sourceId === sourceId);
    if (!item)
      return;
    setBusy(true);
    setUpdateError(null);
    try {
      const next = equipmentUpdateTargetSelection(owners, item, game, targetId, checked);
      const rules = equipmentFileRules(inspection.items, next);
      const configuredFile = await configureEquipmentFile(file, game, rules);

      const configuredInspection: EquipmentInspection = {
        items: inspection.items,
        config: { version: 1, game, rules },
      };
      onReplace(file, configuredFile, { inspection: configuredInspection });
    } catch (error) {
      setUpdateError(errorMessage(error));
    } finally {
      setBusy(false);
    }
  };

  return <div className="rounded border border-slate-600/50 bg-black/10 p-3 flex flex-col gap-3">
    <div className="flex items-center gap-2">
      <div className="min-w-0 flex-1">
        <div className="font-semibold truncate" title={file.name}>{file.name}</div>
        <div className="text-xs opacity-70">#{localIndex + 1} · lower files override higher files</div>
      </div>
      <button type="button" className="px-2 py-1 disabled:opacity-30" disabled={localIndex === 0 || busy} onClick={() => onMove(localIndex, -1)} title="Move up">↑</button>
      <button type="button" className="px-2 py-1 disabled:opacity-30" disabled={localIndex + 1 >= localCount || busy} onClick={() => onMove(localIndex, 1)} title="Move down">↓</button>
      <button type="button" className="px-2 py-1 text-lg" disabled={busy} onClick={() => onRemove(globalIndex)} title="Remove file" aria-label={`Remove ${file.name}`}>×</button>
    </div>

    {info?.error && <div className="text-sm text-red-400">{info.error}</div>}
    {updateError && <div className="text-sm text-red-400">{updateError}</div>}
    {!info?.error && !inspection && <div className="text-sm opacity-70">Inspecting equipment…</div>}
    {inspection && inspection.items.length === 0 && <div className="text-sm text-amber-400">No supported equipment was detected.</div>}

    {inspection?.items.map((item) => {
      const options = targetsForItem(item, game);
      const crossGame = item.nativeGame !== null && item.nativeGame !== game;
      return <div key={item.sourceId} className="rounded bg-black/10 px-3 py-2">
        <div className="flex gap-3 items-center">
          <EquipmentPreview item={item} fileName={file.name} />
          <div className="flex-1 min-w-0 break-words">
            <div className="font-medium">{item.label}</div>
            {item.sourcePath && <div className="text-sm break-all">{item.sourcePath}</div>}
            <div className="text-xs opacity-70">
              Detected {item.family}{item.nativeGame ? ` · source ${item.nativeGame.toUpperCase()}` : ''}
              {crossGame ? ' · cross-game mapping' : ''}
            </div>
            {options.length === 0 && <div className="text-xs text-amber-400 mt-1">No supported equipment target in {game.toUpperCase()}.</div>}
          </div>
        </div>
        {options.length > 0 && <fieldset className="mt-2 grid gap-1 sm:grid-cols-2" disabled={busy}>
          <legend className="text-xs opacity-70 mb-1">Apply {item.label} to</legend>
          {item.family === 'sword' && <div className="text-xs opacity-70 sm:col-span-2">Selecting a different sword moves the sole default assignment. Re-check the original slot to use the model on both.</div>}
          {options.map(option => {
            const owner = owners.get(option.id);
            const claimed = owner !== undefined && owner !== item.sourceId;
            return <label key={option.id} className={`flex items-center gap-2 text-sm ${claimed ? 'opacity-45 cursor-not-allowed' : 'cursor-pointer'}`}>
              <input type="checkbox" checked={owner === item.sourceId} disabled={claimed}
                onChange={event => updateRule(item.sourceId, option.id, event.currentTarget.checked)} />
              {option.label}
              {owner === item.sourceId && earlierOwners.has(option.id) &&
                <span className="text-xs text-yellow-400">Overrides {earlierOwners.get(option.id)}</span>}
            </label>;
          })}
        </fieldset>}
      </div>;
    })}
  </div>;
}

function EquipmentFilesField({ game, label, cosmeticKey }: { game: EquipmentGame; label: string; cosmeticKey: 'equipmentOot' | 'equipmentMm' }) {
  const cosmetics = useStore(state => state.cosmetics);
  const setCosmetic = useStore(state => state.setCosmetic);
  const value = cosmetics[cosmeticKey];
  const files = useMemo(() => Array.isArray(value) ? value.filter((entry): entry is File => entry instanceof File) : [], [value]);

  const inspectionCache = useRef(new WeakMap<File, Inspected>());
  const inspectionPending = useRef(new WeakSet<File>());
  const mounted = useRef(true);
  const dragDepth = useRef(0);
  const pendingAdds = useRef(Promise.resolve());
  const [, forceInspectionRender] = useState(0);
  const [addError, setAddError] = useState<string | null>(null);
  const [dragActive, setDragActive] = useState(false);

  useEffect(() => {
    mounted.current = true;
    return () => { mounted.current = false; };
  }, []);

  useEffect(() => {
    for (const file of files) {
      if (inspectionCache.current.has(file) || inspectionPending.current.has(file))
        continue;
      inspectionPending.current.add(file);
      void inspectEquipmentFile(file).then(
        (inspection) => inspectionCache.current.set(file, { inspection }),
        (error) => inspectionCache.current.set(file, { error: errorMessage(error) }),
      ).finally(() => {
        inspectionPending.current.delete(file);
        if (mounted.current)
          forceInspectionRender((version) => version + 1);
      });
    }
  }, [files]);

  const priorOwners = new Map<string, string>();
  const entries = files.map((file, globalIndex) => {
    const info = inspectionCache.current.get(file);
    const earlierOwners = new Map(priorOwners);
    const inspection = info?.inspection;
    if (inspection) {
      const owners = equipmentTargetOwners(inspection.items, game, inspection.config?.rules);
      for (const target of owners.keys())
        priorOwners.set(target, `#${globalIndex + 1} ${file.name}`);
    }
    return { file, globalIndex, info, earlierOwners };
  });

  const setFiles = (next: File[]) => setCosmetic(cosmeticKey, next);

  const appendBatch = async (incoming: readonly File[]) => {
    if (incoming.length === 0)
      return;
    setAddError(null);
    const added: File[] = [];
    const errors: string[] = [];

    for (const file of incoming) {
      if (!/\.(?:pak|zobj)$/i.test(file.name)) {
        errors.push(`${file.name}: only .pak and .zobj equipment files are supported`);
        continue;
      }
      try {
        const configuredFile = await configureEquipmentFile(file, game);
        const inspection = await inspectEquipmentFile(configuredFile);
        inspectionCache.current.set(configuredFile, { inspection });
        added.push(configuredFile);
      } catch (error) {
        errors.push(`${file.name}: ${errorMessage(error)}`);
      }
    }

    if (!mounted.current)
      return;
    if (errors.length)
      setAddError(errors.join('\n'));
    if (added.length) {
      const current = useStore.getState().cosmetics[cosmeticKey];
      const existing = Array.isArray(current) ? current.filter((entry): entry is File => entry instanceof File) : [];
      setFiles([...existing, ...added]);
    }
    forceInspectionRender((version) => version + 1);
  };

  const addFiles = (incoming: File[]) => {
    pendingAdds.current = pendingAdds.current.then(() => appendBatch(incoming)).catch(error => {
      if (mounted.current)
        setAddError(errorMessage(error));
    });
  };

  const replace = (original: File, file: File, info: Inspected) => {
    const current = useStore.getState().cosmetics[cosmeticKey];
    if (!Array.isArray(current) || !current.includes(original))
      return;
    const slots = equipmentModelSlots.get(original);
    if (slots)
      equipmentModelSlots.set(file, slots);
    inspectionCache.current.set(file, info);
    setFiles(current.map(entry => entry === original ? file : entry) as File[]);
    forceInspectionRender((version) => version + 1);
  };

  const move = (localIndex: number, delta: number) => {
    const other = localIndex + delta;
    if (other < 0 || other >= entries.length)
      return;
    const a = entries[localIndex].globalIndex;
    const b = entries[other].globalIndex;
    const next = [...files];
    [next[a], next[b]] = [next[b], next[a]];
    setFiles(next);
  };

  const onDragEnter = (event: DragEvent<HTMLElement>) => {
    event.preventDefault();
    event.stopPropagation();
    dragDepth.current += 1;
    setDragActive(true);
  };

  const onDragOver = (event: DragEvent<HTMLElement>) => {
    event.preventDefault();
    event.stopPropagation();
    if (event.dataTransfer)
      event.dataTransfer.dropEffect = 'copy';
  };

  const onDragLeave = (event: DragEvent<HTMLElement>) => {
    event.preventDefault();
    event.stopPropagation();
    dragDepth.current = Math.max(0, dragDepth.current - 1);
    if (dragDepth.current === 0)
      setDragActive(false);
  };

  const onDrop = (event: DragEvent<HTMLElement>) => {
    event.preventDefault();
    event.stopPropagation();
    dragDepth.current = 0;
    setDragActive(false);
    if (event.dataTransfer)
      void addFiles(Array.from(event.dataTransfer.files));
  };

  return <section className="rounded-lg border border-slate-500/40 p-4 flex flex-col gap-4">
    <div>
      <h2 className="text-xl font-semibold text-center">{label}</h2>
    </div>

    <div
      className={`self-center rounded ${dragActive ? 'ring-2' : ''}`}
      onDragEnter={onDragEnter}
      onDragOver={onDragOver}
      onDragLeave={onDragLeave}
      onDrop={onDrop}
    >
      <FileUploadTile imageSrc={ootmmLogo} active={files.length > 0 || dragActive}
        caption={dragActive ? 'Drop to add files' : files.length ? 'Add more files' : 'Choose or drop files'}>
        <input type="file" accept=".pak,.zobj" multiple aria-label={`Add ${label} files`}
          className="opacity-0 w-full h-full cursor-pointer"
          onChange={event => {
            addFiles(Array.from(event.currentTarget.files ?? []));
            event.currentTarget.value = '';
          }}
        />
      </FileUploadTile>
    </div>
    <p className="text-sm text-center opacity-70" aria-live="polite">
      {files.length ? `${files.length} ${files.length === 1 ? 'file' : 'files'} added` : 'Accepts .pak and .zobj files'}
    </p>

    {addError && <pre className="whitespace-pre-wrap text-sm text-red-400">{addError}</pre>}
    <div className="flex flex-col gap-3">
      {entries.map((entry, localIndex) => <EquipmentFileRow
        key={`${entry.file.name}:${entry.file.lastModified}:${entry.globalIndex}`}
        file={entry.file}
        globalIndex={entry.globalIndex}
        localIndex={localIndex}
        localCount={entries.length}
        game={game}
        info={entry.info}
        earlierOwners={entry.earlierOwners}
        onRemove={(globalIndex) => setFiles(files.filter((_, index) => index !== globalIndex))}
        onMove={move}
        onReplace={replace}
      />)}
    </div>
  </section>;
}

export function AssetDiskOption() {
  const enabled = useStore(state => state.cosmetics.generateAssetDisk);
  return <section aria-label="Asset storage" className="space-y-2">
    <Cosmetic cosmetic="generateAssetDisk" />
    <div className="ml-8 space-y-2 text-sm">
      {enabled ? <>
        <p>Keep the ROM and its matching <code>.z64.ndd</code> file together. Both files are required to play.</p>
        <details>
          <summary className="cursor-pointer">Playing with an asset disk</summary>
          <p className="mt-2">
            Streaming is experimental. On a compatible emulator, configure the Japanese 64DD IPL and load the ROM with the disk.
          </p>
          <p className="mt-2">
            On EverDrive-64 (v1, v2, v2.5, v3, X5 or X7), ED64Plus, Super 64 or SummerCart64,
            put both files in your games folder on a FAT32 card and launch the ROM.
            If the disk isn’t found, put it in /OOTMM/ at the root of the card. If prompted, select FlashRAM.
          </p>
        </details>
      </> : <p>Generate a standalone ROM. If the assets exceed the 64 MB limit, you’ll see a warning.</p>}
    </div>
  </section>;
}

export function CosmeticsEditor() {
  const settings = useStore(state => state.settings);
  const musicOptions: (keyof Cosmetics)[] = ['musicCategories', 'nightBgm', 'musicNames'];
  const nonFiles = COSMETICS.filter(c => c.type !== 'file' && c.key !== 'generateAssetDisk' && !musicOptions.includes(c.key));
  const games = (['oot', 'mm'] as const).filter(game => settings.games === 'ootmm' || settings.games === game);

  return <main className="p-8">
    <AssetDiskOption />
    <div className="mt-6 grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-4">
      {nonFiles.map(c => (
        <SettingAvailability key={c.key} condition={(c as any).cond}>
          <Cosmetic cosmetic={c.key}/>
        </SettingAvailability>
      ))}
    </div>
    <div className="grid gap-8 mt-12">
      <section aria-label="Custom Music" className="grid gap-4">
        <Cosmetic cosmetic="music" />
        <div className="flex flex-wrap justify-center gap-x-6 gap-y-2">
          {musicOptions.map(key => <Cosmetic key={key} cosmetic={key} />)}
        </div>
        <div className="mx-auto max-w-3xl space-y-2 text-center text-sm">
          <p>Choose an .ootrs or .mmrs track, or a ZIP with day and night tracks together.</p>
          <p className="opacity-75">
            Enable Music Categories and Nighttime BGM to use tracks tagged <strong>Night</strong>.
            Untagged tracks stay in the normal shuffle.
          </p>
          <details>
            <summary className="cursor-pointer">How to tag night tracks</summary>
            <p className="mt-2">
              Add <code>Night</code> to the fourth line of an .ootrs .meta file (e.g. <code>Field,Night</code>)
              or to the .mmrs categories.txt file (e.g. <code>0-Night</code>).
              To pick an area, put a tagged track in a ZIP folder like <code>Slots/OOT_HYRULE_FIELD/</code>
              or <code>Slots/MM_CLOCK_TOWN_SOUTH/</code>.
            </p>
          </details>
        </div>
      </section>
      {games.map(game => {
        const suffix = game === 'oot' ? 'Oot' : 'Mm';
        const title = game === 'oot' ? 'Ocarina of Time' : "Majora's Mask";
        return <section key={game} aria-label={title} className="grid items-start gap-4 sm:grid-cols-2 lg:grid-cols-4">
          <Cosmetic cosmetic={`model${suffix}ChildLink`} />
          <Cosmetic cosmetic={`model${suffix}AdultLink`} />
          <Cosmetic cosmetic={`voice${suffix}ChildLink`} />
          <Cosmetic cosmetic={`voice${suffix}AdultLink`} />
        </section>;
      })}
      <div className={games.length === 2 ? 'grid gap-6 md:grid-cols-2' : 'grid gap-6'}>
        {games.map(game => <EquipmentFilesField
          key={game}
          game={game}
          cosmeticKey={game === 'oot' ? 'equipmentOot' : 'equipmentMm'}
          label={game === 'oot' ? 'Ocarina of Time Equipment' : "Majora's Mask Equipment"}
        />)}
      </div>
    </div>
  </main>;
}
