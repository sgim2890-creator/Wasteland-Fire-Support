{
 auto savedSettings=gs;gs={};gs.Movie=2;
 // Reproduce the setter scaling and delayed camera transition in the 4.1 log.
 for(int i=0;i<24;i++){
  gs.Speed=i%2?50:100;
  setterGain=.85f;timeChange(0,.85f,true);
  tap(cfg.RequestKey);CHECK(own.slow);
  setterGain=1;timeChange(0,.1f,true);tick();
  CHECK(own.active&&Ownership::matches(scale(),.085f));
  gunship::rig={};CHECK(gunship::open(now()));
  CHECK(Ownership::matches(scale(),gs.Speed==100?.85f:.425f));
  if(i%3==0){testKeys[VK_SPACE]=true;gunship::film(now(),true);testKeys[VK_SPACE]=false;}
  else gunship::film(now()+.25,true);
  CHECK(raven.combat());
  if(i%4==0)tap(cfg.RecoveryKey);
  else if(i%4==1){Message evt{"F4SE",4,0,nullptr};message(&evt);applyLifecycle();}
  else if(i%4==2){clearSession();applyLifecycle();}
  else abortMission("RAVEN released");
  CHECK(!own.active&&!own.cam&&!raven.running()&&scale()==.85f);
  setterGain=.85f;testOffset+=.205;timeChange(0,.7225f,true);own.verifyReturn();
  CHECK(scale()==.85f&&mem<float>(base+0x2f4ba3c)==.85f);
  ready=registered=true;raven.cooldown=0;
 }
 timeChange(0,.7225f,true);tap(cfg.RequestKey);CHECK(own.slow);
 setterGain=1;timeChange(0,.085f,true);tick();CHECK(Ownership::matches(scale(),.07225f));
 setterGain=.85f;timeChange(0,.0614125f,true);mem<P>(c,0x28)=oldState;
 abortMission("forced camera replacement");CHECK(scale()==.7225f);
 tap(cfg.RecoveryKey);CHECK(scale()==.7225f);
 testKeys[VK_CONTROL]=testKeys[VK_SHIFT]=true;
 tap(cfg.RecoveryKey);CHECK(scale()==.7225f); // preserve captured baseline
 timeChange(0,.61f,true);tap(cfg.RecoveryKey);CHECK(scale()==.61f);
 timeChange(0,.61f,true);mem<float>(base+0x2f4ba3c)=.9f;
 tap(cfg.RecoveryKey);CHECK(scale()==.61f&&mem<float>(base+0x2f4ba3c)==.9f);
 testKeys[VK_CONTROL]=testKeys[VK_SHIFT]=false;
 timeChange(0,.85f,true);tap(cfg.RequestKey);CHECK(own.slow);
 timeChange(0,.44f,true);mem<float>(base+0x2f4ba3c)=.085f;
 abortMission("external transition");
 CHECK(scale()==.44f&&mem<float>(base+0x2f4ba3c)==.085f&&!own.verifyUntil);
 timeChange(0,.85f,true);setterGain=.85f;
 tap(cfg.RequestKey);CHECK(own.slow);
 setterGain=1;timeChange(0,.1f,true);tick();
 setterGain=.85f;timeChange(0,.07225f,true);own.syncSpeed();
 CHECK(own.timeFault);abortMission("conversion before camera notification");
 CHECK(scale()==.85f);tap(cfg.RecoveryKey);
 tap(cfg.RequestKey);CHECK(own.slow);tap('Y');
 timeChange(0,.45f,true);own.verifyReturn();CHECK(!own.verifyUntil&&scale()==.45f);
 timeChange(0,.85f,true);setterGain=.85f;gs=savedSettings;
 puts("PASS 4.1.1 Raven gain shifts x24, skip, emergency, save/load, 0.0614125 forced camera exit, opt-in reset, external transition");
}
