typedef struct {float x,y,z;} P;
typedef int (*Point)(P*,P*,P*,float,float,float);
#ifdef MM
#define X ((Point)0x8017c904)
#define Y ((Point)0x8017bf8c)
#define Z ((Point)0x8017cfa4)
#define EPS (*(volatile float*)0x801e0194)
#else
#define X ((Point)0x800a75b4)
#define Y ((Point)0x800a6f38)
#define Z ((Point)0x800a7c70)
#define EPS (*(volatile float*)0x80108eac)
#endif
#define SEC(x) __attribute__((section(x)))
static inline void eval(P*a,P*b,float t,P*c){
    float x=b->x-a->x,y=b->y-a->y,z=b->z-a->z;
    c->x=a->x+x*t;c->y=a->y+y*t;c->z=a->z+z*t;
}
SEC(".lerp") __attribute__((noinline)) void lerp(P*a,P*b,float t,P*c){eval(a,b,t,c);}
SEC(".cut") int cut(float x,float y,P*a,P*b,P*d){
 float den=x-y;
 if(__builtin_fabsf(den)<EPS){*d=*b;return 0;}
 if(x==0)*d=*a;
 else if(y==0)*d=*b;
 else lerp(a,b,x/den,d);
 return 1;
}
SEC(".seg") int seg(float nx,float ny,float nz,float h,P*a,P*b,P*d,int front){
 float x=nx*a->x+ny*a->y+nz*a->z+h,y=nx*b->x+ny*b->y+nz*b->z+h;
 if(x*y>0||(front&&x<0&&y>0)){*d=*b;return 0;}
 return cut(x,y,a,b,d);
}
SEC(".blend") void blend(int count,short*dst,short*src,short*target,float weight){
 if(weight<1){
    while(count-->0){
      for(int j=0;j<3;j++){
        int p=src[j],q=target[j];
        if(p!=q)p+=(int)((short)(q-p)*weight);
        dst[j]=p;
      }
      dst+=3;src+=3;target+=3;
    }
 }else while(count-->0){for(int j=0;j<3;j++)dst[j]=target[j];dst+=3;target+=3;}
}