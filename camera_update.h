#pragma once
// v1.11.240 FreeCameraState::Update only. Preserve an existing executable handler at the verified 1.11.240 slot.
namespace freeUpdate {
 struct Pose{V eye;float rotation[2];};
 mutex guard;
 P state{},slot{};
 Pose desired{};
 void afterUpdate(P,P);
 atomic<P> previous{};
 thread_local bool chaining{};
 bool compatible(P target){
  if(target==base+0x10223d0)return true;
  if(slot!=base+0x25aa840||target==P(afterUpdate)||!target)return false;
  MEMORY_BASIC_INFORMATION info{};
  if(!VirtualQuery((void*)target,&info,sizeof info)||info.State!=MEM_COMMIT||info.Type!=MEM_IMAGE||
     (info.Protect&PAGE_GUARD)||!(info.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))||
     P(info.AllocationBase)==base)return false;
  char path[MAX_PATH]{};
  GetModuleFileNameA(HMODULE(info.AllocationBase),path,MAX_PATH-1);
  record("[WFS_CAMERA] previous=%s rva=%llx",strrchr(path,92)?strrchr(path,92)+1:path,target-P(info.AllocationBase));
  return true;
 }
 atomic<U> calls{},overwrites{},threadId{};
 void afterUpdate(P self,P next){
  P handler4=previous.load();
  if(chaining||!handler4||handler4==base+0x10223d0){
   call<void>(0x10223d0,self,next);
   if(chaining)return;
  }else{
   chaining=true;reinterpret_cast<void(*)(P,P)>(handler4)(self,next);chaining=false;
  }
  lock_guard lock(guard);
  if(!state||self!=state||!own.cam||camera()!=own.cam||mem<P>(own.cam,0x28)!=self)return;
  if(GetCurrentThreadId()==gameThread&&stats41::enabled&&raven.combat()){
   static U lastSession{};static double prior{};
   double t=now();if(lastSession==sessionId.load()&&prior)stats41::series[stats41::Gap].push(1000*(t-prior));
   prior=t;lastSession=sessionId.load();
  }
  ++calls;threadId=GetCurrentThreadId();
  if(dist(mem<V>(self,0x28),desired.eye)>.25f)++overwrites;
  mem<V>(self,0x28)=desired.eye;
  memcpy((void*)(self+0x34),desired.rotation,8);
 }
 bool change(P from,P to){
  DWORD prior{},unused{};
  if(!slot||!VirtualProtect((void*)slot,sizeof(P),PAGE_READWRITE,&prior))return false;
  P was=P(InterlockedCompareExchangePointer((void* volatile*)slot,(void*)to,(void*)from));
  if(!VirtualProtect((void*)slot,sizeof(P),prior,&unused))record("09 page protection restore error=%lu",GetLastError());
  return was==from;
 }
 void publish(){
  lock_guard lock(guard);
  desired.eye=obs.eye;desired.rotation[0]=own.pitch+(sortie.locked?view.shake(now())*cfg.AirShake/max(.01f,float(cfg.ImpactShakeStrength)):view.shake(now()));desired.rotation[1]=(sortie.locked&&sortie.mirrorYaw&&director.live)?-director.yaw:director.yaw;
  if(!state||(!calls.load()&&now()-obs.begin>.25)){own.pose();mem<float>(own.freeState,0x34)=desired.rotation[0];mem<float>(own.freeState,0x38)=desired.rotation[1];}
 }
 void begin(){
  calls=0;overwrites=0;threadId=0;
  publish();
  lock_guard lock(guard);
  slot=mem<P>(own.freeState)+11*8;
  P target=mem<P>(slot);
  if(compatible(target)){
   previous=target;
   if(change(target,P(afterUpdate)))state=own.freeState;
  }
  record("09 FreeCamera.Update slot=%p target=%p expected=%p attached=%d fallback=task",
   (void*)slot,(void*)target,(void*)(base+0x10223d0),state!=0);
 }
 void end(){
  lock_guard lock(guard);
  if(state){
   bool ok=change(P(afterUpdate),previous.load());
   record("10 Update calls=%u changes=%u tid=%u detached=%d",calls.load(),overwrites.load(),threadId.load(),ok);
  }
  state=slot=0;
 }
}
