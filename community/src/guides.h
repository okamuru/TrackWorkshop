// Pixel-space editor guides. A host passes its viewport in physical pixels.
// Camera input is the same local-to-clip transform used by wheel selection.
#pragma once
#include "workshop.h"
typedef ScreenPoint Pixel;
typedef struct { double left,top,width,height; } Viewport;
typedef ScreenGuides Guides;
static int normalisedPointer(Viewport box,Pixel p,double *u,double *v){
 if(!(box.width>0&&box.height>0))return 0;
 *u=2*(p.x-box.left)/box.width-1;*v=1-2*(p.y-box.top)/box.height;
 return isfinite(*u)&&isfinite(*v)&&fabs(*u)<=1&&fabs(*v)<=1;
}
static int projectPixel(Viewport box,const double *m,const double xyz[3],Pixel *p){
 double w=m[15],u=m[12],v=m[13];
 for(int j=0;j<3;j++){
  w+=m[j*4+3]*xyz[j];u+=m[j*4]*xyz[j];v+=m[j*4+1]*xyz[j];
 }
 if(!(box.width>0&&box.height>0&&w>.001&&isfinite(w)&&fabs(u)<=w&&fabs(v)<=w))return 0;
 p->x=box.left+box.width*(1+u/w)*.5;
 p->y=box.top+box.height*(1-v/w)*.5;
 return isfinite(p->x)&&isfinite(p->y);
}
static Guides makeGuides(const HitPlane *h,Viewport box){
 Guides out={0};
 const RowDesign *d=&h->design;
 const Layout *l=&d->layout;
 if(h->pending)return out;
 if(l->mass>0){
  const double used[]={-l->ox,-l->oy,-l->oz};
  out.showUsed=projectPixel(box,h->clip,used,&out.used);
  double separation=0;
  for(int j=0;j<3;j++)separation+=pow(used[j]-h->measure.xyz[j],2);
  if(h->measure.valid&&separation>.0005*.0005)
   out.showActual=projectPixel(box,h->clip,h->measure.xyz,&out.actual);
 }
 int i=d->selected;
 if(i<0||i>=d->n||i>=h->n||d->n>30||l->opt.route[i].role||h->hubs[i].r<=0)return out;
 Suspension sag=suspension(l,d->n);
 out.load=sag.kg[i];out.drop=sag.down[i];out.warnings=sag.warnings;
 Road r=l->road[i];r.r=axisRadius(l,i);
 for(int k=0;k<2;k++){
  double dy=(k?r.travel:0)-out.drop;
  if(fabs(dy)<1e-4)continue;
  double z=r.z+travelZ(l,i,dy);
  out.showLimit[k]=1;
  for(int n=0;n<40;n++){
   double angle=n*(6.283185307179586/40);
   double p[]={h->hubs[i].x,r.y+dy+r.r*sin(angle),z+r.r*cos(angle)};
   if(!projectPixel(box,h->clip,p,&out.limit[k][n])){out.showLimit[k]=0;break;}
  }
 }
 return out;
}
