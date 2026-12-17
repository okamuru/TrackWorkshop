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

   assert(t.size>100000&&t.size<1999900);
   r.side[k].assign(t.bytes,t.bytes+t.size);
  }
  return rev+1;
 }
};
#include <psapi.h>
int main(int argc,char **argv){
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
 // Exercise one live editor instance, feeding each result back into the next cycle.
 const int seconds=argc>1?atoi(argv[1]):300;
 assert(seconds>0&&seconds<=3600);
 ULONGLONG began=GetTickCount64();int cycle=0,expected=0;
 SIZE_T baseline=0,peak=0;DWORD initialHandles=0;
 do{
  if(expected)assert(links()==expected);
  assert(send(TW_TOGGLE)==TW_USED&&click(132,260)&&status().linked);
  assert(click(131,198)&&status().tab==3);
  if(!cycle)assert(type(270,"510")==TW_USED&&type(370,"100")==TW_USED);
  assert(click(40,198)&&status().tab==5);
  const auto span=std::to_string((cycle%2?9250:12000)+cycle%211);
  assert(type(270,span.c_str())==TW_USED);
  expected=links();assert(expected>205);
  assert(type(270,"15000")==TW_USED&&links()>expected);
  assert(send(TW_UNDO)==TW_USED&&links()==expected);
  TwPanel panel{};
  assert(twEditorPanel(e,&panel)&&panel.pixels);
  assert(send(TW_TOGGLE)==TW_USED&&!status().panel);
  assert(send(TW_TOGGLE)==TW_USED&&status().panel&&status().linked);
  assert(send(TW_ENTER)==TW_APPLIED);
  frame.revision++;frame.frame++;
  for(int i=0;i<2;i++){
   data[i].swap(result.side[i]);t[i].bin=data[i].data();t[i].size=int(data[i].size());
  }
  start();assert(links()==expected);++cycle;
  PROCESS_MEMORY_COUNTERS_EX mem{};DWORD handles=0;
  assert(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&mem,sizeof mem));
  assert(GetProcessHandleCount(GetCurrentProcess(),&handles));
  if(cycle==10){baseline=mem.PrivateUsage;initialHandles=handles;}
  if(cycle>10){
   peak=std::max(peak,mem.PrivateUsage);
   assert(mem.PrivateUsage<=baseline+64*1024*1024&&handles<=initialHandles+8);
  }
  if(cycle==1||cycle%10==0)
    printf("cycle=%d elapsed=%llums span=%s links=%d private=%lluKiB handles=%lu\n",cycle,GetTickCount64()-began,span.c_str(),expected,mem.PrivateUsage/1024,handles);
 }while(GetTickCount64()-began<1000ull*seconds||cycle<12);
 twEditorDestroy(e);
 printf("PASS paired edit, panel, undo, apply, reload cycles=%d elapsed=%llums baseline=%lluKiB peak=%lluKiB\n",cycle,GetTickCount64()-began,baseline/1024,peak/1024);
}
