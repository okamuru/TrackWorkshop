// Only called by the enabled SWML client on its presentation thread.
// The workbench can be empty. A placed component is not a prerequisite.
static Bytes shippedHub(){
 if(!core->mod_dir)return {};
 const wchar_t *dir=core->mod_dir(self);
 if(!dir||!*dir)return {};
 std::ifstream f(fs::path(dir)/"content/data/components/tw_drive_hub.bin",std::ios::binary|std::ios::ate);
 if(!f||f.tellg()!=242135)return {};
 Bytes b(242135);f.seekg(0);
 if(!f.read((char*)b.data(),b.size()))return {};
 static constexpr BYTE expected[]={0x16,0x99,0xa2,0x53,0xe6,0xa4,0x9a,0xf4,0x32,0x37,0x7b,0x7a,0x04,0x2f,0x87,0x56,0x13,0x23,0xd6,0xf7,0xb2,0xa8,0xbe,0x74,0x27,0x72,0x3b,0x86,0x06,0x26,0x72,0xed};
 BYTE digest[32];DWORD len=sizeof digest;
 if(!CryptHashCertificate(0,CALG_SHA_256,0,b.data(),DWORD(b.size()),digest,&len)||
    len!=sizeof expected||memcmp(expected,digest,len))return {};
 return b;
}
static void ensureInventory(const View &v){
 const auto &build=*gameBuild();
 const Addr chooser=at(at(v.ed+0x8a8),0x150);
 if(!chooser||at(chooser)!=image+build.chooserClass)return;
 const Addr panel=at(chooser+0x78),list=at(panel,0xb0),layout=at(panel,0xa8);
 auto rows=read<Ring>(chooser+0x60);
 if(!list||!layout||!rows.good()||rows.n>100000)return;
 static const auto blob=shippedHub();
 if(blob.empty()){
  static bool warned=false;
  if(!warned)note("Drive Hub inventory unavailable: check packaged component");
  warned=true;return;
 }
 static const auto digest=md5(blob);
 // Check the chooser itself, including parts already supplied by world mods.
 // A new chooser may reuse its predecessor's address.
 // The native add appends. Check the last row first on repeated captures.
 static unsigned recent=0;
 auto present=[&](unsigned i){
  Addr def=at(rows[i],8);
  return def&&equals(read<Text>(def+0x328),digest);
 };
 if(recent<rows.n&&present(recent))return;
 for(unsigned i=rows.n;i>0;--i)if(present(i-1)){recent=i-1;return;}
 // The scene may have our packed component even if this chooser is new.
 const bool fresh=!lookup(v.container,Text{digest.data(),32,33});
 auto def=prepare(v,Place{},blob,true);
 if(!def){
  static bool warned=false;
  if(!warned)note("Drive Hub inventory: component registration unavailable");
  warned=true;return;
 }
 // The game's next frame flushes queued textures, then renders the 128px
 // inventory thumbnails if its ready flag is clear. Invalidate once per
 // new definition, just like a normal content reload. Never edit a texture.
 if(fresh&&at(def+0x278)&&at(def+0x280)==v.resources&&read<uint8_t>(v.ed+0x15a3)==1){
  *reinterpret_cast<uint8_t*>(v.ed+0x15a3)=0;
  note("Drive Hub: requested inventory thumbnail refresh");
 }
 const Addr chooserUI=v.ed+0x448;
 reinterpret_cast<void(*)(Addr,Addr,Addr)>(image+build.chooserAdd)(chooser,chooserUI,def);
 reinterpret_cast<void(*)(Addr,Addr,int,int)>(image+build.chooserSort)(list,chooserUI,1,1);
 reinterpret_cast<void(*)(Addr,Addr)>(image+build.chooserLayout)(layout,chooserUI);
 recent=rows.n;
 note("Drive Hub inventory: rows %u -> %u",rows.n,read<Ring>(chooser+0x60).n);
}
