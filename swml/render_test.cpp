// Hidden Windows GL context, loaded editor DLL and real Drive Hub assets.
#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <fstream>
#include <cstdio>
#include <cstdarg>
#include "container.hpp"
#include "lens.hpp"
#include "editor_service.h"
#include "practice.h"
#include "present.hpp"
using Bytes=std::vector<uint8_t>;
void note(const char* fmt,...){
 va_list args;va_start(args,fmt);vfprintf(stderr,fmt,args);va_end(args);
}
#include "preview.hpp"
#include "toolbar.hpp"
int main(){
 constexpr int w=960,h=540;
 auto win=CreateWindowExW(0,L"STATIC",L"TW depth",WS_POPUP,0,0,w,h,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
 assert(win);auto dc=GetDC(win);
 PIXELFORMATDESCRIPTOR pf{};pf.nSize=sizeof pf;pf.nVersion=1;
 pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
 pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=32;pf.cDepthBits=24;
 int fmt=ChoosePixelFormat(dc,&pf);assert(fmt&&SetPixelFormat(dc,fmt,&pf));
 auto gl=wglCreateContext(dc);assert(gl&&wglMakeCurrent(dc,gl));
 std::vector<Bytes> files(2);TrackInput t[2]={};
 for(int i=0;i<2;++i){
  std::ifstream f(i?"practice-right.bin":"practice-left.bin",std::ios::binary);assert(f);
  files[i].assign(std::istreambuf_iterator<char>(f),{});
  auto &a=t[i];a.id=i+1;a.mirror=i;a.position[0]=i?4:-4;a.position[2]=-10;
  a.rotation[0]=a.rotation[4]=a.rotation[8]=1;a.bin=files[i].data();a.size=int(files[i].size());
 }
 auto e=twEditorCreate();assert(e&&twEditorLoad(e,1,1,t,2)==TW_USED);
 auto &r=preview::gpu();assert(r.upload(files));
 glClearColor(.08,.1,.12,1);glClear(GL_COLOR_BUFFER_BIT);
 assert(!toolbar::visible(w,h));
 glEnable(GL_SCISSOR_TEST);glScissor(w/2-190,h-40,72,38);
 glClearColor(.2,.5,.7,1);glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
 assert(!toolbar::visible(w,h)); // pointer glow on only one side
 glEnable(GL_SCISSOR_TEST);glScissor(w/2+95,h-40,72,38);
 glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
 glPixelStorei(GL_PACK_SKIP_PIXELS,3);assert(toolbar::visible(w,h));
 GLint restore=0;glGetIntegerv(GL_PACK_SKIP_PIXELS,&restore);assert(restore==3);
 glPixelStorei(GL_PACK_SKIP_PIXELS,0);
 puts("PASS native toolbar transition check and pixel pack state");
 tw::Camera cam;cam.span=0;cam.centerZ=.6;
 TwFrame fr{1,1,0,&sampleBody,1,{},0,0,w,h,0,0};
 auto readBack=[](){
  Bytes pixels(w*h*3);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
  assert(glGetError()==GL_NO_ERROR);return pixels;
 };
 auto check=[&](tw::Matrix vp){
  std::copy(vp.begin(),vp.end(),fr.vehicleToClip);++fr.frame;assert(twEditorFrame(e,&fr)==TW_USED);
  glClearColor(0,0,0,1);glClearDepth(.375);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  glDepthMask(0);glDepthFunc(GL_GREATER);glEnable(GL_SCISSOR_TEST);glScissor(0,0,1,1);
  glFrontFace(GL_CW);glCullFace(GL_FRONT);glViewport(1,2,3,4);
  glColorMask(0,1,0,0);r.ActiveTexture(GL_TEXTURE3);
  assert(r.paint(e,vp,w,h));
  GLint i=0,v[4]={};GLboolean mask[4];
  glGetIntegerv(GL_FRONT_FACE,&i);assert(i==GL_CW);glGetIntegerv(GL_CULL_FACE_MODE,&i);assert(i==GL_FRONT);
  glGetIntegerv(GL_ACTIVE_TEXTURE,&i);assert(i==GL_TEXTURE3);r.ActiveTexture(GL_TEXTURE0);
  glGetIntegerv(GL_VIEWPORT,v);assert(v[0]==1&&v[1]==2&&v[2]==3&&v[3]==4);
  glGetIntegerv(GL_DEPTH_FUNC,&i);assert(i==GL_GREATER);
  glGetBooleanv(GL_COLOR_WRITEMASK,mask);assert(!mask[0]&&mask[1]&&!mask[2]&&!mask[3]);
  glGetBooleanv(GL_DEPTH_WRITEMASK,mask);assert(!mask[0]);
  assert(!glIsEnabled(GL_DEPTH_TEST)&&glIsEnabled(GL_SCISSOR_TEST)&&!glIsEnabled(GL_CULL_FACE));
  glColorMask(1,1,1,1);glDepthMask(1);glDisable(GL_SCISSOR_TEST);
  float z=0;glReadPixels(w/2,h/2,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.375)<1e-5);
  auto pixels=readBack();
  auto visible=std::count_if(pixels.begin(),pixels.end(),[](auto c){return c>0;});
  printf("view %u visible %d\n",unsigned(fr.frame),int(visible/3));fflush(stdout);
  assert(visible>20000);return pixels;
 };
 for(int i=0;i<3;i++){
  cam.yaw=i==0?.33:i==1?3.47:1.37;cam.pitch=i==2?-.35:.21;
  auto a=cam.clip(0,w,h);auto left=check(a);
  std::ofstream out("view"+std::to_string(i)+".rgb",std::ios::binary);
  out.write((const char*)left.data(),left.size());
  for(int k=0;k<4;++k)a[k*4]*=-1;
  auto right=check(a);size_t diff=0;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)
   if(std::abs(left[(y*w+x)*3]-right[(y*w+w-1-x)*3])>2)diff++;
  assert(diff<500);
  assert(r.paint(e,a,w/2,h/2));
 }
 // SWML log depth. The simulated wall blocks the left half only.
 auto vp=cam.clip(0,w,h);auto idle=check(vp);
 auto toggle=[&](){
  TwInput p{1,1,fr.frame,TW_TOGGLE,0,0,0,0,0};
  assert(twEditorEvent(e,&p,nullptr,nullptr)==TW_USED);
 };
 TwStatus state{};
 assert(twEditorStatus(e,&state)&&!state.panel&&!state.editing);
 toggle();assert(twEditorStatus(e,&state)&&state.panel&&state.editing);
 auto focused=check(vp);assert(focused!=idle);
 toggle();assert(check(vp)==idle);
 puts("PASS passive pixels before editing and after close identical, selected wheel highlighted only while open");
 GLuint fbo,tex[2];glGenTextures(2,tex);r.GenFramebuffers(1,&fbo);
 r.BindFramebuffer(GL_FRAMEBUFFER,fbo);glBindTexture(GL_TEXTURE_2D,tex[0]);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,w,h,0,GL_RGBA,GL_FLOAT,nullptr);
 r.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[0],0);
 assert(r.CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);glClear(GL_COLOR_BUFFER_BIT);
 std::vector<float> depth(w*h,1);
 for(int y=0;y<h;y++)std::fill_n(depth.data()+y*w,w/2,float(log(1.01)/log(202.)));
 glBindTexture(GL_TEXTURE_2D,tex[1]);
 glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,w,h,0,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());
 swml_render_scene scene{sizeof(scene),w,h,tex[0],fbo,tex[1],.025f,20100,.01f};
 assert(r.paint(e,vp,w,h,&scene));auto pixels=readBack();size_t lit=0;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(pixels[(y*w+x)*3]){assert(x>=w/2);lit++;}
 assert(lit>2000);r.BindFramebuffer(GL_FRAMEBUFFER,0);glDeleteTextures(2,tex);r.DeleteFramebuffers(1,&fbo);
 r.release();twEditorDestroy(e);assert(glGetError()==GL_NO_ERROR);
 assert(wglMakeCurrent(nullptr,nullptr)&&wglDeleteContext(gl));ReleaseDC(win,dc);DestroyWindow(win);
 puts("PASS 3D perspectives, reflected winding, resize, scene occlusion and GL state");
}
