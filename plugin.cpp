#include "interface.h"
#include <mutex>
#include <atomic>
#include "camera_update.h"
#include <optional>
#include "camera_log.h"
struct API{U se,runtime,editorVersion,editor;void*(*query)(U);U(*handle)();};
struct Message{const char* sender;U type,len;void* data;};
struct Messages{U version;bool(*listen)(U,const char*,void(*)(Message*));};
struct Serial{
 using Callback=void(*)(const Serial*);
 U version;void(*id)(U,U);void(*revert)(U,Callback);void(*save)(U,Callback);void(*load)(U,Callback);
 P deleted;bool(*write)(U,U,const void*,U);P open,append;bool(*next)(U*,U*,U*);U(*read)(void*,U);
};
constexpr U runtime=0x010b0f00,uid=0x31534657;
struct Metadata{U data,plugin;char name[256],author[256];U address=4,layout=0,versions[16]{runtime},minimum=0,reserved[130]{};};
static_assert(sizeof(Metadata)==1116);
atomic_bool ready{},dead{};
atomic<double> excludedUntil{};
mutex eventLock;
vector<U> deaths;
atomic_bool killsPending{};
struct Death{P victim,killer;bool final;};
struct Listener{
 virtual ~Listener()=default;
 virtual U process(const Death& e,P){
  try{
   if(!ready||!e.victim)return 0;
   P p=player();if(!p)return 0;
   if(e.victim==p){dead=true;return 0;}
   if(e.killer==p&&now()>=excludedUntil&&mem<BYTE>(e.victim,0x1a)==0x41&&hostile(e.victim,p)){
    lock_guard guard(eventLock);
    if(deaths.size()<512){deaths.push_back(mem<U>(e.victim,0x14));killsPending=true;}
   }
  }catch(...){record("death event error");}
  return 0;
 }
} listener;
bool subscribe(){
 P s=call<P>(0x531490);if(!accessible(s,0x58,true)){record("03 death source inaccessible %p",(void*)s);return false;}
 auto& count=mem<LONG>(s,4);
 if(InterlockedCompareExchange(&count,1,0)){record("03 death source busy count=%ld",count);return false;}
 mem<U>(s)=GetCurrentThreadId();
 bool ok=false;
 try{
  auto& a=mem<Array>(s,8);
  if(!mem<BYTE>(s,0x50)&&a.sane()){
   for(U i=0;i<a.size;i++)if(a.data[i]==P(&listener))ok=true;
   if(!ok&&a.size==a.cap){
    U capacity=a.size+8;
    P heap=call<P>(0x1e02a0);
    P* data=call<P*>(0x1657de0,heap,size_t(capacity*8),0u,false);
    if(data){
     if(a.size)memcpy(data,a.data,a.size*8);
     auto old=a.data;a.data=data;a.cap=capacity;
     if(old)call<void>(0x1658240,heap,old,false);
    }
   }
   if(!ok&&a.size<a.cap){a.data[a.size++]=P(&listener);ok=true;}
  }
 }catch(...){record("sink registration error");}
 if(!ok)record("03 death registration rejected notifying=%u size=%u cap=%u",mem<BYTE>(s,0x50),mem<Array>(s,8).size,mem<Array>(s,8).cap);
 mem<U>(s)=0;InterlockedExchange(&count,0);
 return ok;
}
enum class Phase{Idle,Requesting,Ascending,Targeting,TargetConfirmed,Spectating,Returning,Cleanup};
Phase phase=Phase::Idle;
struct Trigger{
 bool down{},armed{},blocked{};
 double releaseSince=-1,lastEdge=-10,lastReport=-10,lastFailure=-10;
 U edges{},requests{},accepted{},ignored{};
 void report(const char* reason,double t,bool force=false){
  if(!force&&t-lastReport<1)return;
  lastReport=t;
  record("04 reason=%s HdownEdges=%u requests=%u accepted=%u ignored=%u sessions=%u phase=%d pendingTask=%d blocked=%d",
   reason,edges,requests,accepted,ignored,sessionId.load(),int(phase),int(phase==Phase::Requesting),blocked);
 }
 bool sample(double t,bool pressed,bool allowed){
  if(!pressed){
   if(down||releaseSince<0)releaseSince=t;
   down=false;
   if(t-releaseSince>=.08)armed=true;
   return false;
  }
  if(down)return false;
  down=true;++edges;
  bool released=armed;armed=false;
  bool debounce=t-lastEdge<.5;lastEdge=t;
  if(!released||debounce||!allowed||blocked){
   ++ignored;report(!released?"release-required":debounce?"debounce":blocked?"interlock":"busy/inactive",t);
   return false;
  }
  ++requests;report("down",t,true);return true;
 }
 void fault(double t,const char* why,bool severe=false){
  if(severe||t-lastFailure<3)blocked=true;
  lastFailure=t;report(why,t,true);
 }
} trigger;
void transition(Phase next,const char* why="normal"){
 static const char* phaseNames[]={"Idle","Requesting","Ascending","Targeting","TargetConfirmed","Spectating","Returning","Cleanup"};
 if(next!=phase)record("phase %s -> %s reason=%s strike=%d view=%d returning=%d",phaseNames[int(phase)],phaseNames[int(next)],why,strike.active,view.active,view.returning);
 phase=next;
}
bool testMode=true,arrived=false,valid=false,registered=false,charged=false;
double priorCooldown{},lastLog{},subscribeAt{};
V mark{},lastOrigin{},lastDirection{};
double nextPick{};
void releaseSessionData(){
 if(own.active||strike.active||own.cam||own.locked||own.slow)return;
 own.cell=own.world=own.original=own.freeState=own.forceManager=0;
 obs={};view={};mark=markerPos=lastOrigin=lastDirection={};nextPick=0;
 strike.center={};strike.next=0;strike.warned=false;
}
enum class Mode{full,cameraOnly,targetOnly};
Mode mode=Mode::full;
struct Request{P p{},c{},state{},cell{};Mode mode{};U id{};} pending;
bool announced{},acquired{};
double statusAt{};
void notify(const char* text){
 record("notice %s",text);
 if(!cfg.Enabled||!cfg.ShowNotifications||GetCurrentThreadId()!=gameThread||!ready)return;
 P u=ptr(0x30e8930);
 if(!accessible(u,0x1f8)||mem<U>(u,0x1e0)||mem<U>(u,0x1e4)||mem<U>(u,0x1f0))return;
 char line[256];sprintf_s(line,"[WFS] %s",text);
 call<void>(0xa37270,static_cast<const char*>(line),static_cast<const char*>(nullptr),false,false);
}
bool firstRay{},firstUpdate{},firstHud{},noticeQueued{};
void showBalance(double t){
 if(!cfg.HUD||!cfg.Overlay){step("balance HUD disabled");return;}
 char msg[180]{};
 sprintf_s(msg,"WFS  %d/%d  |  %d/%d  |  %.0fs  -  %s",progress.count,cfg.Kills,
   progress.charges,cfg.MaxCharges,max(0.,progress.until-t),
   !progress.charges?"지원 횟수 부족":t<progress.until?"재사용 대기 중":"화력 지원 가능");
 step("BEFORE native HUD +A37270");
 call<void>(0xa37270,static_cast<const char*>(msg),static_cast<const char*>(nullptr),false,false);
 step("AFTER native HUD +A37270");
}
bool balanceOnly(bool request,bool preview,double t){
 if(!request||preview||own.active||strike.active||pending.p||progress.available(t))return false;
 record("05 H denied charges=%d cooldown=%.2f no camera/input/time/audio/window",progress.charges,max(0.,progress.until-t));
 noticeQueued=cfg.HUD&&cfg.Overlay;
 return true;
}
bool snapshotOK(P p,P c,P u){
 if(!accessible(p,0x140)||!accessible(c,0x1b0)||!accessible(u,0x1f8)||
    mem<U>(p,0x14)!=0x14||mem<BYTE>(p,0x1a)!=0x41||!accessible(mem<P>(p,0xf0),8)||
    !accessible(mem<P>(p,0xb8),0xd8)||!cameraOK(c))return false;
 V a=mem<V>(p,0xd0);
 return isfinite(a.x)&&isfinite(a.y)&&isfinite(a.z)&&p==player()&&c==camera();
}
void restore(const char* why){
 pending={};noticeQueued=false;
 if((phase==Phase::Idle||phase==Phase::Cleanup)&&!own.active&&!audit.live&&!view.active)return;
 record("14 exit request=%s phase=%d pendingTask=0",why,int(phase));
 traceCalls=cfg.Diagnostics;
 transition(Phase::Returning,why);
 if(audit.live)audit.log("TACTICAL_VIEW_EXIT");
 view.active=view.returning=false;freeUpdate::end();keys.end();own.restore();traceCalls=false;
 transition(Phase::Cleanup,why);
 valid=arrived=fixedMarker=acquired=false;hud.hide();audit.exit();
 if(own.timeFault&&!trigger.blocked)trigger.fault(now(),"timer fault at cleanup",true);
 if(!own.slow&&!own.locked&&!own.cam&&!keys.mouse)transition(Phase::Idle,why);
 record("14 restore %s timerPending=%d inputPending=%d cameraPending=%d",why,own.slow,own.locked,own.cam!=0);
}
void abortMission(const char* why,bool announce=false){
 restore(why);
 if(strike.active&&charged&&!strike.hits){
  progress.charges=min(cfg.MaxCharges,progress.charges+1);progress.until=priorCooldown;record("refunded");
 }
 strike.active=charged=false;releaseSessionData();radio.clear();hud.until=0;
 if(announce){radio.add(Cancel);radio.add(RadioEnd);hud.say(L"지원 요청 취소");}
}
struct Save{int charges;float cooldown;};
static_assert(sizeof(Save)==8);
atomic<Save> saveSnapshot{};
struct Lifecycle{
 mutex lock;
 bool reset{},resume{},cancel{};
 Save incoming{};
} lifecycle;
void publishSave(){
 Save data{progress.charges,float(max(0.,progress.until-now()))};
 if(strike.active&&charged&&!strike.hits){data.charges=min(cfg.MaxCharges,data.charges+1);data.cooldown=0;}
 saveSnapshot.store(data);
}
void save(const Serial* s){
 auto data=saveSnapshot.load();
 if(!s->write(uid,1,&data,sizeof data))record("save write rejected uid=%08X bytes=%zu",uid,sizeof data);
}
void clearSession(){
 lock_guard guard(lifecycle.lock);ready=false;lifecycle.reset=true;lifecycle.resume=false;lifecycle.incoming={};
}
void applyLifecycle(){
 bool reset,resume,cancel;Save data;
 {
  lock_guard guard(lifecycle.lock);
  reset=lifecycle.reset;resume=lifecycle.resume;cancel=lifecycle.cancel;data=lifecycle.incoming;
  lifecycle.reset=lifecycle.resume=lifecycle.cancel=false;
 }
 if(reset){
  abortMission("session");progress={};dead=false;excludedUntil=0;announced=false;statusAt=0;
  progress.charges=clamp(data.charges,0,cfg.MaxCharges);
  if(isfinite(data.cooldown))progress.until=now()+clamp(data.cooldown,0.f,cfg.Cooldown);
  lock_guard g(eventLock);deaths.clear();killsPending=false;
 }
 if(cancel&&(own.active||pending.p))abortMission("save transition");
 if(resume){
  lock_guard guard(lifecycle.lock);
  if(!lifecycle.reset){ready=true;registered=false;subscribeAt=0;announced=false;}
 }
}
void revert(const Serial*){clearSession();}
void load(const Serial* s){
 clearSession();U id,v,n;Save data{};
 while(s->next(&id,&v,&n)){
  if(id==uid&&v==1&&n==sizeof data&&s->read(&data,n)==n){
   lock_guard guard(lifecycle.lock);lifecycle.incoming=data;
  }
 }
 record("cosave charges=%d cooldown=%f",data.charges,data.cooldown);
}
void message(Message* m){
 if(!m)return;
 if(m->type==2||m->type==8||(m->type==10&&!m->data))clearSession();
 lock_guard guard(lifecycle.lock);
 if(m->type==3||m->type==8||(m->type==10&&m->data)){
  lifecycle.resume=true;record("02 resume queued message=%u",m->type);
 }
 if(m->type==4)lifecycle.cancel=true;
}
bool blocked(P p,P c,P u){
 return !p||!c||!u||!mem<P>(p,0xf0)||!mem<P>(c,0x20)||!exterior(mem<P>(p,0xb8))||
  mem<U>(u,0x1e0)||mem<U>(u,0x1e4)||mem<U>(u,0x1f0)||mem<BYTE>(c,0x1aa)||mem<BYTE>(c,0x1ab)||
  ((mem<U>(p,0x130)>>17)&15)!=0;
}
void beginObservation(P p,P c,Mode requested,double t){
 mode=requested;acquired=false;fixedMarker=false;
 bool preview=mode!=Mode::full;
 testMode=preview||cfg.DryRun||cfg.Diagnostics;
 record("05 mode=%d charges=%d cooldown=%.2f debug=%d bypass=%d/%d unlimited=%d live=%d",
  int(mode),progress.charges,max(0.,progress.until-t),cfg.Enabled,cfg.BypassKillRequirement,cfg.BypassCooldown,cfg.UnlimitedSupport,!testMode);
 firstRay=firstUpdate=firstHud=true;
 step("BEFORE request eligibility");
 if(!preview&&!progress.available(t)){restore("eligibility changed");step("AFTER eligibility: no charge or cooldown, HUD only");noticeQueued=cfg.HUD&&cfg.Overlay;return;}
 notify(preview?"Test mode available":"Support available");
 if(!testMode&&!explosion())record("05 EXPL 000AE812 unavailable; allow observation, check again at confirmation");
 step("AFTER request eligibility / BEFORE take");traceCalls=cfg.Diagnostics;
 transition(Phase::Ascending,"validated request");
 audit.begin();
 if(!own.take(c,mem<P>(p,0xb8),mode==Mode::cameraOnly)){
  trigger.fault(now(),own.failure,own.timeFault);abortMission(own.failure);notify(own.failure);return;
 }
 record("07 tactical active cell=%p camera=%p input=%d",(void*)own.cell,(void*)own.cam,own.locked);
 step("AFTER take / BEFORE mouse");traceCalls=false;
 keys.begin();step("AFTER mouse");
 if(!snapshotOK(p,c,ptr(0x30e8930))||own.cell!=mem<P>(p,0xb8)||
    (own.cam&&mem<P>(c,0x28)!=own.freeState)){abortMission("invalid post-transition");notify("Camera or cell changed during activation");return;}
 V anchor=mem<V>(p,0xd0);
 obs.init(anchor,own.cam?mem<V>(own.freeState,0x28):anchor,now());
 if(!finiteVec(obs.start)||!finiteVec(anchor)){abortMission("nonfinite origin");return;}
 if(own.cam){step("BEFORE pose calibration");own.calibrate();freeUpdate::begin();step("AFTER pose calibration");}
 audit.log("CAMERA_ASCENT_START");
 notify(own.cam?"Tactical mode activated - camera initialized":"Isolation test: no camera");
 radio.clear();if(mode==Mode::full){radio.add(RadioStart);radio.add(Request);}
 record("enter preview=%d xyz=%.2f %.2f %.2f",testMode,obs.anchor.x,obs.anchor.y,obs.anchor.z);
}
void targetFailure(const char* reason,int shell=0){
 char text[180];
 if(shell)sprintf_s(text,"Shell %d: %s (layer %d)",shell,reason,lastLayer);
 else sprintf_s(text,"Target: %s (layer %d)",reason,lastLayer);
 record("reject %s firstLayer=%d fraction=%g",text,firstLayer,lastFraction);
 if(cfg.Enabled&&cfg.ShowNotifications)notify(text);
}
void observe(P p,P c,double t){
 bool click=keys.press(1);
 bool cancel=keys.press(2),esc=keys.press(27);
 if(view.active){
  if(((cancel||esc)&&cfg.AllowEarlyExit)||t-view.start>=cfg.MaximumSpectatorTime){
   restore("spectator early exit or maximum");return;
  }
  if(view.returnAt&&cfg.AutoReturn&&t>=view.returnAt){
   if(!view.returning){transition(Phase::Returning,"impact delay");view.returning=true;view.returnFrom=obs.eye;}
   if(t-view.returnAt>=.4){restore("last impact delay elapsed");releaseSessionData();return;}
  }
 }else if(cancel||esc||t-obs.begin>=cfg.Timeout){
  record("14 cancel right=%d esc=%d elapsed=%.2f timeout=%.2f",cancel,esc,t-obs.begin,cfg.Timeout);
  abortMission("cancel/timeout",mode==Mode::full);notify("Observation ended");return;
 }
 own.syncSpeed();
 if(own.timeFault){
  trigger.fault(t,"timer contention",true);
  if(view.active)restore("timer contention");else abortMission("timer contention");
  return;
 }
 if((own.cam&&(c!=own.cam||mem<P>(c,0x28)!=own.freeState))||mem<P>(p,0xb8)!=own.cell||
   dist(mem<V>(p,0xd0),obs.anchor)>100||(own.slow&&!Ownership::matches(mem<float>(base+0x2f4ba3c),own.owned))||(own.locked&&!own.ownsInput())){
  record("10 changed c=%p current=%p expected=%p cell=%p expected=%p drift=%.1f speed=%g layer=%d",
   (void*)c,(void*)mem<P>(c,0x28),(void*)own.freeState,(void*)mem<P>(p,0xb8),(void*)own.cell,
   dist(mem<V>(p,0xd0),obs.anchor),mem<float>(base+0x2f4ba3c),own.ownsInput());
  trigger.fault(t,"state changed");
  if(view.active)restore("view state changed");else abortMission("state changed");notify("Observation stopped: camera, player, input or time changed");return;
 }
 if(cfg.Diagnostics&&(!own.cam||!own.locked||!cfg.Raycast)&&t-obs.begin>=3){
  abortMission("isolation complete");return;
 }
 if(firstUpdate)step("BEFORE first mouse poll");
 auto m=keys.poll();
 if(firstUpdate)step("AFTER first mouse poll");
 if(!own.cam){if(click)targetFailure("A07 camera disabled");firstUpdate=false;return;}
 bool move=!view.active||cfg.AllowCameraMovement,zoom=!view.active||cfg.AllowCameraZoom;
 bool up=obs.move(t,move*(held('D')-held('A')),move*(held('W')-held('S')),held(VK_SHIFT),move*float(m.lX),move*float(m.lY),
    zoom*(m.lZ/120.f+float(held(VK_NEXT)-held(VK_PRIOR))*.05f));
 if(view.active&&view.returning){
  float f=clamp(float((t-view.returnAt)/.4),0.f,1.f);f=f*f*(3-2*f);
  V a=view.returnFrom,b=obs.start;
  obs.eye={lerp(a.x,b.x,f),lerp(a.y,b.y,f),lerp(a.z,b.z,f)};
 }
 own.guardFreeInput();
 if(!finiteVec(obs.eye)||!isfinite(own.pitch)){abortMission("nonfinite camera command");return;}
 P root=mem<P>(c,0x20);
 Lens lens(root);
 // Do not infer the sign from a quaternion converted using a different matrix convention.
 if(lens.ok&&!own.flipped&&t-obs.begin>.12&&lens.forward.z>.8f*sinf(cfg.angle*rad)){
  if(++audit.wrongSign>=3){
   own.pitch=-own.pitch;own.flipped=true;
   record("pitch correction measuredZ=%.4f corrected=%.5f child=%p",lens.forward.z,own.pitch,(void*)lens.child);
  }
 }else audit.wrongSign=0;
 if(firstUpdate)step("BEFORE first pose");
 freeUpdate::publish();
 if(firstUpdate)record("10 ascent %.2fs startZ=%.2f desiredZ=%.2f",cfg.Ascent,obs.start.z,obs.anchor.z+obs.height*cfg.UnitsPerMeter);
 if(firstUpdate)step("AFTER first pose");
 firstUpdate=false;
 audit.sample(t);
 if(view.active||cfg.hold95||cfg.holdTop){
  if(click)targetFailure(view.active?"A08 already confirmed":cfg.hold95?"A09 HoldAt95Percent":"A10 SkipTacticalViewEnter");
  return;
 }
 if(mode==Mode::cameraOnly||!cfg.Raycast){
  if(click)targetFailure(!cfg.Raycast?"A11 raycast disabled":"A12 camera test only");
  if(cfg.VerboseLogging&&t-lastLog>.5){
   lastLog=t;
   record("10 test z=%.1f nodeZ=%.1f pitch=%.4f error=%.1f updates=%u changed=%u",
    obs.eye.z,lens.origin.z,lens.forward.z,dist(lens.origin,obs.eye),
    freeUpdate::calls.load(),freeUpdate::overwrites.load());
  }
  return;
 }
 if(!up){if(click)targetFailure("A01 ascending");obs.good=t;return;}
 if(!arrived){transition(Phase::Targeting,"ascent complete");if(mode==Mode::full)radio.add(CoordinateRequest);arrived=true;obs.good=t;if(!click)return;}
 V origin=lens.origin,direction=lens.forward;
 bool aligned=lens.ok&&finiteVec(origin)&&unit(direction)&&direction.z<-.04f;
 // Reuse only stationary results briefly. Confirmation always checks live collision.
 if(aligned&&!click&&t<nextPick&&dist(lastOrigin,origin)<.1f&&dist(lastDirection,direction)<.00001f)return;
 lastOrigin=origin;lastDirection=direction;nextPick=aligned?t+.066:0;
 if(!aligned){firstLayer=lastLayer=-1;lastFraction=0;rayReason=lens.ok?"A02 invalid camera vector":"A03 invalid render lens";}
 traceCalls=(cfg.Diagnostics||(cfg.Enabled&&cfg.VerboseLogging))&&firstRay&&aligned;
 if(traceCalls)step("BEFORE first raycast");
 bool wasValid=valid;
 valid=aligned&&trace(origin,own.world,mark,direction);
 if(!valid&&(wasValid||firstRay)&&t-lastLog>.5){
  record("11 unavailable reason=%s initialLayer=%d finalLayer=%d fraction=%g origin=%.1f,%.1f,%.1f",rayReason,firstLayer,lastLayer,lastFraction,origin.x,origin.y,origin.z);
  lastLog=t;
 }
 if(traceCalls)step("AFTER first raycast");
 if(aligned)firstRay=false;
 traceCalls=false;
 if(valid&&!acquired){acquired=true;notify("Target acquired");}
 if((cfg.VerboseLogging&&t-lastLog>.5)||click||(!valid&&t-obs.good>cfg.NoHitTimeout)){
  record("10/11 updates=%u changed=%u updateTid=%u reason=%s initialLayer=%d layer=%d fraction=%.4f range=%.1f xyz=%.1f %.1f %.1f",
   freeUpdate::calls.load(),freeUpdate::overwrites.load(),freeUpdate::threadId.load(),
   rayReason,firstLayer,lastLayer,lastFraction,
   hypot(mark.x-obs.anchor.x,mark.y-obs.anchor.y)/cfg.UnitsPerMeter,origin.x,origin.y,origin.z);
  lastLog=t;record("dirZ=%.4f cameraError=%.2f layer=%d valid=%d mark=%.1f %.1f %.1f",direction.z,
    dist(origin,obs.eye),lastLayer,valid,mark.x,mark.y,mark.z);
 }
 if(valid)obs.good=t;
 if(!valid&&click)targetFailure(rayReason);
 if(t-obs.good>cfg.NoHitTimeout){abortMission("no target or camera alignment",mode==Mode::full);if(!click)targetFailure(rayReason);return;}
 if(!click||!valid)return;
 if(!own.locked){targetFailure("A04 input layer unavailable");return;}
 if(mode==Mode::targetOnly){
  markerPos=mark;fixedMarker=true;
  record("12 marker only xyz=%.1f %.1f %.1f",mark.x,mark.y,mark.z);notify("Target marked - no fire");return;
 }
 P form=testMode?0:explosion();
 if(!testMode){
  if(!progress.available(t)){
   targetFailure(!progress.charges&&!(cfg.Enabled&&cfg.BypassKillRequirement)?"A05 no charge":"A06 cooldown");return;
  }
  if(!safe(mark,form,true)){targetFailure(rejection);return;}
 }
 transition(Phase::TargetConfirmed,"valid click");
 view.begin(t);
 if(cfg.spectate){
  if(cfg.RestoreTimeScaleOnConfirm)own.restoreSpeed();
  if(own.timeFault){trigger.fault(t,"timer restore failed",true);abortMission("timer restore failed");targetFailure("A13 timer restore failed");return;}
  if(cfg.RestoreTimeScaleOnConfirm&&own.slow){abortMission("speed restore pending");targetFailure("A14 speed restore pending");return;}
  transition(Phase::Spectating,"approved");
  fixedMarker=cfg.ShowTargetMarker;markerPos=mark;
  record("spectator enter speed=%g max=%.2f",mem<float>(base+0x2f4ba38),cfg.MaximumSpectatorTime);
 }else restore("confirmed");
 if(!view.active&&(own.cam||own.locked||own.slow)){abortMission("restore incomplete");targetFailure("A15 restore incomplete");return;}
 charged=!testMode&&!(cfg.Enabled&&cfg.UnlimitedSupport)&&progress.charges>0;
 if(!testMode){
  priorCooldown=progress.until;
  if(charged)--progress.charges;
  if(!(cfg.Enabled&&cfg.BypassCooldown))progress.until=t+cfg.Cooldown;
 }
 strike.arm(mark,t,testMode);
 if(!testMode&&nearbyFriendly&&cfg.WarnFriendlyNearby){
  notify("Friendly nearby - mission approved");hud.say(L"아군 근접 · 포격 승인");
 }
 if(cfg.Voice&&cfg.Volume)MessageBeep(MB_OK);
 radio.confirm(t);radio.add(RadioEnd);
 notify(testMode?"Simulation confirmed":"Fire mission confirmed");
 record("12 confirmed %.2f %.2f %.2f remaining=%d",mark.x,mark.y,mark.z,progress.charges);
}
void barrage(P p,double t){
 P state=mem<P>(camera(),0x28);
 if(!state||mem<U>(state,0x20)==2||mem<P>(p,0xb8)!=own.cell||mem<P>(own.cell,0xc8)!=own.world){
  record("13 abort state=%p id=%u currentCell=%p expectedCell=%p",(void*)state,state?mem<U>(state,0x20):999,(void*)mem<P>(p,0xb8),(void*)own.cell);
  const char* failure=!state?"F03 missing camera state":mem<U>(state,0x20)==2?"F04 special camera":
   mem<P>(p,0xb8)!=own.cell?"F05 player cell changed":"F06 world changed";
  abortMission(failure);targetFailure(failure);return;
 }
 if(!strike.index&&radio.waitApproval(t)){
  strike.next=max(strike.next,t+cfg.voiceGap);return;
 }
 if(t<strike.next){
  if(t>=strike.next-.32&&!strike.warned){strike.warned=true;radio.add(Incoming);}
  return;
 }
 V v=strike.target(),ground{};v.z=view.rayZ;
 bool hit=trace(v,own.world,ground);
 if(!strike.index&&(!hit||dist(ground,strike.center)>40)){
  // A roof above an angled aim point can hide the selected surface from vertical LOS.
  V local=strike.center;local.z+=32;
  V nearHit{};
  if(trace(local,own.world,nearHit)&&(!hit||abs(nearHit.z-strike.center.z)<abs(ground.z-strike.center.z))){
   ground=nearHit;hit=true;
  }
 }
 rejection="";
 if(hit&&!strike.preview){
  excludedUntil=t+2;
  hit=fire(ground,own.world,explosion());
 }
 strike.warned=false;
 if(!hit)targetFailure(*rejection?rejection:rayReason,strike.index+1);
 if(!hit)record("13 rejected layer=%d ray=%s fraction=%.3f requested=%.1f,%.1f,%.1f",lastLayer,rayReason,lastFraction,v.x,v.y,v.z);
 record("13 shell %d test=%d accepted=%d xyz=%.2f %.2f %.2f",strike.index+1,strike.preview,hit,ground.x,ground.y,ground.z);
 if(hit)view.lastImpact=now();
 strike.advance(t,hit);
 if(!strike.active){
  if(!strike.hits){strike.active=true;abortMission("all blocked",true);notify("F07 no shells accepted");return;}
  view.returnAt=view.lastImpact+cfg.ReturnDelayAfterLastImpact;
  record("13 end accepted=%d lastPlacement=%.3f returnAt=%.3f watching=%d",strike.hits,view.lastImpact,view.returnAt,view.active);
  notify(testMode?"Simulation completed":"Support completed");charged=false;radio.add(MissionComplete);radio.add(RadioEnd);hud.say(L"임무 종료");
 }
}
const char* contextError(P p,P c,P u){
 if(!accessible(p,0x140))return "Player unavailable";
 if(!accessible(c,0x1b0))return "Camera unavailable";
 if(!accessible(u,0x1f8))return "UI unavailable";
 if(!snapshotOK(p,c,u)){
  P state=mem<P>(c,0x28);
  record("05 id=%08X type=%02X loaded=%p cell=%p root=%p state=%p id=%u parent=%p free=%p",
   mem<U>(p,0x14),mem<BYTE>(p,0x1a),(void*)mem<P>(p,0xf0),(void*)mem<P>(p,0xb8),
   (void*)mem<P>(c,0x20),(void*)state,accessible(state,0x28)?mem<U>(state,0x20):999,
   accessible(state,0x28)?(void*)mem<P>(state,0x18):nullptr,(void*)mem<P>(c,0xf8));
  return "Player or camera state not ready";
 }
 P cell=mem<P>(p,0xb8);
 if(blocked(p,c,u)){
  record("05 cell=%p flags=%02X state=%u loaded=%p world=%p menus=%u/%u/%u trailer=%d pip=%d life=%u",
   (void*)cell,mem<BYTE>(cell,0x40),mem<BYTE>(cell,0x44),(void*)mem<P>(cell,0xd0),(void*)mem<P>(cell,0xc8),
   mem<U>(u,0x1e0),mem<U>(u,0x1e4),mem<U>(u,0x1f0),mem<BYTE>(c,0x1aa),mem<BYTE>(c,0x1ab),(mem<U>(p,0x130)>>17)&15);
  if(!exterior(cell))return "Attached outdoor cell required";
  if((mem<U>(p,0x130)>>17)&15)return "Player life state blocked";
  return "Menu or special camera active";
 }
 return nullptr;
}
void tick(){
 double t=now();own.verifyReturn();audit.check(t);
 bool idle=phase==Phase::Idle&&!own.active&&!strike.active&&!pending.p&&!own.cam&&!own.slow&&!own.locked;
 bool pressedH=held(cfg.RequestKey);
 bool request=trigger.sample(t,pressedH,idle&&ready&&(!pressedH||foreground()));
 bool cameraPhase=phase==Phase::Ascending||phase==Phase::Targeting||phase==Phase::Spectating||phase==Phase::Returning;
 if(cameraPhase!=own.active||phase==Phase::TargetConfirmed||
    view.active!=(phase==Phase::Spectating||phase==Phase::Returning)||
    (pending.p&&(phase!=Phase::Requesting||pending.id!=sessionId.load()))||
    (phase==Phase::Requesting&&!pending.p)||(own.active&&(phase==Phase::Idle||phase==Phase::Cleanup))){
  trigger.fault(t,"inconsistent session",true);abortMission("inconsistent session");return;
 }
 if(keys.monitorUntil&&ready&&t<keys.monitorUntil){
  P controls=ptr(0x31f0b80);
  if(accessible(controls,0x54)&&(mem<float>(controls,0x4c)||mem<float>(controls,0x50)))++keys.lookSamples;
 }
 if(keys.monitorUntil&&t>=keys.monitorUntil&&ready){
  ControlSample sample;
  record("post5s nonzeroLookSamples=%u look=%.4f/%.4f angles=%.4f/%.4f enabled=%08X",keys.lookSamples,sample.lookX,sample.lookY,sample.angles.x,sample.angles.z,sample.enabled);
 }
 keys.check(t);
 if(keys.press(cfg.RecoveryKey)&&foreground()){
  trigger.blocked=false;trigger.lastFailure=-10;trigger.armed=false;trigger.releaseSince=t;
  record("04 recovery vk=%d",cfg.RecoveryKey);abortMission("emergency");notify("Emergency restore requested");return;
 }
 if(!own.active&&(own.slow||own.cam||own.locked||keys.mouse)){
  static double retryAt{};
  if(t<retryAt)return;
  retryAt=t+.25;if(keys.mouse)keys.detach();
  own.restore();
  if(!own.slow&&!own.locked&&!own.cam&&!keys.mouse)transition(Phase::Idle,"cleanup retry complete");
  if(t-lastLog>1){lastLog=t;record("14 restore retry timer=%d input=%d camera=%p",own.slow,own.locked,(void*)own.cam);}
  return;
 }
 if(!ready){
  if(cfg.Enabled&&keys.press(cfg.PingKey)&&foreground())record("04 ping blocked ready=0; waiting for game load");
  return;
 }
 if(!registered&&t>=subscribeAt){
  registered=subscribe();subscribeAt=t+2;record("03 death sink=%d nextRetry=%.2f",registered,subscribeAt);
 }
 if(dead.exchange(false)){
  abortMission("death");if(cfg.ResetOnDeath)progress={};
  lock_guard g(eventLock);deaths.clear();killsPending=false;return;
 }
 if(progress.count)progress.expire(t);
 if(killsPending.load()){
  lock_guard g(eventLock);
  for(auto id:deaths)if(progress.kill(id,t)){
   noticeQueued=cfg.HUD&&cfg.Overlay;record("kill %08X streak=%d charges=%d",id,progress.count,progress.charges);
  }
  deaths.clear();killsPending=false;
 }

 bool ping=cfg.Enabled&&keys.press(cfg.PingKey),add=cfg.Enabled&&keys.press(cfg.ChargeKey);
 bool cameraTest=cfg.Enabled&&keys.press(cfg.PreviewKey),targetTest=cfg.Enabled&&keys.press(cfg.TargetKey);
 if(!idle||trigger.blocked)cameraTest=targetTest=false;
 bool pressed=request||ping||add||cameraTest||targetTest;
 bool busy=own.active||strike.active;
 if(pressed)record("04 detected H=%d ping=%d camera=%d target=%d add=%d busy=%d charges=%d",request,ping,cameraTest,targetTest,add,busy,progress.charges);
 if(!pressed&&!busy&&!pending.p&&!noticeQueued&&radio.queue.empty()&&!radio.wave&&radio.caption.empty()&&t>hud.until&&
    (announced||t<statusAt)){if(hud.buffer)hud.hide();return;}
 if(!foreground()){
  if(pressed||busy||pending.p)record("05 focus lost hwnd=%p",(void*)GetForegroundWindow());
  if(busy||pending.p||radio.wave||!radio.queue.empty()||!radio.caption.empty())abortMission("focus lost");
  hud.hide();return;
 }
 P p=player(),c=camera(),u=ptr(0x30e8930);
 if(!announced&&t>=statusAt){
  statusAt=t+1;
  if(accessible(p,0x100)&&mem<P>(p,0xf0)&&accessible(u,0x1f8)&&!mem<U>(u,0x1e0)&&!mem<U>(u,0x1e4)&&!mem<U>(u,0x1f0)){
   announced=true;notify("Plugin initialized - WFS 0.1.11");
  }
 }
 if(ping)notify("Hotkey detected");
 if(add){progress.charges=min(progress.charges+1,cfg.MaxCharges);noticeQueued=true;record("04 debug charges=%d",progress.charges);}
 if(noticeQueued){
  noticeQueued=false;
  if(accessible(u,0x1f8)&&!mem<U>(u,0x1e0)&&!mem<U>(u,0x1e4)&&!mem<U>(u,0x1f0))showBalance(t);
 }
 bool preview=cameraTest||targetTest;
 if(balanceOnly(request,preview,t))return;
 if(!busy&&!pending.p&&!request&&!preview&&radio.queue.empty()&&!radio.wave&&radio.caption.empty()&&t>hud.until){hud.hide();return;}
 if((request||preview)&&busy)notify("Support already active");
 bool starting=!busy&&(request||preview||pending.p);
 if(const char* reason=contextError(p,c,u)){
  if(strike.active&&snapshotOK(p,c,u)&&mem<P>(p,0xb8)==own.cell&&exterior(own.cell)&&
     !((mem<U>(p,0x130)>>17)&15)&&mem<U>(u,0x1e0)){
   if(view.active)restore("menu during spectator");
   return; // Pause delivery while the pause menu is open.
  }
  record("05 blocked reason=%s p=%p c=%p u=%p",reason,(void*)p,(void*)c,(void*)u);
  abortMission(reason);if(starting||busy)notify(reason);return;
 }
 if(starting){
  if(!pending.p){
   if(!idle||phase!=Phase::Idle||trigger.blocked)return;
   ++sessionId;
   transition(Phase::Requesting,request?"H edge":"diagnostic edge");
   if(request)++trigger.accepted;
   view={};obs={};mark=markerPos={};lastLog=nextPick=0;
   valid=arrived=acquired=fixedMarker=charged=false;
   strike.center={};strike.index=strike.hits=0;strike.warned=strike.preview=false;strike.next=0;
   radio.clear();hud.until=0;
   pending={p,c,mem<P>(c,0x28),mem<P>(p,0xb8),cameraTest?Mode::cameraOnly:targetTest?Mode::targetOnly:Mode::full,sessionId.load()};
   trigger.report("queued",t,true);
   record("05 queued mode=%d state=%p cell=%p",int(pending.mode),(void*)pending.state,(void*)pending.cell);return;
  }
  auto q=pending;pending={};
  if(q.p!=p||q.c!=c||q.cell!=mem<P>(p,0xb8)||q.state!=mem<P>(c,0x28)){
   record("06 changed p=%p/%p c=%p/%p cell=%p/%p state=%p/%p",(void*)q.p,(void*)p,(void*)q.c,(void*)c,(void*)q.cell,(void*)mem<P>(p,0xb8),(void*)q.state,(void*)mem<P>(c,0x28));
   abortMission("pending context changed");notify("Player or camera changed - retry");return;
  }
  if(phase!=Phase::Requesting||q.id!=sessionId.load()||own.active){
   trigger.fault(t,"duplicate start",true);abortMission("stale start");return;
  }
  record("06 executing mode=%d main=%lu",int(q.mode),gameThread);
  beginObservation(p,c,q.mode,t);
 }else if(own.active)observe(p,c,t);
 bool hadStrike=strike.active;
 if(strike.active)barrage(p,t);
 if(!own.active&&!strike.active&&(hadStrike||view.returnAt))releaseSessionData();
 if(cfg.Voice)radio.tick(t);
 if(cfg.HUD){
  if(firstHud)step("BEFORE HUD");
  hud.paint(t,valid,mark,testMode);
  if(firstHud)step("AFTER HUD");
  firstHud=false;
 }
}
int faultReport(EXCEPTION_POINTERS* ex){
 auto r=ex->ExceptionRecord;
 if(r->ExceptionCode==EXCEPTION_ACCESS_VIOLATION||r->ExceptionCode==EXCEPTION_ILLEGAL_INSTRUCTION){
  P ip=P(r->ExceptionAddress);MEMORY_BASIC_INFORMATION m{};
  VirtualQuery((void*)ip,&m,sizeof m);
  record("FAULT code=%08lX ip=%p moduleBase=%p RVA=%llX badAddress=%p",r->ExceptionCode,r->ExceptionAddress,
    m.AllocationBase,ip-P(m.AllocationBase),r->NumberParameters>1?(void*)r->ExceptionInformation[1]:nullptr);
 }
 return EXCEPTION_CONTINUE_SEARCH;
}
struct Frame{
 double last{},lastReport{};
 void pump(){
  static bool running=false;
  if(running||GetCurrentThreadId()!=gameThread)return;
  double t=now();
  if(t-last<.004)return;
  last=t;running=true;
  __try{
   applyLifecycle();
   if(cfg.Enabled&&cfg.VerboseLogging&&t>=lastReport){
    record("06 heartbeat timer ready=%d active=%d pendingTask=%d F4SETasks=0",int(ready.load()),own.active,pending.p!=0);
    trigger.report("heartbeat",t,true);
    lastReport=t+15;
   }
   tick();publishSave();
  }__except(faultReport(GetExceptionInformation())){}
  running=false;
 }
} frame;
void CALLBACK fallback(HWND,UINT,UINT_PTR,DWORD){
 static bool seen=false;
 if(!seen){seen=true;record("06 main thread timer dispatch");}
 if(now()-frame.last>=.012)frame.pump();
}
extern "C" {
__declspec(dllexport) constinit Metadata F4SEPlugin_Version{1,0x10B,"WastelandFireSupport","WFS"};
__declspec(dllexport) bool F4SEPlugin_Load(const API* a){
 if(!a)return false;
 wchar_t docs[MAX_PATH]{};
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,0,docs))||wcslen(docs)>MAX_PATH-64)return false;
 swprintf_s(logPath,L"%ls\\My Games\\Fallout4\\F4SE\\WastelandFireSupport.log",docs);
 record("01 WFS 0.1.11 runtime=%08X expected=%08X editor=%u f4se=%08X",a->runtime,runtime,a->editor,a->se);
 if(a->editor||a->runtime!=runtime||!a->query||!a->handle){record("01 unsupported runtime or incomplete F4SE interface");return false;}
 static Config conf;settings=&conf;
 if(!bind("Data/F4SE/Plugins/version-1-11-240-0.bin")){record("database mismatch");return false;}
 static UINT_PTR timer{};if(timer)return true;
 auto msg=(Messages*)a->query(1);auto s=(Serial*)a->query(4);
 if(!msg||!msg->listen||!s||!s->version){
  record("02 invalid interfaces msg=%p serial=%p",(void*)msg,(void*)s);return false;
 }
 timer=SetTimer(nullptr,0,16,fallback);
 if(!timer){record("03 timer registration error=%lu",GetLastError());return false;}
 U h=a->handle();if(!msg->listen(h,"F4SE",message)){KillTimer(nullptr,timer);timer=0;record("02 listener rejected handle=%u",h);return false;}
 s->id(h,uid);s->revert(h,revert);s->save(h,save);s->load(h,load);
 gameThread=GetCurrentThreadId();
 record("02 WFS 0.1.11 runtime=%08X f4se=%08X base=%p diag=%d camera=%d time=%d input=%d voice=%d hud=%d mouse=%d ray=%d",a->runtime,a->se,(void*)base,cfg.Diagnostics,cfg.Camera,cfg.TimeScale,cfg.InputBlock,cfg.Voice,cfg.HUD,cfg.Mouse,cfg.Raycast);

 record("03 input polling registered permanent=0 timer=%llu error=%lu H=%d ping=%d camera=%d target=%d add=%d recovery=%d debug=%d dry=%d",timer,timer?0:GetLastError(),cfg.RequestKey,cfg.PingKey,cfg.PreviewKey,cfg.TargetKey,cfg.ChargeKey,cfg.RecoveryKey,cfg.Enabled,cfg.DryRun);
 return true;
}
}
