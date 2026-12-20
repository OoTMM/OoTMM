typedef signed short s16;
typedef struct {s16 r,h,dy,x,y,z;} Cylinder;
__attribute__((section(".cyl"))) int cylinders(Cylinder *a,Cylinder *b,float*overlap,float*center){
    int x=a->x-b->x,z=a->z-b->z,rs=a->r+b->r;
    float dx=x,dz=z;
    float d=__builtin_sqrtf(dx*dx+dz*dz);
    *center=d;
    if(rs<d)return 0;
    int y=a->y+a->dy,Y=b->y+b->dy;
    if(y+a->h<Y||Y+b->h<y)return 0;
    *overlap=(float)rs-d;
    return 1;
}
typedef struct {float x,y,z;} P;
__attribute__((section(".plane"))) float distance(float nx,float ny,float nz,float d,P*p){
    float length=__builtin_sqrtf(nx*nx+ny*ny+nz*nz);
    if(length<0.008f)return 0;
    return (nx*p->x+ny*p->y+nz*p->z+d)/length;
}