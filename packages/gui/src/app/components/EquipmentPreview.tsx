import { readEquipmentKeep, type EquipmentSourceItem } from '@ootmm/generator';
import { useStore } from '@/app/store';
import { useEffect, useLayoutEffect, useRef, useState } from 'react';
import { LuRotateCcw, LuRotateCw, LuX, LuZoomIn } from 'react-icons/lu';
import { renderEquipment } from './equipment-preview';

const keeps = new WeakMap<File, Promise<Uint8Array>>();

function draw(canvas: HTMLCanvasElement, item: EquipmentSourceItem, keep?: Uint8Array, angle = 0) {
  const size = canvas.width;
  const context = canvas.getContext('2d');
  if (!context)
    return false;
  const pixels = renderEquipment(item, size, angle, keep);
  if (!pixels)
    return false;
  context.putImageData(new ImageData(pixels, size, size), 0, 0);
  return true;
}

function EquipmentDetail({ item, fileName, keep, onClose }: {
  keep?: Uint8Array;
  item: EquipmentSourceItem;
  fileName: string;
  onClose: () => void;
}) {
  const dialog = useRef<HTMLDialogElement>(null);
  const canvas = useRef<HTMLCanvasElement>(null);
  const [turn, setTurn] = useState(0);
  const [visible, setVisible] = useState(true);

  useLayoutEffect(() => {
    dialog.current?.showModal();
  }, []);

  useLayoutEffect(() => {
    setVisible(draw(canvas.current!, item, keep, turn * Math.PI / 4));
  }, [item, keep, turn]);

  return <dialog ref={dialog} onClose={onClose} aria-label={`${item.label} preview`}
    className="m-auto w-md max-w-[90vw] rounded-xl border border-slate-600 bg-slate-900 text-white shadow-xl backdrop:bg-black/65">
    <div className="flex items-start gap-3 px-5 pt-4">
      <div className="min-w-0 flex-1">
        <h3 className="text-lg font-semibold break-words">{item.label}</h3>
        <div className="text-xs text-slate-300 break-all">{fileName}{item.sourcePath && ` · ${item.sourcePath}`}</div>
      </div>
      <button type="button" onClick={() => dialog.current?.close()} aria-label="Close preview"
        className="rounded p-2 hover:bg-slate-700 cursor-pointer"><LuX size={20} /></button>
    </div>
    <div className="relative mx-auto my-2 w-full max-w-[55vh] bg-radial from-slate-600 to-slate-900 to-70%">
      <canvas ref={canvas} width={512} height={512} className={visible ? 'w-full' : 'w-full invisible'} />
      {!visible && <div className="absolute inset-0 grid place-items-center">No preview at this angle</div>}
    </div>
    <div className="flex justify-center items-center gap-3 pb-4">
      <button type="button" aria-label="Rotate left" className="p-2 rounded hover:bg-slate-700 cursor-pointer"
        onClick={() => setTurn(t => t - 1)}><LuRotateCcw size={20} /></button>
      <button type="button" className="rounded px-3 py-2 text-sm hover:bg-slate-700 cursor-pointer"
        onClick={() => setTurn(0)}>Reset view</button>
      <button type="button" aria-label="Rotate right" className="p-2 rounded hover:bg-slate-700 cursor-pointer"
        onClick={() => setTurn(t => t + 1)}><LuRotateCw size={20} /></button>
    </div>
  </dialog>;
}

export function EquipmentPreview({ item, fileName }: { item: EquipmentSourceItem; fileName: string }) {
  const canvas = useRef<HTMLCanvasElement>(null);
  const [ready, setReady] = useState<boolean | null>(null);
  const [open, setOpen] = useState(false);
  const game = item.nativeGame;
  const file = useStore(state => game && state.config.files[game]);
  const [keep, setKeep] = useState<Uint8Array>();

  useEffect(() => {
    setKeep(undefined);
    if (!file || !game)
      return;
    let active = true;
    const pending = keeps.get(file) ?? readEquipmentKeep(game, file);
    keeps.set(file, pending);
    pending.then(bytes => {
      if (active) setKeep(bytes);
    }).catch(() => {});
    return () => { active = false; };
  }, [file, game]);

  useEffect(() => {
    const target = canvas.current!;
    setReady(null);
    if (typeof IntersectionObserver === 'undefined') {
      setReady(draw(target, item, keep));
      return;
    }
    const observer = new IntersectionObserver(entries => {
      if (entries.some(entry => entry.isIntersecting)) {
        observer.disconnect();
        setReady(draw(target, item, keep));
      }
    }, { rootMargin: '200px' });
    observer.observe(target);
    return () => observer.disconnect();
  }, [item, keep]);

  return <>
    <button type="button" disabled={!ready} aria-haspopup="dialog"
      aria-label={ready === false ? `No preview for ${item.label}` : `Enlarge ${item.label} from ${item.sourcePath ?? fileName}`}
      title={ready ? 'Enlarge preview' : undefined} onClick={() => setOpen(true)}
      className="relative size-24 shrink-0 rounded-lg border border-slate-500/60 bg-radial from-slate-600 to-slate-900 text-white enabled:cursor-zoom-in enabled:hover:border-sky-400 focus-visible:ring-2">
      <canvas ref={canvas} width={192} height={192} className={ready ? 'w-full' : 'w-full invisible'} />
      {ready && <LuZoomIn className="absolute right-1.5 bottom-1.5 drop-shadow-md" />}
      {ready === false && <span className="absolute inset-0 grid place-items-center text-xs text-slate-300">No preview</span>}
    </button>
    {open && <EquipmentDetail item={item} keep={keep} fileName={fileName} onClose={() => setOpen(false)} />}
  </>;
}
