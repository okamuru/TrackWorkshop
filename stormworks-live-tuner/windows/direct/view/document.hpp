#pragma once
#include "lens.hpp"
#include "practice.h"
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <iomanip>
#include <windows.h>
#include <wincrypt.h>
namespace tw {
namespace fs=std::filesystem;
using Data=std::vector<uint8_t>;
using Pair=std::array<Data,2>;
inline Data readBytes(const fs::path &f){
 auto len=fs::file_size(f);if(!len||len>33554432)throw std::runtime_error("Size");
 Data d(len);
 if(!std::ifstream(f,std::ios::binary).read((char*)d.data(),d.size()))throw std::runtime_error("Read");
 return d;
}
inline void writeBytes(const fs::path &f,const Data &d){
 std::ofstream stream(f,std::ios::binary);stream.write((const char*)d.data(),d.size());stream.close();
 if(!stream||readBytes(f)!=d)throw std::runtime_error("Save");
}
inline std::string partID(const Data &bin){
 if(bin.size()<8)throw std::runtime_error("BIN");
 // Stormworks identifies the component by MD5 of the payload.
 BYTE hash[16];DWORD size=16;
 if(!CryptHashCertificate(0,CALG_MD5,0,bin.data()+4,DWORD(bin.size()-4),hash,&size))throw std::runtime_error("ID");
 std::ostringstream out;for(BYTE b:hash)out<<std::hex<<std::setfill('0')<<std::setw(2)<<int(b);
 return out.str();
}
struct Document {
 Pair committed;
 std::unique_ptr<Workshop,decltype(&workshopClose)> w{nullptr,workshopClose};
 Camera camera;
 explicit Document(const Data &b){
  camera.span=2;camera.yaw=.33;camera.pitch=.31;
  reset(Pair{b,b});
  if(!workshopOpen(w.get(),0,-1)||!apply()||!workshopOpen(w.get(),0,-1))throw std::runtime_error("Init");
 }
 void reset(const Pair &d){
  TrackInput t[2]={};
  for(int i=0;i<2;i++){
   t[i].id=i+1;t[i].position[0]=i?4:-4;t[i].position[2]=-10;t[i].mirror=i;
   t[i].rotation[0]=t[i].rotation[4]=t[i].rotation[8]=1;t[i].bin=d[i].data();t[i].size=int(d[i].size());
  }
  std::unique_ptr<Workshop,decltype(&workshopClose)> next(workshopCreate(t,2),workshopClose);
  if(!next||!workshopMeasure(next.get(),&sampleBody,1))throw std::runtime_error("Vehicle");
  committed=d;w.swap(next);
 }
 static int accept(void *ctx,const CompiledTrack *items,int n){
  auto *doc=static_cast<Document*>(ctx);
  try{
   Pair staging=doc->committed;
   for(int i=0;i<n;i++){
    auto &a=items[i];if(!a.id||a.id>2||a.size<=0)return 0;
    staging[a.id-1].assign(a.bytes,a.bytes+a.size);
   }
   doc->committed.swap(staging);return 1;
  }catch(...){return 0;}
 }
 bool apply(){return workshopCommit(w.get(),accept,this);}
 fs::path save(const fs::path &parent)const{
  // New export directories only. Publish the set after read-back validation.
  fs::path base=parent/L"Track Workshop";
  for(int k=1;fs::exists(base);k++)base=parent/(L"Track Workshop "+std::to_wstring(k));
  fs::path tmp=base;tmp+=L".partial";
  if(!fs::create_directory(tmp))throw std::runtime_error("Stage");
  try{
   fs::path folder=tmp/L"TW Practice";fs::create_directory(folder);
   std::string text=sampleXML;
   for(int i=0;i<2;i++){
    std::string token=i?"RIGHT_TRACK_ID":"LEFT_TRACK_ID",id=partID(committed[i]);
    auto loc=text.find(token);if(loc==std::string::npos)throw std::runtime_error("Layout");
    text.replace(loc,token.size(),id);
    writeBytes(folder/(id+".bin"),committed[i]);
   }
   writeBytes(tmp/L"TW Practice.xml",Data(text.begin(),text.end()));
   if(!MoveFileW(tmp.c_str(),base.c_str()))throw std::runtime_error("Publish");
  }catch(...){std::error_code ec;fs::remove_all(tmp,ec);throw;}
  return base;
 }
};
}
