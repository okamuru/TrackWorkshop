#pragma once
#include <array>
#include <algorithm>
namespace toolbar {
// The native editor has a row of cyan circular tools across the centre.
// File pickers replace it with a dark header. No whole frame or text is read.
inline bool tools(const unsigned char *rgba,int width){
 int left=0,right=0;
 for(int i=0;i<width;i++){
  auto p=rgba+4*i;
  if(p[2]>=106&&p[1]>=78&&p[2]>=p[0]+32&&p[1]>=p[0]+18){
   if(i<width*2/5)left++;
   if(i>width*3/5)right++;
  }
 }
 // A blue glow around the pointer can resemble a single button.
 return left>width/18&&right>width/18;
}
inline bool visible(int width,int height){
 const auto framebuffer=present::proc<PFNGLBINDFRAMEBUFFERPROC>("glBindFramebuffer");
 const auto buffer=present::proc<PFNGLBINDBUFFERPROC>("glBindBuffer");
 if(!framebuffer||!buffer||width<400||height<300)return true;
 GLint oldFbo=0,oldPack=0,oldRead=0,align=0,row=0,px=0,rows=0;
 glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&oldFbo);glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&oldPack);
 glGetIntegerv(GL_PACK_ALIGNMENT,&align);glGetIntegerv(GL_PACK_ROW_LENGTH,&row);
 glGetIntegerv(GL_PACK_SKIP_PIXELS,&px);glGetIntegerv(GL_PACK_SKIP_ROWS,&rows);
 framebuffer(GL_READ_FRAMEBUFFER,0);glGetIntegerv(GL_READ_BUFFER,&oldRead);
 glReadBuffer(GL_BACK);buffer(GL_PIXEL_PACK_BUFFER,0);
 glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);
 glPixelStorei(GL_PACK_SKIP_PIXELS,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);
 std::array<unsigned char,4096> colors{};
 int n=std::min({width/2,height*2/3,1024});
 glReadPixels((width-n)/2,height-1-std::clamp(height/32,14,26),n,1,GL_RGBA,GL_UNSIGNED_BYTE,colors.data());
 glPixelStorei(GL_PACK_SKIP_ROWS,rows);glPixelStorei(GL_PACK_SKIP_PIXELS,px);
 glPixelStorei(GL_PACK_ALIGNMENT,align);glPixelStorei(GL_PACK_ROW_LENGTH,row);
 buffer(GL_PIXEL_PACK_BUFFER,oldPack);glReadBuffer(oldRead);framebuffer(GL_READ_FRAMEBUFFER,oldFbo);
 return tools(colors.data(),n);
}
}
