#pragma once
namespace live {
using Bytes=std::vector<uint8_t>;
namespace fs=std::filesystem;
void note(const char* fmt,...){
 char msg[512];va_list a;va_start(a,fmt);vsnprintf(msg,sizeof msg,fmt,a);va_end(a);
 core->log(self,msg);
}
#include "bench.hpp"
#include "preview.hpp"
#include "toolbar.hpp"
HWND window=nullptr;
bool attached=false,wasPanel=false,synthetic=false,opening=false;
int width=0,height=0;
uint64_t refreshAt=0;
tw::Matrix vp{};
struct Message {UINT msg;WPARAM key;LPARAM pos;bool alt,shift,ctrl;};
std::vector<Message> queue;
bool left=false;
bool stillMounted();
int lastPath=0;
bool fileCandidate=false;
uint64_t checkUntil=0,nextCheck=0;
void checkFiles(uint64_t now,bool candidate){
 // Check the strip only on a candidate change, during transitions and
 // while a file menu is up. No GPU readback in steady-state editing.
 if(fileCandidate!=candidate){
  fileCandidate=candidate;nextCheck=0;checkUntil=now+1500;
 }
 // Recheck at dispatch, after the game's UI transition. A press can
 // arrive before the first callback for the new screen, even at low FPS.
 for(const auto &m:queue)if(m.msg==WM_KEYDOWN||m.msg==WM_SYSKEYDOWN||m.msg==WM_LBUTTONDOWN){
  nextCheck=0;checkUntil=std::max<uint64_t>(checkUntil,now);break;
 }
 if(now<nextCheck||(!fileViewActive()&&now>checkUntil))return;
 bool blocked=!toolbar::visible(width,height);
 if(fileViewShown.exchange(blocked)!=blocked)note("Native file view %s",blocked?"active":"closed");
 nextCheck=now+(blocked?150:85);
}
std::array<bool,256> accepted{};
LRESULT CALLBACK route(HWND hwnd,UINT msg,WPARAM key,LPARAM pos){
 if(hwnd==window&&attached&&ready&&!inside&&GetCurrentThreadId()==owner){
  if(((msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP||msg==WM_LBUTTONDBLCLK)&&short(HIWORD(pos))<65)||
     (msg==WM_KEYDOWN&&(key==VK_ESCAPE||((key=='O'||key=='S')&&(GetKeyState(VK_CONTROL)&0x8000))))){
   checkUntil=GetTickCount64()+1500;nextCheck=0;
  }
  if(fileViewActive())return workbenchWindow::forward(hwnd,msg,key,pos);
  bool focus=GetForegroundWindow()==hwnd;
  TwStatus state{};
  if(twEditorStatus(editor,&state)&&stillMounted()){
   if(!state.panel&&lastPath!=2)state.dirty=0;
   auto down=[](int k){return (GetKeyState(k)&0x8000)!=0;};
   bool alt=down(VK_MENU),ctrl=down(VK_CONTROL);
   bool use=false,send=false;
   int x=short(LOWORD(pos)),y=short(HIWORD(pos));
   if(msg==WM_KILLFOCUS||msg==WM_CANCELMODE||msg==WM_CAPTURECHANGED){
    if(msg!=WM_CAPTURECHANGED||left){send=true;left=false;accepted.fill(false);}
   }else if(focus&&(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK)){
    if(left&&queue.size()<128)queue.push_back({WM_LBUTTONUP,0,pos,alt,down(VK_SHIFT),ctrl});
    TwPanel panel{};bool over=state.panel&&twEditorPanel(editor,&panel)&&x>=panel.x&&y>=panel.y&&x<panel.x+panel.width&&y<panel.y+panel.height;
    use=over||((alt||state.panel)&&x>48&&x<width-48&&y>42&&y<height-42&&twEditorHit(editor,x,y));
    // Opening the vanilla toolbar must not leave the preview on top of the save/load dialog.
    if(!over&&state.panel&&y>=0&&y<50&&queue.size()<128)queue.push_back({WM_NULL,0,0,false,false,false});
    left=use;
   }else if(msg==WM_LBUTTONUP&&left){left=false;use=true;}
   else if(msg==WM_MOUSEMOVE&&left){
    if(key&MK_LBUTTON)use=true;
    else{left=false;msg=WM_LBUTTONUP;use=true;}
   }
   else if(focus&&(msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN||msg==WM_SYSKEYUP||msg==WM_KEYUP)){
    bool up=msg==WM_KEYUP||msg==WM_SYSKEYUP;
    if(key<256){
     use=up?accepted[key]:twkeys::resolve(state,int(key),alt,down(VK_SHIFT),ctrl)!=0;
     if(up||!(pos&(1LL<<30)))accepted[key]=!up&&use;
    }
   }
   if(use||send){
    if(msg==WM_MOUSEMOVE&&!queue.empty()&&queue.back().msg==WM_MOUSEMOVE)queue.pop_back();
    if(queue.size()<128)queue.push_back({msg,key,pos,alt,down(VK_SHIFT),ctrl});
    else{queue.clear();left=false;queue.push_back({WM_CANCELMODE,0,0,false,false,false});}
    if(use)return 0;
   }
  }
 }
 return workbenchWindow::forward(hwnd,msg,key,pos);
}
void clearBench(){
 if(attached){
  workbenchWindow::detach(window);window=nullptr;
  attached=left=wasPanel=false;lastPath=0;fileCandidate=false;fileViewShown.store(false);accepted.fill(false);queue.clear();
  preview::gpu().release();
  if(synthetic){closeScreen();synthetic=false;}else clear();
  bench::current={};bench::original.clear();note("Workbench released");
 }
}
bool camera(){
 // Rotation Rings SDK resolver, verified for the SHA-256 pinned in bench.hpp.
 vp=bench::read<tw::Matrix>(bench::current.ed+0x78+0x1c8);
 // The workbench camera is world-space. Use the same transform as the native COM marker.
 auto model=bench::read<tw::Matrix>(bench::current.vehicle+0x190);
 if(std::abs(model[15]-1)>.001)return false;
 vp=tw::multiply(vp.data(),model.data());
 for(auto x:vp)if(!std::isfinite(x))return false;
 return std::abs(vp[3])+std::abs(vp[7])+std::abs(vp[11])>.001;
}
void guides(){

 ScreenGuides g{};
 if(!twEditorGuides(editor,&g))return;
 GLint old[4],dst;float priorColor[4];GLboolean mask[4];
 auto BindFramebuffer=present::proc<PFNGLBINDFRAMEBUFFERPROC>("glBindFramebuffer");if(!BindFramebuffer)return;
 glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&dst);BindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
 glGetIntegerv(GL_SCISSOR_BOX,old);glGetFloatv(GL_COLOR_CLEAR_VALUE,priorColor);glGetBooleanv(GL_COLOR_WRITEMASK,mask);
 bool prev=glIsEnabled(GL_SCISSOR_TEST);glEnable(GL_SCISSOR_TEST);glColorMask(1,1,1,1);
 auto dot=[](ScreenPoint p,int x,int y){
  glScissor(int(p.x)-x/2,height-1-int(p.y)-y/2,x,y);glClear(GL_COLOR_BUFFER_BIT);
 };
 for(int k=0;k<2;k++)if(g.showLimit[k]){
  glClearColor(k?1.f:0.f,k?.5f:.87f,k?.1f:1.f,1);
  for(auto p:g.limit[k])dot(p,2,2);
 }
 for(int k=0;k<2;k++)if(k?g.showActual:g.showUsed){
  auto p=k?g.actual:g.used;glClearColor(k?1.f:.36f,k?.61f:.85f,k?.37f:1.f,1);
  if(k){for(int j=-7;j<=7;j++)for(int sign:{-1,1})dot({p.x+j,p.y+sign*(7-std::abs(j))},2,2);}
  else{
   dot(p,19,2);dot(p,2,19);
   for(int j=0;j<32;j++)dot({p.x+6*cos(j*.19634954),p.y+6*sin(j*.19634954)},2,2);
  }
 }
 glColorMask(mask[0],mask[1],mask[2],mask[3]);
 glClearColor(priorColor[0],priorColor[1],priorColor[2],priorColor[3]);
 glScissor(old[0],old[1],old[2],old[3]);if(!prev)glDisable(GL_SCISSOR_TEST);
 BindFramebuffer(GL_DRAW_FRAMEBUFFER,dst);
}

void controls(){
 {
  Guard g;
  if(twEditorDeferredUpgrade(editor,publish)==TW_APPLIED){
   ready=false;present::reset();note("Drive Hub auto-update on panel open");return;
  }
 }
 for(size_t i=0;i<queue.size();i++){
  auto m=queue[i];
  if(!ready)break;
  // Internal toolbar hide must not synthesize the user's shortcut (F7 can be reassigned).
  if(m.msg==WM_NULL){TwStatus st{};if(twEditorStatus(editor,&st)&&st.panel)toggle();continue;}
  int result=windowInput.route(service,active.load(),m.msg,m.key,m.pos,m.alt,m.shift,m.ctrl,publish,nullptr);
  if(result==TW_APPLIED){
   // Reload the newly bound definitions first. Replay only the start of
   // a wheel drag (never an Apply button), and retain its queued release.
   TwStatus st{};
   if((m.msg==WM_LBUTTONDOWN||m.msg==WM_LBUTTONDBLCLK)&&twEditorStatus(editor,&st)&&st.dragging){
    queue.erase(queue.begin(),queue.begin()+i);return;
   }
   break;
  }
 }
 queue.clear();
}
thread_local bool inScene=false;
bool stillMounted(){
 using namespace bench;
 Addr g=current.game;
 return at(g+0xce320)==current.ed&&at(g+0x2f0)==current.ed&&at(current.ed+0x1400)==current.vehicle&&
        read<int>(current.ed+0xeac)!=9;
}
void scenePass(const swml_event *e,void*){
 if(!e||!e->data||e->data_size<sizeof(swml_render_scene)||!active.load()||
    owner!=GetCurrentThreadId()||!attached||!ready||!editor||inside||committed)return;
 const auto *s=static_cast<const swml_render_scene*>(e->data);
 if(s->size<sizeof(*s)||!s->color_framebuffer||!s->depth_texture||!s->width||!s->height||
    !(s->near_plane>0&&s->far_plane>s->near_plane&&s->depth_log_c>0))return;
 try{
  TwStatus state{};
  // Placed tracks belong to the workbench scene even when no inspector is open.
  // This pass runs before native menus and uses the vehicle depth texture.
  if(!twEditorStatus(editor,&state)||!stillMounted()||!camera())return;
  inScene=preview::gpu().paint(editor,vp,s->width,s->height,s);
 }catch(...){inScene=false;}
}
void tick(void *dc){
 using namespace bench;
 if(!dc||!image||!supported()||!wglGetCurrentContext())return;
 auto hwnd=WindowFromDC(HDC(dc));RECT client{};
 if(!hwnd||GetWindowThreadProcessId(hwnd,nullptr)!=GetCurrentThreadId()||!GetClientRect(hwnd,&client))return;
 width=client.right;height=client.bottom;
 if(width<400||height<300)return;
 uint64_t now=GetTickCount64();
 if(attached&&(!editor||!active.load()||owner!=GetCurrentThreadId()||window!=hwnd)){
  clearBench();refreshAt=0;
 }
 if(attached){
  if(!stillMounted()){clearBench();return;}
  if(!committed&&now>=refreshAt){
   refreshAt=now+250;
   if(!same()){clearBench();return;}
  }
 }
 if(!attached||committed){
  if(!committed&&now<refreshAt)return;
  refreshAt=now+500;
  View v;
  bool hasTracks=inspect(v,false);
  if(v.ed&&v.fs==app+8&&v.audio==v.scene+0x1888)ensureInventory(v);
  if(!hasTracks){clearBench();return;}
  if(active.load()&&owner!=GetCurrentThreadId())return;
  if(!active.load()){
   editor=twEditorCreate();if(!editor)return;
   owner=GetCurrentThreadId();active.store(++serial);synthetic=true;
  }
  if(!attached){queue.reserve(128);opening=false;}
  if(!attached&& !workbenchWindow::attach(hwnd,route)){if(synthetic){closeScreen();synthetic=false;}return;}
  attached=true;window=hwnd;
  if(committed){opening=true;committed=false;}
  clear();current=std::move(v);vehicle=current.vehicle;revision++;frame=0;
  original.clear();original.reserve(current.mounts.size());TrackInput tracks[32]={};
  for(size_t i=0;i<current.mounts.size();i++){
   const auto &place=current.mounts[i];auto mod=read<Mod>(place.mod);
   if(mod.size<64||mod.size>1999996||!valid(Addr(mod.data),mod.size)){clearBench();return;}
   original.emplace_back(4+mod.size);auto &b=original.back();
   memcpy(b.data(),&mod.size,4);memcpy(b.data()+4,mod.data,mod.size);
   auto &t=tracks[i];t.id=i+1;t.body=place.index;t.mirror=place.variant;
   std::copy(place.pos.begin(),place.pos.end(),t.position);
   std::copy(place.axes.begin(),place.axes.end(),t.rotation);
   t.bin=b.data();t.size=int(b.size());
  }
  if(twEditorLoad(editor,vehicle,revision,tracks,int(original.size()))!=TW_USED){note("Drive Hub read rejected");clearBench();return;}
  count=int(original.size());
  bool gpu=preview::gpu().upload(original);
  note("Workbench active: %d tracks, %u bodies, GPU=%d",count,unsigned(current.weight.size()),gpu);
 }
 if(!camera()){if(frame==0)note("Missing camera");clearBench();return;}
 checkFiles(now,fileViewSeen.load());
 bool files=fileViewActive();
 TwFrame f{vehicle,revision,++frame,current.weight.data(),int(current.weight.size()),{},0,0,double(width),double(height),0,int(files)};
 std::copy(vp.begin(),vp.end(),f.vehicleToClip);
 if(update(active.load(),&f,nullptr,count)!=TW_USED){clearBench();return;}
 if(files){
  left=false;accepted.fill(false);queue.clear();request.store(0);lastPath=0;
  windowInput.held=false;return;
 }
 if(opening){twEditorResumeSide(editor);toggle();twEditorAppliedMessage(editor);opening=false;}
 controls();
 if(!ready)return;
 TwStatus s{};twEditorStatus(editor,&s);
 if((s.panel!=0)!=wasPanel){
  wasPanel=s.panel;
  note("Workshop %s linked=%d dirty=%d",s.panel?"open":"closed",s.linked,s.dirty);
 }
 // Never composite passive meshes on the final window. A missing scene can
 // mean the game is drawing a save/load dialog instead of the workbench.
 int path=inScene?2:(s.panel&&preview::gpu().paint(editor,vp,width,height)?1:0);
 if(path!=lastPath&&path)note("Preview: %s panel=%d",path==2?"scene + private depth":"private depth",s.panel);
 lastPath=path;
 if(s.panel&&path)guides();
}
void draw(void* dc,void *ctx){
 try{tick(dc);}catch(...){note("Workbench suspended after exception");clearBench();}
 inScene=false;
 fileViewSeen.store(false);
 present::draw(dc,ctx);
}
}
