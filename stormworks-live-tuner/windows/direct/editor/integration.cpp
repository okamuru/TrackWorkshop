#define NOMINMAX
#include <windows.h>
#include "editor.h"
#include "../view/lens.hpp"
#include "container.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#define REQUIRE(x) do{ if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<std::endl;std::exit(1);} }while(0)
using Bytes=std::vector<uint8_t>;
struct Owner {
 bool allow=false;
 int attempts=0;
 std::array<Bytes,4> saved;
 static uint64_t accept(void *u,uint64_t v,uint64_t revision,const CompiledTrack *batch,int n){
  auto &h=*static_cast<Owner*>(u);h.attempts++;
  REQUIRE(v==14&&revision==33&&n==2);
  REQUIRE(batch[0].id==11&&batch[1].id==12);
  if(!h.allow)return 0;
  for(int i=0;i<n;i++){
   REQUIRE(batch[i].size>80000);
   h.saved[i].assign(batch[i].bytes,batch[i].bytes+batch[i].size);
  }
  return revision+1;
 }
};
static void savePanel(TwPanel p,const char *path="inspector.bmp"){
 BITMAPFILEHEADER fh={};BITMAPINFOHEADER bi={};
 int bytes=p.textureWidth*p.textureHeight*4;
 fh.bfType=0x4d42;fh.bfOffBits=sizeof(fh)+sizeof(bi);fh.bfSize=fh.bfOffBits+bytes;
 bi.biSize=sizeof(bi);bi.biWidth=p.textureWidth;bi.biHeight=-p.textureHeight;bi.biPlanes=1;bi.biBitCount=32;
 std::ofstream file(path,std::ios::binary);file.write((const char*)&fh,sizeof(fh));file.write((const char*)&bi,sizeof(bi));file.write((const char*)p.pixels,bytes);
 REQUIRE(file.good());
}
struct DrawList {
 std::array<std::vector<TwPart>,4> parts;
 static void draw(void *ctx,const TwPart *part){
  REQUIRE(part->track>=11&&part->track<=14);
  static_cast<DrawList*>(ctx)->parts[part->track-11].push_back(*part);
 }
};
// Off-screen host rendering exercise, using exactly the matrices given to the DLL.
static void render(const DrawList &d,const TwFrame &frame,TwPanel panel,const ScreenGuides &g,TrackInput input){
 tw::Buffer b;b.resize(int(frame.width),int(frame.height));
 tw::Envelope envelope;Bytes bytes;REQUIRE(envelope.decode(input,bytes));
 tw::Models models(input.bin,input.size);
 tw::Matrix clip;std::copy_n(frame.vehicleToClip,16,clip.begin());
 int selected=0;
 for(const auto &list:d.parts)for(const auto &part:list){
  PreviewMesh mesh={};REQUIRE(part.slot>=0&&part.slot<=2);
  std::copy_n(part.vehicleTransform,16,mesh.transform);
  b.draw(models.meshes[part.slot],clip,mesh,part.selected);selected+=part.selected;
 }
 REQUIRE(selected==1&&g.showUsed);
 auto mark=[&](ScreenPoint p,int dx,int dy,uint32_t color){
  int x=int(p.x-frame.x)+dx,y=int(p.y-frame.y)+dy;
  if(x>=0&&x<b.w&&y>=0&&y<b.h)b.colors[y*b.w+x]=color;
 };
 for(int k=0;k<2;k++)if(g.showLimit[k])for(auto p:g.limit[k])
  for(int x=0;x<2;x++)for(int y=0;y<2;y++)mark(p,x,y,k?0xffb366:0x63d5de);
 for(int i=-13;i<=13;i++)for(int j=-1;j<=1;j++){
  mark(g.used,i,j,0x63d5de);mark(g.used,j,i,0x63d5de);
 }
 REQUIRE(panel.textureWidth==panel.width&&panel.textureHeight==b.h);
 for(int y=0;y<b.h;y++)std::copy_n(panel.pixels+y*panel.width,panel.width,&b.colors[y*b.w+int(panel.x-frame.x)]);
 savePanel({b.colors.data(),0,0,b.w,b.h,b.w,b.h},"scene.bmp");
}
int main(){
 REQUIRE(twEditorABI()==1);
 for(auto path:{"left.bin","right.bin","inspector.bmp","scene.bmp"})
  REQUIRE(GetFileAttributesA(path)==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND);
 std::ifstream f("tw_drive_hub.bin",std::ios::binary);
 Bytes bin(std::istreambuf_iterator<char>(f),{});REQUIRE(bin.size()>1000);
 TwEditor *e=twEditorCreate();REQUIRE(e);
 TrackInput in[4]={};
 for(int i=0;i<4;i++){
  auto &v=in[i];v.id=11+i;v.body=i/2;v.position[0]=i%2?5:-5;v.mirror=i%2;
  v.rotation[0]=v.rotation[4]=v.rotation[8]=1;v.bin=bin.data();v.size=(int)bin.size();
 }
 // Give each placement its own envelope. Mixed mode also checks the stable ID lookup.
 Bytes other;
 std::ifstream peer("peer.bin",std::ios::binary);
 if(peer){other.assign(std::istreambuf_iterator<char>(peer),{});in[1].bin=other.data();in[1].size=int(other.size());}
 auto bad=in[0];
 bad.size--;REQUIRE(twEditorLoad(e,14,33,&bad,1)==TW_REJECTED);
 const uint8_t truncated[]={8,0,0,0,1,0,0,0,'n','a','m','e'};
 bad.bin=truncated;bad.size=sizeof(truncated);REQUIRE(twEditorLoad(e,14,33,&bad,1)==TW_REJECTED);
 BodyInput bodies[2]={};
 for(int i=0;i<2;i++){
  BodyInput &b=bodies[i];b.mass=i?400:1200;
  b.pose[0]=b.pose[5]=b.pose[10]=b.pose[15]=1;
  b.localCOM[1]=.5f;b.localCOM[2]=i?0:2;
 }
 bodies[1].pose[14]=4;bodies[1].pose[13]=1;
 TwFrame frame={14,33,1,bodies,2,
  {0,0,0,.08,0,.6,0,0,.2,0,0,0,-.5,0,0,1.11},80,25,1600,900,0,0};
 Owner owner;
 auto send=[&](int kind,double x=0,double y=0,int alt=0,int shift=0,int ch=0){
  TwInput p{frame.vehicle,frame.revision,frame.frame,kind,alt,shift,ch,x,y};
  return twEditorEvent(e,&p,Owner::accept,&owner);
 };
 auto next=[&](){frame.frame++;REQUIRE(twEditorFrame(e,&frame)==TW_USED);};
 auto status=[&](){TwStatus s={};REQUIRE(twEditorStatus(e,&s));return s;};
 auto draw=[&](){DrawList d;REQUIRE(twEditorParts(e,DrawList::draw,&d)>0);return d;};
 auto click=[&](int x,int y){REQUIRE(send(TW_DOWN,x,y)==TW_USED);REQUIRE(send(TW_UP,x,y)==TW_USED);};
 REQUIRE(twEditorLoad(e,14,33,in,4)==TW_USED);
 REQUIRE(twEditorFrame(e,&frame)==TW_USED);
 auto single=draw();REQUIRE(single.parts[0].size()==1&&single.parts[0][0].slot==2);
 REQUIRE(send(TW_TOGGLE)==TW_USED&&!status().editing&&draw().parts[0].size()==1);
 REQUIRE(send(TW_TOGGLE)==TW_USED&&!status().panel);
 REQUIRE(send(TW_DOWN,480,475)==TW_SKIP);
 REQUIRE(send(TW_DOWN,480,475,1)==TW_USED);REQUIRE(send(TW_UP)==TW_USED);
 REQUIRE(status().editing&&status().linked&&status().panel);
 auto d=draw();
 REQUIRE(d.parts[0].size()>30&&d.parts[1].size()>30&&d.parts[2].size()==1&&d.parts[3].size()==1);
 REQUIRE(d.parts[2][0].slot==2&&d.parts[2][0].vehicleTransform[14]==4&&d.parts[2][0].vehicleTransform[13]==1);
 auto screen=[&](int i){
  auto m=draw().parts[0].at(i);const auto &a=m.vehicleTransform;
  double depth=frame.vehicleToClip[15]+a[12]*.08;
  return std::array<double,2>{frame.x+frame.width*.5*(1+(.2*a[14]+frame.vehicleToClip[12])/depth),
  frame.y+frame.height*.5*(1-.6*a[13]/depth)};
 };
 ScreenGuides g;REQUIRE(twEditorGuides(e,&g)&&g.showUsed&&std::abs(g.used.y-(25+450*(1-.6*.75/1.11)))<.1);
 TwPanel panel;REQUIRE(twEditorPanel(e,&panel)&&panel.x==1316&&panel.y==25);
 puts("PASS real DLL, 4 placements on 2 bodies, paired Drive Hub, camera origin, COM and per-track transforms");
 auto point=screen(2);REQUIRE(send(TW_DOWN,point[0],point[1])==TW_USED&&status().dragging);
 frame.vehicleToClip[12]+=.08;next();
 point=screen(2);REQUIRE(send(TW_MOVE,point[0]+1,point[1]-27,0,1)==TW_USED);
 REQUIRE(send(TW_UP)==TW_USED&&status().tab==2);
 REQUIRE(std::abs(draw().parts[1][2].vehicleTransform[13]+.4)<.00001);
 REQUIRE(twEditorPanel(e,&panel));savePanel(panel);
 TwFrame restore=frame;
 tw::Camera camera;camera.span=0;camera.panX=-182;camera.zoom=.83;camera.pitch=.37;
 auto cameraClip=camera.clip(0,int(frame.width),int(frame.height));
 std::copy_n(cameraClip.begin(),16,frame.vehicleToClip);next();
 REQUIRE(twEditorPanel(e,&panel)&&twEditorGuides(e,&g));
 render(draw(),frame,panel,g,in[0]);
 restore.frame=frame.frame;frame=restore;next();
 puts("PASS composited host frame from DLL meshes, COM, travel limits and panel");
 REQUIRE(send(TW_UNDO)==TW_USED);
 REQUIRE(std::abs(draw().parts[1][2].vehicleTransform[13]+.5)<1e-8);
 point=screen(1);REQUIRE(send(TW_DOWN,point[0],point[1])==TW_USED);
 REQUIRE(send(TW_MOVE,point[0],point[1]-13)==TW_USED);
 frame.textFocus=1;next();
 REQUIRE(!status().dragging&&!status().panel&&!twEditorPanel(e,&panel));
 REQUIRE(!status().dirty);
 REQUIRE(std::abs(draw().parts[0][1].vehicleTransform[13]+.5)<1e-8);
 REQUIRE(send(TW_ENTER)==TW_SKIP);frame.textFocus=0;frame.modal=1;next();REQUIRE(send(TW_DOWN,0,0,1)==TW_SKIP);
 frame.modal=0;next();
 puts("PASS camera movement mid-drag, shift axis, undo, text focus, modal cancellation");
 auto localClick=[&](int x,int y){click(1316+x,25+y);};
 // Exercise real GDI hit rectangles rather than directly changing the tab field.
 int language=0;
 bool visited[29]={};
 auto page=[&](int n){
  REQUIRE(status().tab==n&&twEditorPanel(e,&panel));
  visited[n]=true;
  savePanel(panel,((language?"en-page-":"page-")+std::to_string(n)+".bmp").c_str());
 };
 for(language=0;language<2;++language){
 std::fill_n(visited,29,false);
 if(language)localClick(277,55);
 const std::vector<std::vector<int>> groups={{5,0,18},{2,1,21,9,10,4},{3,28,19,22,25},{23,7,11,20,24},{8,26},{6},{27}};
 for(int k=0;k<7;k++){
  localClick(18+(2*k+1)*328/14,198);page(groups[k][0]);
  if(k>=5)continue;
  for(int j=0;j<int(groups[k].size());j++){
   int p=groups[k][j];
   localClick(18+(2*j+1)*328/(2*int(groups[k].size())),233);page(p);
   if(p==1||p==4)for(int l=1;l<4;l++){
    localClick(18+(2*l+1)*328/8,270);page((p==1?11:14)+l);
   }
  }
 }
 for(bool b:visited)REQUIRE(b);
 }
 localClick(277,55);language=0;
 puts("PASS 29 pages in Japanese and English via hit regions");
 auto type=[&](std::string text){for(char ch:text)REQUIRE(send(TW_CHAR,0,0,0,0,ch)==TW_USED);};
 localClick(40,198);
 REQUIRE(twEditorGuides(e,&g)&&!g.showLimit[0]&&!g.showLimit[1]&&g.showUsed);
 localClick(260,270);type("99999");
 REQUIRE(send(TW_DOWN,1316+255,25+830)==TW_REJECTED);
 REQUIRE(send(TW_UP)==TW_USED&&status().typing&&!owner.attempts);
 localClick(130,198);REQUIRE(status().typing&&status().tab==5);
 localClick(60,830);REQUIRE(!status().typing&&!status().dirty);
 localClick(80,485);REQUIRE(status().tab==9);
 localClick(40,198);localClick(260,485);REQUIRE(status().tab==10);
 localClick(40,198);localClick(150,515);REQUIRE(status().dirty&&send(TW_UNDO)==TW_USED);
 localClick(320,54);localClick(260,270);type("6.400");localClick(255,830);
 REQUIRE(!status().typing&&status().dirty&&!owner.attempts&&draw().parts[0].size()>d.parts[0].size());
 auto edited=draw();
 localClick(330,24);REQUIRE(!status().panel&&status().dirty);
 REQUIRE(!twEditorPanel(e,&panel)&&!twEditorGuides(e,&g));
 auto passive=draw();
 for(int i=0;i<4;i++){
  REQUIRE(passive.parts[i].size()==edited.parts[i].size());
  for(size_t j=0;j<edited.parts[i].size();j++){
   auto &before=edited.parts[i][j],&after=passive.parts[i][j];
   REQUIRE(!after.selected&&before.slot==after.slot);
   for(int k=0;k<16;k++)REQUIRE(before.vehicleTransform[k]==after.vehicleTransform[k]);
  }
 }
 puts("PASS unconfigured hub stays a sprocket, hidden draft retains geometry without selection, panel or guides");
 REQUIRE(send(TW_TOGGLE)==TW_USED&&status().panel&&send(TW_UNDO)==TW_USED);
 localClick(320,54);localClick(85,198);
 REQUIRE(twEditorGuides(e,&g)&&g.showUsed&&(g.showLimit[0]||g.showLimit[1]));
 localClick(305,870);REQUIRE(twEditorGuides(e,&g)&&!g.showUsed&&(g.showLimit[0]||g.showLimit[1]));
 localClick(185,870);REQUIRE(!twEditorGuides(e,&g));
 localClick(305,870);REQUIRE(twEditorGuides(e,&g)&&g.showUsed&&!g.showLimit[0]&&!g.showLimit[1]);
 localClick(185,870);
 localClick(130,198);localClick(180,233);REQUIRE(status().tab==19);
 localClick(46,114);REQUIRE(status().tab==19);
 localClick(318,114);REQUIRE(status().tab==19);
 localClick(260,305);type("1.5");REQUIRE(send(TW_ENTER)==TW_REJECTED&&status().typing);
 REQUIRE(send(TW_ESCAPE)==TW_USED&&!status().typing&&!status().dirty);
 localClick(130,198);localClick(260,270);type("1520");REQUIRE(send(TW_ENTER)==TW_USED);
 REQUIRE(status().dirty&&send(TW_UNDO)==TW_USED);
 puts("PASS axle shortcuts, manual path stays open, integer validation and direct width beyond slider");
 puts("PASS invalid footer entry retained, cancel, m/mm, close preserves draft, separate COM and travel controls");
 localClick(180,198);page(23);
 localClick(90,371); // bogie
 localClick(305,232);page(24);
 localClick(260,270);REQUIRE(status().typing);

 type("2450");REQUIRE(send(TW_ENTER)==TW_REJECTED&&status().typing);
 type("\b");REQUIRE(send(TW_ENTER)==TW_USED&&!status().typing);
 localClick(130,198);localClick(311,232);page(25);
 localClick(260,370);type("1000");REQUIRE(send(TW_ENTER)==TW_USED);
 bodies[1].mass=-1;next();
 REQUIRE(!status().measurement&&send(TW_ENTER)==TW_REJECTED&&owner.attempts==0);
 bodies[1].mass=400;next();
 REQUIRE(status().measurement&&send(TW_DOWN,90,60)==TW_SKIP);
 puts("PASS rejected text retained, backspace correction to 245 mm, COM loss blocks apply, outside click passes through");
 localClick(40,198);
 localClick(260,270);REQUIRE(status().typing);
 for(char ch:std::string("6400"))REQUIRE(send(TW_CHAR,0,0,0,0,ch)==TW_USED);
 REQUIRE(send(TW_ENTER)==TW_USED&&!status().typing);
 REQUIRE(draw().parts[0].size()>d.parts[0].size());
 bodies[0].mass=1400;next();
 REQUIRE(send(TW_ENTER)==TW_REJECTED&&owner.attempts==1&&status().editing&&owner.saved[0].empty());
 owner.allow=true;REQUIRE(send(TW_ENTER)==TW_APPLIED&&owner.attempts==2);
 REQUIRE(send(TW_ENTER)==TW_STALE);REQUIRE(twEditorFrame(e,&frame)==TW_STALE);
 frame.revision=34;next();REQUIRE(!status().editing);
 for(int i=0;i<2;i++){
  auto &a=owner.saved[i];REQUIRE(!a.empty());
  const auto &src=i&&peer.is_open()?other:bin;
  if(src[4]==1){
   auto end=std::find(src.begin()+8,src.end(),0);
   REQUIRE(end!=src.end()&&std::equal(src.begin()+4,end+1,a.begin()+4));
  }else REQUIRE(a[4]=='<'&&a.back()==0);
  std::string body(a.begin(),a.end());
  REQUIRE(body.find("local N=8\n")!=std::string::npos&&body.find("then mass=450 end")!=std::string::npos);
  REQUIRE(body.find("local hubPending=false")!=std::string::npos);
  std::ofstream o(i?"right.bin":"left.bin",std::ios::binary);o.write((char*)a.data(),a.size());REQUIRE(o.good());
  in[i].bin=a.data();in[i].size=(int)a.size();
 }
 REQUIRE(owner.saved[2].empty()&&owner.saved[3].empty());
 puts("PASS 7 categories, typed 6.4 m span, new 450 kg support, atomic rejection/retry, left and right BINs only");
 REQUIRE(twEditorLoad(e,15,1,in,4)==TW_USED);
 REQUIRE(twEditorFrame(e,&frame)==TW_STALE);
 frame.vehicle=15;frame.revision=1;frame.frame=0;frame.height=540;frame.width=1120;next();
 REQUIRE(!status().panel&&!status().editing&&draw().parts[0].size()>d.parts[0].size());
 REQUIRE(send(TW_TOGGLE)==TW_USED&&twEditorPanel(e,&panel)&&panel.height==540&&panel.textureHeight==720);
 REQUIRE(status().editing&&status().linked&&!status().dirty);
 REQUIRE(send(TW_TOGGLE)==TW_USED&&!status().panel&&!status().editing);
 REQUIRE(draw().parts[0].size()>d.parts[0].size()&&!twEditorGuides(e,&g));
 REQUIRE(send(TW_TOGGLE)==TW_USED&&status().editing);
 puts("PASS automatic editing on open, clean close releases selection and keeps placed tracks");
 REQUIRE(draw().parts[0].size()>d.parts[0].size());
 click(panel.x+int(65.*panel.width/364),panel.y+int(262.*panel.height/720));REQUIRE(status().editing);
 TwInput old={15,1,frame.frame,TW_ENTER,0,0,0,0,0};next();
 REQUIRE(twEditorEvent(e,&old,Owner::accept,&owner)==TW_STALE);
 frame.revision++;REQUIRE(twEditorFrame(e,&frame)==TW_STALE);
 frame.revision--;REQUIRE(send(TW_ENTER)==TW_STALE);
 puts("PASS input envelope, truncated BIN rejection, stale edit lock");
 TwStatus closed={};twEditorLeave(e);REQUIRE(!twEditorStatus(e,&closed)&&!twEditorPanel(e,&panel));
 REQUIRE(send(TW_ENTER)==TW_STALE);
 twEditorDestroy(e);
 puts("PASS reopen after apply, stale document and frame rejection, scaled panel, leave");
}
