Motion512 act512;
double restoreLog512{};
unsigned cues3{};
void foleyOnce3(int k3,double u3){
 if(!opt.audio||!standalone::opt.sound||!opt.volume||((k3==2||k3==3)&&!opt.click)||(k3==6&&!opt.confirm)||(k3==8&&!opt.hiss))return;
 if(cues3&(1u<<k3)){fx3.report(k3,"duplicate_blocked",u3);return;}
 cues3|=1u<<k3;
 fx3.play(k3,u3);
}
void approve517(double t){
 auto& a=act512;
 if(a.contact&&!(a.fired&32)){
  if(opt.effects&&a.lcd!=2){Motion512::screen(a.instance,2);a.lcd=2;}
  a.fired|=32;foleyOnce3(5,a.sample(t-a.epoch));flow.change(Step::Authorize,t);events|=512;
  record("[WFS][TAP] tap observed soundEnabled=%d screen=%d",opt.audio,opt.effects);
 }
}
Result perform512(double t){
 if(!render.moved||!render.object){
  if(t-animationAt>1.)return stop("left-hand mount not confirmed",t);
  return Result::Wait;
 }
 auto& a=act512;
 if(!a.epoch){a.epoch=t;a.instance=render.object;record("[WFS][MOTION] IDLE accepted cycle=%d duration=%.3f",a.cycle,a.k[6]);}
 double dt=t-a.epoch,u=a.sample(dt);
 if(nativeClip521&&bridge522){
  float w522=Motion512::ease(dt,0,.105);
  if(w522>=1||!pose514.direct520(root,0,w522,"handoff",Pose514::Blend522::Graph))endBridge522();
 }
 if(direct521()){
  if(!pose514.direct520(root,u,1,"tick"))return stop("direct clip bone path lost",t);
  Render511::visible(render.object,true);
  if(!(a.fired&256)){
   a.fired|=256;
   P body520=Render511::find(render.object,4);
   record("[WFS][DIRECT] reveal key=%.2f body=%p hiddenDepth=%d pixels=UNKNOWN",30.*u,(void*)body520,body520?Render511::hidden(body520):-2);
  }
 }
 double boneRC=rc::enabled?now():0.;
 if(a.instance!=render.object||!a.observe(root,render.object,t,dt,u))return stop("terminal lost or replaced",t);
 rc::span("hand_observation",boneRC,now());
 P n=render.object;
 if(!visual519){
 if(pose514.captured&&dt<.15){
  if(!pose514.apply(root,Motion512::ease(dt,0,.15))){
   pose514.release(root);pose514.captured=false;
   record("[WFS][POSE] entry path changed; native blending only");
  }
 }else if(pose514.applied)pose514.release(root);
 if(guard516)pose514.right(root,t,u);
 }
 if(u>=1.8&&u<2.03){pose514.lp=Arm::read(n).p;pose514.ended=true;}
 if(a.started&&!(a.fired&1)){
  P lh=Arm::locate(root,5);
  if(!lh||mem<P>(n,0x28)!=lh)return stop("grip mount lost",t);
  // Restore at observed motion. Neither clipping nor finger calibration can veto playback.
  if(!visual519)mask517.restore();
  if(check519){
   auto live=Arm::read(lh,0x30);
   if(live.ok()){
    const auto &pose=mem<Arm::Native>(lh,0x30);
    for(int k:{1,2,3})if(Pose514::diff(pose,Pose514::poses[k][4])<.28f)grip519=true;
   }
   // Legacy staging only. A missed sample can no longer cancel the sequence.
   if(legacy519&&!grip519&&u<.75)return Result::Wait;
   if(grip519)change518(Gate518::TerminalPoseReady,t);
  }
  change518(Gate518::RevealingTerminal,t);
  record("[WFS][RECOVERY] movement observed grip=%s elapsed=%.3f",check519?(grip519?"matched":"unconfirmed"):"skipped",dt);
  a.fired|=1;Render511::visible(n,true);change518(Gate518::TerminalActive,t);if(!visual519||test519>3)foleyOnce3(0,u);flow.change(Step::Draw,t);
 }
 if(u>1.26&&!a.started)return stop("no left-arm movement",t);
 if(visual519&&test519==3){
  if(dt>=a.k[6])requestReturn(t);
  return Result::Wait;
 }
 if(a.started&&u>=.75&&!(cues3&2))foleyOnce3(1,u);
 if(a.once(2,u,.87))flow.change(Step::Dial,t);
 float angle=.36f*Motion512::ease(u,.88,.97)+.38f*Motion512::ease(u,1.035,1.125);
 if(angle!=a.angle){Motion512::dial(n,angle);a.angle=angle;}
 if(a.started&&a.once(4,u,.97)){foleyOnce3(2,u);foleyOnce3(4,u);}
 if(a.started&&a.once(8,u,1.125))foleyOnce3(3,u);
 if(a.once(16,u,1.16))flow.change(Step::Tap,t);
 int panel=!a.contact?(u<.97?0:1):(t-a.touchedAt<.13?2:u<2.1?3:4);
 if(opt.effects&&a.lcd!=panel){Motion512::screen(n,panel);a.lcd=panel;}
 approve517(t);
 if(a.contact&&panel>=3&&!(cues3&64))foleyOnce3(6,u);
 if(a.support&&a.contact&&a.lifted&&u>=1.94&&!(cues3&128))foleyOnce3(7,u);
 if(u>=2.1&&(!a.contact||!a.lifted)){
  if(a.support&&native524&&nativeClip521){
   // A sparse observation stream can miss the short tap. Never synthesize a tap event.
   if(!lateProof524){
    lateProof524=endProof524(stowed524,a.started,a.dialSeen,u>=2.30&&(pose514.lowReached522(root)||a.withdrawnRC),weaponState524()==0);
    if(!lateProof524){
     if(dt<a.k[6]+1.2)return Result::Wait;
     return stop("no verified native clip endpoint or tap",t);
    }
    record("[WFS][HOLSTER] handoff by motion + dial + endpoint; nearPanel=%d withdrawn=%d tap=%d lift=%d",a.atPanelRC,a.withdrawnRC,a.contact,a.lifted);
   }
  }else if(a.support||!visual519)return stop("tap contact or lift not observed",t);
  if(!a.support&&!(a.fired&1024)){a.fired|=1024;record("[WFS][TAP] unverified; finish local playback without support");}
 }
 if(a.support&&u>=2.1){
  if(!a.started||!a.dialSeen||(!a.contact&&!lateProof524))return stop("motion evidence missing; support blocked",t);
  if(!peakAt){peakAt=t;flow.change(Step::Signal,t);record("[WFS][SIGNAL] motion gate passed; requesting transition");}
  if(flow.signal){
   if(!ui.valid())return stop("signal view unavailable",t); noise(t);
   if(t-peakAt>1.)return stop("signal not painted",t);
   if(ui.peak!=id)return Result::Wait;
  }
  if(u>=2.27){foleyOnce3(9,u);requestReturn(t);return Result::Wait;}
 }
 // Relative joint rotations are invariant under player movement. A lagging native
 // clip may still be touching the screen at the nominal end of the time map.
 if(nativeClip521&&!a.support&&suppress519&&a.started&&u>=2.30&&pose514.captured){
  if(pose514.lowReached522(root)){
   raise522=weapon==3&&pose514.saveExit522(root);
   record("[WFS][JOIN] native low key matched dt=%.3f reverse=%d",dt,raise522);
   requestReturn(t);return Result::Wait;
  }
  if(dt<a.k[6]+1.2)return Result::Wait;
  record("[WFS][JOIN] low key unknown; use measured travel without forced raise");
 }
 if(!a.support&&dt>=a.k[6]){
  if(a.once(128,u,2.399))record("[WFS][MOTION] end cycle=%d elapsed=%.3f left=%d dial=%d tap=%d",a.cycle,dt,a.started,a.dialSeen,a.contact);
  if(pose514.ended){
   float travel514=(Arm::read(n).p-pose514.lp).length();
   if(travel514<5.f&&dt<a.k[6]+.45)return Result::Wait;
   if(travel514<5.f)return stop("lowering not observed",t);
   record("[WFS][DRAW] exit travel=%.2f; restore once",travel514);
  }

  Render511::visible(n,false);requestReturn(t);
 }
 return Result::Wait;
}
