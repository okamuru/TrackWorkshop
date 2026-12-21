#ifndef NOMINMAX
#define NOMINMAX
#endif
#define TW_EDITOR_BUILD
#include "editor.h"
#include "container.hpp"
#include "panel.hpp"
#include <array>
#include <memory>
#include <cwchar>
using namespace tw;
using Mat=std::array<double,16>;
static Mat product(const double *a,const double *b){
 Mat m={};
 for(int c=0;c<4;c++)for(int r=0;r<4;r++)for(int k=0;k<4;k++)m[4*c+r]+=a[4*k+r]*b[4*c+k];
 return m;
}
static bool matrixOK(const float *m){
 for(int j=0;j<16;j++)if(!std::isfinite(m[j]))return false;
 if(std::abs(m[15]-1)>.001||std::abs(m[3])+std::abs(m[7])+std::abs(m[11])>.001)return false;
 for(int i=0;i<3;i++)for(int j=0;j<=i;j++){
  double v=0;for(int k=0;k<3;k++)v+=double(m[4*i+k])*m[4*j+k];
  if(std::abs(v-(i==j))>.001)return false;
 }
 return true;
}
struct Texture {
 HDC dc=nullptr;
 HBITMAP bitmap=nullptr;
 HGDIOBJ prev=nullptr;
 uint32_t *pixels=nullptr;
 int h=0;
 void clear(){
  if(dc&&prev)SelectObject(dc,prev);
  if(bitmap)DeleteObject(bitmap);
  if(dc)DeleteDC(dc);
  bitmap=nullptr;dc=nullptr;prev=nullptr;pixels=nullptr;h=0;
 }
 ~Texture(){clear();}
 bool ensure(int height){
  if(height==h&&pixels)return true;
  clear();dc=CreateCompatibleDC(nullptr);if(!dc)return false;
  BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth=364;bi.bmiHeader.biHeight=-height;
  bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
  bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
  if(!bitmap||!pixels)return false;
  prev=SelectObject(dc,bitmap);if(!prev||prev==HGDI_ERROR)return false;
  h=height;return true;
 }
};
struct Anchor { uint64_t id;int body;Mat local,vehicle;Envelope envelope; };
struct TwEditor : Inspector<TwEditor> {
 std::unique_ptr<Workshop,decltype(&workshopClose)> core{nullptr,workshopClose};
 Anchor anchors[32]{};
 Texture panel;
 uint64_t textureGeneration=0;
 uint64_t vehicle=0,revision=0,frame=0;
 bool dirtyBeforeDrag=false,grabbed=false,slideMoved=false;
 double grabX=0,grabValue=0;
 bool ready=false,blocked=false,measured=false,refresh=true,confirm=false,pressed=false;
 int resumeTab=5,resumeSide=0,resumeRoad=0;
 bool checkUpgrade=false,resumeUpgrade=false;
 int px=0,py=0,pw=364,ph=0;
 Workshop *w(){return core.get();}
 TwEditor(){embedded=true;area=0;count=0;visible=false;active=false;tab=5;status=L"";}
 void leave(){
  core.reset();vehicle=revision=frame=0;count=side=0;mode=Rest;editing={};detail={};absolute=false;
  checkUpgrade=active=dirty=visible=ready=blocked=measured=confirm=pressed=false;
  tab=5;conflictA=conflictB=-1;refresh=true;text.clear();hits.clear();status.clear();st={};
 }
 void info(){
  if(!core)return;
  active=workshopStatus(w(),-1,&st);
  if(active)side=st.index;else workshopStatus(w(),side,&st);
 }
 void interrupt(){
  detail={};
  if(mode==Slide&&!workshopEndDial(w(),1))workshopCancel(w());
  if(mode==Wheel&&!workshopRelease(w(),1))workshopCancel(w());
  if(mode==Slide||mode==Wheel){dirty=dirtyBeforeDrag;status=L"ドラッグを取り消しました";}
  if(editing.id)stopEntry();
  mode=Rest;pressed=false;refresh=true;confirm=false;
 }
 bool buildPanel(){
  if(!ready||!visible||blocked)return false;
  if(!refresh)return true;
  if(!panel.ensure(height))return false;
  info();hits.clear();drawPanel(panel.dc);GdiFlush();
  for(int i=0;i<364*height;i++)panel.pixels[i]|=0xff000000u;
  ++textureGeneration;refresh=false;return true;
 }
 bool limitWarning(){
  if(workshopCollision(&conflictA,&conflictB)){
   auto name=[&](int i)->wstring{
    if(i==st.roads+st.rollers)return tr(L"駆動輪");
    if(i==st.roads+st.rollers+1)return tr(L"主誘導輪");
    if(i>=st.roads)return tr(L"支持輪 ")+to_wstring(i-st.roads+1);
    return tr(L"軸 ")+to_wstring(i+1);
   };
   status=tr(L"重なり  ")+name(conflictA)+L" / "+name(conflictB);return true;
  }
  switch(workshopLimitError()){
  case 3:status=L"転輪列を駆動輪と誘導輪の間に収めてください";return true;
  case 4:status=L"軸の順序が逆転します。ロック位置を確認";return true;
  case 1:status=L"部品上限512個。履板ピッチを広げてください";return true;
  case 2:status=L"配置用メッシュの上限です。ピッチを広げてください";return true;
  default:return false;
  }
 }
 int report(bool success){
  refresh=true;info();conflictA=conflictB=-1;
  if(success){dirty=true;status=L"仮編集中  「1手戻す」で直前の変更を取り消し";return TW_USED;}
  if(!limitWarning())status=L"設定値・重なり・重心を確認してください";
  return TW_REJECTED;
 }
 void cancel(){
  conflictA=conflictB=-1;workshopCancel(w());dirty=confirm=false;status=L"仮編集を取り消しました";info();refresh=true;
 }
 struct Sink {TwEditor *editor;TwAccept fn;void *user;uint64_t vehicle,rev,next;};
 static int submit(void *opaque,const CompiledTrack *batch,int n){
  auto &s=*static_cast<Sink*>(opaque);
  if(n<1||n>2)return 0;
  try{
   CompiledTrack result[2];Envelope::Bytes storage[2];
   auto first=s.editor->anchors,last=first+s.editor->count;
   for(int i=0;i<n;i++){
    result[i]=batch[i];
    auto a=std::find_if(first,last,[&](const Anchor &x){return x.id==batch[i].id;});
    if(a==last||!a->envelope.encode(result[i],storage[i]))return 0;
   }
   s.next=s.fn(s.user,s.vehicle,s.rev,result,n);
  }catch(...){return 0;}
  return s.next>s.rev;
 }
 // A toolbar toggle can arrive without a document sink. The live
 // workbench supplies it once, before dispatching the next pointer event.
 int upgrade(TwAccept fn,void *user){
  if(!checkUpgrade||!fn||!ready||blocked)return TW_SKIP;
  checkUpgrade=false;
  if(!active||dirty||!visible)return TW_SKIP;
  Sink sink={this,fn,user,vehicle,revision,0};
  int n=workshopUpgrade(w(),submit,&sink);
  if(!n)return TW_SKIP;
  refresh=true;
  if(n<0){
   status=n==-2?L"未対応の履帯バージョンです。更新できません":L"自動更新を見送りました。元の履帯を維持";
   return TW_REJECTED;
  }
  resumeUpgrade=true;resumeTab=tab;resumeSide=side;resumeRoad=st.selected;
  revision=sink.next;frame=0;ready=false;pressed=false;
  return TW_APPLIED;
 }
 int apply(TwAccept fn,void *user){
  refresh=true;
  if(!active||mode!=Rest||!fn||workshopIssue(w())){status=L"適用先を確認してください";return TW_REJECTED;}
  int selected=st.selected;
  Sink sink={this,fn,user,vehicle,revision,0};
  if(!workshopCommit(w(),submit,&sink)){
   if(!limitWarning())status=measured?L"適用できません。仮編集を保持しました":L"車両の重心を取得できません";
   return TW_REJECTED;
  }
  resumeUpgrade=false;resumeTab=tab;resumeSide=side;resumeRoad=selected;
  revision=sink.next;frame=0;ready=false;dirty=false;pressed=false;
  status=L"適用済み    車両を保存してください";info();return TW_APPLIED;
 }
 int setting(int id,double value,bool pick=false){
  int result=workshopSetting(w(),id,value);
  if(!result)return report(false);
  if(result==2){status=L"変更はありません";conflictA=conflictB=-1;return TW_USED;}
  return pick?TW_USED:report(true);
 }
 int slide(double x){
  const auto &f=current.f;
  double range=f.hi-f.lo;
  // Preserve the exact value under the pointer, including values which
  // cannot be represented by any single pixel of the track.
  double v=grabbed?grabValue+std::round((x-grabX)*range/(322*f.step))*f.step:
     f.lo+std::round(std::clamp((x-current.r.left-3)/322.,0.,1.)*range/f.step)*f.step;
  if(grabbed){
   if(std::abs(x-grabX)<.5)v=grabValue;
   else if(x<=current.r.left+3)v=f.lo;
   else if(x>=current.r.right-3)v=f.hi;
  }
  if(std::abs(v-grabValue)<1e-9){
   if(!slideMoved)return TW_USED;
   if(!workshopRestoreDial(w()))return report(false);
   refresh=true;info();slideMoved=false;dirty=dirtyBeforeDrag;conflictA=conflictB=-1;
   status=dirty?L"仮編集中":L"編集中";return TW_USED;
  }
  if(!workshopDragDial(w(),std::clamp(v,f.lo,f.hi)))return report(false);
  slideMoved=true;return report(true);
 }
 wstring rangeHint(){
  int precision=editing.id==TW_ROLL_LOSS?100:editing.id==TW_DRIVE_LOAD_SCALE?10000:0;
  wchar_t buf[100];
  swprintf(buf,100,tr(L"入力範囲  %g ～ %g%ls"),editing.lo*editing.scale,editing.hi*editing.scale,
   editing.step>=1?tr(L"（整数）"):precision==10000?tr(L"（小数4桁まで）"):precision?tr(L"（小数2桁まで）"):L"");
  return buf;
 }
 void stopEntry(){
  editing={};text.clear();refresh=true;status=dirty?L"仮編集中  「1手戻す」で直前の変更を取り消し":L"編集中";
 }
 int acceptEntry(){
  if(!editing.id)return TW_SKIP;
  refresh=true;
  wchar_t *end=nullptr;
  double input=std::wcstod(text.c_str(),&end);
  double value=input/editing.scale;
  int precision=editing.id==TW_ROLL_LOSS?100:editing.id==TW_DRIVE_LOAD_SCALE?10000:0;
  if(end==text.c_str()||*end||!std::isfinite(value)||value<editing.lo||value>editing.hi||
     (editing.step>=1&&value!=std::round(value))||
     (precision&&std::abs(value*precision-std::round(value*precision))>1e-8)){
   status=tr(L"範囲外・書式エラー  ")+rangeHint();return TW_REJECTED;
  }
  if(!workshopMixed(w(),editing.id)&&std::abs(value-get(w(),editing.id))<1e-9&&
     editing.id!=TW_AXLE_DAMP&&editing.id!=TW_AXLE_SPRING&&editing.id!=TW_BUMP&&editing.id!=TW_DROOP){stopEntry();return TW_USED;}
  int result=setting(editing.id,value,editing.kind==Pick);
  if(result==TW_USED)stopEntry();
  return result;
 }
 void hidePanel(){
  detail={};
  if(editing.id)stopEntry();
  if(active&&!dirty){workshopCancel(w());info();}
  visible=false;confirm=false;refresh=true;
 }
 void showPanel(){
  visible=true;refresh=true;confirm=false;
  // A placed design is immediately editable. Unconfigured Drive Hubs stay
  // single sprockets until explicitly selected.
  if(!active&&!st.pending&&workshopOpen(w(),side,-1)){
   checkUpgrade=true;info();status=L"編集中";
  }
 }
 int action(const Hit &hit,double x,TwAccept fn,void *user){
  info();refresh=true;
  Field f=hit.f;
  if(hit.action==Details){detail=f;confirm=false;return TW_USED;}
  if(hit.action==CloseDetail){detail={};return TW_USED;}
  if(hit.action==Language){
   english=!english;
   if(saveLanguage&&!saveLanguage(english))status=L"言語は今回の起動中のみ変更されます";
   if(editing.id)status=rangeHint();
   return TW_USED;
  }
  if(editing.id){
   if(hit.action==AcceptEntry)return acceptEntry();
   if(hit.action==StopEntry){stopEntry();return TW_USED;}
   if(hit.action!=Tab&&hit.action!=PositionMode&&hit.action!=Value&&hit.action!=SelectRoad&&hit.action!=ChooseWheel){
    status=rangeHint();return TW_USED;
   }
   if(text.empty())stopEntry();
   else if(acceptEntry()!=TW_USED)return TW_USED;
  }
  if(tab==19){
   if(hit.action==ChooseWheel||hit.action==SelectRoad)orderFocus=TW_PATH_NUMBER;
   if(hit.action==ChooseReturn)orderFocus=TW_UPPER_NUMBER;
   if(f.id==TW_DRIVE_NUMBER||f.id==TW_IDLER_NUMBER||f.id==TW_PATH_NUMBER||f.id==TW_UPPER_NUMBER)orderFocus=f.id;
   if(f.id==TW_RETURN_INDEX)orderFocus=TW_UPPER_NUMBER;
  }
  bool again=confirm;confirm=false;
  switch(hit.action){
  case Tab:conflictA=conflictB=-1;tab=hit.idx;orderFocus=TW_PATH_NUMBER;
   if(active)status=dirty?L"仮編集中":L"編集中";
   return TW_USED;
  case PositionMode:absolute=hit.idx!=0;return TW_USED;
  case Uniform:{
   PanelInfo data{};workshopPanelInfo(w(),side,&data);
   if(data.locked){status=L"先に位置ロックを解除してください";return TW_USED;}
   return setting(TW_EVEN,1);
  }
  case Unavailable:{
   PanelInfo data{};workshopPanelInfo(w(),side,&data);
   auto reason=paused(w(),f.id,data);
   status=reason?reason:L"混在中です。数値入力で同じ値に揃えます";return TW_USED;
  }
  case FocusOrder:orderFocus=hit.idx;return TW_USED;
  case Units:millimetres=!millimetres;return TW_USED;
  case Travel:travel=!travel;return TW_USED;
  case Hide:hidePanel();return TW_USED;
  case Markers:markers=!markers;return TW_USED;
  case Open:
   if(!workshopOpen(w(),side,-1))return report(false);
   checkUpgrade=true;info();status=L"編集中";return TW_USED;
  case Side:
   if(count<=1)return TW_USED;
   if(dirty&&st.linked&&workshopSwap(w(),st.mate)){
    info();status=L"左右連動で編集中";return TW_USED;
   }
   if(dirty){status=L"適用か仮編集破棄の後に切り替えてください";return TW_REJECTED;}
   workshopCancel(w());side=(side+count+hit.idx)%count;
   if(!workshopOpen(w(),side,-1))return report(false);
   checkUpgrade=true;info();status=L"編集対象を切り替えました";return TW_USED;
  case Pairing:
   if(!st.linked&&!again){confirm=true;status=L"もう一度押すと反対側にも反映します";return TW_USED;}
   return report(workshopLink(w(),!st.linked));
  case ChooseWheel:case SelectRoad:
   if(!workshopSelect(w(),hit.action==ChooseWheel?hit.idx:(st.selected+st.roads+hit.idx)%st.roads))return TW_REJECTED;
   if(tab!=11&&tab!=19&&tab!=20&&tab!=21&&tab!=30&&tab!=29)tab=2;
   return TW_USED;
  case ChooseReturn:
   if(!workshopSetting(w(),TW_RETURN_INDEX,hit.idx))return TW_REJECTED;
   if(tab!=19&&tab!=17)tab=16;
   return TW_USED;
  case Value:editing=entryLimits(f);text.clear();status=rangeHint();return TW_USED;
  case Button:
   if(f.kind==Choice&&get(w(),f.id))return TW_USED;
   return setting(f.id,0);
  case Minus:case Plus:{
   double v=std::round((get(w(),f.id)+(hit.action==Plus?1:-1)*f.step)*1e6)/1e6;
   auto bounds=entryLimits(f);
   if(v<bounds.lo||v>bounds.hi){status=L"入力範囲の端です";return TW_USED;}
   return setting(f.id,v,f.kind==Pick);
  }
  case Dial:{
   if(!workshopBeginDial(w(),f.id))return report(false);
   dirtyBeforeDrag=dirty;mode=Slide;current=hit;
   grabX=x;grabValue=get(w(),f.id);slideMoved=false;
   int bar=int(322*std::clamp((grabValue-f.lo)/(f.hi-f.lo),0.,1.));
   grabbed=std::abs(x-hit.r.left-bar-3)<=4;
   return grabbed?TW_USED:slide(x);
  }
  case Undo:
   if(!workshopUndo(w()))return TW_USED;
   conflictA=conflictB=-1;info();dirty=st.undo>0||workshopHistoryTruncated(w());status=L"ひとつ戻しました";
   if(!visible&&!dirty)hidePanel();
   return TW_USED;
  case Cancel:cancel();return TW_USED;
  case Apply:return apply(fn,user);
  default:return TW_SKIP;
  }
 }
 void finishPointer(){
  pressed=false;
  if((mode==Slide||mode==Wheel)&&!workshopGestureChanged(w())){
   if(dirty!=dirtyBeforeDrag)status=dirtyBeforeDrag?L"仮編集中":L"編集中";
   dirty=dirtyBeforeDrag;
  }
  if(mode==Slide)workshopEndDial(w(),0);
  if(mode==Wheel)workshopRelease(w(),0);
  mode=Rest;refresh=true;
 }
 int event(const TwInput &p,TwAccept fn,void *user){
  workshopClearError();
  if(p.kind==TW_LOST_FOCUS){interrupt();return TW_SKIP;}
  if(blocked)return TW_SKIP;
  info();
  if(detail.id){
   if(p.kind==TW_ESCAPE){detail={};refresh=true;return TW_USED;}
   if(p.kind==TW_ENTER||p.kind==TW_UNDO||p.kind==TW_CHAR)return TW_USED;
  }
  if(p.kind==TW_ESCAPE){
   if(editing.id){stopEntry();return TW_USED;}
   if(mode!=Rest){interrupt();return TW_USED;}
   if(active){cancel();return TW_USED;}
   if(visible){hidePanel();return TW_USED;}
   return TW_SKIP;
  }
  // A button release outside the client may never reach the game. A fresh
  // press or toggle ends the old gesture at its last accepted position.
  if((p.kind==TW_DOWN||p.kind==TW_TOGGLE)&&(mode!=Rest||pressed))finishPointer();
  if(p.kind==TW_TOGGLE){
   if(visible)hidePanel();else showPanel();
   return TW_USED;
  }
  if(p.kind==TW_CHAR&&editing.id){
   int c=p.character;
   if(c==8){if(!text.empty())text.pop_back();}
   else if((c=='-'||c=='.'||(c>='0'&&c<='9'))&&text.size()<12)text+=wchar_t(c);
   status=rangeHint();refresh=true;return TW_USED;
  }
  if(p.kind==TW_ENTER&&editing.id)return acceptEntry();
  if(p.kind==TW_ENTER&&active&&(visible||dirty)&&mode==Rest)return apply(fn,user);
  if(p.kind==TW_UNDO&&active&&mode==Rest&&!editing.id)return action({{},Undo,0,{}},0,fn,user);
  if(!std::isfinite(p.x)||!std::isfinite(p.y))return TW_SKIP;
  double x=(p.x-px)*364/pw,y=(p.y-py)*height/ph;
  bool inside=visible&&x>=0&&x<364&&y>=0&&y<height;
  if(p.kind==TW_UP){
   bool had=pressed||mode!=Rest;finishPointer();
   return had?TW_USED:TW_SKIP;
  }
  if(p.kind==TW_MOVE){
   if(mode==Slide)return slide(x);
   if(mode==Wheel)return report(workshopMove(w(),p.x,p.y,p.shift));
   return pressed||inside?TW_USED:TW_SKIP;
  }
  if(p.kind!=TW_DOWN||mode!=Rest)return TW_SKIP;
  if(inside){
   if(!buildPanel())return TW_SKIP;
   pressed=true;
   for(auto hit:hits)if(PtInRect(&hit.r,POINT{LONG(x),LONG(y)}))return action(hit,x,fn,user);
   return TW_USED;
  }
  if(detail.id)return p.alt?TW_USED:TW_SKIP;
  if(editing.id)return TW_USED;
  if(!p.alt&&!visible)return TW_SKIP;
  confirm=false;editing={};text.clear();refresh=true;
  if(active&&!dirty&&!workshopHit(w(),p.x,p.y)&&workshopPickable(w(),p.x,p.y,1)){
   workshopCancel(w());info();
  }
  bool row=visible&&tab==29;
  auto ret=workshopPress(w(),p.x,p.y,-1,row);
  if(ret==TW_IDLE)return TW_SKIP;
  if(!active)checkUpgrade=true;
  pressed=true;visible=true;info();status=L"編集中";
  if(ret==TW_DRAGGING){dirtyBeforeDrag=dirty;mode=Wheel;tab=row?29:workshopDraggingIdler(w())?5:tab==30?30:2;}
  else if(ret==TW_LOCKED){tab=2;status=L"位置ロック中です";}
  else tab=5;
  return TW_USED;
 }
};
unsigned twEditorABI(void){return 1;}
TwEditor *twEditorCreate(void){try{return new TwEditor;}catch(...){return nullptr;}}
void twEditorDestroy(TwEditor *e){delete e;}
void twEditorLeave(TwEditor *e){if(e)e->leave();}
int twEditorLoad(TwEditor *e,uint64_t vehicle,uint64_t rev,const TrackInput *inputs,int count){
 if(!e)return TW_REJECTED;
 e->leave();
 if(!vehicle||!rev||!inputs||count<1||count>32)return TW_REJECTED;
 try{
  TrackInput normalized[32];
  Envelope::Bytes storage[32];
  for(int i=0;i<count;i++){
   normalized[i]=inputs[i];
   if(!e->anchors[i].envelope.decode(normalized[i],storage[i]))return TW_REJECTED;
  }
  e->core.reset(workshopCreate(normalized,count));
  if(!e->core)return TW_REJECTED;
 }catch(...){return TW_REJECTED;}
 e->vehicle=vehicle;e->revision=rev;e->count=count;
 for(int i=0;i<count;i++){
  const auto &t=inputs[i];auto &a=e->anchors[i];
  a.id=t.id;a.body=t.body;a.local={};a.local[15]=1;
  for(int k=0;k<3;k++){
   a.local[12+k]=t.position[k]*.25;
   for(int j=0;j<3;j++)a.local[4*k+j]=t.rotation[3*k+j];
  }
 }
 return TW_USED;
}
int twEditorFrame(TwEditor *e,const TwFrame *f){
 if(!e||!f||!e->core)return TW_REJECTED;
 if(f->vehicle!=e->vehicle||f->revision!=e->revision){
  if(f->vehicle==e->vehicle&&f->revision>e->revision)e->ready=false;
  return TW_STALE;
 }
 if(f->frame<=e->frame)return TW_STALE;
 e->ready=false;
 if(!f->bodies||f->bodyCount<1||f->bodyCount>8192||
    !(f->width>=400&&f->width<=32768&&f->height>=300&&f->height<=32768&&
      std::abs(f->x)<=32768&&std::abs(f->y)<=32768))return TW_REJECTED;
 for(double val:f->vehicleToClip)if(!std::isfinite(val))return TW_REJECTED;
 for(int i=0;i<e->count;i++){
  Anchor &a=e->anchors[i];
  if(a.body>=f->bodyCount||!matrixOK(f->bodies[a.body].pose))return TW_REJECTED;
  Mat pose;std::copy_n(f->bodies[a.body].pose,16,pose.begin());
  a.vehicle=product(pose.data(),a.local.data());
  Mat clip=product(f->vehicleToClip,a.vehicle.data());
  if(!workshopView(e->w(),i,clip.data(),f->x,f->y,f->width,f->height))return TW_REJECTED;
 }
 if(f->modal||f->textFocus){if(!e->blocked)e->interrupt();e->blocked=true;}
 else e->blocked=false;
 std::array<double,3> before{};
 if(e->active)for(int k=0;k<3;k++)before[k]=get(e->w(),TW_HUB_X+k);
 std::array<double,3> oldCOM{},newCOM{};
 bool compare=e->active&&e->visible&&e->tab==6;
 if(compare)workshopActualCOM(e->w(),e->side,oldCOM.data());
 bool valid=workshopMeasure(e->w(),f->bodies,f->bodyCount);
 if(e->active)for(int k=0;k<3;k++)if(before[k]!=get(e->w(),TW_HUB_X+k))e->refresh=true;
 if(compare&&workshopActualCOM(e->w(),e->side,newCOM.data())&&oldCOM!=newCOM)e->refresh=true;
 TrackStatus latest={};workshopStatus(e->w(),e->side,&latest);
 if(valid!=e->measured||latest.mass!=e->st.mass)e->refresh=true;
 e->measured=valid;e->info();
 int h=std::clamp(int(f->height),720,920);
 if(e->height!=h)e->refresh=true;
 e->height=h;e->ph=std::min(int(f->height),h);e->pw=(364*e->ph)/h;
 e->px=int(f->x+f->width)-e->pw;e->py=int(f->y);
 e->frame=f->frame;e->ready=true;return TW_USED;
}
int twEditorEvent(TwEditor *e,const TwInput *in,TwAccept accept,void *user){
 if(!e||!in||!e->ready||in->vehicle!=e->vehicle||in->revision!=e->revision||in->frame!=e->frame)return TW_STALE;
 try{
  int result=e->event(*in,accept,user);
  if(result==TW_USED&&e->checkUpgrade&&e->upgrade(accept,user)==TW_APPLIED)return TW_APPLIED;
  return result;
 }catch(...){return TW_REJECTED;}
}
int twEditorParts(TwEditor *e,TwDraw fn,void *user){
 if(!e||!e->ready||!fn)return 0;
 e->info();int n=0;
 for(int i=0;i<e->count;i++){
  const Anchor &a=e->anchors[i];PreviewMesh m;
  for(int k=0;workshopMesh(e->w(),i,k,&m);k++){
   TwPart p={a.id,m.mesh,int(e->active&&e->visible&&!e->blocked&&e->side==i&&k==e->st.selected),{}};
   auto model=product(a.vehicle.data(),m.transform);
   std::copy_n(model.data(),16,p.vehicleTransform);
   fn(user,&p);n++;
  }
 }
 return n;
}
// Internal to this DLL. The generation identifies GDI pixels, not document changes.
uint64_t twTextureGeneration(const TwEditor *e){return e?e->textureGeneration:0;}
int twEditorPanel(TwEditor *e,TwPanel *out){
 if(!out)return 0;
 *out={};
 try{
  if(!e||!e->buildPanel())return 0;
  *out={e->panel.pixels,e->px,e->py,e->pw,e->ph,364,e->height};
  return 1;
 }catch(...){return 0;}
}
int twEditorGuides(TwEditor *e,ScreenGuides *out){
 if(!e||!e->ready||!out||!e->active||e->blocked||!e->visible)return 0;
 if((!e->markers&&!e->travelTab())||!workshopGuides(e->w(),e->side,out))return 0;
 if(!e->markers)out->showUsed=out->showActual=0;
 if(!e->travelTab())out->showLimit[0]=out->showLimit[1]=0;
 return 1;
}
int twEditorStatus(TwEditor *e,TwStatus *out){
 if(!e||!e->core||!out)return 0;
 e->info();*out={e->visible&&!e->blocked,e->active,e->mode!=Rest,!!e->editing.id,e->side,e->st.linked,e->dirty,e->tab,e->measured,e->vehicle,e->revision,e->frame};
 return 1;
}

bool twEditorHit(TwEditor *e,double x,double y){return e&&e->ready&&!e->blocked&&workshopPickable(e->w(),x,y,!e->dirty);}

int twEditorDeferredUpgrade(TwEditor *e,TwAccept fn){
 return e&&e->checkUpgrade?e->upgrade(fn,nullptr):TW_SKIP;
}
void twEditorResumeSide(TwEditor *e){
 if(e&&e->resumeSide<e->count)e->side=e->resumeSide;
}
void twEditorAppliedMessage(TwEditor *e){
 if(e&&e->active){
  e->tab=e->resumeTab;workshopSelect(e->w(),e->resumeRoad);e->info();
 }
 if(e){
  e->status=e->resumeUpgrade?L"旧版の履帯を自動更新しました。保存は手動です":L"車体に適用済み  標準保存で残せます";
  e->checkUpgrade=e->resumeUpgrade=false;e->refresh=true;
 }
}
