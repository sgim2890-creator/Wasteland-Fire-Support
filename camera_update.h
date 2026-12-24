#pragma once
// v1.11.240 FreeCameraState::Update only. Never replace a foreign handler.
namespace freeUpdate {
 struct Pose{V eye;float rotation[2];};
 mutex guard;
 P state{},slot{};
 Pose desired{};
 atomic<U> calls{},overwrites{},threadId{};
 void afterUpdate(P self,P next){
  call<void>(0x10223d0,self,next);
  lock_guard lock(guard);
  if(!state||self!=state||!own.cam||camera()!=own.cam||mem<P>(own.cam,0x28)!=self)return;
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
  if(target==base+0x10223d0&&change(target,P(afterUpdate)))state=own.freeState;
  record("09 FreeCamera.Update slot=%p target=%p expected=%p attached=%d fallback=task",
   (void*)slot,(void*)target,(void*)(base+0x10223d0),state!=0);
 }
 void end(){
  lock_guard lock(guard);
  if(state){
   bool ok=change(P(afterUpdate),base+0x10223d0);
   record("10 Update calls=%u changes=%u tid=%u detached=%d",calls.load(),overwrites.load(),threadId.load(),ok);
  }
  state=slot=0;
 }
}
