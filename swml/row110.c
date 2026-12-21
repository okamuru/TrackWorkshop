// MSVC /std:c17, include community/src. No live game memory needed.
#define _USE_MATH_DEFINES
#include <math.h>
#include <assert.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define MIN(a,b) ((a)<(b)?(a):(b))
typedef struct {float x,y,z;} NativeVec3;
#include "shared.h"
#define nearValue(a,b) assert(fabs((a)-(b))<1e-8)
int main(void){
 RowDesign r={.n=5,.group=1};
 Layout *l=&r.layout;
 l->mass=500;l->oz=-2;l->heightMode=1;l->ride[0]=l->ride[1]=100;
 l->idlerZ=6;l->driveZ=-1;
 for(int i=0;i<5;i++)l->road[i]=(Road){i,-.5,.3,.2,.38,.01*i};
 l->road[0].y+=.005;
 nearValue(suspension(l,5).down[0],0);
 assert(changeRow(&r,SPRING_HEIGHT,0,30));
 nearValue(suspension(l,5).down[0],.15);
 nearValue(suspension(l,5).kg[0],100);
 assert(changeRow(&r,RIDE_SPRING,500,30));nearValue(suspension(l,5).down[0],.03);
 assert(changeRow(&r,AXLE_DAMP,0,30));nearValue(rowValue(&r,AXLE_DAMP),0);
 assert(changeRow(&r,TRACK_SHARE,75,30));nearValue(suspension(l,5).kg[0],75);
 assert(changeRow(&r,LOAD_CENTER,.2,30));nearValue(l->oz,-2);
 Suspension s=suspension(l,5);double total=0,z=0;
 for(int i=0;i<5;i++){total+=s.kg[i];z+=s.kg[i]*i;}
 nearValue(total,375);nearValue(z/total,2.2);
 assert(changeRow(&r,DROOP,.21,30));assert(changeRow(&r,BUMP,.12,30));
 nearValue(rowValue(&r,DROOP),.21);nearValue(rowValue(&r,BUMP),.12);
 assert(!changeRow(&r,BUMP,1.4,30));
 l->opt.axle[2].locked=1;l->opt.route[3].role=1;
 assert(translateRoads(&r,.025,.01));
 nearValue(l->road[2].z,2);nearValue(l->road[3].z,3);nearValue(l->road[4].z,4.025);
 nearValue(l->road[0].y-l->road[1].y,.005);nearValue(l->idlerZ,6);nearValue(l->driveZ,-1);
 // A locked position must survive every coordinate edit.
 assert(!changeRow(&r,FLIP_Z,0,30)&&!changeRow(&r,TRIANGLE,0,30));
 assert(!changeRow(&r,DRIVE_REL_Z,.2,30)&&!changeRow(&r,DRIVE_REL_Y,.3,30));
 RowDesign probe=r;probe.selected=2;
 assert(!changeRow(&probe,WHEEL_Z,1.4,30)&&!changeRow(&probe,WHEEL_Y,.2,30)&&!changeRow(&probe,LANE,.3,30));
 assert(changeRow(&probe,ROW_Y,.1,30)&&changeRow(&probe,ROW_X,.11,30)&&changeRow(&probe,ODD_X,.12,30));
 assert(!memcmp(&probe.layout.road[2],&l->road[2],sizeof(Road)));
 nearValue(probe.layout.road[0].y,.1);nearValue(probe.layout.road[0].x,.12);
 l->opt.axle[2].locked=0;
 assert(changeRow(&r,FLIP_Z,0,30));nearValue(l->opt.droop[4],1.21);
 nearValue(l->opt.loadCenter,-.2);
 // Five 1 m-spaced axles with a 500 kg supported mass and COM +0.5 m ahead.
 r=(RowDesign){.n=5,.group=1};l=&r.layout;
 l->hub=1;l->mass=500;l->oz=-2.5;l->heightMode=1;l->ride[0]=l->ride[1]=100;
 l->opt.springHeight=1;
 for(int i=0;i<5;i++)l->road[i]=(Road){i,-.5,.3,.2,.38,0};
 assert(changeRow(&r,AXLE_SPRING,200,30));
 r.selected=2;assert(changeRow(&r,DROOP,.113,30));r.selected=0;
 Suspension before=suspension(l,5);Road original[5];memcpy(original,l->road,sizeof(original));
 assert(changeRow(&r,HOLD_HEIGHT,0,30));
 assert(!changeRow(&r,AXLE_SPRING,150,30));
 assert(!changeRow(&r,HEIGHT_MODE,0,30)&&!changeRow(&r,SPRING_HEIGHT,0,30));
 assert(changeRow(&r,AXLE_DAMP,45,30));nearValue(rowValue(&r,AXLE_DAMP),45);
 assert(changeRow(&r,AXLE_CLEAR,0,30));nearValue(l->opt.axle[0].spring,200);
 for(int k=10;k<=500;k+=10){
  assert(changeRow(&r,RIDE_SPRING,k,30));
  Suspension after=suspension(l,5);
  nearValue(rowValue(&r,AXLE_SPRING),k);
  for(int i=0;i<5;i++){
   nearValue(after.down[i],before.down[i]);nearValue(after.kg[i],50+25*i);
  }
  assert(!memcmp(original,l->road,sizeof(original)));
 }
 l->oz=-1.5;nearValue(suspension(l,5).kg[0],150);
 nearValue(suspension(l,5).down[0],before.down[0]);
 assert(changeRow(&r,HOLD_HEIGHT,0,30));nearValue(rowValue(&r,AXLE_SPRING),200);
 nearValue(suspension(l,5).down[2],.113);
 puts("PASS height hold preserves travel across 50 spring values, axle lockout, damping and restore");
 puts("PASS locked and guide axles, height gap, spring, zero damping, bias, manual travel, flip");
}
