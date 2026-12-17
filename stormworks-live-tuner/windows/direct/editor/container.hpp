#pragma once
#include "editor.h"
#include <vector>
#include <algorithm>
#include <cstring>

// The shared builder consumes an XML-first container with one trailing zero.
// The Windows SDK v1 envelope includes the definition name and no trailer.
namespace tw {
struct Envelope {
 using Bytes=std::vector<uint8_t>;
 Bytes prefix;
 static void length(Bytes &b){
  uint32_t size=uint32_t(b.size()-4);
  std::memcpy(b.data(),&size,4);
 }
 bool decode(TrackInput &t,Bytes &scratch){
  if(!t.bin||t.size<8||t.size>33554432)return false;
  uint32_t size,version;
  std::memcpy(&size,t.bin,4);
  if(size!=uint32_t(t.size-4))return false;
  std::memcpy(&version,t.bin+4,4);
  prefix.clear();
  if(version!=1)return t.bin[4]=='<'&&t.bin[t.size-1]==0;
  auto limit=t.bin+std::min(t.size,8+4096+1);
  auto zero=std::find(t.bin+8,limit,0);
  if(zero==limit||zero==t.bin+8||zero+1>=t.bin+t.size||zero[1]!='<')return false;
  prefix.assign(t.bin+4,zero+1);
  scratch.resize(4);
  scratch.insert(scratch.end(),zero+1,t.bin+t.size);
  scratch.push_back(0);length(scratch);
  t.bin=scratch.data();t.size=int(scratch.size());return true;
 }
 bool encode(CompiledTrack &t,Bytes &out)const{
  if(prefix.empty())return true;
  if(!t.bytes||t.size<8||t.bytes[t.size-1]||t.size-1+prefix.size()>33554432)return false;
  out.reserve(t.size-1+prefix.size());out.resize(4);
  out.insert(out.end(),prefix.begin(),prefix.end());
  out.insert(out.end(),t.bytes+4,t.bytes+t.size-1);length(out);
  t.bytes=out.data();t.size=int(out.size());return true;
 }
};
}
