import { cn } from '@/app/util';
import { Card } from './ui';

type ProgressBarProps = {
  value: number | null;
  label: string;
  role?: 'progressbar' | 'meter';
  valueText?: string;
  overflow?: boolean;
};

export function ProgressBar({ value, label, role = 'progressbar', valueText, overflow = false }: ProgressBarProps) {
  const fill = value === null ? undefined : Math.min(100, Math.max(0, value));
  return (
    <div role={role} aria-label={label} aria-valuetext={valueText} aria-valuemin={0} aria-valuemax={100} aria-valuenow={fill} className="w-full relative h-6 bg-neutral-300 border-neutral-400 dark:bg-neutral-700 border rounded dark:border-neutral-600">
      {value === null ? (
        role === 'progressbar' && <div className="h-full w-full rounded bg-green-500 dark:bg-green-700 animate-pulse"/>
      ) : (
        <>
          <div className={cn(
            'rounded absolute -top-0.5 -left-0.5 h-6.5 border',
            role === 'meter' && 'motion-safe:transition-[width,background-color,border-color] motion-safe:duration-300 motion-safe:ease-out',
            overflow
              ? 'bg-red-500 border-red-400 dark:bg-red-700 dark:border-red-600'
              : role === 'meter'
                ? 'bg-blue-500 border-blue-400 dark:bg-blue-700 dark:border-blue-600'
                : 'bg-green-500 border-green-400 dark:bg-green-700 dark:border-green-600'
          )} style={{width: `${fill}%`}}/>
          {role === 'progressbar' && (
            <div className="absolute w-full text-center inset-0 z-10">{value.toFixed(1)}%</div>
          )}
        </>
      )}
    </div>
  );
}

type ProgressProps = {
  message: string;
  progress: number | null;
};
export const Progress = ({ message, progress }: ProgressProps) => {
  return (
    <Card className="w-200 h-75 justify-between p-8 flex flex-col gap-8 items-center">
      <h1 className="text-xl font-bold">Your seed is being generated</h1>
      <p role="status">{message || 'Preparing generator…'}</p>
      <ProgressBar label="Seed generation" value={progress}/>
    </Card>
  );
};
