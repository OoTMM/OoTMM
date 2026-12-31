import type { SeedCapacity } from '@ootmm/generator';
import { useLayoutEffect, useRef } from 'preact/hooks';

import { ProgressBar } from '../Progress';
import { useStore } from '@/app/store';

export function SeedCounter({ compact = false }: { compact?: boolean }) {
  const result = useStore(state => state.capacity);
  const previous = useRef<SeedCapacity | null>(null);
  useLayoutEffect(() => {
    if (result !== 'pending')
      previous.current = result === 'error' ? null : result;
  }, [result]);
  const capacity = result === 'pending' ? previous.current : result;
  const settings = useStore(state => state.settings);
  const variableCounts = settings.erDoors === 'mixedDungeons' ||
    [settings.mqDungeons, settings.jpLayouts, settings.smallKeyRingOot, settings.smallKeyRingMm, settings.silverRupeePouches]
      .some(option => option.type === 'random' || option.type === 'random-mixed');

  if (capacity === 'error')
    return <p role="alert" className="text-center text-sm">Unable to count checks. Review your settings and try again.</p>;

  const initial = capacity === null;
  const overflow = !initial && capacity.overflow > 0;
  const percent = !initial && capacity.checks > 0 ? 100 * capacity.items / capacity.checks : (overflow ? 100 : 0);

  return (
    <div aria-live="polite" aria-busy={result === 'pending'} className="mx-auto w-full max-w-4xl space-y-2 text-center">
      <div className="flex justify-between tabular-nums">
        {initial ? <span>Counting checks and items…</span> : <>
          <span>{capacity.items} items</span>
          <span>{capacity.checks} checks</span>
        </>}
      </div>
      <ProgressBar
        label="Items as a share of shuffled checks"
        role="meter"
        value={initial ? null : percent}
        overflow={overflow}
        valueText={initial ? 'Counting' : capacity.items + ' items for ' + capacity.checks + ' checks'}
      />
      {!initial && <>
        {!compact && (
          <div className="text-sm">
            Shuffled checks and non-filler items{settings.players > 1 ? ' across all worlds' : ''}.
            {capacity.reserved > 0 && ' ' + capacity.reserved + (capacity.reserved === 1 ? ' check' : ' checks') + ' reserved for filler.'}
            {variableCounts && ' Counts may change when rooms and items are randomized.'}
          </div>
        )}
        {overflow && (
          <p role="alert" className="font-semibold text-red-500">
            {capacity.overflow} more {capacity.overflow === 1 ? 'check needed' : 'checks needed'}. Enable more shuffles or remove items.
          </p>
        )}
      </>}
    </div>
  );
}
