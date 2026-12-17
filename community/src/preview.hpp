#pragma once
// Workbench-only preview. The game's color receives only visible fragments;
// depth is read-only and all track-on-track visibility is resolved privately.
namespace preview {
using present::proc;
struct Renderer {
 struct Shape {GLuint vao=0,vbo=0,ibo=0;int count=0;};
 using Model=std::array<Shape,3>;
 std::vector<Model> models;
 HGLRC context=nullptr;
 GLuint program=0,resolve=0,fbo=0,rgba=0,depth=0,sampler=0;
 int width=0,height=0,clipLoc=-1,modelLoc=-1,selection=-1,range=-1;
 bool failed=false;
#define TW_PROC(n,t) PFNGL##t##PROC n=proc<PFNGL##t##PROC>("gl" #n)
 TW_PROC(CreateProgram,CREATEPROGRAM);
 TW_PROC(CreateShader,CREATESHADER);
 TW_PROC(ShaderSource,SHADERSOURCE);
 TW_PROC(CompileShader,COMPILESHADER);
 TW_PROC(GetShaderiv,GETSHADERIV);
 TW_PROC(AttachShader,ATTACHSHADER);
 TW_PROC(LinkProgram,LINKPROGRAM);
 TW_PROC(GetProgramiv,GETPROGRAMIV);
 TW_PROC(DeleteShader,DELETESHADER);
 TW_PROC(UseProgram,USEPROGRAM);
 TW_PROC(GetUniformLocation,GETUNIFORMLOCATION);
 TW_PROC(GenVertexArrays,GENVERTEXARRAYS);
 TW_PROC(BindVertexArray,BINDVERTEXARRAY);
 TW_PROC(DeleteVertexArrays,DELETEVERTEXARRAYS);
 TW_PROC(GenBuffers,GENBUFFERS);
 TW_PROC(BindBuffer,BINDBUFFER);
 TW_PROC(BufferData,BUFFERDATA);
 TW_PROC(DeleteBuffers,DELETEBUFFERS);
 TW_PROC(EnableVertexAttribArray,ENABLEVERTEXATTRIBARRAY);
 TW_PROC(VertexAttribPointer,VERTEXATTRIBPOINTER);
 TW_PROC(UniformMatrix4fv,UNIFORMMATRIX4FV);
 TW_PROC(Uniform1i,UNIFORM1I);
 TW_PROC(BindFramebuffer,BINDFRAMEBUFFER);
 TW_PROC(DeleteProgram,DELETEPROGRAM);
 TW_PROC(GetShaderInfoLog,GETSHADERINFOLOG);
 TW_PROC(Uniform3f,UNIFORM3F);
 TW_PROC(ActiveTexture,ACTIVETEXTURE);
 TW_PROC(BindSampler,BINDSAMPLER);
 TW_PROC(GenSamplers,GENSAMPLERS);
 TW_PROC(SamplerParameteri,SAMPLERPARAMETERI);
 TW_PROC(DeleteSamplers,DELETESAMPLERS);
 TW_PROC(GenFramebuffers,GENFRAMEBUFFERS);
 TW_PROC(DeleteFramebuffers,DELETEFRAMEBUFFERS);
 TW_PROC(CheckFramebufferStatus,CHECKFRAMEBUFFERSTATUS);
 TW_PROC(FramebufferTexture2D,FRAMEBUFFERTEXTURE2D);
 TW_PROC(FramebufferRenderbuffer,FRAMEBUFFERRENDERBUFFER);
 TW_PROC(BindRenderbuffer,BINDRENDERBUFFER);
 TW_PROC(GenRenderbuffers,GENRENDERBUFFERS);
 TW_PROC(DeleteRenderbuffers,DELETERENDERBUFFERS);
 TW_PROC(RenderbufferStorage,RENDERBUFFERSTORAGE);
 TW_PROC(ClearBufferfv,CLEARBUFFERFV);
#undef TW_PROC
 GLuint link(const char *vs,const char *fs){
  GLuint p=CreateProgram();
  if(!p)return 0;
  for(auto src:{vs,fs}){
   GLuint s=CreateShader(src==vs?GL_VERTEX_SHADER:GL_FRAGMENT_SHADER);
   if(!s){DeleteProgram(p);return 0;}
   ShaderSource(s,1,&src,nullptr);CompileShader(s);
   GLint ok=0;GetShaderiv(s,GL_COMPILE_STATUS,&ok);
   if(!ok){
    char msg[512]={};GetShaderInfoLog(s,sizeof msg,nullptr,msg);note("GL shader: %s",msg);
    DeleteShader(s);DeleteProgram(p);return 0;
   }
   AttachShader(p,s);DeleteShader(s);
  }
  LinkProgram(p);GLint ok=0;GetProgramiv(p,GL_LINK_STATUS,&ok);
  if(!ok){DeleteProgram(p);return 0;}
  return p;
 }
 bool setup(){
  auto ctx=wglGetCurrentContext();
  if(!ctx||failed)return false;
  if(program)return context==ctx;
  context=ctx;
  if(!CreateProgram||
     !CreateShader||
     !ShaderSource||
     !CompileShader||
     !GetShaderiv||
     !AttachShader||
     !LinkProgram||
     !GetProgramiv||
     !DeleteShader||
     !UseProgram||
     !GetUniformLocation||
     !GenVertexArrays||
     !BindVertexArray||
     !DeleteVertexArrays||
     !GenBuffers||
     !BindBuffer||
     !BufferData||
     !DeleteBuffers||
     !EnableVertexAttribArray||
     !VertexAttribPointer||
     !UniformMatrix4fv||
     !Uniform1i||
     !BindFramebuffer||
     !DeleteProgram||
     !GetShaderInfoLog||
     !Uniform3f||
     !ActiveTexture||
     !BindSampler||
     !GenSamplers||
     !SamplerParameteri||
     !DeleteSamplers||
     !GenFramebuffers||
     !DeleteFramebuffers||
     !CheckFramebufferStatus||
     !FramebufferTexture2D||
     !FramebufferRenderbuffer||
     !BindRenderbuffer||
     !GenRenderbuffers||
     !DeleteRenderbuffers||
     !RenderbufferStorage||
     !ClearBufferfv)return false;
  program=link(R"(#version 330 core
   layout(location=0) in vec3 pos;
   layout(location=1) in vec4 col;
   layout(location=2) in vec3 norm;
   uniform mat4 clip,model;
   uniform int selected;
   out vec3 color;
   void main(){
    vec4 p=clip*vec4(pos,1);
    // Positive view-space distance in w. Private near plane = 25 mm.
    gl_Position=vec4(p.xy,p.w-.05,p.w);
    vec3 N=normalize(transpose(inverse(mat3(model)))*norm);
    float key=max(0.,dot(N,normalize(vec3(-.48,.81,.32))));
    float fill=max(0.,dot(N,normalize(vec3(.71,.44,-.54))));
    vec3 albedo=col.rgb*.88+.055;
    if(selected!=0)albedo=mix(albedo,vec3(.08,.79,1.),.57);
    color=albedo*(.62+.54*key+.35*fill+.10*N.y);
   })",R"(#version 330 core
   in vec3 color;
   uniform sampler2D sceneDepth;
   uniform vec3 bounds;
   out vec4 frag;
   void main(){
    if(bounds.y>0.){
     float d=texelFetch(sceneDepth,ivec2(gl_FragCoord.xy),0).r;
     float z=1./gl_FragCoord.w;
     float surface=(pow(1.+bounds.y*bounds.z,d)-1.)/bounds.z;
     if(z<bounds.x||z>surface+.0015)discard;
    }
    frag=vec4(color,1.);
   })");
  resolve=link(R"(#version 330 core
   void main(){
    vec2 v=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(v*2.-1.,0.,1.);
   })",R"(#version 330 core
   uniform sampler2D layer;
   uniform int hdr;
   out vec4 frag;
   void main(){
    vec4 c=texelFetch(layer,ivec2(gl_FragCoord.xy),0);
    if(c.a<.5)discard;
    frag=vec4(hdr==0?c.rgb:pow(c.rgb,vec3(2.2)),1.);
   })");
  if(!program||!resolve){failed=true;return false;}
  clipLoc=GetUniformLocation(program,"clip");modelLoc=GetUniformLocation(program,"model");
  selection=GetUniformLocation(program,"selected");range=GetUniformLocation(program,"bounds");
  GenSamplers(1,&sampler);SamplerParameteri(sampler,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  SamplerParameteri(sampler,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  return sampler!=0;
 }
 void dropSurface(){
  if(fbo)DeleteFramebuffers(1,&fbo);
  if(rgba)glDeleteTextures(1,&rgba);
  if(depth)DeleteRenderbuffers(1,&depth);
  fbo=rgba=depth=0;width=height=0;
 }
 void release(){
  if(context&&context==wglGetCurrentContext()){
   for(auto &model:models)for(auto &m:model){
    if(m.vao)DeleteVertexArrays(1,&m.vao);
    if(m.vbo)DeleteBuffers(1,&m.vbo);
    if(m.ibo)DeleteBuffers(1,&m.ibo);
   }
   dropSurface();
   if(sampler)DeleteSamplers(1,&sampler);
   if(program)DeleteProgram(program);
   if(resolve)DeleteProgram(resolve);
  }
  program=resolve=sampler=fbo=rgba=depth=0;context=nullptr;models.clear();failed=false;
 }
 // Stock meshes have clockwise triangles when viewed from outside. Orient
 // each triangle to the authored normals once, on a private decoded copy.
 static void orient(tw::Mesh &mesh){
  for(size_t i=0;i<mesh.indices.size();i+=3){
   auto *idx=&mesh.indices[i];
   const auto &a=mesh.vertices[idx[0]],&b=mesh.vertices[idx[1]],&c=mesh.vertices[idx[2]];
   const double x=b.x-a.x,y=b.y-a.y,z=b.z-a.z,u=c.x-a.x,v=c.y-a.y,w=c.z-a.z;
   double dot=(y*w-z*v)*(a.nx+b.nx+c.nx)+(z*u-x*w)*(a.ny+b.ny+c.ny)+(x*v-y*u)*(a.nz+b.nz+c.nz);
   if(dot<0)std::swap(idx[1],idx[2]);
  }
 }
bool upload(const std::vector<Bytes> &data){
 release();if(!setup())return false;
 std::vector<tw::Models> cpu;
 for(const auto &b:data){
  TrackInput t{};tw::Envelope env;Bytes tmp;
  t.bin=b.data();t.size=int(b.size());if(!env.decode(t,tmp))return false;
  cpu.emplace_back(t.bin,t.size);
 }
 models.resize(cpu.size());
 GLint vao=0,array=0;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&array);
 for(size_t i=0;i<cpu.size();i++)for(int j=0;j<3;j++){
  auto &m=models[i][j];auto &src=cpu[i].meshes[j];orient(src);m.count=int(src.indices.size());
  GenVertexArrays(1,&m.vao);BindVertexArray(m.vao);
  GenBuffers(1,&m.vbo);BindBuffer(GL_ARRAY_BUFFER,m.vbo);
  BufferData(GL_ARRAY_BUFFER,src.vertices.size()*sizeof(tw::Vertex),src.vertices.data(),GL_STATIC_DRAW);
  GenBuffers(1,&m.ibo);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.ibo);
  BufferData(GL_ELEMENT_ARRAY_BUFFER,2*m.count,src.indices.data(),GL_STATIC_DRAW);
  for(int k=0;k<3;k++)EnableVertexAttribArray(k);
  VertexAttribPointer(0,3,GL_FLOAT,0,28,nullptr);VertexAttribPointer(1,4,GL_UNSIGNED_BYTE,1,28,(void*)12);
  VertexAttribPointer(2,3,GL_FLOAT,0,28,(void*)16);
 }
 BindVertexArray(vao);BindBuffer(GL_ARRAY_BUFFER,array);return true;
}

 struct State {
  Renderer &r;
  GLint dst,pg,vao,view[4],rb,tex,unit,sample,unpack,func,front,cull;
  GLboolean mask[4],write;
  GLdouble limits[2];
  static constexpr GLenum caps[]={GL_SCISSOR_TEST,GL_CULL_FACE,GL_FRAMEBUFFER_SRGB,GL_DEPTH_TEST,
   GL_BLEND,GL_STENCIL_TEST,GL_POLYGON_OFFSET_FILL,GL_RASTERIZER_DISCARD,GL_SAMPLE_ALPHA_TO_COVERAGE};
  GLboolean enabled[sizeof(caps)/sizeof(GLenum)]{};
  explicit State(Renderer &renderer):r(renderer){
   glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&dst);glGetIntegerv(GL_CURRENT_PROGRAM,&pg);
   glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_VIEWPORT,view);
   glGetIntegerv(GL_RENDERBUFFER_BINDING,&rb);glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);
   glGetIntegerv(GL_ACTIVE_TEXTURE,&unit);r.ActiveTexture(GL_TEXTURE0);
   glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex);glGetIntegerv(GL_SAMPLER_BINDING,&sample);
   glGetIntegerv(GL_DEPTH_FUNC,&func);glGetDoublev(GL_DEPTH_RANGE,limits);
   glGetIntegerv(GL_FRONT_FACE,&front);glGetIntegerv(GL_CULL_FACE_MODE,&cull);
   glGetBooleanv(GL_COLOR_WRITEMASK,mask);glGetBooleanv(GL_DEPTH_WRITEMASK,&write);
   for(size_t i=0;i<std::size(caps);++i){enabled[i]=glIsEnabled(caps[i]);glDisable(caps[i]);}
  }
  ~State(){
   r.BindFramebuffer(GL_DRAW_FRAMEBUFFER,dst);r.BindRenderbuffer(GL_RENDERBUFFER,rb);
   r.BindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);glBindTexture(GL_TEXTURE_2D,tex);
   r.BindSampler(0,sample);r.ActiveTexture(unit);r.BindVertexArray(vao);r.UseProgram(pg);
   glViewport(view[0],view[1],view[2],view[3]);glFrontFace(front);glCullFace(cull);
   glDepthRange(limits[0],limits[1]);glDepthFunc(func);glDepthMask(write);
   glColorMask(mask[0],mask[1],mask[2],mask[3]);
   for(size_t i=0;i<std::size(caps);++i)if(enabled[i])glEnable(caps[i]);else glDisable(caps[i]);
  }
 };
 bool surface(int w,int h){
  if(fbo&&width==w&&height==h){BindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);return true;}
  dropSurface();
  GenFramebuffers(1,&fbo);GenRenderbuffers(1,&depth);glGenTextures(1,&rgba);
  if(!fbo||!depth||!rgba){dropSurface();return false;}
  BindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);BindRenderbuffer(GL_RENDERBUFFER,depth);
  RenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
  FramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
  BindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glBindTexture(GL_TEXTURE_2D,rgba);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  FramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,rgba,0);
  if(CheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){dropSurface();return false;}
  width=w;height=h;return true;
 }
 // For a perspective camera the projected winding of an outward, visible
 // face has the opposite sign to det(rows X,Y,W). Includes mirrored hubs.
 static double orientation(const tw::Matrix &m){
  return m[0]*(m[5]*m[11]-m[9]*m[7])-m[4]*(m[1]*m[11]-m[9]*m[3])+m[8]*(m[1]*m[7]-m[5]*m[3]);
 }
 bool paint(TwEditor *e,const tw::Matrix &vp,int w,int h,const swml_render_scene *scene=nullptr){
  if(failed||models.empty()||context!=wglGetCurrentContext()||w<=0||h<=0)return false;
  State restore(*this);
  if(!surface(w,h)){failed=true;note("Preview framebuffer unavailable (%d x %d)",w,h);return false;}
  glViewport(0,0,w,h);glColorMask(1,1,1,1);glDepthMask(1);
  const GLfloat clear[4]={},one=1;ClearBufferfv(GL_COLOR,0,clear);ClearBufferfv(GL_DEPTH,0,&one);
  glDepthRange(0,1);glDepthFunc(GL_LESS);glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
  BindSampler(0,sampler);glBindTexture(GL_TEXTURE_2D,scene?scene->depth_texture:0);
  UseProgram(program);
  if(scene)Uniform3f(range,scene->near_plane,scene->far_plane,scene->depth_log_c);
  else Uniform3f(range,0,0,0);
  struct Pass {Renderer &r;const tw::Matrix &vp;} pass{*this,vp};
  twEditorParts(e,[](void *ctx,const TwPart *p){
   auto &b=*static_cast<Pass*>(ctx);auto &r=b.r;
   if(!p->track||p->track>r.models.size()||p->slot<0||p->slot>2)return;
   auto m=tw::multiply(b.vp.data(),p->vehicleTransform);
   double det=orientation(m);if(!(std::abs(det)>1e-14))return;
   glFrontFace(det>0?GL_CW:GL_CCW);
   auto &mesh=r.models[p->track-1][p->slot];r.BindVertexArray(mesh.vao);
   GLfloat mat[16];std::transform(m.begin(),m.end(),mat,[](double v){return GLfloat(v);});r.UniformMatrix4fv(r.clipLoc,1,GL_FALSE,mat);
   std::transform(p->vehicleTransform,p->vehicleTransform+16,mat,[](double v){return GLfloat(v);});r.UniformMatrix4fv(r.modelLoc,1,GL_FALSE,mat);
   r.Uniform1i(r.selection,p->selected);
   glDrawElements(GL_TRIANGLES,mesh.count,GL_UNSIGNED_SHORT,nullptr);
  },&pass);
  glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDepthMask(0);glColorMask(1,1,1,0);
  BindFramebuffer(GL_DRAW_FRAMEBUFFER,scene?scene->color_framebuffer:0);
  glBindTexture(GL_TEXTURE_2D,rgba);UseProgram(resolve);BindVertexArray(models[0][0].vao);
  Uniform1i(GetUniformLocation(resolve,"hdr"),scene?1:0);glDrawArrays(GL_TRIANGLES,0,3);
  return true;
 }
};
inline Renderer &gpu(){static Renderer r;return r;}
}
