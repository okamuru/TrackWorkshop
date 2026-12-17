// Lateral direction in the component's local frame. Do not pair across
// bodies, transforms or mount heights. A unique reciprocal match is required.
static int candidates(const HitPlane *a,const HitPlane *b){
 const PlacedKey *u=&a->key,*v=&b->key;
 const Layout *l=&a->design.layout,*r=&b->design.layout;
 if(u->vehicle!=v->vehicle||u->body!=v->body||u->component==v->component||
    a->right==b->right||memcmp(u->rot,v->rot,sizeof(u->rot))||
    l->hub!=r->hub||fabs(l->driveZ-r->driveZ)>1e-6||fabs(l->driveY-r->driveY)>1e-6)return 0;
 double along[3]={0};
 for(int i=0;i<3;i++)for(int j=0;j<3;j++)
  along[i]+=((double)v->xyz[j]-u->xyz[j])*u->rot[3*i+j];
 return along[1]==0&&along[2]==0&&(a->right?along[0]<0:along[0]>0);
}
static int singleMate(HitPlane *h,int n,int i){
 int index=-1;
 for(int j=0;j<n;j++)if(candidates(h+i,h+j)){
  if(index>=0)return -1;
  index=j;
 }
 return index;
}
static int mateOf(HitPlane *h,int n,int i){
 int j=singleMate(h,n,i);
 return j>=0&&singleMate(h,n,j)==i?j:-1;
}
static double axleDistance(const PlacedKey *a,const PlacedKey *b){
 double d=0;
 for(int i=0;i<3;i++)d+=((double)b->xyz[i]-a->xyz[i])*.25*a->rot[i];
 return d;
}
static Layout mateLayout(Layout layout,const PlacedKey *a,const PlacedKey *b){
 layout.side=!layout.side;
 if(layout.hub||layout.mass>0)layout.ox+=axleDistance(a,b);
 return layout;
}
static int matchingRows(const HitPlane *a,const HitPlane *b){
 Layout other=mateLayout(a->design.layout,&a->key,&b->key);
 const Layout *l=&b->design.layout;
 if(a->design.n!=b->design.n||a->pending!=b->pending)return 0;
 // Leave asymmetric builds alone until the builder explicitly links them.
 if(a->pending)other.ox=l->ox;
 if(other.autoCOM&&l->autoCOM){
  other.ox=l->ox;other.oy=l->oy;other.oz=l->oz;other.mass=l->mass;
 }
 const double *p=(const double*)&other,*q=(const double*)l;
 for(int i=0;i<LAYOUT_BYTES(a->design.n)/sizeof(double);i++)if(fabs(p[i]-q[i])>1e-6)return 0;
 return 1;
}
