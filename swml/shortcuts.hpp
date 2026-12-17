#pragma once
#include <windows.h>
#include <array>
#include <string>
#include <charconv>
#include "editor_service.h"

namespace twkeys {
enum Slot {Panel,PanelAlt,Axis,Undo,UndoAlt,Apply,Cancel,Count};
enum {Ctrl=256,Shift=512,Alt=1024};
using Map=std::array<int,Count>;
inline constexpr Map defaults={VK_F7,VK_F6,VK_F8,Ctrl+'Z',Alt+'Z',VK_RETURN,VK_ESCAPE};
inline constexpr const char *ids[]={"panel","panel_alt","axis","undo","undo_alt","apply","cancel"};
inline Map bindings=defaults;
inline int parse(std::string s){
 if(s.empty()||s.size()>95)return -1;
 for(char &c:s)if(c>='a'&&c<='z')c-=32;
 if(s=="NONE")return 0;
 int key=0,mods=0;
 for(size_t i=0;;){
  auto end=s.find('+',i);auto t=s.substr(i,end-i);
  int m=t=="CTRL"?Ctrl:t=="ALT"?Alt:t=="SHIFT"?Shift:0;
  if(m){if(mods&m)return -1;mods|=m;}
  else{
   if(key)return -1;
   if(t.size()==1&&((t[0]>='A'&&t[0]<='Z')||(t[0]>='0'&&t[0]<='9')))key=t[0];
   else if(t.size()>1&&t[0]=='F'){
    int n=0;auto last=t.data()+t.size();
    auto res=std::from_chars(t.data()+1,last,n);
    if(res.ec!=std::errc()||res.ptr!=last||n<1||n>24)return -1;
    key=VK_F1+n-1;
   }else if(t.size()==4&&t.substr(0,3)=="NUM"&&t[3]>='0'&&t[3]<='9')key=VK_NUMPAD0+t[3]-'0';
   else{
    static constexpr struct {const char *name;int code;} named[]={
     {"ESCAPE",VK_ESCAPE},{"ENTER",VK_RETURN},{"BACKSPACE",VK_BACK},{"TAB",VK_TAB},{"SPACE",VK_SPACE},
     {"PAGEUP",VK_PRIOR},{"PAGEDOWN",VK_NEXT},{"HOME",VK_HOME},{"END",VK_END},{"INSERT",VK_INSERT},
     {"DELETE",VK_DELETE},{"LEFT",VK_LEFT},{"RIGHT",VK_RIGHT},{"UP",VK_UP},{"DOWN",VK_DOWN},
     {"PAUSE",VK_PAUSE},{"CAPSLOCK",VK_CAPITAL},{"PRINTSCREEN",VK_SNAPSHOT},{"MENU",VK_APPS},
     {"NUMMULTIPLY",VK_MULTIPLY},{"NUMPLUS",VK_ADD},{"NUMMINUS",VK_SUBTRACT},{"NUMDECIMAL",VK_DECIMAL},
     {"NUMDIVIDE",VK_DIVIDE},{"NUMLOCK",VK_NUMLOCK},{"SCROLLLOCK",VK_SCROLL},{"PLUS",VK_OEM_PLUS},
     {"MINUS",VK_OEM_MINUS},{"COMMA",VK_OEM_COMMA},{"PERIOD",VK_OEM_PERIOD},{"SEMICOLON",VK_OEM_1},
     {"SLASH",VK_OEM_2},{"GRAVE",VK_OEM_3},{"LBRACKET",VK_OEM_4},{"BACKSLASH",VK_OEM_5},
     {"RBRACKET",VK_OEM_6},{"APOSTROPHE",VK_OEM_7}};
    for(auto &p:named)if(t==p.name){key=p.code;break;}
    if(!key)return -1;
   }
  }
  if(end==std::string::npos)break;
  i=end+1;
 }
 if(!key||(key==VK_F4&&(mods&(Ctrl|Alt)))||(key==VK_TAB&&(mods&Alt))||
    (key==VK_RETURN&&(mods&Alt))||(key=='T'&&mods==Alt))return -1;
 return key|mods;
}
inline bool valid(const Map &keys){
 for(int i=0;i<Count;i++){
  if(keys[i]<0)return false;
  for(int j=0;j<i;j++)if(keys[i]&&keys[i]==keys[j])return false;
 }
 return true;
}
inline bool load(const swml_api_v4 *v4,swml_mod *mod){
 bindings=defaults;
 if(!(v4->capabilities()&SWML_V4_CAP_SETTINGS)||!v4->setting_get)return true;
 Map next{};next.fill(-1);
 for(int i=0;i<Count;i++){
  const auto disabled=std::string("none_")+ids[i];
  char flag[8]{};uint32_t len=0;
  if(v4->setting_get(mod,disabled.c_str(),flag,sizeof(flag),&len)==SWML_OK){
   if(len==5&&!memcmp(flag,"true",5)){next[i]=0;continue;}
   if(len!=6||memcmp(flag,"false",6))continue;
  }
  // SWML validates the chord grammar. Its JSON representation is an ASCII string.
  char raw[128]{};uint32_t needed=0;
  if(v4->setting_get(mod,ids[i],raw,sizeof(raw),&needed)!=SWML_OK||needed<3||needed>sizeof(raw)
     ||raw[0]!='"'||raw[needed-2]!='"'||raw[needed-1]!=0)continue;
  next[i]=parse(std::string(raw+1,needed-3));
 }
 if(!valid(next)){
  // Invalid active chords fall back, but never reactivate an unbound slot.
  for(int i=0;i<Count;i++)if(!next[i])bindings[i]=0;
  return false;
 }
 bindings=next;return true;
}
inline bool numeric(int vk){
 return (vk>='0'&&vk<='9')||(vk>=VK_NUMPAD0&&vk<=VK_NUMPAD9)||vk==VK_DECIMAL||vk==VK_OEM_MINUS||
  vk==VK_OEM_PERIOD||vk==VK_BACK||vk==VK_DELETE||vk==VK_SUBTRACT;
}
enum { AxisToggle=100 };
inline int resolve(const TwStatus &s,int key,bool alt,bool shift,bool ctrl){
 if(key<=0||key>=256)return 0;
 if(s.panel&&s.typing){
  if(key==VK_ESCAPE)return TW_ESCAPE;
  if(key==VK_RETURN)return TW_ENTER;
  if(numeric(key))return TW_CHAR;
 }
 if(s.panel&&s.dragging&&key==VK_ESCAPE)return TW_ESCAPE;
 const int c=key|(alt?Alt:0)|(shift?Shift:0)|(ctrl?Ctrl:0);
 if(c==bindings[Panel]||c==bindings[PanelAlt])return TW_TOGGLE;
 // A hidden unfinished draft keeps its edit commands, as on macOS.
 if((!s.panel&&!(s.editing&&s.dirty))||s.typing)return 0;
 if(s.panel&&c==bindings[Axis])return AxisToggle;
 if(c==bindings[Undo]||c==bindings[UndoAlt])return TW_UNDO;
 if(c==bindings[Apply])return TW_ENTER;
 if(c==bindings[Cancel])return TW_ESCAPE;
 return 0;
}
}
