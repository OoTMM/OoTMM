typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef struct {u16 count,pad; int samples, keys; u16 marker,stride;} Clip;
typedef struct {u16 low,bits;} Key;
__attribute__((section(".sample"))) void sample(Clip* hdr,int frame,int limbs,u16* dest){
    Key *p=(Key*)((u8*)hdr+(hdr->keys&0xffffff)-(hdr->pad*4));
    u8 *line=(u8*)hdr+(hdr->samples&0xffffff)-(hdr->pad*4)+frame*hdr->stride;
    for(int i=0;i<limbs*3;i++,p++){
        u32 bits=p->bits, n=bits&31, v=p->low;
        if(n){
            u8* d=line+(bits>>8);
            u32 t=(d[0]<<16)|(d[1]<<8)|d[2];
            v+=(t>>(24-((bits>>5)&7)-n))&((1u<<n)-1);
        }
        *dest++=v;
    }
}