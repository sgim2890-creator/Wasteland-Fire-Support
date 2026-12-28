// The ACTI is only a loader. It is never an inventory entry. Resolve exactly
// the reference returned by our quest, using its signed FF id encoded as low 24 bits.
P held519{},deleter519{};
double low519{};

bool carrierMiss{};
double nextLookup{};
int lastLookup=-1;
// A PlaceAtMe carrier can be registered outside the actor's reference array.
// Never retain a raw reference across frames. Only accept the leased ID and ACTI.
int carrierRoot(P ref,U fid,P& model){
 model=0;
 if(!accessible(ref,0xf8))return 1;
 if(mem<BYTE>(ref,0x1a)!=0x40||mem<U>(ref,0x14)!=fid)return 2;
 P obj=mem<P>(ref,0xe0),loaded=mem<P>(ref,0xf0);
 if(!accessible(obj,0x20)||mem<U>(obj,0x14)!=link.form)return 3;
 if(!accessible(loaded,16))return 4;
 model=mem<P>(loaded,8);
 return model?0:5;
}
P source519(){
 rc::Scope sourceRC("carrier_lookup");
 const float low=link.value(3);
 if(!(low>=0&&low<=16777215)||low!=float(U(low)))return 0;
 const U fid=0xff000000u|U(low);
 P model{};
 // F4SE 0.7.9 GameForms.cpp LookupFormByID, verified by bind() for AE 1.11.240.
 P ref=call<P>(0x311b80,fid);
 int reason=carrierRoot(ref,fid,model);
 if(!reason&&!Render511::node(model))reason=6;
 const char* route="FormID";
 if(reason&&accessible(cell,0x88)){
  auto refs=mem<Array>(cell,0x70);ReadRegions rr;
  if(refs.sane()&&refs.size&&rr.has(P(refs.data),refs.size*sizeof(P))){
   for(U j=0;j<refs.size;j++){
    P candidate=refs.data[j];
    if(!rr.has(candidate,0xf8)||mem<U>(candidate,0x14)!=fid)continue;
    reason=carrierRoot(candidate,fid,model);route="cell";
    if(!reason&&!Render511::node(model))reason=6;
    break;
   }
  }
 }
 if(lastLookup!=reason){
  lastLookup=reason;
  static const char* states[]={"ready","missing_ref","wrong_ref","wrong_base","no_loaded_data","no_model","not_node"};
  record("[WFS][PDA-R3] carrier=%08X ACTI=%08X route=%s status=%s",fid,link.form,route,states[reason]);
 }
 return reason?0:model;
}
bool mount519(P model,double t){
 rc::Scope mountRC("scene_attach");
 Arm::readable={};
 P n=Render511::find(model,0),left=Arm::locate(root,5),src519=Render511::find(model,3);
 if(!n||!left||!src519||!Arm::under(left,root)||!Arm::under(n,model)||
    !Render511::find(n,1)||!Render511::find(n,4)||!Render511::find(n,8)||
    Render511::find(root,0)||mem<P>(n,0x28)!=src519||!Render511::slot(left,0x3d))return false;
 deleter519=Render511::slot(n,1);if(!deleter519||!accessible(n,0x110,true))return false;
 InterlockedIncrement(reinterpret_cast<volatile LONG*>(n+8));held519=n;
 render.object=n;render.hand=left;render.source=src519;render.first=t;
 Render511::visible(n,false);
 render.mountGrip(n,left);
 bool ok=render.moved&&Render511::find(root,0)==n&&mem<P>(n,0x28)==left;
 record("[WFS][VISUAL] carrier=%08X NIF=Weapons/WFS/Terminal.nif hand=%p mount=%d parent=%p pixels=UNKNOWN",link.form,(void*)left,ok,(void*)mem<P>(n,0x28));
 return ok;
}
void detach519(){
 if(!held519)return;
 P n=held519;held519=0;
 Render511::visible(n,false);
 P parent=mem<P>(n,0x28);
 if(parent&&parent==render.hand&&Render511::node(parent)){
  auto remove=Render511::slot(parent,0x3d);
  if(remove)reinterpret_cast<void(*)(P,P)>(remove)(parent,n);
 }
 record("[WFS][VISUAL] detached=%d ref cleanup via quest",mem<P>(n,0x28)==0);
 if(InterlockedDecrement(reinterpret_cast<volatile LONG*>(n+8))==0)
  reinterpret_cast<void(*)(P)>(deleter519)(n);
 render.object=render.hand=render.source=0;render.moved=false;
}
bool same519(Equipped507& cur){
 return cur.read(actor,true)&&before.sameSet(cur);
}
Result tickVisual519(double t){
 if(!input.ownsInput())return stop("visual input layer lost",t);
 if(render.cancel()||toggleOff){
  if(test519<=2){requestReturn(t);return Result::Wait;}
  return stop("visual cancelled",t);
 }
 Equipped507 cur;
 if(!same519(cur))return stop("weapon instance changed externally",t);
 if(test519!=1){
  if(!link.sent||link.value(0)!=link.token)return stop("visual quest lease lost",t);
  link.value(2)=++link.beat;
  int stage519=int(link.value(1));
  if(stage519!=vm){vm=stage519;record("[WFS][VISUAL] vm=%d dt=%.4f",vm,t-started);}
  if(vm==-17&&nativeClip521&&pose514.played){
   sleeves522.restore();bridge522=false;nativeClip521=false;fallback519="native-idle-rejected";
   record("[WFS][CLIP] VM rejected IDLE; direct playback only");
  }
  if(vm<0&&vm!=-17)return stop("visual quest failed",t);
  if(!render.moved){
   if(t-sentAt>3.){
    if(vm==13&&act512.support&&!flow.test&&!stowAt524&&!held519&&!stowed524&&ticket::valid()&&ticket::token){
     carrierMiss=true;
     record("[WFS][PDA-R3] carrier unresolved before sheath, release lease before direct targeting");
     requestReturn(t);return Result::Wait;
    }
    return stop(vm==13?"ACTI lookup timeout":"WFS_Free quest/3D timeout",t);
   }
   if(vm!=13)return Result::Wait;
   if(native524&&nativeClip521&&stowAt524&&!stowed524&&!preparedArmRC2){
    preparedArmRC2=true;
    rc::Scope warmRig("prebind_stow");
    bool ok=pose514.bind520(root);
    record("[RC2] first key prebind=%d during native stow, no pose writes",ok);
   }
   if(native524&&stowAt524&&!stowed524&&!stow524(t)){
    sentAt=t;return problem?stop(problem,t):Result::Wait;
   }
   if(t<nextLookup)return Result::Wait;
   P model=source519();if(!model){nextLookup=t+.035;return Result::Wait;}
   if(!stowAt524)rc::span("quest_to_3d",sentAt,t);
   if(native524&&!stow524(t)){
    sentAt=t; // carrier already ready; stow has its own watchdog
    return problem?stop(problem,t):Result::Wait;
   }
   if(!mount519(model,t))return stop("visual source or left hand invalid",t);
   rc::Scope rigRC("rig_binding");
   if(test519>=3&&!(native524&&preparedArmRC2&&pose514.preparedRC2(root))){
    pose514.captured=false;
    if(!pose514.bind520(root)&&!nativeClip521)return stop("visual arm paths unavailable",t);
   }
   low519=now();
  }
  Arm::readable={};
  if(!held519||Arm::locate(root,5)!=render.hand||Render511::find(render.hand,0)!=held519||
      mem<P>(held519,0x28)!=render.hand)return stop("visual hand or root replaced",t);
 }
 if(native524&&!maskAt519){
  // The same first local key as the native IDLE. Do not mask any geometry.
  if(nativeClip521&&pose514.captured){
   bridge522=pose514.direct520(root,0,1,"stowed-first");
   record("[RC2] first pose=%d root=%p arms unmasked playback independent",bridge522,(void*)root);
  }
  maskAt519=t;
  change518(Gate518::PreparingTerminal,t);
  record("[WFS][HOLSTER] attachment ready, bound=%d nativeClip=%d",pose514.captured,nativeClip521);
 }
 if(!maskAt519){
  // Blend only towards the original below-screen key. No graph draw/sheath event.
  const bool drawn523=nativeClip521&&suppress519&&pose514.captured&&weapon==3&&test519>=3;
  if(drawn523){
   // End visible motion at the lower edge. Even a long tick cannot skip this sample.
   float lower523=Motion512::ease(max(0.,t-low519),0,.195);
   if(pose514.direct520(root,0,min(.94f,lower523),"gun-down",Pose514::Blend522::LiveLower)&&lower523<.94f)return Result::Wait;
  }else if(test519!=1&&suppress519&&pose514.captured&&t-low519<.17){
   float blend520=Motion512::ease(t-low519,0,.17);
   if(test519>=3?pose514.direct520(root,0,blend520,"lower"):pose514.apply(root,blend520,0))return Result::Wait;
  }
  if(nativeClip521&&suppress519&&pose514.captured){
   // Explicit endpoint even if time steps cross the last part of the ramp.
   bridge522=drawn523||pose514.direct520(root,0,1,"low");
   if(bridge522)mask517.sleeve522=&sleeves522;
  }
  maskAt519=t;change518(Gate518::TransitionHidden,t);
  transition518(t,"gun-only");
  // Finish the local rotation only after the gun has been culled.
  if(drawn523&&!pose514.direct520(root,0,1,"low"))endBridge522();
  mask517.sleeve522=nullptr;
  if(sleeves522.pending)sleeveAt522=now();
  if(bridge522)record("[WFS][JOIN] endpoint applied, armShapes=%d before Activate",sleeves522.used);
  record("[WFS][VISUAL] gun mask found=%d held=%d leftRight=%d draw=%u",mask517.found&4,mask517.used,mask517.found&3,weapon);
  if(test519==2)Render511::visible(held519,true);
 }
 if(t-maskAt519>=4.8){if(test519<=2){requestReturn(t);return Result::Wait;}return stop("visual mask safety limit",t);}
 if(test519<=2){
  if(test519==2&&pose514.captured)pose514.apply(root,Motion512::ease(t-maskAt519,0,.28),2);
  return Result::Wait;
 }
 if(nativeClip521){
  if(!pose514.played){
   if(vm!=13||link.value(4)!=0)return stop("visual request not armed",t);
   if(!bridge522)pose514.release(root);
   pose514.played=true;pose514.issued=now();
   change518(Gate518::PreparingTerminal,t);
   link.value(4)=1;
   record("[WFS][CLIP] native Activate once, VM13, no equipment switch");
   return Result::Wait;
  }
  if(vm!=1){
   if(bridge522&&t-pose514.issued<.24){
    if(!pose514.direct520(root,0,1,"hold"))endBridge522();
   }else if(bridge522)endBridge522();
   if(t-pose514.issued>1.5){
    record("[WFS][CLIP] no response vm=%d replay=%.0f tasks=%u ui=%u",vm,link.value(4),tasks521,ui521);
    return stop("native Activate not acknowledged",t);
   }
   return Result::Wait;
  }
  if(!animationAt){
   rc::span("clip_ack",pose514.issued,t);
   animRequest=true;animationAt=t;
   if(bridge522&&!pose514.direct520(root,0,1,"ready"))endBridge522();
   sleeves522.restore();
   Render511::visible(held519,true);
   if(native524){
    P body524=Render511::find(held519,4);
    record("[WFS][HOLSTER] Activate ACK draw=%u bodyHiddenDepth=%d pixels=UNKNOWN",weaponState524(),body524?Render511::hidden(body524):-2);
   }
   record("[WFS][CLIP] native accepted after=%.3f playback=UNKNOWN",t-pose514.issued);
  }
 }else{
  if((vm!=13&&vm!=-17)||link.value(4)!=0)return stop("unexpected visual channel change",t);
  if(!animationAt){
   if(!pose514.captured&&!pose514.bind520(root))return stop("direct rig unavailable",t);
   animationAt=t;act512.epoch=t;act512.instance=held519;
   change518(Gate518::PreparingTerminal,t);
   record("[WFS][DIRECT] start local clip");
  }
 }
 return perform512(t);
}
