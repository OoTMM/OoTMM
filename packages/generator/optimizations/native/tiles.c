typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef struct {float x,y,z;} P;
typedef struct {s16 x,y,z;} V;
typedef struct {u16 type,a,b,c;s16 nx,ny,nz,d;} Poly;
typedef struct {u16 id,next;} Node;
typedef struct {u8 pad[16]; V* v; u16 polyCount,pad2; Poly* p; u32* types;} Header;
typedef struct {Header*g;u8 pad[64];u16 capacity,count;Node* nodes;} Ctx;
typedef struct {u16 floor,wall,ceil;} List;
typedef struct {s16 top;u16 id;} Test;
typedef struct {u32 coords; u16 head; u8 count,near; Test hits[5];} Tile;
_Static_assert(sizeof(Tile)==28,"entry");
static Tile* slots;
static Ctx* active;
static u32 seq;
#define OLD ((float(*)(List*,Ctx*,u16,Poly**,P*,int,float,float,u8*))0x800c10fc)
#define WALL ((int(*)(List*,Ctx*,u16,float*,float*,P*,float,Poly**,u8*))0x800c12a4)
#define COMPACT ((void(*)(Ctx*,u8*,List*))MM_COMPACT)
#define EXACT ((int(*)(Poly*,V*,float,float,float*,float))0x800c0474)
#define FILL __attribute__((section(".fill"),noinline,optimize("no-tree-dominator-opts")))
#define SIZE 64
#define NUM 128
__attribute__((section(".initgrid"))) void setup(Ctx*c,u8*play,List*heads){
    active=0;
    COMPACT(c,play,heads);
    if(*(s16*)(play+0xa4)!=0x2d || *(u16*)((u8*)c->g+0x14)!=1685)return;
    if(*(u32*)((u8*)c+0x1c)!=36 || *(u32*)((u8*)c+0x20)!=1 || *(u32*)((u8*)c+0x24)!=36)return;
    u8**ta=(u8**)(play+0x74);
    if(ta[3]<ta[2]+0x20000+NUM*sizeof(Tile))return;
    slots=(Tile*)(ta[3]-=NUM*sizeof(Tile));
    for(int i=0;i<NUM;i++)slots[i].head=0;
    active=c;
}
static inline int min(int a,int b){return a<b?a:b;}
static inline int max(int a,int b){return a>b?a:b;}
static __attribute__((noinline,section(".outside"))) int outside(int a,int b,int c,int x,int margin){
 return (a<x-margin&&b<x-margin&&c<x-margin)||(a>x+SIZE+margin&&b>x+SIZE+margin&&c>x+SIZE+margin);
}
static __attribute__((noinline,section(".edges"))) int edge(V*a,V*b,int x,int z){
    int dx=b->x-a->x,dz=b->z-a->z;
    int d=(x+32-a->x)*dz-(z+32-a->z)*dx;
    int r=36*(__builtin_abs(dx)+__builtin_abs(dz))+512;
    return d>r?1:d< -r?-1:0;
}
FILL static void populate(Ctx*c, Tile*t,List*key,int x,int z){
    u32 mode=((u32)key>>24)&7;
    List*list=(List*)((u32)key&~0x07000000);
    int ignore=mode&1?0x2000:0x4000;
    Header*g=c->g;int count=0;
    t->near=0;
    x*=SIZE;z*=SIZE;
    for(int w=0;w<2;w++){
        int top=-32768;
        u32 left=c->count;
        if(left>c->capacity)goto fallback;
        for(u32 k=w?list->wall:list->floor;k!=65535;k=c->nodes[k].next){
            if(k>=c->count||!left--)goto fallback;
            int ix=c->nodes[k].id;
            if(ix>=g->polyCount)goto fallback;
            Poly*p=g->p+ix;
            V*a=g->v+(p->a&8191),*b=g->v+(p->b&8191),*v=g->v+p->c;
            if(w&&!outside(a->x,b->x,v->x,x,44)&&!outside(a->z,b->z,v->z,z,44)) {
                if(t->near<10-2*count) {
                    u16* end=(u16*)(t+1);
                    end[-1-t->near++]=ix;
                } else t->near=255;
            }
            if((p->a&ignore)||(!(mode&2)&&(p->b&0x8000))||(!(mode&1)&&w&&p->ny<0)||
               ((mode&4)&&(g->types[2*p->type]&0x40000000)))continue;
            top=max(top,min(a->y,min(b->y,v->y)));
            if(outside(a->x,b->x,v->x,x,3)||outside(a->z,b->z,v->z,z,3))continue;
            if(__builtin_abs(p->ny)<263)continue;
            int i=edge(a,b,x,z),j=edge(b,v,x,z),m=edge(v,a,x,z);
            if((i|j|m)!=0){
                if((i>0||j>0||m>0)&&(i<0||j<0||m<0))continue;
                if(i&&j&&m)ix|=0x8000;
                else if ((i&&j)||(j&&m)||(i&&m))
                    ix|=((!i?1:!j?2:3)<<11)|((i|j|m)<0?0x2000:0);
            }
            if(count==5)goto fallback;
            t->hits[count++]=(Test){top,ix};
            if(t->near>10-2*count)t->near=255;
        }
    }
    t->count=count;
    return;
fallback:
    t->near=255;
    t->count=6;
}
static __attribute__((section(".guard"),noinline)) Tile* lookup(Ctx*c,List*l,P*p){
    int x=(int)p->x>>6,z=(int)p->z>>6;
    u32 seed=(u32)x*83+(u32)z*17+((u32)l>>1)+((u32)l>>24);
    u16 tag=0x1000|(((u32)l>>1)&4095)|(((u32)l>>24)<<13);
    u32 coords=((u32)x<<16)|(u16)z;
    int start=seed&(NUM-1);
    Tile*t=slots+start;
    for(int k=0;k<4;k++){
        t=slots+((start+k)&(NUM-1));
        if(t->head==tag&&t->coords==coords)return t;
        if(!t->head)goto fill;
    }
    t=slots+((start+(seq++&3))&(NUM-1));
fill:
    t->head=tag;t->coords=coords;
    populate(c,t,l,x,z);
    return t;
}
static __attribute__((noinline,section(".point"))) int classify(Poly*p,V*v,P*pos,int tag){
    V* a=v+(p->a&8191);
    V* b=v+(p->b&8191);
    V* c=v+p->c;
    int x=(int)pos->x,z=(int)pos->z;
    int side=0, n=3;
    if(tag){
        side=tag&4?-1:1;
        n=1;
        if((tag&3)==2){a=b;b=c;}
        else if((tag&3)==3){b=a;a=c;}
    }
    for(int i=0;i<n;++i){
        int dx=b->x-a->x,dz=b->z-a->z;
        int cross=(x-a->x)*dz-(z-a->z)*dx;
        int margin=3*(__builtin_abs(dx)+__builtin_abs(dz))+512;
        if(__builtin_abs(cross)<=margin)return 0;
        int sign=cross<0?-1:1;
        if(side && side!=sign)return -1;
        side=sign;
        V* t=a;
        a=b;
        b=c;
        c=t;
    }
    return 1;
}
__attribute__((section(".floor"))) float floorCheck(List*l,Ctx*c,u16 mask,Poly**out,P*pos,int flags,float radius,float best,u8*actor){
    if(c==active && radius==1 && ((mask==2 && (flags&~32)==28)||(mask==1&&flags==6))){
        unsigned mode=(mask==1)|((actor?actor[2]==2:mask==1)<<1)|((flags&32)>>3);
        Tile*t=lookup(c,(List*)((u32)l|(mode<<24)),pos);
        if(t->count<=5){
            for(int i=0;i<t->count;i++){
                Test test=t->hits[i];float hit;
                if(pos->y<test.top)continue;
                u16 id=test.id&0x7ff;
                if(id>=c->g->polyCount)goto full;
                Poly*p=c->g->p+id;
                int inside=test.id&0x8000;
                if(!inside)inside=classify(p,c->g->v,pos,test.id>>11);
                if(inside<0)continue;
                if(inside){
                    float k=1.0f/32767.f;
                    hit=((-((float)p->nx*k)*pos->x-(p->nz*k)*pos->z)-p->d)/(p->ny*k);
                }else if(!EXACT(p,c->g->v,pos->x,pos->z,&hit,1))continue;
                if(hit<pos->y&&hit>best){
                    *out=p;best=hit;
                }
            }
            return best;
        }
    }
full:
    return OLD(l,c,mask,out,pos,flags,radius,best,actor);
}
typedef struct {List*l;u16*ss;Ctx*c;u16 mask,mask2;P*a,*b,*result;Poly**out;float best,dist;int flags;void*actor;} Line;
#define LINES ((int(*)(Line*))0x800c2008)
static __attribute__((section(".planes"),noinline)) int clear(Ctx*c,List*l,P*p,float r,P*a){
    Tile*t=lookup(c,l,p);
    if(!t->near)return 1;
    if(t->near>10)return 0;
    const u16* end=(const u16*)(t+1);
    Poly* polys=c->g->p;
    if(a)r=__builtin_fabsf(a->x-p->x)+__builtin_fabsf(a->z-p->z)+0.25f;
    else r+=0.125f;
    float scale=1.0f/32767.0f;
    for(int i=0;i<t->near;i++){
        u16 id=end[-1-i];
        if(id>=c->g->polyCount)return 0;
        Poly* wall=polys+id;
        if(wall->ny)return 0;
        float nx=wall->nx*scale,nz=wall->nz*scale;
        float norm=nx*nx+nz*nz;
        if(norm<0.998f || norm>1.002f)return 0;
        float dist=nx*p->x+nz*p->z+wall->d;
        if(__builtin_fabsf(dist)<=r)return 0;
    }
    return 1;
}
__attribute__((section(".shortline"))) int line(Line*q){
    if(q->c==active && (q->flags&7)==1 && q->dist==1 &&
       __builtin_fabsf(q->a->x-q->b->x)<=24 && __builtin_fabsf(q->a->z-q->b->z)<=24 &&
       clear(q->c,q->l,q->b,0,q->a))return 0;
    return LINES(q);
}
__attribute__((section(".walls"))) int walls(List*l,Ctx*c,u16 flags,float*x,float*z,P*p,float r,Poly**out,u8*actor){
    if(c==active && r>=0 && r<=40 && p->x>-32768 && p->x<32768 && p->z>-32768 && p->z<32768 && clear(c,l,p,r,0))return 0;
    return WALL(l,c,flags,x,z,p,r,out,actor);
}
