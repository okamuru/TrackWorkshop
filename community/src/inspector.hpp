#pragma once
#include "workshop.h"
#include <vector>
#include <cmath>
namespace tw {
struct Field {int id;const wchar_t *name;double lo,hi,step,scale;int kind;};
inline constexpr Field controls[]={
 {},
 #define TW_CONTROL(id,kind,name,lo,hi,step,scale) {TW_##id,name,lo,hi,step,scale,kind},
 #include "controls.inc"
 #undef TW_CONTROL
};
static_assert(sizeof(controls)/sizeof(Field)==TW_SMALL_GRIP+1);
inline double get(Workshop *w,int id){double v=0;workshopValue(w,id,&v);return v;}
struct Nav {int page;const wchar_t *name;};
inline constexpr Nav mainTabs[]={{5,L"配置"},{2,L"車輪"},{3,L"履帯"},{23,L"懸架"},{8,L"駆動"},{6,L"荷重"},{27,L"外観・音"}};
inline const std::vector<Nav> groups[]={
 {{5,L"軸間"},{0,L"転輪列"},{18,L"相対配置"},{29,L"列移動"}},
 {{2,L"個別"},{1,L"一括"},{21,L"複輪"},{9,L"駆動輪"},{10,L"誘導輪"},{4,L"支持輪"},{20,L"役割"}},
 {{3,L"寸法・断面"},{28,L"経路"},{19,L"通過順"},{22,L"たるみ"},{25,L"張力"}},
 {{23,L"機構"},{7,L"ばね"},{11,L"軸別"},{30,L"車高・伸縮"},{24,L"姿勢入力"}},
 {{8,L"負荷・抵抗"},{26,L"グリップ"},{32,L"前浮き抑制"}},
 {{6,L"重心と質量"},{31,L"分担と補正"}},{{27,L"履板・車輪・アームと履帯音"}}
};
inline int parentPage(int t){return t>=12&&t<=14?1:t>=15&&t<=17?4:t;}
inline int category(int t){
 for(int g=0;g<7;g++)for(auto item:groups[g])if(item.page==parentPage(t))return g;
 return 0;
}
// Direct entry follows the Mac limits. Slider ranges stay local for fine adjustment.
inline Field entryLimits(Field f){
 switch(f.id){
 case TW_WHEEL_Y:case TW_ROW_Y:case TW_UPPER_Y:f.lo=-5;f.hi=5;break;
 case TW_DIAMETER:case TW_ROW_DIAM:case TW_UPPER_D:f.hi=4;break;
 case TW_WIDTH:case TW_ROW_WIDTH:case TW_UPPER_W:f.hi=2;break;
 case TW_LANE:f.lo=-2;f.hi=2;break;
 case TW_HUB_X:case TW_HUB_Y:case TW_HUB_Z:f.lo=-100;f.hi=100;break;
 case TW_BELT:f.hi=3;break;
 case TW_SAG:f.hi=1;break;
 case TW_SPAN:case TW_UPPER_SPAN:f.lo=.05;f.hi=30;break;
 case TW_EXTRA:case TW_GAP:f.hi=100;break;
 }
 return f;
}
inline std::vector<Field> page(int tab,Workshop *w,const TrackStatus &st,bool absolute=false){
 static const std::vector<int> pages[]={
  {TW_SYNC, TW_STAGGER, TW_GAP, TW_ROW_COUNT, TW_SPAN, TW_GROUP, TW_EXTRA, TW_OVERLAP, TW_EVEN},
  {TW_ROW_DIAM, TW_ROW_WIDTH, TW_ROW_Y, TW_ROW_TRAVEL, TW_ALIGN_BASE},
  {TW_WHEEL_Z, TW_WHEEL_Y, TW_DIAMETER, TW_WIDTH, TW_LANE, TW_TRAVEL, TW_AXLE_LOCK, TW_AXLE_COPY, TW_AXLE_REMOVE},
  {TW_BELT, TW_PLATE_DEPTH, TW_TRACK_PITCH},
  {TW_UPPER_ENABLE, TW_UPPER_N, TW_UPPER_SPAN, TW_UPPER_Z, TW_UPPER_Y, TW_UPPER_D, TW_UPPER_W},
  {TW_AXLE_Z, TW_AXLE_Y, TW_FLIP_Z, TW_EXTEND_FRONT, TW_EXTEND_REAR, TW_ROAD_FOLLOW, TW_UPPER_FOLLOW},
  {TW_AUTO_COM, TW_HUB_MASS, TW_HUB_X, TW_HUB_Y, TW_HUB_Z},
  {TW_RIDE_SPRING, TW_RIDE_DAMP, TW_SPRING_RESET, TW_RIDE_RESET},
  {TW_STOCK_DRIVE, TW_ROLL_LOSS, TW_DRIVE_LOAD_SCALE, TW_DRIVE_RESET},
  {TW_DRIVE_D, TW_DRIVE_W, TW_DRIVE_X, TW_DRIVE_SYNC, TW_DRIVE_RATIO},
  {TW_IDLER_D, TW_IDLER_W, TW_IDLER_X, TW_IDLER_COUNT, TW_IDLER_GAP},
  {TW_AXLE_SPRING, TW_AXLE_DAMP, TW_AXLE_CLEAR, TW_AXIS_ANGLE, TW_LINK_GROUP},
  {TW_ROW_DISCS, TW_ROW_GAP, TW_ROW_X},
  {TW_ODD_DISCS, TW_ODD_GAP, TW_ODD_WIDTH, TW_ODD_X},
  {TW_EVEN_DISCS, TW_EVEN_GAP, TW_EVEN_WIDTH, TW_EVEN_X},
  {TW_UPPER_DISCS, TW_UPPER_GAP, TW_UPPER_X},
  {TW_RETURN_INDEX, TW_RETURN_Z, TW_RETURN_Y, TW_RETURN_X},
  {TW_RETURN_INDEX, TW_RETURN_D, TW_RETURN_W, TW_RETURN_DISCS, TW_RETURN_GAP},
  {TW_DRIVE_REL_Z, TW_DRIVE_REL_Y, TW_TRIANGLE, TW_ADD_GUIDE},
  {TW_DRIVE_NUMBER, TW_IDLER_NUMBER, TW_PATH_NUMBER, TW_RETURN_INDEX, TW_UPPER_NUMBER, TW_RESET_ORDER},
  {TW_AS_ROAD, TW_AS_GUIDE, TW_AS_TOP},
  {TW_DISC_COUNT, TW_DISC_GAP, TW_PICK_DISC, TW_DISC_DIA, TW_DISC_WIDTH, TW_DISC_RESET},
  {TW_SAG, TW_TIGHTNESS, TW_MOTION_SAG},
  {TW_MOTION_LINEAR, TW_MOTION_ARC, TW_MOTION_BOGIE, TW_ARM_LENGTH, TW_REVERSE_ARM, TW_BOGIE_LIMIT},
  {TW_ACTUATOR},
  {TW_HOLD_LENGTH, TW_TAKE_UP, TW_TAKE_RATE},
  {TW_RIDE_FORWARD, TW_RIDE_SIDE, TW_GRIP_RESET, TW_SMALL_GRIP},
  {TW_PLATE_STYLE, TW_RIM_STYLE, TW_SHOW_ARMS, TW_TRACK_VOLUME},
  {TW_ROUTE_LEGACY, TW_ROUTE_AUTO, TW_ROUTE_MANUAL},
  {TW_ROW_CENTER_Z,TW_ROW_CENTER_Y,TW_ROW_SHIFT_Z,TW_ROW_SHIFT_Y},
  {TW_HEIGHT_MODE,TW_HOLD_HEIGHT,TW_SPRING_HEIGHT,TW_DROOP,TW_BUMP,TW_TRAVEL_AUTO},
  {TW_TRACK_SHARE,TW_LOAD_CENTER},
  {TW_ANTI_PITCH}
 };
 std::vector<Field> rows;
 for(int id:pages[tab]){
  Field f=controls[id];
  if(tab==29&&((id==TW_ROW_CENTER_Z||id==TW_ROW_CENTER_Y)!=absolute))continue;
  if(id==TW_HEIGHT_MODE)f.name=get(w,id)?L"配置基準  静止時の高さ":L"配置基準  伸び切った位置";
  if(id==TW_SPRING_HEIGHT)f.name=get(w,id)?L"自動の伸び  ばね基準":L"自動の伸び  荷重基準";
  if(id==TW_HOLD_HEIGHT&&get(w,id)<0)continue;
  if(get(w,TW_HOLD_HEIGHT)==1){
   if(id==TW_SPRING_HEIGHT)continue;
   if(id==TW_AXLE_CLEAR)f.name=L"この軸の減衰を戻す";
   if(id==TW_TRAVEL_AUTO)f.name=L"維持開始時の伸びに戻す";
  }
  switch(id){
   case TW_SPRING_HEIGHT:if(get(w,TW_HEIGHT_MODE)!=1)continue;break;
   case TW_TRAVEL_AUTO:if(!get(w,TW_TRAVEL_AUTO))continue;
    [[fallthrough]];
   case TW_DROOP:case TW_BUMP:
    if(get(w,TW_HEIGHT_MODE)!=1||!get(w,TW_AS_ROAD))continue;
    if(id==TW_DROOP)f.hi=std::min(1.48,1.5-get(w,TW_BUMP));
    if(id==TW_BUMP)f.hi=1.5-get(w,TW_DROOP);
    break;
   case TW_GAP:if(!get(w,TW_SYNC))continue;break;
   case TW_OVERLAP:if(!get(w,TW_STAGGER)||!get(w,TW_SYNC))continue;break;
   case TW_ROW_COUNT:if(get(w,TW_SYNC))continue;f.hi=30-st.rollers;break;
   case TW_UPPER_N:f.hi=30-st.roads;break;
   case TW_UPPER_SPAN:if(st.rollers<2)continue;break;
   case TW_RETURN_INDEX:f.hi=st.rollers;break;
   case TW_PICK_DISC:f.hi=get(w,TW_DISC_COUNT); break;
   case TW_TRAVEL:case TW_AXIS_ANGLE:case TW_LINK_GROUP:
   case TW_AXLE_CLEAR:case TW_AXLE_SPRING:case TW_AXLE_DAMP:if(!get(w,TW_AS_ROAD))continue;break;
   case TW_REVERSE_ARM:if(get(w,TW_MOTION_BOGIE))continue;break;
   case TW_DRIVE_RATIO:if(!get(w,TW_DRIVE_SYNC))continue;break;
   case TW_MOTION_SAG:if(get(w,TW_HOLD_LENGTH))continue;break;
   case TW_ROAD_FOLLOW:case TW_UPPER_FOLLOW:if(!get(w,TW_ROUTE_LEGACY))continue;break;
   case TW_HUB_MASS:case TW_HUB_X:case TW_HUB_Y:case TW_HUB_Z:if(get(w,TW_AUTO_COM))continue;break;
   case TW_TRACK_VOLUME:case TW_HEIGHT_MODE:case TW_SMALL_GRIP:case TW_STOCK_DRIVE:if(get(w,id)<0)continue;break;
   case TW_BOGIE_LIMIT:if(!get(w,TW_MOTION_BOGIE))continue;break;
   case TW_ACTUATOR:if(!workshopPort(w))continue;break;
  }
  if(!st.rollers&&((tab==4&&id!=TW_UPPER_ENABLE)||id==TW_UPPER_NUMBER||id==TW_RETURN_INDEX))continue;
  rows.push_back(f);
 }
 return rows;
}
}
