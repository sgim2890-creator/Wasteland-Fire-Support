#pragma once
#include <unordered_set>
enum class Kind{Mortar,Strafe,Gunship};
struct Support{Kind kind;const char* icon;const char* title;const char* english;const char* help;};
const vector<Support>& registry(){
 static const vector<Support> list{
  {Kind::Mortar,"◎","포격 지원","Artillery Strike","최대 8개 좌표에 순차 포격"},
  {Kind::Strafe,"⋀","버티버드 편대 기총소사","Vertibird Strafing Run","지정한 직선 구역을 편대가 소사"},
  {Kind::Gunship,"⊕","건십 화력 지원","RAVEN 01","33mm 기관포 직접 통제"}
 };
 return list;
}
struct Route{
 V center{},forward{0,1,0},right{1,0,0};
 float angle{},length{},width{},altitude{};
 array<float,9> terrain{};
 void turn(float degrees){
  angle=remainderf(angle+degrees,360.f);
  forward={sinf(angle*rad),cosf(angle*rad),0};right={forward.y,-forward.x,0};
 }
 V at(float along,float side=0,float height=0)const{
  return center+(forward*(along-length*.5f)+right*side+V{0,0,height})*cfg.UnitsPerMeter;
 }
 V ground(float along,float side=0)const{
  float f=clamp(along/length*8,0.f,8.f);int i=min(int(f),7);
  V p=at(along,side);p.z=lerp(terrain[i],terrain[i+1],f-i);return p;
 }
 bool inside(V p,float from,float to)const{
  V d=(p-center)*(1/cfg.UnitsPerMeter);
  float x=dotV(d,forward)+length*.5f;
  return x>=from-.001f&&x<=to+.001f&&abs(dotV(d,right))<=width*.5f+.001f&&abs(ground(x).z-p.z)<cfg.UnitsPerMeter*cfg.VerticalTolerance;
 }
 bool survey(bool full){
  Grid grid;float u=cfg.UnitsPerMeter;
  altitude=float(cfg.FlightHeight);
  for(int i=0;i<=8;i++){
   float x=length*i/8;
   for(int j=-1;j<=1;j++)if(!grid.find(at(x,width*j*.5f),own.world)){terrain.fill(center.z);return false;}
   if(!full&&i%4)continue;
   V floor{};
   if(!trace(at(x,0,150),own.world,floor)){terrain.fill(center.z);return false;}
   terrain[i]=floor.z;
   altitude=max(altitude,(floor.z-center.z)/u+14);
  }
  if(!full){
   for(int i=1;i<8;i++)if(i!=4)terrain[i]=lerp(terrain[i/4*4],terrain[i/4*4+4],(i%4)/4.f);
  }else for(int i=-2;i<=10;i++)for(int j=-1;j<=1;j++){
   V floor{};
   if(trace(at(i*length/8,float(j*cfg.Spacing),180),own.world,floor))altitude=max(altitude,(floor.z-center.z)/u+14);
  }
  return true;
 }
};
struct Aircraft{V local{},world{};};
struct Formation{
 V offset{};
 float fireFrom{},fireTo{};
 vector<Aircraft> craft;
 void vee(int count,float spacing){
  craft={Aircraft{}};
  for(int i=1;i<count;i++)craft.push_back({{(i%2?-1.f:1.f)*spacing,-spacing*.68f,0}});
 }
};
struct AirGroup{
 vector<Formation> wings;
 void update(const Route& r,float along,float height,float time){
  int i=0;
  for(auto& w:wings)for(auto& a:w.craft){
   V p=w.offset+a.local;
   a.world=r.at(along+p.y,p.x,height+p.z+.24f*sinf(time*3+i++));
  }
 }
 void clear(){wings.clear();}
};
struct CannonPass{
 struct Spark{V from{},to{};double time{};bool tracer{};};
 array<Spark,48> sparks{};
 array<double,36> leases{};
 int total{},created{},slot=-1;
 double audio{};
 void fireAt(const Route& r,const Formation& wing,float along,double t,V correction){
  if(!cfg.Cannon||along<0||along>=r.length)return;
  float hz=cfg.CannonRate*(cfg.Quality==0?.55f:1.f);
  int tick=int(along*hz/cfg.Velocity);
  if(tick<=slot)return;
  slot=tick;
  if(t>=audio&&cfg.CannonGain>0){cue(effects,CannonFX,cfg.CannonGain);audio=t+.42;}
  P form=strike.preview?0:explosion(false,true),tes=ptr(0x32dd158);
  Grid grid;
  for(size_t i=0;i<wing.craft.size();++i){
   auto& a=wing.craft[i];
   float lane=i==0?0.f:i==1?-.32f:.32f;
   V point=r.ground(along,r.width*(lane+.098f*sinf(float(tick*17+i*9))));
   V actual{};
   if(trace(point+V{0,0,cfg.UnitsPerMeter*22},own.world,actual))point=actual;
   V muzzle=a.world+correction+r.forward*(cfg.UnitsPerMeter*4)+V{0,0,cfg.UnitsPerMeter*2};
   bool streak=((tick*37+i*23)%100)<100*cfg.TracerRate;
   sparks[total++%sparks.size()]={muzzle,point,t,streak};
   if(!form||!tes)continue;
   auto freeSlot=find_if(leases.begin(),leases.end(),[&](double expiry){return expiry<=t;});
   if(freeSlot==leases.end())continue;
   P cell=grid.find(point,own.world);
   if(!cell||!call<bool>(0x2cfd20,tes,cell,false))continue;
   ExplosionSpawn spawn;
   spawn.form=form;spawn.cell=cell;spawn.position=point+V{0,0,9};spawn.scale=cfg.CannonScale;
   if(call<P>(0xe25970,&spawn)){++created;*freeSlot=t+1.5;}
  }
 }
};
struct Sortie{
 CannonPass cannon{};
 Route route{};
 AirGroup group{};
 int choice{},last=-1;
 bool pendingSpawn{},orderSent{};
 double spawnLimit{};
 double launch{},sample{},motor{},burst{},checkAt{};
 float ingress{};
 bool failedView{},mirrorYaw{};
 int backwards{};
 float returnPitch{},returnYaw{},returnZoom{};
 void checkView(const Lens& lens,double t){
  if(!director.live||failedView||mirrorYaw||!lens.ok||t<launch+cfg.AirTransition+.2||
     view.returning||dist(lens.origin,obs.eye)>3*cfg.UnitsPerMeter)return;
  float y=director.yaw;
  if(abs(sinf(y))<.18f)return;
  float delta=abs(remainderf(lens.yaw()*rad-y,360*rad));
  float opposite=abs(remainderf(lens.yaw()*rad+y,360*rad));
  if(delta>.3f&&opposite<.1f){
   if(++backwards>=4){mirrorYaw=true;record("AIR corrected reversed horizontal camera bearing");}
  }else backwards=0;
 }
 float along{},elapsed{},covered{};
 bool routeOK{},menu{},locked{},firing{},finished{},spun{},entered{};
 bool air()const{return registry()[choice].kind==Kind::Strafe;}
 void reset(){
  int saved=last;float factor=cfg.KeepZoom&&cfg.FreeZoom?clamp(manual,cfg.ZoomLo,cfg.ZoomHi):1.f;
  *this={};last=saved;manual=ratio=factor;
  route.length=float(cfg.Length);route.width=float(cfg.Width);
 }
 void start(double t){
  locked=true;launch=t+.7;sample=motor=burst=t;
  group.wings.emplace_back();auto& wing=group.wings.back();
  wing.vee(cfg.Ships,float(cfg.Spacing));wing.fireTo=route.length;
  ingress=cfg.Ingress;
  if(own.world){
   Grid grid;
   auto loaded=[&](){
    for(auto& a:wing.craft)
     if(!grid.find(route.at(-ingress+a.local.y,a.local.x),own.world))return false;
    return true;
   };
   while(ingress>12&&!loaded())ingress=max(12.f,ingress-5);
   if(ingress!=cfg.Ingress)record("AIR attached cell ingress %.1fm",ingress);
  }
  along=-ingress;group.update(route,along,route.altitude,0);
 }
 void move(double t){
  elapsed=max(0.f,float(t-launch));
  along=elapsed*cfg.Velocity-ingress;
  auto& wing=group.wings.front();
  firing=along>=wing.fireFrom&&along<wing.fireTo;
  group.update(route,along,route.altitude,elapsed);
 }
 float ratio=1,manual=1;
 bool pin{};
 V pinned{};
 void inputZoom(float steps,bool resetZoom){
  if(!cfg.FreeZoom){manual=ratio=1;return;}
  manual=resetZoom?1.f:clamp(manual*expf(-steps*cfg.ZoomStepRatio),cfg.ZoomLo,cfg.ZoomHi);
 }
 void smoothZoom(float dt){
  ratio=lerp(ratio,manual,1-expf(-dt/cfg.ZoomEase));
  if(abs(ratio-manual)<.0001f)ratio=manual;
 }
 void scroll(float steps,bool shift,bool ctrl,bool watch,bool resetZoom){
  if(!watch&&steps&&(shift||ctrl)){
   if(shift)route.turn(steps*10);
   else route.length=clamp(route.length+5*steps,20.f,140.f);
   checkAt=0;return;
  }
  if(!watch||cfg.AllowCameraZoom)inputZoom(steps,resetZoom);
 }
 float range{},aspect=16.f/9,startYaw{},startPitch{};
 double lastCam{};
 V home{},lastSafe{};
 bool safeEye{};
 void cameraStep(double t,float wheel){
  if(!director.live||view.returning)return;
  if(wheel&&cfg.AllowCameraZoom)inputZoom(wheel,false);
  if(t<launch||failedView||group.wings.empty()){
   obs.eye=director.lastEye;return;
  }
  float u=cfg.UnitsPerMeter;
  if(!lastCam){
   RECT rc{};if(GetClientRect(game,&rc)&&rc.bottom)aspect=float(rc.right)/rc.bottom;
   home=director.start;startYaw=director.yaw;startPitch=own.pitch;
  }
  float dt=lastCam?clamp(float(t-lastCam),0.f,.12f):0.f;lastCam=t;
  smoothZoom(dt);
  float enter=ease((along+ingress)/ingress);
  float theta=cfg.AirAngle*rad,az=cfg.AirSide*rad;
  V axis=route.forward*cosf(az)-route.right*sinf(az);
  V right=route.right*cosf(az)+route.forward*sinf(az);
  V up=axis*sinf(theta)+V{0,0,cosf(theta)};
  V dir=axis*cosf(theta)-V{0,0,sinf(theta)};
  // Hold ground centre through the entire firing pass, not the aircraft origin.
  float focusAlong=route.length*.5f-18*(1-enter);
  V focus=route.ground(focusAlong);
  float fov=director.fovOwned?cfg.AirFov:(director.baseline>=30&&director.baseline<=145?director.baseline:80.f);
  float h=tanf(fov*rad*.5f),v=h/max(1.f,aspect);
  float minimum=cfg.AirMinimum;
  auto include=[&](V point,float radius){
   V rel=(point-focus)*(1/u);
   float depth=dotV(dir,rel);
   minimum=max({minimum,(abs(dotV(up,rel))+radius)/(.84f*v)-depth,
    (abs(dotV(right,rel))+radius)/(.86f*h)-depth,cfg.AirMinimum-depth});
  };
  for(int j=0;j<=8;j++)for(float side:{-.5f,.5f})include(route.ground(route.length*j/8,side*route.width),2);
  for(auto& a:group.wings.front().craft)include(a.world+V{0,0,240},13);
  // Approximate vertical span of the two wing tips, trailing rows and hull.
  float span=20+(cfg.Ships>1?cfg.Spacing*(.68f*cosf(az)+fabsf(sinf(az)))*sinf(theta):0);
  float wanted=max(cfg.AirDistance*max(1.f,aspect*.5f),span/(.52f*v));
  wanted=max(minimum,wanted*(1+.06f*enter));
  if(!range)range=wanted;
  float alpha=1-expf(-dt/cfg.AirSmooth);
  range=max(minimum,lerp(range,wanted,alpha));
  // Keep automatic framing independent of the user multiplier.
  float distance=max(cfg.AirMinimum,range*ratio);
  float close=ease((1-ratio)/max(.01f,1-cfg.ZoomLo));
  auto lead=group.wings.front().craft.front().world+V{0,0,3*u};
  focus=mixV(focus,lead,close);
  V eye=focus-dir*(distance*u)+V{0,0,cfg.AirLift*u};
  // Keep range when the default distant eye lies outside attached cells.
  if(own.world){
   Grid grid;
   for(int i=0;i<9&&!grid.find(eye,own.world);++i){
    theta=min(theta+6*rad,89*rad);
    eye=focus-(axis*cosf(theta)-V{0,0,sinf(theta)})*(distance*u)+V{0,0,cfg.AirLift*u};
   }
  }
  float blend=ease(float(t-launch)/min(cfg.AirTransition,ingress/cfg.Velocity));
  V dest=eye;
  if(blend<1){
   // Orbit around the interpolated sight point, including the initial tactical bearing.
   float heading=startYaw+remainderf(atan2f(axis.x,axis.y)-startYaw,360*rad)*blend;
   float pitch=lerp(abs(startPitch),atan2f(eye.z-focus.z,distance*u*cosf(theta)),blend);
   V startDir={sinf(startYaw)*cosf(startPitch),cosf(startYaw)*cosf(startPitch),-abs(sinf(startPitch))};
   float nearRange=dist(home,route.center);
   float orbit=lerp(nearRange,dist(eye,focus),blend);
   focus=mixV(home+startDir*nearRange,focus,blend);
   dest=focus-V{sinf(heading)*cosf(pitch),cosf(heading)*cosf(pitch),-sinf(pitch)}*orbit;
  }
  // Probe loaded terrain only. Do not request additional cells.
  if(t>=director.probe||!safeEye||dist(dest,lastSafe)>u*5){
   director.probe=t+.075;V ground{};
   if(own.world){
    if(!trace(dest+V{0,0,u*100},own.world,ground)){
     failedView=true;record("AIR terrain unavailable, returning to tactical");
     obs.eye=director.start;director.stop();return;
    }
    dest.z=max(dest.z,ground.z+u*10);
   }
   lastSafe=dest;safeEye=true;
  }
  if(safeEye&&dist(dest,lastSafe)<5*u)dest.z=max(dest.z,lastSafe.z);
  for(auto& a:group.wings.front().craft){
   V away{};
   if(dist(dest,a.world)<u*cfg.AirMinimum){
    if(!directionTo(a.world,dest,away))away={0,0,1};
    dest=a.world+away*(cfg.AirMinimum*u);
   }
  }
  director.look(dest,focus);

  director.zoom((cfg.AirFov-director.baseline)*blend);
 }
} sortie;
