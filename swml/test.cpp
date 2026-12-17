#define NOMINMAX
#include <windows.h>
#include "editor_service.h"
#include "practice.h"
#include <GL/gl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <vector>
#include <thread>
#include <cassert>

using Bytes=std::vector<unsigned char>;
struct swml_mod {};
namespace fs=std::filesystem;
const TwEditorService *service=nullptr;
swml_ui_callback screen=nullptr,fileView=nullptr;
swml_callback shortcut=nullptr;
swml_ui_handle owner=0;
bool shown=false;
int calls=0;
Bytes expected[2];
Bytes read(const fs::path &file){
 std::ifstream f(file,std::ios::binary);assert(f);return Bytes(std::istreambuf_iterator<char>(f),{});
}
void ui(unsigned kind,uint64_t root,uint64_t element=0){
 swml_ui_event e{sizeof(e),kind,55,root,element};screen(&e,nullptr);
}
void altT(){
 swml_action_event k{sizeof(k),SWML_INPUT_PRESS,'T',SWML_KEY_ALT,1,1};
 swml_event e{sizeof(e),SWML_LANE_GAME,0,"","","",0};e.data=&k;e.data_size=sizeof(k);shortcut(&e,nullptr);
}
uint64_t accept(void*,uint64_t v,uint64_t rev,const CompiledTrack *b,int n){
 assert(v==93&&rev==17&&n==2);
 for(int i=0;i<2;i++)assert(b[i].id==uint64_t(7+i)&&Bytes(b[i].bytes,b[i].bytes+b[i].size)==expected[i]);
 TwStatus status{};assert(!service->status(service->session(),&status));
 return ++calls==1?0:18;
}
swml_present_cb display=nullptr;
static void testPresent(const TwPanel &panel){
 auto window=CreateWindowExW(0,L"STATIC",L"TW test",WS_POPUP,0,0,1600,900,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
 assert(window&&display);
 auto dc=GetDC(window);
 PIXELFORMATDESCRIPTOR pfd{};pfd.nSize=sizeof(pfd);pfd.nVersion=1;
 pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
 pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;
 int fmt=ChoosePixelFormat(dc,&pfd);assert(fmt&&SetPixelFormat(dc,fmt,&pfd));
 auto gl=wglCreateContext(dc);assert(gl&&wglMakeCurrent(dc,gl));
 printf("WGL %s\n",glGetString(GL_VERSION));
 glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
 glPixelStorei(GL_UNPACK_SKIP_ROWS,2);glEnable(GL_SCISSOR_TEST);glScissor(0,0,1,1);
 display(dc,nullptr);
 GLint skip=-1;glGetIntegerv(GL_UNPACK_SKIP_ROWS,&skip);
 assert(skip==2&&glIsEnabled(GL_SCISSOR_TEST));
 unsigned char pixel[4]{};
 glReadPixels(panel.x+10,899-panel.y-10,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
 uint32_t ref=panel.pixels[10+10*panel.textureWidth];
 printf("panel RGB=%02x%02x%02x expected=%06x\n",pixel[0],pixel[1],pixel[2],ref&0xffffff);
 fflush(stdout);
 assert((ref&0xffffff)==uint32_t((pixel[0]<<16)|(pixel[1]<<8)|pixel[2])&&glGetError()==GL_NO_ERROR);
 assert(wglMakeCurrent(nullptr,nullptr)&&wglDeleteContext(gl));
 ReleaseDC(window,dc);DestroyWindow(window);
 puts("PASS SWML mock: real WGL panel readback and restored GL state");
}
static bool custom=false,duplicate=false,none=false,missing=false;
static int writes=0;
static std::string lastStatus;
int main(int argc,char **argv){
 none=argc>1&&!strcmp(argv[1],"none");
 missing=argc>1&&!strcmp(argv[1],"missing");
 custom=argc>1&&!strcmp(argv[1],"custom");
 duplicate=argc>1&&!strcmp(argv[1],"duplicate");
 auto lib=LoadLibraryW(L"..\\mods\\track_workshop\\TrackWorkshop.dll");assert(lib);
 auto entry=GetProcAddress(lib,SWML_MOD_INIT_NAME);assert(entry);
 swml_mod_init_fn init;std::memcpy(&init,&entry,sizeof(init));
 swml_api a{};swml_api_v2 v2{};swml_api_v3 v3{};swml_api_v4 v4{};swml_mod mod{};
 a.size=sizeof(a);a.version=4;a.log=[](swml_mod*,const char*){};
 a.on_present=[](swml_mod*,swml_present_cb cb,void*){display=cb;};a.v2=&v2;a.v3=&v3;a.v4=&v4;
 v2.size=sizeof(v2);v3.size=sizeof(v3);v4.size=sizeof(v4);v2.version=v3.version=v4.version=1;
 v2.capabilities=[]()->uint64_t{return SWML_CAP_SERVICES;};
 v3.capabilities=[]()->uint64_t{return SWML_V3_CAP_NATIVE_UI;};
 v4.capabilities=[]()->uint64_t{return SWML_V4_CAP_INPUT|SWML_V4_CAP_SETTINGS;};
 a.set_status=[](swml_mod*,const char *s){lastStatus=s;};
 v4.setting_get=[](swml_mod*,const char *id,char *out,uint32_t cap,uint32_t *needed)->int{
  if(!strcmp(id,"english")){
   const char *flag=custom?"true":"false";
   *needed=uint32_t(strlen(flag)+1);assert(cap>=*needed);memcpy(out,flag,*needed);return SWML_OK;
  }
  if(missing&&!strcmp(id,"axis"))return -1;
  const char *keys[]={"panel","panel_alt","axis","undo","undo_alt","apply","cancel"};
  const char *base[]={"F7","F6","F8","Ctrl+Z","Alt+Z","Enter","Escape"};
  const char *changed[]={"Ctrl+T","None","F10","Ctrl+Shift+Y","None","Ctrl+K","F9"};
  for(int i=0;i<7;i++)if(std::string("none_")+keys[i]==id){
   const char *flag=((none&&i%2==0)||(missing&&i==5))?"true":"false";
   *needed=uint32_t(strlen(flag)+1);assert(cap>=*needed);
   memcpy(out,flag,*needed);return SWML_OK;
  }
  for(int i=0;i<7;i++)if(!strcmp(keys[i],id)){
   std::string result=std::string("\"")+(none?(i%2?"nOnE":base[i]):custom?changed[i]:duplicate&&i==1?"F7":base[i])+"\"";
   *needed=uint32_t(result.size()+1);assert(cap>=*needed);
   memcpy(out,result.c_str(),*needed);return SWML_OK;
  }
  return -1;
 };
 v4.setting_set=[](swml_mod*,const char *id,const char *value)->int{
  assert(!strcmp(id,"english")&&!strcmp(value,writes?"true":"false"));++writes;return SWML_OK;
 };
 v2.service_publish=[](swml_mod*,const char *name,const swml_service_header *h)->int{
  assert(!strcmp(name,TW_SERVICE_NAME)&&h->size==sizeof(TwEditorService)&&h->version==1);
  service=reinterpret_cast<const TwEditorService*>(h);return SWML_OK;
 };
 v3.ui_enable=[](swml_mod*)->int{return SWML_OK;};
 v3.ui_watch=[](swml_mod*,const char *s,swml_ui_callback cb,void*,swml_handle *handle)->int{
  if(!strcmp(s,"c_ui_vehicle_editor_interface")){screen=cb;*handle=55;}
  else {if(!strcmp(s,"c_ui_vehicle_editor_save_vehicle_view"))fileView=cb;*handle=57;}
  return SWML_OK;
 };
 v3.ui_unwatch=[](swml_mod*,swml_handle)->int{return SWML_OK;};
 v3.ui_inspect=[](swml_mod*,swml_ui_handle r,swml_ui_info*)->int{owner=r;return SWML_OK;};
 v3.ui_create=[](swml_mod*,swml_ui_handle r,const swml_ui_desc *d,swml_ui_handle *h)->int{
  assert(r==owner);*h=d->kind==SWML_UI_BUTTON?21:22;return SWML_OK;
 };
 v3.ui_set_visible=[](swml_mod*,swml_ui_handle h,int visible)->int{assert(h==22);shown=visible;return SWML_OK;};
 v4.action_register=[](swml_mod*,const swml_action_desc *d,swml_callback c,void*,swml_handle*)->int{
  assert(d->key=='T'&&d->modifiers==SWML_KEY_ALT);shortcut=c;return SWML_OK;
 };
 a.size=SWML_API_V1_SIZE;assert(!init(&a,&mod));a.size=sizeof(a);assert(init(&a,&mod));
 assert(fileView&&service&&!service->session());ui(SWML_UI_MOUNT,10);
 uint64_t id=service->session();assert(id);
 ui(SWML_UI_CLICK,10,21);assert(shown);
 if(none){assert(!shortcut);ui(SWML_UI_CLICK,10,21);}else altT();ui(SWML_UI_UPDATE,10);assert(!shown);
 puts("PASS SWML mock: short ABI refused, editor mounted, native button and Alt+T");
 TrackInput tracks[2]={};Bytes src[2];
 for(int i=0;i<2;i++){
  src[i]=read(i?"practice-right.bin":"practice-left.bin");
  expected[i]=read(i?"drag-right.bin":"drag-left.bin");
  auto &p=tracks[i];p.id=7+i;p.mirror=i;p.position[0]=i?4:-4;p.position[2]=-10;
  p.rotation[0]=p.rotation[4]=p.rotation[8]=1;p.bin=src[i].data();p.size=int(src[i].size());
 }
 TwFrame f={93,17,1,&sampleBody,1,{0,0,0,.08,0,.6,0,0,.2,0,0,0,-.12,0,0,1.09},0,0,1600,900,0,0};
 assert(service->update(id,&f,tracks,2)==TW_USED);
 auto event=[&](int kind,double x=0,double y=0,int alt=0){
  TwInput p{93,17,1,kind,alt,1,0,x,y};return service->input(id,&p,accept,nullptr);
 };
 auto verify=[&](double h){
  std::vector<double> y[2];
  assert(service->parts(id,[](void *s,const TwPart *p){
   static_cast<std::vector<double>*>(s)[p->track-7].push_back(p->vehicleTransform[13]);
  },y)>0);
  for(auto &side:y)assert(side.size()>8&&std::abs(side[2]-h)<1e-7);
 };
 using WindowInput=int(*)(uint64_t,UINT,WPARAM,LPARAM,int,int,int,TwAccept,void*);
 auto sym=GetProcAddress(lib,"twWorkbenchMessage");assert(sym);
 WindowInput input;memcpy(&input,&sym,sizeof(input));
 auto mouse=[&](UINT msg,int x,int y,bool alt=false,bool shift=false){
  return input(id,msg,0,MAKELPARAM(x,y),alt,shift,false,accept,nullptr);
 };
 auto key=[&](WPARAM vk){return input(id,WM_KEYDOWN,vk,0,false,false,false,accept,nullptr);};
 assert((lastStatus=="OK")==!(duplicate||missing));
 if(missing){
  assert(key(VK_F7)==TW_USED&&key(VK_RETURN)==TW_SKIP);
  puts("PASS missing setting does not reactivate disabled Apply");
  ui(SWML_UI_UNMOUNT,10);FreeLibrary(lib);return 0;
 }
 if(none){
  for(int vk:{VK_F7,VK_F6,VK_F8,VK_ESCAPE,VK_RETURN})assert(key(vk)==TW_SKIP);
  assert(mouse(WM_LBUTTONDOWN,304,450,true)==TW_USED&&mouse(WM_LBUTTONUP,304,450)==TW_USED);
  TwStatus st{};assert(service->status(id,&st)&&st.panel);
  for(int vk:{VK_F7,VK_F6,VK_F8,VK_ESCAPE,VK_RETURN})assert(key(vk)==TW_SKIP);
  assert(input(id,WM_KEYDOWN,'Z',0,false,false,true,accept,nullptr)==TW_SKIP);
  assert(input(id,WM_SYSKEYDOWN,'Z',0,true,false,false,accept,nullptr)==TW_SKIP);
  puts("PASS None: all seven off, no Alt+T registration, mouse access preserved");
  ui(SWML_UI_UNMOUNT,10);FreeLibrary(lib);return 0;
 }
 if(custom){
  assert(key(VK_F7)==TW_SKIP&&key(VK_F6)==TW_SKIP&&key('T')==TW_SKIP);
  assert(input(id,WM_KEYDOWN,'T',0,false,false,true,accept,nullptr)==TW_USED);
  assert(input(id,WM_KEYDOWN,'T',1LL<<30,false,false,true,accept,nullptr)==TW_USED);
  assert(input(id,WM_KEYUP,'T',0,false,false,false,accept,nullptr)==TW_USED);
  TwStatus st{};assert(service->status(id,&st)&&st.panel);
  TwPanel view{};assert(service->panel(id,&view));
  for(int k=0;k<2;k++){
   assert(mouse(WM_LBUTTONDOWN,view.x+275,view.y+55)==TW_USED);
   assert(mouse(WM_LBUTTONUP,view.x+275,view.y+55)==TW_USED);
   assert(writes==k+1&&service->status(id,&st)&&st.panel&&!st.dirty);
  }
  puts("PASS English SWML preference, JA/EN persistence, no draft changes");
  assert(key(VK_F8)==TW_SKIP&&key(VK_F10)==TW_USED);
  assert(key(VK_RETURN)==TW_SKIP&&key(VK_ESCAPE)==TW_SKIP);
  assert(key(VK_F9)==TW_USED&&service->status(id,&st)&&!st.editing);
  assert(input(id,WM_KEYDOWN,'T',0,false,false,true,accept,nullptr)==TW_USED&&service->status(id,&st)&&!st.panel);
  puts("PASS SWML remap: Ctrl+T, no repeat, no F7 or F6, F10 axis, F9 close, stock Enter passed through");
  ui(SWML_UI_UNMOUNT,10);FreeLibrary(lib);return 0;
 }
 if(duplicate)puts("PASS SWML duplicate binding -> defaults and status warning");
 assert(key(VK_F7)==TW_USED);
 assert(mouse(WM_RBUTTONDOWN,640,320)==TW_SKIP&&mouse(WM_MBUTTONDOWN,640,320)==TW_SKIP);
 assert(mouse(WM_MOUSEMOVE,640,320)==TW_SKIP&&mouse(WM_MOUSEWHEEL,640,320)==TW_SKIP);
 assert(key(VK_F6)==TW_USED);
 puts("PASS Win32 routing: F7/F6, right/middle/wheel/idle moves passed through");
 auto drag=[&](){
  assert(mouse(WM_LBUTTONDOWN,304,450,true)==TW_USED&&mouse(WM_LBUTTONUP,304,450)==TW_USED);
  assert(mouse(WM_LBUTTONDOWN,648,585)==TW_USED);
  assert(mouse(WM_MOUSEMOVE,650,558,false,true)==TW_USED);
  assert(mouse(WM_LBUTTONUP,650,558)==TW_USED);verify(-.4);
 };
 drag();TwPanel panel{};ScreenGuides guides{};
 assert(service->panel(id,&panel)&&service->guides(id,&guides));
 testPresent(panel);
 assert(key(VK_F7)==TW_USED);
 TwStatus hidden{};assert(service->status(id,&hidden)&&!hidden.panel&&hidden.dirty);
 assert(!service->guides(id,&guides)&&!service->panel(id,&panel));verify(-.4);
 assert(mouse(WM_LBUTTONDOWN,648,585)==TW_SKIP);
 assert(input(id,WM_KEYDOWN,'Z',0,true,false,false,accept,nullptr)==TW_USED);verify(-.5);
 assert(service->status(id,&hidden)&&!hidden.editing&&!hidden.panel&&!hidden.dirty);
 assert(key(VK_RETURN)==TW_SKIP&&key(VK_ESCAPE)==TW_SKIP);
 assert(mouse(WM_LBUTTONDOWN,648,585,true)==TW_USED&&mouse(WM_LBUTTONUP,648,585)==TW_USED);
 assert(service->status(id,&hidden)&&hidden.panel&&hidden.editing);
 assert(key(VK_F7)==TW_USED);drag();
 puts("PASS hidden draft, Alt+Z, unmodified click passthrough and Alt wheel reopen");
 assert(key(VK_ESCAPE)==TW_USED);verify(-.5);drag();
 assert(event(TW_ENTER)==TW_REJECTED);verify(-.4);
 assert(event(TW_ENTER)==TW_APPLIED&&calls==2);assert(event(TW_ENTER)==TW_STALE);
 puts("PASS SWML mock: 0.100 m linked drag, Esc, retry, both BINs match the Windows editor");
 std::thread other([&](){assert(service->update(id,&f,tracks,2)==TW_STALE);});other.join();
 altT();ui(SWML_UI_UNMOUNT,10);assert(!service->session());ui(SWML_UI_MOUNT,11);
 ui(SWML_UI_UPDATE,11);assert(!shown);assert(service->session()!=id);
 assert(service->update(id,&f,tracks,2)==TW_STALE);assert(event(TW_ENTER)==TW_STALE);
 ui(SWML_UI_UNMOUNT,11);assert(calls==2);
 puts("PASS SWML mock: cross-thread, reentry, repeated Enter and stale session rejected");
 FreeLibrary(lib);
}
