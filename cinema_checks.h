// Integration fixture inside exerciseMission: fake grid, camera, engine and real tick path.
{
 Config prior=cfg;
 cfg.Cinema=1;cfg.Delay=3;cfg.Shells=8;
 mem<float>(c,0x168)=82;
 for(int round=0;round<4;round++){
  int startCount=fired;
  tap(cfg.RequestKey);obs.begin=now()-1.2;tick();mem<V>(root,0xa0)=obs.eye;basis(root,cfg.angle);tick();
  tap(1);tap(VK_RETURN);
  CHECK(director.live&&strike.active&&view.active);
  testOffset+=.95;tick();testOffset+=.1;tick();
  printf("round %d fall %d drop %.2f unsafe %d target %.0f %.0f %.0f fov %.1f reason %s\n",round,director.falling,director.drop,director.unsafe,strike.center.x,strike.center.y,strike.center.z,mem<float>(c,0x168),rayReason);
  CHECK(director.falling&&director.drop>0&&mem<float>(c,0x168)<82);
  testOffset+=1.74;tick();CHECK(director.slow&&scale()<.4f);
  if(round==1){
   director.probe=0;surface=0;tick();surface=13;
   CHECK(director.unsafe&&!director.falling&&dist(obs.eye,director.start)<1);
   tap('Y');CHECK(!strike.active&&!director.live&&scale()==.85f);continue;
  }
  if(round==2){tap(2);CHECK(!director.live&&strike.active&&scale()==.85f);}
  testOffset+=.26;tick();
  CHECK(strike.index==1&&scale()==.85f);
  if(round!=2){
   CHECK(director.first&&strike.next-now()>1.);
   testOffset+=.85;tick();CHECK(strike.index==1&&mem<float>(c,0x168)>82);
  }
  if(round==3){mem<float>(c,0x168)=94;tap('Y');CHECK(mem<float>(c,0x168)==94);continue;}
  for(int i=1;i<8;i++){testOffset+=1.2;tick();}
  CHECK(!strike.active&&fired==startCount+8);
  testOffset+=3.2;tick();CHECK(!own.active&&mem<float>(c,0x168)==82);
 }
 cfg=prior;
 puts("PASS first descent, slow, pullback interval, cancel, skip, all 8 hits and foreign FOV");
}
{
 Route route;route.length=60;route.width=16;
 for(int degrees=0;degrees<=360;degrees+=5){
  route.turn(5);
  CHECK(route.inside(route.at(30,8),0,60)&&!route.inside(route.at(30,8.2f),0,60));
  CHECK(!route.inside(route.at(-1),0,60)&&!route.inside(route.at(61),0,60));
  AirGroup fleet;fleet.wings.resize(3);
  for(int i=0;i<3;i++){
   auto& wing=fleet.wings[i];wing.vee(i?3:1,25);wing.offset.x=i==1?-80.f:i==2?80.f:0;
  }
  fleet.update(route,10,45,1);auto before=fleet;
  fleet.update(route,50,45,1);
  int n=0;
  for(int i=0;i<3;i++)for(size_t j=0;j<fleet.wings[i].craft.size();j++){
   auto shiftVector=fleet.wings[i].craft[j].world-before.wings[i].craft[j].world;
   CHECK(dist(shiftVector,route.forward*(40*cfg.UnitsPerMeter))<.01f);++n;
  }
  CHECK(n==7);fleet.clear();CHECK(fleet.wings.empty());
 }
 for(int fps:{30,60,120,144})for(int repeat=0;repeat<110;repeat++){
  Sortie s;s.reset();s.choice=1;s.route=route;s.start(1);
  int crossed=0;float prev=-100;
  for(int i=0;i<fps*9;i++){
   s.move(1.7+double(i)/fps);
   if(s.along>=0&&prev<0)++crossed;
   if(s.along>=60&&prev<60)++crossed;
   CHECK(s.firing==(s.along>=0&&s.along<60));
   prev=s.along;
  }
  CHECK(crossed==2);s.reset();s.reset();CHECK(!s.locked&&s.group.wings.empty());
 }
 FirePlan plan;plan.add({0,0,0},10);Framing close,spread;
 close.fit(plan,1.777f,80);plan.add({5200,2000,4300},6000);spread.fit(plan,2.4f,80);
 CHECK(dist(spread.eye,spread.center)>dist(close.eye,close.center));
 puts("PASS 360 degrees, corridor, 1+3+3, 440 runs at 30/60/120/144 FPS, spread framing");
}
{
 Config prior=cfg;
 alignas(16) BYTE signal[64]{},effect[0x150]{};
 alignas(16) char tag[]="WFS030_BatterySignal";
 alignas(16) BYTE sparkForm[0x150]{};
 mem<U>(P(sparkForm),0x14)=0xfe001808;mem<BYTE>(P(sparkForm),0x1a)=0x5a;
 P a=P(signal),forms[]{obj,P(effect),P(sparkForm)};
 mem<Array>(P(db),0x68+24*0x0b)={&a,1,0,1,0};
 mem<U>(a,0x14)=0xfe001800;mem<BYTE>(a,0x1a)=0x0b;mem<P>(a,0x20)=P(tag);
 mem<Array>(P(db),0x68+24*0x5a)={forms,3,0,3,0};
 mem<U>(P(effect),0x14)=0xfe001803;mem<BYTE>(P(effect),0x1a)=0x5a;mem<float>(P(effect),0x128)=165;
 CHECK(explosion(true)==P(effect)&&mem<float>(P(effect),0x120)==cfg.GunDamage);
 // Validate the world command handshake with actual TESGlobal layout fixtures.
 {
  alignas(16) BYTE globalData[bus::Size][64]{};
  alignas(16) char globalNames[bus::Size][64]{};
  P globalPtrs[bus::Size+1]{a};
  for(int i=0;i<bus::Size;i++){
   P address=P(globalData[i]);globalPtrs[i+1]=address;
   strcpy_s(globalNames[i],bus::names[i]);
   mem<U>(address,0x14)=0xfe001810+i;mem<BYTE>(address,0x1a)=0x0b;
   mem<P>(address,0x20)=P(globalNames[i]);
  }
  mem<Array>(P(db),0x68+24*0x0b)={globalPtrs,bus::Size+1,0,bus::Size+1,0};
  auto& ch=bus::channel;
  CHECK(ch.bindForms());
  {
   alignas(16) BYTE fakeRef[0x110]{},object[0x28]{},loaded[0x18]{},table[0x288]{};
   P ptrRef=P(fakeRef);auto oldRefs=mem<Array>(cell,0x70);
   mem<Array>(cell,0x70)={&ptrRef,1,0,1,0};
   mem<P>(ptrRef)=P(table);mem<P>(P(table),0x280)=base+0x4f4640;
   mem<U>(ptrRef,0x14)=0xff000108;mem<BYTE>(ptrRef,0x1a)=0x40;
   mem<P>(ptrRef,0xe0)=P(object);mem<U>(P(object),0x14)=0xfe001806;
   mem<P>(ptrRef,0xf0)=P(loaded);mem<P>(P(loaded),8)=P(object);
   auto oldWorld=own.world;own.world=mem<P>(cell,0xc8);
   int before=fired;
   for(int n=0;n<120;n++){
    rocket.begin({2000,2000,0});mem<V>(ptrRef,0xd0)=rocket.initial;
    director.falling=true;director.shell={2000,2000,500};
    ch.write(bus::RocketReady,-2);rocket.step(1);CHECK(!rocket.frames);
    ch.write(bus::RocketReady,rocket.token);rocket.step(2);
    CHECK(rocket.frames==1&&dist(mem<V>(ptrRef,0xd0),director.shell)==0);
    rocket.stop(true);rocket.stop();CHECK(!ch.read(bus::RocketCmd));
   }
   CHECK(rocketMoves==240&&before==fired);
   director={};mem<Array>(cell,0x70)=oldRefs;own.world=oldWorld;
   puts("PASS 120 native missile fixture runs, missing mesh, motion, repeated release, no damage");
  }
  Route r;r.center={2000,2000,0};r.width=10;r.length=20;r.altitude=16;
  for(int n:{1,3}){
   CHECK(aircraft.spawn(r,n,0,20,8,true,10));
   CHECK(ch.read(bus::Count)==n&&ch.read(bus::Y0)==1300&&ch.read(bus::EndY0)==2700);
   if(n==3){CHECK(ch.read(bus::X1)<2000&&ch.read(bus::X2)>2000);}
   ch.write(bus::Status,-2);aircraft.update(10.2);CHECK(!aircraft.started);
   ch.write(bus::ReadX,2000);ch.write(bus::ReadY,1300);ch.write(bus::ReadZ,1120);
   ch.write(bus::Status,aircraft.token);aircraft.update(10.5);
   CHECK(aircraft.started&&ch.read(bus::Go)==aircraft.token);
   ch.write(bus::ReadY,1650);aircraft.update(11.2);CHECK(aircraft.moved);
   aircraft.update(15.);CHECK(!aircraft.active&&!ch.read(bus::Command));
  }
  rotors::available=true;
  CHECK(aircraft.spawn(r,3,0,20,8,true,12));
  CHECK(ch.read(bus::Angle)>=360);
  ch.write(bus::Status,-2);aircraft.update(14.4);
  CHECK(ch.read(bus::Angle)<360&&aircraft.active&&!rotors::monitor.enabled);
  ch.write(bus::ReadY,ch.read(bus::Y0));ch.write(bus::Status,aircraft.token);aircraft.update(14.6);
  CHECK(aircraft.started);aircraft.stop("fixture");rotors::available=false;
  CHECK(aircraft.spawn(r,1,0,0,0,true,16));aircraft.update(21);CHECK(!aircraft.active);
  CHECK(aircraft.spawn(r,1,0,0,0,true,22));ch.write(bus::Status,-2);aircraft.update(27);CHECK(!aircraft.active);
  cfg.DevTests=true;
  for(int n=1;n<=7;n++){
   testKeys[VK_CONTROL]=testKeys[VK_SHIFT]=testKeys[cfg.testKeys[n-1]]=true;
   CHECK(testEdge()==n&&testEdge()==0);
   testKeys[cfg.testKeys[n-1]]=false;CHECK(!testEdge());
  }
  testKeys[VK_CONTROL]=testKeys[VK_SHIFT]=false;cfg.DevTests=false;
  releaseAudit={};
  puts("PASS TEST01-07 key edges, globals, single and V commands, movement readback, missing 3D timeout");
  own.world=mem<P>(cell,0xc8);sortie.route=r;
  mem<Array>(cell,0x70)={&ref,1,0,1,0};mem<U>(ref,0x14)=0xff001234;
  mem<V>(ref,0xd0)=r.center;hostileTestTarget=true;cfg.PlayerDamage=1;strike.preview=false;
  for(int stage=0;stage<4;stage++){
   cfg.DirectFallback=stage==3;
   sortie.covered=0;gunAudit.begin(r);gunAudit.scan(20,now());
   CHECK(ch.read(bus::High0)==-256&&ch.read(bus::Low0)==4660);
   ch.write(bus::Before0,150);ch.write(bus::State0,2);
   CHECK(gunAudit.process(now()+.1)&&gunAudit.placed==1&&gunAudit.damaged==0);
   CHECK(gunAudit.process(now()+.8)&&ch.read(bus::State0)==3);
   if(stage!=2){ch.write(bus::After0,stage==1?0.f:150.f);ch.write(bus::Dead0,float(stage==1));ch.write(bus::State0,4);}
   if(stage==3){
    CHECK(gunAudit.process(now()+2)&&ch.read(bus::State0)==5);
    ch.write(bus::State0,6);CHECK(gunAudit.process(now()+2.1));
    CHECK(gunAudit.process(now()+2.8));ch.write(bus::After0,0);ch.write(bus::Dead0,1);ch.write(bus::State0,4);
    CHECK(!gunAudit.process(now()+3)&&gunAudit.damaged==1&&gunAudit.fatal==1);
    gunAudit.finish("mock retry");cfg.DirectFallback=false;continue;
   }
   CHECK(!gunAudit.process(now()+2));
   CHECK(gunAudit.unknown==(stage==2)&&gunAudit.damaged==(stage==1)&&gunAudit.fatal==(stage==1));
   gunAudit.finish("mock");
  }
  mem<Array>(cell,0x70)={};hostileTestTarget=false;cfg.PlayerDamage=prior.PlayerDamage;
  own.world=0;bus::channel={};mem<Array>(P(db),0x68+24*0x0b)={&a,1,0,1,0};
  puts("PASS HP handshake fixture: unchanged, measured loss+death, unknown after timeout");
 }
 cfg.Cinema=1;cfg.Length=26;cfg.Width=10;cfg.FlightHeight=30;cfg.FriendlyDamage=0;
 for(int round=0;round<6;round++){
  int before=fired;int priorFX=cosmetic;
  tap(cfg.RequestKey);sortie.menu=true;transition(Phase::Selecting);prisma.showing=true;
  tap(VK_DOWN);CHECK(sortie.air());tap(VK_RETURN);CHECK(!sortie.menu);
  obs.begin=now()-1.2;tick();mem<V>(root,0xa0)=obs.eye;basis(root,89);
  tick();
  if(round==0){tap(2);CHECK(sortie.menu);tap('Y');CHECK(!own.active);continue;}
  tap(1);CHECK(sortie.locked&&strike.active&&sortie.group.wings[0].craft.size()==3);
  if(round==1){tap('Y');CHECK(!strike.active&&sortie.group.wings.empty());continue;}
  V frozen=sortie.route.center;
  mem<Array>(cell,0x70)={&ref,1,0,1,0};
  mem<U>(ref,0x14)=0xbee;mem<U>(ref,0x2d0)=0;
  mem<V>(ref,0xd0)=sortie.route.ground(10);
  hostileTestTarget=round!=3;
  if(round==4)tap(2);
  CHECK(sortie.ingress>=12&&sortie.ingress<=cfg.Ingress);
  testOffset+=.7+sortie.ingress/cfg.Velocity+.39;tick();
  CHECK(dist(sortie.route.center,frozen)==0&&sortie.firing);
  CHECK(round==4||sortie.failedView);
  CHECK(sortie.cannon.total==3&&cosmetic>priorFX);
  CHECK(!director.live);
  auto count=sortie.cannon.total;
  cfg.Cannon=false;fly(player(),now());cfg.Cannon=true;
  CHECK(sortie.cannon.total==count);
  if(round==5){tap('Y');CHECK(!strike.active&&!own.active&&sortie.group.wings.empty());}
  else{
   mem<V>(ref,0xd0)=sortie.route.ground(20);
   testOffset+=.42;tick();testOffset+=4;tick();testOffset+=2;tick();
   CHECK(!strike.active&&!own.active&&sortie.group.wings.empty());
  }
  CHECK(fired-before==(round==3?0:1));
  mem<Array>(cell,0x70)={};hostileTestTarget=false;
 }
 mem<Array>(P(db),0x68+24*0x0b)={};
 mem<Array>(P(db),0x68+24*0x5a)={&obj,1,0,1,0};
 CHECK(!explosion(true));cfg=prior;
 puts("PASS menu, route lock, live mock gun EXPL, dedup, neutral, cancel, skip and cleanup");
}
{
 Config savedSettings=cfg;
 cfg.Ships=3;cfg.Spacing=25;cfg.Ingress=80;cfg.Velocity=30;
 auto previousObservation=obs;auto originalView=view;
 own.world=0; // unavailable terrain, no extra cell loading
 for(float ratio:{16.f/9,21.f/9}){
  float minSpan=100,maxSpan=0;
  for(float spacing:{25.f,45.f})for(int bearing=0;bearing<360;bearing+=30){
   cfg.Spacing=int(spacing);
   Sortie flight;flight.reset();flight.choice=1;flight.route.length=55;
   flight.route.altitude=32;flight.route.turn(float(bearing));flight.start(100);
   director.live=true;director.start={0,0,5000};director.baseline=80;director.basePitch=1;
   for(int step=0;step<=270;step++){
    double when=flight.launch+step/60.;
    flight.move(when);flight.cameraStep(when,0);
    flight.aspect=ratio;
    if(!flight.firing)continue;
    V forward=flight.route.center-obs.eye;
    CHECK(directionTo(obs.eye,flight.route.center,forward)&&finiteVec(obs.eye));
    V actual={sinf(director.yaw)*cosf(own.pitch),cosf(director.yaw)*cosf(own.pitch),-fabsf(sinf(own.pitch))};
    CHECK(dotV(actual,forward)>.999f);
    float pitch=asinf(-forward.z)/rad;
    CHECK(pitch>30&&pitch<45&&flight.range>180);
    V right={forward.y,-forward.x,0};CHECK(unit(right));
    V up={forward.z*right.y,-forward.z*right.x,hypotf(forward.x,forward.y)};
    float lo=10,hi=-10;
    for(auto bird:flight.group.wings[0].craft){
     V rel=(bird.world-obs.eye)*(1/cfg.UnitsPerMeter)+V{0,0,3.5f};
     float depth=dotV(rel,forward);CHECK(depth>cfg.AirMinimum);
     float halfHeight=depth*tanf(40*rad)/ratio;
     CHECK(abs(dotV(rel,right))+13<halfHeight*ratio);
     CHECK(abs(dotV(rel,up))+13<halfHeight);
     lo=min(lo,(dotV(rel,up)-13)/(2*halfHeight));
     hi=max(hi,(dotV(rel,up)+13)/(2*halfHeight));
    }
    if(spacing==25){minSpan=min(minSpan,hi-lo);maxSpan=max(maxSpan,hi-lo);}
   }
   float oldRange=flight.range*flight.ratio;
   for(int j=1;j<=30;j++)flight.cameraStep(flight.launch+4.5+j/60.,j==1?-3.f:0.f);
   CHECK(flight.range*flight.ratio>oldRange);
   auto originalCenter=flight.route.center;double stepTime=flight.launch+6;
   flight.move(flight.launch+3);
   flight.inputZoom(300,false);
   for(int k=0;k<180;++k)flight.cameraStep(stepTime+k/60.,0);
   CHECK(flight.ratio==cfg.ZoomLo&&finiteVec(obs.eye)&&dist(originalCenter,flight.route.center)==0);
   for(auto& craft:flight.group.wings[0].craft)CHECK(dist(obs.eye,craft.world)>=cfg.AirMinimum*cfg.UnitsPerMeter-.5f);
   flight.inputZoom(-300,false);
   for(int k=0;k<180;++k)flight.cameraStep(stepTime+3+k/60.,0);
   CHECK(flight.ratio==cfg.ZoomHi&&finiteVec(obs.eye));
   director={};
  }
  printf("PASS V framing aspect=%.2f predicted hull envelope %.1f..%.1f percent\n",ratio,minSpan*100,maxSpan*100);
 }
 cfg=savedSettings;obs=previousObservation;view=originalView;own.pitch=0;
}
