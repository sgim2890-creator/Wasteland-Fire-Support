#pragma once
// FO4 Steam 1.11.240 only. Dispatch at the concrete camera's ButtonEvent slot.
// No modification of instructions, the event, or the furniture/bleedout tables.
namespace selectionRC2 {
struct Button {
 P table,device,type,next;
 U unknown,handled;
 P control;
 U key,flags;
 float value,timer;
};
static_assert(sizeof(Button)==64 && offsetof(Button,key)==48);
using Callback=void(*)(void*,Button*);
inline bool wheel(const Button* e){
 return e&&e->device==1&&e->type==0&&(e->key==8||e->key==9);
}
inline bool permitBlock(bool playable,bool idle,bool linked,uint64_t selection){
 return playable&&idle&&linked&&selection==0x52433201ull;
}
bool selecting(){
 return GetCurrentThreadId()==gameThread&&standalone::local&&standalone::wheelRC.eligible&&
  !standalone::wheelRC.cancelled&&ready&&!dead&&!ticket::token&&held(cfg.RequestKey)&&foreground()&&!held(VK_RBUTTON)&&!held(VK_ESCAPE);
}
inline unsigned skipped[2]{};
template<int I> inline Callback original{};
template<typename F> bool route(void* state,Button* e,bool active,F pass){
 if(active&&wheel(e))return true;
 pass(state,e);return false;
}
template<int I> void cameraButton(void* state,Button* event){
 if(route(state,event,wheel(event)&&selecting(),original<I>)){
  // If this handler runs first, consume the same ButtonEvent here.
  if(event->value!=0){
   standalone::wheelRC.notch(event->key==8?-1:1,false,GetTickCount64());
   ++standalone::wheelRC.camera;
  }
  event->handled=1;event->value=event->timer=0;event->key=0xff;
  if(rc::enabled&&++skipped[I]<=64)record("[WFS_HUD] camera wheel skipped pov=%d key=%u count=%u",I?3:1,event->key,skipped[I]);
  return;
 }

}
#ifndef WFS_TEST
template<int I> bool registerSlot(P offset,P handler,P locator){
 auto slot=reinterpret_cast<void**>(base+offset);
 MEMORY_BASIC_INFORMATION region3{};
 // Identify the concrete class by MSVC complete-object locator, not a neighboring
 // ShouldHandleEvent method which is independently replaceable.
 if(!VirtualQuery(slot-9,&region3,sizeof region3)||region3.State!=MEM_COMMIT||
    (region3.Protect&(PAGE_GUARD|PAGE_NOACCESS))||P(slot)+8>P(region3.BaseAddress)+region3.RegionSize||
    P(slot[-9])!=base+locator){
  record("[WFS_HUD] pov=%d slot skipped (camera class mismatch)",I?3:1);return false;
 }
 auto expected=*slot;
 bool vanilla=P(expected)==base+handler;
 if(!vanilla){
  MEMORY_BASIC_INFORMATION target3{};
  if(!VirtualQuery(expected,&target3,sizeof target3)||target3.Type!=MEM_IMAGE||
     target3.State!=MEM_COMMIT||!(target3.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))||
     (target3.Protect&PAGE_GUARD)){
   record("[WFS_HUD] pov=%d unknown target left intact",I?3:1);return false;
  }
  char path3[MAX_PATH]{};
  if(!GetModuleFileNameA(HMODULE(target3.AllocationBase),path3,MAX_PATH))return false;
  const char* last3=strrchr(path3,92);
  const char* module3=last3?last3+1:path3;
  bool compatible3=(!_stricmp(module3,"WCB.dll")&&GetProcAddress(HMODULE(target3.AllocationBase),"WCB_CoexistV1"))||!_stricmp(module3,"POVSwitchingFix.dll")||!_stricmp(module3,"ReloadFixAE.dll");
  record("[WFS_HUD] pov=%d previous=%.100s chain=%d",I?3:1,module3,compatible3);
  if(!compatible3)return false;
 }
 DWORD protection{};
 if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&protection)){
  record("[WFS_HUD] pov=%d read-only slot error=%lu",I?3:1,GetLastError());return false;
 }
 original<I> = reinterpret_cast<Callback>(expected);
 void* prior=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&cameraButton<I>),expected);
 DWORD unused{};
 if(!VirtualProtect(slot,sizeof(void*),protection,&unused))record("[WFS_HUD] camera slot protection restore error=%lu",GetLastError());
 if(prior!=expected)record("[WFS_HUD] pov=%d handler changed during registration",I?3:1);
 return prior==expected;
}
void install(){
 static bool done=false;
 if(done)return;
 done=true;
 bool fp3=registerSlot<0>(0x25aab48,0x1021450,0x2a53de0);
 bool tp=registerSlot<1>(0x2522ac8,0x102e050,0x29832d0);
 record("[WFS_HUD] camera button fp=%d tp=%d BakaModule=%d (0=slot unavailable, preserve existing handler)",fp3,tp,GetModuleHandleW(L"BakaDisablePOVScroll.dll")!=nullptr);
}
#endif
}
