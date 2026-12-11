import type { ComponentChildren } from 'preact';

import { Card } from '../ui';

type GroupProps = {
  title: string;
  wide?: boolean;
  children: ComponentChildren;
};

export function SettingsGroup({ title, wide, children }: GroupProps) {
  return (
    <section aria-label={title} className={wide ? 'xl:col-span-2' : undefined}>
      <Card className="h-full gap-4 p-5">
        <h2 className="text-lg font-bold">{title}</h2>
        {children}
      </Card>
    </section>
  );
}

export function SettingsSubgroup({ name, children }: { name: string; children: ComponentChildren }) {
  return (
    <fieldset className="min-w-0">
      <legend className="mb-3 text-sm font-semibold text-gray-600 dark:text-gray-300">{name}</legend>
      <div className="grid grid-cols-2 items-center gap-x-4 gap-y-3">
        {children}
      </div>
    </fieldset>
  );
}
