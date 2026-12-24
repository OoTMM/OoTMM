typedef unsigned char B;
typedef unsigned short H;
typedef signed short S;
typedef struct {float x,y,z;} P;
typedef struct {S x,y,z;} V;
typedef struct {H type,a,b,c;S nx,ny,nz,d;} Poly;
typedef struct {H id,next;} Node;
typedef struct {int pad[4];V*v;H polyCount,pad2;Poly*p;} Header;
typedef struct {Header*g;B pad[64];H capacity,count;Node*nodes;} Ctx;
typedef int (*Check)(Poly*,V*,float,float,float*);
#ifdef MM
#define X ((Check)0x800c06a8)
#define Z ((Check)0x800c074c)
#define DIST ((float(*)(float,float,float,float,P*))0x8017ba4c)
#define ACTIVE (*(Ctx**)0x8077ffb8)
#else
#define X ((Check)0x8002bb64)
#define Z ((Check)0x8002bc08)
#define DIST ((float(*)(float,float,float,float,P*))0x800a69a4)
#define RESOLVE ((int(*)(Ctx*,Poly*,float*,float*,float,float,float,float,float,float,Poly**))0x8002c664)
#endif
static inline int min(int a,int b){return a<b?a:b;}
static inline int max(int a,int b){return a>b?a:b;}
static inline int below(Header*g,Poly*p,float y){
 V*v=g->v;
 return y<v[p->a&8191].y && y<v[p->b&8191].y && y<v[p->c].y;
}
__attribute__((section(".wall"))) int collide(H*l,Ctx*c,H flags,float*x,float*z,P*pos,float r,Poly**out,B*actor){
    if(l[1]==65535)return 0;
    int ok=0,ignore=(flags&7)<<13;
    Header*g=c->g;P a=*pos;
#ifdef MM
    int skip=actor?actor[2]!=2:flags!=1;
#endif
    H stop=65535;
    unsigned rejected=0;
    for(int pass=0;pass<2;pass++){
        unsigned bit=1;
        unsigned remaining=c->count;
        if(remaining>c->capacity)break;
        for(H k=l[1];;){
            Poly*p;float nx,nz,dist,inv,s,f,ny;
            {
                if(k==stop)break;
                if(k>=c->count || !remaining--)break;
                Node*t=c->nodes+k;
                if(t->id>=g->polyCount)break;
                H prev=k;
                k=t->next;
                unsigned current=bit;
                bit<<=1;
                p=g->p+t->id;
                if(pass){
                    if(rejected&current)continue;
                }else if(below(g,p,a.y)){
                    stop=prev;
                    break;
                }
                if(!(pass?p->nx:p->nz))continue;
                float scale=1.0f/32767.0f;
                nx=p->nx*scale;nz=p->nz*scale;ny=p->ny*scale;
                f=pass?nx:nz;
                dist=DIST(nx,ny,nz,p->d,&a);
                if(r<__builtin_fabsf(dist)){ rejected|=current;continue; }
                inv=1.0f/__builtin_sqrtf(nx*nx+nz*nz);
                s=__builtin_fabsf(f)*inv;
                if(s<0.4f)continue;
                V*b=g->v+(p->a&8191),*e=g->v+(p->b&8191),*d=g->v+p->c;
                int u=pass?b->x:b->z,v=pass?e->x:e->z,w=pass?d->x:d->z;
                float coord=pass?a.x:a.z;
                if(coord<min(u,min(v,w))-r||coord>max(u,max(v,w))+r)continue;
            }
            if(p->a&ignore)continue;
#ifdef MM
            if((p->b&0x8000)&&skip)continue;
#endif
            float hit;
            if(pass?!X(p,g->v,a.y,a.z,&hit):!Z(p,g->v,a.x,a.y,&hit))continue;
            float diff=hit-(pass?a.x:a.z);
            if(__builtin_fabsf(diff)<=r/s&&diff*f<=4.0f){
#ifdef MM
                rejected=0;
                float m=(r-dist)*inv;
                a.x+=m*nx;a.z+=m*nz;
                if(!*out){*out=p;ok=1;}
#else
                rejected=0;
                RESOLVE(c,p,&a.x,&a.z,nx,ny,nz,inv,dist,r,out);
                ok=1;
#endif
            }
        }
    }
    *x=a.x;*z=a.z;return ok;
}