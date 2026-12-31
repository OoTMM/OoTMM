import type { ComponentChildren, ComponentType } from 'preact';
import type { IconType } from 'react-icons';

import { useRouter } from '@/app/hooks/useRouter';
import { cn } from '@/app/util';

export type TabViewRoute = {
  name: string;
  component: ComponentType;
  disabled?: boolean;
  icon?: IconType;
};

export function TabView({ routes, header }: { routes: TabViewRoute[]; header?: ComponentChildren }) {
  const router = useRouter(routes);

  return (
    <div className={cn('p-4 gap-4', header
      ? 'grid min-h-full grid-cols-1 grid-rows-[auto_auto_1fr]'
      : 'flex flex-col h-full'
    )}>
      <nav className="mx-auto ux-bg ux-border inline-flex justify-center max-w-full">
        {router.routes.map((route, i) =>
          <button
            data-text={route.name}
            disabled={route.disabled}
            className={cn(
              "p-2 w-50 flex items-center justify-center gap-2",
              "cursor-pointer disabled:opacity-50 disabled:cursor-not-allowed",
              i === router.currentIndex
                ? "font-semibold text-white bg-neutral-400 dark:bg-gray-800"
                : "hover:bg-neutral-300 hover:dark:bg-gray-900",
              i !== 0 && "border-l border-gray-400 dark:border-gray-600"
            )}
            key={i}
            onClick={() => router.navigate(i)}
          >
            {route.icon && <route.icon size={20}/>}
            <span className="reserve-semibold" data-text={route.name}>
              <span>{route.name}</span>
            </span>
          </button>
        )}
      </nav>
      {header && (
        <div className="sticky top-0 z-20 -mx-4 bg-gray-300 px-4 py-2 dark:bg-gray-900">
          {header}
        </div>
      )}
      <div className="h-full w-full">
        {<router.currentRoute.component/>}
      </div>
    </div>
  )
};
