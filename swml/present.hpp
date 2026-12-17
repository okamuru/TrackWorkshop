#pragma once
#include <GL/gl.h>
#include <GL/glext.h>
#include <memory>
#include <vector>
#include <cstring>
#include <atomic>
uint64_t twTextureGeneration(const TwEditor *);
namespace present {
// UI owns the GDI pixels. Publish immutable copies only when the image changes.
// The render thread never calls the editor or accesses workbench objects.
struct Snapshot {
 uint64_t generation;
 TwPanel p;
 std::vector<uint32_t> pixels;
 Snapshot(uint64_t gen,TwPanel panel):generation(gen),p(panel),pixels(p.pixels,p.pixels+p.textureWidth*p.textureHeight){p.pixels=pixels.data();}
};
inline std::shared_ptr<Snapshot> latest;
inline void reset(){std::atomic_store(&latest,std::shared_ptr<Snapshot>{});}
inline void sync(TwEditor *editor){
 TwPanel p{};
 if(!twEditorPanel(editor,&p)){reset();return;}
 const auto generation=twTextureGeneration(editor);
 auto old=std::atomic_load(&latest);
 if(old&&old->p.x==p.x&&old->p.y==p.y&&old->p.width==p.width&&old->p.height==p.height&&
    old->p.textureHeight==p.textureHeight&&old->p.textureWidth==p.textureWidth&&
    old->generation==generation)return;
 try{std::atomic_store(&latest,std::make_shared<Snapshot>(generation,p));}catch(...){reset();}
}
template<typename T> T proc(const char *name){
 PROC f=wglGetProcAddress(name);
 if(uintptr_t(f)<=3||uintptr_t(f)==UINTPTR_MAX)return nullptr;
 T out;static_assert(sizeof(out)==sizeof(f));memcpy(&out,&f,sizeof(f));return out;
}
// Adapted from the R8 panel blit. SWML owns the current context and swap.
inline void draw(void *hdc,void*){
 auto image=std::atomic_load(&latest);
 if(!image||!hdc||wglGetCurrentDC()!=hdc||!wglGetCurrentContext())return;
 auto hwnd=WindowFromDC(HDC(hdc));RECT client{};
 if(!hwnd||!GetClientRect(hwnd,&client))return;
 const auto &p=image->p;
 if(p.x<0||p.y<0||p.x+p.width>client.right||p.y+p.height>client.bottom)return;
 #define TW_GL(name,ty) auto name=proc<PFNGL##ty##PROC>("gl" #name);if(!name)return
 TW_GL(GenFramebuffers,GENFRAMEBUFFERS);TW_GL(BindFramebuffer,BINDFRAMEBUFFER);
 TW_GL(FramebufferTexture2D,FRAMEBUFFERTEXTURE2D);TW_GL(BlitFramebuffer,BLITFRAMEBUFFER);
 TW_GL(DeleteFramebuffers,DELETEFRAMEBUFFERS);TW_GL(BindBuffer,BINDBUFFER);
 TW_GL(CheckFramebufferStatus,CHECKFRAMEBUFFERSTATUS);
 #undef TW_GL
 GLint src,dst,old,unpack,row,align,skipX,skipY;
 glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&src);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&dst);
 glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);
 glGetIntegerv(GL_UNPACK_ROW_LENGTH,&row);glGetIntegerv(GL_UNPACK_ALIGNMENT,&align);
 glGetIntegerv(GL_UNPACK_SKIP_PIXELS,&skipX);glGetIntegerv(GL_UNPACK_SKIP_ROWS,&skipY);
 bool scissors=glIsEnabled(GL_SCISSOR_TEST),srgb=glIsEnabled(GL_FRAMEBUFFER_SRGB);
 GLuint texture=0,fbo=0;glGenTextures(1,&texture);GenFramebuffers(1,&fbo);
 if(texture&&fbo){
  glDisable(GL_SCISSOR_TEST);glDisable(GL_FRAMEBUFFER_SRGB);
  BindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
  glBindTexture(GL_TEXTURE_2D,texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,p.textureWidth,p.textureHeight,0,GL_BGRA,GL_UNSIGNED_BYTE,p.pixels);
  BindFramebuffer(GL_READ_FRAMEBUFFER,fbo);
  FramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
  BindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
  if(CheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE)
   BlitFramebuffer(0,0,p.textureWidth,p.textureHeight,p.x,client.bottom-p.y,p.x+p.width,
                   client.bottom-p.y-p.height,GL_COLOR_BUFFER_BIT,GL_LINEAR);
  BindFramebuffer(GL_READ_FRAMEBUFFER,src);BindFramebuffer(GL_DRAW_FRAMEBUFFER,dst);
  glBindTexture(GL_TEXTURE_2D,old);
  glPixelStorei(GL_UNPACK_ROW_LENGTH,row);glPixelStorei(GL_UNPACK_ALIGNMENT,align);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS,skipX);glPixelStorei(GL_UNPACK_SKIP_ROWS,skipY);
  BindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);
  if(scissors)glEnable(GL_SCISSOR_TEST);
  if(srgb)glEnable(GL_FRAMEBUFFER_SRGB);
 }
 if(fbo)DeleteFramebuffers(1,&fbo);
 if(texture)glDeleteTextures(1,&texture);
}
}
