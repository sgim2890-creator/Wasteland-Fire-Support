#pragma once
// All samples are read on the game thread. A stale pointer from a previous save is never dereferenced.
struct ControlSample{
 P cam{},state{},p{},mgr{},pc{};
 U enabled{},forced{},other{},otherForce{},flags{},action{};
 float fov{},modelFov{},speed{},target{},moveX{},moveY{},lookX{},lookY{};
 V playerPos{},angles{};
 bool loaded{},autoMove{},heldMove{};
 ControlSample(){
  p=player();cam=camera();mgr=manager();pc=ptr(0x31f0b80);
  if(accessible(cam,0x170)){
   state=mem<P>(cam,0x28);fov=mem<float>(cam,0x168);modelFov=mem<float>(cam,0x16c);
  }
  if(accessible(p,0x140)){
   playerPos=mem<V>(p,0xd0);angles=mem<V>(p,0xc0);
   flags=mem<U>(p,0x130);action=mem<U>(p,0x134);loaded=mem<P>(p,0xf0)!=0;
  }
  if(accessible(mgr,0x128)){
   enabled=mem<U>(mgr,0x118);other=mem<U>(mgr,0x11c);
   forced=mem<U>(mgr,0x120);otherForce=mem<U>(mgr,0x124);
  }
  if(accessible(pc,0x90)){
   moveX=mem<float>(pc,0x44);moveY=mem<float>(pc,0x48);
   lookX=mem<float>(pc,0x4c);lookY=mem<float>(pc,0x50);autoMove=mem<BYTE>(pc,0x88)!=0;
  }
  heldMove=held('W')||held('A')||held('S')||held('D');
  speed=mem<float>(base+0x2f4ba38);target=mem<float>(base+0x2f4ba3c);
 }
};
struct CameraAudit{
 optional<ControlSample> before;
 double after{},next{};
 bool live{},half{},almost{},top{},entered{};
 int wrongSign{};
 void log(const char* tag){
  if(!cfg.Diagnostics&&!cfg.VerboseLogging)return;
  ControlSample s;
  P root=accessible(s.cam,0x30)?mem<P>(s.cam,0x20):0;
  Lens l(root);
  V r=accessible(root,0xb0)?mem<V>(root,0xa0):V{};
  U id=accessible(s.state,0x28)?mem<U>(s.state,0x20):999;
  float rawPitch=0,rawYaw=0,qn=0;
  bool quatOK=false;
  if(id==3&&s.state==own.freeState&&own.active&&stateOK(s.state,s.cam,3)){
   rawPitch=mem<float>(s.state,0x34);rawYaw=mem<float>(s.state,0x38);
   struct alignas(16) Quaternion{float w,x,y,z;} q{};
   mem<void(*)(P,Quaternion*)>(mem<P>(s.state),12*8)(s.state,&q);
   qn=q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z;
   quatOK=isfinite(qn)&&fabs(qn-1)<.02f;
  }
  record("%s camera=%p state=%p id=%u xyz=(%.2f %.2f %.2f) root=(%.2f %.2f %.2f) player=(%.2f %.2f %.2f) playerAngles=(%.3f %.3f %.3f) dir=(%.4f %.4f %.4f) pyrDeg=(%.2f %.2f %.2f) rawPitchYaw=(%.5f %.5f) matrixOK=%d det=%.4f orthError=%.5f quatSample=%d quatNorm2=%.5f quatOK=%d finite=%d fov=%.2f/%.2f speed=%.3f/%.3f",
   tag,(void*)s.cam,(void*)s.state,id,l.origin.x,l.origin.y,l.origin.z,r.x,r.y,r.z,
   s.playerPos.x,s.playerPos.y,s.playerPos.z,s.angles.x,s.angles.y,s.angles.z,l.forward.x,l.forward.y,l.forward.z,
   l.pitch(),l.yaw(),l.roll(),rawPitch,rawYaw,l.rotationOK,l.det,l.matrixError,id==3&&own.active,qn,quatOK,
   finiteVec(l.origin)&&finiteVec(l.forward)&&isfinite(s.fov),s.fov,s.modelFov,s.speed,s.target);
  P cell=accessible(s.p,0xc0)?mem<P>(s.p,0xb8):0;
  record("%s enabled=%08X other=%08X forced=%08X/%08X move=(%.3f %.3f) look=(%.3f %.3f) auto=%d heldWASD=%d actor=%08X/%08X ownLayer=%p locked=%d mouse=%d active=%d hooked=%d updates=%u cell=%p attached=%d renderCamera=%p projectionOK=%d nearFar=%.3f/%.1f renderDistance=%.2f wfsPost=0 wfsFade=0 wfsFX=0 globalRenderWrites=0",
   tag,s.enabled,s.other,s.forced,s.otherForce,s.moveX,s.moveY,s.lookX,s.lookY,s.autoMove,s.heldMove,s.flags,s.action,
   (void*)own.layer,own.locked,keys.mouse!=nullptr,own.active,freeUpdate::state!=0,freeUpdate::calls.load(),
   (void*)cell,accessible(cell,0xd8)&&exterior(cell),(void*)l.child,l.projectionOK,l.nearZ,l.farZ,dist(r,l.origin));
  if(l.child){
   float m[16];memcpy(m,(void*)(l.child+0x120),sizeof m);
   record("%s projection=[%.4g %.4g %.4g %.4g / %.4g %.4g %.4g %.4g / %.4g %.4g %.4g %.4g / %.4g %.4g %.4g %.4g]",
    tag,m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9],m[10],m[11],m[12],m[13],m[14],m[15]);
  }
  if(before&&!live){
   const auto& b=*before;
   record("%s samePlayer=%d sameCamera=%d originalState=%d inputDelta=%08X forcedDelta=%08X/%08X fovDelta=%.4f speedDelta=%.4f directionDelta=%.4f",
    tag,b.p==s.p,b.cam==s.cam,b.state==s.state,b.enabled^s.enabled,b.forced^s.forced,b.otherForce^s.otherForce,
    s.fov-b.fov,s.speed-b.speed,dist(b.angles,s.angles));
  }
 }
 void begin(){
  if(cfg.Diagnostics||cfg.VerboseLogging)before.emplace();else before.reset();
  live=true;half=almost=top=entered=false;wrongSign=0;after=next=0;
  if(!before)return;
  log("PRE_ACTIVATION");
  record("camera configuration height=%.1f down=%.1f transition=%.2f hold95=%d skipEnter=%d postRequested=%d fadeRequested=%d effectsRequested=%d no WFS image effects installed",
    cfg.Altitude,cfg.angle,cfg.Ascent,cfg.hold95,cfg.holdTop,cfg.post,cfg.fade,cfg.effects);
 }
 void exit(){
  if(!live)return;
  live=false;if(before){log("PLAYER_RESTORE");after=now()+1;}
 }
 void check(double t){
  if(!live&&after>0&&t>=after){
   after=0;log("POST_RESTORE_1SEC");before.reset();
  }
 }
 void sample(double t){
  if(!before)return;
  double f=(t-obs.begin)/cfg.Ascent;
  if(f>=.5&&!half){half=true;log("CAMERA_ASCENT_50");}
  if(f>=.95&&!almost){almost=true;log("CAMERA_ASCENT_95");}
  if(f>=1&&!cfg.hold95&&!top){top=true;log("CAMERA_ASCENT_COMPLETE");}
  if(top&&!cfg.holdTop&&!entered){entered=true;log("TACTICAL_VIEW_ENTER");next=t+.35;}
  if(cfg.VerboseLogging&&f>=.95&&t>=next){next=t+1;log("TACTICAL_VIEW_UPDATE");}
 }
} audit;
