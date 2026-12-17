typedef struct {double z,y;} PointZY;
static double unproject(const double *m,double x,double u,double v,PointZY *p){
 double a=m[4]-u*m[7],b=m[8]-u*m[11],c=m[5]-v*m[7],d=m[9]-v*m[11];
 double dx=u*(m[15]+m[3]*x)-m[12]-m[0]*x,dy=v*(m[15]+m[3]*x)-m[13]-m[1]*x;
 double det=a*d-b*c;
 if(!isfinite(det)||fabs(det)<1e-7)return 0;
 p->y=(dx*d-dy*b)/det;p->z=(a*dy-c*dx)/det;
 double w=m[3]*x+m[7]*p->y+m[11]*p->z+m[15];
 return isfinite(w)&&w>.001&&fabs(p->z)<25&&fabs(p->y)<10?w:0;
}
static int pickHub(HitPlane *planes,int n,double u,double v,HitPlane *out,PointZY *offset){
 double closest=INFINITY;int index=-1;
 for(int i=0;i<n;i++){
  HitPlane *h=planes+i;
  for(int k=0;k<h->n;k++){
   PointZY p;double w=unproject(h->clip,h->hubs[k].x,u,v,&p);
   if(!w)continue;
   p.z-=h->hubs[k].z;p.y-=h->hubs[k].y;
   if(h->hubs[k].r>0&&hypot(p.z,p.y)<=h->hubs[k].r&&w<closest){
    *out=*h;*offset=p;closest=w;index=k;
   }
  }
 }
 return index;
}
