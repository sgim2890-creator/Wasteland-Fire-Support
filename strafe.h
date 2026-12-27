#pragma once
void fly(P,double t){
 if(t<sortie.launch)return;
 sortie.move(t);
 auto& r=sortie.route;
 float x=sortie.along;
 if(devTest!=4&&t>=sortie.motor){
  float volume=clamp(1.f-max(-x,x-r.length)/max(cfg.Ingress,cfg.Egress),.22f,1.f);
  cue(engineSound,Motor,volume);sortie.motor=t+max(.5,engineSound.duration);
 }
 sortie.entered=true;
 if(devTest!=4&&x>=-cfg.Velocity*1.1f&&!sortie.spun){sortie.spun=true;cue(gunSound,Spin);}
 if(x>=0&&!strike.index){
  if(!strike.preview&&aircraft.active&&aircraft.started&&!ticket::begin()){abortMission("WFS expired");return;}
  strike.index=1;record("GUN attacking");
 }
 if(x>=0&&!sortie.finished){
  if(devTest!=4&&cfg.Cannon){
   auto& wing=sortie.group.wings.front();
   V offset{};
   if(aircraft.active&&aircraft.started&&aircraft.measuredAt){
    float age=clamp(float(t-aircraft.measuredAt),0.f,.15f);
    V lead=aircraft.measured+r.forward*(age*cfg.Velocity*cfg.UnitsPerMeter);
    if(dist(lead,wing.craft.front().world)<60*cfg.UnitsPerMeter)
     offset=lead-wing.craft.front().world;
   }
   sortie.cannon.fireAt(r,wing,x,t,offset);
  }
  if(devTest!=4&&t>=sortie.burst){cue(gunSound,Burst);sortie.burst=t+max(.2,gunSound.duration);}
  if(t>=sortie.sample||x>=r.length){
   gunAudit.scan(min(x,r.length),t);
   sortie.sample=t+.08;
  }
  if(x>=r.length){
   sortie.finished=true;if(devTest!=4){cue(gunSound,StopGun);radio.add(Vertibird_AttackComplete);}
  }
 }
 bool waiting=gunAudit.process(t);
 if(x>=r.length+cfg.Egress&&!waiting){
  if(!strike.preview&&!gunAudit.damaged)hud.say(L"기총 피해 미확인 · 로그 확인");
  record("[WFS_STRAFING] CANNON projected=%d visual EXPL created=%d",sortie.cannon.total,sortie.cannon.created);
  gunAudit.finish("completed");
  aircraft.stop("sortie end");strike.active=charged=false;engineSound.clear();sortie.group.clear();
  view.returnAt=t+.45;if(devTest!=4)radio.add(Vertibird_Returning);
 }
}
