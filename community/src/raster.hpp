#pragma once
#include "workshop.h"
#include <algorithm>
#include <array>
#include <vector>
#include <limits>
#include <string>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <stdexcept>

namespace tw {
using std::min;
using std::max;
using Color=uint32_t;
using Matrix=std::array<double,16>;
struct Vec { double x,y,z; };
inline Vec apply(const double *m,Vec a) {
 return {m[0]*a.x+m[4]*a.y+m[8]*a.z+m[12],m[1]*a.x+m[5]*a.y+m[9]*a.z+m[13],m[2]*a.x+m[6]*a.y+m[10]*a.z+m[14]};
}
inline Matrix multiply(const double *a,const double *b){
 Matrix m={};
 for(int c=0;c<4;c++)for(int r=0;r<4;r++)for(int k=0;k<4;k++)m[4*c+r]+=a[4*k+r]*b[4*c+k];
 return m;
}
struct Reader {
 const unsigned char *p;size_t n;
 const unsigned char *take(size_t k){if(k>n)throw std::runtime_error("Truncated BIN");auto start=p;p+=k;n-=k;return start;}
 template<typename T>T read(){T val;std::memcpy(&val,take(sizeof(T)),sizeof(T));return val;}
 std::string str(){
  auto last=static_cast<const unsigned char *>(memchr(p,0,n));
  if(!last)throw std::runtime_error("Malformed BIN");
  size_t size=last-p;return std::string(reinterpret_cast<const char*>(take(size+1)),size);
 }
};
struct Vertex {float x,y,z;uint8_t r,g,b,a;float nx,ny,nz;};
static_assert(sizeof(Vertex)==28,"mesh format");
struct Mesh {std::vector<Vertex> vertices;std::vector<uint16_t> indices;};
struct Models {
 Mesh meshes[3];
 explicit Models(const uint8_t *bin,size_t len){
  Reader r{bin,len};if(r.read<uint32_t>()!=len-4)throw std::runtime_error("BIN size");
  r.str();int count=r.read<uint16_t>();
  const char *names[]={"stock_roller.mesh","stock_link.mesh","stock_drive.mesh"};
  while(count--){
   auto name=r.str();size_t n=r.read<uint32_t>();Reader chunk{r.take(n),n};
   for(int j=0;j<3;j++)if(name==names[j]){
    auto &mesh=meshes[j];chunk.take(8);int nv=chunk.read<uint16_t>();chunk.take(4);
    for(int i=0;i<nv;i++){
     Vertex v=chunk.read<Vertex>();
     if(!(std::abs(v.x)<=5&&std::abs(v.y)<=5&&std::abs(v.z)<=5))throw std::runtime_error("Vertex");
     mesh.vertices.push_back(v);
    }
    auto ni=chunk.read<uint32_t>();if(ni%3||ni>500000)throw std::runtime_error("Mesh index count");
    while(ni--){auto idx=chunk.read<uint16_t>();if(idx>=nv)throw std::runtime_error("Index");mesh.indices.push_back(idx);}
   }
  }
  for(auto &m:meshes)if(m.indices.empty())throw std::runtime_error("Missing Workshop mesh");
 }
};
struct Projected {float x,y,d;};
inline Projected project(const double *m,Vec point,int w,int h){
 Vec p=apply(m,point);
 const double depth=m[3]*point.x+m[7]*point.y+m[11]*point.z+m[15];
 if(!(depth>.001&&std::isfinite(depth)&&std::abs(p.x)<depth*100&&std::abs(p.y)<depth*100))return {};
 return {float((1+p.x/depth)*.5*w),float((1-p.y/depth)*.5*h),float(1/depth)};
}
inline uint32_t rgb(int r,int g,int b){return uint32_t((std::clamp(r,0,255)<<16)|(std::clamp(g,0,255)<<8)|std::clamp(b,0,255));}
inline float edge(Projected a,Projected b,float x,float y){return (x-a.x)*(b.y-a.y)-(y-a.y)*(b.x-a.x);}
struct Buffer {
 int w=0,h=0;
 std::vector<Color> colors;
 std::vector<float> depth;
 std::vector<Projected> scratch;
 void resize(int width,int height){
  if(width<=0||height<=0||width>8192||height>8192)throw std::runtime_error("Viewport");
  w=width;h=height;colors.resize(w*h);depth.resize(w*h);
  std::fill(depth.begin(),depth.end(),0.f);
  for(int y=0;y<h;y++){
   int light=int(22*(1-std::abs(2.*y/h-1)));
   Color color=rgb(25+light,33+light,39+light);
   std::fill_n(colors.data()+y*w,w,color);
  }
 }
 void triangle(Projected a,Projected b,Projected c,Color color){
  if(a.d<=0||b.d<=0||c.d<=0)return;
  float area=edge(a,b,c.x,c.y);if(std::abs(area)<.001f)return;
  int x1=max(0,int(std::floor(min({a.x,b.x,c.x})))),x2=min(w-1,int(max({a.x,b.x,c.x})));
  int y1=max(0,int(std::floor(min({a.y,b.y,c.y})))),y2=min(h-1,int(max({a.y,b.y,c.y})));
  for(int y=y1;y<=y2;y++)for(int x=x1;x<=x2;x++){
   float u=edge(b,c,x+.5f,y+.5f)/area,v=edge(c,a,x+.5f,y+.5f)/area;
   if(u<0||v<0||u+v>1)continue;
   float z=c.d+u*(a.d-c.d)+v*(b.d-c.d);
   int at=y*w+x;if(z<=depth[at])continue;
   depth[at]=z;colors[at]=color;
  }
 }
 void draw(const Mesh &m,const Matrix &clip,const PreviewMesh &part,bool selected){
  auto &ix=m.indices;auto &vx=m.vertices;
  auto mat=multiply(clip.data(),part.transform);
  scratch.resize(vx.size());
  for(size_t i=0;i<vx.size();i++)scratch[i]=project(mat.data(),{vx[i].x,vx[i].y,vx[i].z},w,h);
  for(size_t t=0;t<ix.size();t+=3){
   int ia=ix[t],ib=ix[t+1],ic=ix[t+2];const Vertex &v=vx[ia];
   Vec n=apply(part.transform,{v.nx,v.ny,v.nz});
   n.x-=part.transform[12];n.y-=part.transform[13];n.z-=part.transform[14];
   double norm=sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
   double light=(norm>1e-6&&std::isfinite(norm))?(.90+.48*n.y/norm+.24*std::abs(n.x)/norm-.15*n.z/norm):.9;
   auto col=rgb(int(v.r*light*.98),int(v.g*light*1.03)+(selected?36:0),int(v.b*light*1.09)+(selected?43:0));
   triangle(scratch[ia],scratch[ib],scratch[ic],col);
  }
 }
 void track(Workshop *document,int side,const Models &models,const Matrix &clip,int selected){
  PreviewMesh p;
  for(int i=0;workshopMesh(document,side,i,&p);i++)
   if(p.mesh>=0&&p.mesh<3)draw(models.meshes[p.mesh],clip,p,i==selected);
 }
};
}
