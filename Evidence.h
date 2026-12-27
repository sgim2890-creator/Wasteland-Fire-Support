#pragma once
// Read-only hit evidence on the 1.11.240 health call. Forward all arguments unchanged.
namespace standalone {
inline bool legendary(P actor){
 static constexpr U ids[]={
#include "Legendary.inc"
 };
 auto npc=mem<P>(actor,0xe0);
 return accessible(npc,0x1b)&&mem<BYTE>(npc,0x1a)==45&&binary_search(begin(ids),end(ids),mem<U>(npc,0x14));
}
inline atomic<uint64_t> hits[1024]{};
inline void noteHit(U id,bool head){
 hits[id%size(hits)].store(head?(uint64_t(id)<<32)|GetTickCount():0);
}
inline bool headshot(P a){
 U id=mem<U>(a,0x14);
 auto hit=hits[id%size(hits)].load();
 return id&&hit>>32==id&&GetTickCount()-U(hit)<1200;
}
#ifndef WFS_TEST
inline bool observe(P target,float value,P source,P data)noexcept{
 if(ready&&source&&source==player()&&value>0&&accessible(target,0x420)&&accessible(data,0xe0)){
  auto race=mem<P>(target,0x418);
  noteHit(mem<U>(target,0x14),mem<U>(data,0xd0)==1&&accessible(race,0x18)&&mem<U>(race,0x14)==0x13746);
 }
 return reinterpret_cast<bool(*)(P,float,P)>(base+0xc63400)(target,value,source);
}
inline bool installEvidence(){
 auto match=[](U r,U n,U hash){
  if(!accessible(base+(r&~7u),n+(r&7u)))return false;
  U h=2166136261u;
  for(U j=0;j<n;j++)h=(h^mem<BYTE>(base+r,j))*16777619u;
  return h==hash;
 };
 if(!match(0xcd31bc,24,0xa55b38d9)||!match(0xc63400,12,0xb7ff5394)||!match(0xcd2cbf,6,0x6eeb7f1a))return false;
 P site=base+0xcd31cd;
 int prior=0xc63400-0xcd31d2;
 if(mem<BYTE>(site)!=0xe8||mem<int>(site,1)!=prior)return false;
 // WCB 0.9.5 Site::install uses the live HitData in R13 as argument four.
 for(P off=0x4300000;off<0x70000000;off+=65536){
  MEMORY_BASIC_INFORMATION region{};auto page=(void*)(base+off);
  if(!VirtualQuery(page,&region,sizeof region)||region.State!=MEM_FREE||
    !(page=VirtualAlloc(page,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE)))continue;
  BYTE code[]={0x4d,0x8b,0xcd,0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};
  P fn=P(observe);memcpy(code+5,&fn,8);memcpy(page,code,sizeof code);
  DWORD old{},unused{};
  if(!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),page,sizeof code)||
     !VirtualProtect((void*)(site+1),4,PAGE_EXECUTE_READWRITE,&old)){
   VirtualFree(page,0,MEM_RELEASE);return false;
  }
  bool ok=mem<int>(site,1)==prior;
  if(ok)mem<int>(site,1)=int(P(page)-site-5);
  else VirtualFree(page,0,MEM_RELEASE);
  VirtualProtect((void*)(site+1),4,old,&unused);FlushInstructionCache(GetCurrentProcess(),(void*)site,5);
  return ok;
 }
 return false;
}
#endif
}
extern "C" __declspec(dllexport) void WFS_HitEvidence(U id,U head){standalone::noteHit(id,head!=0);}
