#pragma once
#include <string_view>
#include <unordered_map>
namespace tw {
// Shared by the UI and SWML on the editor thread. Keep Japanese source
// strings as stable keys, including whitespace in numeric fragments.
inline bool english=false;
inline bool (*saveLanguage)(bool)=nullptr;
inline const wchar_t *tr(const wchar_t *ja){
 if(!english||!ja)return ja;
 static const std::unordered_map<std::wstring_view,const wchar_t*> dictionary={
#define TW_TEXT(jp,en) {jp,en},
#include "en.inc"
#undef TW_TEXT
 };
 const auto it=dictionary.find(ja);
 return it==dictionary.end()?ja:it->second;
}
}
