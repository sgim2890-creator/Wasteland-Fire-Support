#include <DirectXMath.h>
#include "interface.h"
#include <mutex>
#include <atomic>
#include "camera_update.h"
#include <optional>
#include "camera_log.h"
#include "settings.h"
#include "world.h"
#include "rocket.h"
#include "target_camera.h"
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
#include "damage.h"
mutex eventLock;
#include "Evidence.h"
struct KillInfo{U id;bool head,legend;};
vector<KillInfo> deaths;
atomic_bool killsPending{},watchDeaths{};
vector<U> gone41;
struct Death{P victim,killer;bool final;};
struct Listener{
 virtual ~Listener()=default;
 virtual U process(const Death& e,P){
  try{
   if(!ready||!accessible(e.victim,0x1b))return 0;
   P p=player();if(!accessible(p,0x140))return 0;
   if(now()<excludedUntil.load())record("death victim=%08X killerPlayer=%d final=%d",mem<U>(e.victim,0x14),e.killer==p,e.final);
   if(e.victim==p){dead=true;return 0;}
   if(watchDeaths){lock_guard guard(eventLock);if(gone41.size()<256)gone41.push_back(mem<U>(e.victim,0x14));}
   if(e.killer==p&&now()>=excludedUntil&&mem<BYTE>(e.victim,0x1a)==0x41&&accessible(e.victim,0x2d4)&&hostile(e.victim,p)){
    lock_guard guard(eventLock);
    if(deaths.size()<512){deaths.push_back({mem<U>(e.victim,0x14),standalone::headshot(e.victim),standalone::legendary(e.victim)});killsPending=true;}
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
  if(!mem<BYTE>(s,0x50)&&a.sane()&&(!a.cap||(a.cap<100000&&accessible(P(a.data),sizeof(P)*a.cap,true)))){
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
enum class Phase{Idle,Selecting,Requesting,Ascending,Targeting,TargetConfirmed,Spectating,Returning,Cleanup};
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
  bool debounce=t-lastEdge<.25;lastEdge=t;
  if(!released||debounce||!allowed||blocked){
   ++ignored;report(!released?"release-required":debounce?"debounce":blocked?"interlock":"busy/inactive",t);
   return false;
  }
  ++requests;if(cfg.Diagnostics||cfg.VerboseLogging)report("down",t,true);return true;
 }
 void fault(double t,const char* why,bool severe=false){
  if(severe||t-lastFailure<3)blocked=true;
  lastFailure=t;report(why,t,true);
 }
} trigger;
void transition(Phase next,const char* why="normal"){
 static const char* phaseNames[]={"Idle","Selecting","Requesting","Ascending","Targeting","TargetConfirmed","Spectating","Returning","Cleanup"};
 if(next!=phase)record("phase %s -> %s reason=%s strike=%d view=%d returning=%d",phaseNames[int(phase)],phaseNames[int(next)],why,strike.active,view.active,view.returning);
 phase=next;
}
bool testMode=true,arrived=false,valid=false,registered=false,charged=false;
double priorCooldown{},lastLog{},subscribeAt{},pausedAt{};
V mark{},lastOrigin{},lastDirection{};
double nextPick{};
namespace recovery4 {
 int scenario{},route=-1;
 double start{};
 uint64_t id{};
 int kind=-1;
 void clear(){route=-1;raven.direct=raven.batteryDenied=false;}
}
void releaseSessionData(){
 if(own.active||strike.active||own.cam||own.locked||own.slow)return;
 if(ticket::token){record("[WFS_SESSION] end request=%llu started=%d",ticket::token,ticket::started);ticket::close(!ticket::started);}
 recovery4::clear();
 own.cell=own.world=own.original=own.freeState=own.forceManager=0;
 sortie.reset();obs={};view={};mark=markerPos=lastOrigin=lastDirection={};nextPick=0;
 draft={};strike.plan={};strike.center={};strike.next=0;strike.warned=false;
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
void supportMessage(const char* line){
 radio.add(Support_Denied);record("battery %s",line);
 if(cfg.HUD)call<void>(0xa37270,line,static_cast<const char*>(nullptr),false,false);
}
struct BatteryCheck{
 P cell{};
 float ticket{};
 double timeout{},poll{};
 void clear(){*this={};}
 bool running()const{return ticket<0;}
 bool request(double t,bool edge){
  if(!running()&&!edge)return false;
  P p=player(),u=ptr(0x30e8930);
  if(!foreground()||!accessible(p,0x140)||!accessible(u,0x1f8)||mem<U>(u,0x1e0)||mem<U>(u,0x1e4)||mem<U>(u,0x1f0)||
     (cell&&cell!=mem<P>(p,0xb8))||((mem<U>(p,0x130)>>17)&15)||held(cfg.exitKey)||held(cfg.RecoveryKey)){
   clear();return false;
  }
  if(t<poll)return false;
  poll=t+.1;
  P a=batterySignal();
  if(!a){clear();supportMessage("WFS · WFS_Support.esp를 활성화하세요.");return false;}
  auto& signal=mem<float>(a,0x30);
  if(!running()){
   static U sequence=GetTickCount()%1000000;
   cell=mem<P>(p,0xb8);timeout=t+10;
   ticket=-float(1+(++sequence%8000000));signal=ticket;
   record("battery query ticket=%.0f",ticket);
   return false;
  }
  if(signal==ticket&&t<timeout)return false;
  record("battery response %.0f elapsed=%.2f",signal,t-timeout+10);
  double deadlineCopy=timeout;clear();
  if(signal==1.f&&t<deadlineCopy)return true;
  supportMessage(signal==0.f?"WFS · 소유 정착지에 미닛맨 포대를 건설하세요.":"WFS · 포대 확인 지연. 보조 퀘스트와 스크립트를 확인하세요.");
  return false;
 }
} battery;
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
 if(t<progress.until){
  char line[120];sprintf_s(line,"WFS · 포격 재사용 대기 %.1f초",progress.until-t);
  supportMessage(line);return true;
 }
 record("05 H denied charges=%d cooldown=%.2f no camera/input/time/audio/window",progress.charges,max(0.,progress.until-t));
 radio.add(Support_Denied);noticeQueued=cfg.HUD&&cfg.Overlay;
 return true;
}
// Do not cache pointers or page permissions across an engine call.
bool snapshotFieldsOK(P p,P c){
 if(mem<U>(p,0x14)!=0x14||mem<BYTE>(p,0x1a)!=0x41||!accessible(mem<P>(p,0xf0),8)||
    !accessible(mem<P>(p,0xb8),0xd8)||!cameraFieldsOK(c))return false;
 V a=mem<V>(p,0xd0);
 return isfinite(a.x)&&isfinite(a.y)&&isfinite(a.z)&&p==player()&&c==camera();
}
bool snapshotOK(P p,P c,P u){
 return accessible(p,0x140)&&accessible(c,0x1b0)&&accessible(u,0x1f8)&&snapshotFieldsOK(p,c);
}
#include "range41.h"
#include "contacts41.h"
#include "reinforcement.h"
#include "cinematic.h"
#include "terminal.h"
#include "manual510.h"
#include "SupportView.h"
#include "Call501.h"
void restore(const char* why,bool allowReturn=true){
 rc::Scope perfExitRC("camera_restore");
 gunship::close();
 pending={};noticeQueued=false;
 if((phase==Phase::Idle||phase==Phase::Cleanup)&&!own.active&&!audit.live&&!view.active&&!own.slow&&!own.cam&&!own.locked&&!keys.mouse)return;
 record("[WFS_CLEANUP] 14 exit request=%s phase=%d pendingTask=0",why,int(phase));
 traceCalls=cfg.Diagnostics;
 transition(Phase::Returning,why);
 if(audit.live&&ready)audit.log("TACTICAL_VIEW_EXIT");
 rocket.stop();airTarget.reset();director.stop();draft={};radar.reset();view.active=view.returning=false;freeUpdate::end();keys.end();own.restore();traceCalls=false;
 transition(Phase::Cleanup,why);
 terminal::session.finish(why,allowReturn);
 valid=arrived=fixedMarker=acquired=false;hud.hide();audit.exit();
 if(own.timeFault&&!trigger.blocked)trigger.fault(now(),"timer fault at cleanup",true);
 if(!own.slow&&!own.locked&&!own.cam&&!keys.mouse)transition(Phase::Idle,why);
 record("[WFS_RESTORE] 14 restore %s timerPending=%d inputPending=%d cameraPending=%d",why,own.slow,own.locked,own.cam!=0);
}
namespace quick { int commit=-1; bool queued=false; }
void abortMission(const char* why,bool announce=false,const char* origin=__builtin_FUNCTION(),int line=__builtin_LINE()){
 if(ticket::token)call501.log("Returning",ticket::started?"None":"BeforeExecution",why);
 const bool complete=!strcmp(why,"RAVEN released")&&(!ticket::token||ticket::started);
 const bool cancelled=strstr(why,"cancel")||strstr(why,"Cancel")||strstr(why,"emergency")||strstr(why,"close menu");
 record("[%s] request=%llu type=%d previous=%d current=cleanup reason=%s trigger=%s:%d elapsed=%.3f timer=%s owner=%s pending=%d rounds=%zu processed=%d nativeExplosions=%d",
  complete?"WFS_CLEANUP":"WFS_CANCEL",recovery4::id,recovery4::kind,int(phase),why,origin,line,
  recovery4::start?now()-recovery4::start:0.,strike.active?"delivery":raven.running()?"gunship":pending.p?"terminal":own.active?"camera":"none",
  own.cam?"WFS":"game",pending.p!=0,raven.rounds.size(),strike.index,strike.preview?0:strike.hits);
 if(strstr(why,"timeout")||strstr(why,"watchdog"))record("[WFS_TIMEOUT] reason=%s",why);
 recovery4::clear();
 terminal::fx3.drain(true);
 quick::queued=false;quick::commit=-1;
 if(ticket::token&&!ticket::started&&strike.active)progress.until=priorCooldown;
 aircraft.stop(why);devTest=0;stopSounds();restore(why,!strcmp(why,"RAVEN released")||!strcmp(why,"all blocked"));
 if(terminal::session.returning&&strcmp(why,"PDA gate rejected")&&strcmp(why,"PDA test complete")&&strcmp(why,"RAVEN released")&&strcmp(why,"all blocked"))terminal::session.finish(why,false);
 if(strike.active&&charged&&!strike.hits&&!gunAudit.placed){
  progress.charges=min(cfg.MaxCharges,progress.charges+1);progress.until=priorCooldown;record("refunded");
 }
 gunAudit.finish(why);pausedAt=0;strike.active=charged=false;
 // Keep the reservation through scene and camera teardown.
 ticket::close(!ticket::started&&!cancelled&&!complete);
 releaseSessionData();radio.clear();hud.until=0;hud.hide();
 if(announce){record("[WFS_CANCEL] notice=Cancel reason=%s",why);radio.add(Cancel);radio.add(RadioEnd);hud.say(L"지원 요청 취소");}
}
struct Save{int charges;float cooldown;};
static_assert(sizeof(Save)==8);
atomic<Save> saveSnapshot{},gunSnapshot{};
constexpr U gunRecord=0x34475357;
struct Lifecycle{
 atomic_bool dirty{};
 mutex lock;
 bool reset{},resume{},cancel{};
 Save incoming{},gun{};standalone::State support{},cached{};
} lifecycle;
constexpr U scoreRecord=0x35534657;
void publishSave(){
 {lock_guard guard(lifecycle.lock);lifecycle.cached=standalone::bank.snapshot(now());}
 gunSnapshot.store({int(raven.seen),float(max(0.,raven.cooldown-now()))});
 Save data{progress.charges,float(max(0.,progress.until-now()))};
 if(strike.active&&charged&&!strike.hits&&!gunAudit.placed){data.charges=min(cfg.MaxCharges,data.charges+1);data.cooldown=0;}
 auto previous=saveSnapshot.load();
 if(previous.charges!=data.charges||previous.cooldown!=data.cooldown)saveSnapshot.store(data);
}
void save(const Serial* s){
 standalone::State scoreData;
 {lock_guard guard(lifecycle.lock);scoreData=lifecycle.cached;}
 if(!s->write(scoreRecord,1,&scoreData,sizeof scoreData))record("WFS score save failed");
 auto gun=gunSnapshot.load();
 if(!s->write(gunRecord,1,&gun,sizeof gun))record("RAVEN save failed");
 auto data=saveSnapshot.load();
 if(!s->write(uid,1,&data,sizeof data))record("save write rejected uid=%08X bytes=%zu",uid,sizeof data);
}
void clearSession(Save incoming={},Save gun={},standalone::State support={}){
 lock_guard guard(lifecycle.lock);ready=false;lifecycle.reset=true;lifecycle.resume=false;lifecycle.support=lifecycle.cached=support;lifecycle.incoming=incoming;lifecycle.gun=gun;lifecycle.dirty=true;
}
void applyLifecycle(){
 if(!lifecycle.dirty.load())return;
 bool reset,resume,cancel;Save data,gun;standalone::State support;
 {
  lock_guard guard(lifecycle.lock);
  support=lifecycle.support;reset=lifecycle.reset;resume=lifecycle.resume;cancel=lifecycle.cancel;data=lifecycle.incoming;gun=lifecycle.gun;
  lifecycle.reset=lifecycle.resume=lifecycle.cancel=false;lifecycle.dirty=false;
 }
 if(reset){
  if(manual510::enabled)manual510::monitor.reset();
  bus::channel.first=0;raven.cooldown=0;raven.seen=false;raven.direct=false;
  Radio::resetCatalog();
  trigger.armed=false;trigger.releaseSince=now();pausedAt=0;battery.clear();audit.before.reset();audit.after=0;abortMission("session");keys.monitorUntil=0;radar.reset();radar.readyAt=0;own.verifyReturn();progress={};standalone::reset(support);dead=false;excludedUntil=0;announced=false;statusAt=0;
  raven.seen=gun.charges==1;raven.cooldown=now()+(isfinite(gun.cooldown)?clamp(gun.cooldown,0.f,3600.f):0.f);gunSnapshot.store(gun);
  progress.charges=clamp(data.charges,0,cfg.MaxCharges);
  if(isfinite(data.cooldown))progress.until=now()+clamp(data.cooldown,0.f,3600.f);
  lock_guard g(eventLock);deaths.clear();killsPending=false;
 }
 if(cancel){terminal::session.drawPending524=false;terminal::session.stowAt524=0;battery.clear();if(aircraft.active||own.active||pending.p||strike.active||terminal::session.busy())abortMission("save transition");}
 if(resume){
  lock_guard guard(lifecycle.lock);
  if(!lifecycle.reset){own.verifyUntil=0;if(bus::channel.bindForms())bus::channel.clear();ready=true;registered=false;subscribeAt=0;announced=false;}
 }
}
void revert(const Serial*){clearSession();}
void load(const Serial* s){
 ready=false;U id,v,n;Save data{},gun{};standalone::State support{};
 while(s->next(&id,&v,&n)){
  if(id==scoreRecord&&v==1&&n==sizeof support&&s->read(&support,n)!=n)support={};
  if((id==uid||id==gunRecord)&&v==1&&n==sizeof data){Save tmp{};if(s->read(&tmp,n)==n)(id==uid?data:gun)=tmp;}
 }
 clearSession(data,gun,support);
 record("cosave charges=%d cooldown=%f",data.charges,data.cooldown);
}
#include "Wheel.h"
#include "selectionRC2.h"
void message(Message* m){
 if(!m)return;
 #ifndef WFS_TEST
 if(m->type==0)standalone::integrate();
#endif
 if(m->type==2||m->type==8||(m->type==10&&!m->data)){if(GetCurrentThreadId()==gameThread)terminal::fx3.drain(true);clearSession();}
 lock_guard guard(lifecycle.lock);
 if(m->type==3||m->type==8||(m->type==10&&m->data)){
  lifecycle.resume=true;record("02 resume queued message=%u",m->type);
 }
 if(m->type==4)lifecycle.cancel=true;
 if(lifecycle.resume||lifecycle.cancel)lifecycle.dirty=true;
}
bool blocked(P p,P c,P u){
 return !p||!c||!u||!mem<P>(p,0xf0)||!mem<P>(c,0x20)||!exterior(mem<P>(p,0xb8))||
  mem<U>(u,0x1e0)||mem<U>(u,0x1e4)||mem<U>(u,0x1f0)||mem<BYTE>(c,0x1aa)||mem<BYTE>(c,0x1ab)||
  ((mem<U>(p,0x130)>>17)&15)!=0;
}
bool confirmSupport4(double t);
void beginObservation(P p,P c,Mode requested,double t){
 mode=requested;acquired=false;fixedMarker=false;
 bool preview=mode!=Mode::full;
 testMode=preview||cfg.DryRun||cfg.Diagnostics;
 record("05 mode=%d charges=%d cooldown=%.2f debug=%d bypass=%d/%d unlimited=%d live=%d",
  int(mode),progress.charges,max(0.,progress.until-t),cfg.Enabled,cfg.BypassKillRequirement,cfg.BypassCooldown,cfg.UnlimitedSupport,!testMode);
 firstRay=firstUpdate=firstHud=true;
 step("BEFORE request eligibility");
 if(!preview&&!progress.available(t)&&!raven.direct&&!(gs.Enable&&gs.Menu&&cfg.HUD&&cfg.Overlay&&cfg.prisma)){restore("eligibility changed");step("AFTER eligibility: no charge or cooldown, HUD only");noticeQueued=cfg.HUD&&cfg.Overlay;return;}
 notify(preview?"Test mode available":"Support available");
 if(!testMode&&!raven.direct&&!(gs.Enable&&gs.Menu&&cfg.HUD&&cfg.Overlay&&cfg.prisma)&&!explosion()){
  if(cfg.damage!=200){supportMessage("WFS · 피해량 설정에 필요한 WFS_Support.esp가 없습니다.");restore("missing effect");return;}
  record("05 EXPL 000AE812 unavailable; allow observation, check again at confirmation");
 }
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
 sortie.reset();
 radio.clear();if(mode==Mode::cameraOnly&&terminal::session.accepted)radio.add(RadioStart);
 if(mode==Mode::full){
  radio.add(RadioStart);
  sortie.menu=cfg.Overlay&&cfg.HUD;
  if(!devTest&&gs.Enable&&(raven.direct||(!ticket::localSelector()&&!gs.Menu&&cfg.DefaultSupport==2))){
   sortie.menu=true;sortie.choice=2;raven.direct=true;transition(Phase::Selecting);return;
  }
  if(recovery4::route>=0){sortie.menu=true;sortie.choice=recovery4::route;transition(Phase::Selecting,"core test");return;}
  if(!ticket::localSelector()&&!devTest&&!gs.Menu&&progress.available(t)&&!raven.batteryDenied){
   sortie.choice=cfg.DefaultSupport==1&&cfg.Air?1:0;sortie.menu=false;
  }
  if(ticket::localSelector()&&!devTest&&!sortie.menu){abortMission("targeting menu unavailable");return;}
  if(!sortie.menu&&!devTest&&!progress.available(t)){restore("support unavailable");return;}
  if(devTest>=4){sortie.choice=1;sortie.menu=false;}
  if(sortie.menu){
   sortie.choice=cfg.Remember&&sortie.last>=0?sortie.last:cfg.DefaultSupport;
   if((!cfg.Air&&sortie.choice==1)||(!gs.Enable&&sortie.choice==2))sortie.choice=0;
   transition(Phase::Selecting);
  }else if(!devTest){
   if(!confirmSupport4(t))return;
  }else radio.add(sortie.air()?Vertibird_Request:Request);
 }
 record("enter preview=%d xyz=%.2f %.2f %.2f",testMode,obs.anchor.x,obs.anchor.y,obs.anchor.z);
}
void targetFailure(const char* reason,int shell=0){
 char text[180];
 if(shell)sprintf_s(text,"Shell %d: %s (layer %d)",shell,reason,lastLayer);
 else sprintf_s(text,"Target: %s (layer %d)",reason,lastLayer);
 record("reject %s firstLayer=%d fraction=%g",text,firstLayer,lastFraction);
 if(cfg.Enabled&&cfg.ShowNotifications)notify(text);
}
#include "gunship.h"
bool confirmSupport4(double t){
 auto& s=sortie;
 recovery4::kind=s.choice;
 record("[WFS_SUPPORT_INIT] request=%llu kind=%d menu=%d reservation=%llu",recovery4::id,s.choice,s.menu,ticket::token);
   if(!devTest&&!ticket::has(s.choice)){
    if(ticket::token)abortMission("local support no longer available");
    notify("WFS - Locked");return false;
   }
   if((ticket::token||recovery4::route>=0)&&((s.choice==2&&(!gs.Enable||raven.wait(t)))||
      (s.choice!=2&&(!progress.available(t)||raven.batteryDenied||(s.choice==1&&!cfg.Air))))){
    abortMission("local capability or cooldown preflight failed");return false;
   }
   if(s.choice==2){
    if(!gs.Enable||raven.wait(t)||!prisma.showing){hud.say(L"건십 대기 중 또는 Prisma UI 비활성");return false;}
    if(!devTest&&!ticket::reserve(2)){abortMission("WFS unavailable");return false;}
    gunship::rig={};if(!gunship::open(t))abortMission("RAVEN validation");
    return false;
   }
   if(!progress.available(t)||raven.batteryDenied){hud.say(L"지원 횟수, 포대 또는 재사용 대기시간 확인");return false;}
   if(s.air()&&(!cfg.Air||(s.menu&&!prisma.showing))){hud.say(L"편대는 Prisma UI 및 항공 지원 활성화 필요");radio.add(Support_Denied);}
   else{
    if(!devTest&&!ticket::reserve(s.choice)){abortMission("WFS unavailable");return false;}
    s.last=s.choice;s.menu=false;if(phase!=Phase::Ascending)transition(Phase::Ascending);
    if(!s.air()&&!testMode&&cfg.damage!=200&&!explosion()){abortMission("missing EXPL");return false;}
    if(!s.air()&&(sessionId.load()%3==0))radio.add(Support_Request);else radio.add(s.air()?Vertibird_Request:Request);
   }
 return !s.menu;
}
void observe(P p,P c,double t){
 rc::Scope cameraRC("camera_update");
 if(raven.running()){gunship::update(p,c,t);return;}
 bool scanTap=cfg.scan&&keys.press(cfg.scanKey);
 bool click=keys.press(1),commit=keys.press(cfg.confirmKey)&&mode==Mode::full;
 bool cancel=keys.press(2),esc=keys.press(cfg.exitKey);
 if(click||commit||cancel||scanTap||esc)hud.next=0;
 if(view.active){
  if(esc){abortMission("cancel strike",true);return;}
  if(((cancel||esc)&&cfg.AllowEarlyExit)||t-view.start>=cfg.MaximumSpectatorTime){
   restore(cancel?"spectator right mouse":"spectator maximum");return;
  }
  if(view.returnAt&&cfg.AutoReturn&&t>=view.returnAt&&!view.returning&&radio.busyVoice()){
   if(!view.voiceHoldLimit)view.voiceHoldLimit=view.returnAt+9;
   view.returnAt=min(t+.05,view.voiceHoldLimit);
  }
  if(view.returnAt&&cfg.AutoReturn&&t>=view.returnAt){
   if(!view.returning){transition(Phase::Returning,"impact delay");view.returning=true;view.returnFrom=obs.eye;
    if(sortie.locked){
     sortie.returnPitch=own.pitch;sortie.returnYaw=remainderf(director.yaw,360*rad);
     sortie.returnZoom=director.written-director.baseline;
    }}
   terminal::session.coverReturn(t,.4-(t-view.returnAt));
   if(t-view.returnAt>=.4){restore("last impact delay elapsed");releaseSessionData();return;}
  }
 }else if((cancel&&mode!=Mode::full)||esc||t-obs.begin>=cfg.Timeout){
  record("14 cancel right=%d exitKey=%d elapsed=%.2f timeout=%.2f",cancel,esc,t-obs.begin,cfg.Timeout);
  abortMission(esc?"cancel exit key":cancel?"cancel right mouse":"target timeout",mode==Mode::full);notify("Observation ended");return;
 }
 if(cancel&&!view.active&&mode==Mode::full&&sortie.menu){abortMission("close menu",true);return;}
 if(cancel&&!view.active&&sortie.air()){
  if(ticket::localSelector()){abortMission("targeting cancelled");return;}ticket::close();quick::commit=-1;airTarget.reset();sortie.pin=false;sortie.menu=true;arrived=false;valid=false;transition(Phase::Selecting);cancel=false;
 }
 if(cancel&&!view.active&&mode==Mode::full){
  draft.undo();click=commit=scanTap=false;
 }
 own.syncSpeed();
 if(own.timeFault||own.lostTimer){
  trigger.fault(t,"timer contention",true);
  if(view.active)restore("timer contention",false);else abortMission("timer contention");
  return;
 }
 if((own.cam&&(c!=own.cam||mem<P>(c,0x28)!=own.freeState))||mem<P>(p,0xb8)!=own.cell||
   dist(mem<V>(p,0xd0),obs.anchor)>100||(own.slow&&!Ownership::matches(mem<float>(base+0x2f4ba3c),own.owned))||(own.locked&&!own.ownsInput())){
  record("10 changed c=%p current=%p expected=%p cell=%p expected=%p drift=%.1f speed=%g layer=%d",
   (void*)c,(void*)mem<P>(c,0x28),(void*)own.freeState,(void*)mem<P>(p,0xb8),(void*)own.cell,
   dist(mem<V>(p,0xd0),obs.anchor),mem<float>(base+0x2f4ba3c),own.ownsInput());
  trigger.fault(t,"state changed");
  if(view.active)restore("view state changed",false);else abortMission("state changed");notify("Observation stopped: camera, player, input or time changed");return;
 }
 if(cfg.Diagnostics&&(!own.cam||!own.locked||!cfg.Raycast)&&t-obs.begin>=3){
  abortMission("isolation complete");return;
 }
 if(firstUpdate)step("BEFORE first mouse poll");
 auto m=keys.poll();
 if(firstUpdate)step("AFTER first mouse poll");
 if(!own.cam){if(click)targetFailure("A07 camera disabled");firstUpdate=false;return;}
 if(sortie.menu){
  auto& s=sortie;
  int delta=int(keys.press(VK_DOWN))-int(keys.press(VK_UP))+(m.lZ<0)-(m.lZ>0);
  if(delta)hud.next=0;
  s.choice=(s.choice+delta+int(registry().size()))%int(registry().size());

  for(int i=0;i<3;++i)if(keys.press(49+i)){s.choice=i;commit=true;}
  if(ticket::localSelector()&&!devTest&&!ticket::token){abortMission("No reservation");return;}
  if(ticket::localSelector()&&ticket::token&&!devTest){
   // The local reservation is authoritative even when the view needs another tick.
   if(!ticket::valid()||ticket::kind>2||(quick::commit>=0&&U(quick::commit)!=ticket::kind)){
    abortMission("local choice mismatch");return;
   }
   quick::commit=int(ticket::kind);
  }
  if(recovery4::route>=0){
   if(recovery4::route!=0&&!prisma.showing){if(t-obs.begin>2)abortMission("test Prisma timeout");return;}
   s.choice=recovery4::route;commit=true;
  }
  if(quick::commit>=0&&ticket::token){
   if(quick::commit!=0&&!prisma.showing){if(t-obs.begin>2)abortMission("quick menu timeout");return;}
   s.choice=quick::commit;quick::commit=-1;commit=true;
  }
  if(raven.direct&&prisma.showing){s.choice=2;commit=true;raven.direct=false;}
  if(raven.direct&&t-obs.begin>2){abortMission("Prisma timeout");return;}
  if(click||commit){
   if(!confirmSupport4(t))return;
  }
  click=scanTap=commit=false;m={};obs.good=t;
 }
 bool useAir=sortie.air()&&!sortie.menu&&devTest!=6&&cfg.Improved;
 bool middle=keys.press(VK_MBUTTON)||keys.middleEdge;keys.middleEdge=false;
 if(sortie.air()&&!sortie.menu){
  bool pathEdit=!view.active&&(held(VK_SHIFT)||held(VK_CONTROL));
  if(!view.active&&valid&&(middle||(m.lZ&&!pathEdit))&&!sortie.pin){
   sortie.pin=true;sortie.pinned=sortie.route.center;
  }
  if(useAir||director.live||pathEdit){
   sortie.scroll(m.lZ/120.f,held(VK_SHIFT),held(VK_CONTROL),view.active,middle);
   if(m.lZ||middle)nextPick=0;
   m.lZ=0;
  }
 }
 bool move=!sortie.menu&&(!view.active||cfg.AllowCameraMovement),zoom=(!view.active&&!sortie.air())||(view.active&&cfg.AllowCameraZoom);
 bool up;
 if(useAir&&(arrived||view.active)&&!view.returning&&(!view.active||!director.live))
  up=airTarget.move(t,m,move,!view.active||cfg.AllowCameraZoom);
 else if(sortie.locked&&director.live){
  if(useAir&&airTarget.active&&t<sortie.launch&&!view.returning&&!sortie.lastCam&&
     (sortie.manual!=sortie.ratio||m.lZ)){
   DIMOUSESTATE2 still{};
   airTarget.move(t,still,false,false);director.start=director.lastEye=obs.eye;
  }
  obs.last=t;up=true;
 }
 else up=obs.move(t,move*(held('D')-held('A')),move*(held('W')-held('S')),held(VK_SHIFT),move*float(m.lX),move*float(m.lY),
    zoom*(m.lZ/120.f+float(held(VK_NEXT)-held(VK_PRIOR))*.05f));
 if(view.active&&view.returning){
  float f=clamp(float((t-view.returnAt)/.4),0.f,1.f);f=f*f*(3-2*f);
  V a=view.returnFrom,b=obs.start;
  obs.eye=mixV(a,b,f);
  if(director.live&&sortie.locked){
   director.zoom(sortie.returnZoom*(1-f));director.yaw=sortie.returnYaw*(1-f);
   own.pitch=lerp(sortie.returnPitch,director.basePitch,f);
  }else if(director.live){
   director.zoom((director.written-director.baseline)*(1-f));
   director.yaw*=1-f;own.pitch=lerp(own.pitch,director.basePitch,f);
  }
 }
 if(view.active&&!view.returning){
  if(sortie.locked){
   if(strike.active&&!sortie.pendingSpawn&&!aircraft.active&&!sortie.failedView&&director.live){
    sortie.failedView=true;record("AIR model unavailable, tactical camera; mission continues");
    obs.eye=director.start;director.stop();director.yaw=airTarget.yaw;
   }
   if(strike.active&&!view.returning&&!sortie.group.wings.empty()){sortie.move(t);sortie.cameraStep(t,m.lZ/120.f);}
   else if(director.live)obs.eye=director.lastEye;
  }else director.update(t);
 }
 own.guardFreeInput();
 if(!finiteVec(obs.eye)||!isfinite(own.pitch)){abortMission("nonfinite camera command");return;}
 P root=mem<P>(c,0x20);
 Lens lens(root);
 // Do not infer the sign from a quaternion converted using a different matrix convention.
 if(!view.active&&lens.ok&&!own.flipped&&t-obs.begin>.12&&lens.forward.z>.8f*sinf(cfg.angle*rad)){
  if(++audit.wrongSign>=3){
   own.pitch=-own.pitch;own.flipped=true;
   record("pitch correction measuredZ=%.4f corrected=%.5f child=%p",lens.forward.z,own.pitch,(void*)lens.child);
  }
 }else audit.wrongSign=0;
 if(sortie.locked)sortie.checkView(lens,t);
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
 if(sortie.menu)return;
 if(!up){if(click)targetFailure("A01 ascending");obs.good=t;return;}
 if(!arrived){transition(Phase::Targeting,"ascent complete");if(mode==Mode::full&&!sortie.air())radio.add(CoordinateRequest);arrived=true;obs.good=t;hud.next=0;}
 V origin=lens.origin,direction=lens.forward;
 bool aligned=lens.ok&&finiteVec(origin)&&unit(direction)&&direction.z<-.04f;
 // Reuse only stationary results briefly. Confirmation always checks live collision.
 if(aligned&&!click&&!commit&&!scanTap&&t<nextPick&&dist(lastOrigin,origin)<.1f&&dist(lastDirection,direction)<.00001f)return;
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
 if(wasValid!=valid)hud.next=0;
 if(valid&&!acquired){acquired=true;notify("Target acquired");}
 if((cfg.VerboseLogging&&t-lastLog>.5)||click||(!draft.count&&!valid&&t-obs.good>cfg.NoHitTimeout)){
  record("10/11 updates=%u changed=%u updateTid=%u reason=%s initialLayer=%d layer=%d fraction=%.4f range=%.1f xyz=%.1f %.1f %.1f",
   freeUpdate::calls.load(),freeUpdate::overwrites.load(),freeUpdate::threadId.load(),
   rayReason,firstLayer,lastLayer,lastFraction,
   hypot(mark.x-obs.anchor.x,mark.y-obs.anchor.y)/cfg.UnitsPerMeter,origin.x,origin.y,origin.z);
  lastLog=t;record("dirZ=%.4f cameraError=%.2f layer=%d valid=%d mark=%.1f %.1f %.1f",direction.z,
    dist(origin,obs.eye),lastLayer,valid,mark.x,mark.y,mark.z);
 }
 if(sortie.air()){
  if(!prisma.showing&&devTest<4){abortMission("air HUD lost",true);return;}
  if(sortie.pin&&useAir&&aligned){
   mark=sortie.pinned;valid=true;
   if(click||commit){
    V check{};
    valid=trace(mark+V{0,0,3*cfg.UnitsPerMeter},own.world,check)&&dist(check,mark)<cfg.UnitsPerMeter;
   }
  }
  if(valid&&(click||commit||t>=sortie.checkAt||dist(sortie.route.center,mark)>.1f*cfg.UnitsPerMeter)){
   sortie.route.center=mark;sortie.checkAt=t+.1;
   sortie.routeOK=sortie.route.survey(click||commit);
  }
  valid=valid&&sortie.routeOK;
  if(click||commit){
   if(!valid){hud.say(L"경로가 유효하지 않습니다");radio.add(Support_Denied);return;}
   draft={};draft.add(mark,obs.eye.z);commit=true;
  }
 }
 if(valid)obs.good=t;
 if(scanTap&&mode==Mode::full&&!click&&!commit){
  if(!valid)targetFailure(rayReason);
  else if(radar.begin(t,mark)&&cfg.scanAudio){radio.add(ScanCall);radio.add(ScanPing);}
  return;
 }
 if(!valid&&click&&!commit)targetFailure(rayReason);
 if(!draft.count&&!commit&&t-obs.good>cfg.NoHitTimeout){abortMission("no target or camera alignment",mode==Mode::full);if(!click)targetFailure(rayReason);return;}
 if(!commit&&(!click||!valid))return;
 if(!own.locked){targetFailure("A04 input layer unavailable");return;}
 if(mode==Mode::targetOnly){
  markerPos=mark;fixedMarker=true;
  record("12 marker only xyz=%.1f %.1f %.1f",mark.x,mark.y,mark.z);notify("Target marked - no fire");return;
 }
 if(!commit){
  if(!draft.add(mark,obs.eye.z))targetFailure("P01 target limit");
  else record("12 add %d xyz=%.1f %.1f %.1f",draft.count,mark.x,mark.y,mark.z);
  return;
 }
 if(!draft.count){targetFailure("P02 select a point first");return;}
 const FirePlan approved=draft;
 P form=testMode?0:explosion(sortie.air());
 if(!testMode){
  if(!form){hud.say(L"WFS_Support.esp 버전과 활성화 상태를 확인하세요");radio.add(Support_Denied);return;}
  if(!progress.available(t)){
   targetFailure(!progress.charges&&!(cfg.Enabled&&cfg.BypassKillRequirement)?"A05 no charge":"A06 cooldown");return;
  }
  bool warn=false;Grid grid;
  for(int i=0;i<approved.count;++i){
   V site=approved.slots[i].pos;
   if(!grid.find(site,own.world)){targetFailure("P03 selected cell unloaded",i+1);return;}
   bool repeated=false;
   for(int j=0;j<i;++j)if(dist(approved.slots[j].pos,site)<.01f){repeated=true;break;}
   if(repeated)continue;
   if(!safe(site,form,true)){targetFailure(rejection,i+1);return;}
   warn|=nearbyFriendly;
  }
  if(!sortie.air()&&(!cfg.PlayerDamage||!cfg.FriendlyDamage)){
   bool viable=false;
   for(int j=0;j<approved.count;++j)if(safe(approved.slots[j].pos,form)){viable=true;break;}
   if(!viable){
    record("[WFS_TARGET] no safe center reason=%s stay=Targeting",rejection);
    hud.say(L"아군 보호 구역 · 우클릭으로 표적 수정");targetFailure(rejection);return;
   }
  }
  nearbyFriendly=warn;
 }
 mark=approved.slots[0].pos;
 transition(Phase::TargetConfirmed,"Enter");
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
 charged=!ticket::localSelector()&&!testMode&&!cfg.linked&&!(cfg.Enabled&&cfg.UnlimitedSupport)&&progress.charges>0;
 if(!testMode){
  priorCooldown=progress.until;
  if(charged)--progress.charges;
  if(standalone::local)progress.until=priorCooldown;
  else if(cfg.linked||(cfg.Enabled&&cfg.BypassCooldown))progress.until=t+cfg.supportDelay;
  else progress.until=t+cfg.Cooldown;
 }
 strike.arm(approved.slots[0].pos,t,testMode);strike.incomingQueued=false;strike.plan=approved;draft={};
 if(devTest!=6&&devTest!=4)director.begin(approved,sortie.air());
 if(director.live&&cfg.Follow&&!sortie.air())rocket.begin(approved.point(0).pos);
 if(director.live&&cfg.Follow)strike.next=max(strike.next,t+cfg.FallSeconds);
 if(sortie.air()){
  sortie.start(t);gunAudit.begin(sortie.route);
  if(devTest!=4){
   if(radio.has(Vertibird_Firing)){
    sortie.pendingSpawn=true;sortie.spawnLimit=t+17;sortie.launch=t+21.1;
   }else if(aircraft.spawn(sortie.route,cfg.Ships,-sortie.ingress,sortie.route.length+cfg.Egress,float(cfg.Velocity),false,t))
    sortie.launch=t+4.1;
  }
  strike.next=sortie.launch+sortie.ingress/cfg.Velocity;
 }
 if(!testMode&&nearbyFriendly&&cfg.WarnFriendlyNearby){
  notify("Friendly nearby - mission approved");hud.say(L"아군 근접 · 포격 승인");
 }
 if(cfg.Voice&&cfg.fx&&!radio.has(Artillery_Fire))radio.add(ConfirmTone);
 if(sortie.air()&&devTest!=4){
  radio.queue.clear();
  auto ack=sessionId.load()%2?Vertibird_Approaching:Vertibird_Confirmed;
  auto entry=sessionId.load()%3?Vertibird_Entering:Vertibird_GunsReady;
  if(radio.has(ack))radio.add(ack);
  if(radio.has(entry))radio.add(entry);
 }
 else if(!sortie.air())radio.confirm(t);
 if(!sortie.air()&&!radio.has(Artillery_Fire))radio.add(Support_Accepted);
 notify(testMode?"Simulation confirmed":"Fire mission confirmed");
 record("[WFS_TARGET] 12 confirmed %.2f %.2f %.2f remaining=%d",mark.x,mark.y,mark.z,progress.charges);
}
#include "strafe.h"
void barrage(P p,double t){
 rc::Scope barrageRC("barrage");
 P state=mem<P>(camera(),0x28);
 P currentCell4=mem<P>(p,0xb8);
 // A detached observer may walk across exterior cell seams during delivery.
 if(!own.active&&!view.active&&!sortie.locked&&currentCell4!=own.cell&&accessible(currentCell4,0xd8)&&
    exterior(currentCell4)&&mem<P>(currentCell4,0xc8)==own.world&&Grid{}.find(strike.center,own.world)){
   record("[WFS_PROJECTILE] same-world exterior seam, loaded target retained");
   own.cell=currentCell4;
 }
 if(!state||mem<U>(state,0x20)==2||currentCell4!=own.cell||!accessible(currentCell4,0xd8)||mem<P>(currentCell4,0xc8)!=own.world){
  record("13 abort state=%p id=%u currentCell=%p expectedCell=%p",(void*)state,state?mem<U>(state,0x20):999,(void*)mem<P>(p,0xb8),(void*)own.cell);
  const char* failure=!state?"F03 missing camera state":mem<U>(state,0x20)==2?"F04 special camera":
   mem<P>(p,0xb8)!=own.cell?"F05 player cell changed":"F06 world changed";
  abortMission(failure);targetFailure(failure);return;
 }
 if(sortie.locked){
  if(!sortie.entered&&devTest!=4){
   double ingress=sortie.ingress/cfg.Velocity;
   double order=radio.lead(Vertibird_Firing);
   if(sortie.pendingSpawn){
    // Finish the briefing during ingress. For short runs begin the order before launch.
    if(t<sortie.spawnLimit){
     if(!radio.queue.empty())return;
     if(!sortie.orderSent&&order+.12>ingress){
      radio.add(Vertibird_Firing);sortie.orderSent=true;return;
     }
     double tail=radio.remaining(t)+(sortie.orderSent?0.:order+max(0.,radio.end-t)+(radio.wave?cfg.voiceGap:0.));
     if(tail+.12>ingress&&radio.busyVoice())return;
    }
    sortie.pendingSpawn=false;
    sortie.launch=aircraft.spawn(sortie.route,cfg.Ships,-sortie.ingress,sortie.route.length+cfg.Egress,float(cfg.Velocity),false,t)?t+4.1:t;
    cue(engineSound,Motor,.3f);sortie.motor=t+engineSound.duration;
   }
   if(aircraft.active&&aircraft.started)sortie.launch=aircraft.goTime;
   strike.next=sortie.launch+ingress;
  }
  if(devTest!=4&&!sortie.orderSent&&t>=sortie.launch+sortie.ingress/cfg.Velocity-radio.lead(Vertibird_Firing)-.12){
   sortie.orderSent=true;radio.add(Vertibird_Firing);
  }
  fly(p,t);return;
 }
 rocket.step(t);
 if(!strike.index){
  const double lead=radio.lead(Incoming)+cfg.voiceGap+.20;
  const double flight=max(double(cfg.FallSeconds),lead);
  if(radio.waitApproval(t)){
   strike.next=max(strike.next,t+flight);return;
  }
  if(!strike.warned&&strike.next-t<=flight+.05){
   strike.warned=true;
   cue(effects,Report);
   if(director.live&&cfg.Follow){cue(engineSound,Wind);cue(gunSound,Thrust,.65f);}
  }
  if(strike.warned&&!strike.incomingQueued&&t>=strike.next-lead){
   strike.incomingQueued=true;radio.schedule(Incoming,strike.next);
  }
 }
 if(t<strike.next)return;
 if(!strike.index)rocket.stop(true);
 V v=strike.target(),ground{};v.z=strike.plan.point(strike.index).altitude;
 bool hit=trace(v,own.world,ground);
 if(strike.firstAtPoint()&&(!hit||dist(ground,strike.center)>40)){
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
  if(!ticket::valid()){abortMission("expired local reservation");return;}
  hit=fire(ground,own.world,explosion());
  if(hit&&!ticket::begin()){abortMission("local commit failed");return;}
 }
 strike.warned=false;
 if(!hit)targetFailure(*rejection?rejection:rayReason,strike.index+1);
 if(!hit)record("13 rejected layer=%d ray=%s fraction=%.3f requested=%.1f,%.1f,%.1f",lastLayer,rayReason,lastFraction,v.x,v.y,v.z);
 record("[WFS_PROJECTILE] 13 shell %d test=%d accepted=%d xyz=%.2f %.2f %.2f",strike.index+1,strike.preview,hit,ground.x,ground.y,ground.z);
 if(hit){view.lastImpact=now();cue(effects,Blast);}
 if(!strike.index){engineSound.clear();if(hit)radio.add(Artillery_Impact);}
 if(director.live)director.impact(t,ground,hit);
 strike.advance(t,hit);
 if(strike.index==1&&director.live&&cfg.Overview)strike.next=max(strike.next,t+max(cfg.Pullback+.1,cfg.GapMs*.001));
 markerPos=strike.center;
 if(!strike.active){
  if(!strike.hits){strike.active=true;abortMission("all blocked",true);notify("F07 no shells accepted");return;}
  view.returnAt=view.lastImpact+cfg.ReturnDelayAfterLastImpact;
  record("13 end accepted=%d lastPlacement=%.3f returnAt=%.3f watching=%d",strike.hits,view.lastImpact,view.returnAt,view.active);
  notify(testMode?"Simulation completed":"Support completed");charged=false;if(cfg.Ring)cue(gunSound,Ringing);radio.add(sessionId.load()%3?MissionComplete:Support_Completed);if(sessionId.load()%4==0)radio.add(RadioEnd);hud.say(L"임무 종료");
 }
}
const char* contextError(P p,P c,P u){
 if(!accessible(p,0x140))return "Player unavailable";
 if(!accessible(c,0x1b0))return "Camera unavailable";
 if(!accessible(u,0x1f8))return "UI unavailable";
 if(!snapshotFieldsOK(p,c)){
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
#include "Selector.h"
struct Preview513 {
 bool enabled{},releaseOnly524{},waiting524{};
 bool local(bool press,bool remote,bool allow,bool occupied)const{
  return enabled&&press&&!remote&&allow&&!occupied;
 }
} preview513;
void tick(){
 if(manual510::enabled){manual510::monitor.run(now());return;}
 double t=now();terminal::session.poll(t);own.verifyReturn();audit.check(t);
 if(ready)releaseAudit.poll(t);
 int test=cfg.DevTests&&ready&&foreground()?testEdge():0;
 if(test==7){battery.clear();record("TEST 07 emergency");abortMission("test 07");bus::channel.clear();trigger.blocked=false;return;}
 if(aircraft.active){
  if(aircraft.test&&(!ready||dead||!foreground()||held(cfg.exitKey)||held(cfg.RecoveryKey)||
     contextError(player(),camera(),ptr(0x30e8930))||mem<P>(player(),0xb8)!=aircraft.cell)){
    aircraft.stop("test interrupted");return;
  }
  aircraft.update(t);if(aircraft.active&&aircraft.started)rotors::monitor.update(t);if(aircraft.test)return;
 }
 int probe=terminal::probeKey();
 bool idle=!terminal::session.busy()&&phase==Phase::Idle&&!own.active&&!strike.active&&!pending.p&&!own.cam&&!own.slow&&!own.locked;
 if(idle&&ready&&!battery.running()){
  if(!dead&&!trigger.down&&!ticket::token&&size_t(terminal::prepRC1.step)<12+size(rc::assets)&&t>=terminal::prepRC1.due&&foreground()&&!terminal::menuBlocked())terminal::prepRC1.idle(t);
  

  int key=cfg.RequestKey,defaultBefore=cfg.DefaultSupport;
  if(!standalone::pressed&&!ticket::token)mcm().refresh(t);
  if(defaultBefore!=cfg.DefaultSupport)standalone::bank.selected=cfg.DefaultSupport;
  if(key!=cfg.RequestKey){trigger.armed=false;trigger.releaseSince=t;}
 }
 if(test&&!ticket::localSelector()&&idle&&!battery.running()&&!trigger.blocked&&cfg.Master){
  record("TEST %02d requested",test);
  if(contextError(player(),camera(),ptr(0x30e8930)))return;
  if(test<=3){standaloneFlight(test,t);return;}
  devTest=test;
 }
 #ifndef WFS_TEST
 standalone::update(t,idle&&!battery.running()&&!test&&!probe);
#endif
 bool remote=quick::queued;quick::queued=false;
 if(idle&&battery.running()&&ticket::token&&ticket::valid())remote=true;
 double inputStartRC=rc::enabled?now():0.;
 bool pressedH=!ticket::localSelector()&&held(cfg.RequestKey);
 bool edge=pressedH&&!trigger.down;
 bool focused=!edge||foreground();
 if(!remote&&idle&&!battery.running()&&ticket::token){ticket::close();quick::commit=-1;}
 if(edge&&(!focused||!idle||!ready)&&t-trigger.lastReport>=1)
  record("[INPUT] foreground=%d ready=%d idle=%d strike=%d pending=%d cleanup=%d terminal=%d",focused,int(ready.load()),idle,strike.active,pending.p!=0,own.locked||own.cam||own.slow,terminal::session.busy());
 bool modelTest=probe!=0;
 bool request=!ticket::localSelector()&&trigger.sample(t,pressedH,idle&&ready&&focused&&!modelTest);
 // Local selector submits on release.
 if(ticket::localSelector()||remote){
  request=false;preview513.waiting524=false;
 }else if(preview513.releaseOnly524){
  if(!idle||!ready||dead||trigger.blocked||modelTest||held(cfg.exitKey)||
     ((request||preview513.waiting524)&&!foreground()))preview513.waiting524=false;
  else if(request)preview513.waiting524=true;
  request=preview513.waiting524&&!pressedH;
  if(request)preview513.waiting524=false;
 }
 bool previewH=preview513.local(request,remote,cfg.Master&&!dead&&!test,battery.running()||ticket::token);
 if(rc::enabled){
  if((edge&&idle&&focused&&!ticket::localSelector())||(remote&&!pressedH&&t>rc::until))rc::triggerRC(quick::commit);
 
  if(edge||remote||request)rc::span("input",inputStartRC,now());

 }
 if(edge||remote)record("[WFS][ROUTE] key=%d localEdge=%d sampled=%d preview=%d remote=%d linked=%d mask=%u idle=%d focused=%d blocked=%d",cfg.RequestKey,edge,request,previewH,remote,ticket::localSelector(),U(ticket::flags&7),idle,foreground(),trigger.blocked);
 if(previewH){request=false;modelTest=true;}
 if(probe==6){
  if(pending.p&&terminal::session.awaiting&&terminal::session.native)terminal::session.confirmed=true;
  probe=0;
 }
 if(probe>0&&pending.p&&terminal::session.flow.test==probe&&terminal::session.native&&foreground()){
  terminal::session.toggleOff=true;return;
 }
 if(idle&&!battery.running()&&recovery4::route>=0)recovery4::clear();
 if(recovery4::scenario&&keys.pollKey(VK_F6)&&idle&&ready&&!ticket::localSelector()&&!battery.running()&&!trigger.blocked&&foreground()&&held(VK_CONTROL)&&held(VK_SHIFT)&&!held(cfg.exitKey)){
  recovery4::route=array{0,0,1,2,0,2}[recovery4::scenario];
  request=true;modelTest=false;previewH=false;probe=0;
 }
 if(ticket::localSelector())request=remote&&ticket::valid()&&idle&&ready&&!dead&&!trigger.blocked&&foreground();

 int fast=gunship::directKey();
 if(idle&&!battery.running()&&ready){
  bool hot=!ticket::localSelector()&&gs.Enable&&fast&&fast!=cfg.RequestKey&&fast!=cfg.RecoveryKey&&fast!=cfg.exitKey&&keys.pollKey(fast)&&foreground();
  if((remote||!modelTest)&&(request||hot)){raven.direct=hot||quick::commit==2||recovery4::route==2;if(hot)quick::commit=-1;raven.batteryDenied=false;request=true;}
 }
 if(request&&!test){
  devTest=0;ticket::refresh();
  if(ticket::localSelector()&&(!ticket::valid()||!ticket::has(int(ticket::kind)))){
   notify("WFS - No support ticket");abortMission("local reservation unavailable");return;
  }
 }
 if(request&&recovery4::route<0&&!ticket::localSelector()&&!gs.Menu&&cfg.DefaultSupport==2&&gs.Enable)raven.direct=true;
 if(request&&raven.direct&&raven.wait(t)){
  hud.say(L"건십 재호출 대기 "+to_wstring(raven.wait(t))+L"초");request=false;raven.direct=false;
 }
 if(test>=4&&idle&&devTest==test)request=true;
 if(!cfg.Master)request=false;
 if(!ready||!idle||!cfg.linked||dead||trigger.blocked){
  if(dead||trigger.blocked)request=false;
  if(battery.running())battery.clear();
 }
 else if(battery.running()||(request&&!raven.direct&&progress.available(t))){
  bool checking=battery.running();request=battery.request(t,request);
  if(ticket::localSelector()&&!request&&!battery.running()){ticket::close(true);quick::commit=-1;}
  if(!ticket::localSelector()&&checking&&!request&&!battery.running()&&gs.Enable&&gs.Menu&&foreground()&&!held(cfg.exitKey)){
   raven.batteryDenied=true;request=true;
  }
 }
 bool cameraPhase=phase==Phase::Selecting||phase==Phase::Ascending||phase==Phase::Targeting||phase==Phase::Spectating||phase==Phase::Returning;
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
  battery.clear();
  trigger.blocked=false;trigger.lastFailure=-10;trigger.armed=false;trigger.releaseSince=t;
  if(idle&&held(VK_CONTROL)&&held(VK_SHIFT)){
   bool ok=ready&&!dead&&!battery.running()&&!contextError(player(),camera(),ptr(0x30e8930))&&own.resetResidual();
   notify(ok?"WFS timer reset applied":"WFS timer reset skipped");
   return;
  }
  if(ready&&idle&&!dead){
   terminal::PropChannel recovery507;
   if(!Config::debugFlag("EquipmentFree","RenderProbe","true")&&recovery507.bind()&&recovery507.value(1)==-2&&recovery507.value(0)==0){
    recovery507.value(0)=-1;record("[WFS][RESTORE] REQUESTED retry saved equipment lease");
   }
  }
  record("04 recovery vk=%d",cfg.RecoveryKey);abortMission("emergency");notify("Emergency restore requested");return;
 }
 if(!own.active&&(own.slow||own.cam||own.locked||keys.mouse)){
  static double retryAt{};
  if(t<retryAt)return;
  retryAt=t+.25;if(keys.mouse)keys.detach();
  own.restore();
  if(!own.slow&&!own.locked&&!own.cam&&!keys.mouse){transition(Phase::Idle,"cleanup retry complete");releaseSessionData();}
  if(t-lastLog>1){lastLog=t;record("14 restore retry timer=%d input=%d camera=%p",own.slow,own.locked,(void*)own.cam);}
  return;
 }
 if(!ready){
  if(cfg.Enabled&&keys.pollKey(cfg.PingKey)&&foreground())record("04 ping blocked ready=0; waiting for game load");
  return;
 }
 if(!registered&&t>=subscribeAt){
  registered=subscribe();subscribeAt=t+2;record("03 death sink=%d nextRetry=%.2f",registered,subscribeAt);
 }
 if(dead.load()&&dead.exchange(false)){
  abortMission("death");if(cfg.ResetOnDeath)progress={};
  lock_guard g(eventLock);deaths.clear();killsPending=false;return;
 }
 if(probe)record("[INPUT] probe=%d idle=%d request=%d battery=%d focus=%d cancel=%d",probe,idle,request,battery.running(),foreground(),held(cfg.exitKey));
 if((previewH||probe)&&idle&&!request&&!battery.running()&&foreground()&&!held(cfg.exitKey)){
  P pp=player(),cc=camera(),uu=ptr(0x30e8930);
  if(!snapshotOK(pp,cc,uu)||mem<U>(uu,0x1e0)||mem<U>(uu,0x1e4)||mem<U>(uu,0x1f0)||mem<BYTE>(cc,0x1aa)||mem<BYTE>(cc,0x1ab)||((mem<U>(pp,0x130)>>17)&15)||terminal::pipMenu()){
   record("[PDA] test rejected: player/camera/menu");notify("PDA test unavailable: close menus");return;
  }
  ++sessionId;transition(Phase::Requesting,"PDA test");
  pending={pp,cc,mem<P>(cc,0x28),mem<P>(pp,0xb8),probe==5?Mode::cameraOnly:Mode::full,sessionId.load()};
  terminal::session.begin(pp,cc,t,probe);
  if(previewH){
   auto& local513=terminal::session;local513.localPreview513=true;
   if(!local513.native||!local513.render.active||local513.act512.support){
    abortMission("preview configuration changed");notify("WFS preview unavailable - check INI");return;
   }
   record("[WFS][ROUTE] local preview started; no reservation or camera");
  }
  return;
 }
 if(progress.count)progress.expire(t);
 if(killsPending.load()){
  stats41::Timed handleKills(stats41::Kills);
  lock_guard g(eventLock);
  if(raven.combat()&&!deaths.empty()&&t-raven.lastShot<1.5)raven.confirmed=t+.4;
  for(auto info:deaths){
   bool fresh=standalone::local?progress.firstDeath(info.id,t):progress.kill(info.id,t);
   if(!fresh)continue;
   auto id=info.id;
   if(standalone::local){
    auto oldMask=standalone::bank.mask(t);
    standalone::bank.award(info.head,info.legend,t);
    if(standalone::bank.mask(t)&~oldMask)standalone::cue(t);
    if(rc::enabled)record("[Standalone] kill=%08X head=%d legendary=%d points=%d",id,info.head,info.legend,standalone::bank.data.points);
    continue;
   }
   noticeQueued=cfg.HUD&&cfg.Overlay;record("kill %08X streak=%d charges=%d",id,progress.count,progress.charges);
  }
  deaths.clear();killsPending=false;
 }

 bool ping=cfg.Enabled&&keys.pollKey(cfg.PingKey)&&!test,add=cfg.Enabled&&keys.pollKey(cfg.ChargeKey);
 bool cameraTest=cfg.Enabled&&keys.pollKey(cfg.PreviewKey),targetTest=cfg.Enabled&&keys.pollKey(cfg.TargetKey);
 if(!idle||trigger.blocked||battery.running())cameraTest=targetTest=false;
 bool pressed=request||ping||add||cameraTest||targetTest;
 bool busy=own.active||strike.active;
 if(strike.active&&!own.active&&keys.press(cfg.exitKey)&&foreground()){abortMission("cancel after skip",true);return;}
 if(!pressed&&!busy&&!pending.p&&!noticeQueued&&radio.queue.empty()&&!radio.wave&&radio.caption.empty()&&t>hud.until&&
    (announced||t<statusAt)){if(hud.buffer)hud.hide();return;}

 if(pressed)record("04 detected H=%d ping=%d camera=%d target=%d add=%d busy=%d charges=%d",request,ping,cameraTest,targetTest,add,busy,progress.charges);
 if(!foreground()){
  if(pressed||busy||pending.p)record("05 focus lost hwnd=%p",(void*)GetForegroundWindow());
  if(busy||pending.p||radio.wave||!radio.queue.empty()||!radio.caption.empty())abortMission("focus lost");
  hud.hide();return;
 }
 P p=player(),c=camera(),u=ptr(0x30e8930);
 if(!announced&&t>=statusAt){
  statusAt=t+1;
  if(accessible(p,0x100)&&mem<P>(p,0xf0)&&accessible(u,0x1f8)&&!mem<U>(u,0x1e0)&&!mem<U>(u,0x1e4)&&!mem<U>(u,0x1f0)){
   announced=true;notify("Plugin initialized - WFS 5.0.1 Hotfix PDA-R3 - Dedicated terminal");
  }
 }
 if(ping)notify("Hotkey detected");
 if(add){progress.charges=min(progress.charges+1,cfg.MaxCharges);noticeQueued=true;record("04 debug charges=%d",progress.charges);}
 if(noticeQueued){
  noticeQueued=false;
  if(accessible(u,0x1f8)&&!mem<U>(u,0x1e0)&&!mem<U>(u,0x1e4)&&!mem<U>(u,0x1f0))showBalance(t);
 }
 bool preview=cameraTest||targetTest;
 if(!(gs.Enable&&(raven.direct||(gs.Menu&&cfg.HUD&&cfg.Overlay&&cfg.prisma)))&&balanceOnly(request,preview,t))return;
 if(!busy&&!pending.p&&!request&&!preview&&radio.queue.empty()&&!radio.wave&&radio.caption.empty()&&t>hud.until){hud.hide();return;}
 if((request||preview)&&busy)notify("Support already active");
 bool starting=!busy&&(request||preview||pending.p);
 if(pending.p&&terminal::session.native){
  auto& probeSession=terminal::session;
  if(ticket::token&&!ticket::valid()){abortMission("local reservation lost");return;}
  if(held(cfg.exitKey)){abortMission("PDA cancelled");return;}
  auto result=probeSession.update(p,t);
  if(result==terminal::Result::Wait)return;
  if(result==terminal::Result::TestDone){abortMission("PDA test complete");return;}
  if(probeSession.localPreview513||result!=terminal::Result::Enter||probeSession.flow.test){
   call501.log("Returning","PDA",probeSession.problem?probeSession.problem:"PDA gate rejected");abortMission("PDA gate rejected");return;
  }
  call501.bypassed=probeSession.carrierMiss;
  call501.completed=!probeSession.carrierMiss;
 }
 double availRC=rc::enabled&&starting?now():0.;
 if(const char* reason=contextError(p,c,u)){
  if(strike.active&&snapshotOK(p,c,u)&&mem<P>(p,0xb8)==own.cell&&exterior(own.cell)&&
     !((mem<U>(p,0x130)>>17)&15)&&mem<U>(u,0x1e0)){
   if(!pausedAt){pausedAt=t;stopSounds();radio.clear();}
   if(view.active)restore("menu during spectator",false);
   return; // Pause delivery while the pause menu is open.
  }
  record("05 blocked reason=%s p=%p c=%p u=%p",reason,(void*)p,(void*)c,(void*)u);
  abortMission(reason);if(starting||busy)notify(reason);return;
 }
 if(pausedAt){
  const double elapsed=max(0.,t-pausedAt);pausedAt=0;
  if(strike.active){strike.next+=elapsed;view.start+=elapsed;sortie.launch+=elapsed;}
  if(radio.approvalPending)radio.deadline+=elapsed;
 }
 if(starting){
  rc::span("validation",availRC,now());
  if(!pending.p){
   if(!idle||phase!=Phase::Idle||trigger.blocked||terminal::pipMenu())return;
   if(request&&ticket::localSelector()&&raven.direct&&quick::commit<0)quick::commit=2;
   if(request&&quick::commit>=0&&!ticket::reserve(quick::commit)){abortMission("quick reserve failed");return;}
   ++sessionId;
   transition(Phase::Requesting,request?"H edge":"diagnostic edge");
   if(request)++trigger.accepted;
   view={};obs={};mark=markerPos={};lastLog=nextPick=0;
   valid=arrived=acquired=fixedMarker=charged=false;
   draft={};strike.plan={};strike.center={};strike.index=strike.hits=0;strike.warned=strike.preview=false;strike.next=0;
   radio.clear();hud.until=hud.next=0;
   pending={p,c,mem<P>(c,0x28),mem<P>(p,0xb8),cameraTest?Mode::cameraOnly:targetTest?Mode::targetOnly:Mode::full,sessionId.load()};
   recovery4::start=t;recovery4::id=ticket::token;recovery4::kind=ticket::token?int(ticket::kind):recovery4::route;
   record("[WFS_SESSION] request=%llu type=%d test=%d",recovery4::id,recovery4::kind,recovery4::scenario);
   if(request&&standalone::opt.pda&&!standalone::opt.bypass&&!devTest&&pending.mode==Mode::full&&(recovery4::route<0||recovery4::scenario>=4)){
    terminal::Equipped507 snapshot501{};
    if(terminal::opt.equipmentFree&&!terminal::opt.tests&&!snapshot501.read(p,true)){
     // Same continuation as PDA off, before any input layer, prop or weapon command.
     record("[WFS_TERMINAL] request=%llu PDA bypass reason=%s direct targeting",ticket::token,snapshot501.fault);
     call501.bypassed=true;
     call501.log("Preparing","PDA_Preflight",snapshot501.fault);
    }else{
     record("[WFS_TERMINAL] begin");terminal::session.begin(p,c,t);
     call501.animation=terminal::session.native;
     call501.log("Animating");
    }
   }
   else if(request&&standalone::opt.bypass){call501.bypassed=true;call501.log("Preparing","None","diagnostic_bypass");}
   trigger.report("queued",t,true);
   record("05 queued mode=%d state=%p cell=%p",int(pending.mode),(void*)pending.state,(void*)pending.cell);return;
  }
  if(held(cfg.exitKey)){abortMission("cancel before camera/menu");return;}
  auto q=pending;
  if(terminal::session.id&&terminal::session.fieldPreview&&q.mode!=Mode::cameraOnly){abortMission("preview mode mismatch");return;}
  if(q.p!=p||q.c!=c||q.cell!=mem<P>(p,0xb8)||q.state!=mem<P>(c,0x28)){
   record("06 changed p=%p/%p c=%p/%p cell=%p/%p state=%p/%p",(void*)q.p,(void*)p,(void*)q.c,(void*)c,(void*)q.cell,(void*)mem<P>(p,0xb8),(void*)q.state,(void*)mem<P>(c,0x28));
   abortMission("pending context changed");notify("Player or camera changed - retry");return;
  }
  if(phase!=Phase::Requesting||q.id!=sessionId.load()||own.active){
   trigger.fault(t,"duplicate start",true);abortMission("stale start");return;
  }
  if(terminal::session.id&&terminal::session.flow.test){abortMission("test camera interlock");return;}
  pending={};
  record("06 executing mode=%d main=%lu",int(q.mode),gameThread);
  rc::Scope camRC("camera_entry");beginObservation(p,c,q.mode,t);
  if(own.active&&terminal::session.id==q.id)terminal::session.entered(now());
  if(ticket::token){call501.camera=own.active;call501.log(own.active?"Targeting":"Returning");}
  record("[WFS_CAMERA] active=%d state=%d session=%u",own.active,int(phase),q.id);
 }else if(own.active)observe(p,c,t);
 bool hadStrike=strike.active;
 if(own.active&&own.cam)radar.refresh(t,p,own.world);
 if(strike.active){
  if(t-view.start>max(180.,cfg.Delay+cfg.Shells*double(cfg.IntervalMax)+60.))abortMission("mission watchdog");
  else barrage(p,t);
 }
 if(!own.active&&!strike.active&&(hadStrike||view.returnAt))releaseSessionData();
 // Submit the opening menu before the first WAV lookup and device open.
 const bool opening=firstHud&&own.active&&cfg.HUD&&sortie.menu;
 if(cfg.Voice&&!opening)radio.tick(t);
 if(cfg.HUD&&!raven.running()){
  if(firstHud)step("BEFORE HUD");
  hud.paint(t,valid,mark,testMode);
  if(firstHud)step("AFTER HUD");
  firstHud=false;
 }
 if(cfg.Voice&&opening)radio.tick(t);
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
// F4SE 0.7.9 PluginAPI.h Task v2, GameThreads.h ITaskDelegate.
// Never schedule recursively or advance the WFS state machine from this callback.
void enqueueVisibility518();
struct WristQueue516 {
 virtual ~WristQueue516()=default;
 virtual void Run(){
  if(GetCurrentThreadId()!=gameThread)return;
  rc::gameFrame();terminal::session.queue516();
 }
};
struct Tasks516 {
 U version;void (*add)(WristQueue516*);void (*ui)(WristQueue516*);void (*permanent)(WristQueue516*);
};
bool wristQueue516{};
// F4SE deletes one-shot delegates after processing its UI event queue.
// This is a second inspection point, not a renderer hook. Never touch Ni objects
// on another thread or hand a pointer to a subsequent session.
Tasks516* visibilityTasks518{};
std::atomic<bool> queued518{};
struct UiSample518 final:WristQueue516 {
 U token518{};
 void Run()override{
  queued518.store(false);
  if(GetCurrentThreadId()!=gameThread||token518!=sessionId.load())return;
  auto& call518=terminal::session;
  if(call518.id==token518&&call518.active516&&call518.native&&!call518.inUpdate516&&
     call518.mask517.pending&&call518.usable()&&call518.liveRoot()&&foreground()){
   ++call518.ui521;call518.inUpdate516=true;
   call518.transition518(now(),"UIEvent");
   call518.inUpdate516=false;
  }
 }
};
void enqueueVisibility518(){
 if(!visibilityTasks518||!visibilityTasks518->ui||!terminal::session.mask517.pending||
    queued518.exchange(true))return;
 auto* task518=new(std::nothrow) UiSample518;
 if(!task518){queued518.store(false);return;}
 task518->token518=sessionId.load();visibilityTasks518->ui(task518);
}
struct Frame{
 double last{},lastReport{};
 void pump(){
  static bool running=false;
  if(running||GetCurrentThreadId()!=gameThread)return;
  double t=now();
  if(t-last<.004)return;
  if(stats41::enabled&&last)stats41::series[stats41::FrameGap].push((t-last)*1000);
  rc::sample(t,last);last=t;running=true;
  __try{
   applyLifecycle();
   if(!ready&&own.verifyUntil)own.verifyReturn();
   if(radio.closing)radio.close();
   for(auto ch:{&gunship::track,&effects,&engineSound,&gunSound})if(ch->wave&&(ch->closing||(ch->header.dwFlags&WHDR_DONE)))ch->close();
   if(!ready)standalone::hide();
   if(!ready&&phase==Phase::Idle&&!own.active&&!own.locked&&!own.slow&&!own.cam&&!keys.mouse&&!pending.p&&!strike.active&&!battery.running()&&!terminal::session.busy()&&!terminal::sound.channel.wave){
    running=false;return;
   }
   if(cfg.Enabled&&cfg.VerboseLogging&&t>=lastReport){
    record("06 heartbeat timer ready=%d active=%d pendingTask=%d F4SETasks=%d",int(ready.load()),own.active,pending.p!=0,wristQueue516);
    trigger.report("heartbeat",t,true);
    lastReport=t+15;
   }
   if(terminal::opt.perf)gs.Profile=1;
   stats41::window(t,raven.combat()?1:raven.running()?2:0);
   double tickStart=stats41::enabled?now():0;
   tick();
   if(rc::enabled&&t<=rc::until)rc::span("update",t,now());
   if(tickStart)stats41::series[stats41::Tick].push((now()-tickStart)*1000);
   if(ready){
    auto snapshot=saveSnapshot.load();
    if(standalone::saveDue(t)||progress.charges!=snapshot.charges||progress.until>t||snapshot.cooldown>0||strike.active||raven.running()||gunSnapshot.load().cooldown>0)publishSave();
   }
  }__except(faultReport(GetExceptionInformation())){standalone::recover();}
  running=false;
 }
} frame;
void CALLBACK fallback(HWND,UINT,UINT_PTR,DWORD){
 static bool seen=false;
 if(!seen){seen=true;record("06 main thread timer dispatch");}
 // A long WM_TIMER handler must not consume the next timer message as
 // another animation sample before the engine can run a game update.
 static double completed521{};
 double dispatch521=now();
 if(!terminal::Session::dispatch521(dispatch521,frame.last,completed521))return;
 frame.pump();
 if(terminal::session.visual519&&terminal::session.active516){
  enqueueVisibility518();
  completed521=now();
 }
}
static uint64_t submitLocal(U type,uint64_t id) noexcept{
 if(manual510::enabled||!settings||!ready||GetCurrentThreadId()!=gameThread)return 0;
 if(!ticket::localSelector()||!id||type>2)return 0;
 rc::Scope reservationRC("local_reservation");
 if(rc::enabled)record("[RC1] selection=%u token=%llu flags=%llu",type,id,ticket::flags);
 if(ticket::token==id&&ticket::kind==type)return 1;
 if(ticket::token||quick::queued||terminal::session.busy()||phase!=Phase::Idle||own.active||own.cam||own.slow||own.locked||strike.active||pending.p||battery.running()||raven.running()){
  record("[WFS_REQUEST] Rejected busy request=%llu prior=%llu queued=%d terminal=%d phase=%d camera=%d locked=%d slow=%d delivery=%d pending=%d battery=%d gunship=%d",id,ticket::token,quick::queued,terminal::session.busy(),int(phase),own.cam!=0,own.locked,own.slow,strike.active,pending.p!=0,battery.running(),raven.running());return 2;
 }
 if(!cfg.Master||!cfg.Overlay||!cfg.HUD||!cfg.prisma||dead||trigger.blocked||!foreground()||(type==1&&!cfg.Air)||(type==2&&!gs.Enable)){
  record("[WFS_REQUEST] Rejected disabled/dead=%d blocked=%d foreground=%d",int(dead.load()),trigger.blocked,foreground());return 3;
 }
 auto p=player();
 call501.playerOK=accessible(p,0x140)?1:0;
 if(call501.playerOK&&accessible(mem<P>(p,0xb8),0xd8))call501.outside=exterior(mem<P>(p,0xb8))?1:0;
 if(auto reason=contextError(p,camera(),ptr(0x30e8930))){record("[WFS_REQUEST] Rejected %s",reason);call501.log("Idle","Context",reason);return call501.outside==0?8:4;}
 int cd=standalone::local?standalone::bank.wait(type,now()):type==2?raven.wait(now()):int(ceil(progress.until-now()));
 if(cd>0){record("[WFS_REQUEST] Rejected id=%llu type=%u cooldown=%d",id,type,cd);return 256+min(cd,65535);}
 ticket::refresh();
 if(!ticket::localSelector()||!ticket::has(type)||!standalone::provider(6,type,id)){record("[WFS_REQUEST] Rejected reservation flags=%llu",ticket::flags);return 0;}
 ticket::kind=type;ticket::token=id;ticket::started=false;
 quick::commit=int(type);quick::queued=true;
 record("[WFS_LOCAL] Accepted type=%u request=%llu",type,id);
 record("[WFS_REQUEST] local request accepted kind=%u id=%llu",type,id);
 return 1;
}
extern "C" {
__declspec(dllexport) constinit Metadata F4SEPlugin_Version{1,0x05000102,"WastelandFireSupport","WFS"};
__declspec(dllexport) bool F4SEPlugin_Load(const API* a){
 if(!a)return false;
 wchar_t docs[MAX_PATH]{};
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,0,docs))||wcslen(docs)>MAX_PATH-64)return false;
 swprintf_s(logPath,L"%ls\\My Games\\Fallout4\\F4SE\\WastelandFireSupport.log",docs);
 record("01 WFS 5.0.1 Hotfix PDA-R3 Tactical Terminal runtime=%08X expected=%08X editor=%u f4se=%08X",a->runtime,runtime,a->editor,a->se);
 if(a->editor||a->runtime!=runtime||!a->query||!a->handle){record("01 unsupported runtime or incomplete F4SE interface");return false;}
 static Config conf;settings=&conf;
 recovery4::scenario=int(GetPrivateProfileIntA("Core","Test",0,".\\Data\\F4SE\\Plugins\\WFS_RC4.ini"));
 if(recovery4::scenario<1||recovery4::scenario>5)recovery4::scenario=0;
 rc::enabled=terminal::opt.perf;
 record("[RC1] diagnostics=%d",rc::enabled);
 preview513.releaseOnly524=Config::debugFlag("HoldOnH","RenderProbe","false");
 preview513.enabled=preview513.releaseOnly524&&!Config::debugFlag("EnableSupport","RenderProbe","false");
 record("[WFS][ROUTE] independentPreview=%d",preview513.enabled);
 if(!bind("Data/F4SE/Plugins/version-1-11-240-0.bin")){record("database mismatch");return false;}
 static UINT_PTR timer{};if(timer)return true;
#ifndef WFS_TEST
 rotors::prepare();
#endif
 auto msg=(Messages*)a->query(1);auto s=(Serial*)a->query(4);
 if(!msg||!msg->listen||!s||!s->version){
  record("02 invalid interfaces msg=%p serial=%p",(void*)msg,(void*)s);return false;
 }
 timer=SetTimer(nullptr,0,16,fallback);
 if(!timer){record("03 timer registration error=%lu",GetLastError());return false;}
 U h=a->handle();if(!msg->listen(h,"F4SE",message)){KillTimer(nullptr,timer);timer=0;record("02 listener rejected handle=%u",h);return false;}
 s->id(h,uid);s->revert(h,revert);s->save(h,save);s->load(h,load);
 gameThread=GetCurrentThreadId();
#ifndef WFS_TEST
 auto* tasks516=static_cast<Tasks516*>(a->query(5));
 if(tasks516&&tasks516->version>=2&&tasks516->permanent){
  static WristQueue516 wrist516;
  tasks516->permanent(&wrist516);wristQueue516=true;visibilityTasks518=tasks516;
 }
#endif
 record("[WFS][WRIST] F4SE queue registered=%d",wristQueue516);
 record("[WFS][MANUAL] active=%d grant=%d compare=%d",manual510::enabled,manual510::grant,manual510::compare);
 record("[WFS][INPUT] Ctrl tests VK=%d,%d,%d,%d,%d confirm=%d recovery=%d",terminal::opt.testKeys[0],terminal::opt.testKeys[1],terminal::opt.testKeys[2],terminal::opt.testKeys[3],terminal::opt.testKeys[4],terminal::opt.testKeys[5],cfg.RecoveryKey);
 record("[WFS][TERMINAL] dedicated=%d debug=%d timeControl=%d",terminal::opt.dedicated,terminal::opt.tests,cfg.TimeScale);
 record("02 WFS 5.0.1 Hotfix PDA-R3 Tactical Terminal runtime=%08X f4se=%08X base=%p diag=%d camera=%d time=%d input=%d voice=%d hud=%d mouse=%d ray=%d",a->runtime,a->se,(void*)base,cfg.Diagnostics,cfg.Camera,cfg.TimeScale,cfg.InputBlock,cfg.Voice,cfg.HUD,cfg.Mouse,cfg.Raycast);

 record("03 input polling registered wristTask=%d timer=%llu error=%lu H=%d ping=%d camera=%d target=%d add=%d recovery=%d debug=%d dry=%d",wristQueue516,timer,timer?0:GetLastError(),cfg.RequestKey,cfg.PingKey,cfg.PreviewKey,cfg.TargetKey,cfg.ChargeKey,cfg.RecoveryKey,cfg.Enabled,cfg.DryRun);
 return true;
}
}
