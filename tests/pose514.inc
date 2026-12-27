{
 terminal::Pose514 p514;
 CHECK(!p514.settled(true,1)&&!p514.settled(false,1.08)&&!p514.settled(true,1.15)&&p514.settled(true,1.27));
 p514.step(false,true);p514.step(false,true);CHECK(p514.pose==3);
 p514.step(false,false);p514.step(true,false);CHECK(p514.pose==2);
 for(int j514=0;j514<40;j514++)for(int i514=0;i514<7;i514++){
  auto a514=p514.poses[i514][j514],b514=p514.poses[0][j514];
  auto q514=terminal::Pose514::mix(b514,a514,.5f);
  pd04::Basis basis514{q514.x,q514.y,q514.z};
  CHECK(basis514.ok()&&q514.scale==1);
  CHECK((terminal::Pose514::mix(b514,a514,1).y-a514.y).length()<.0001);
 }
 puts("PASS 514 draw stability reset, pose keys debounce, 7x40 absolute pose rotations and SLERP");
}

{
 using Right515=terminal::Pose514;
 Right515::Sample js515[15]{};
 for(int f515=0;f515<=72;f515++){
  for(int i515=0;i515<15;i515++){
   auto &x515=Right515::fingers[f515][i515];
   pd04::Basis axes515{x515.x,x515.y,x515.z};
   CHECK(axes515.ok());
   js515[i515].ptr=reinterpret_cast<uintptr_t>(&x515)-0x30;
   if(f515)CHECK(Right515::diff(x515,Right515::fingers[f515-1][i515])<.42f);
  }
  CHECK(Right515::phaseFit(js515,float(f515))==float(f515));
  if(f515==25)CHECK(Right515::phaseFit(js515,28)==25);
 }
 puts("PASS 515 right 73 x 15 rotations, angular step and native timing fit");
}

{
 for(int z517=0;z517<100;z517++){
  terminal::Motion512 tap517;
  CHECK(!tap517.tapSample({3.12f,-1.70f,-1.04f},0));
  CHECK(!tap517.tapSample({3.12f,-3.31f,-1.04f},.01));
  CHECK(!tap517.tapSample({2.2f,-1.70f,-1.04f},.04));
  CHECK(!tap517.tapSample({3.12f,-1.15f,-1.04f},.05));
  CHECK(tap517.tapSample({3.12f,-1.72f,-1.04f},.07));
  CHECK(!tap517.tapSample({3.12f,-1.72f,-1.04f},.09)&&!tap517.lifted);
  CHECK(!tap517.tapSample({3.12f,-2.5f,-1.04f},.17)&&tap517.lifted);
  CHECK(tap517.touchedAt==.07);
  terminal::ArmMask517 mask;
  alignas(16) unsigned char shape517[0x150]{};
  auto ptr517=reinterpret_cast<uintptr_t>(shape517);
  auto &flags517=*reinterpret_cast<unsigned*>(shape517+0x108);
  auto &refs517=*reinterpret_cast<unsigned*>(shape517+8);
  flags517=0x41;refs517=2;
  mask.saved[0]={ptr517,0};mask.used=1;
  mask.restore();mask.restore();
  CHECK(flags517==0x40&&refs517==1);
 }
 puts("PASS 517 tap ordering, single contact, lateral and penetration rejection, lift, idempotent mask release x100");
}

{
 using Mask518=terminal::ArmMask517;
 for(int fps518:{60,120,165})for(int moving518:{0,1})for(int armed518:{0,1}){
  Mask518 m518;
  alignas(16) unsigned char raw518[5][0x150]{};
  uintptr_t ptr518[5]{};
  for(int i518=0;i518<5;i518++){
   ptr518[i518]=reinterpret_cast<uintptr_t>(raw518[i518]);
   *reinterpret_cast<unsigned*>(raw518[i518]+8)=1;
   *reinterpret_cast<unsigned*>(raw518[i518]+0x108)=i518==3?0x81:0x80;
  }
  for(int f518=0;f518<fps518;f518++){
   // Simulate animation un-culling a shape and replacing a glove mid-transition.
   int glove518=f518<fps518/2?0:4;
   if(moving518||f518%4==0)Mask518::set(ptr518[glove518],false);
   for(int i518:{glove518,1,2,3}){
    if(i518==2&&!armed518)continue;
    m518.own(ptr518[i518],1,1);
    CHECK(Mask518::culled(ptr518[i518]));
   }
   m518.pending=true;
  }
  CHECK(m518.reopened>0);
  m518.restore();m518.restore();
  for(int i518=0;i518<5;i518++){
   CHECK(*reinterpret_cast<unsigned*>(raw518[i518]+8)==1);
   CHECK(*reinterpret_cast<unsigned*>(raw518[i518]+0x108)==(i518==3?0x81u:0x80u));
  }
 }
 puts("PASS 518 simulated visibility ownership 60/120/165, stationary/moving, armed/unarmed, replacement and double restoration");
}

{
 using Gun519=terminal::ArmMask517;
 for(int bits519=0;bits519<=7;bits519++)
  CHECK(Gun519::eligible(bits519,true)==(bits519==4));
 for(int fps519:{60,120,165}){
  Gun519 guns519;guns519.gunOnly=true;
  alignas(16) unsigned char shapes519[9][0x150]{};
  for(int j=0;j<9;j++){
   *reinterpret_cast<unsigned*>(shapes519[j]+8)=1;
   *reinterpret_cast<unsigned*>(shapes519[j]+0x108)=j==8?0x81:0x80;
  }
  for(int frame519=0;frame519<3*fps519;++frame519){
   for(int j=0;j<9;j++){
    auto n519=reinterpret_cast<uintptr_t>(shapes519[j]);
    if(j==4&&frame519%4==0)Gun519::set(n519,false);
    if(Gun519::eligible(j==8?4:j,true))guns519.own(n519,1,4);
    CHECK(Gun519::culled(n519)==(j==4||j==8));
   }
  }
  CHECK(guns519.used==1);
  guns519.restore();guns519.restore();
  for(int j=0;j<9;j++){
   CHECK(*reinterpret_cast<unsigned*>(shapes519[j]+8)==1);
   CHECK(*reinterpret_cast<unsigned*>(shapes519[j]+0x108)==(j==8?0x81u:0x80u));
  }
 }
 puts("PASS 519 simulated pure weapon mask, shared skin excluded, ownership, 60/120/165");
}
#include "direct520.inc"

{
 using Session521=terminal::Session;
 for(int cost521:{16,21,70,146,203}){
  double a521=10.,b521=10.+cost521*.001;
  CHECK(!Session521::dispatch521(b521+.001,a521,b521));
  CHECK(Session521::dispatch521(b521+.016,a521,b521));
 }
 terminal::ArmMask517 m521;
 alignas(16) unsigned char bytes521[0x150]{};
 P p521=P(bytes521);
 mem<U>(p521,8)=1;
 m521.gunOnly=true;m521.own(p521,1,4);m521.pending=true;
 for(int k521=0;k521<500;k521++){
  m521.set(p521,false);m521.maintain521();
  CHECK(m521.culled(p521)&&m521.used==1&&mem<U>(p521,8)==2);
 }
 m521.restore();m521.maintain521();
 CHECK(!m521.culled(p521)&&mem<U>(p521,8)==1);
 puts("PASS 521 timer backlog rejected, 500 retained gun-only checks, no post-restore recull");
}

{
 terminal::Session j522;
 alignas(16) BYTE geom522[2][0x150]{};
 auto a522=P(geom522[0]),g522=P(geom522[1]);
 mem<U>(a522,8)=mem<U>(g522,8)=1;
 j522.mask517.own(g522,1,4);j522.mask517.pending=true;
 j522.sleeves522.own(a522,1,2);j522.sleeves522.pending=true;
 j522.endBridge522();
 CHECK(!j522.sleeves522.culled(a522)&&j522.mask517.culled(g522));
 j522.mask517.restore();j522.endBridge522();
 CHECK(!j522.mask517.culled(g522)&&mem<U>(g522,8)==1&&mem<U>(a522,8)==1);
 puts("PASS 522 independent arm and weapon cull lifetimes");
}
