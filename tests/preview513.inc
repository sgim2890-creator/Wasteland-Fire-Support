{
 for(unsigned bits524=0;bits524<32;++bits524)
  CHECK(terminal::Session::endProof524(bits524&1,bits524&2,bits524&4,bits524&8,bits524&16)==(bits524==31));
 auto oldTrigger513=trigger;auto oldFlags513=ticket::flags;auto oldMaster513=cfg.Master;
 cfg.Master=true;ticket::flags=8;preview513.enabled=true;
 CHECK(ticket::localSelector()&&!ticket::has(0));
 CHECK(!preview513.local(true,true,true,false));
 CHECK(!preview513.local(true,false,false,false));
 CHECK(!preview513.local(true,false,true,true));
 CHECK(!preview513.local(false,false,true,false));
 trigger={};trigger.armed=true;
 auto start513=sessionId.load();
 testKeys[cfg.RequestKey]=true;tick();
 // Standalone selection must never trigger the local preview.
 CHECK(sessionId.load()==start513);
 CHECK(!pending.p&&!ticket::token&&!own.cam&&!own.active&&!strike.active);
 tick();CHECK(sessionId.load()==start513);
 testKeys[cfg.RequestKey]=false;tick();
 preview513.enabled=false;
 trigger={};trigger.armed=true;
 testKeys[cfg.RequestKey]=true;tick();CHECK(sessionId.load()==start513);
 testKeys[cfg.RequestKey]=false;tick();
 ticket::flags=0;preview513.enabled=true;preview513.releaseOnly524=true;
 trigger={};trigger.armed=true;
 testKeys[cfg.RequestKey]=true;tick();tick();CHECK(sessionId.load()==start513);
 testKeys[cfg.RequestKey]=false;tick();CHECK(sessionId.load()==start513+1);
 preview513={};
 ticket::flags=oldFlags513;trigger=oldTrigger513;cfg.Master=oldMaster513;
 puts("PASS 524 Standalone press, hold, release: no duplicate preview");
}
