#pragma once
#include <windows.h>
#include "editor_service.h"
#include "shortcuts.hpp"

// Driven by the owner of a workbench window on the editor thread. No process-wide
// hooks or polling. Mouse positions must be physical client pixels in TwFrame.
struct WorkbenchInput {
 uint64_t session=0,vehicle=0,revision=0;
 bool held=false,precision=false;
 bool keyHeld[256]{};
 int route(const TwEditorService &service,uint64_t id,UINT msg,WPARAM key,LPARAM pos,
           bool alt,bool shift,bool ctrl,TwAccept commit,void *context){
  TwStatus s{};
  if(!id||!service.status(id,&s)){*this={};return TW_STALE;}
  if(session!=id||vehicle!=s.vehicle||revision!=s.revision){
   *this={};session=id;vehicle=s.vehicle;revision=s.revision;
  }
  TwInput input{vehicle,revision,s.frame,0,alt,shift||precision,0,0,0};
  if(msg==WM_KILLFOCUS||msg==WM_CANCELMODE||msg==WM_CAPTURECHANGED){
   *this={};input.kind=TW_LOST_FOCUS;
   return service.input(id,&input,commit,context);
  }
  if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK||msg==WM_LBUTTONUP||msg==WM_MOUSEMOVE){
   const bool down=msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK;
   if(!down&&!held)return TW_SKIP;
   input.x=short(LOWORD(pos));input.y=short(HIWORD(pos));
   input.kind=down?TW_DOWN:msg==WM_MOUSEMOVE?TW_MOVE:TW_UP;
   int result=service.input(id,&input,commit,context);
   if(down)held=result==TW_USED||result==TW_REJECTED;
   if(msg==WM_LBUTTONUP||result==TW_STALE)held=false;
   return result;
  }
  if(key>=256)return TW_SKIP;
  if(msg==WM_KEYUP||msg==WM_SYSKEYUP){
   bool used=keyHeld[key];keyHeld[key]=false;
   return used?TW_USED:TW_SKIP;
  }
  if(msg!=WM_KEYDOWN&&msg!=WM_SYSKEYDOWN)return TW_SKIP;
  input.kind=twkeys::resolve(s,int(key),alt,shift,ctrl);
  if(input.kind==twkeys::AxisToggle){
   if(!(pos&(1LL<<30)))precision=!precision;
   keyHeld[key]=true;return TW_USED;
  }
  if(input.kind==TW_CHAR){
   input.character=(key>=VK_NUMPAD0&&key<=VK_NUMPAD9)?'0'+int(key)-VK_NUMPAD0:
     (key==VK_OEM_PERIOD||key==VK_DECIMAL)?'.':
     (key==VK_OEM_MINUS||key==VK_SUBTRACT)?'-':
     (key==VK_BACK||key==VK_DELETE)?8:int(key);
  }
  if(!input.kind)return TW_SKIP;
  if(input.kind!=TW_CHAR&&(pos&(1LL<<30)))return keyHeld[key]?TW_USED:TW_SKIP;
  int result=service.input(id,&input,commit,context);
  keyHeld[key]=result==TW_USED||result==TW_APPLIED||result==TW_REJECTED;
  return result;
 }
};
