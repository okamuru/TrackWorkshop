#pragma once
// The game owns the HWND. Run on its thread only. Forward every unhandled
// message to the previous procedure, including when another mod is above us.
namespace workbenchWindow {
inline HWND target=nullptr;
inline WNDPROC previous=nullptr;
inline WNDPROC handler=nullptr;

inline LRESULT CALLBACK dispatch(HWND h,UINT msg,WPARAM w,LPARAM l){
 auto next=previous;
 if(h!=target||!next)return DefWindowProcW(h,msg,w,l);
 if(msg==WM_NCDESTROY){
  handler=nullptr;target=nullptr;previous=nullptr;
  return CallWindowProcW(next,h,msg,w,l);
 }
 if(handler)return handler(h,msg,w,l);
 return CallWindowProcW(next,h,msg,w,l);
}
inline LRESULT forward(HWND h,UINT msg,WPARAM w,LPARAM l){
 return CallWindowProcW(previous,h,msg,w,l);
}
inline bool attach(HWND h,WNDPROC callback){
 if(!h||!callback||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return false;
 if(target&&target!=h)return false;
 if(!target){
  auto old=GetWindowLongPtrW(h,GWLP_WNDPROC);
  if(!old||old==reinterpret_cast<LONG_PTR>(dispatch))return false;
  auto next=SetWindowLongPtrW(h,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(dispatch));
  if(!next)return false;
  previous=reinterpret_cast<WNDPROC>(next);target=h;
 }
 handler=callback;
 return true;
}
inline void detach(HWND h){
 if(!h||h!=target||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return;
 handler=nullptr;
 // Never displace another mod. Stay a transparent pass-through until the
 // window is destroyed if the chain has changed since we attached.
 if(GetWindowLongPtrW(h,GWLP_WNDPROC)==reinterpret_cast<LONG_PTR>(dispatch)&&
    SetWindowLongPtrW(h,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(previous))){
  target=nullptr;previous=nullptr;
 }
}
}
