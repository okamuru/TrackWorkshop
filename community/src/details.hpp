#pragma once
// Included in namespace tw after the panel drawing helpers.
// The detail view is drawn inside the existing workbench panel. It replaces
// all underlying hit targets so reading help cannot apply a draft.
static const wchar_t *fieldHelp(int id){
 switch(id){
 #include "field_help.inc"
 default:return L"";
 }
}
static void paragraph(HDC dc,int x,int y,int w,int h,const wstring &text){
 auto font=CreateFontW(-16,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,uiFont(dc));
 auto prev=SelectObject(dc,font);SetTextColor(dc,color(ink));SetBkMode(dc,TRANSPARENT);
 RECT r{x,y,x+w,y+h};
 DrawTextW(dc,text.c_str(),-1,&r,DT_WORDBREAK|DT_NOPREFIX);
 SelectObject(dc,prev);DeleteObject(font);
}
static const wchar_t *paused(Workshop *w,int id,const PanelInfo &data){
 switch(id){
 case TW_AXLE_REMOVE:case TW_WHEEL_Y:case TW_WHEEL_Z:case TW_LANE:
  if(get(w,TW_AXLE_LOCK))return L"位置ロック中です";
  break;
 case TW_ROW_SHIFT_Y:case TW_ROW_SHIFT_Z:case TW_ROW_CENTER_Y:case TW_ROW_CENTER_Z:
  if(!data.movable)return L"動かせる転輪がありません";
  break;
 case TW_DRIVE_REL_Z:case TW_DRIVE_REL_Y:case TW_FLIP_Z:case TW_TRIANGLE:
 case TW_EXTEND_FRONT:case TW_EXTEND_REAR:case TW_ROW_COUNT:
  if(data.locked)return L"先に位置ロックを解除してください";
  break;
 case TW_HEIGHT_MODE:case TW_AXLE_SPRING:
  if(get(w,TW_HOLD_HEIGHT)==1)return L"車高維持中は変更できません";
  break;
 case TW_DISC_GAP:case TW_IDLER_GAP:case TW_RETURN_GAP:
  if(get(w,id==TW_DISC_GAP?TW_DISC_COUNT:id==TW_IDLER_GAP?TW_IDLER_COUNT:TW_RETURN_DISCS)<2)
   return L"同軸の輪が2枚以上で有効";
  break;
 case TW_TAKE_UP:case TW_TAKE_RATE:
  if(!get(w,TW_HOLD_LENGTH))return L"履帯長の維持をオンにすると有効";
  break;
 }
 return nullptr;
}
static const wchar_t *scopeTitle(int page){
 switch(page){
 case 1:case 12:return L"転輪列の全軸";
 case 13:return L"転輪列の奇数軸";
 case 14:return L"転輪列の偶数軸";
 case 4:case 15:return L"支持輪列";
 case 16:case 17:return L"選択中の支持輪";
 case 2:case 11:case 20:case 21:return L"選択中の軸";
 case 29:return L"ロックされていない転輪";
 case 9:return L"駆動輪";
 case 10:return L"主誘導輪";
 case 0:return L"転輪列";
 default:return L"編集対象の履帯";
 }
}
static wstring numeric(double v){
 wchar_t b[48];swprintf(b,48,L"%.7g",v);return b;
}
static void infoMark(HDC dc,int x,int y,int h){
 int cx=x+11,cy=y+h/2;
 auto b=SelectObject(dc,GetStockObject(DC_BRUSH)),p=SelectObject(dc,GetStockObject(DC_PEN));
 SetDCPenColor(dc,color(0x68b8cd));SetDCBrushColor(dc,color(0x193540));
 Ellipse(dc,cx-8,cy-8,cx+9,cy+9);
 SelectObject(dc,b);SelectObject(dc,p);
 fill(dc,cx-1,cy-5,2,2,cyan);fill(dc,cx-1,cy-1,2,6,cyan);
}
