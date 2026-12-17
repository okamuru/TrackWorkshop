#pragma once
// Only exact Windows x64 images are eligible. All offsets are relative to
// the loaded game module. Structures are validated again at each capture.
struct GameBuild {
 uint32_t number;
 size_t bytes;
 BYTE sha[32];
 Addr resizeStorage;
 Addr computeHash;
 Addr bindDefinition;
 Addr bindLua;
 Addr registerMod;
 Addr measureBody;
 Addr mainReturnA;
 Addr mainReturnB;
 Addr growRegistry;
 Addr gameAlloc;
 Addr gameClass;
 Addr applicationClass;
 Addr editorClass;
 Addr luaClass;
 Addr luaBaseClass;
 Addr registerPalette,chooserClass,chooserAdd,chooserSort,chooserLayout;
};
static constexpr GameBuild versions[]={
 {27340518,14849024,
  {0x43,0x2a,0x3c,0xcd,0x5f,0x35,0xb4,0xcd,0x6c,0xad,0x1b,0x74,0x57,0x9a,0x9b,0x0b,0xb9,0xbc,0x72,0xc7,0x06,0xd6,0xe0,0x2b,0x76,0x11,0x5a,0xb1,0xd8,0x3d,0x9c,0x09},
  0x1835d0, // resizeStorage
  0x3798c0, // computeHash
  0x38a3d0, // bindDefinition
  0x39c240, // bindLua
  0x4d2de0, // registerMod
  0x50d7d0, // measureBody
  0x8fe3a6, // mainReturnA
  0x8fe3c8, // mainReturnB
  0x943d60, // growRegistry
  0x9bbe38, // gameAlloc
  0xbaa488, // gameClass
  0xbc7cf0, // applicationClass
  0xbfd920, // editorClass
  0xc12850, // luaClass
  0xc467e0, // luaBaseClass
  0x4d2840,0xbcd4e8,0x674db0,0x66f940,0x2acfa0,
 },
 {27424410,14855680,
  {0xef,0xd6,0xfd,0x77,0x54,0xe3,0x68,0x88,0x61,0x6a,0xbf,0x08,0x0a,0x5f,0x59,0xdc,0xc5,0x36,0xb5,0x3e,0xad,0x83,0xe5,0x2f,0x41,0xe7,0x24,0x74,0x6e,0xc7,0x64,0xe7},
  0x1835d0, // resizeStorage
  0x37b2a0, // computeHash
  0x38bdb0, // bindDefinition
  0x39dc90, // bindLua
  0x4d4830, // registerMod
  0x50f220, // measureBody
  0x8fff06, // mainReturnA
  0x8fff28, // mainReturnB
  0x9458c0, // growRegistry
  0x9bd998, // gameAlloc
  0xbafc78, // gameClass
  0xbcdb90, // applicationClass
  0xc02ac0, // editorClass
  0xc16eb8, // luaClass
  0xc4b0b0, // luaBaseClass
  0x4d4290,0xbd32b8,0x6767e0,0x671370,0x2ae980,
 },
};
static const GameBuild* identify(const Bytes &contents){
 BYTE sum[32];DWORD len=sizeof sum;
 for(const auto &v:versions){
  if(contents.size()!=v.bytes)continue;
  if(CryptHashCertificate(0,CALG_SHA_256,0,contents.data(),DWORD(contents.size()),sum,&len)&&
     len==sizeof sum&&!memcmp(v.sha,sum,sizeof sum))return &v;
 }
 return nullptr;
}
static const GameBuild* gameBuild(){
 static const GameBuild* value=[]()->const GameBuild*{
  wchar_t path[32768];DWORD size=GetModuleFileNameW(nullptr,path,32768);
  if(!size||size>=32768)return nullptr;
  std::ifstream exe(fs::path(path),std::ios::binary);
  if(!exe)return nullptr;
  auto v=identify(Bytes(std::istreambuf_iterator<char>(exe),{}));
  if(v)note("Recognised Stormworks build %u",v->number);
  else note("Unrecognised game image. Workbench disabled.");
  return v;
 }();
 return value;
}
static bool supported(){return gameBuild()!=nullptr;}
