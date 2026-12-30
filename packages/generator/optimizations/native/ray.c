typedef struct {float x,y,z;} P;
typedef struct {int x,y,z;} Dim;
typedef unsigned short H;
typedef unsigned char B;
typedef struct {H f,w,c;} L;
typedef struct {void*g;P min,max;Dim n;P step,inv;L*list;} C;
typedef struct {void*play;C*c;H mask;H**out;float height;P*p;int*id;int scene;void*actor;int flags;float dist;} Ray;
#define CELL ((L*(*)(C*,L*,P*))0x800c2514)
#define DYNAMIC ((float(*)(Ray*))0x800c7974)
#define SOFT ((int(*)(C*,H*,int))0x800c9b68)
#define FLOOR ((float(*)(L*,C*,H,H**,P*,int,float,float,void*))MM_FLOOR_CHECK)
#define GROUP(name) __attribute__((section(name),noinline))
GROUP(".cell") L* cell(C*c,L*l,P*p){
    if(c->n.y==1 && p->y<=c->max.y && p->x>=c->min.x && p->z>=c->min.z){
        unsigned x=(int)((p->x-c->min.x)*c->inv.x),z=(int)((p->z-c->min.z)*c->inv.z);
        if(x<c->n.x&&z<c->n.z && p->x<=c->max.x && p->z<=c->max.z)return l+z*c->n.x+x;
    }
    return CELL(c,l,p);
}
GROUP(".far") int far(C*c,P*p){
    int x=p->x;
    unsigned*bands=(unsigned*)MM_BANDS;
    if(!((B*)c)[80]&&bands[8]==(unsigned)c&&!(bands[(x>>12)&7]&(1u<<((x>>7)&31))))return 1;
    int n=((B*)c)[81];
    if((unsigned)(n-1)>=50)n=50;
    for(B*b=(B*)c+168;n--;b+=100){
        int r=*(H*)(b+6)+2;
        if((unsigned)(*(short*)b-x+r)<=2*r)return 0;
    }
    return 1;
}
GROUP(".soft") int soft(C*c,H*p,int id){
    if(id==50&&p&&c->g){
        unsigned*t=((unsigned**)c->g)[7];
        return t&&(t[2*p[0]]&0x40000000);
    }
    return SOFT(c,p,id);
}
GROUP(".ray") float ray(void*play,C*c,H mask,H**out,int*id,P*pos,void*a,int flags,float dist,int skip){
    *id=50;*out=0;
    float y=-32000;P probe=*pos;
    while(probe.y>=c->min.y){
        L*l=cell(c,c->list,&probe);
        if(l){
            y=FLOOR(l,c,mask,out,pos,flags,dist,-32000,a);
            if(y>-32000)break;
        }
        float previous=probe.y;
        probe.y-=c->step.y;
        if(!(probe.y<previous))break;
    }
    if(!(skip&1)&&!far(c,pos)){
        Ray r={play,c,mask,out,y,pos,id,50,a,flags,dist};
        float dy=DYNAMIC(&r);
        if(dy>y)y=dy;
    }
    if(y!=-32000&&soft(c,*out,*id))y-=1;
    return y;
}
