 float targetZ{},alt{},rangeFov{};
 V lastEye{},lastProbe{},castDir{};
 double groundDue{},lastContact{};
 bool haveEye{},rayFresh{};int reversed{};
 bool pose(double t,float dt,DIMOUSESTATE2 m,bool tap){
  stats41::Timed timer(stats41::Camera);
  auto& r=raven;float u=cfg.UnitsPerMeter;
  if(!finiteVec(r.focus)||!isfinite(u)||u<1)return false;
  float a=1-expf(-1000*dt/gs.Ease);
  if(gs.AutoOrbit)r.angle=remainderf(r.angle+gs.Orbit*rad*dt,360*rad);
  float s=sinf(r.angle),c=cosf(r.angle);
  if(r.combat()){
   bool home=keys.press(homeKey()),next=keys.press(groupKey());
   if(home)nav.travel(obs.anchor,0,t);
   else if(next)radar41.advance(player(),t);
   r.want=clamp(r.want*powf(1+gs.ZoomStep*.01f,float(m.lZ)/120),1.f,float(gs.MaxZoom));
   r.zoom=lerp(r.zoom,min(float(gs.MaxZoom),r.want*(held(2)?1.8f:1.f)),a);
   // The orbit can be clipped at the streaming edge. Use the displayed orientation there.
   Lens screenLens(mem<P>(own.cam,0x20));
   float flatView=screenLens.ok?hypotf(screenLens.forward.x,screenLens.forward.y):0.f;
   if(flatView>.05f)nav.manual(t,dt,m,screenLens.forward.x/flatView,screenLens.forward.y/flatView);
   else nav.manual(t,dt,m,s,c);
  }
  Grid grid;
  nav.boundary(grid);
  bool loaded=nav.requested<=nav.limit+.01f&&grid.find(r.focus,own.world);
  if(!haveEye)targetZ=obs.anchor.z;
  if(t>=groundDue){
   groundDue=t+.075;
   V hit{};
   if(loaded&&trace({r.focus.x,r.focus.y,max(r.focus.z,obs.anchor.z)+140*u},own.world,hit))
    targetZ=hit.z;
  }
  r.focus.z=lerp(r.focus.z,targetZ,1-expf(-dt*7));
  float scale=min(1.f,85.f/gs.Height),height=gs.Height*scale*u;
  float radius=clamp(gs.Radius*scale*u,height*.2f,height*1.2f);
  V eye=r.focus-V{s,c,0}*radius;
  // Keep the physical lens over the connected player grid. Beyond it only rotate and raise it.
  float d=horizontal(eye,obs.anchor);
  if(d>1){
   V dir=(eye-obs.anchor)*(1.f/d);dir.z=0;
   float edge=reach(grid,obs.anchor,dir,d+4*u);
   eye=bounded(eye,obs.anchor,max(0.f,edge-3*u));
  }
  if(haveEye)eye=bounded(eye,lastEye,(180*dt+.3f)*u);
  if(!haveEye||t>=probe||horizontal(eye,lastProbe)>4*u){
   probe=t+.08;V ground{};
   V from{eye.x,eye.y,max(eye.z,obs.anchor.z)+180*u};
   if(grid.find(from,own.world)&&trace(from,own.world,ground)){
    lastProbe=eye;floor=ground.z+12*u;lastContact=t;
   }else{
    // A missing terrain sample never becomes an estimated impact or a hard exit.
    if(!haveEye){eye=obs.anchor;floor=eye.z+20*u;lastProbe=eye;}
    else eye=lastProbe;
    probe=t+.035;
   }
  }
  float flat=horizontal(eye,r.focus);
  float wanted=max(floor,r.focus.z+max(height,flat*.54f));
  alt=haveEye?max(wanted,lerp(alt,wanted,1-expf(-dt*6))):wanted;
  eye.z=alt;
  if(!finiteVec(eye)||!finiteVec(r.focus))return false;
  lastEye=eye;haveEye=true;
  r.kick*=expf(-dt*14);
  director.look(eye,r.focus);
  director.yaw*=yawSign;
  own.pitch+=(gs.Vibration*.000018f*sinf(float(t-r.start)*25)+gs.Recoil*.00019f*r.kick)/r.zoom;
  rangeFov=2*atanf(tanf(max(float(gs.Wide),director.baseline)*rad*.5f)/r.zoom)/rad;
  if(director.fovOwned)director.zoom(rangeFov-director.baseline);
  freeUpdate::publish();
  Lens lens(mem<P>(own.cam,0x20));
  if(lens.ok&&t-r.start>.14&&lens.forward.z>.3f&&!own.flipped){
   director.basePitch=-director.basePitch;own.flipped=true;
  }
  V sight{};bool pointing=directionTo(eye,r.focus,sight);
  if(lens.ok&&pointing&&lens.forward.z<-.3f&&abs(sight.x)>.15f&&lens.forward.x*sight.x<-.02f&&yawSign>0&&flat>15*u&&t-r.start>.3){if(++reversed>=3)yawSign=-1;}else reversed=0;
  aligned=lens.ok&&lens.forward.z<-.20f&&dist(lens.origin,eye)<max(16*u,dt*450*u);
  rayFresh=false;
  if(!aligned){
   if(!invalid)invalid=t;
   valid=safeAim=false;nav.reason=Tracking;
   if(!lens.ok&&t-invalid>=2.5){record("W41 invalid lens %.3fs",t-invalid);return false;}
   if(!r.combat()&&t-invalid>3)return false;
   return true;
  }
  invalid=0;
  nav.seenMax=max(nav.seenMax,nav.requested);
  if(stats41::enabled)stats41::obsMax=max(stats41::obsMax,double(nav.requested));
  if(!loaded||!pointing||dotV(lens.forward,sight)<.985f){
   valid=safeAim=false;nav.reason=loaded?Tracking:Outside;
  }else if(t>=r.nextAim||((tap||held(1))&&t+1e-6>=r.nextShot&&r.stage==Stage::Active)){
   r.nextAim=t+.032;rayFresh=true;lastOrigin=lens.origin;castDir=lens.forward;
   V hit{};
   valid=false;nav.reason=NoHit;
   if(trace(lens.origin,own.world,hit,lens.forward)){
    nav.reason=Unloaded;
    if(meters(hit)<=gs.Range&&attached(grid,hit)&&covered(grid,lens.origin,hit)){
     nav.reason=OK;mark=hit;valid=true;
     if(stats41::enabled)stats41::fixMax=max(stats41::fixMax,double(meters(mark)));
    }
   }
   if(!valid)safeAim=false;
  }
  if((gs.Debug||gs.Profile)&&t>=logAt){
   logAt=t+1;
   record("W41 obs=%.1fm boundary=%.1fm loaded=%d eye=%.0f %.0f %.0f center=%.0f %.0f %.0f fov=%.1f aim=%d hitM=%.1f reason=%d ray=%s grid=%u units=%.1f groundAge=%.2f",
    nav.requested,nav.limit,loaded,eye.x,eye.y,eye.z,r.focus.x,r.focus.y,r.focus.z,mem<float>(own.cam,0x168),valid,valid?meters(mark):-1.f,nav.reason,rayReason,grid.n,u,lastContact?t-lastContact:-1.);
  }
  return true;
 }
