#pragma once
#include <windows.h>
#include <algorithm>
#include <string>
#include "inspector.hpp"
#include "language.hpp"
namespace tw {
using std::wstring;
using std::to_wstring;
const auto paper=0x242527,box=0x414447,ink=0xf4f6f7,gray=0xaeb4b8,cyan=0x5bdaff,amber=0xff9c5e,accent=0x1389ae,dark=0x17191b;
static COLORREF color(int c){return RGB(c>>16,(c>>8)&255,c&255);}
static void fill(HDC dc,int x,int y,int w,int h,int c){
 RECT r{x,y,x+w,y+h};SetDCBrushColor(dc,color(c));FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
static void line(HDC dc,int x,int y,int X,int Y,int c,int thick=1){
 auto pen=CreatePen(PS_SOLID,thick,color(c));auto old=SelectObject(dc,pen);
 MoveToEx(dc,x,y,nullptr);LineTo(dc,X,Y);SelectObject(dc,old);DeleteObject(pen);
}
static const wchar_t *uiFont(HDC dc){
 static const wchar_t *name=nullptr;
 if(english)return L"Segoe UI";
 if(name)return name;
 for(auto family:{L"Yu Gothic UI",L"Meiryo UI",L"MS Gothic",L"Arial Unicode MS",L"Hiragino Sans"}){
  auto font=CreateFontW(-16,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,0,0,family);
  auto prev=SelectObject(dc,font);WORD glyph[2]={0xffff,0xffff};
  GetGlyphIndicesW(dc,L"履帯",2,glyph,GGI_MARK_NONEXISTING_GLYPHS);
  SelectObject(dc,prev);DeleteObject(font);
  if(glyph[0]!=0xffff&&glyph[1]!=0xffff&&glyph[0]&&glyph[1])return name=family;
 }
 return name=L"Arial Unicode MS";
}
static void label(HDC dc,int x,int y,int width,int height,const wstring &s,int c=ink,int sz=15,int align=0){
 // Use actual GDI glyph metrics in either language. Reuse the selected
 // font when it fits, including the narrow wheel count next to EN/JA.
 HFONT font=nullptr;HGDIOBJ old=nullptr;
 for(;;--sz){
  font=CreateFontW(-sz,0,0,0,sz>17?FW_BOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,uiFont(dc));
  if(!font)return;
  old=SelectObject(dc,font);
  SIZE size{};
  if(sz<=11||!GetTextExtentPoint32W(dc,s.c_str(),int(s.size()),&size)||size.cx<=width-2)break;
  SelectObject(dc,old);DeleteObject(font);
 }
 SetTextColor(dc,color(c));SetBkMode(dc,TRANSPARENT);RECT r{x,y,x+width,y+height};
 DrawTextW(dc,s.c_str(),-1,&r,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX|align);
 SelectObject(dc,old);DeleteObject(font);
}
static wstring fmt(double x,int digits=2){
 wchar_t b[64];swprintf(b,64,L"%.*f",digits,x);return b;
}
enum Action {Tab,Side,Pairing,SelectRoad,ChooseWheel,ChooseReturn,Value,Button,Dial,Minus,Plus,Undo,Cancel,Apply,Save,Reset,Markers,Front,Open,Hide,AcceptEntry,StopEntry,Units,Travel,FocusOrder,Language,Details,CloseDetail,PositionMode,Unavailable,Uniform};
struct Hit {RECT r;Action action;int idx;Field f;};
enum Mode {Rest,Orbit,Pan,Slide,Wheel};

#include "details.hpp"

template<class Derived>
struct Inspector {
 bool embedded=false,millimetres=true,travel=true;
 Field detail={};bool absolute=false;
 int orderFocus=TW_PATH_NUMBER;
 bool travelTab()const{return travel&&travelTabAvailable();}
 bool travelTabAvailable()const{return (tab==1||tab==2||tab==11||tab==20||tab==23||tab==7||tab==30);}
 int conflictA=-1,conflictB=-1;
 int count=2;
 TrackStatus st={};
 bool active=true,dirty=false,markers=true,visible=true;
 int width=1280,height=800,area=914,tab=6,side=0;
 int mx=0,my=0;
 Mode mode=Rest; Hit current={}; Field editing={};wstring text;
 std::vector<Hit> hits;
 wstring status=L"左右連動で編集中";
 Workshop *w(){return static_cast<Derived*>(this)->w();}
 void add(int x,int y,int dx,int dy,Action action,int idx=0,Field f={}){
  hits.push_back({{x,y,x+dx,y+dy},action,idx,f});
 }
 void button(HDC dc,int x,int y,int dx,int dy,const wstring &name,Action a,int idx=0,bool on=false,Field f={}){
  fill(dc,x,y,dx,dy,on?accent:box);label(dc,x,y,dx,dy,name,ink,14,DT_CENTER);add(x,y,dx,dy,a,idx,f);
 }
 void drawDetails(HDC dc,int x,const PanelInfo &data){
  Field f=entryLimits(detail);
  fill(dc,x,14,328,44,box);infoMark(dc,x+6,14,44);
  label(dc,x+37,14,175,44,tr(L"項目の詳細"),ink,19);
  button(dc,x+226,20,50,31,english?L"JA":L"EN",Language);
  button(dc,x+282,20,40,31,L"×",CloseDetail);
  int id=f.id;
  const wchar_t *scope=scopeTitle(tab);
  if(tab==30&&(id==TW_DROOP||id==TW_BUMP||id==TW_TRAVEL_AUTO))scope=L"選択中の軸";
  if(id==TW_PATH_NUMBER)scope=L"選択中の軸";
  if(id==TW_UPPER_NUMBER||id==TW_RETURN_INDEX)scope=L"選択中の支持輪";
  if(id==TW_DRIVE_NUMBER)scope=L"駆動輪";
  if(id==TW_IDLER_NUMBER)scope=L"主誘導輪";
  wstring name=tr(f.name);
  if(!millimetres&&f.scale==1000){f.scale=1;if(name.ends_with(L"mm"))name.pop_back();}
  label(dc,x,81,328,31,name,cyan,20);
  label(dc,x,119,328,23,wstring(tr(scope))+L"   /   "+tr(st.linked?L"左右連動":L"片側"),gray,14);
  if(std::wstring_view(scope)==L"選択中の軸")label(dc,x,145,328,22,tr(L"軸 ")+to_wstring(st.selected+1)+L" / "+to_wstring(st.roads),amber,14);
  line(dc,x,179,x+328,179,box);
  paragraph(dc,x,198,325,185,fieldHelp(id));
  int y=392;
  if(f.step){
   fill(dc,x,y,328,92,dark);
   auto value=workshopMixed(w(),id)?wstring(tr(L"混在")):numeric(get(w(),id)*f.scale);
   label(dc,x+12,y+5,303,24,tr(L"現在値  ")+value,cyan,15);
   label(dc,x+12,y+33,303,24,tr(L"入力範囲  ")+numeric(f.lo*f.scale)+L" – "+numeric(f.hi*f.scale),ink,14);
   label(dc,x+12,y+60,303,24,tr(L"± ボタンの刻み  ")+numeric(f.step*f.scale),ink,14);
  }
  if(auto reason=paused(w(),id,data))label(dc,x,y+104,328,29,tr(reason),amber,14);
  else if(id==TW_EVEN)label(dc,x,y+104,328,29,tr(L"均等配置は現在の軸数を固定します"),cyan,14);
  else if(workshopMixed(w(),id))label(dc,x,y+104,328,29,tr(L"数値入力で対象を同じ値に揃えます"),amber,14);
  else if(id==TW_HUB_MASS||id==TW_TRACK_SHARE)
   label(dc,x,y+104,328,29,massSummary(),cyan,14);
  else if(tab==30&&get(w(),TW_AS_ROAD)&&get(w(),TW_HEIGHT_MODE)==1)
   label(dc,x,y+104,328,29,travelSummary(data),cyan,14);
  label(dc,x,height-111,328,26,tr(L"詳細を閉じても編集内容は変わりません"),gray,14,DT_CENTER);
  button(dc,x,height-74,328,42,tr(L"編集に戻る"),CloseDetail,0,true);
 }
 wstring massSummary(){
  double base=get(w(),TW_HUB_MASS),share=get(w(),TW_TRACK_SHARE);
  return fmt(base,1)+L" kg × "+fmt(share,0)+L"% = "+fmt(base*share/100,1)+L" kg";
 }
 wstring travelSummary(const PanelInfo &data){
  auto number=[&](double n){return millimetres?fmt(n*1000,0):fmt(n,3);};
  return tr(L"伸び ")+number(data.drop)+L" + "+tr(L"縮み ")+number(data.compression)+L" = "+number(data.drop+data.compression)+(millimetres?L" mm":L" m");
 }
 void profile(HDC dc,int x){
  PanelWheel wheels[32]{};
  int n=workshopProfile(w(),wheels);
  fill(dc,x,76,328,99,dark);
  if(!n)return;
  double lo=1e6,hi=-lo,bottom=lo,top=hi;
  for(int i=0;i<n;i++){
   auto a=wheels[i];lo=std::min(lo,a.z-a.r);hi=std::max(hi,a.z+a.r);
   bottom=std::min(bottom,a.y-a.r);top=std::max(top,a.y+a.r);
  }
  double scale=std::min(310./std::max(.01,hi-lo),87./std::max(.01,top-bottom));
  line(dc,x+4,126,x+324,126,box);
  for(int i=0;i<n;i++){
   auto a=wheels[i];
   int X=x+164+int((a.z-(lo+hi)*.5)*scale),Y=126-int((a.y-(top+bottom)*.5)*scale);
   bool focus=i==st.selected;
   if(tab==19||tab==16||tab==17){
    int target=tab!=19?TW_UPPER_NUMBER:orderFocus;
    if(target==TW_DRIVE_NUMBER)focus=i==n-2;
    if(target==TW_IDLER_NUMBER)focus=i==n-1;
    if(target==TW_UPPER_NUMBER)focus=i==st.roads+int(get(w(),TW_RETURN_INDEX))-1;
   }
   int r=std::max(4,int(a.r*scale)),c=focus?amber:tab==19&&!a.order?0x646a70:i==n-2?cyan:gray;
   if((tab==30||tab==31||tab==7||tab==11)&&!a.role&&get(w(),TW_HEIGHT_MODE)==1){
    int colour=a.kg>.001?cyan:0xe78c46;
    fill(dc,X-3,168,7,4,colour);
    if(!focus)c=colour;else if(a.kg>.001)c=cyan;
   }
   if(i==conflictA||i==conflictB)c=0xff4545;
   auto brush=SelectObject(dc,GetStockObject(DC_BRUSH)),pen=SelectObject(dc,GetStockObject(DC_PEN));
   SetDCPenColor(dc,color(c));SetDCBrushColor(dc,color(focus?0x563929:0x2e3032));
   Ellipse(dc,X-r,Y-r,X+r+1,Y+r+1);SelectObject(dc,brush);SelectObject(dc,pen);
   wstring name=tab==19?to_wstring(a.order):i==n-2?tr(L"駆"):i==n-1?tr(L"誘"):a.role==2?tr(L"支"):a.role==1?tr(L"誘"):to_wstring(i+1);
   if(focus&&tab!=19)fill(dc,X-3,Y-r-4,7,3,amber);
   if(r>=7)label(dc,X-r,Y-8,2*r,16,name,c,11,DT_CENTER);
   if(embedded&&tab==19&&i>=n-2)add(X-r,Y-r,2*r+1,2*r+1,FocusOrder,i==n-2?TW_DRIVE_NUMBER:TW_IDLER_NUMBER);
   else add(X-r,Y-r,2*r+1,2*r+1,i>=n-2?Tab:i>=st.roads?ChooseReturn:ChooseWheel,
       i>=n-2?9+i-(n-2):i>=st.roads?i-st.roads+1:i);
  }
 }
 void notes(HDC dc,int x,int y,const PanelInfo &data){
  auto val=[&](int id){return get(w(),id);};
  auto length=[&](double v){return millimetres?fmt(v*1000,0)+L" mm":fmt(v,3)+L" m";};
  auto note=[&](const wstring &s,int c=gray){
   if(y+21<=height-115)label(dc,x,y,328,21,s,c,13,DT_CENTER);
   y+=22;
  };
  auto jump=[&](const wchar_t *s,int page){
   if(y+31<=height-115)button(dc,x,y+2,328,28,s,Tab,page);
   y+=34;
  };
  switch(tab){
  case 29:
   note(tr(L"移動する転輪  ")+to_wstring(data.movable)+tr(L" 軸  ロック  ")+to_wstring(data.locked),cyan);
   note(tr(L"＋Z は前  ＋Y は上  Shiftで方向を固定"));
   note(tr(L"ロック軸・誘導輪・支持輪・駆動輪は固定"));
   note(absolute?tr(L"移動先の中心座標を指定します"):tr(L"入力分を移動し、入力欄は0に戻ります"));
   break;
  case 30:
   if(val(TW_HEIGHT_MODE)!=1)note(tr(L"伸縮の指定には静止時の車高基準をオンに"),amber);
   else if(!val(TW_AS_ROAD))note(tr(L"選択中の軸は固定軸です。サスはありません"),amber);
   else{
    note(travelSummary(data),cyan);
    note(wstring(val(TW_HOLD_HEIGHT)==1?(val(TW_TRAVEL_AUTO)?tr(L"車高維持中・手動"):tr(L"車高維持中")):val(TW_TRAVEL_AUTO)?tr(L"手動"):val(TW_SPRING_HEIGHT)?tr(L"ばね基準"):tr(L"荷重基準"))+tr(L"    荷重 ")+fmt(data.load,1)+L" kg",cyan);
    note(tr(L"水色は推定接地、橙は荷重ゼロ"));
    note(tr(L"合計1500 mm以内、縮みは20 mm以上"));
   }
   break;
  case 32:note(tr(L"加速時に駆動力を重心の高さに近づけます"));break;
  case 31:
   note(tr(L"基準質量 × 履帯分担 ＝ この履帯の支持質量"));
   note(massSummary(),cyan);
   note(tr(L"残りはタイヤ負担。重心の自動取得は維持"));
   note(val(TW_HOLD_HEIGHT)==1?tr(L"荷重中心補正は各軸の支持力に反映"):tr(L"荷重中心補正は推定荷重と荷重基準の伸び用"));
   jump(tr(L"重心と質量"),6);break;
  case 0:
   if(y+31<=height-115&&(val(TW_EXTRA)>0||val(TW_GROUP)>1)){
    infoMark(dc,x,y,27);add(x,y,23,27,Details,0,controls[TW_EVEN]);
    button(dc,x+25,y,303,27,tr(L"組間を解除して全軸を等間隔にする"),Uniform);y+=30;
   }
   note(tr(L"組・自動調整は今回のみ。配置結果を保存"));break;
  case 1:case 2:
   if(!val(TW_AS_ROAD))note(tr(L"選択中の軸は固定軸です。サスはありません"),amber);
   else{
    note(tr(L"伸び ")+length(data.drop)+tr(L"   縮み ")+length(data.compression)+
      (val(TW_HEIGHT_MODE)==1?tr(L"    荷重 ")+fmt(data.load,1)+L" kg":L""),cyan);
    if(tab==2&&val(TW_AXLE_LOCK))note(tr(L"位置ロック中です"),amber);
    if(tab==1)jump(tr(L"段差を保って列移動  ›"),29);
    if(workshopPageSupported(w(),30))jump(tr(L"車高・伸縮"),30);
   }
   break;
  case 3:jump(tr(L"履帯の経路を選ぶ  ›"),28);jump(tr(L"たるみと張りを調整  ›"),22);break;
  case 4:
   if(!st.rollers){
    note(tr(L"支持輪列はオフです"));
    note(val(TW_UPPER_N)>0?tr(L"オンに戻すと ")+to_wstring(int(val(TW_UPPER_N)))+tr(L" 軸の配置を復元します"):tr(L"転輪に合わせて支持輪を作成できます"));
    if(data.upper)note(tr(L"個別に指定した支持軸は残ります"));
   }
   break;
  case 5:
   if(y+32<=height-115){
    button(dc,x,y,162,28,tr(L"駆動輪の寸法  ›"),Tab,9);
    button(dc,x+166,y,162,28,tr(L"誘導輪の寸法  ›"),Tab,10);
    y+=33;
   }
   if(val(TW_ROUTE_LEGACY)){
    if(y+31<=height-115){
     button(dc,x,y,328,28,wstring(tr(L"軸数を自動調整"))+(val(TW_SYNC)?L"   ON   ›":L"   OFF   ›"),Tab,0);
     y+=32;
    }
    note(tr(L"駆動軸を固定し、追従する列を並べ直します"));
   }else{
    note(tr(L"自由配置中は誘導輪のみが動きます"));jump(tr(L"配置方式と駆動位置  ›"),18);
   }
   break;
  case 6:{
   bool automatic=val(TW_AUTO_COM)!=0;
   note(tr(L"基準質量 × 履帯分担 ＝ この履帯の支持質量"));
   note(massSummary(),cyan);
   if(automatic){
    note(tr(L"取付点からの距離      参照点    ／    車両重心"));
    for(int i=0;i<3;i++)note(wstring(1,L"XYZ"[i])+L"      "+length(val(TW_HUB_X+i))+
       tr(L"    ／    ")+(st.mass>0?length(data.actual[i]):tr(L"取得不可")),ink);
    note(tr(L"手動で指定するには自動取得をオフにします"));
   }
   if(st.mass>0){
    double dist=0;
    for(int i=0;i<3;i++){double dx=val(TW_HUB_X+i)-data.actual[i];dist+=dx*dx;}
    note(tr(L"参照点と車両重心の差  ")+fmt(std::sqrt(dist)*1000,1)+L" mm",dist>2.5e-7?amber:gray);
   }
   break;
  }
  case 7:
   if(workshopPageSupported(w(),30))jump(tr(L"車高・伸縮"),30);
   if(val(TW_HOLD_HEIGHT)==1){
    note(tr(L"軸ごとの荷重を補正。硬さは全軸共通"),cyan);
    note(tr(L"重さや重心を変えたら再適用してください"));
    break;
   }
   note(data.overrides?tr(L"個別指定のある ")+to_wstring(data.overrides)+tr(L" 軸は軸別設定を優先"):tr(L"全転輪に共通の設定です"));break;
  case 8:note(tr(L"片側の軸負荷    ")+fmt(st.shaftLoad,4)+tr(L"    （")+to_wstring(data.roads+data.idlers+1)+tr(L" 軸）"),cyan);
   note(tr(L"回転保持率    ")+fmt(100-val(TW_ROLL_LOSS))+L" %");break;
  case 9:note(tr(L"固定軸です。直径を変えても速度換算は維持します"));break;
  case 10:note(tr(L"同軸の輪は同じ高さと直径で回転します"));break;
  case 11:
   if(!val(TW_AS_ROAD)){note(tr(L"選択中の軸は固定軸です。サスはありません"),amber);break;}
   if(val(TW_HOLD_HEIGHT)==1)note(tr(L"車高維持中は軸別のばね設定を休止"),cyan);
   note(val(TW_MOTION_BOGIE)?tr(L"同じ番号の隣接 2 軸がボギー。0 もペア対象"):tr(L"0 は独立。同じ番号の接地軸で荷重を分担"));break;
  case 21:{
   double belt=val(TW_BELT),bound=std::abs(data.offset)+data.span*.5;
   double excess=bound-belt*.5;
   note(tr(L"全幅 ")+length(data.span)+(excess>1e-6?tr(L"    端から ")+fmt(excess*1000,1)+tr(L" mm 突出"):tr(L"    履帯の内側")),excess>1e-6?amber:cyan);
   if(y+37>height-115)break;
   double scale=150/std::max({.01,bound,belt*.5}),edge=data.offset-data.span*.5;
   fill(dc,x,y,328,36,dark);
   int half=int(scale*belt*.5);
   fill(dc,x+164-half,y+27,2*half,4,cyan);
   for(int i=0;i<data.discs;i++){
    int a=x+164-int((edge+data.width[i])*scale);
    fill(dc,a,y+5,std::max(1,int(data.width[i]*scale)-1),19,
      tab==21&&i+1==int(val(TW_PICK_DISC))?amber:gray);
    edge+=data.width[i]+data.gap;
   }
   line(dc,x+164,y+1,x+164,y+34,box);y+=38;
   note(tr(L"← 車体側      水色は履帯幅      外側 →"));break;
  }
  case 12:jump(tr(L"転輪幅を変更  ›"),1);[[fallthrough]];
  case 13:case 14:note(tr(L"一括変更後も複輪の個別指定は残ります"));break;
  case 15:note(tr(L"支持輪列の全軸に適用します"));break;
  case 16:case 17:note(tr(L"側面図からも支持輪を選択できます"));break;
  case 18:note(tr(L"パイプの位置を保ち、ほかの輪を一緒に移動"));
   note(tr(L"追加した輪は側面図で選択して移動できます"));jump(tr(L"履帯の経路を選ぶ  ›"),28);break;
  case 19:note(tr(L"側面図から軸を選択。0 は経路外、番号順に一周"));
   jump(val(TW_ROUTE_MANUAL)?tr(L"手動経路"):tr(L"手動経路で有効  経路を選ぶ  ›"),28);break;
  case 20:
   note(tr(L"変更時は従来経路と軸数自動調整を解除"));
   if(val(TW_AS_ROAD))jump(tr(L"軸別の懸架と連動  ›"),11);
   else note(val(TW_AS_GUIDE)?tr(L"固定軸。地面と接触し、駆動負荷に加算"):tr(L"上側を支える固定軸。接地と駆動負荷はなし"));
   break;
  case 22:if(val(TW_HOLD_LENGTH))note(tr(L"履帯長を維持中。たるみは自動調整します"),cyan);
   note(tr(L"基準のたるみを張りの割合に応じて減らします"));jump(tr(L"履帯長と張力を設定  ›"),25);break;
  case 23:
   if(val(TW_SHOW_ARMS))note(tr(L"車体が回転するとアームや車軸が歪むことがあります"),amber);
   if(val(TW_MOTION_ARC))note(tr(L"軸 ")+to_wstring(st.selected+1)+tr(L"    可動域に合わせた実効半径 ")+length(data.radius));
   else note(val(TW_MOTION_BOGIE)?tr(L"同じグループの隣接 2 軸で 1 組。0 も自動ペア"):tr(L"圧縮方向は「軸別」で指定"));
   break;
  case 24:
   if(!workshopPort(w())){note(tr(L"この履帯には姿勢入力端子がありません"),amber);note(tr(L"新しい Drive Hub で使用できます"));}
   else note(tr(L"左右に同じコンポジットを接続。単位は m"));
   note(tr(L"数値 1   車高     ＋で車体を上げる"));note(tr(L"数値 2   ピッチ   ＋で前側を上げる"));
   note(tr(L"数値 3   ロール   ＋で右側を上げる"));note(tr(L"0 で中立  追従速度 0.30 m/s"));break;
  case 25:
   note(val(TW_HOLD_LENGTH)?tr(L"たるみを使い切ると主誘導輪が内側へ移動"):tr(L"「履帯長を維持」をオンにすると有効"));
   note(tr(L"Diagnostics  数値 32  推定張力（N）"));note(tr(L"オンオフ 13  引き込み不足"));
   note(tr(L"履帯長の維持は走行時の計算量が増えます"));break;
  case 26:
   note(tr(L"前後は加速・制動、横は旋回抵抗に影響します"));
   if(val(TW_SMALL_GRIP)==1)note(tr(L"旋回中は加速・制動で横滑りしやすくなります"),cyan);
   else if(val(TW_STOCK_DRIVE)==0&&val(TW_SMALL_GRIP)==0)note(tr(L"オンにすると純正寄せの駆動も有効"),amber);
   break;
  case 27:
   if(val(TW_SHOW_ARMS))note(tr(L"車体の回転時にアームや車軸が歪む場合があります"),amber);
   else note(tr(L"非表示でもサスペンションは動作します"));
   note(tr(L"2 分割は履板 1 枚につき 2 部品を使用します"));break;
  case 28:
   note(tr(L"従来  前後の車輪の間に転輪を並べる"));
   note(tr(L"自動外周  配置した輪の外側を通す"));
   note(tr(L"手動経路  通過順で指定した輪を結ぶ"));
   jump(tr(L"通過順を指定する  ›"),19);break;
  }
 }
 void drawPanel(HDC dc){
  int x=area+18,W=328;fill(dc,area,0,364,height,paper);
  label(dc,x,8,117,34,tr(L"履帯設計"),ink,21);
  if(active&&st.linked&&dirty){
   button(dc,x+120,10,115,29,tr(L"反対側を見る"),Side,1);
  }else{
  button(dc,x+120,10,30,29,tr(L"‹"),Side,-1);
  label(dc,x+152,10,51,29,to_wstring(side+1)+L"/"+to_wstring(count),ink,14,DT_CENTER);
  button(dc,x+205,10,30,29,tr(L"›"),Side,1);
  }
  if(active&&st.mate>=0)button(dc,x+238,10,embedded?61:90,29,st.linked?tr(L"左右連動"):tr(L"片側"),Pairing,0,st.linked);
  PanelInfo info{};
  workshopPanelInfo(w(),side,&info);
  if(active&&detail.id){hits.clear();fill(dc,area,0,364,height,paper);drawDetails(dc,x,info);return;}
  if(embedded){
   button(dc,x+302,10,26,29,tr(L"×"),Hide);
   button(dc,x+238,45,42,24,english?L"JA":L"EN",Language);
   button(dc,x+284,45,44,24,millimetres?L"mm":L"m",Units);
  }
  label(dc,x,43,embedded?235:W,26,tr(L"転輪 ")+to_wstring(info.roads)+tr(L"   誘導輪 ")+to_wstring(info.idlers)+
    tr(L"   支持輪 ")+to_wstring(info.upper)+tr(L"   履板 ")+to_wstring(st.links)+tr(L" 枚"),gray,14);
  if(!active){
   label(dc,x,200,W,31,tr(L"駆動輪をクリックして編集を開始"),ink);
   button(dc,x,244,W,36,tr(L"履帯を編集"),Open,0,true);
  }else{
   if(!workshopPageSupported(w(),tab))tab=5;
   if(tab>=15&&tab<=17&&!st.rollers)tab=4;
   if(!st.rollers&&orderFocus==TW_UPPER_NUMBER)orderFocus=TW_PATH_NUMBER;
   profile(dc,x);
   int cat=category(tab),y=258;
   auto nav=[&](const Nav *items,int n,int top,int selected){
    for(int i=0;i<n;i++){
     int a=i*W/n,b=(i+1)*W/n;
     int target=items[i].page;
     if(items==mainTabs&&target==8&&!workshopPageSupported(w(),8))target=26;
     if(!workshopPageSupported(w(),target)){
      fill(dc,x+a,top,b-a-2,28,dark);
      label(dc,x+a,top,b-a-2,28,tr(items[i].name),gray,14,DT_CENTER);
      continue;
     }
     button(dc,x+a,top,b-a-2,28,tr(items[i].name),Tab,target,items[i].page==selected);
    }
   };
   nav(mainTabs,7,186,mainTabs[cat].page);
   auto &group=groups[cat];
   if(group.size()>1)nav(group.data(),int(group.size()),220,parentPage(tab));
   else label(dc,x,220,W,28,tr(group[0].name),gray,14);
   if(parentPage(tab)==1||(parentPage(tab)==4&&st.rollers)){
    const Nav road[]={{1,tr(L"寸法")},{12,tr(L"全軸")},{13,tr(L"奇数")},{14,tr(L"偶数")}};
    const Nav upper[]={{4,tr(L"配置")},{15,tr(L"一括")},{16,tr(L"位置")},{17,tr(L"寸法")}};
    nav(parentPage(tab)==1?road:upper,4,y,tab);y+=35;
   }
   if(tab==2||tab==11||tab==20||tab==21||tab==19||tab==30){
    button(dc,x,y,46,28,tr(L"‹"),SelectRoad,-1);button(dc,x+282,y,46,28,tr(L"›"),SelectRoad,1);
    wstring role=get(w(),TW_AS_TOP)?tr(L"支持軸"):get(w(),TW_AS_GUIDE)?tr(L"誘導軸"):tr(L"転輪");
    wstring selected=role+L"  "+to_wstring(st.selected+1)+L"  /  "+to_wstring(st.roads);
    if(tab==19&&orderFocus!=TW_PATH_NUMBER)
     selected=orderFocus==TW_DRIVE_NUMBER?tr(L"駆動輪"):orderFocus==TW_IDLER_NUMBER?tr(L"主誘導輪"):
       tr(L"支持輪 ")+to_wstring(int(get(w(),TW_RETURN_INDEX)));
    label(dc,x+49,y,230,28,selected,amber,15,DT_CENTER);y+=35;
   }
   if(tab==29){
    label(dc,x,y,W,25,!info.movable?wstring(tr(L"動かせる転輪がありません")):tr(L"現在の中心  ")+wstring(L"Z ")+
      (millimetres?fmt(get(w(),TW_ROW_CENTER_Z)*1000,0):fmt(get(w(),TW_ROW_CENTER_Z),3))+
      L"   Y "+(millimetres?fmt(get(w(),TW_ROW_CENTER_Y)*1000,0):fmt(get(w(),TW_ROW_CENTER_Y),3))+
      (millimetres?L" mm":L" m"),cyan,15,DT_CENTER);
    y+=34;
    button(dc,x,y,162,31,tr(L"今の位置から移動"),PositionMode,0,!absolute);
    button(dc,x+166,y,162,31,tr(L"中心を指定"),PositionMode,1,absolute);
    y+=44;
   }
   auto rows=page(tab,w(),st,absolute);
   int reserve=tab==30?75:tab==19?60:tab==2?23:tab==1?55:tab==23?46:tab==21?84:
    tab==0?58:tab==6?69:tab==11?46:0;
   int step=std::min(50,(height-y-119-reserve)/std::max(1,int(rows.size())));
   if(tab==5)step=50;
   for(auto f:rows){
    double v=get(w(),f.id);
    bool mixed=workshopMixed(w(),f.id);
    bool off=paused(w(),f.id,info)!=nullptr;
    auto help=[&](int left,int h){
     infoMark(dc,left,y,h);
     add(left,y,23,h,Details,0,f);
    };
    if(!f.step){
     wstring title=tr(f.name);
     if(f.id==TW_EVEN&&get(w(),TW_GROUP)==1&&!get(w(),TW_EXTRA))title=tr(L"等間隔に整列");
     if(f.kind==Toggle&&f.id!=TW_HEIGHT_MODE&&f.id!=TW_SPRING_HEIGHT)title+=v?L"   ON":L"   OFF";
     if(f.kind==Cycle){
      static const wchar_t *styles[]={L"標準",L"すき間あり",L"2分割",L"標準",L"外側ハブ",L"内側ハブ"};
      title+=L"    ";title+=tr(styles[(f.id==TW_RIM_STYLE?3:0)+std::clamp(int(v),0,2)]);
     }
     bool first=tab==5&&(f.id==TW_EXTEND_FRONT||f.id==TW_ROAD_FOLLOW);
     bool last=tab==5&&(f.id==TW_EXTEND_REAR||f.id==TW_UPPER_FOLLOW);
     if(f.id==TW_EXTEND_FRONT)title=tr(L"前方に伸ばす  ＋Z");
     if(f.id==TW_EXTEND_REAR)title=tr(L"後方に伸ばす  −Z");
     int left=x+(last?166:0),h=std::min(31,step-3),bw=(first||last?162:W)-25;
     help(left,h);
     if(off){
      fill(dc,left+25,y,bw,h,dark);label(dc,left+25,y,bw,h,title,gray,14,DT_CENTER);
      add(left+25,y,bw,h,Unavailable,0,f);
     }else button(dc,left+25,y,bw,h,title,Button,0,(f.kind==Choice||f.kind==Toggle)&&v,f);
     if(first)continue;
     if(tab==5){y+=38;continue;}
    }else{
     int h=std::min(26,step-12);
     help(x,h);
     wstring name=tr(f.name);
     bool metres=!millimetres&&f.scale==1000;
     if(metres){f.scale=1;if(name.size()>2&&name.substr(name.size()-2)==L"mm")name.pop_back();}
     label(dc,x+25,y,154,h,name,off?gray:tab==19&&f.id==orderFocus?amber:ink,14);
     if(!off&&!mixed){
     button(dc,x+181,y,28,h,tr(L"−"),Minus,0,false,f);
     button(dc,x+300,y,28,h,L"+",Plus,0,false,f);
     }else{
      label(dc,x+181,y,28,h,L"−",gray,14,DT_CENTER);label(dc,x+300,y,28,h,L"+",gray,14,DT_CENTER);
      add(x+181,y,28,h,Unavailable,0,f);add(x+300,y,28,h,Unavailable,0,f);
     }
     bool typing=editing.id==f.id;fill(dc,x+211,y,87,h,typing?accent:dark);
     auto value=mixed?tr(L"混在"):fmt(v*f.scale,f.id==TW_DRIVE_LOAD_SCALE?4:metres?3:f.scale==1000||f.step>=1?0:2);
     label(dc,x+211,y,87,h,typing?text+L"|":value,off?gray:ink,14,DT_CENTER);
     add(x+211,y,87,h,off?Unavailable:Value,0,f);
     if(!off&&!mixed&&f.kind==Number&&f.hi>f.lo){
      int dy=y+step-7;
      int bar=int(322*std::clamp((v-f.lo)/(f.hi-f.lo),0.,1.));
      fill(dc,x,dy,W,3,box);fill(dc,x,dy,bar,3,accent);fill(dc,x+bar,dy-3,6,9,cyan);
      add(x,dy-5,W,12,Dial,0,f);
     }else if(off||mixed){
      fill(dc,x,y+step-7,W,2,box);add(x,y+step-12,W,12,Unavailable,0,f);
     }
    }
    y+=step;
   }
   notes(dc,x,y,info);

  }
  int issue=workshopIssue(w());
  wstring message=issue>0?tr(L"通過順 ")+to_wstring(issue)+tr(L" が重複しています"):
   issue==-1?tr(L"重心を取得できません。荷重で自動を解除"):
   issue==-2?tr(L"駆動輪の通過順を 1〜99 で指定"):
   issue==-3?tr(L"通過順に駆動輪以外の軸も指定"):tr(status.c_str());
  if(embedded&&editing.id)message=status;
  else if(issue&&active&&embedded)add(x,height-114,W,30,Tab,issue==-1?6:19);
  else if(!issue&&active&&(status==L"編集中"||status.find(L"仮編集中")==0||status==L"ひとつ戻しました")&&info.warning){
   message=info.warning&1?tr(L"転輪の下端が不揃いです。一部が浮きます"):
    info.warning&2?tr(L"重心を支える前後の接地点が不足しています"):
    info.warning&4?tr(L"重心が左右の接地幅を外れています"):
    info.warning&8?tr(L"ストローク不足。車高・伸縮を確認"):
    info.warning&16?tr(L"駆動輪か誘導輪が先に接地します"):tr(L"重心 Z が転輪列の外です。転倒に注意");
  }
  line(dc,x,height-114,x+W,height-114,box);
  label(dc,x,height-110,W,24,message,dirty||issue||info.warning?amber:cyan,14);
  if(embedded&&editing.id){
   button(dc,x,height-81,150,32,tr(L"入力を中止"),StopEntry);
   button(dc,x+154,height-81,174,32,tr(L"入力を確定"),AcceptEntry,0,true);
  }else{
  button(dc,x,height-81,72,32,tr(L"1手戻す"),Undo);button(dc,x+76,height-81,72,32,tr(L"仮編集破棄"),Cancel);
  if(active&&!issue)button(dc,x+152,height-81,176,32,st.linked?tr(L"左右に適用"):tr(L"片側に適用"),Apply,0,true);
  else label(dc,x+152,height-81,176,32,tr(L"適用"),gray,14,DT_CENTER);
  }
  label(dc,x,height-44,140,34,st.mass>0?tr(L"車体 ")+fmt(st.mass,1)+L" kg":tr(L"重心取得不可"),gray,14);
  if(embedded&&travelTabAvailable())button(dc,x+142,height-42,86,30,tr(L"可動域"),Travel,0,travel);
  button(dc,x+232,height-42,96,30,tr(L"重心表示"),Markers,0,markers);
 }
};
}
