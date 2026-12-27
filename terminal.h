#pragma once
#include "Math.hpp"
#include "Foley3.h"
namespace terminal {
#include "Projection.inc"
#include "gesture.h"
bool pipMenu(){
#ifdef WFS_TEST
 return false;
#else
 static P key{};
 P u=ptr(0x30e8930);
 if(!u)return true;
 if(!key)call<P>(0x167c1e0,&key,"PipboyMenu");
 return !key||call<bool>(0x1a80320,u,&key);
#endif
}
struct Options {
 using C=Config;
 bool equipmentFree=C::debugFlag("EquipmentFree","RenderProbe","true");
 bool enabled=C::debugFlag("EnableTerminal","Terminal"),

 outro=C::debugFlag("EnableReturnAnimation","Terminal"),
 signal=C::debugFlag("EnableSignalTransition","SignalEffects"),noise=C::debugFlag("EnableStaticNoise","SignalEffects"),
 lines=C::debugFlag("EnableScanlines","SignalEffects"),rgb=C::debugFlag("EnableRGBShift","SignalEffects"),
 reduced=C::debugFlag("ReducedFlashMode","SignalEffects","false"),
 audio=C::debugFlag("EnableTerminalAudio","Audio"),click=C::debugFlag("EnableDialSound","Audio"),
 confirm=C::debugFlag("EnableConfirmationSound","Audio"),hiss=C::debugFlag("EnableRadioNoise","Audio"),
 debug=C::debugFlag("EnableAnimationLog","Diagnostics","false"),
 perf=C::debugFlag("EnablePerformanceLog","Diagnostics","false");
 bool chord=false;
 bool dedicated=C::debugFlag("UseDedicatedWeapon","Terminal"),effects=C::debugFlag("EnableScreenEffects","Terminal"),
 legacy=C::debugFlag("AllowLegacyFallback","Safety"),tests=C::debugFlag("EnableDebugMode","Debug","false");
 bool functionKeys=C::debugFlag("EnableFunctionTestKeys","Debug","false");
 int testKeys[6]={int(C::read("EquipTestKey",97,0,254,"Debug")),int(C::read("ModelTestKey",98,0,254,"Debug")),int(C::read("HoldTestKey",99,0,254,"Debug")),int(C::read("AnimationTestKey",100,0,254,"Debug")),int(C::read("IntegrationTestKey",101,0,254,"Debug")),int(C::read("ConfirmVisibleKey",103,0,254,"Debug"))};
 double back=C::read("TargetOutroDuration",.75,.5,1,"Terminal"),
 duration=C::read("SignalDuration",.28,.2,.35,"SignalEffects"),strength=C::read("SignalIntensity",.75,0,1,"SignalEffects"),
 volume=C::read("TerminalVolume",.8,0,1,"Audio"),staticVol=C::read("RadioNoiseVolume",.65,0,1,"Audio");
 int padMode(){
  if(!enabled)return 3;
  if(cfg.terminalMode)return cfg.terminalMode;
  char value[32]{};
  GetPrivateProfileStringA("Terminal","TerminalMode","Auto",value,sizeof value,".\\Data\\F4SE\\Plugins\\WastelandFireSupport.ini");
  return !_stricmp(value,"Legacy")?3:!_stricmp(value,"Signal")?2:1;
 }
} opt;
struct Clock {
 enum Stage {Waiting,Draw,Link,Wipe,Authorize,Static,Feed,Return,Done};
};
#include "probe501.h"
#include "adjust505.h"
#include "field502.h"
foley3::Bank<4> fx3;
struct Sound {
 Radio channel;
 vector<short> samplesRC[8];
 bool drainRC(bool interrupt){
  auto& h=channel.header;
  if(!channel.wave)return true;
  if(h.dwFlags&WHDR_INQUEUE){
   if(!interrupt)return false;
   if(waveOutReset(channel.wave)!=MMSYSERR_NOERROR)return false;
  }
  if((h.dwFlags&WHDR_PREPARED)&&waveOutUnprepareHeader(channel.wave,&h,sizeof h)!=MMSYSERR_NOERROR)return false;
  h={};return true;
 }
 void poll(){
  if(channel.closing)channel.close();
  else if(channel.wave&&(channel.header.dwFlags&WHDR_DONE))drainRC(false);
 }
 void prepareRC(int cue){
  if(!samplesRC[cue].empty())return;
  rc::Scope timingRC("cue_synthesis");
  int n=int(24000*(cue==5?opt.duration:cue==1?.14:cue==7?.049:.09));
  auto& pcm=samplesRC[cue];pcm.resize(n);U seed=521;double lp=0;
  for(int i=0;i<n;++i){
   double x=double(i)/n,t=i/24000.;
   seed=1664525*seed+1013904223;double r=(seed>>8)/8388608.-1;
   lp+=.31*(r-lp);
   double y=cue==7?(.48*sin(13823*t)+.28*sin(23562*t)+.22*r)*exp(-6*x):cue==5?(r-lp)*sin(x*3.14159)*opt.staticVol:
    cue<=2?(lp+sin(t*(cue==1?1300:3300))*.36)*exp(-14*fmod(x,cue==1?.55:.33)):
    sin(t*(cue==3?4800:cue==4?7900:cue==6?6500:3700))*sin(x*3.14159)*.38;
   pcm[i]=short(clamp(y,-1.,1.)*9600*opt.volume);
  }
 }
 void openRC(){
  if(channel.wave||!opt.audio||!standalone::opt.sound||!opt.volume)return;
  rc::Scope timingRC("cue_open");
  WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,24000,48000,2,16,0};
  if(waveOutOpen(&channel.wave,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)){channel.wave=nullptr;record("[AUDIO] terminal open failed");return;}
 }
 void play(int cue){
  if(cue<0||cue>=8)return;
  if(!opt.audio||!standalone::opt.sound||!opt.volume||(cue==2&&!opt.click)||((cue==4||cue==7)&&!opt.confirm)||(cue==5&&!opt.hiss))return;
  rc::Scope timingRC("cue_play");
  if(channel.closing||!drainRC(true))return;
  prepareRC(cue);openRC();if(!channel.wave)return;
  auto& pcm=samplesRC[cue];auto n=DWORD(pcm.size());
  auto& h=channel.header;h={};h.lpData=(char*)pcm.data();h.dwBufferLength=n*2;
  if(waveOutPrepareHeader(channel.wave,&h,sizeof h)||waveOutWrite(channel.wave,&h,sizeof h)){record("[AUDIO] cue failed %d",cue);channel.close();}
 }
} sound;
struct View {
 PRISMA_UI_API::IVPrismaUI1* api{};
 PrismaView handle{};
 inline static atomic<PrismaView> dom{};
 inline static atomic<U> ack{},expected{},peak{};
 static void ready(PrismaView h){dom=h;}
 static void painted(const char* s){
  if(!s)return;
  char* suffix{};U k=U(strtoul(s,&suffix,10));
  if(k&&expected.load()==k){ack=k;if(!strcmp(suffix,"/peak"))peak=k;}
 }
 bool open(){
  if(handle&&(!api||!api->IsValid(handle))){handle=0;dom=0;}
  if(!handle){
   rc::Scope initViewRC("prisma_create");
   api=PRISMA_UI_API::RequestPluginAPI<PRISMA_UI_API::IVPrismaUI1>();
   if(!api)return false;
   handle=api->CreateView("WastelandFireSupport/terminal.html",ready);
   if(!handle)return false;
   api->RegisterJSListener(handle,"wfsPainted",painted);
   api->RegisterJSListener(handle,"wfsAdjust",Adjustment::receive);
   api->SetOrder(handle,120);
  }
  return true;
 }
 bool valid()const{return handle&&dom.load()==handle&&api&&api->IsValid(handle);}
 void hide(){
  expected=0;ack=0;peak=0;
  if(valid()){api->InteropCall(handle,"wfsProbe","");api->InteropCall(handle,"wfsTerminal","");api->Hide(handle);}
 }
} ui;
enum class Result {Wait,Enter,Cancel,TestDone};
#include "equipment507.h"
#include "inventory509.h"
#include "render511.h"
#include "motion512.h"
#include "pose514.h"
#include "armMask517.h"
// Only detached scalar data and PCM survive loads. Never store actor/mesh pointers here.
struct PreparationsRC {
 Motion512 motion{};
 bool configured{};
 int step{};
 double due{};
 void idle(double t){
#ifndef WFS_TEST
  if(!opt.equipmentFree||t<due)return;
  if(step>=12){
   if(!rc::loading&&size_t(step-12)<size(rc::assets)){rc::preload(size_t(step-12));++step;}
   due=t+.12;return;
  }
  if(!step){due=t+.5;++step;return;}
  due=t+.12;
  rc::Scope prepRC("prepare_idle");
  int part=step++;
  if(part==1){configured=motion.init();return;}
  if(part==2){if(cfg.prisma&&opt.signal&&!ui.handle)ui.open();return;}
  if(part==3){if(opt.audio&&standalone::opt.sound)sound.openRC();return;}
  if(part<=10){if(opt.audio&&standalone::opt.sound)sound.prepareRC(part-3);return;}
  PropChannel probeRC;probeRC.bind(true); // primes validated form indices only
#else
  (void)t;
#endif
 }
} prepRC1;
struct Session {
 Render511 render;
 Pose514 pose514;
 ArmMask517 mask517;
 bool localPreview513{};
 Ownership input;
 bool toggleOff{},fieldPreview{};
#ifdef WFS_TEST
FieldRig rig;
bool field{};
 const char* rigFailure{};
 void isolateModel(const char* why){
  rigFailure=why;
  flow.test=5;flow.dial=flow.swipe=flow.signal=false;
  record("[FIELD] pose rejected=%s model-only inspection, camera blocked",why);
 }
// Included inside Session. No world placement or left arm transforms.
struct ConfirmEdge {
 bool last=true;
 bool sample(bool down,bool eligible){
  bool hit=eligible&&down&&!last;last=down;return hit;
 }
} confirm;
struct Shell {
 static constexpr const char* names[]={
#include "padShapes.inc"
 };
 static constexpr const char* groups[]={"WFS_PDA_Root","WFS_PDA_Dial","WFS_PDA_Screen","WFS_Authorized"};
 FieldRig::Joint original[std::size(names)]{},added[4]{};
 bool active{},display{},authorized{};
 bool bind(P fp){
  static P meshKeys[std::size(names)]{},extra[4]{};
  P anchor=Arm::locate(fp,1);
  if(!anchor){record("[PAD] missing PipboyRoot");return false;}
  for(size_t i=0;i<std::size(names);++i){
   if(!original[i].bind(fp,names[i],meshKeys[i])||!Arm::under(original[i].node,anchor)){
    record("[PAD] missing native mesh %s",names[i]);return false;
   }
  }
  for(int i=0;i<4;i++){
   if(!added[i].bind(fp,groups[i],extra[i])||!Arm::under(added[i].node,anchor)||!(mem<U>(added[i].node,0x108)&1)){
    record("[PAD] missing or already visible group %s",groups[i]);return false;
   }
  }
  for(auto& j:original)j.hide();
  for(int i=0;i<2;i++)mem<U>(added[i].node,0x108)&=~1u;
  active=true;return true;
 }
 bool valid(P fp)const{
  for(auto& j:original)if(!j.valid(fp)||!(mem<U>(j.node,0x108)&1))return false;
  for(int i=0;i<4;i++){
   bool visible=i<2||(i==2?display&&!authorized:authorized);
   if(!added[i].valid(fp)||bool(mem<U>(added[i].node,0x108)&1)==visible)return false;
  }
  return true;
 }
 void lcdMode(bool approve){
  display=true;authorized=approve;
  mem<U>(added[2].node,0x108)|=1u;
  mem<U>(added[approve?3:2].node,0x108)&=~1u;
 }
 void restore(P fp){
  if(!active)return;
  int lost=0;
  for(auto& j:added){
   if(j.valid(fp))mem<U>(j.node,0x108)|=1u;
   else ++lost;
  }
  for(auto& j:original){
   if(j.hidden&&!j.valid(fp))++lost;
   j.undo(fp,true);
  }
  record("[PAD] restore invalidPaths=%d",lost);active=false;
 }
} shell;
#endif
 U id{},packets{};
 double started{},sendAt{},until{},visibleAt{};
 int level=4,stage=-1,kind{};
 bool tracked{},observed{},paint{},cameraOK{},returning{},pad{};
 P actor{},cell{},root{};
 U weapon{};
 Flow flow;
 Evidence eye;
 Gesture::Part gun;
 bool native{},uiShown{};
 double reportAt{},lastTick{},lostAt{};
 P initialState{};
 const char* problem{};
 bool usable()const{
  return actor&&player()==actor&&accessible(actor,0xb80)&&mem<P>(actor,0xb8)==cell&&
   ((mem<U>(actor,0x130)>>17)&15)==0&&ready&&!dead;
 }
#include "dedicated507.inc"
 void show(int s,double t,double padProgress=0){
  if(!ui.valid())return;
  bool change=s!=stage;
  if(!change&&t<sendAt)return;
  if(!change&&!tracked&&s==Clock::Authorize)return;
  sendAt=t+(tracked?1./60:.045);
  if(change){
   stage=s;
   if(opt.debug)record("[TERMINAL] stage=%d elapsed=%.3f track=%d hand=%.2f",s,t-started,tracked,tracker.handX);
   if(s==Clock::Static&&visual519){foleyOnce3(8,2.10);}
   else if(s==Clock::Draw||s==Clock::Link||s==Clock::Authorize||s==Clock::Static||s==Clock::Return)sound.play(s);
   
   if(s==Clock::Feed)sound.play(6);
  }
  char data[512];
  bool low=cfg.reducedFlash<0?opt.reduced:cfg.reducedFlash!=0;
  auto& q=tracker.q;
  sprintf_s(data,"%u %d %d %d %.4f %.4f %d %d %d %d %.4f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.3f %d",
   id,s,kind,tracked,padProgress,opt.signal?opt.strength:0.,opt.noise,opt.lines,opt.rgb,low,tracker.handX,
   q[0].x,q[0].y,q[1].x,q[1].y,q[2].x,q[2].y,q[3].x,q[3].y,opt.duration,0);
  rc::Scope jsRC("prisma_send");
  ui.api->InteropCall(ui.handle,"wfsTerminal",data);++packets;
 }
 void entered(double t){
  if(!id)return;
  cameraOK=own.active&&own.cam&&camera()==own.cam&&mem<P>(own.cam,0x28)==own.freeState;
  record("[WFS][SUPPORT] camera=%s",cameraOK?"VERIFIED":"FAILED");
  record("[CAMERA] verifiedFree=%d level=%d JS=%d intro=%.3f",cameraOK,level,paint,t-started);
  if(level<4&&cameraOK&&paint&&opt.signal){show(Clock::Feed,t);until=t+opt.duration*.38;}
  else if(level<4)ui.hide();
 }
 void coverReturn(double t,double remaining){
  if(!id||level==4||!cameraOK||!opt.outro||!opt.signal||!ui.valid()||remaining>opt.duration*.62)return;
  if(stage!=Clock::Static)ui.api->Show(ui.handle);
  show(Clock::Static,t,clamp(.62-remaining/opt.duration,0.,.62));
 }
 void finish(const char* reason,bool normal){
  if(!id)return;
  if(!normal)fx3.drain(true);
  if(returning){ui.hide();until=0;returning=false;id=0;sound.channel.clear();return;}
  native=false;
  if(link.sent&&!restoring)requestReturn(now());
  release();finish524();sound.channel.clear();
  record("[SESSION] id=%u end=%s choice=%d level=%d equip=%d idleAccepted=%d frame=%d events=%X camera=%d restorePending=%d elapsed=%.3f",id,reason,sortie.choice,level,equipped,animRequest,visualFrame,events,cameraOK,restoring,now()-started);
  if(opt.perf&&count)record("[WFS][PERFORMANCE] ticks=%u meanUs=%.2f peakUs=%.2f privateBefore=%zu privateAfter=%zu",count,cost/count,maxCost,baseMemory,stats41::bytes());
  if(problem&&foreground())notify(problem);
  if(normal&&cameraOK&&level<4&&flow.signal&&opt.outro&&ui.valid()&&!own.cam&&foreground()){
   returning=true;ui.api->Show(ui.handle);until=now()+opt.back;show(Clock::Return,now());return;
  }
  if(level<4)ui.hide();
  id=0;until=0;returning=false;
 }
 void poll(double t){
  sound.poll();
  if(!ready||dead)fx3.drain(true);
  else if(opt.audio&&standalone::opt.sound&&!busy()){
   fx3.warm(0,10,[](const char* msg3){record("%s",msg3);},float(opt.volume));
  }
  if(restoring&&!pending.p&&t>=retryAt){
   retryAt=t+.10;
   if(ready&&actor==player()&&accessible(actor,0xb80)&&restored())restoring=false;
   else if(t-endAt>5.||!ready||dead){record("[WFS][RESTORE] UNKNOWN deferred to quest watchdog");restoring=false;}
  }
  if(input.locked&&!pending.p)input.restore();
  poll524(t);
  if(!until)return;
  if(t>=until||!ready||dead||!foreground()||!ui.valid()||ui.api->HasAnyActiveFocus()||
     (returning&&(player()!=actor||!accessible(actor,0xc0)||mem<P>(actor,0xb8)!=cell))){
   ui.hide();until=0;
   if(returning){returning=false;id=0;sound.channel.clear();}
  }
 }
} session;
}

