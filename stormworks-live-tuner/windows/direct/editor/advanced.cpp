#include "inspector.hpp"
#include "practice.h"
#include <cassert>
#include <fstream>
#include <set>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <cstring>
using Bytes=std::vector<uint8_t>;
extern "C" const char *tw_error(void);
#define CHECK(x) do{if(!(x)){fprintf(stderr,"Field test line %d: %s (%s)\n",__LINE__,#x,tw_error());exit(1);}}while(0)
int main(int argc,char **){
 const bool legacy=argc>1;
 std::ifstream f(legacy?"legacy-test.bin":"peer.bin",std::ios::binary);
 Bytes data(std::istreambuf_iterator<char>(f),{});
 TrackInput in[3]={};
 for(int i=0;i<3;i++){
  auto &p=in[i];p.id=i+1;p.mirror=i!=0;p.position[0]=i?4*i:-4;p.position[2]=-10;
  p.rotation[0]=p.rotation[4]=p.rotation[8]=1;p.bin=data.data();p.size=int(data.size());
 }
 std::unique_ptr<Workshop,decltype(&workshopClose)> doc(workshopCreate(in,2),workshopClose);
 auto w=doc.get();CHECK(w);
 auto open=[&](int index){CHECK(workshopOpen(w,index,-1));TrackStatus status{};
  CHECK(workshopStatus(w,-1,&status)&&status.linked);
 };
 auto value=[&](int id){double v;CHECK(workshopValue(w,id,&v));return v;};
 auto change=[&](int id,double v=0){
  if(!workshopSetting(w,id,v)){fprintf(stderr,"Cannot edit field %d to %g\n",id,v);CHECK(false);}
 };
 auto bin=[&](int i){int size=0;auto p=workshopBin(w,i,&size);return Bytes(p,p+size);};
 open(0);CHECK(workshopIssue(w)==-1&&!workshopApply(w));
 CHECK(bin(0)==data&&bin(1)==data);
 change(TW_AUTO_COM);CHECK(!workshopIssue(w));CHECK(workshopUndo(w));
 CHECK(workshopMeasure(w,&sampleBody,1)&&!workshopIssue(w));
 CHECK(value(TW_HUB_MASS)==100&&workshopPort(w));
 std::set<int> covered;
 auto scan=[&](){TrackStatus st{};CHECK(workshopStatus(w,-1,&st));
  for(int tab=0;tab<29;tab++)for(auto field:tw::page(tab,w,st))covered.insert(field.id);
 };
 scan();
 CHECK(value(TW_TRACK_VOLUME)==(legacy?70:-1));
 CHECK(covered.count(TW_TRACK_VOLUME)==unsigned(legacy));
 if(legacy){
  change(TW_TRACK_VOLUME,42);CHECK(workshopApply(w));
  open(1);CHECK(value(TW_TRACK_VOLUME)==42);
  change(TW_TRACK_VOLUME,70);CHECK(workshopApply(w));
  doc.reset(workshopCreate(in,2));w=doc.get();CHECK(w&&workshopMeasure(w,&sampleBody,1));open(0);
 }else CHECK(!workshopSetting(w,TW_TRACK_VOLUME,42));
 int types[6]={};
 for(int i=1;i<=132;i++){
  CHECK(tw::controls[i].id==i&&std::isfinite(value(i)));
  auto kind=workshopKind(i);CHECK(kind>=0&&kind<6&&kind==tw::controls[i].kind);types[kind]++;
  CHECK(workshopBeginDial(w,i)==(kind==Number));
  if(kind==Number)CHECK(workshopEndDial(w,1));
 }
 CHECK(types[Number]==90&&types[Pick]==2);
 CHECK(!workshopSetting(w,133,1)&&!workshopBeginDial(w,133));
 for(int id:{TW_AUTO_COM,TW_DRIVE_SYNC,TW_HOLD_LENGTH}){
  change(id);scan();CHECK(workshopUndo(w));
 }
 change(TW_SYNC);scan();CHECK(workshopUndo(w));
 change(TW_STAGGER);scan();CHECK(workshopUndo(w));
 change(TW_MOTION_BOGIE);scan();
 for(int id=1;id<=132;id++)if(!covered.count(id)&&(legacy||id!=TW_TRACK_VOLUME))fprintf(stderr,"Missing field %d\n",id);
 CHECK(covered.size()==(legacy?132u:131u));
 CHECK(workshopUndo(w));
 puts(legacy?"PASS 132 legacy fields with volume update and reopen":"PASS 131 fields, silent volume hidden and unavailable");
 change(TW_ROUTE_MANUAL);
 CHECK(workshopIssue(w)==-2&&!workshopApply(w));
 change(TW_DRIVE_NUMBER,5);change(TW_PATH_NUMBER,5);
 CHECK(workshopIssue(w)==5&&!workshopApply(w)&&bin(0)==data&&bin(1)==data);
 change(TW_RESET_ORDER);CHECK(!workshopIssue(w));
 change(TW_ROUTE_LEGACY);
 puts("PASS duplicate manual order held in draft and blocked before commit");
 change(TW_DISC_COUNT,2);change(TW_PICK_DISC,2);change(TW_DISC_WIDTH,.245);
 change(TW_ROW_WIDTH,.23);
 CHECK(std::abs(value(TW_DISC_WIDTH)-.245)<1e-8);
 change(TW_MOTION_ARC);CHECK(value(TW_MOTION_ARC)==1);
 change(TW_MOTION_BOGIE);change(TW_BOGIE_LIMIT,26);
 change(TW_HOLD_LENGTH);change(TW_TAKE_UP,.12);change(TW_ACTUATOR,.245);
 CHECK(!workshopSetting(w,TW_TAKE_RATE,1001));
 change(TW_TAKE_RATE,1);change(TW_TAKE_RATE,1000);
 change(TW_RIDE_FORWARD,80);change(TW_RIDE_SPRING,120);
 change(TW_SPRING_RESET);CHECK(value(TW_RIDE_FORWARD)==80&&value(TW_RIDE_SPRING)==100);
 change(TW_GRIP_RESET);CHECK(value(TW_RIDE_FORWARD)==100);
 CHECK(workshopApply(w));
 Bytes a=bin(0),b=bin(1);
 CHECK(a!=b&&a!=data&&b!=data);
 for(int i=0;i<2;i++){
  open(i);
  CHECK(value(TW_MOTION_BOGIE)&&value(TW_BOGIE_LIMIT)==26);
  CHECK(value(TW_TAKE_RATE)==1000&&value(TW_HOLD_LENGTH)&&value(TW_ACTUATOR)==.245);
  CHECK(workshopSelect(w,0));change(TW_PICK_DISC,2);CHECK(value(TW_DISC_WIDTH)==.245);
  CHECK(workshopApply(w));CHECK(a==bin(0)&&b==bin(1));
 }
 puts("PASS left/right re-edit, disc overrides, 245 mm actuator, 1..1000 kN/m, bogie, independent resets, repeated BIN equality");
 doc.reset(workshopCreate(in,2));w=doc.get();CHECK(w&&workshopMeasure(w,&sampleBody,1));open(0);
 auto links=[&](){TrackStatus st{};CHECK(workshopStatus(w,-1,&st));return st.links;};
 int original=links();CHECK(original>10);
 change(TW_SHOW_ARMS);CHECK(links()==original);
 change(TW_RIM_STYLE);CHECK(links()==original);
 change(TW_PLATE_STYLE);change(TW_PLATE_STYLE);CHECK(value(TW_PLATE_STYLE)==2&&links()==original);
 CHECK(workshopSelect(w,1));
 double matrix[16]={};matrix[8]=.05;matrix[5]=.1;matrix[15]=1;
 CHECK(workshopView(w,0,matrix,0,0,800,600));
 PanelInfo before{},after{};ScreenGuides g{};
 CHECK(workshopPanelInfo(w,0,&before)&&before.roads>1);
 change(TW_MOTION_ARC);change(TW_AXIS_ANGLE,25);
 CHECK(workshopGuides(w,0,&g)&&(g.showLimit[0]||g.showLimit[1]));
 int k=g.showLimit[1]?1:0;
 double mid=(g.limit[k][0].x+g.limit[k][20].x)*.5;
 CHECK(std::abs(mid-(400+20*value(TW_WHEEL_Z)))>.00001);
 change(TW_AS_GUIDE);
 CHECK(workshopPanelInfo(w,0,&after)&&after.roads==before.roads-1&&after.idlers==before.idlers+1);
 CHECK(workshopGuides(w,0,&g)&&!g.showLimit[0]&&!g.showLimit[1]);
 CHECK(workshopUndo(w)&&workshopGuides(w,0,&g)&&g.showLimit[k]);
 puts("PASS shoe counts with arms, rims and split plates, axle roles, arc travel, fixed axle and undo");
 doc.reset(workshopCreate(in,3));w=doc.get();CHECK(w&&workshopMeasure(w,&sampleBody,1));
 CHECK(workshopOpen(w,0,-1));TrackStatus s{};CHECK(workshopStatus(w,-1,&s)&&!s.linked);
 CHECK(!workshopLink(w,1));
 puts("PASS ambiguous opposite side is never auto-linked");
}
