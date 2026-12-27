#pragma once
namespace gunship {
P cannon(){
 P d=ptr(0x30e7100),signal=batterySignal();
 if(!signal||!accessible(d,0x68+24*0x5b))return 0;
 U id=mem<U>(signal,0x14)+10;
 static U hint=UINT32_MAX;ReadRegions region;
 P f=findForm(mem<Array>(d,0x68+24*0x5a),hint,region,[&](P a){
  return region.has(a,0x148)&&mem<BYTE>(a,0x1a)==0x5a&&mem<U>(a,0x14)==id;
 });
 if(!f||!accessible(f,0x148,true))return 0;
 mem<float>(f,0x120)=float(gs.Damage);
 mem<float>(f,0x128)=gs.Blast*.1f*cfg.UnitsPerMeter;
 return f;
}
enum class Event {Ready,ControlGranted,ReinforcementDetected,Overheat,LowAmmo,AmmoDepleted,TimeWarning,ReturnToBase};
void audio(Event e){
 if(gs.Debug)record("RAVEN audio=%d",int(e));
 if(e==Event::Overheat||e==Event::LowAmmo||e==Event::TimeWarning||e==Event::AmmoDepleted)cue(effects,ConfirmTone,gs.Alert*.01f);
}
void weapon(double t,float dt,bool tap){
 auto& r=raven;
 if(!r.rounds.empty()&&t>=r.rounds.front().due){
  auto shot=r.rounds.front();r.rounds.pop_front();
  if(!testMode){
   bool still=impactStillValid(shot);
   if(still&&fire(shot.point,own.world,cannon(),true,true)){
    ++r.landed;nav.landedMax=max(nav.landedMax,meters(shot.point));
    if(stats41::enabled){++stats41::landed;stats41::impactMax=max(stats41::impactMax,double(meters(shot.point)));}
   }else{
    if(stats41::enabled)++stats41::cancelled;
    if(gs.Debug||gs.Profile)record("W41 reject impact m=%.1f %s",meters(shot.point),still?rejection:"cell or surface changed");
   }
  }
 }
 bool down=t<r.finish&&r.armed&&(held(1)||tap);
 if(!down&&r.stage==Stage::Active)r.heat=max(0.f,r.heat-dt/gs.Cool);
 if(!valid)rig.safeAim=false;
 else if(t>=r.next||(down&&t+1e-6>=r.nextShot&&rig.rayFresh)){
  r.next=t+.12;
  rig.safeAim=safe(mark,cannon(),false,true,true);
 }
 if(r.shoot(t,down,rig.rayFresh&&rig.safeAim&&r.rounds.size()<6)){
  stats41::Timed triggerTime(stats41::Shot);
  if(stats41::enabled){++stats41::shots;stats41::shotMax=max(stats41::shotMax,double(meters(mark)));}
  r.rounds.push_back({mark,t+gs.Delay*.001,lastOrigin,rig.castDir});
  {stats41::Timed audioTime(stats41::Audio);cue(gunSound,CannonFX,gs.Gun*.01f);}
  if(!r.ammo)audio(Event::AmmoDepleted);
  else if(r.ammo==15)audio(Event::LowAmmo);
  else if(r.stage==Stage::Overheated)audio(Event::Overheat);
 }
 if(t>=rig.audioAt){
  if(gs.Engine)cue(engineSound,Motor,gs.Engine*.01f);
  rig.audioAt=t+max(.5,double(engineSound.duration));
 }
 if(gs.Warn&&r.finish-t<gs.Warn&&r.finish-t+dt>=gs.Warn)audio(Event::TimeWarning);
}
}
