typedef unsigned int U;
typedef unsigned char B;
typedef signed short S;
#ifdef OOT
#define LOAD ((void(*)(B*,U,U))0x80000df0)
#define BZERO ((void(*)(B*,U))0x80002e80)
#define RELOCATE ((void(*)(B*,B*,U))0x800cc8f0)
#define FLUSH ((void(*)(B*,U))0x80003440)
#define INVAL ((void(*)(B*,U))0x800041a0)
#else
#define LOAD ((void(*)(B*,U,U))0x80080c90)
#define BZERO ((void(*)(B*,U))0x80089630)
#define RELOCATE ((void(*)(B*,B*,U))0x80084db0)
#define FLUSH ((void(*)(B*,U))0x8008a5e0)
#define INVAL ((void(*)(B*,U))0x8008f270)
#endif
#define TRIM ((void(*)(B*,U,U))TRIM_ADDR)
__attribute__((noinline,section(".fix"))) static void fix(B* dst,U mark,U cap,U live) {
    U body=(mark>>16&0x3fff)*16;
    B* s=dst+body;
    B* end=s+(mark&65535);
    U addr=(U)dst;
    U* p=(U*)dst;
    while(s<end){
        U op=*s++, delta=op&63;
        if(delta==63){delta=(s[0]<<8)+s[1];s+=2;}
        p+=delta;
        if(op<64)*p+=addr;
        else if(op<128)*p+=addr>>2&0x03ffffff;
        else{
            U back=op<192?1:*s++;
            U a=addr+(*p&65535);
            if(!back){
                U ext=(s[0]<<8)+s[1];s+=2;
                back=ext&0x3fff;
                a+=(ext>>14)<<16;
            }
            U* lui=p-back;
            *lui=(*lui&0xffff0000)+((a+0x8000)>>16);
            *p=(*p&0xffff0000)+(a&65535);
        }
    }
    body = live;
    if(cap-body>=32){
        U* q=(U*)(dst+body);
        q[0]=body;q[1]=q[2]=q[3]=q[4]=0;
        *(U*)(dst+cap-4)=cap-body;
    } else if(cap > body) *(U*)(dst+cap-4)=0;
}
#ifndef OOT
static void restore(B* dst, U mark, U cap, U ram){
    B* base=dst+((mark>>16)&0x3fff)*16;
    U* hdr=(U*)base;
    B* s=base+(mark&65535);
    U count=hdr[4],pos=0;
    U* out=hdr+5;
    for(U i=count;i;){
        U x=*--s, kind=(x>>4)&3;
        U delta=x&15;
        if(delta==15){s-=2;delta=0x10000+(s[0]<<8)+s[1];}
        out[--i]=((x&192)<<24)|((kind==3?2:4+kind)<<24)|delta;
    }
    for(U i=0;i<count;i++){
        U a=out[i];pos=(a&0x10000)?(a&0xffff):pos+(a&15);
        out[i]=(a&0xff000000)|(pos<<2);
    }
    U sz=cap-hdr[3];
    BZERO((B*)(out+count),sz-((U)(out+count)-(U)dst));
    *(U*)(dst+sz-4)=sz-((U)base-(U)dst);
    RELOCATE(dst,base,ram);
    if(cap>sz)BZERO(dst+sz,cap-sz);
}
#endif
U native(U v,U e,U ram,U last,B* dst){
    U sz=e-v,cap=last-ram,trim=0;
    LOAD(dst,v,sz);
    U mark=*(U*)(dst+sz-4);
#ifndef OOT
    if((mark>>30)==1){
        restore(dst,mark,cap,ram);
        sz=cap;
    }else
#endif
    if((int)mark<0){
        U live = ((mark >> 16) & 0x3fff) * 16;
        if ((mark >> 30) == 3)
            live += *(unsigned short*)(dst + sz - 6) * 16;
        fix(dst,mark,cap,live);
        BZERO(dst + ((mark >> 16) & 0x3fff) * 16, live - ((mark >> 16) & 0x3fff) * 16);
        trim = (cap - live >= 32);
    }else{
        trim = cap == sz;
        RELOCATE(dst,dst+sz-mark,ram);
        if(cap>sz)BZERO(dst+sz,cap-sz);
    }
    FLUSH(dst,cap);
    INVAL(dst,cap);
    if(trim)TRIM(dst,cap,cap);
    return cap;
}
#ifndef OOT
void* route(U size, int id){
    B* play=*(B**)PLAY_ADDR;
    if(play && *(S*)(play+0xa4)==0x2d &&
        (id==0x279 || id==0x291 || id==0x24c)) {
        return ((void*(*)(void*,U))ALLOC_R)((void*)0x801f5100,size);
    }
    return ((void*(*)(U))0x80102c60)(size);
}
#endif
