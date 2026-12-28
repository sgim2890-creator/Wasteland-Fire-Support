#pragma once
#include <windows.h>
#include <shlobj.h>
#include <dinput.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <random>
using U=uint32_t;
using P=uintptr_t;

using namespace std;
struct V{float x{},y{},z{};};
float dist(V a,V b){return hypot(a.x-b.x,a.y-b.y,a.z-b.z);}
#ifdef WFS_TEST
double testOffset{};
bool testWaveOut{};
double now(){return GetTickCount64()/1000.+testOffset;}
#else
double now(){
 static const double inv=[](){LARGE_INTEGER f;QueryPerformanceFrequency(&f);return 1./double(f.QuadPart);}();
 LARGE_INTEGER q;QueryPerformanceCounter(&q);return double(q.QuadPart)*inv;
}
#endif
#include "Standalone.h"
#include "Reservation.h"
struct Config{
 int terminalMode=0, reducedFlash=-1;

 static bool debugFlag(const char* key,const char* section="Debug",const char* fallback="true"){
  char value[32]{};
  GetPrivateProfileStringA(section,key,fallback,value,sizeof value,".\\Data\\F4SE\\Plugins\\WastelandFireSupport.ini");
  return !_stricmp(value,"true")||!strcmp(value,"1");
 }
 bool linked=false;
 int exitKey='Y',confirmKey=VK_RETURN,damage=200;
 float supportDelay=0,fx=1;
 bool prisma=debugFlag("Enabled","PrismaHUD"),scan=debugFlag("Enabled","Scan"),scanAudio=debugFlag("Audio","Scan");
 int scanKey=int(read("Key",82,3,254,"Scan"));
 double scanRadius=read("RadiusMeters",50,1,150,"Scan"),scanHold=read("DurationSeconds",10,1,60,"Scan"),
   scanDelay=read("CooldownSeconds",5,1,60,"Scan"),pulse=read("PulseSeconds",1.2,.25,3,"Scan");
 double hudPeriod=1/read("RefreshHz",30,10,60,"PrismaHUD");
 bool Enabled=debugFlag("Enabled"),VerboseLogging=debugFlag("VerboseLogging"),ShowNotifications=debugFlag("ShowNotifications");
 bool BypassKillRequirement=debugFlag("BypassKillRequirement"),BypassCooldown=debugFlag("BypassCooldown"),UnlimitedSupport=debugFlag("UnlimitedSupport");
 static double read(const char* k,double d,double lo,double hi,const char* section="WFS"){
  char s[80]{};
  GetPrivateProfileStringA(section,k,"",s,sizeof s,".\\Data\\F4SE\\Plugins\\WastelandFireSupport.ini");
  char* e; double v=strtod(s,&e);
  return *s&&!*e&&isfinite(v)?clamp(v,lo,hi):d;
 }
#define SET(n,d,l,h) float n=float(read(#n,d,l,h))
#define INTSET(n,d,l,h) int n=int(read(#n,d,l,h))
 INTSET(RequestKey,72,1,254); INTSET(PreviewKey,104,1,254); INTSET(RecoveryKey,35,1,254);
 INTSET(PingKey,118,1,254); INTSET(TargetKey,105,1,254); INTSET(ChargeKey,107,1,254);
 INTSET(DryRun,0,0,1); INTSET(Kills,8,1,999);
 SET(WindowSeconds,180,1,86400); INTSET(MaxCharges,3,1,99); SET(Cooldown,30,0,3600);
 INTSET(ResetOnDeath,1,0,1); SET(UnitsPerMeter,70,40,100);
 SET(Minimum,20,10,180); SET(Maximum,180,Minimum,300); SET(Altitude,50,Minimum,Maximum);
 SET(Speed,35,1,200); SET(Boost,2.5,1,6); SET(MouseMeters,.07,0,1);
 SET(WheelMeters,8,1,50); SET(Ascent,.6,.1,5); SET(Timeout,60,6,120); SET(Slow,.1,.05,1);
 SET(NoHitTimeout,8,.25,10); float angle=float(read("DownwardAngleDegrees",80,5,89,"Camera"));
 bool hold95=debugFlag("HoldAt95Percent","Camera","false");
 bool holdTop=debugFlag("SkipTacticalViewEnter","Camera","false");
 bool post=debugFlag("EnablePostProcessing","Camera","false");
 bool fade=debugFlag("EnableScreenFade","Camera","false");
 bool effects=debugFlag("EnableCameraEffects","Camera","false");
 INTSET(Shells,8,1,64); SET(Delay,5,1,60); SET(IntervalMin,.35,.1,5); SET(IntervalMax,.65,IntervalMin,8);
 SET(Radius,15,0,100); INTSET(PlayerDamage,0,0,1); INTSET(FriendlyDamage,0,0,1); SET(SafetyMargin,4,0,50);
 SET(Volume,.8,0,1); INTSET(Subtitles,1,0,1); INTSET(Overlay,1,0,1); INTSET(Debug,1,0,1);
 INTSET(Diagnostics,0,0,1); INTSET(Camera,1,0,1); INTSET(TimeScale,1,0,1);
 INTSET(InputBlock,1,0,1); INTSET(Voice,1,0,1); INTSET(HUD,1,0,1);
 INTSET(Mouse,1,0,1); INTSET(Raycast,1,0,1);
 bool spectate=debugFlag("Enabled","Spectator");
 bool RestoreTimeScaleOnConfirm=debugFlag("RestoreTimeScaleOnConfirm","Spectator");
 bool AllowCameraMovement=debugFlag("AllowCameraMovement","Spectator");
 bool AllowCameraZoom=debugFlag("AllowCameraZoom","Spectator");
 bool AllowEarlyExit=debugFlag("AllowEarlyExit","Spectator");
 bool AutoReturn=debugFlag("AutoReturn","Spectator");
 double ReturnDelayAfterLastImpact=read("ReturnDelayAfterLastImpact",2.5,0,180,"Spectator");
 double MaximumSpectatorTime=read("MaximumSpectatorTime",30.0,1,180,"Spectator");
 bool EnableImpactShake=debugFlag("EnableImpactShake","Spectator");
 double ImpactShakeStrength=read("ImpactShakeStrength",0.3,0,3,"Spectator");
 bool ShowTargetMarker=debugFlag("ShowTargetMarker","Spectator");
 bool ShowCountdown=debugFlag("ShowCountdown","Spectator");
 bool AllowTargetNearAllies=debugFlag("AllowTargetNearAllies","FriendlyFire");
 bool AllowTargetNearCompanions=debugFlag("AllowTargetNearCompanions","FriendlyFire");
 bool WarnFriendlyNearby=debugFlag("WarnFriendlyNearby","FriendlyFire");
 bool radioVoice=debugFlag("EnableRadioVoice","Audio");
 double voiceGap=read("VoiceGapSeconds",.2,0,5,"Audio");
 Config(){if(!Diagnostics)Camera=InputBlock=TimeScale=Voice=HUD=Mouse=Raycast=1;
  if(!debugFlag("Enabled","TimeControl"))TimeScale=0;
  Slow=float(read("TargetingTimeScale",Slow,.01,1,"TimeControl"));
  RestoreTimeScaleOnConfirm=debugFlag("RestoreOnTargetConfirmation","TimeControl",RestoreTimeScaleOnConfirm?"true":"false");
  if(!debugFlag("Enabled","Audio"))Voice=0;
  Volume=float(read("Volume",Volume,0,1,"Audio"));fx=Volume;
  Maximum=max(Maximum,Minimum);
  Altitude=float(read("HeightMeters",Altitude,10,Maximum,"Camera"));Minimum=min(Minimum,Altitude);
  Ascent=float(read("TransitionTime",Ascent,.1,5,"Camera"));IntervalMax=max(IntervalMin,IntervalMax);}
 INTSET(Master,1,0,1);
 INTSET(DefaultSupport,0,0,2);
 INTSET(Remember,1,0,1);
 INTSET(Cinema,1,0,1);
 INTSET(Follow,1,0,1);
 INTSET(Overview,1,0,1);
 INTSET(ImpactSlowMs,300,0,700);
 INTSET(GapMs,1150,500,4000);
 INTSET(Flash,35,0,80);
 INTSET(Zoom,10,0,24);
 INTSET(Air,1,0,1);
 INTSET(Ships,3,1,3);
 INTSET(Velocity,30,10,80);
 INTSET(FlightHeight,32,18,100);
 INTSET(Spacing,25,22,60);
 INTSET(Width,16,5,40);
 INTSET(Length,55,20,140);
 INTSET(GunDamage,240,0,1000);
 INTSET(Quality,1,0,3);
 INTSET(Tracers,3,0,6);
 INTSET(Dust,4,0,10);
 INTSET(EngineVolume,55,0,100);
 INTSET(Ring,0,0,1);
 INTSET(Telemetry,0,0,1);
 SET(FallSeconds,2.2,.6,6); SET(FallHeight,95,25,180); SET(Pullback,.75,.25,3); SET(Margin,1.22,1,2); SET(Ingress,80,30,160); SET(Egress,85,30,160); SET(BlastScale,1,0,3);
 float VerticalTolerance=float(read("VerticalTolerance",12,2,50,"World"));
 bool DirectFallback=debugFlag("DirectFallback","World","false");
 float GunMargin=float(read("GunMargin",.5,0,10,"World"));
 bool Improved=debugFlag("Improved","AirCamera");
 float PanSpeed=float(read("PanSpeed",30,1,150,"AirCamera"));
 float Sensitivity=float(read("Sensitivity",0.042,0.001,1,"AirCamera"));
 float PanDegrees=float(read("PanDegrees",55,5,160,"AirCamera"));
 float TacticalHeight=float(read("TacticalHeight",76,20,175,"AirCamera"));
 float ZoomStep=float(read("ZoomStep",6,1,20,"AirCamera"));
 float AirDistance=float(read("AirDistance",205,95,420,"AirCamera"));
 float AirMinimum=float(read("AirMinimum",48,30,110,"AirCamera"));
 float AirAngle=float(read("AirAngle",38,30,45,"AirCamera"));
 float AirSide=float(read("AirSide",22,10,45,"AirCamera"));
 bool Rotor=debugFlag("Rotor","AirCamera"),FreeZoom=debugFlag("FreeZoom","AirCamera"),KeepZoom=debugFlag("KeepZoom","AirCamera","0");
 int Rpm=int(read("RotorRPM",180,60,240,"AirCamera"));
 float ZoomLo=float(read("MinRatio",.4,.25,1,"AirCamera")),ZoomHi=float(read("MaxRatio",4,1,5,"AirCamera"));
 float ZoomStepRatio=float(read("ZoomRate",.16,.03,.5,"AirCamera")),ZoomEase=float(read("ZoomEase",.14,.04,.8,"AirCamera"));
 bool PlayerVoice=debugFlag("PlayerVoice","RadioKR"),RadioFilter=debugFlag("RadioFilter","RadioKR");
 int Noise=int(read("Noise",20,0,100,"RadioKR"));
 bool Cannon=read("ExplosiveCannon",1,0,1,"Effects3")!=0;
 float CannonScale=float(read("ExplosionScale",1.2,.25,2.5,"Effects3"));
 float CannonRate=float(read("BurstsPerSecond",7,1,12,"Effects3"));
 float TracerRate=float(read("TracerDensity",1,0,1,"Effects3"));
 float SmokeTime=float(read("SmokeSeconds",.85,0,2,"Effects3"));
 float CannonGain=float(read("ExplosionVolume",.7,0,1,"Effects3"));
 float RocketScale=float(read("MissileScale",3,1,6,"Effects3"));
 float AirLift=float(read("AirLift",0,-8,60,"AirCamera"));
 float AirFov=float(read("AirFov",80,65,95,"AirCamera"));
 float AirSmooth=float(read("AirSmooth",0.35,0.05,2,"AirCamera"));
 float AirTransition=float(read("AirTransition",1.25,0.5,4,"AirCamera"));
 float ObservationStep=float(read("ObservationStep",12,1,45,"AirCamera"));
 float AirShake=float(read("AirShake",0.05,0,0.5,"AirCamera"));
 float BirdYaw=float(read("BirdYaw",90,-180,180,"World"));
 bool DevTests=debugFlag("Enabled","Tests","false");
 array<int,7> testKeys=[]{
  array<int,7> values{};
  for(int i=0;i<7;i++){char key[16];sprintf_s(key,"Test%02d",i+1);values[i]=int(read(key,112+i,3,254,"Tests"));}
  return values;
 }();
#undef SET
#undef INTSET
};
inline Config* settings;
#define cfg (*settings)
constexpr float rad=0.01745329251994f;
bool finiteVec(V v){return isfinite(v.x)&&isfinite(v.y)&&isfinite(v.z);}
float dotV(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
bool unit(V& v){
 float n=sqrt(dotV(v,v));if(!isfinite(n)||n<.5f||n>1.5f)return false;
 v.x/=n;v.y/=n;v.z/=n;return true;
}
bool facesGround(V v){return unit(v)&&v.z<-.04f&&abs(asinf(clamp(-v.z,-1.f,1.f))/rad-cfg.angle)<3.f;}
struct Progress{
 int count{},charges{};
 double last{},until{};
 array<pair<U,double>,256> recent{};
 unsigned cursor{};
 void expire(double t){if(t-last>cfg.WindowSeconds)count=0;}
 bool firstDeath(U id,double t){
  if(!id)return false;
  for(auto& x:recent)if(x.first==id&&t-x.second<60)return false;
  recent[cursor++%recent.size()]={id,t};
  return true;
 }
 bool kill(U id,double t){
  expire(t);
  if(!firstDeath(id,t))return false;
  last=t;
  if(++count>=cfg.Kills){charges=min(charges+1,cfg.MaxCharges);count=0;}
  return true;
 }
 bool available(double t)const{
  if(standalone::local)return true;
  if(ticket::localSelector())return t>=until;
  if(cfg.linked||(cfg.Enabled&&cfg.BypassKillRequirement&&cfg.BypassCooldown))return t>=until;
  return (charges>0||(cfg.Enabled&&cfg.BypassKillRequirement))&&(t>=until||(cfg.Enabled&&cfg.BypassCooldown));
 }
} progress;
struct Observation{
 V anchor{},eye{},start{};
 float dx{},dy{},height{};
 double begin{},last{},good{};
 void init(V a,V s,double t){*this={a,s,s,0,0,cfg.Altitude,t,t,t};}
 bool move(double t,int x,int y,bool fast,float mx,float my,float wheel){
  float dt=float(clamp(t-last,0.,.1));last=t;
  float u=clamp(float((t-begin)/cfg.Ascent),0.f,cfg.hold95?.95f:1.f);
  float f=u*u*(3-2*u);
  if(u>=1&&!cfg.holdTop){
   float step=dt*cfg.Speed*(fast?cfg.Boost:1)/max(1.f,hypot(float(x),float(y)));
   dx+=step*x+mx*cfg.MouseMeters;dy+=step*y-my*cfg.MouseMeters;

   height=clamp(height-wheel*cfg.WheelMeters,cfg.Minimum,cfg.Maximum);
  }
  V dest{anchor.x+dx*cfg.UnitsPerMeter,anchor.y+dy*cfg.UnitsPerMeter,anchor.z+height*cfg.UnitsPerMeter};
  eye={lerp(start.x,dest.x,f),lerp(start.y,dest.y,f),lerp(start.z,dest.z,f)};
  return u>=1;
 }
} obs;
struct Spectator{
 bool active{};
 double start{},lastImpact{},returnAt{},voiceHoldLimit{};
 float rayZ{};
 V returnFrom{};
 bool returning{};
 void begin(double t){*this={};active=true;start=t;rayZ=obs.eye.z;}
 float shake(double t)const{
  double dt=t-lastImpact;
  if(!active||!lastImpact||!cfg.EnableImpactShake||dt<0||dt>.22)return 0;
  return float(cfg.ImpactShakeStrength*rad*sin(105*dt)*(1-dt/.22));
 }
} view;
struct FirePlan{
 struct Point{V pos;float altitude;};
 array<Point,8> slots{};
 int count{};
 int limit()const{return min(8,cfg.Shells);}
 bool add(V pos,float z){
  if(count>=limit()||!isfinite(z)||!isfinite(pos.x)||!isfinite(pos.y)||!isfinite(pos.z))return false;
  slots[count++]={pos,z};return true;
 }
 void undo(){if(count)slots[--count]={};}
 const Point& point(int shell)const{return slots[count?shell%count:0];}
} draft;
struct Barrage{
 FirePlan plan{};
 bool firstAtPoint()const{return index<plan.count;}
 V center{};
 int index{},hits{};
 double next{};
 bool active{},preview{},warned{},incomingQueued{};
 mt19937 rng{U(GetTickCount64())};
 void arm(V v,double t,bool test){plan={};plan.add(v,view.rayZ);center=v;index=hits=0;next=t+cfg.Delay;active=true;preview=test;warned=false;}
 float randomFloat(float a,float b){return uniform_real_distribution<float>(a,b)(rng);}
 V target(){
  if(firstAtPoint())return center;
  float a=randomFloat(0,6.2831853f),r=sqrt(randomFloat(0,1))*cfg.Radius*cfg.UnitsPerMeter;
  return {center.x+r*cos(a),center.y+r*sin(a),center.z};
 }
 void advance(double t,bool hit){
  hits+=int(hit);active=++index<cfg.Shells;if(active)center=plan.point(index).pos;next=t+randomFloat(cfg.IntervalMin,cfg.IntervalMax);
 }
} strike;

