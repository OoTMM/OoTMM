typedef unsigned short H;
typedef unsigned char B;
typedef struct{float x,y,z;}P;
typedef struct{short x,y,z;}V;
typedef struct{H id,next;}N;
typedef struct{H t,a,b,c;}Poly;
typedef struct{int pad[4];V*v;H polyCount,pad1;char*p;}Header;
typedef struct{Header*h; int pad[16];H capacity,count;N*n;B*seen;}Ctx;
typedef struct{H*l,*ss;Ctx*c;H a,b;P*x,*y,*out;Poly**p;float best,dist;int flags;B*actor;}Line;
typedef struct{Poly*p;V*v;P*x,*y,*out;int one;float dist;}Test;
#define SEG ((int(*)(Test*))0x800c07f0)
__attribute__((section(".below"),noinline)) static int below(Test*t){
    Poly*p=t->p;
    float high=t->x->y;
    if (!(high<t->v[p->a&8191].y))return 0;
    float y=t->y->y;
    if (!(y<t->v[p->a&8191].y))return 0;
    if (y>high)high=y;
    return high<t->v[p->b&8191].y && high<t->v[p->c].y;
}
#define MARK (*(B*)0x10765432)
__attribute__((section(".loop"))) int inner(Line*q){
    unsigned k=*q->ss;if(k==65535)return 0;
    Ctx*c=q->c;char*base=c->h->p;B*seen=c->seen;
    P hit;
    Test t={0,c->h->v,q->x,q->y,&hit,!!(q->flags&8),q->dist};
    H no=q->a<<13,yes=q->b<<13;
    int skip=q->actor?q->actor[2]!=2:q->a!=1;
    int result=0;B mark=MARK;
    unsigned left=c->count;
    if(left>c->capacity)return 0;
    do{
        if(k>=c->count||!left--)break;
        N*n=c->n+k;int i=n->id;k=n->next;
        if(i>=c->h->polyCount)break;
        if(seen[i]==mark)continue;
        Poly*p=(Poly*)(base+16*i);
        if((p->a&no)||(yes&&!(p->a&yes))||(skip&&(p->b&0x8000)))continue;
        seen[i]=mark;
        t.p=p;
        if(below(&t))break;
        if(SEG(&t)){
            float dx=t.x->x-hit.x,dy=t.x->y-hit.y,dz=t.x->z-hit.z;
            float d=dx*dx+dy*dy+dz*dz;
            if(d<q->best){
                q->best=d;*q->out=hit;*q->y=hit;*q->p=p;result=1;
            }
        }
    }while(k!=65535);
    return result;
}