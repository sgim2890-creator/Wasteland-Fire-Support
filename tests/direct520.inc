{
 using Rig520=terminal::Pose514;
 using Native520=terminal::Arm::Native;
 auto trans520=[](Native520 x)->pd04::Transform{return {{x.x,x.y,x.z},x.p,x.scale};};
 const Native520 grip520=
#include "grip514.inc"
 ;
 for(int hz520:{60,120,165})for(int offset520=0;offset520<10;offset520++){
  terminal::Motion512 m520;
  bool dial520=false;
  float travel520=0;pd04::Vec initial520{};
  for(int k520=0;k520<=hz520*2.4;k520++){
   double u520=(k520+.1*offset520)/hz520;
   pd04::Transform left520{},right520{};
   for(int j520:{40,0,1,2,3,4})left520=left520.child(trans520(Rig520::key520(j520,u520)));
   for(int j520:{41,5,6,7,8,9,28,29,30})right520=right520.child(trans520(Rig520::key520(j520,u520)));
   auto pad520=left520.child(trans520(grip520));
   if(!k520)initial520=pad520.p;
   travel520=max(travel520,(pad520.p-initial520).length());
   auto digit520=right520.relative(pad520);
   CHECK(digit520.ok());
   if(u520>.66&&u520<1.36&&(digit520.p-pd04::Vec{6.51f,-1.75f,2.73f}).length()<2.35f)dial520=true;
   if(u520>1.13&&u520<2.1)m520.tapSample(digit520.point({.93f,0,0}),u520);
  }
  CHECK(travel520>5&&dial520&&m520.contact&&m520.lifted);
 }
 puts("PASS 520 FK direct clip with shipped grip, left travel/dial/contact/lift at 60/120/165 x10 offsets");
 Rig520 pose520;
 alignas(16) BYTE parent520[0x150]{},nodes520[42][0x150]{};
 P fp520=P(parent520),list520[42]{};
 mem<P>(fp520,0x128)=P(list520);mem<uint16_t>(fp520,0x130)=mem<uint16_t>(fp520,0x132)=42;
 pose520.collars520=pose520.captured=true;
 for(int i520=0;i520<42;++i520){
  auto &part520=pose520.joints[i520];part520.ptr=list520[i520]=P(nodes520[i520]);
  mem<P>(part520.ptr,0x28)=fp520;
  part520.entry=mem<Native520>(part520.ptr,0x30)=Rig520::clip520[0][i520];
  CHECK(part520.path.capture(fp520,part520.ptr));
 }
 for(int frame520=0;frame520<73;frame520++){
  CHECK(pose520.direct520(fp520,frame520/30.,1,"test"));
  for(int idx520=0;idx520<42;idx520++)
   CHECK(Rig520::diff(mem<Native520>(list520[idx520],0x30),Rig520::clip520[frame520][idx520])<.001f);
 }
 mem<Native520>(list520[9],0x30).p.x=77.f;
 pose520.release(fp520);pose520.release(fp520);
 CHECK(mem<Native520>(list520[9],0x30).p.x==77.f);
 CHECK(Rig520::diff(mem<Native520>(list520[4],0x30),Rig520::clip520[0][4])<.001f);
 for(int sample522:{71,72,25,42,60}){
  const auto& arm522=Rig520::clip520[sample522];
  CHECK(Rig520::nearLow522(arm522[0],arm522[1],arm522[4])==(sample522>=71));
 }
 for(int fps522:{60,120,144,165}){
  for(int i=0;i<42;i++)mem<Native520>(list520[i],0x30)=pose520.joints[i].entry=Rig520::clip520[25][i];
  for(int f=0;f<=int(.17*fps522)+1;f++){
   float w522=terminal::Motion512::ease(double(f)/fps522,0,.17);
   CHECK(pose520.direct520(fp520,0,w522,"lowerTest",Rig520::Blend522::LiveLower));
  }
  CHECK(Rig520::diff(mem<Native520>(list520[4],0x30),Rig520::clip520[0][4])<.001f);
  for(int i=0;i<42;i++)mem<Native520>(list520[i],0x30)=Rig520::clip520[1][i];
  for(int f=0;f<=int(.105*fps522)+1;f++){
   float w522=terminal::Motion512::ease(double(f)/fps522,0,.105);
   CHECK(pose520.direct520(fp520,0,w522,"handoffTest",Rig520::Blend522::Graph));
  }
  pose520.release(fp520);
  CHECK(Rig520::diff(mem<Native520>(list520[9],0x30),Rig520::clip520[1][9])<.001f);
  CHECK(pose520.saveExit522(fp520));
  CHECK(pose520.direct520(fp520,0,0,"holdLow",Rig520::Blend522::Raise));
  CHECK(!pose520.graphReturned523());
  for(int f=0;f<=int(.215*fps522)+1;f++){
   float w522=terminal::Motion512::ease(double(f)/fps522,0,.215);
   for(int i=0;i<42;i++){
    auto live523=Rig520::clip520[32][i];live523.p.x+=w522;
    mem<Native520>(list520[i],0x30)=live523;
   }
   CHECK(pose520.direct520(fp520,0,w522,"raiseTest",Rig520::Blend522::Raise));
  }
  CHECK(pose520.graphReturned523());
  for(int i=0;i<42;i++){
   auto live523=Rig520::clip520[32][i];live523.p.x+=1;
   CHECK(!memcmp(&live523,&mem<Native520>(list520[i],0x30),sizeof(live523)));
  }
  pose520.release(fp520);
 }
 puts("PASS 523 moving target, 42-joint entry, graph handoff and return, 60/120/144/165 Hz");
 list520[3]=0;CHECK(!pose520.direct520(fp520,.2,1,"test"));
 puts("PASS 520 all 73 keys x42 mock local nodes, stale path, foreign write, release twice");
}
