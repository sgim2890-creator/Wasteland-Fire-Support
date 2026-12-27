#pragma once
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,float f){return {a.x*f,a.y*f,a.z*f};}
V mixV(V a,V b,float f){return a+(b-a)*f;}
bool directionTo(V from,V to,V& out){
 float n=dist(from,to);
 if(!isfinite(n)||n<.01f)return false;
 out=(to-from)*(1.f/n);
 return unit(out);
}
float ease(float f){f=clamp(f,0.f,1.f);return f*f*(3-2*f);}
struct Framing{
 V center{},eye{};
 float radius{};
 void fit(const FirePlan& plan,float aspect,float fov){
  center={};radius=0;
  for(int i=0;i<plan.count;i++)center=center+plan.point(i).pos*(1.f/plan.count);
  for(int i=0;i<plan.count;i++)radius=max(radius,dist(center,plan.point(i).pos));
  if(plan.count<cfg.Shells)radius+=cfg.Radius*cfg.UnitsPerMeter;
  float halfAngle=atanf(tanf(fov*rad*.5f)/max(1.f,aspect));
  float range=max(32*cfg.UnitsPerMeter,(radius+4*cfg.UnitsPerMeter)*cfg.Margin/sinf(halfAngle));
  eye=center+V{0,-.6f,.8f}*range;
 }
 void choose(const FirePlan& plan){
  float range=dist(eye,center);int best=-1;
  for(V dir:{V{0,-.6f,.8f},V{.6f,0,.8f},V{-.6f,0,.8f},V{0,.6f,.8f},V{0,-.08f,.997f}}){
   V a=center+dir*range,ground{};
   if(!trace(a+V{0,0,80*cfg.UnitsPerMeter},own.world,ground)||ground.z>a.z-4*cfg.UnitsPerMeter)continue;
   int score=0;
   for(int i=0;i<plan.count;i++){
    V p=plan.point(i).pos;
    V aim{};if(directionTo(a,p,aim)&&trace(a,own.world,ground,aim)&&dist(ground,p)<2*cfg.UnitsPerMeter)score++;
   }
   if(score>best){eye=a;best=score;}
   if(best==plan.count)break;
  }
  if(best<=0)eye=obs.eye;
 }
};
struct Director{
 Framing wide{};
 V start{},shell{},lastEye{},flashAt{};
 float yaw{},baseline{},written{},drop{},basePitch{};
 double first{},flash{},probe{};
 bool live{},fovOwned{},slow{},falling{},unsafe{};
 void zoom(float delta){
  if(!fovOwned||!own.cam||camera()!=own.cam||!accessible(own.cam+0x168,4,true))return;
  auto& value=mem<float>(own.cam,0x168);
  if(value!=written){fovOwned=false;return;}
  value=written=clamp(baseline+delta,raven.running()?3.f:30.f,145.f);
 }
 void stop(){
  zoom(0);if(slow)own.restoreSpeed();
  if(live)own.pitch=basePitch;
  *this={};
 }
 void begin(const FirePlan& plan,bool flight){
  if(!view.active||!own.cam||!cfg.Cinema)return;
  live=true;start=lastEye=obs.eye;basePitch=own.pitch;
  baseline=written=mem<float>(own.cam,0x168);
  fovOwned=baseline>=30&&baseline<=145&&(flight||cfg.Zoom);
  RECT rc{};float aspect=GetClientRect(game,&rc)&&rc.bottom?float(rc.right)/rc.bottom:16.f/9;
  wide.fit(plan,aspect,baseline>=30&&baseline<=145?baseline:75.f);
  if(!flight&&cfg.Overview)wide.choose(plan);
 }
 void look(V eye,V at){
  V d{};if(!directionTo(eye,at,d))return;
  obs.eye=lastEye=eye;
  own.pitch=copysignf(asinf(clamp(-d.z,.01f,.99999f)),basePitch);
  yaw=atan2f(d.x,d.y);
 }
 void impact(double t,V point,bool hit){
  if(!first)first=t;
  if(hit){flash=t;flashAt=point;}
  if(slow){own.restoreSpeed();slow=false;}
  falling=false;
 }
 void update(double t){
  if(!live||view.returning)return;
  V target=strike.plan.point(0).pos;
  float u=cfg.UnitsPerMeter;
  if(!first){
   if(!cfg.Follow||radio.approvalPending)return;
   double remaining=strike.next-t;
   if(remaining>cfg.FallSeconds)return;
   float f=clamp(1-float(remaining)/cfg.FallSeconds,0.f,1.f);
   drop=f;falling=true;
   shell=target+V{0,-.32f,1}*(u*cfg.FallHeight*(1-f*f));
   V eye=shell+V{1.2f+.025f*sinf(f*110),-3.8f,6.2f}*u;
   if(t>=probe){
    probe=t+.09;V floor{};
    unsafe=!trace(eye+V{0,0,u*70},own.world,floor)||floor.z>eye.z-u*3;
   }
   if(unsafe){if(slow){own.restoreSpeed();slow=false;}zoom(0);falling=false;obs.eye=start;own.pitch=basePitch;yaw=0;return;}
   look(eye,shell+V{-.3f,1.6f,-2}*u);
   zoom(-cfg.Zoom*.45f*ease(f*3));
   if(cfg.ImpactSlowMs&&remaining<=cfg.ImpactSlowMs*.001&&own.timed&&!own.slow&&
      own.atBaseline()){
    own.owned=own.old*.28f;own.slow=slow=true;own.writeSpeed(own.owned);
   }
  }else if(cfg.Overview){
   float dt=float(t-first),pull=ease(dt/cfg.Pullback);
   V end=wide.center+(wide.eye-wide.center)*(1+.13f*ease(dt/7));
   V aim=mixV(target,wide.center,pull);
   V eye=mixV(target+V{0,-6,10}*u,end,pull);
   if(t>=probe){V floor{};probe=t+.1;unsafe=!trace(eye+V{0,0,70*u},own.world,floor)||floor.z>eye.z-u*3;}
   if(unsafe){obs.eye=lastEye=start;own.pitch=basePitch;yaw=0;zoom(0);return;}
   look(eye,aim);
   zoom(cfg.Zoom*lerp(-.45f,1.f,ease(dt/.32f)));
  }else{zoom(0);yaw=0;own.pitch=basePitch;}
 }
} director;
Radio effects,engineSound,gunSound;
void cue(Radio& channel,Clip id,float gain=1){
 if(!cfg.Voice||!cfg.fx)return;
 channel.clear();if(!channel.wave)channel.play(id,gain);
}
void stopSounds(){effects.clear();engineSound.clear();gunSound.clear();}

