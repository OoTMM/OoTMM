export const formats=['i4','ci4','ia4','ia8','i8','ci8','ia16','rgba16','tlut','rgba32','jpeg'];
const models={neural:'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',count:'ECwfMB8rCzIcHB8wMDErKRwcHBwFAwUpHBwcHBwcCzYQLB8wHysLMhwcAhMwMSsmHBwcHCkNMhwcHBwcHBwyNw85EAEQIBAtHBwMHAsBEC0cHBwcDiALLRwcHBwcHDgtBAscHxwrHAYcHB8THDEcAxwcHBwFDRwOHBwcHBwcCzcLBQUJMisyKRwcCTExAwMDHBwcHCkDDjYcHBwcHBwpNgsFBQkyKzIpHBwJMSsxAwMcHBwcKTYONhwcHBwcHCk2EBUMHTIdMjUcHAwdDB0ZNRwcHBwOHQ41HBwcHBwcDhwLMhwJHCscKRwcCTEcMRwDHBwcHCk2HDYcHBwcHBwONgQLCzQ0HgseHBw0NDQeHh4cHBwcHh4eHhwcHBwcHAYeBAsLNDQeCx4cHB80NB4eHhwcHBweHh4eHBwcHBwcHh4QPBAuCy4QLhwcDDMMLjIuHBwcHBkuBi4cHBwcHBw4LgQQHDQcHhwGHBw0FhweHB4cHBwcHh4cHhwcHBwcHAYeBAQwHwkFMgYcHDAwEwkpKxwcHBwrAykpHBwcHBwcKTYEBDAfCQUyBhwcMBYTMQMDHBwcHA0NNjYcHBwcHBw4OD8vOAEtNi0vHBwmATYBLTgcHBwcICAFOBwcHBwcHC0tBAQwHwkfMgscHBYTExMDAxwcHBwpDTYBHBwcHBwcKS0PJRcfBQUFBhwcHxYrKwM2HBwcHCsSKzYcHBwcHBwFKw8lFx8FBQULHBwwEwMxJiMcHBwcKw02NhwcHBwcHCkJGygFLS8tLyQcHDEmOAEJLRwcHBw2IDEtHBwcHBwcNi0PJRcfBQUFCxwcMBMDGCYjHBwcHDYNHBocHBwcHBw2LQ87JTsqLBc6HBwEOzssETocHBwcOywROhwcHBwcHBcwDzslOzssFzocHAQ7OywROhwcHBwqLBE6HBwcHBwcBTEPBg8FEDgENhwcBAYlOCocHBwcHCw4OxwcHBwcHBwFHCUEHDscLBwfHBw7OxwsHDocHBwcLCwcOhwcHBwcHB8xOxcsFywXFwUcHCwXLBcXCRwcHBwXFwUJHBwcHBwcKwM7FywXLBcXBRwcOxcsFxcJHBwcHCwXBQkcHBwcHBwFAw8FBAU7CSwDHBw7BSwJFzEcHBwcLAkXMRwcHBwcHAUmOzscLBwXHAUcHCwsHBccBRwcHBwXFxwJHBwcHBwcKwMPDyUPBCUFBhwcOyUPDxcXHBwcHDs7HxccHBwcHBwFCQ8PBA87DwUFHBw7JSUPHywcHBwcPwA6HxwcHBwcHCsrBgs4Dg4gDg4cHCk4NRwcHBwcHBwgIBwcHBwcHBwcNjYPDyUPBCUfBhwcOyUPDxcXHBwcHCwAHx8cHBwcHBwrKw8PBA87OzsLHBwPDzslHzocHBwcOzsfHxwcHBwcHAUFDw8EDzsEOwscHA8POyU6OhwcHBw7LDo6HBwcHBwcKysPDwY2BgUECxwcMhw4Nik2HBwcHCkDAzYcHBwcHBwpKQ8PBA87BDsLHBwPDzslOjocHBwcADs6OhwcHBwcHCsrDzslOzs7LBccHAQ7ACwfHxwcHBwsLB8fHBwcHBwcCQkPOyU7OzssFxwcBDsALB8fHBwcHCwsOjocHBwcHBwJMQ8GOwU7KxAyHBwLBQUDBgMcHBwcBgMGJhwcHBwcHAY2DzslOzs7LBccHAQ7ACwfHxwcHBwsLDo6HBwcHBwcKzEPBRwBMhwPHBwcDwYcHAYcHBwcHAsFBhwcHBwcHBwpHA8FHAEGGg8cHBwPBi0cBhwcHBwcDwUGHBwcHBwcHAscDzI8Bws2BhwcHAsGPBwbHBwcHBwpKzIcHBwcHBwcBhwPGhwBHBocHBwcGAYcHBwcHBwcHCkrHBwcHBwcHBwcHCUEJSUEJT8AHBwlJSUAAD8cHBwcBAA/PxwcHBwcHD8/JSUlJQQEPz8cHCUlJQQAPxwcHBwAAD8/HBwcHBwcPT09PT0kJCQ9JBwcPSQkJCQkHBwcHCQkJCQcHBwcHBwkJCUAJSUEBD8AHBwlACUEPwAcHBwcAD8/PxwcHBwcHD0kDw8PDw8lDwQcHA8PDyUlABwcHBwPBAA/HBwcHBwcJQAPDw8PDyUPBBwcDw8PJQQAHBwcHCUAAD8cHBwcHBwAPwAAAAA/PwQAHBw/AD8/Pz8cHBwcPT09PRwcHBwcHAA/Dw8PDw8lDwQcHA8PDyUEABwcHBwlAAA/HBwcHBwcAD8PJQAAHBwcHBwcAD8cHBwcHBwcHBwcHBwcHBwcHBwcHA8lAAAcHBwcHBw9JBwcHBwcHBwcHBwcHBwcHBwcHBwcKAo9JBwcHBwcHCgKHBwcHBwcHBwcHBwcHBwcHBwcHBwPJQAAHBwcHBwcPSQcHBwcHBwcHBwcHBwcHBwcHBwcHBA7ETAFAxAyHBwCMBMxODYcHBwcCQMrNhwcHBwcHAU2EDsRMBcDBDIcHDATMRIrHBwcHBwFJikcHBwcHBwcFzYQChASEC0QChwcDBIqGSo4HBwcHAwjEC0cHBwcHBwLLRAQHB8cKxwyHBwwExwSHBwcHBwcKyMcHBwcHBwcHAY2HCMYNiYmHBwcHCMjIyMmIxwcHBwmJiYjHBwcHBwcHBwcHCY2JiYcHBwcIyMjJiMjHBwcHCYmIyMcHBwcHBwcHBkBGRoZGhkBHBwIHAwaGQEcHBwcGRwZHBwcHBwcHBkcHBkcIxwmHBwcHCYmHCYcIxwcHBwmJhwjHBwcHBwcHBwQCxEfBjILBhwcNAkrKysrHBwcHDIpDg4cHBwcHBwLMhALEQUGMgsGHBw0EysDBQMcHBwcMg4yDhwcHBwcHAsyDycMJwsIEAgcHAwnDAgMCBwcHBwyCAYIHBwcHBwcCwgQEBwfHDIcBhwcNBMcMRwDHBwcHDIOHA4cHBwcHBwLMiMjGRkZGSMcHBwZGRkZIyMcHBwcGSMjIxwcHBwcHAEBIyMZGRkZIxwcHBkZGRkjIxwcHBwZIyMjHBwcHBwcHAEZGRkZCBkZGRwcGRkIGRkZHBwcHBkZGRkcHBwcHBwZGSMZHBkcGRwcHBwZGRwZHCMcHBwcIxkcIxwcHBwcHAEcBBAWFhgYBgscHDAwGBgiIhwcHBwGMQ0SHBwcHBwcMiklBDAWMRgLCxwcExMiIjcBHBwcHCI2HAEcHBwcHBwyKT0kKT4vASQkHBwrJikBOAMcHBwcAzYJJhwcHBwcHCgtBBAWMBgYBgscHDAwGBgiIhwcHBwGEg0SHBwcHBwcBSsmJjgBASMcJhwcARUcIxwcHBwcHCYjHBwcHBwcHBwcHCYmOA0BFSYmHBwBIxwjHBwcHBwcKSYcJhwcHBwcHBwcFR0BGRoBAQEcHBwjAQEBARwcHBwBAQEBHBwcHBwcHAEmATgBARkcPBwcARUcIxwcHBwcHCYjHBwcHBwcHBwBAQ87EREJKyUqHBwREQkfNg0cHBwcCTE2AxwcHBwcHAUJDzsfEQkrBCocHDo+MT42JhwcHBwrJjY1HBwcHBwcBQk/JDotES0/KBwcMCYDHAktHBwcHCsmCS0cHBwcHBw9KA87EREFPgQqHBwwETEwNiYcHBwcDSs2JhwcHBwcHDIJIDUBAQ03FSAcHBwjASMmARwcHBw2IyMcHBwcHBwcHBwgNQEcDTcVNhwcASMmIyMBHBwcHCYmHAEcHBwcHBwcHDwBAQEgARwgHBwBAQEBAQEcHBwcAQEcARwcHBwcHBwBIDUgAQESFSAcHCAjNiMmARwcHBwDDSMcHBwcHBwcHBwPLBEwFzE7BRwcOhMxMQMmHBwcHCsmAyYcHBwcHBwpJg8sETAXMTsFHBwwEzESAyYcHBwcKyY2HBwcHBwcHDImACwsAzspBBccHDQDCyMsKRwcHBwLNjspHBwcHBwcLDgPLBEwFys7BRwcOhMxEgMmHBwcHAMmNhwcHBwcHBwyJhkmGCYjJiYmHBwmIxwjARwcHBwcJiMBHBwcHBwcHAEcGSYDJiMjJiYcHBojJiMBHBwcHBwmIwEjHBwcHBwcARwiFQEaARoNIxwcGhocHAEaHBwcHCMjARocHBwcHBwjGhkmGCYjDSYmHBwmIyYjASYcHBwcJiYBIxwcHBwcHAEcDwwcMgsODykcHD0THC4EIxwcHBwxMQQjHBwcHBwcOyMPDBwyCw4PGhwcPRMcFSUVHBwcHDExPxUcHBwcHBwlFQ8nHCILNQ8OHBwnGRwHNCMcHBwcMhkPIxwcHBwcHBA2DyAcMhwyHDIcHD4THDMcIxwcHBwiGRwcHBwcHBwcNhwVDRwVHRwYHBwcARkcATwcHBwcHDUHHBwcHBwcHBwBHBwNHBUtHAEcHBwcGS0BARwcHBwcORocHBwcHBwcHBwcDSMuPBwcIxwcHDUZHhwiHBwcHBwcFQ0cHBwcHBwcHBwNGhwVHBwcHBwcIxkcARwcHBwcHBwVHBwcHBwcHBwcHCwsMDAxCSsFHBwwExMxEgMcHBwcMRISJhwcHBwcHCsDLCwwMDExKwUcHBMTMTESEhwcHBwSEiYcHBwcHBwcAwMFOBkHGQcFNhwcGQcZBzYHHBwcHBkHNgccHBwcHBwtASwsMB8xCSsFHBwTEzExEhIcHBwcEgcmHBwcHBwcHAMBHCMmDSYSJiYcHCYDAwMmJhwcHBwDAyYmHBwcHBwcJgEcHCYmJiYmJhwcJiYDAyYmHBwcHCsrJiYcHBwcHBwcHDcaGhoaGjYaHBwaGhoaGhocHBwcGhoaGhwcHBwcHBwcHBomDSYYJiYcHCYjAwMmJhwcHBwDKyYSHBwcHBwcHBwqERECHxMRMBwcAhYwExMxHBwcHDAxKyYcHBwcHBwfMSoREQIfExEwHBwCFjATMDEcHBwcCRIrHBwcHBwcHB8xFys+GCkBLzocHD4YPgE+JhwcHBw2HCkBHBwcHBwcLz4qERECHxMRHxwcAhYwExMxHBwcHCsSKxwcHBwcHBwfMSYmAyYmJiMmHBwmJiYmJiYcHBwcAwMmJhwcHBwcHCYmJiYmJgMmHCYcHCYmEgMmJhwcHBwrKwMmHBwcHBwcASYBJgEmASYcARwcASYBJgEBHBwcHBwmAQEcHBwcHBwBASYmAyYDJiMmHBwmAyYmJiYcHBwcKysDJhwcHBwcHAEmHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHBwcHADi8vP09fb3+Pn6+/z9/v8ADyIwQ1FkcoSSpLLE0eLvAH+x5e319vf4+fr7/P3+/wA+XneLnKq2wcvU3OTr8vkA7vHz9PX29/j5+vv8/f7/AIiktcHK0djd4ufr7/L2+gCyuL3Eys7U2d7k6O7z9voADRUgKDdAVF52gZyoxtLzAAgJNzheX4OEoqPExeLj/wBxm7TE0Njf5Ont8fT3+v0AD/Lz9PX29/j5+vv8/f7/AMzR19vg4+fq7fDz9vn7/QB6e9PU6uvw8fX2+Pn7/P4AKjlJWGZ5i6G2wMnQ1+PwAE5WYGdvfYyZqbbD0N3o8wDx8vP09fb3+Pn6+/z9/v8A8PHz9PX29/j5+vv8/f7/AKbK7vL19vf4+fr7/P3+/wAoQl1ziZ2ywNDa5ez0+P0ASHqtxt/n7/P3+fv8/f7/APHy8/T19vf4+fr7/P3+/wAMFjlDX2l+ipijtL7Q3OoAUpDO3vDz9/j5+vv8/f7/AL7T3ubr7/L19/n6/P3+/wAXJktjgpitv8za4uzx+PsAHiRARmFngoihp7/F3eP6ABYgNUBUX3J+kZ+xv9Df8ACvysvMzc7P0NHn6Pz9/v8AEiIzQ1Njc4OTo7PD0uHwABIWMDZPVm93jZert8zb7wBXWlx5lJaYr8TFxtns7e4Akbfa5O3x9Pb4+vv8/f7/ABhBSlFaY213jKGsuMXS4gDx8vP09fb3+Pn6+/z9/v8ACxQbJzN6mbbX3e3x9vv+ABspP01ib4OPoq3Ay9zm9wBe8vP09fb3+Pn6+/z9/v8A8PLz9PX29/j5+vv8/f7/ACRCWnCCk6GuusXQ2uTt9gACA2hplpe3uNLT4+Tz9P8AMfLz9PX29/j5+vv8/f7/AGJwfomToKu2wcvU3eXu9gDe6fP09fb3+Pn6+/z9/v8AW3aQobK/ytTc4+nv9Pj8ANfl7/L19vf4+fr7/P3+/wAkfY2XnaWvtsXV3ePp8PYAAzVzeXuNnZ+hscrN0Or9AJnO0tnc4ePn6e7w9Pb6/QBrncvc6/D19/n6+/z9/v8AP2uRqb7L1t7l6/D09/r9AIaPmKGqs7vDy9Tc5Ovy+QAiNnuBhZihpKe4ys7R5vsAkKS60+vs7vH19vf5/P3+ABIYLjdLVWl1iJantsna7gAzQ1Jfa3qIlqSyv83Z5vMAJDRBVWhzfY2ct9Hb5vD3AEZteYWOmaKquMnV3ebu+AAIT15la3J3fZ+m1dvh5/gAe73W5u3y9ff5+vv8/f7/AOnv8vT19vf4+fr7/P3+/wAHLGSFjpadoaSuxs7W4vcApPLz9PX29/j5+vv8/f7/ADlygaOqwMTV2OTm8PL5+wDP8vP09fb3+Pn6+/z9/v8='};
export type TextureStream = {
  mode: number;
  bytes: Uint8Array;
  width: number;
  format: string;
  length: number;
};

const LOWER=1<<23;
const bucket = (x: number) => Number(x > 0) + Number(x > 2) + Number(x > 8);
export function codec(type: keyof typeof models = 'neural'){
  if(!Object.hasOwn(models,type))throw Error('Unknown model');
  const table=Uint8Array.from(atob(models[type]),c=>c.charCodeAt(0));
  function run(a: Uint8Array, width: number, f: number, mode: number, buffer: Uint16Array | null, stream: Uint8Array | null): Uint8Array{
    const encoding=stream===null;
    let at=0,pos=4,state=0;
    if(!encoding){
      if(stream!.length<4)throw Error('Missing initial state');
      state=new DataView(stream.buffer,stream.byteOffset,4).getUint32(0);
      if(state<LOWER||state>=2147483648)throw Error('Invalid initial state');
    }
    function symbol(ctx: number, val: number) {
      if(encoding){buffer![at++]=ctx*16+val;return val;}
      const row=4096+16*table[ctx],v=state&255;
      let i=v>=table[row+8]?8:0;
      if(v>=table[row+i+4])i+=4;
      if(v>=table[row+i+2])i+=2;
      if(v>=table[row+i+1])i++;
      const lo=table[row+i],hi=i===15?256:table[row+i+1];
      state=(state>>>8)*(hi-lo)+v-lo;
      if(state<LOWER){if(pos===stream!.length)throw Error('Short stream');state=state*256+stream![pos++];}
      return i;
    }
    let prior=0;
    function ch(kind: number, l: number, u: number, d: number, v: number) {
      const mask=kind<5?15:kind<11?255:kind===13?1:31;
      const lo=Math.min(l,u),hi=Math.max(l,u);
      const pred=mode===0?(d<=lo?hi:d>=hi?lo:l+u-d):mode===1?l:mode===2?0:u;
      const ctx=mode*32+bucket(Math.abs(l-u))*8+bucket(Math.abs(l-d)+Math.abs(u-d))*2+Number(prior!==0);
      const e=(v-pred)&mask,z=e>mask/2?(mask+1-e)*2-1:e*2;
      if(mask>15){
        const h=symbol(kind*128+ctx,z>>4);
        prior=h*16+symbol((14+(kind-5)*2+Number(h!==0))*128+ctx,z&15);
      }else prior=symbol(kind*128+ctx,z);
      return (pred+((prior&1)?-((prior+1)>>1):prior>>1))&mask;
    }
    const size=f<3?.5:f<6||f===10?1:f===9?4:2;
    const n=a.length/size;
    if(!Number.isInteger(n)||!n||a.length>200000||!Number.isInteger(width)||width<1||width>65535||!Number.isInteger(f)||f<0||f>10||!Number.isInteger(mode)||mode<0||mode>3)throw Error('Invalid layout');
    if(f===10)width=256;
    function get(i: number){
      if(size===.5)return (a[i>>1]>>((1-(i&1))*4))&15;
      if(size===1)return a[i];
      if(size===2)return a[2*i]*256+a[2*i+1];
      return a[4*i]<<24|a[4*i+1]<<16|a[4*i+2]<<8|a[4*i+3];
    }
    function put(i: number, v: number){
      if(size===.5){if(i&1)a[i>>1]|=v;else a[i>>1]=v<<4;}
      else if(size===1)a[i]=v;
      else if(size===2){a[i*2]=v>>8;a[i*2+1]=v;}
      else {a[i*4]=v>>>24;a[i*4+1]=v>>>16;a[i*4+2]=v>>>8;a[i*4+3]=v;}
    }
    for(let i=0;i<n;){
      let l=0,d=0;
      for(let j=0;j<width&&i<n;j++,i++){
        const u=i>=width?get(i-width):0,raw=encoding?get(i):0;
        let c;
        if(f<3||f===4||f===5||f===10)c=ch(f===4?5:f===5?6:f,l,u,d,raw);
        else if(f===3||f===6){
          const k=f===3?3:7,bits=f===3?4:8,mask=(1<<bits)-1;
          c=ch(k,l>>bits,u>>bits,d>>bits,raw>>bits)<<bits;
          c|=ch(k+1,l&mask,u&mask,d&mask,raw&mask);
        }else{
          const wide=f===9,gs=wide?16:6,rs=wide?24:11,bs=wide?8:1;
          const mask=wide?255:31,am=wide?255:1;
          const g=ch(wide?9:11,l>>>gs&mask,u>>>gs&mask,d>>>gs&mask,raw>>>gs&mask);
          const k=wide?9:12;
          const r=(ch(k,((l>>>rs)-(l>>>gs))&mask,((u>>>rs)-(u>>>gs))&mask,((d>>>rs)-(d>>>gs))&mask,((raw>>>rs)-(raw>>>gs))&mask)+g)&mask;
          const b=(ch(k,((l>>>bs)-(l>>>gs))&mask,((u>>>bs)-(u>>>gs))&mask,((d>>>bs)-(d>>>gs))&mask,((raw>>>bs)-(raw>>>gs))&mask)+g)&mask;
          c=r<<rs|g<<gs|b<<bs|ch(wide?8:13,l&am,u&am,d&am,raw&am);
        }
        if(!encoding)put(i,c);
        d=u;l=c;
      }
    }
    if(!encoding){
      if(state!==LOWER||pos!==stream!.length)throw Error('Invalid terminal state');
      return a;
    }
    const out=new Uint8Array(at+4);let p=out.length;
    state=LOWER;
    for(let i=at-1;i>=0;i--){
      const t=buffer![i],v=t&15,row=4096+16*table[t>>4];
      const lo=table[row+v],freq=(v===15?256:table[row+v+1])-lo;
      if(state>=freq*LOWER){out[--p]=state;state>>>=8;}
      state=Math.floor(state/freq)*256+lo+(state%freq);
    }
    for(let i=0;i<4;i++){out[--p]=state;state>>>=8;}
    return out.slice(p);
  }
  return {
    model:table.slice(),
    encode(raw: Uint8Array, width: number, format: string): TextureStream{
      if(!(raw instanceof Uint8Array)||raw.length>200000)throw Error('Invalid input');
      const f=formats.indexOf(format),tokens=new Uint16Array(raw.length*4);
      let best: TextureStream | undefined;
      for(let mode=0;mode<4;mode++){
        const bytes=run(raw,width,f,mode,tokens,null);
        if(!best||bytes.length<best.bytes.length)best={bytes,width,format,mode,length:raw.length};
      }
      return best!;
    },
    decode({bytes,width,format,mode,length}: TextureStream){
      if(!(bytes instanceof Uint8Array)||!Number.isInteger(length)||length<1||length>200000)throw Error('Invalid output');
      return run(new Uint8Array(length),width,formats.indexOf(format),mode,null,bytes);
    }
  };
}
