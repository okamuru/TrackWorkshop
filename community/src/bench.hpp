// Workbench adapter for Steam 27340518 / 27424410 Windows x64. In-process only.
// Uses the current OpenGL presentation's own game frame. No patching.
namespace bench {
using Addr=uintptr_t;
static Addr image=0; // SWML supplies the host base during registration.
template<class T> T read(Addr address){
 T out{};
 MEMORY_BASIC_INFORMATION info{};
 if(address<0x10000 || !VirtualQuery((void*)address,&info,sizeof info)||info.State!=MEM_COMMIT||
    (info.Protect&(PAGE_GUARD|PAGE_NOACCESS))||address+sizeof(T)>Addr(info.BaseAddress)+info.RegionSize)return out;
 memcpy(&out,(void*)address,sizeof out);return out;
}
Addr at(Addr p,int i=0){return p?read<Addr>(p+i):0;}
bool valid(Addr p,size_t n){
 MEMORY_BASIC_INFORMATION info{};
 return p>=0x10000&&n<=16000000&&VirtualQuery((void*)p,&info,sizeof info)&&info.State==MEM_COMMIT&&
  !(info.Protect&(PAGE_GUARD|PAGE_NOACCESS))&&p+n<=Addr(info.BaseAddress)+info.RegionSize;
}
struct Ring {
 Addr *data;uint32_t cap,head,n;
 bool good()const{return data&&n&&n<=cap&&cap<=1048576&&head<cap&&valid(Addr(data),size_t(cap)*8);}
 Addr operator[](unsigned i)const{return data[(i+head)%cap];}
};
struct Text {const char *s;uint32_t n,cap;};
struct Mod {Text hash;uint8_t* data;uint32_t size;};
static_assert(sizeof(Mod)==32&&sizeof(Ring)==24);
bool hashOK(Text t){
 if(t.n!=32||!valid(Addr(t.s),32))return false;
 for(int i=0;i<32;i++)if(!((t.s[i]>='0'&&t.s[i]<='9')||(t.s[i]>='a'&&t.s[i]<='f')))return false;
 return true;
}
struct Place {
 Addr body=0,part=0,def=0,mod=0; int index=0;
 std::array<int,3> pos{}; std::array<int,9> axes{};
 int variant=0; std::string hash;
 bool operator==(const Place& x)const{
   return body==x.body&&part==x.part&&def==x.def&&mod==x.mod&&index==x.index&&pos==x.pos&&axes==x.axes&&variant==x.variant&&hash==x.hash;
 }
};
struct View {
 Addr game=0,ed=0,vehicle=0,scene=0,container=0,fs=0,resources=0,audio=0;
 std::vector<Place> mounts;
 std::vector<BodyInput> weight;
 std::vector<Addr> parts;
 bool operator==(const View& v)const {
  if(game!=v.game||ed!=v.ed||vehicle!=v.vehicle||parts!=v.parts||mounts!=v.mounts||weight.size()!=v.weight.size())return false;
  for(size_t i=0;i<weight.size();i++){
   auto &a=weight[i],&b=v.weight[i];
   if(a.mass!=b.mass||memcmp(a.localCOM,b.localCOM,sizeof a.localCOM)||memcmp(a.pose,b.pose,sizeof a.pose))return false;
  }
  return true;
 }
};
static Addr app=0;
static DWORD gameThread=0;
#include "builds.hpp"
static Addr presentation(){
 if(!supported())return 0;
 if(app)return GetCurrentThreadId()==gameThread&&at(app+0xdb0)==image+gameBuild()->applicationClass?app:0;
 // WinMain owns c_application on its current thread. Resolve it by
 // unwinding this callback up to the game's two frame-loop call sites.
 CONTEXT c{};RtlCaptureContext(&c);
 ULONG_PTR lo,hi;GetCurrentThreadStackLimits(&lo,&hi);
 for(int n=0;n<90&&c.Rip&&c.Rsp>=lo&&c.Rsp<hi-8;n++){
  if(c.Rip==image+gameBuild()->mainReturnA||c.Rip==image+gameBuild()->mainReturnB){
   Addr p=c.Rsp+0xc0;
   note("game main frame %d app signature=%d",n,at(p+0xdb0)==image+gameBuild()->applicationClass);
   if(p+0xa840>hi||at(p+0xdb0)!=image+gameBuild()->applicationClass)return 0;
   app=p;gameThread=GetCurrentThreadId();return p;
  }
  DWORD64 base=0,est=0;PVOID h=nullptr;
  auto e=RtlLookupFunctionEntry(c.Rip,&base,nullptr);
  if(e)RtlVirtualUnwind(UNW_FLAG_NHANDLER,base,c.Rip,e,&c,&h,&est,nullptr);
  else {c.Rip=at(c.Rsp);c.Rsp+=8;}
 }
 return 0;
}
static Addr lookup(Addr container,Text name){
 if(!hashOK(name))return 0;
 auto mods=read<Ring>(container+0xe0);
 if(!mods.good())return 0;
 // Current and recently edited definitions are normally at the tail.
 for(unsigned left=mods.n;left;--left){
  const unsigned i=left-1;
  Text id=read<Text>(mods[i]);
  if(hashOK(id)&&!memcmp(id.s,name.s,32))return mods[i];
 }
 return 0;
}

bool inspect(View &v,bool verbose){
 Addr host=presentation();
 if(!host){if(verbose)note("no presentation context, build=%d",supported());return false;}
 Addr g=at(host+0xa808);
 if(verbose)note("game state %d, transition=%d",at(g)==image+gameBuild()->gameClass,at(host+0xa818)==image+gameBuild()->gameClass);
 if(!g||at(g)!=image+gameBuild()->gameClass||at(g+0xce3d0)!=g)return false;
 Addr ed=at(g+0xce320);
 if(verbose)note("editor active=%d type=%d mode=%d scene=%d resources=%d platform=%d",ed==at(g+0x2f0),at(ed)==image+gameBuild()->editorClass,read<int>(ed+0xeac),at(ed+0x70)==g+0x12060,at(ed+8)==g+0xce830,at(g+0xce3d8)==host);
 if(!ed||ed!=at(g+0x2f0)||at(ed)!=image+gameBuild()->editorClass||read<int>(ed+0xeac)==9||at(ed+0x70)!=g+0x12060||at(ed+8)!=g+0xce830)return false;
 v.game=g;v.ed=ed;v.vehicle=at(ed+0x1400);v.scene=at(ed+0x70);v.container=v.scene+0xbb888;
 v.fs=at(g+0xce3d8)+8;v.resources=at(ed+8);v.audio=at(ed+0x2158)+0x48;
 auto list=read<Ring>(v.vehicle);
 if(verbose)note("bodies=%u audio=%d fs=%d registry=%u",list.n,v.audio==v.scene+0x1888,v.fs==host+8,read<Ring>(v.container+0xe0).n);
 if(!list.good()||list.n>8192||v.fs!=host+8||v.audio!=v.scene+0x1888)return false;

 for(uint32_t i=0;i<list.n;i++){
  auto b=list[i];if(!valid(b,0x3e0))return false;
  Ring parts=read<Ring>(b+0x398),mods=read<Ring>(b+0x3c8);
  if(!parts.good()||(mods.n&&!mods.good())||mods.n>parts.n||parts.n>300000)return false;
  v.parts.push_back(b);
  for(unsigned j=0;j<parts.n;j++){
   auto part=parts[j];if(!part)return false;
   v.parts.push_back(part);
  }
  BodyInput m{};float mass=0;
  memcpy(m.pose,(void*)(b+0x270),sizeof m.pose);
  if(!std::isfinite(m.pose[15])||std::abs(m.pose[15]-1)>1e-4f)return false;
  auto measure=reinterpret_cast<float*(*)(Addr,float*,float*)>(image+gameBuild()->measureBody);
  if(measure(b,m.localCOM,&mass)!=m.localCOM||!std::isfinite(mass)||mass<=0)return false;
  for(float x:m.localCOM)if(!std::isfinite(x))return false;
  m.mass=mass;v.weight.push_back(m);
  if(verbose)note("body %d components %u mods %u mass %.3f local %.4f %.4f %.4f",i,parts.n,mods.n,mass,m.localCOM[0],m.localCOM[1],m.localCOM[2]);
  for(unsigned j=0;j<mods.n;j++){
   Addr c=mods[j];
   if(at(c)!=image+gameBuild()->luaClass||at(c+0x150))continue;
   Place p;p.body=b;p.part=c;p.def=at(c+0x58);p.index=int(i);
   if(!p.def)continue;
   p.pos=read<decltype(p.pos)>(c+0x18);p.axes=read<decltype(p.axes)>(c+0x30);
   p.variant=read<uint8_t>(p.def+0x40);
   if(verbose)note("Lua xyz %d %d %d transform %d basis %d %d %d",p.pos[0],p.pos[1],p.pos[2],p.variant,p.axes[0],p.axes[4],p.axes[8]);
   auto hash=read<Text>(p.def+0x328);
   p.mod=lookup(v.container,hash);if(!p.mod)continue;
   auto src=read<Mod>(p.mod);
   if(src.size<64||src.size>1999996||!valid(Addr(src.data),src.size))continue;
   std::string_view bytes((const char*)src.data,src.size);
   if(bytes.substr(0,4)!=std::string_view("\1\0\0\0",4)||
      bytes.substr(0,1024).find("name=\"Track Workshop - Drive Hub\"")==bytes.npos||
      bytes.find("editor_preview.mesh")==bytes.npos||bytes.find("local ROTOR_MASS=")==bytes.npos)continue;
   // The Mac collector skips unsupported mirror planes. A single
   // unsupported hub must not disable all supported tracks on the vehicle.
   if(p.variant>1||v.mounts.size()>=32)continue;
   p.hash.assign(hash.s,32);
   v.mounts.push_back(p);
  }
 }
 return !v.mounts.empty();
}
static View current;
static std::vector<Bytes> original;
bool same(bool checkBytes=false){
 View v;if(!inspect(v,false)||!(v==current))return false;
 if(checkBytes)for(size_t i=0;i<v.mounts.size();i++){
  auto m=read<Mod>(v.mounts[i].mod);auto &b=original[i];
  if(m.size!=b.size()-4||!valid(Addr(m.data),m.size)||memcmp(m.data,b.data()+4,m.size))return false;
 }
 return true;
}
static std::string md5(const Bytes& blob){
 BYTE sum[16];DWORD n=16;
 if(!CryptHashCertificate(0,CALG_MD5,0,blob.data()+4,DWORD(blob.size()-4),sum,&n)||n!=16)return {};
 char z[33]={};for(int i=0;i<16;i++)snprintf(z+2*i,3,"%02x",unsigned(sum[i]));return z;
}
static bool equals(Text id,const std::string& s){return hashOK(id)&&s.size()==32&&!memcmp(id.s,s.data(),32);}
// The Lua-specific reset rebuilds the slot arrays and invalidates live
// logic_slots. Only identical definitions or an exact stock shell removal
// can reuse the same already initialized node objects and their values.
#include "hub_compat.hpp"
static bool sameSchema(const Bytes& before,const Bytes& after){
 auto schema=[](const Bytes& b)->std::string_view{
  if(b.size()<12||memcmp(b.data()+4,"\1\0\0\0",4))return {};
  auto p=std::find(b.begin()+8,b.end(),0);
  if(p==b.end()||++p==b.end())return {};
  auto q=std::find(p,b.end(),0);
  if(q==b.end())return {};
  return {reinterpret_cast<const char*>(&*p),size_t(q-p)};
 };
 auto s=schema(before),t=schema(after);
 if(s.empty()||t.empty())return false;
 if(s==t)return true;
 for(const auto &pair:hubSurfaces)if(s==pair[0]&&t==pair[1])return true;
 return false;
}
static bool slots(Addr part,std::vector<Addr>& result){
 auto r=read<Ring>(part+0xb8);
 if(r.n>2048||(r.n&&!r.good()))return false;
 for(unsigned i=0;i<r.n;i++){
  auto node=r[i];if(!node||!at(node)||!at(at(node)+0x80))return false;
  result.push_back(node);
 }
 return true;
}
static Addr prepare(const View &v,const Place& p,const Bytes& blob,bool palette=false){
 const auto digest=md5(blob);
 if(digest.empty()||blob.size()<42||blob[4]!=1)return 0;
 const unsigned length=palette?5:32;
 if(blob[8+length]!=0)return 0;
 const std::string key((char*)blob.data()+8,length);
 Text id{digest.data(),32,33};
 Addr known=lookup(v.container,id);
 auto defs=read<Ring>(v.container+0xc8);
 if(!defs.good()&&(!palette||defs.n))return 0;
 auto matches=[&](Addr def){
  const Text name=read<Text>(def+0x288);
  return def&&read<uint8_t>(def+0x40)==p.variant&&equals(read<Text>(def+0x328),digest)&&
    name.n==length&&valid(Addr(name.s),length)&&!memcmp(name.s,key.data(),length);
 };
 if(known){
  Mod old=read<Mod>(known);
  if(old.size!=blob.size()-4||!valid(Addr(old.data),old.size)||memcmp(old.data,blob.data()+4,old.size))return 0;
  for(unsigned left=defs.n;left;--left)if(matches(defs[left-1]))return defs[left-1];
  return 0;
 }
 if(!palette&&v.mounts.empty())return 0;
 auto registry=reinterpret_cast<Ring*>(v.container+0xe0);
 if(registry->cap>=1048576)return 0;
 if(!registry->good()){
  if(!palette||registry->n||registry->head)return 0;
  if(registry->cap?!valid(Addr(registry->data),8ull*registry->cap):registry->data!=nullptr)return 0;
 }
 if(registry->n==registry->cap){
  auto grow=reinterpret_cast<void(*)(Ring*,unsigned)>(image+gameBuild()->growRegistry);
  grow(registry,std::max(32u,registry->cap*2));
  if(registry->n>=registry->cap||registry->head>=registry->cap||
     !valid(Addr(registry->data),8ull*registry->cap))return 0;
 }
 // The game owns both allocations after registration. Use its allocator and
 // hash calculation, matching its normal workbench import.
 auto alloc=reinterpret_cast<void*(*)(size_t)>(image+gameBuild()->gameAlloc);
 auto mod=(Mod*)alloc(sizeof(Mod));if(!mod)return 0;
 *mod={};
 // The record uses operator new, but its byte vector is destroyed with
 // aligned_free. Use the exact buffer resize used during vehicle import.
 static_assert(offsetof(Mod,data)==16&&offsetof(Mod,size)==24);
 auto resize=reinterpret_cast<void(*)(uint8_t**,uint32_t)>(image+gameBuild()->resizeStorage);
 resize(&mod->data,uint32_t(blob.size()-4));
 if(!mod->data||mod->size!=blob.size()-4||Addr(mod->data)%16)return 0;
 memcpy(mod->data,blob.data()+4,mod->size);
 auto hash=reinterpret_cast<void(*)(Mod*)>(image+gameBuild()->computeHash);
 hash(mod);
 if(!equals(mod->hash,digest)){note("refused hash mismatch");return 0;}
 registry->data[(registry->head+registry->n)%registry->cap]=Addr(mod);
 ++registry->n;
 if(palette){
  // Same six arguments as the world's component loader. The game owns
  // discovery, unlock state, orientations and the registry lifetime.
  auto add=reinterpret_cast<Addr(*)(Addr,Mod*,Addr,Addr,Addr,Addr)>(image+gameBuild()->registerPalette);
  auto registered=add(v.container,mod,v.fs,v.resources,v.scene+0xbbc20,v.audio);
  note("Drive Hub registry: hash=%d name=%u unlocked=%d",equals(read<Text>(registered+0x328),digest),read<Text>(registered+0x288).n,read<uint8_t>(registered+0x270));
  return matches(registered)?registered:0;
 }
 // Only the eight orientation definitions. Never append a palette item.
 auto create=reinterpret_cast<Addr(*)(Addr,Mod*,Addr,Addr,Addr)>(image+gameBuild()->registerMod);
 auto registered=create(v.container,mod,v.fs,v.resources,v.audio);
 Addr target=at(registered,p.variant*8);
 note("registered shape orientation=%d hash=%d key=%d",p.variant,equals(read<Text>(target+0x328),digest),equals(read<Text>(target+0x288),key));
 return matches(target)?target:0;
}
#include "inventory.hpp"
}
static uint64_t vehicle=0,revision=1,frame=0;
static bool committed=false;
// Game save and component IDs are distinct. Recreate both using the game's
// named v1 format. The XML and all assets after the name are left untouched.
static Bytes repack(const CompiledTrack &t){
 if(!t.bytes||t.size<32||t.size>1999960||memcmp(t.bytes+4,"\1\0\0\0",4))return {};
 auto end=std::find(t.bytes+8,t.bytes+t.size,0);
 if(end>=t.bytes+t.size-1||end[1]!='<')return {};
 Bytes canonical={0,0,0,0,1,0,0,0};
 constexpr char label[]="track";
 canonical.insert(canonical.end(),label,label+sizeof(label));
 canonical.insert(canonical.end(),end+1,t.bytes+t.size);
 auto key=bench::md5(canonical);
 if(key.size()!=32)return {};
 Bytes blob={0,0,0,0,1,0,0,0};
 blob.insert(blob.end(),key.begin(),key.end());blob.push_back(0);
 blob.insert(blob.end(),end+1,t.bytes+t.size);
 uint32_t length=uint32_t(blob.size()-4);
 memcpy(blob.data(),&length,4);
 return blob;
}
uint64_t publish(void*,uint64_t id,uint64_t rev,const CompiledTrack* items,int n){
 using namespace bench;
 if(!supported()||id!=vehicle||rev!=revision||committed||n<1||n>2||!items||!same(true))return 0;
 if(n==2&&items[0].id==items[1].id)return 0;
 std::vector<Bytes> result;
 for(int i=0;i<n;i++){
  if(!items[i].id||items[i].id>current.mounts.size())return 0;
  result.push_back(repack(items[i]));if(result.back().empty())return 0;
 }
 std::vector<Addr> nodes[2],after[2];
 Addr defs[2]{},parts[2]{},previous[2]{};
 for(int i=0;i<n;i++){
  const auto &p=current.mounts[items[i].id-1];
  parts[i]=p.part;previous[i]=p.def;
  if(at(at(p.part)+8)!=image+gameBuild()->bindLua||at(image+gameBuild()->luaBaseClass+8)!=image+gameBuild()->bindDefinition||
     !sameSchema(original[items[i].id-1],result[i])||!slots(p.part,nodes[i])){note("incompatible component or ports");return 0;}
  after[i].reserve(2048);
 }
 for(int i=0;i<n;i++){
  const auto &p=current.mounts[items[i].id-1];
  defs[i]=prepare(current,p,result[i]);
  if(!defs[i]||!same(true)){note("registration refused at %d",i);return 0;}
 }
 auto bind=reinterpret_cast<void(*)(Addr,Addr)>(image+gameBuild()->bindDefinition);
 for(int i=0;i<n;i++){
  bind(parts[i],defs[i]);

  if(at(parts[i]+0x58)!=defs[i]||!slots(parts[i],after[i])||nodes[i]!=after[i]){
   for(int j=i;j>=0;j--)bind(parts[j],previous[j]);
   note("reverted both definitions");return 0;
  }
 }
 note("live ports preserved: %u %u",unsigned(nodes[0].size()),unsigned(nodes[1].size()));
 note("direct bind verified %d placements, no reload",n);
 committed=true;
 return rev+1;
}
