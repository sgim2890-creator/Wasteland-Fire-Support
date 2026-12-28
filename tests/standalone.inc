{
 namespace st=standalone;
 const auto oldOpt=st::opt;const auto oldCfg=cfg;const auto oldGs=gs;const auto oldProgress=progress;
 auto oldBank=st::bank;
 Settings prefs;
 CHECK(prefs.apply("iCallMode = 5\niScoreEnabled = 1\niBypassPDA = 1\n"));
 CHECK(!st::opt.mode&&!st::opt.score&&st::opt.bypass);
 for(int policyTest=0;policyTest<5;policyTest++){st::opt.mode=policyTest;st::Bank freeBank;CHECK(freeBank.can(0,1));st::opt.score=1;CHECK(!freeBank.can(0,1));st::opt.score=0;}
 CHECK(prefs.apply("iCallMode=4\niScoreEnabled=1\niKillPoints=120\niHeadBonus=80\niLegendBonus=200\niArtDelay=12\niGunLimit=5\niHudOpacity=200\niPDA=0\niControlsAudio=0\niHoldMs=40\niFollow=0\niGSMovie=2\niVoiceOn=0\niRequest=4\n"));
 CHECK(st::opt.mode==4&&st::opt.hold==100&&st::opt.opacity==100&&!st::opt.pda&&!st::opt.sound&&st::opt.limit[2]==5);
 CHECK(cfg.RequestKey=='B'&&!cfg.Follow&&!cfg.radioVoice&&gs.Movie==2);
 st::Bank b;b.award(true,true,10);CHECK(b.data.points==400&&b.reason==3);
 st::opt.score=0;b.award(true,true,11);CHECK(b.data.points==400);
 st::opt={};CHECK(st::opt.mode==0);
 for(int modeST=0;modeST<=4;modeST++)for(U i=0;i<3;i++){
  st::opt.mode=modeST;st::opt.score=modeST>=2;b={};
  CHECK(b.can(i,1)==(modeST<2));
  for(int k=0;k<22;k++)b.award(false,false,2);
  auto before=b.data;
  auto token=b.call(1,i,0,3);CHECK(token&&!b.call(1,i,0,3)&&!b.call(2,i,token+1,3));
  CHECK(b.call(3,i,token,3)&&!memcmp(&before,&b.data,sizeof before));
  token=b.call(1,i,0,3);CHECK(b.call(2,i,token,3)&&b.call(2,i,token,3)&&b.call(3,i,token,3));
  CHECK(before.points-b.data.points==((modeST==2||modeST==4)?st::opt.cost[i]:0));
  CHECK(before.charges[i]-b.data.charges[i]==(modeST==3));
  CHECK(b.wait(i,3)==((modeST==1||modeST==4)?st::opt.delay[i]:0)&&!b.wait((i+1)%3,3));
  st::Bank copy;copy.restore(b.snapshot(5),40);CHECK(copy.wait(i,40)==b.wait(i,5)&&copy.data.points==b.data.points&&copy.data.charges[i]==b.data.charges[i]);
 }
 st::opt={};st::opt.mode=3;st::opt.score=1;st::opt.limit[0]=3;st::opt.limit[1]=2;b={};
 for(int n=0;n<16;n++)b.award(false,false,0);
 CHECK(b.data.charges[0]==3&&b.data.charges[1]==1&&b.data.earned[1]==700&&b.data.earned[2]==1600);
 st::WheelRC wh;wh.notch(1,0,10);wh.notch(1,1,12);wh.notch(1,2,14);CHECK(wh.delta==1);
 wh.notch(1,1,16);CHECK(wh.delta==2&&st::WheelRC::choice(0,-1,5)==2);
 wh.end(true);CHECK(!wh.delta&&!wh.eligible);
 st::opt={};st::bank={};cfg.Master=cfg.HUD=cfg.Overlay=cfg.Air=gs.Enable=1;cfg.prisma=true;
 st::route();CHECK(st::local&&ticket::localSelector());
 for(int roundST=0;roundST<4;roundST++)for(int i:{2,0,1,2}){
  CHECK(st::issue(i)==1&&quick::queued&&ticket::token&&ticket::kind==U(i));
  CHECK(ticket::valid()&&ticket::begin()&&ticket::begin());
  abortMission(i==2?"RAVEN released":"cancel");
  CHECK(!ticket::token&&!st::bank.token&&!quick::queued);
 }
 st::opt.score=1;
 auto legacyBalance=progress;
 deaths={{0xabc123,true,true},{0xabc123,true,true},{0xabc124,false,false}};killsPending=true;
 tick();CHECK(st::bank.data.points==400&&progress.charges==legacyBalance.charges&&progress.count==legacyBalance.count);
 st::noteHit(0xabc123,true);CHECK((st::hits[0xabc123%1024].load()>>32)==0xabc123);
 st::noteHit(0xabc123,false);CHECK(!st::hits[0xabc123%1024].load());
 st::opt.score=0;st::opt.bypass=0;st::opt.pda=1;
 auto savedTerminal=terminal::opt;terminal::opt.equipmentFree=true;terminal::opt.tests=false;
 terminal::Equipped507 missing{};CHECK(!missing.read(player()));
 for(int k:{0,1,2}){
  CHECK(st::issue(k)==1);tick();CHECK(pending.p&&!terminal::session.id&&call501.bypassed);
  tick();CHECK(own.active&&own.cam);abortMission("cancel");CHECK(!st::bank.token&&!ticket::token);
 }
 {
  auto firedBefore=fired;auto optBefore=st::opt;auto bankBefore=st::bank;
  st::opt.mode=2;st::opt.score=1;st::bank.data.points=st::opt.cost[0];st::bank.selected=0;
  st::selectInput(90,false,7);st::selectInput(90.01,true,7);CHECK(st::selectInput(90.10,false,7));
  tick();CHECK(call501.bypassed&&pending.p);tick();CHECK(own.active&&own.cam);
  obs.begin=now()-1;tick();mem<V>(root,0xa0)=obs.eye;basis(root,cfg.angle);tick();
  CHECK(valid&&!sortie.menu&&phase==Phase::Targeting);
  tap(1);tap(VK_RETURN);CHECK(strike.active&&st::bank.data.points==st::opt.cost[0]);
  tap(2);
  for(int n=0;n<cfg.Shells;++n){strike.next=0;tick();}
  CHECK(fired==firedBefore+cfg.Shells&&!strike.active&&!st::bank.data.points);
  tick();CHECK(!ticket::token&&!st::bank.token);
  CHECK(st::issue(0)==9);
  st::opt=optBefore;st::bank=bankBefore;fired=firedBefore;
  puts("PASS 501 H -> fallback -> marker -> mock salvo -> debit once -> idle -> insufficient balance");
 }
 st::opt.bypass=1;CHECK(st::issue(0)==1);tick();CHECK(pending.p&&call501.bypassed);
 tick();CHECK(own.active&&own.cam);abortMission("cancel");st::opt.bypass=0;
 puts("PASS 501 automatic unsafe stack fallback x3 and diagnostic bypass -> targeting camera -> cancel");
 terminal::opt=savedTerminal;
 st::opt.pda=0;cfg.Remember=1;
 st::selectInput(100,false,7);
 CHECK(!st::selectInput(101,true,7)&&st::pressed&&!st::expanded);
 CHECK(!st::selectInput(101.3,true,7)&&st::expanded);
 st::wheelRC.notch(1,0,1000);st::wheelRC.notch(1,2,1001);
 CHECK(!st::selectInput(101.4,true,7)&&st::bank.selected==1);
 CHECK(st::selectInput(101.5,false,7)&&quick::queued&&!st::wheelRC.eligible);
 tick();CHECK(pending.p&&ticket::kind==1&&ticket::token);
 tick();CHECK(own.active&&own.cam);abortMission("cancel");
 CHECK(!st::selectInput(102,false,7)&&!quick::queued);
 st::selectInput(103,true,7);testKeys[VK_RBUTTON]=true;
 st::selectInput(103.1,true,7);testKeys[VK_RBUTTON]=false;
 CHECK(!st::selectInput(103.2,false,7)&&!quick::queued&&!ticket::token);
 st::opt.mode=4;st::bank.data.points=4321;st::bank.data.charges[2]=1;st::bank.until[1]=now()+50;
 publishSave();static st::State stored;static bool sent=false;
 Serial ss{};ss.write=[](U id,U v,const void* ptr,U n){
  if(id==scoreRecord&&v==1&&n==sizeof stored)memcpy(&stored,ptr,n);return true;
 };
 ss.next=[](U* id,U* v,U* n){*id=scoreRecord;*v=1;*n=sizeof stored;return !exchange(sent,true);};
 ss.read=[](void* out,U n){memcpy(out,&stored,n);return n;};
 save(&ss);CHECK(stored.points==4321&&stored.remaining[1]>49);
 auto oldR=raven;auto oldReady=ready.load();auto oldRegistered=registered;
 st::bank={};load(&ss);applyLifecycle();
 CHECK(st::bank.data.points==4321&&st::bank.data.charges[2]==1&&st::bank.wait(1,now())>=49);
 raven=oldR;ready=oldReady;registered=oldRegistered;
 st::local=false;ticket::refresh();CHECK(!ticket::localSelector());
 st::opt=oldOpt;st::bank=oldBank;cfg=oldCfg;gs=oldGs;progress=oldProgress;
 puts("PASS standalone MCM, bonuses, 5 local modes x 3 supports, caps, cooldowns, cancel, commits, wheel, 16 requests, ownership");
}

