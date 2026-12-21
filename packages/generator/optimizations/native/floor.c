typedef unsigned int u32;
typedef unsigned short u16;
typedef short s16;
typedef struct {s16 x,y,z;} Vertex;
typedef struct {float x,y,z;} Point;
typedef struct {u16 type,a,b,c;s16 nx,ny,nz,d;} Poly;
typedef struct {u16 id,next;} Node;
typedef struct {unsigned char pad[16]; Vertex* v; u16 polyCount,pad2; Poly* p; u32* types;} Geometry;
typedef struct {Geometry*g;unsigned char pad[64];u16 capacity,count;Node* nodes;} Context;
typedef int (*Test)(Point*,Point*,Point*,float,float,float,float,float,float,float*,float);
#ifndef HARNESS
#define TRI ((Test)0x8017c494)
#define POLYS ((Point*)0x801eda18)
#define SCALE (*(volatile float*)0x801dcd3c)
#define OLD ((Check)0x800c0474)
#else
#include "harness.h"
#endif
typedef int (*Check)(Poly*,Vertex*,float,float,float*,float);
static inline int outside(int l,int h,int a,int b,int c){
    return (a<l&&b<l&&c<l)||(a>h&&b>h&&c>h);
}
static inline int floori(float f){int x=(int)f;return x-(f<(float)x);}
static inline int ceili(float f){int x=(int)f;return x+(f>(float)x);}
__attribute__((section(".floor"))) float ray(Context*ctx,u16 ignore,u16*list,Poly**out,Point*pos,float best,float r,int flags,unsigned char*actor,int mask){
    u32 k=*list;
    if(k==65535)return best;
    Geometry*g=ctx->g;
    unsigned int skip=actor?actor[2]!=2:ignore!=1;
    u32 reject=(ignore&7)<<13;
    int extra=mask&32, positive=flags&1;
    float x=pos->x,z=pos->z,y=pos->y;
    int simple=x>=-65536.f&&x<=65536.f&&z>=-65536.f&&z<=65536.f&&r>=0.f&&r<=32767.f&&(float)(int)r==r;
    int lx=0,hx=0,lz=0,hz=0;
    if(simple){
        int radius=(int)r;
        lx=ceili(x)-radius;hx=floori(x)+radius;
        lz=ceili(z)-radius;hz=floori(z)+radius;
    }
    u32 left=ctx->count;
    if(left>ctx->capacity)return best;
    for(;k!=65535;){
        if(k>=ctx->count||!left--)break;
        Node n=ctx->nodes[k];k=n.next;
        if(n.id>=g->polyCount)break;
        Poly*p=g->p+n.id;
        if((p->a&reject)||((p->b&0x8000)&&skip)||(positive&&p->ny<0)||
            (extra&&(g->types[p->type*2]&0x40000000)))continue;
        Vertex*v=g->v,*a=v+(p->a&8191),*b=v+(p->b&8191),*c=v+p->c;
        if(y<a->y&&y<b->y&&y<c->y)break;
        float hit;int accepted;
        if(simple){
            if(outside(lx,hx,a->x,b->x,c->x)||outside(lz,hz,a->z,b->z,c->z))continue;
            Point*q=POLYS;
            q[0]=(Point){a->x,a->y,a->z};q[1]=(Point){b->x,b->y,b->z};q[2]=(Point){c->x,c->y,c->z};
            float f=SCALE;
            accepted=TRI(q,q+1,q+2,p->nx*f,p->ny*f,p->nz*f,p->d,z,x,&hit,r);
        }else accepted=OLD(p,v,x,z,&hit,r);
        if(accepted&&hit<y&&best<hit){best=hit;*out=p;}
    }
    return best;
}
