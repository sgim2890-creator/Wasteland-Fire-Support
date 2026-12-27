{
 using S=terminal::Step;
 CHECK(!terminal::Session::unstable(3,2,false));
 CHECK(terminal::Session::unstable(3,2,true));
 for(unsigned g:{4u,5u,6u,7u,8u})CHECK(terminal::Session::unstable(3,g,false));
 for(unsigned d:{1u,2u,4u})CHECK(terminal::Session::unstable(d,2,false));
 for(int vm=-10;vm>=-17;--vm)CHECK(strcmp(terminal::Session::vmFault(vm),"equipment script incompatible or failed"));
 for(int hz:{60,120,144,165,240}){
  terminal::Motion507 sample;
  for(int i=0;i<=hz*2;i++){
   int trackIndex=i*30/hz;
   CHECK(sample.observe(terminal::Motion507::curve[trackIndex],double(i)/hz,false));
  }
  CHECK(sample.frame>=58);
 }
 for(int hz:{60,120,144,165,240}){
  for(int n=0;n<30;n++){
   terminal::Flow f;terminal::Evidence e;
   f.dial=f.swipe=f.signal=true;f.test=n%5;
   if(f.test==2)f.dial=f.swipe=false;
   if(f.test==3)f.swipe=false;
   if(f.test==4)f.dial=false;
   f.change(S::Lower,0);
   double stowing=0;
   for(int j=1;j<hz*18;j++){
    double t=double(j)/hz;
    bool open=t>.88&&f.step!=S::Stow;
    e.sample(t,open,open,true,{0,float(min(t,1.)*10),0});
    auto before=f.step;
    f.advance(t,e,true,true,true,!open);
    if(f.step==S::Stow&&before!=S::Stow)stowing=t;
    if(f.step==S::Done)break;
    CHECK(f.step!=S::Failed&&!f.mayEnter());
   }
   CHECK(f.step==S::Done&&f.mayEnter()==(f.test==0));
   if(!f.test){CHECK(stowing>=6.&&stowing<6.15);}
   if(f.test==1){CHECK(stowing>=14&&stowing<14.15);}
   if(f.test==2){CHECK(stowing>=12&&stowing<12.15);}
  }
 }
 for(int i=0;i<4;i++){
  terminal::Flow bad;terminal::Evidence e;bad.change(S::Draw,0);
  for(int k=1;k<250;k++){
   double t=k/60.;
   e.sample(t,i!=0,i!=1,i!=2,{0,float(t*10),0});
   if(i==3&&bad.step==S::Hold)e.menu=false;
   bad.advance(t,e,false,false,false,false);
  }
  CHECK(bad.step==S::Failed&&!bad.mayEnter());
 }
 for(S step:{S::Dial,S::Swipe,S::Signal,S::Stow}){
  terminal::Flow f;terminal::Evidence e;e.menu=e.projected=true;f.step=step;f.signal=true;
  f.advance(4,e,false,false,false,false);
  CHECK(f.step==S::Failed&&!f.mayEnter());
 }
 puts("PASS 150 gated sequences 60-240Hz, 10s hold, independent modes, no menu / mesh / motion / interrupted / failed gesture / peak / close");
 terminal::View::expected=45;terminal::View::painted("44");CHECK(!terminal::View::ack);
 terminal::View::painted("45");CHECK(terminal::View::ack==45);terminal::ui.hide();
 terminal::View::painted("45");CHECK(!terminal::View::ack);
 terminal::ScreenTracker::XY q[]={{.1f,.2f},{.8f,.1f},{.9f,.95f},{.2f,.9f}};
 CHECK(terminal::ScreenTracker::valid(q));swap(q[0],q[1]);CHECK(!terminal::ScreenTracker::valid(q));
 for(int i=0;i<32;i++){
  terminal::Session mock;
  mock.actor=p;mock.cell=mem<P>(p,0xb8);mock.id=sessionId;mock.started=now();mock.level=2;
  CHECK(mock.input.prepareLayer()&&mock.input.blockLayer());
  mock.native=true;mock.id=sessionId+1;
  if(i%2){CHECK(mock.update(p,mock.started+.4)==terminal::Result::Cancel);}
  else CHECK(mock.update(p,mock.started+3.3)==terminal::Result::Cancel);
  mock.release();mock.release();CHECK(!mock.input.locked&&!mock.input.layer&&flags[0]==0x05bf0000ffffULL);
 }
 Ownership residual;residual.touchedTimer=true;residual.old=residual.entryTarget=.85f;
 residual.entryGain=.85f;residual.owned=.085f;setterGain=.85f;
 timeChange(0,.7225f,true);CHECK(residual.resetResidual()&&scale()==.85f);
 CHECK(!residual.resetResidual());
 puts("PASS terminal stale session and JS, LCD winding, 32 input cycles, owned timer");
}
{
 P pages=P(VirtualAlloc(nullptr,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
 DWORD prev{};
 CHECK(pages&&VirtualProtect((void*)(pages+4096),4096,PAGE_READONLY,&prev));
 CHECK(ReadRegions{}.has(pages+4080,0x2d4));
 CHECK(VirtualProtect((void*)(pages+4096),4096,PAGE_NOACCESS,&prev));
 CHECK(!ReadRegions{}.has(pages+4080,0x2d4));
 CHECK(VirtualFree((void*)pages,0,MEM_RELEASE));
 auto dir=terminal::Gesture::spin({1,0,0},{0,1,0},1.57079633f);
 CHECK(abs(dir.z+1)<.001&&abs(dir.length()-1)<.001);
 puts("PASS memory range boundary, no-access rejection and joint math");
}
{
 using Mat=terminal::Arm::Native;
 alignas(16) BYTE parentData[0x140]{},childData[0x140]{};
 P parentNode=P(parentData),childNode=P(childData),children[]={childNode};
 mem<P>(childNode,0x28)=parentNode;
 mem<P>(parentNode,0x128)=P(children);
 mem<uint16_t>(parentNode,0x130)=mem<uint16_t>(parentNode,0x132)=1;
 Mat initial{{1,0,0},0,{0,1,0},0,{0,0,1},0,{},1};
 mem<Mat>(parentNode,0x70)=mem<Mat>(childNode,0x30)=initial;
 terminal::Gesture::Part knobFixture;
 knobFixture.node=childNode;CHECK(knobFixture.path.capture(parentNode,childNode));
 for(int i=0;i<120;i++){
  CHECK(knobFixture.set(parentNode,{0,1,0},.52f));
  CHECK(mem<Mat>(childNode,0x70).x.x<.9f);
  knobFixture.undo(parentNode);knobFixture.undo(parentNode);
  CHECK(!memcmp(&mem<Mat>(childNode,0x30),&initial,sizeof initial));
 }
 CHECK(knobFixture.set(parentNode,{0,1,0},.52f));
 mem<Mat>(childNode,0x30).x.x=.97f;knobFixture.undo(parentNode);
 CHECK(mem<Mat>(childNode,0x30).x.x==.97f);
 puts("PASS 120 synthetic knob pose updates and restores, external animation preserved");
}

{
 using Rig=terminal::FieldRig;
 using Q=Rig::Vec;
 Rig rig;
 CHECK(!rig.visibilityGate(false,true));
 CHECK(!rig.visibilityGate(true,false));
 CHECK(rig.visibilityGate(true,true)&&rig.visibilityGate(true,false));
 CHECK(!rig.visibilityGate(false,false)&&!rig.visibilityGate(true,false));
 for(int k=0;k<720;k++){
  float theta=float(k)*.01745329f;
  Q goal{18*cosf(theta),18*sinf(theta),3},joint{};
  CHECK(Rig::elbow({},goal,{0,0,-1},13,15,joint));
  CHECK(abs(joint.length()-13)<.001f&&abs((goal-joint).length()-15)<.001f);
  CHECK(!Rig::elbow({},goal,{0,0,-1},5,6,joint));
 }
 for(int which:{5,6}){
  terminal::Flow f;f.test=which;f.change(terminal::Step::Hold,0);
  terminal::Evidence e;e.menu=e.projected=true;
  f.advance(9.99,e,false,false,false,false);CHECK(f.step==terminal::Step::Hold);
  f.advance(10.01,e,false,false,false,false);CHECK(f.step==terminal::Step::Stow&&!f.mayEnter());
 }
 alignas(16) BYTE carrier[0x140]{},child[0x140]{};
 P fp=P(carrier),body=P(child),list[]={body};
 mem<P>(body,0x28)=fp;mem<P>(fp,0x128)=P(list);
 mem<uint16_t>(fp,0x130)=mem<uint16_t>(fp,0x132)=1;
 auto& device=rig.j[Rig::Device];device.node=body;CHECK(device.path.capture(fp,body));
 for(int k=0;k<32;k++){
  rig.shown=true;mem<U>(body,0x108)=14;
  rig.reset(fp,true);rig.reset(fp,true);
  CHECK(!rig.shown&&mem<U>(body,0x108)==15);
  device.hide();rig.reset(fp,true);CHECK(mem<U>(body,0x108)==15);
  mem<U>(body,0x108)=14;device.hide();CHECK(mem<U>(body,0x108)==15);
  rig.reset(fp,true);CHECK(mem<U>(body,0x108)==14);
 }
 puts("PASS Field-05 720 two-bone targets + unreachable rejection, visual gate, 10s interlock, 32 cull cycles");
}

{
 auto prior=terminal::opt.chord;
 terminal::opt.chord=true;
 for(int k=0;k<16;k++)CHECK(terminal::modelChord(k&1,k&2,k&4,k&8)==(k==3));
 terminal::opt.chord=false;
 CHECK(!terminal::modelChord(true,true,false,false));
 terminal::opt.chord=prior;
 puts("PASS Ctrl+request probe requires fresh edge, ignores other modifiers and disabled shortcut");
}

{
 using Rig=terminal::FieldRig;
 CHECK(abs(Rig::localMarkers.grip.x+8.33f)<.001f);
 CHECK(abs(Rig::localMarkers.pin.y+1.75f)<.001f);
 for(int i=0;i<360;++i){
  Rig::T pose{pd04::rotate(5,float(i),-8),{9,21,-4},.87f};
  auto anchors=Rig::markers(pose);
  CHECK((anchors.grip-pose.point({-8.33f,0,0})).length()<.001f);
  CHECK((anchors.pin-pose.point({6.51f,-1.75f,2.73f})).length()<.001f);
  CHECK(abs((anchors.end-anchors.start).length()-7.49f*.87f)<.001f);
 }
 terminal::Session isolated;
 isolated.flow.dial=isolated.flow.swipe=isolated.flow.signal=true;
 isolated.isolateModel("unreachable elbow");
 isolated.flow.step=terminal::Step::Done;
 CHECK(!isolated.flow.mayEnter()&&!isolated.flow.dial&&!isolated.flow.swipe&&!isolated.flow.signal);
 puts("PASS Field-05 four fixed anchors without marker nodes, 360 poses, rejected arm blocks camera");
}
{
 using Fit=terminal::FitCamera;using Settings=terminal::Tune;
 using Rig=terminal::FieldRig;
 Settings controls;
 int cases=0;
 for(float fovValue:{40.f,65.f,80.f,95.f,110.f,130.f,145.f}){
  for(float aspectValue:{1.33333f,1.6f,1.77778f,2.38889f,3.55556f}){
   for(float clip:{.1f,5.f,12.f,24.f}){
    Fit opticsTest;opticsTest.tx=tanf(fovValue*.00872664626f);opticsTest.ty=opticsTest.tx/aspectValue;opticsTest.nearPlane=clip;
    auto calibrated=opticsTest.fit(controls);
    float x0=2,x1=-1,y0=2,y1=-1;
    for(int i=0;i<8;i++){
     auto pt=calibrated.point(Fit::corner(i));
     CHECK(pt.y>clip);
     auto uv=opticsTest.project(pt);
     x0=min(x0,uv.x);x1=max(x1,uv.x);y0=min(y0,uv.y);y1=max(y1,uv.y);
    }
    CHECK(x0>0&&x1<1&&y0>0&&y1<1&&abs(x0+x1-1)<.001f&&abs(y0+y1-1.1f)<.001f);
    CHECK(x1-x0<.551f&&(aspectValue>2.5f||x1-x0>.45f));
    terminal::ScreenTracker::XY quad[4]{};
    for(int i=0;i<4;i++)quad[i]=opticsTest.project(calibrated.point(Fit::lcdPoint(i)));
    CHECK(terminal::ScreenTracker::valid(quad));
    ++cases;
   }
  }
 }
 CHECK(cases==140);
 Fit opticsTest;
 for(int i=0;i<36000;++i){
  controls.set(3,float(i%360)-180);controls.set(4,float(i%270)-135);
  controls.set(5,float(i%90)-45);controls.set(6,.1f+float(i%40)/10);
  controls.set(2,-55);
  auto fitted=opticsTest.fit(controls);
  for(int k=0;k<8;k++)CHECK(fitted.point(Fit::corner(k)).y>opticsTest.nearPlane);
 }
 wchar_t fixture505[MAX_PATH]{};
 CHECK(GetTempFileNameW(L".",L"wfa",0,fixture505));
 controls.set(0,9.25f);controls.set(1,9999.f);controls.set(8,2.15f);
 CHECK(controls.io(true,fixture505));
 Settings restoredTune;
 CHECK(restoredTune.io(false,fixture505)&&restoredTune.v[0]==9.25f&&restoredTune.v[1]==50.f&&restoredTune.v[8]==2.15f);
 CHECK(DeleteFileW(fixture505));
 terminal::Adjustment adapter;adapter.initialized=true;
 adapter.begin(33,true);
 adapter.receive("32 0 9");adapter.receive("33 0 nan");adapter.receive("33 1 9.75");
 adapter.pump(33);CHECK(adapter.live.v[0]==0&&adapter.live.v[1]==9.75f);
 adapter.receive("33 16 0");adapter.pump(33);CHECK(!adapter.visible);
 adapter.receive("33 11 0");adapter.pump(33);CHECK(adapter.live.v[1]==0);
 adapter.end();adapter.receive("33 0 9");CHECK(!adapter.pump(33));
 puts("PASS Field-05 fit 140 lens combinations, 36000 near-plane rotations, INI roundtrip, stale callbacks");
}
{
 using Rig=terminal::FieldRig;
 using Mat=terminal::Arm::Native;
 alignas(16) BYTE parentData[0x140]{},childData[0x140]{};
 P parentNode=P(parentData),childNode=P(childData),children[]={childNode};
 mem<P>(childNode,0x28)=parentNode;
 mem<P>(parentNode,0x128)=P(children);
 mem<uint16_t>(parentNode,0x130)=mem<uint16_t>(parentNode,0x132)=1;
 Mat original505{{1,0,0},0,{0,1,0},0,{0,0,1},0,{},1};
 mem<Mat>(childNode,0x30)=original505;
 Rig rig505;
 auto& q505=rig505.j[Rig::Device];
 q505.node=childNode;CHECK(q505.path.capture(parentNode,childNode));
 rig505.shown=true;
 terminal::FitCamera fit505;terminal::Tune tune505;
 for(int i=0;i<45000;++i){
  rig505.reset(parentNode,false);
  if(i%1500==1499)mem<Mat>(childNode,0x30)=original505;
  auto pose505=fit505.fit(tune505);
  CHECK(rig505.write(Rig::Device,pose505)&&rig505.shown);
  CHECK(mem<Mat>(childNode,0x70).p.y>1);
 }
 CHECK(rig505.rewrites==30);
 rig505.reset(parentNode,true);rig505.reset(parentNode,true);
 CHECK(!rig505.shown&&!memcmp(&original505,&mem<Mat>(childNode,0x30),sizeof original505));
 puts("PASS Field-05 45000 synthetic carrier updates, 30 external resets detected, idempotent cleanup");
}

{
 terminal::Session::ConfirmEdge e;
 CHECK(!e.sample(true,true));
 for(int i=0;i<100;i++){
  CHECK(!e.sample(false,true));CHECK(!e.sample(true,false));CHECK(!e.sample(true,true));
  CHECK(!e.sample(false,true));CHECK(e.sample(true,true));CHECK(!e.sample(true,true));
 }
 puts("PASS 506 fresh human confirmation edges and stale key suppression");
}

{
 terminal::Session::Shell lease;
 alignas(16) BYTE data506[28][0x140]{};
 P base506=P(data506[27]),list506[27]{};
 mem<P>(base506,0x128)=P(list506);
 mem<uint16_t>(base506,0x130)=mem<uint16_t>(base506,0x132)=27;
 for(int i=0;i<27;i++){
  auto& ref506=i<23?lease.original[i]:lease.added[i-23];
  ref506.node=list506[i]=P(data506[i]);mem<P>(list506[i],0x28)=base506;
  CHECK(ref506.path.capture(base506,list506[i]));
  mem<U>(list506[i],0x108)=i==1||i>=23?15:14;
 }
 for(int n=0;n<100;n++){
  for(auto& j:lease.original)j.hide();
  lease.display=lease.authorized=false;lease.active=true;
  for(int i=23;i<25;i++)mem<U>(list506[i],0x108)&=~1u;
  CHECK(lease.valid(base506));
  lease.lcdMode(false);CHECK(lease.valid(base506));
  lease.lcdMode(true);CHECK(lease.valid(base506));
  mem<U>(list506[26],0x108)|=1u;CHECK(!lease.valid(base506));
  lease.restore(base506);lease.restore(base506);
  for(int i=0;i<27;i++)CHECK(mem<U>(list506[i],0x108)==(i==1||i>=23?15u:14u));
 }
 puts("PASS 506 native shell / LCD / interruption / restore x100 including initial culling");
}

{
 using Clip507=terminal::Motion507;
 for(int hz507:{60,120,144,165,240})for(double span507:{68./30.,5.}){
  Clip507 playback;
  for(int n=0;n<=int(span507*hz507);n++){
   double t507=double(n)/hz507,x=68*t507/span507;
   int j=min(67,int(x));
   auto point=Clip507::curve[j]*float(1-(x-j))+Clip507::curve[j+1]*float(x-j);
   playback.observe(point,t507,false);
  }
  CHECK(playback.frame>=66&&playback.samples>=35);
 }
 Clip507 stuck;
 for(int i=0;i<500;i++)stuck.observe(Clip507::curve[3],i*.016,false);
 CHECK(stuck.samples==1&&!stuck.observe({100,0,0},9.,false));
 terminal::Equipped507 snap{42,6,99,true},copy=snap;
 CHECK(snap.matches(copy));copy.rounds=5;CHECK(!snap.matches(copy));
 copy=snap;copy.form=43;CHECK(!snap.matches(copy));
 terminal::Session session507;
 session507.visualFrame=41;
 CHECK(session507.once(4,41)&&!session507.once(4,41)&&!session507.once(8,42));
 puts("PASS 507 baked Weapon tracks 60/120/144/165/240 Hz, still pose rejection, magazine checks and event dedup");
}
{
 static unsigned operations507[10]{};
 ticket::flags=15;
 ticket::api=+[](U op507,U,uint64_t)->uint64_t{
  if(op507>=10)return 0;
  ++operations507[op507];return op507==1?507:1;
 };
 CHECK(ticket::reserve(2)&&ticket::reserve(2)&&ticket::valid());
 ticket::close();ticket::close();
 CHECK(operations507[1]==1&&operations507[2]==0&&operations507[3]==1);
 CHECK(ticket::reserve(1)&&ticket::begin()&&ticket::begin());
 ticket::close();ticket::close();
 CHECK(operations507[1]==2&&operations507[2]==1&&operations507[3]==2);
 ticket::api=nullptr;ticket::flags=0;ticket::kind=0;
 puts("PASS 507 mock WCB reserve/cancel without cost, one commit after duplicate Begin");
}
