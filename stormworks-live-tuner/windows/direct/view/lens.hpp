#pragma once
#include "raster.hpp"
namespace tw {
// Synthetic two-track scene for the Windows test host. All drawing and picking
// use these same physical pixel dimensions, including after camera movement.
struct Camera {
 double yaw=.39,pitch=.29,zoom=1,centerZ=2.5,centerY=-.22,panX=0,panY=0,span=2.5;
 Matrix clip(int side,int w,int h)const{
  const double x=span*(side-.5),y=-centerY,z=-centerZ;
  double cp=cos(pitch),sp=sin(pitch),a=cos(yaw),b=sin(yaw);
  double distance=12,scale=zoom*min(w/8.6,h/5.25);
  double right[]={b,0,a},up[]={sp*a,cp,-sp*b},forward[]={cp*a,-sp,-cp*b};
  Matrix m={};
  for(int k=0;k<3;k++){
   m[4*k]=2*scale*distance*right[k]/w;
   m[4*k+1]=2*scale*distance*up[k]/h;
   m[4*k+3]=forward[k];
  }
  for(int r=0;r<4;r++)m[12+r]=m[r]*x+m[4+r]*y+m[8+r]*z;
  m[15]+=distance;
  for(int k=0;k<4;k++){m[4*k]+=2*panX*m[4*k+3]/w;m[4*k+1]-=2*panY*m[4*k+3]/h;}
  return m;
 }
};
}
