#pragma once
namespace gunship {
struct Rig {
 double settingsAt{},probe{},invalid{},logAt{},sum{},peak{},audioAt{};
 int frames{};
 float floor{},yawSign=1;
 bool aligned{},safeAim{};
#include "pose41.inc"
} rig;
void releaseRig4(){rig={};}
void paint(double t){
 stats41::Timed hudTime(stats41::Hud);
 auto& r=raven;
 RECT rc{};if(!GetClientRect(game,&rc)||rc.right<100||rc.bottom<100)return;
 int w=rc.right,h=rc.bottom;
 auto& data=prisma.frameData;data.clear();
 auto put=[&](int v){char buf[20];auto b=to_chars(buf,buf+20,v);data.append(buf,b.ptr);data+=' ';};
 put(w);put(h);put(r.stage==Stage::Preparing?-2:r.stage==Stage::Cinematic?clamp(int((t-r.start)*30),0,179):-1);
 if(r.combat()){
  put(r.vision);put(gs.Infinite?-1:r.ammo);put(int(100*r.heat));put(gs.Endless?-1:int(ceil(max(0.,r.finish-t))));
  put(int(100*r.zoom));put(r.enemies);put(r.stage==Stage::Overheated?3:!valid?nav.reason:!rig.safeAim?2:0);
  put(int(r.kick*100));put(gs.Scale);put(gs.Alpha);put(gs.Lines);put(gs.Noise);put(gs.Reticle);put(gs.English);
  put(cfg.exitKey);put(sightKey());put(markerKey());put(testMode);put(t<r.confirmed);put(int(nav.requested));put(int(nav.limit));put(valid?int(meters(mark)):-1);put(gs.Range);
  put(gs.Warn);put(int(nav.edgeX*100));put(int(nav.edgeY*100));put(gs.Edge);put(int(radar41.groups.size()));
  Lens lens(mem<P>(own.cam,0x20));
  auto project=[&](V pos,int k){
   float x{},y{};if(!lens.project(pos,w,h,mem<float>(own.cam,0x168),x,y)||!(x>=0&&y>=0&&x<w&&y<h))return false;
   put(k);put(int(x));put(int(y));return true;
  };
  project(obs.anchor+V{0,0,125},3);
  if(!r.rounds.empty())project(r.rounds.front().point,4);
  int count=0;bool grouped=gs.Cluster&&r.zoom<2.1f&&!gs.Occlusion;
  if(grouped&&r.markers)for(auto& b:radar41.groups)if(project(b.pos,b.count==1?1:100+b.count)&&++count>=60)break;
  for(auto& c:r.contacts)if(c.visible&&((c.kind==1&&r.markers&&!grouped)||(c.kind==2&&gs.Allies))&&project(display(c,t),c.kind)&&++count>=64)break;
  if(stats41::enabled)stats41::pending=int(r.rounds.size());
 }
 if(prisma.changed(t,data))prisma.api->InteropCall(prisma.handle,"wfsGun",data.c_str());
}
}
#include "weapon.h"
namespace gunship {
void update(P p,P c,double t){
 auto& r=raven;auto begin=now();
 if(!own.cam||c!=own.cam||mem<P>(c,0x28)!=own.freeState||mem<P>(p,0xb8)!=own.cell||
    dist(mem<V>(p,0xd0),obs.anchor)>100||!own.locked||!own.ownsInput()||!prisma.connect(t)||t-r.last>2){
  abortMission("RAVEN context");return;
 }
 if(t>=rig.settingsAt){
   rig.settingsAt=t+1;
   if(GetPrivateProfileIntA("Support","iGSRecover",0,(".\\"+string(Settings::file)).c_str())){abortMission("MCM recovery");return;}
  }
 if(r.stage==Stage::Exiting){
  r.last=t;
  if(!held(1)&&!held(2)&&t>=r.release)abortMission("RAVEN released");
  else if(t>=r.release&&t>=r.next){r.next=t+.2;prisma.api->InteropCall(prisma.handle,"wfsRelease","");}
  return;
 }
 if(keys.press(cfg.exitKey)||(gs.Danger&&bus::channel.read(bus::GReady)==rein.token&&bus::channel.read(bus::GHealth)*100<=gs.Danger)||(r.combat()&&((t>=r.finish||!r.ammo)&&r.rounds.empty()))){
  if(gs.Debug)record("RAVEN meanMs=%.4f peakMs=%.4f",rig.sum/max(1,rig.frames),rig.peak);
  rein.stop();r.stage=Stage::Exiting;r.release=t+.08;r.rounds.clear();track.clear();stopSounds();return;
 }
 own.syncSpeed();
 if(own.timeFault||own.lostTimer||(own.slow&&!own.timed)){abortMission("RAVEN time");return;}
 
 float dt=float(clamp(t-r.last,0.,.1));r.last=t;
 auto mouse=keys.poll();
 bool tap=keys.press(1);
 static vector<U> retired;
 {lock_guard guard(eventLock);retired.swap(gone41);}
 for(U id:retired)radar41.retire(id);
 retired.clear();
 if(!rig.pose(t,dt,mouse,tap)){abortMission("RAVEN pose");return;}
 {stats41::Timed discovery(stats41::Discovery);radar41.sample(p,t);}
 if(gs.Occlusion&&!r.contacts.empty()){
  if(r.visibility>=r.contacts.size())r.visibility=0;
  Lens eye(mem<P>(own.cam,0x20));
  for(int i=0;i<2&&r.visibility<r.contacts.size();++i){
   auto& a=r.contacts[r.visibility++];V d{},hit{};
   if(!a.kind||!eye.ok||!directionTo(eye.origin,a.pos,d))continue;
   a.visible=trace(eye.origin,own.world,hit,d)&&dist(eye.origin,hit)+cfg.UnitsPerMeter>=dist(eye.origin,a.pos);
   radar41.visibility(a);
  }
 }
 {stats41::Timed reinTime(stats41::Spawn);rein.update(t);}film(t,rig.aligned);
 if(r.combat()){
  if(ticket::localSelector()&&!ticket::started&&!rig.aligned){paint(t);return;}
  if(!ticket::begin()){abortMission("WFS expired");return;}
  if(keys.press(sightKey()))r.vision=(r.vision+1)%4;
  if(keys.press(markerKey()))r.markers=!r.markers;
  if(!r.armed&&!held(1)){r.armed=true;tap=false;}
  weapon(t,dt,tap);
 }
 paint(t);
 double cost=(now()-begin)*1000;rig.sum+=cost;rig.peak=max(cost,rig.peak);++rig.frames;
}
}
