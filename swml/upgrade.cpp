// Run against the practice pair, or read-only copies of legacy left/right BINs.
#define NOMINMAX
#include <windows.h>
#include "editor.h"
#include "practice.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <cassert>
#include <cstdio>
using Bin=std::string;
static Bin readBin(const char *file){
 std::ifstream f(file,std::ios::binary);assert(f);
 return Bin(std::istreambuf_iterator<char>(f),{});
}
struct Owner{
 int calls=0,mask=0;bool allow=false;
 Bin saved[2];
 static uint64_t accept(void *p,uint64_t v,uint64_t r,const CompiledTrack *items,int n){
  assert(v==3&&n>0&&n<=2);
  auto &o=*static_cast<Owner*>(p);o.calls++;o.mask=0;
  for(int i=0;i<n;i++){
   int k=int(items[i].id)-1;assert(k==0||k==1);assert(!(o.mask&(1<<k)));o.mask|=1<<k;
   Bin b((const char*)items[i].bytes,items[i].size);
   assert(b.find("-- TW-block-version 1.1.4\n")!=Bin::npos);
   assert(b.find("TW-block-")==b.rfind("TW-block-"));
   if(o.allow)o.saved[k]=std::move(b);
  }
  return o.allow?r+1:0;
 }
};
int main(int argc,char **argv){
 auto *e=twEditorCreate();assert(e);
 auto l=readBin(argc>1?argv[1]:"practice-left.bin");
 auto r=readBin(argc>2?argv[2]:"practice-right.bin");
 const std::string tag="-- TW-block-version 1.1.4\n";
 auto mark=[&](Bin &b,const std::string& s){
  auto i=b.find(tag);assert(i!=Bin::npos&&s.size()==tag.size());b.replace(i,s.size(),s);
 };
 if(argc==1){
  mark(l,"-- TW-block-version 1.0.0\n");
  mark(r,"--"+std::string(tag.size()-3,' ')+"\n");
 }
 BodyInput body=sampleBody;body.mass=400;
 TwFrame f{3,1,1,&body,1,{0,0,0,.08,0,.6,0,0,.2,0,0,0,-.12,0,0,1.09},0,0,1280,720,0,0};
 Owner o;
 auto open=[&](const Bin &a,const Bin &b,int count=2){
  TrackInput t[2]={};
  for(int i=0;i<2;i++){
   auto &p=t[i];p.id=i+1;p.mirror=i;p.position[0]=i?4:-4;p.position[2]=-10;
   auto &src=i?b:a;p.rotation[0]=p.rotation[4]=p.rotation[8]=1;
   p.bin=(const uint8_t*)src.data();p.size=int(src.size());
  }
  ++f.revision;int calls=o.calls;
  assert(twEditorLoad(e,3,f.revision,t,count)==TW_USED&&twEditorFrame(e,&f)==TW_USED);
  assert(calls==o.calls);
 };
 auto send=[&](int kind,double x=0,double y=0){
  TwInput p{3,f.revision,1,kind,1,0,0,x,y};
  return twEditorEvent(e,&p,Owner::accept,&o);
 };
 open(l,r);
 assert(send(TW_TOGGLE)==TW_USED&&o.calls==1&&!o.saved[0].size());
 assert(send(TW_TOGGLE)==TW_USED&&o.calls==1);
 o.allow=true;
 assert(send(TW_TOGGLE)==TW_APPLIED&&o.calls==2&&o.mask==3);
 assert(send(TW_ENTER)==TW_STALE);
 auto a=o.saved[0],b=o.saved[1];open(a,b);
 assert(send(TW_TOGGLE)==TW_USED&&send(TW_TOGGLE)==TW_USED&&o.calls==2);
 open(a,r);
 assert(send(TW_TOGGLE)==TW_APPLIED&&o.calls==3&&o.mask==2);
 open(l,b);
 assert(send(TW_TOGGLE)==TW_APPLIED&&o.calls==4&&o.mask==1);
 mark(a,"-- TW-block-version 9.0.0\n");open(a,r);
 assert(send(TW_TOGGLE)==TW_USED&&send(TW_ENTER)==TW_REJECTED&&o.calls==4);
 open(l,b,1);
 assert(send(TW_TOGGLE)==TW_APPLIED&&o.calls==5&&o.mask==1);
 if(argc==1){
  open(l,r);
  double xy[2]={};
  assert(twEditorParts(e,[](void *arg,const TwPart*p){
   auto *d=(double*)arg;
   if(!d[0]&&p->track==1&&p->slot==0){
    auto m=p->vehicleTransform;double z=1.09+.08*m[12];
    d[0]=640*(1+(.2*m[14]-.12)/z);d[1]=360*(1-.6*m[13]/z);
   }
  },xy)>0);
  assert(send(TW_DOWN,xy[0],xy[1])==TW_APPLIED&&o.calls==6&&o.mask==3);
  puts("PASS Alt-click starts legacy upgrade");
 }
 twEditorDestroy(e);
 puts("PASS passive, rejection, retry, linked upgrade, stale revision, reopen, mixed versions, future guard, single side");
}
