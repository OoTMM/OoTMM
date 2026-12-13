import type { ComponentProps, ReactNode } from 'react';

import { FaXmark } from 'react-icons/fa6';
import { cn } from '@/app/util';

type FileSelectProps = {
  imageSrc: string;
  accept: string;
  file: File | null;
  onInput: (file: File | null) => void;
} & Omit<ComponentProps<'input'>, 'onInput'>;

export function FileUploadTile({ imageSrc, active, caption, children }: {
  imageSrc: string;
  active: boolean;
  caption: string;
  children: ReactNode;
}) {
  return <div className="ux-bg ux-border w-50 h-50 relative focus-within:ring-2">
    {children}
    <img alt="" src={imageSrc} className={cn("absolute w-full h-full object-contain scale-75 inset-0 pointer-events-none", !active && 'grayscale')}/>
    <span className="absolute bottom-1 inset-x-1 text-center pointer-events-none truncate">{caption}</span>
  </div>;
}

export const FileSelect = ({ imageSrc, accept, onInput, file, ...props }: FileSelectProps) => {
  const handleInput = (e: Event) => {
    const input = e.currentTarget as HTMLInputElement;
    if (input.files && input.files[0]) {
      onInput(input.files[0]);
    }
    input.value = '';
  };

  const handleReset = (e: Event) => {
    e.preventDefault();
    onInput(null);
  };

  return (
    <FileUploadTile imageSrc={imageSrc} active={!!file} caption={file?.name ?? 'No file selected'}>
      <input type="file" accept={accept} className="opacity-0 w-full h-full cursor-pointer" onInput={handleInput} {...props}/>
      {file && <span className="absolute z-10 top-1 right-1 cursor-pointer hover:text-gray-500" onClick={handleReset}><FaXmark/></span>}
    </FileUploadTile>
  );
};
