{
 using namespace gunship;
 auto beforeGS=gs;auto beforeAnchor=obs.anchor;auto beforeWorld=own.world;auto beforeR=raven;
 auto beforeUnits=cfg.UnitsPerMeter;cfg.UnitsPerMeter=70;
 gs={};own.world=1;obs.anchor={2048,2048,0};raven={};raven.focus=obs.anchor;
 CHECK(gs.Range==500&&gs.MaxZoom==12&&gs.Duration==90);
 raven.activate(12);CHECK(raven.finish==102);
 gs.Endless=1;raven.activate(33);CHECK(isinf(raven.finish));gs.Endless=0;
 for(int hz:{60,120,144}){
  nav={};nav.center=obs.anchor;testKeys['W']=true;
  for(int j=0;j<hz;j++)nav.manual(double(j)/hz,1.f/hz,{},1,0);
  CHECK(abs(meters(nav.center)-33.82f)<.01f&&nav.center.x>2048);
  testKeys[VK_SHIFT]=true;
  for(int j=0;j<16*hz;j++)nav.manual(double(j)/hz,1.f/hz,{},1,0);
  CHECK(abs(meters(nav.center)-500)<.01f);
  gs.Range=1500;
  for(int j=0;j<12*hz;j++)nav.manual(double(j)/hz,1.f/hz,{},1,0);
  CHECK(abs(meters(nav.center)-1500)<.01f);
  testKeys[VK_SHIFT]=testKeys['W']=false;gs.Range=500;
  nav.travel(obs.anchor,0,0);nav.manual(2,.01f,{},0,1);
  CHECK(!nav.moving&&meters(nav.center)<.01f);
 }
 struct alignas(16) Block41{BYTE block[0x300]{};int xy[4]{};};
 static Block41 blocks[56];P ptrs[25]{};static P objects[25][320];
 for(int i=0;i<25;i++){
  auto& b=blocks[i];P cp=ptrs[i]=P(&b);b.xy[0]=i%5-2;b.xy[1]=i/5-2;
  mem<P>(cp,0xc8)=1;mem<P>(cp,0xd0)=1;mem<BYTE>(cp,0x44)=8;mem<P>(cp,0x50)=P(b.xy);mem<U>(cp,0x14)=i+1;
  fill_n(objects[i],320,P(&blocks[55]));mem<Array>(cp,0x70)={objects[i],320,0,320,0};
 }
 mem<P>(P(grid),0x18)=P(ptrs);mem<U>(P(grid),0x10)=5;
 {Grid g41;CHECK(g41.n==25&&reach(g41,obs.anchor,{1,0,0},60000)==10238);
  CHECK(reach(g41,obs.anchor,{-1,0,0},60000)==10238);
  CHECK(abs(reach(g41,obs.anchor,{.70710678f,.70710678f,0},60000)-14479.55f)<1);
  mem<BYTE>(ptrs[13],0x44)=0;
  CHECK(!covered(g41,obs.anchor,{9000,2048,0})&&reach(g41,obs.anchor,{1,0,0},60000)==2046);
  CHECK(!impactStillValid({{6000,2048,0},0,{2048,2048,7000}}));
  mem<BYTE>(ptrs[13],0x44)=8;}
 hostileTestTarget=true;
 for(int pop:{0,10,30}){
  for(int j=0;j<pop;j++){
   P unit=objects[12][j]=P(&blocks[25+j]);mem<U>(unit,0x14)=400+j;mem<BYTE>(unit,0x1a)=0x41;
   mem<P>(unit,0xf0)=unit;mem<V>(unit,0xd0)={500.f+2500*(j%2),float(1500+j),0};
  }
  for(int scanMode41:{0,1}){
   using Clock41=std::chrono::steady_clock;
   radar41.clear();raven.nextScan=0;vector<double> costs;costs.reserve(1800);double total41=0;
   for(int j=0;j<1860;j++){
    double stamp=5+j/60.;auto tic=Clock41::now();
    if(scanMode41)radar41.sample(p,stamp);else scanBaseline(p,stamp);
    double us=std::chrono::duration<double,std::micro>(Clock41::now()-tic).count();
    if(j>=60){costs.push_back(us);total41+=us;}
   }
   if(raven.enemies!=pop){Grid debugGrid;printf("scan mode=%d pop=%d found=%d grid=%u data=%d unit=%d hostile=%d focus=%.1f\n",scanMode41,pop,raven.enemies,debugGrid.n,debugGrid.regions.has(P(objects[12]),320*8),debugGrid.regions.has(objects[12][0],0x2d4),hostileTestTarget,raven.focus.x);} CHECK(raven.enemies==pop);
   sort(costs.begin(),costs.end());
   printf("BENCH41 scan v4.%d pop=%d us avg=%.3f p95=%.3f p99=%.3f max=%.3f\n",scanMode41,pop,total41/1800,costs[1709],costs[1781],costs.back());
  }
  CHECK(radar41.groups.size()==(pop?2u:0u));
  radar41.advance(p,39);CHECK(nav.moving==(pop>0));
  if(pop){
   U firstID=nav.target;radar41.advance(p,40);CHECK(nav.target!=firstID);
   DIMOUSESTATE2 motion{};motion.lX=30;nav.manual(40.1,.016f,motion,0,1);CHECK(!nav.moving);
   radar41.retire(firstID);CHECK(int(raven.contacts.size())==pop-1);
  }
 }
 mem<P>(P(grid),0x18)=P(&cell);mem<U>(P(grid),0x10)=1;
 auto priorSurface41=surface;surface=13;
 auto priorCell41=mem<P>(cell,0xc8),priorData41=mem<P>(cell,0xd0);
 BYTE priorState41=mem<BYTE>(cell,0x44);
 mem<P>(cell,0xc8)=mem<P>(cell,0xd0)=1;mem<BYTE>(cell,0x44)=8;
 RavenState::Round round41{{2048,2048,-3500},1,{2048,2048,7000}};
 CHECK(impactStillValid(round41));
 round41.point.z+=50;CHECK(!impactStillValid(round41));
 round41.point.z-=50;surface=0;CHECK(!impactStillValid(round41));
 surface=13;mem<BYTE>(cell,0x44)=4;CHECK(!impactStillValid(round41));
 mem<P>(cell,0xc8)=priorCell41;mem<P>(cell,0xd0)=priorData41;mem<BYTE>(cell,0x44)=priorState41;surface=priorSurface41;
 radar41.clear();nav={};hostileTestTarget=false;cfg.UnitsPerMeter=beforeUnits;
 obs.anchor=beforeAnchor;raven=beforeR;own.world=beforeWorld;gs=beforeGS;
 puts("PASS W41 grid holes, diagonals, zoom limits, navigation 60/120/144, timer, clusters, Tab, cancellation, retirement");
}
