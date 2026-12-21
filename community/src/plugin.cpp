#define _WIN32_WINNT 0x0A00
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define TW_EDITOR_BUILD
#include <windows.h>
#include <atomic>
#include "workbench_window.hpp"
#include <wincrypt.h>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <cstdarg>
#include "container.hpp"
#include "raster.hpp"
int twEditorDeferredUpgrade(TwEditor*,TwAccept);
void twEditorResumeSide(TwEditor*);
void twEditorAppliedMessage(TwEditor*);
#include "language.hpp"
bool twEditorHit(TwEditor*,double,double);
#include <cstdio>
#include "editor_service.h"
#include "present.hpp"
#include "window_input.hpp"

#pragma comment(lib,"crypt32.lib")
// SWML assets are read once at startup. Only the UTF-8 JavaScript file
// is compiled. The stock mount stays a binary mesh throughout.
static char scriptSource[157639+1];
static uint8_t mountMesh[7202];
extern "C" const char *twScript(void){return scriptSource;}
extern "C" const uint8_t *twMountMesh(size_t *size){
 *size=sizeof mountMesh;
 return mountMesh;
}
static bool readVerifiedAsset(const swml_api_v4 *sdk, swml_mod *mod, const char *name,
                              void *output, uint32_t size, const BYTE (&expected)[32]){
 uint32_t n=0;
 if(!sdk->asset_read || sdk->asset_read(mod,name,output,size,&n)!=SWML_OK || n!=size)return false;
 BYTE hash[32];
 DWORD length=sizeof hash;
 return CryptHashCertificate(0,CALG_SHA_256,0,static_cast<BYTE*>(output),n,hash,&length)
     && length==sizeof hash && memcmp(hash,expected,length)==0;
}
static bool loadGeometry(const swml_api_v4 *sdk,swml_mod *mod){
 constexpr BYTE scriptHash[]={
  0x5d, 0x36, 0x5b, 0xcb, 0x34, 0xd1, 0x4f, 0xc7,
  0x3f, 0x02, 0x47, 0x47, 0xfd, 0xd6, 0xa4, 0xe0,
  0x1d, 0x54, 0xa6, 0xf8, 0xeb, 0x06, 0xff, 0xad,
  0x91, 0xe9, 0x96, 0x1f, 0x78, 0xf0, 0xe5, 0xe3
 };
 constexpr BYTE mountHash[]={
  0xb5, 0x63, 0x39, 0x94, 0x5a, 0xc0, 0x7e, 0x17,
  0xfc, 0xa5, 0xba, 0x6f, 0xc6, 0x22, 0x36, 0xa0,
  0x63, 0x09, 0x7c, 0x4e, 0xff, 0xe5, 0x46, 0xcf,
  0x64, 0x27, 0x7b, 0x43, 0xcf, 0x53, 0x05, 0x67
 };
 if(!readVerifiedAsset(sdk,mod,"stock_mount_x.mesh",mountMesh,sizeof mountMesh,mountHash)
    || !readVerifiedAsset(sdk,mod,"workshop.js",scriptSource,sizeof(scriptSource)-1,scriptHash)){
  scriptSource[0]=0;
  return false;
 }
 return true;
}

namespace {
constexpr char screen[]="c_ui_vehicle_editor_interface";
const swml_api *core=nullptr;
const swml_api_v3 *ui=nullptr;
swml_mod *self=nullptr;
std::atomic<uint64_t> active{0},request{0};
uint64_t serial=0;
swml_ui_handle root=0,button=0,notice=0;
DWORD owner=0;
TwEditor *editor=nullptr;
int count=0;
WorkbenchInput windowInput{};
bool inside=false,expanded=false,ready=false;
// Cached file views may still report "visible" after the user has returned.
// Use this only as a candidate signal. The live adapter checks the game HUD.
std::atomic<bool> fileViewSeen{false},fileViewShown{false};
bool fileViewActive(){return fileViewShown.load();}
void onFileView(const swml_ui_event *e,void*){
 if(!e||e->size<sizeof(*e)||!e->root||(e->kind!=SWML_UI_MOUNT&&e->kind!=SWML_UI_UPDATE))return;
 swml_ui_info info{};info.size=sizeof(info);
 if(ui->ui_inspect(self,e->root,&info)==SWML_OK&&info.visible&&info.enabled)fileViewSeen.store(true);
}

void log(const char *s){core->log(self,s);}
bool valid(uint64_t id){
 return id && active.load()==id && GetCurrentThreadId()==owner && !inside;
}
struct Guard{
 Guard(){inside=true;}
 ~Guard(){inside=false;}
};
void clear(){
 present::reset();windowInput={};twEditorLeave(editor);count=0;ready=false;
}
void leave(uint64_t id){if(valid(id))clear();}
int update(uint64_t id,const TwFrame *frame,const TrackInput *tracks,int n){
 if(!valid(id))return TW_STALE;
 Guard g;
 if(!n){clear();return TW_SKIP;}
 if(!frame||n<0||n>32){clear();return TW_REJECTED;}
 TwStatus s{};
 const bool loaded=twEditorStatus(editor,&s);
 if(loaded&&s.vehicle==frame->vehicle&&s.revision>frame->revision)return TW_STALE;
 if(!loaded||s.vehicle!=frame->vehicle||s.revision!=frame->revision){
  clear();
  if(twEditorLoad(editor,frame->vehicle,frame->revision,tracks,n)!=TW_USED)return TW_REJECTED;
  count=n;
 }else if(count!=n){clear();return TW_STALE;}
 int result=twEditorFrame(editor,frame);
 if(result==TW_REJECTED)clear();
 if(result==TW_USED){ready=true;if(core->on_present)present::sync(editor);}
 return result;
}
int input(uint64_t id,const TwInput *e,TwAccept commit,void *ctx){
 if(!valid(id)||!ready||!e)return TW_STALE;
 Guard g;
 int result=twEditorEvent(editor,e,commit,ctx);
 if(result==TW_APPLIED){ready=false;present::reset();}
 else if(result!=TW_STALE&&core->on_present)present::sync(editor);
 return result;
}
int parts(uint64_t id,TwDraw draw,void *ctx){
 if(!valid(id)||!ready)return 0;
 Guard g;return twEditorParts(editor,draw,ctx);
}
int panel(uint64_t id,TwPanel *p){
 if(p)*p={};
 return valid(id)&&ready&&twEditorPanel(editor,p);
}
int guides(uint64_t id,ScreenGuides *p){
 if(p)*p={};
 return valid(id)&&ready&&twEditorGuides(editor,p);
}
int status(uint64_t id,TwStatus *p){
 if(p)*p={};
 return valid(id)&&twEditorStatus(editor,p);
}
const TwEditorService service={{TW_SERVICE_VERSION,sizeof(TwEditorService)},
 [](){return active.load();},update,input,parts,panel,guides,status,leave};

void closeScreen(){
 active.store(0);request.store(0);clear();twEditorDestroy(editor);editor=nullptr;
 button=notice=root=0;owner=0;expanded=false;
}
void toggle(){
 if(fileViewActive())return;
 TwStatus s{};
 if(ready&&twEditorStatus(editor,&s)){
  TwInput e={s.vehicle,s.revision,s.frame,TW_TOGGLE,0,0,0,0,0};
  input(active.load(),&e,nullptr,nullptr);
  return;
 }
 if(!notice)return;
 expanded=!expanded;
 ui->ui_set_visible(self,notice,expanded);
 log(expanded?"Vehicle editor: waiting for document provider":"Vehicle editor: notice closed");
}
void action(const swml_event *e,void*){
 if(!e||!e->data||e->data_size<sizeof(swml_action_event))return;
 auto k=static_cast<const swml_action_event*>(e->data);
 if(k->size>=sizeof(*k)&&k->phase==SWML_INPUT_PRESS)request.store(active.load());
}
void onUI(const swml_ui_event *e,void*){
 if(!e||e->size<sizeof(*e)||!e->root||inside)return;
 if(e->kind==SWML_UI_MOUNT){
  if(root==e->root)return;
  if(root)closeScreen();
  editor=twEditorCreate();
  if(!editor){log("Editor allocation failed");return;}
  root=e->root;owner=GetCurrentThreadId();
  swml_ui_info r={};r.size=sizeof(r);
  ui->ui_inspect(self,root,&r);
  swml_ui_desc d={sizeof(d),SWML_UI_BUTTON,{.22f,.30f,.28f,.09f,SWML_UI_TOP_LEFT},
   "TW",0xffffffff,0xff785d16,0xff947522,0xff564314,.74f,SWML_UI_CENTER,1,1};
  int result=ui->ui_create(self,root,&d,&button);
  d.kind=SWML_UI_LABEL;d.rect={.22f,.43f,1.21f,.11f,SWML_UI_TOP_LEFT};
  d.text=tw::english?"Place a Drive Hub":"Drive Hub を配置してください";
  d.visible=0;d.text_align=SWML_UI_MIDDLE_LEFT;
  int labelResult=ui->ui_create(self,root,&d,&notice);
  active.store(++serial);
  char msg[192];std::snprintf(msg,sizeof(msg),"Vehicle editor mounted %.3fx%.3f; native button=%d label=%d",r.rect.width,r.rect.height,result,labelResult);
  log(msg);return;
 }
 if(e->root!=root||GetCurrentThreadId()!=owner)return;
 if(e->kind==SWML_UI_UNMOUNT){closeScreen();log("Vehicle editor unmounted; document cleared");return;}
 if(e->kind==SWML_UI_CLICK&&button&&e->element==button){log("Native button clicked");toggle();}
 if(e->kind==SWML_UI_UPDATE){
  if(ready&&expanded){expanded=false;ui->ui_set_visible(self,notice,0);}
  if(request.exchange(0)==active.load()){log("Editor shortcut");toggle();}
 }
}
#include "live.hpp"
}
extern "C" __declspec(dllexport) int swml_mod_init(const swml_api *api,swml_mod *mod){
 const auto *events=swml_get_v2(api);
 ui=swml_get_v3(api);
 const auto *v4=swml_get_v4(api);
 if(!mod||!api||!api->log||!events||!ui||!v4||!ui->capabilities||!events->capabilities||
    !ui->ui_enable||!ui->ui_watch||!ui->ui_unwatch||!ui->ui_inspect||!ui->ui_create||
    !ui->ui_set_visible||!events->service_publish||!v4->capabilities)return 0;
 core=api;self=mod;
 if(!loadGeometry(v4,mod)){log("Missing or incompatible workshop.js or stock_mount_x.mesh");return 0;}
 live::bench::image=api->game_base?api->game_base():0;
 if(SWML_API_HAS_HOST_INFO(api)){
  swml_host_info host={};host.size=sizeof(host);
  if(!api->host_info(&host)||host.kind!=SWML_HOST_CLIENT)return 0;
 }
 if(!(events->capabilities()&SWML_CAP_SERVICES)||ui->ui_enable(mod)!=SWML_OK||
    !(ui->capabilities()&SWML_V3_CAP_NATIVE_UI)){log("Native UI or services unavailable");return 0;}
 swml_handle watch=0;
 if(ui->ui_watch(mod,screen,onUI,nullptr,&watch)!=SWML_OK){log("Vehicle editor watch unavailable");return 0;}
 if(events->service_publish(mod,TW_SERVICE_NAME,&service.header)!=SWML_OK){
  ui->ui_unwatch(mod,watch);log("Service unavailable");return 0;
 }
 if(api->on_present){
  constexpr const char *files[]={"c_ui_vehicle_editor_load_vehicle_view","c_ui_vehicle_editor_save_vehicle_view",
    "c_ui_vehicle_editor_load_microprocessor_view","c_ui_vehicle_editor_save_microprocessor_view",
    "c_ui_vehicle_editor_workshop_view","c_ui_vehicle_editor_microprocessor_workshop_view",
    "c_ui_vehicle_editor_workshop_chooser_view","c_ui_element_save_new_file_dialog"};
  for(const char *name:files){
   swml_handle handle=0;
   if(ui->ui_watch(mod,name,onFileView,nullptr,&handle)!=SWML_OK)live::note("UI watch unavailable: %s",name);
  }
  api->on_present(mod,live::draw,nullptr);
 }
 if(events->subscribe&&(v4->capabilities()&SWML_V4_CAP_RENDER_SCENE)){
  swml_handle handle=0;
  if(events->subscribe(mod,"swml.render.scene",live::scenePass,nullptr,&handle)==SWML_OK)
   log("Scene depth subscription ready");
 }
 if((v4->capabilities()&SWML_V4_CAP_SETTINGS)&&v4->setting_get){
  char language[8]{};uint32_t bytes=0;
  tw::english=v4->setting_get(mod,"english",language,sizeof language,&bytes)==SWML_OK&&
       bytes==5&&!memcmp(language,"true",5);
  tw::saveLanguage=[](bool en){
   auto api=swml_get_v4(core);
   bool saved=api&&api->setting_set&&api->setting_set(self,"english",en?"true":"false")==SWML_OK;
   live::note("Panel language %s saved=%d",en?"en":"ja",saved);
   return saved;
  };
 }
 log(tw::english?"Panel language en":"Panel language ja");
 bool configured=twkeys::load(v4,mod);
 if(!configured)log("Keybinds invalid, duplicated or missing. Using factory defaults. Check Track Workshop > Settings.");
 else{
  char text[180];auto &k=twkeys::bindings;
  std::snprintf(text,sizeof(text),"Effective keybinds: panel=%d/%d axis=%d undo=%d/%d apply=%d cancel=%d",k[0],k[1],k[2],k[3],k[4],k[5],k[6]);
  log(text);
 }
 bool key=false;
 if((twkeys::bindings[twkeys::Panel]||twkeys::bindings[twkeys::PanelAlt])&&
    (v4->capabilities()&SWML_V4_CAP_INPUT)&&v4->action_register){
  swml_action_desc a={sizeof(a),"track_workshop.toggle",screen,'T',SWML_KEY_ALT,0,nullptr,nullptr};
  swml_handle token=0;key=v4->action_register(mod,&a,action,nullptr,&token)==SWML_OK;
 }
 log(key?"SWML UI and editor service ready; Alt+T registered":"SWML UI and editor service ready; optional Alt+T inactive");
 if(api->set_status)api->set_status(mod,configured?"OK":"Check shortcuts (using defaults)");
 return 1;
}

// The document owner forwards client messages on the mounted UI thread.
// Keep the published v1 service layout unchanged.
extern "C" __declspec(dllexport) int twWorkbenchMessage(uint64_t id,UINT msg,WPARAM key,LPARAM pos,
 int alt,int shift,int ctrl,TwAccept commit,void *ctx){
 if(!valid(id)||!ready)return TW_STALE;
 return windowInput.route(service,id,msg,key,pos,alt,shift,ctrl,commit,ctx);
}
