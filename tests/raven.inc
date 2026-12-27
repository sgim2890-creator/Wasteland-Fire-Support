{
 auto prior=gs;
 gs={}; CHECK(registry().size()==3);
 for(int hz:{60,120,144}){
  for(int run=0;run<10;run++){
   RavenState r;r.activate(0);
   int locks=0;
   for(int sampleIndex=0;sampleIndex<hz*60&&r.ammo;sampleIndex++){
    double sec=double(sampleIndex)/hz;
    if(r.shoot(sec,true,true)){
     if(r.stage==Stage::Overheated)++locks;
     CHECK(r.shots+r.ammo==180);
     CHECK(!r.shoot(sec,true,true));
    }
   }
   CHECK(!r.ammo&&r.shots==180&&locks==6);
   r.reset();CHECK(!r.running()&&r.rounds.empty());
  }
 }
 RavenState shot;shot.activate(1);CHECK(!shot.shoot(1,true,false)&&shot.ammo==180);
 CHECK(shot.shoot(1,true,true)&&!shot.shoot(1.12,true,true));
 gs.Infinite=1;gs.Heat=0;
 for(int i=1;i<500;i++)CHECK(shot.shoot(i*.21+1,true,true));
 CHECK(shot.ammo==179);
 gunship::Reinforcements q;
 CHECK(q.quota(0)==0);
 gs.Mode=1;CHECK(q.quota(12)==18&&q.quota(30)==0&&q.quota(99)==0);
 gs.Mode=2;CHECK(q.quota(10)==30);
 gs.set("iGSAmmo",-11);gs.set("iGSRate",1e9);CHECK(gs.Ammo==1&&gs.Rate==10);
 gs={};gs.Movie=2;
 for(int i=0;i<10;++i){
  tap(cfg.RequestKey);CHECK(own.active&&own.locked);
  gunship::rig={};
  CHECK(gunship::open(now()));
  CHECK(!own.slow&&raven.stage==Stage::Preparing);
  gunship::film(now()+.25,true);CHECK(raven.combat());
  raven.rounds.push_back({{},now()+.3});
  abortMission("Raven test");abortMission("repeat");
  CHECK(!raven.running()&&raven.rounds.empty()&&!own.active&&!own.cam&&!own.locked&&!own.slow&&!keys.mouse);
  CHECK(mem<P>(c,0x28)==oldState&&scale()==.85f);
  raven.cooldown=0;
 }
 gs=prior;
 puts("PASS Raven 10 mock camera restores, missing film, 30x180 shots 60/120/144 Hz, overheat, denied aim, caps");
}
