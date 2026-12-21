typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
#define GET(t,p,n) (*(t*)((u8*)(p)+(n)))
#define NIL 0xffff
typedef struct {u16 poly,next;} Link;
typedef struct {u16 cap,count; Link *src; u8 *flags;} Nodes;
typedef struct {u32 size; void *base; u8 *head,*tail;} TwoHead;
#define SLOTS 16384
#ifdef MM
#define INITIALIZE ((void(*)(u8*,u8*,u16*))0x800c3334)
#else
#define INITIALIZE ((void(*)(u8*,u8*,u16*))0x8002e70c)
#endif
extern void invalidate(void);
#ifdef MM
__attribute__((section(".entry")))
#endif
void compact(u8* ctx,u8* play,u16* heads){
#ifndef LEAN
    invalidate();
#endif
    INITIALIZE(ctx,play,heads);
    TwoHead *arena=(TwoHead*)(play+0x74);
    Nodes *n=(Nodes*)(ctx+0x44);
    u32 dx=GET(u32,ctx,0x1c),dy=GET(u32,ctx,0x20),dz=GET(u32,ctx,0x24);
    if(!dx||!dy||!dz||dx>128||dy>128||dz>128)return;
    u32 lists=dx*dy*dz*3, count=n->count;
    u32 np=GET(u16,GET(u8*,ctx,0),0x14);
    u8 *low=arena->tail;
    if(!count || count>n->cap || !np || lists>32768 || low!=n->flags ||
        ((u32)n->src&3) || ((u32)n->src&~15u)-((np+15)&~15u)!=(u32)low ||
        (u32)n->src+n->cap*4>(u32)heads || (u32)low < (u32)arena->head+0x4000)return;
    Link* dst=(Link*)(((u32)arena->head+15)&~15u);
    u16* reverse=(u16*)(dst+count);
    u16* roots=reverse+count;
    u16* table=roots+lists;
    if((u32)(table+SLOTS)+0x4000>(u32)low)return;
    for(u32 i=0;i<SLOTS;i++)table[i]=NIL;
    u32 used=0,total=0;
    for(u32 l=0;l<lists;l++){
        u32 len=0;
        for(u32 j=heads[l];j!=NIL;j=n->src[j].next){
            if(j>=count || ++total>count)return;
            reverse[len++]=n->src[j].poly;
        }
        u16 next=NIL;
        while(len){
            u16 p=reverse[--len];
            u32 slot=((p*33u)^next)&(SLOTS-1);
            u16 k=table[slot];
#ifndef DIRECT
            for(int tries=0;tries<7 && k!=NIL && (dst[k].poly!=p || dst[k].next!=next);tries++){
                slot=(slot+1)&(SLOTS-1);
                k=table[slot];
            }
#endif
            if(k==NIL || dst[k].poly!=p || dst[k].next!=next){
                k=used++;
                dst[k].poly=p; dst[k].next=next;
                table[slot]=k;
            }
            if(p>=np || (next!=NIL && next>=k))return;
            next=k;
        }
        roots[l]=next;
    }
    if(total!=count)return;
    u32 shift=((n->cap-used)*4)&~15u;
    if(!shift)return;
    for(u32 j=np;j;j--)low[shift+j-1]=low[j-1];
    Link* out=(Link*)((u8*)n->src+shift);
    for(u32 j=0;j<used;j++)out[j]=dst[j];
    for(u32 j=0;j<lists;j++)heads[j]=roots[j];
    n->count=n->cap=used;
    n->src=out;
    n->flags=arena->tail=low+shift;
}
