// Exercise the same editor ABI against the normal single-body practice frame.
#include "editor.h"
#include "practice.h"
#include <fstream>
#include <vector>
#include <string>
#include <iostream>
#include <filesystem>
#define CHECK(x) do{if(!(x)){std::cerr<<"Practice failure "<<__LINE__<<std::endl;return 1;}}while(0)
using Bytes=std::vector<uint8_t>;
struct Pair {
 Bytes tracks[2];
 static uint64_t accept(void *user,uint64_t id,uint64_t rev,const CompiledTrack *items,int n){
  if(id!=1||(rev!=1&&rev!=2)||n!=2||items[0].id!=1||items[1].id!=2)return 0;
  Pair both;
  for(int i=0;i<2;i++)both.tracks[i].assign(items[i].bytes,items[i].bytes+items[i].size);
  *static_cast<Pair*>(user)=std::move(both);return rev+1;
 }
};
int main(){
 std::ifstream f("tw_drive_hub.bin",std::ios::binary);
 Bytes bin(std::istreambuf_iterator<char>(f),{});CHECK(bin.size()>1000&&bin[4]==1);
 for(auto name:{"practice-left.bin","practice-right.bin"})CHECK(!std::filesystem::exists(name));
 TrackInput t[2]={};
 for(int i=0;i<2;i++){
  t[i].id=i+1;t[i].mirror=i;t[i].position[0]=i?4:-4;t[i].position[2]=-10;
  t[i].rotation[0]=t[i].rotation[4]=t[i].rotation[8]=1;t[i].bin=bin.data();t[i].size=int(bin.size());
 }
 TwEditor *e=twEditorCreate();CHECK(e&&twEditorLoad(e,1,1,t,2)==TW_USED);
 TwFrame scene={1,1,1,&sampleBody,1,{0,0,0,.08,0,.6,0,0,.2,0,0,0,0,0,0,1.08},0,0,1600,900,0,0};
 CHECK(twEditorFrame(e,&scene)==TW_USED);
 Pair out;
 auto send=[&](int kind,int x=0,int y=0,int ch=0){
  TwInput p={1,scene.revision,1,kind,1,1,ch,double(x),double(y)};
  return twEditorEvent(e,&p,Pair::accept,&out);
 };
 CHECK(send(TW_DOWN,400,450)==TW_USED&&send(TW_UP)==TW_USED);
 TwStatus s={};CHECK(twEditorStatus(e,&s)&&s.editing&&s.linked&&s.measurement);
 auto click=[&](int x,int y){return send(TW_DOWN,x,y)==TW_USED&&send(TW_UP)==TW_USED;};
 auto type=[&](int y,const std::string &value){
  if(!click(1496,y)||!twEditorStatus(e,&s)||!s.typing)return false;
  for(auto ch:value)if(send(TW_CHAR,0,0,ch)!=TW_USED)return false;
  return send(TW_ENTER)==TW_USED;
 };
 // Silent hubs have no volume control. Keep the load factor test.
 CHECK(click(1460,198)&&type(270+50*2,"0.5"));
 CHECK(click(1500,230));
 CHECK(click(1280,198)&&click(1496,270));
 for(auto ch:std::string("6400"))CHECK(send(TW_CHAR,0,0,ch)==TW_USED);
 CHECK(send(TW_ENTER)==TW_USED&&send(TW_ENTER)==TW_APPLIED);
 for(int i=0;i<2;i++){
  auto &data=out.tracks[i];CHECK(data.size()>80000);
  std::ofstream file(i?"practice-right.bin":"practice-left.bin",std::ios::binary);
  file.write((char*)data.data(),data.size());file.close();CHECK(file.good());
  t[i].bin=data.data();t[i].size=int(data.size());
 }
 CHECK(twEditorLoad(e,1,2,t,2)==TW_USED);scene.revision=2;
 CHECK(twEditorFrame(e,&scene)==TW_USED);
 scene.vehicleToClip[12]=-.12;scene.vehicleToClip[15]=1.09;
 CHECK(twEditorLoad(e,1,2,t,2)==TW_USED&&twEditorFrame(e,&scene)==TW_USED);
 CHECK(click(304,450));
 CHECK(send(TW_DOWN,648,585)==TW_USED&&send(TW_MOVE,650,558)==TW_USED&&send(TW_UP)==TW_USED);
 CHECK(send(TW_ENTER)==TW_APPLIED);
 for(int i=0;i<2;i++){
  auto &data=out.tracks[i];CHECK(data.size()>80000);
  std::ofstream file(i?"drag-right.bin":"drag-left.bin",std::ios::binary);
  file.write((char*)data.data(),data.size());file.close();CHECK(file.good());
 }
 twEditorDestroy(e);
 std::cout<<"PASS practice pair, body mass "<<sampleBody.mass<<", 6.4 m and reopen"<<std::endl;
}
