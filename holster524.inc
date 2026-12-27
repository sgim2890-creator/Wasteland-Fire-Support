// Use the existing visual quest only. Replay commands are single-use, not events.
bool native524{},stowed524{},drawPending524{},drawSent524{},lateProof524{};
static bool endProof524(bool nativePath,bool startedClip,bool dial,bool atLastPose,bool stillStowed){
 return nativePath&&startedClip&&dial&&atLastPose&&stillStowed;
}
double stowAt524{},returnAt524{};
int state524=-1;
U weaponState524(){
 U s=(mem<U>(actor,0x134)>>1)&7;
 if(int(s)!=state524){
  state524=int(s);
  record("[WFS][HOLSTER] drawState=%u initial=%u dt=%.3f replay=%.0f",s,weapon,now()-started,link.value(4));
 }
 return s;
}
bool stow524(double t){
 if(stowed524)return true;
 U s=weaponState524();
 if(!stowAt524){
  if(weapon==3&&before.form&&s==3){
   stowAt524=t;link.value(4)=24;
   record("[WFS][HOLSTER] ActionSheath REQUESTED form=%08X instance=%p",before.form,(void*)before.instance);
   return false;
  }
  if(s!=0){problem="native stow: starting state changed";return false;}
 }else{
  if(link.value(4)==-24){problem="ActionSheath rejected";return false;}
  if(s!=0||link.value(4)!=26){
   if(t-stowAt524>6.)problem="ActionSheath timeout: check WFSFree519.pex and draw state";
   return false;
  }
  link.value(4)=0;
 }
 if(stowAt524)rc::span("holster_ack",stowAt524,now());
 stowed524=true;
 record("[WFS][HOLSTER] state=0 %s dt=%.3f pixels=UNKNOWN",stowAt524?"sheathed":"already holstered",t-started);
 return true;
}
void finish524(){
 if(!native524||!stowAt524||drawPending524)return;
 drawPending524=true;returnAt524=now();
 record("[WFS][DRAW] waiting for quest cleanup and released input");
}
void poll524(double t){
 if(!drawPending524)return;
 auto abandon524=[&](const char* why524){
  record("[WFS][DRAW] unverified: %s",why524);
  if(drawSent524&&ready&&actor==player()&&link.valid()&&link.value(4)==25)link.value(4)=0;
  drawPending524=false;
 };
 if(!ready||dead||actor!=player()||!accessible(actor,0xb80)||!link.valid()){
  abandon524("actor or load changed");return;
 }
 if(t-returnAt524>8.){abandon524("restore watchdog");return;}
 if(input.locked||own.cam||own.locked||pending.p||link.value(0)!=0||link.value(1)!=0)return;
 Equipped507 cur;
 if(!cur.read(actor))return;
 if(cur.form!=before.form||cur.instance!=before.instance){abandon524("different equipped instance");return;}
 U s=weaponState524();
 if(s==3){
  if(!stowed524&&link.value(4)==26&&t-returnAt524<.5)return;
  rc::span("draw_restore",returnAt524,t);
  record("[WFS][DRAW] drawn state VERIFIED form=%08X instance=%p rounds=%u/%u requested=%d pixels=UNKNOWN",cur.form,(void*)cur.instance,before.rounds,cur.rounds,drawSent524);
  drawPending524=false;return;
 }
 if(drawSent524&&link.value(4)==-25){abandon524("draw rejected");return;}
 if(s||drawSent524||!foreground()||menuBlocked()||pipMenu())return;
 link.value(4)=25;drawSent524=true;
 record("[WFS][DRAW] DrawWeapon REQUESTED same instance, elapsed=%.3f",t-returnAt524);
}
