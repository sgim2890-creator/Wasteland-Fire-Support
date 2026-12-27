{
 auto gs4=gs;
 auto cfg4=cfg;
 auto funds4=progress;
 auto show4=prisma.showing;
 auto old4=raven;
 gs.Enable=1;gs.Movie=2;cfg.Air=1;
 for(auto order4:array{0,0,2,0,2,2,1,0,1,2,0,2,0}){
  testOffset+=1;
  progress.charges=2;progress.until=0;raven.cooldown=0;
  tap(cfg.RequestKey);CHECK(own.active&&own.locked);
  sortie.menu=true;sortie.choice=order4;prisma.showing=true;
  bool go4=confirmSupport4(now());
  prisma.showing=show4;
  if(order4==2){
   CHECK(!go4&&raven.stage==Stage::Preparing);
   gunship::film(now()+.25,true);CHECK(raven.combat());
   raven.rounds.push_back({{},now()+.4});
   abortMission("RAVEN released");
  }else{
   CHECK(go4&&sortie.choice==order4&&!sortie.menu&&!raven.running());
   abortMission("cancel test");
  }
  CHECK(!raven.running()&&raven.rounds.empty()&&!own.active&&!own.cam&&!own.slow&&!own.locked&&!strike.active&&!pending.p&&!ticket::token&&!keys.mouse&&phase==Phase::Idle);
 }
 gs=gs4;cfg=cfg4;progress=funds4;raven=old4;
 puts("PASS RC4 13 successive support initializations and releases, 00 02 20 22 21 10 12, mock camera");
}
