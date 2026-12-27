#pragma once
#include "channel_ids.h"
namespace bus {
struct Channel {
 array<P,Size> globals{};
 U first{};
 bool valid(int i)const{
  P a=globals[i];
  return first&&accessible(a,0x38,true)&&mem<BYTE>(a,0x1a)==0x0b&&mem<U>(a,0x14)==first+i;
 }
 bool bindForms(){
  first=0;globals.fill(0);
  P signal=batterySignal();if(!signal){record("WORLD failed missing WFS_Support.esp battery global");return false;}
  U start=mem<U>(signal,0x14)+16;
  auto list=mem<Array>(ptr(0x30e7100),0x68+24*0x0b);
  ReadRegions regions;
  for(U j=0;j<list.size;j++){
   P a=list.data[j];if(!regions.has(a,0x38))continue;
   U i=mem<U>(a,0x14)-start;if(i>=Size)continue;
   P name=mem<P>(a,0x20);
   if(accessible(name,strlen(names[i])+1)&&!strcmp((const char*)name,names[i]))globals[i]=a;
  }
  first=start;
  for(int i=0;i<Size;i++)if(!valid(i)){
   record("WORLD failed missing/mismatched global %s check Alpha4 ESP",names[i]);first=0;return false;
  }
  return true;
 }
 float read(int i)const{return valid(i)?mem<float>(globals[i],0x30):-999.f;}
 void write(int i,float value){if(valid(i)&&isfinite(value))mem<float>(globals[i],0x30)=value;}
 void clear(){write(GSession,0);write(GOrder,0);write(Command,0);write(Go,0);write(Combat,0);write(RocketCmd,0);}
} channel;
}
struct ReleaseAudit{
 float token{};
 double deadline{},next{};
 void poll(double t){
  if(!token||t<next)return;
  next=t+.15;
  if(bus::channel.read(bus::Released)==token){
   record("WORLD cleanup acknowledged: StopTranslation / DisableNoWait / Delete returned token=%.0f",token);token=0;
  }else if(t>deadline){
   record("WORLD cleanup unconfirmed token=%.0f check quest/PEX",token);token=0;
  }
 }
} releaseAudit;
#include "rotor_runtime.h"
struct WorldFlight{
 bool active{},started{},test{},moved{};
 float token{},speed{},lastStatus{};
 double requested{},finish{},next{},goTime{};
 P cell{};
 V origin{},end{},measured{};
 double measuredAt{};
 void stop(const char* reason){
  if(active){
   releaseAudit={token,now()+4,0};
   bus::channel.write(bus::Command,0);bus::channel.write(bus::Go,0);
   record("WORLD release requested reason=%s loaded=%d movementObserved=%d",reason,started,moved);
  }
  *this={};
 }
 bool spawn(const Route& path,int count,float beginAt,float endAt,float velocity,bool standalone,double t){
  using namespace bus;
  if(!channel.bindForms())return false;
  static U sequence=GetTickCount()%4000000;
  token=float(1+(++sequence%8000000));speed=velocity;requested=t;test=standalone;cell=mem<P>(player(),0xb8);
  channel.write(Command,0);channel.write(Go,0);channel.write(Status,0);
  rotors::monitor.begin(count,t);
  channel.write(Count,float(count));channel.write(Angle,(rotors::monitor.enabled?360.f:0.f)+fmodf(path.angle+cfg.BirdYaw+720,360.f));
  channel.write(Speed,speed*cfg.UnitsPerMeter);
  Formation formation;formation.vee(count,float(cfg.Spacing));
  for(int i=0;i<count;++i){
   auto p=formation.craft[i].local;
   V a=path.at(beginAt+p.y,p.x,path.altitude),b=path.at(endAt+p.y,p.x,path.altitude);
   if(!finiteVec(a)||!finiteVec(b)){record("WORLD invalid coordinates");return false;}
   if(!i){origin=a;end=b;}
   int n=X0+i*6;
   for(float x:{a.x,a.y,a.z,b.x,b.y,b.z})channel.write(n++,x);
   record("WORLD ACTI %s craft=%d from=%.1f %.1f %.1f to=%.1f %.1f %.1f m/s=%.1f",
    rotors::monitor.enabled?"809":"804",i,a.x,a.y,a.z,b.x,b.y,b.z,speed);
  }
  channel.write(Beat,float(fmod(t,10000.)));channel.write(Command,token);active=true;return true;
 }
 void update(double t){
  using namespace bus;
  if(!active||t<next)return;
  next=t+.1;
  float status=channel.read(Status);
  if(status!=lastStatus){record("WORLD handshake %.0f (0=no reply -1=PlaceAtMe/ref failed -2=await 3D -3=expired)",status);lastStatus=status;}
  if(channel.read(Command)!=token){stop("command lost or VM rejected");return;}
  channel.write(Beat,float(fmod(t,10000.)));
  if(!started&&rotors::monitor.enabled&&status==-2&&t-requested>2.25&&t-requested<3.8){
   // The quest cleans old refs on a token change before the replacement spawn.
   rotors::monitor.enabled=false;
   channel.write(Angle,channel.read(Angle)-360.f);channel.write(Status,0);
   token+=8000000;channel.write(Command,token);
   record("ROTOR 809 not ready, retry static ACTI 804 within same loading window");return;
  }
  if(!started&&t-requested>4){
   stop(status==-2?"Is3DLoaded timeout: mesh missing or cell unloaded":"WFSWorld quest/PEX timeout");return;
  }
  if(started&&t>finish+1){stop("3D lost or VM timeout");return;}
  if(status!=token)return;
  V pos{channel.read(ReadX),channel.read(ReadY),channel.read(ReadZ)};
  if(!finiteVec(pos))return;
  if(!measuredAt||dist(pos,measured)>1){measuredAt=t;measured=pos;}
  if(!started){
   if(dist(pos,origin)>cfg.UnitsPerMeter*3){record("WORLD 3D pending incorrect initial position %.1f %.1f %.1f",pos.x,pos.y,pos.z);return;}
   started=true;goTime=t;finish=t+(speed?dist(end,origin)/(cfg.UnitsPerMeter*speed)+1:12);
   record("WORLD Is3DLoaded all, lead xyz=%.1f %.1f %.1f translate=%d",pos.x,pos.y,pos.z,speed>0);
   channel.write(Go,token);
  }
  if(!moved&&dotV(pos-origin,end-origin)>cfg.UnitsPerMeter*dist(end,origin)){
   moved=true;record("WORLD movement confirmed lead xyz=%.1f %.1f %.1f",pos.x,pos.y,pos.z);
  }
  if(t>=finish){record("WORLD final position %.1f %.1f %.1f endError=%.1f",pos.x,pos.y,pos.z,dist(end,pos));stop(speed&&!moved?"TranslateTo no movement":"end");}
 }
} aircraft;
int devTest{};
int testEdge(){
 if(!cfg.DevTests)return 0;
 static bool previous[7]{};
 int edge=0;
 for(int i=0;i<7;i++){
  bool down=held(cfg.testKeys[i]);
  if(down&&!previous[i]&&held(VK_CONTROL)&&held(VK_SHIFT))edge=i+1;
  previous[i]=down;
 }
 if(edge)return edge;
 return 0;
}
void standaloneFlight(int id,double t){
 P p=player();V pos=mem<V>(p,0xd0);float yaw=mem<V>(p,0xc0).z;
 Lens lens(mem<P>(camera(),0x20));if(lens.ok)yaw=lens.yaw()*rad;
 Route r;r.turn(yaw/rad);r.center=pos+r.forward*(cfg.UnitsPerMeter*(id==3?55.f:34.f));
 r.length=0;r.altitude=16;
 if(id!=1)r.turn(90);
 float half=id==1?0.f:28.f;
 P world=mem<P>(mem<P>(p,0xb8),0xc8);
 for(int j=-2;j<=2;j++)for(int k=id==3?-1:0;k<=(id==3?1:0);k++){
  V floor{};
  if(!trace(r.at(j*half*.5f,float(cfg.Spacing*k),120),world,floor)){
   record("TEST %02d unsafe or unloaded flight sample",id);return;
  }
  r.altitude=max(r.altitude,(floor.z-pos.z)/cfg.UnitsPerMeter+13);
 }
 aircraft.spawn(r,id==3?3:1,-half,half,id==1?0.f:8.f,true,t);
}
