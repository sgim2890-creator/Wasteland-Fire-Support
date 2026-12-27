// Samples are UI/game-task observations, never claims of rendered pixels.
void report518(double t,const char* origin,bool scanned){
 if(!trace518||!liveRoot())return;
 ++sample518;
 auto &m=mask517;if(!scanned)m.scan(root,false);
 cacheJoin522();
 Equipped507 cur;bool known=cur.read(actor);
 auto status=[&](int kind){return !(m.found&kind)?"UNKNOWN":(m.visible&kind)?"1":"0";};
 auto vis=[](P n){
  for(int i=0;i<48;++i){
   if(!n)return i?"1":"UNKNOWN";
   if(!Arm::readable.has(n,0x110))break;
   if(ArmMask517::culled(n))return "0";
   n=mem<P>(n,0x28);
  }
  return "UNKNOWN";
 };
 P body=m.terminalRoot?Render511::find(m.terminalRoot,4):0;
 char form519[16]="UNKNOWN";if(known)sprintf_s(form519,"%08X",cur.form);
 record("[WFS][FRAME] FrameID=UNKNOWN sample=%u src=%s dt=%.5f state=%s previous=%s vm=%d flow=%s EquippedWeapon=%s instance=%p TerminalEquipped=%s AnimationRequested=%d accepted=%d AnimationStarted=%s AnimationProgress=UNKNOWN estimatedSeconds=%.4f SkeletonUpdated=UNKNOWN LeftHandVisible=%s RightHandVisible=%s WeaponVisible=%s TerminalVisible=%s ParentNodeVisible=%s HideRequested=%d RestoreRequested=%d PoseReady=%s FallbackReason=%s LastError=%s held=%d reopened=%d pixels=UNKNOWN",
 sample518,origin,t-started,state518(),prev519,link.valid()?int(link.value(1)):vm,stepName(flow.step),form519,(void*)cur.instance,visual519?"SKIPPED":equipped?"1":"0",pose514.played,animRequest,act512.started?"movement":"UNKNOWN",act512.epoch?t-act512.epoch:0.,status(1),status(2),status(4),vis(body),vis(body&&accessible(body,0x30)?mem<P>(body,0x28):0),m.pending,restoring||m.complete,grip519?"1":"UNKNOWN",fallback519,problem?problem:"none",m.used,m.reopened);
}
void transition518(double t,const char* origin){
 if(!active516||!root||!link.valid())return;
 if(sleeves522.pending){
  if(restoring||!bridge522||t-sleeveAt522>=.115)sleeves522.restore();
  else sleeves522.maintain521();
 }
 // Catch graph writes between the timer samples while the quest is dispatching.
 if(native524&&bridge522&&nativeClip521&&!restoring&&!animationAt&&pose514.played&&
    holdRC2(stowed524,link.value(1)==13&&link.value(0)==link.token,t-pose514.issued)&&
    liveRoot()&&!strcmp(origin,"F4SE")){
  if(!pose514.direct520(root,0,1,"stow-task"))endBridge522();
 }
 bool scanned=false;
 if(!restoring&&hide519&&!mask517.complete){
  const int code519=int(link.value(1));
  bool legacyStage=link.sent&&link.value(0)==link.token&&code519>=10&&code519<=13;
  bool beginMask=visual519?maskAt519!=0:(legacyStage&&suppress519);
  if(beginMask||mask517.pending){
   if(!maskAt519)maskAt519=t;
   if(t-maskAt519>(visual519?5.:1.55)||(!visual519&&code519==1)){
    fallback519=code519==1&&!visual519?"idle-accepted":"safety-cap";
    mask517.restore();
   }else if(visual519&&mask517.pending){
    if(override519)mask517.maintain521();
   }else if(!mask517.pending||override519){
    scanned=true;
    if(!mask517.scan(root,true)){
     fallback519="partial-scan";mask517.restore();
    }
   }
  }
 }
 if(direct521()&&!restoring&&act512.epoch&&held519&&test519>=3&&t>=act512.epoch&&
    t-act512.epoch<act512.k[6]&&link.sent&&link.value(0)==link.token&&
    link.value(1)==13&&strcmp(origin,"timer")&&liveRoot()&&mem<P>(held519,0x28)==render.hand){
  if(pose514.direct520(root,act512.sample(t-act512.epoch),1,origin))
   Render511::visible(held519,true);
 }
 if(trace518&&scanned){
  report521=t+.10;report518(t,origin,scanned);
 }
}
