// Regression: mirrored 8-road/3-return practice pair, 100 mm pitch, long idler drag.
#define NOMINMAX
#include <windows.h>
#include "editor.h"
#include "practice.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>
#include <string>
#include <cmath>
using Bytes=std::vector<uint8_t>;
struct Result {
 Bytes side[2];
 static uint64_t commit(void *ptr,uint64_t,uint64_t rev,const CompiledTrack *items,int n){
  assert(n==2);
  auto &r=*static_cast<Result*>(ptr);
  for(int k=0;k<2;k++){
   auto &t=items[k];assert(t.id==uint64_t(k+1));
   printf("compiled %d: %d bytes\n",k,t.size);
   assert(t.size>100000&&t.size<1999900);
   r.side[k].assign(t.bytes,t.bytes+t.size);
  }
  return rev+1;
 }
};
static void savePanel(TwPanel p,const char *path="inspector.bmp"){
 BITMAPFILEHEADER fh={};BITMAPINFOHEADER bi={};
 int bytes=p.textureWidth*p.textureHeight*4;
 fh.bfType=0x4d42;fh.bfOffBits=sizeof(fh)+sizeof(bi);fh.bfSize=fh.bfOffBits+bytes;
 bi.biSize=sizeof(bi);bi.biWidth=p.textureWidth;bi.biHeight=-p.textureHeight;bi.biPlanes=1;bi.biBitCount=32;
 std::ofstream file(path,std::ios::binary);file.write((const char*)&fh,sizeof(fh));file.write((const char*)&bi,sizeof(bi));file.write((const char*)p.pixels,bytes);
 assert(file.good());
}
int main(){
 setbuf(stdout,nullptr);
 TrackInput t[2]={};Bytes data[2];
 for(int i=0;i<2;i++){
  std::ifstream f(i?"practice-right.bin":"practice-left.bin",std::ios::binary);
  assert(f);data[i].assign(std::istreambuf_iterator<char>(f),{});
  auto &p=t[i];p.id=i+1;p.mirror=i;p.position[0]=i?4:-4;p.position[2]=-10;
  p.rotation[0]=p.rotation[4]=p.rotation[8]=1;p.bin=data[i].data();p.size=int(data[i].size());
 }
 auto e=twEditorCreate();assert(e);
 TwFrame frame{3,1,1,&sampleBody,1,{0,0,0,.08,0,.6,0,0,.2,0,0,0,-.12,0,0,1.09},0,0,1280,720,0,0};
 Result result;
 auto start=[&](){
  assert(twEditorLoad(e,3,frame.revision,t,2)==TW_USED&&twEditorFrame(e,&frame)==TW_USED);
 };
 start();
 auto send=[&](int k,int x=0,int y=0,int ch=0){
  TwInput p{3,frame.revision,frame.frame,k,0,0,ch,double(x+916),double(y)};
  return twEditorEvent(e,&p,Result::commit,&result);
 };
 auto status=[&](){TwStatus s{};assert(twEditorStatus(e,&s));return s;};
 auto click=[&](int x,int y){int a=send(TW_DOWN,x,y),b=send(TW_UP);return a==TW_USED&&b==TW_USED;};
 auto type=[&](int y,const char* digits){
  assert(click(266,y)&&status().typing);
  for(auto c:std::string(digits))assert(send(TW_CHAR,0,0,c)==TW_USED);
  return send(TW_ENTER);
 };
 auto links=[&](){
  int n[2]={};
  assert(twEditorParts(e,[](void *arg,const TwPart*p){
   if(p->slot==1)++static_cast<int*>(arg)[p->track-1];
  },n)>0);
  assert(n[0]==n[1]);return n[0];
 };
 assert(send(TW_TOGGLE)==TW_USED&&click(132,260)&&status().linked);
 assert(click(131,198)&&status().tab==3&&type(270,"510")==TW_USED&&type(370,"100")==TW_USED);
 assert(click(40,198)&&status().tab==5);
 int r=type(270,"9210");printf("9210 mm result %d, %d links\n",r,links());
 assert(r==TW_USED);
 r=type(270,"10000");printf("10000 mm result %d, %d links\n",r,links());
 assert(r==TW_USED&&links()>208);
 // Button-up outside the window: next click must still select a different tab.
 send(TW_DOWN,298,302);
 assert(status().dragging);
 bool switched=click(131,198);printf("next tab after missed release: %d, dragging=%d\n",switched,status().dragging);
 assert(switched&&!status().dragging&&status().tab==3);
 assert(click(40,198)&&type(270,"15000")==TW_USED&&links()>300);
 int maxLinks=links();
 assert(send(TW_UNDO)==TW_USED&&links()<maxLinks);
 assert(type(270,"15000")==TW_USED&&links()==maxLinks);
 TwPanel panel{};
 assert(click(320,198)&&status().tab==27);
 assert(twEditorPanel(e,&panel));savePanel(panel,"arms-off.bmp");
 assert(click(145,370)&&twEditorPanel(e,&panel));savePanel(panel,"arms-on.bmp");
 assert(click(178,198)&&status().tab==23&&twEditorPanel(e,&panel));savePanel(panel,"mechanism.bmp");
 assert(click(320,198)&&click(145,370)); // restore arm setting
 assert(click(125,270)); // gapped shoes
 assert(send(TW_DOWN,125,270)==TW_REJECTED); // split exceeds 512 parts
 assert(send(TW_UP)==TW_USED&&!status().dragging&&links()==maxLinks);
 assert(twEditorPanel(e,&panel));savePanel(panel,"part-limit.bmp");
 assert(click(40,198)&&status().tab==5);
 assert(send(TW_UNDO)==TW_USED&&links()==maxLinks);
 assert(send(TW_ENTER)==TW_APPLIED);
 twEditorDestroy(e);e=twEditorCreate();frame.revision++;
 for(int i=0;i<2;i++){t[i].bin=result.side[i].data();t[i].size=int(result.side[i].size());}
 start();assert(links()==maxLinks);
 assert(send(TW_TOGGLE)==TW_USED&&click(132,260)&&status().linked);
 assert(click(131,198)&&type(370,"110")==TW_USED&&links()<maxLinks);
 // Older edits still exist when the rolling 40-step undo history is exhausted.
 for(int i=0;i<42;i++)assert(type(370,std::to_string(111+i).c_str())==TW_USED);
 for(int i=0;i<40;i++)assert(send(TW_UNDO)==TW_USED);
 assert(status().dirty);const int retained=links();
 assert(send(TW_TOGGLE)==TW_USED&&!status().panel&&status().dirty);
 assert(send(TW_TOGGLE)==TW_USED&&status().panel&&links()==retained);
 assert(send(TW_ESCAPE)==TW_USED&&!status().dirty);
 puts("PASS truncated history retains older draft edits on close and reopen");
 twEditorDestroy(e);puts("PASS long pair: input recovery, undo, apply, reopen, full link count");
}
