PropChannel link;
int requestedMode509{};
bool proof509{};
const char* checkOriginal509(P who){
 Equipped507 fresh;
 Inventory509 sample;
 bool currentOK=fresh.read(who)&&before.form&&before.matches(fresh)&&fresh.instance==before.instance;
 bool valid509=currentOK&&sample.read(who,before.form);
 record("[WFS][INVENTORY] Papyrus=0 original=%08X same=%d nativeValid=%d count=%d stacks=%d equipped=%d",
  before.form,currentOK,valid509,sample.units,sample.stacks,sample.equippedUnits);
 if(!currentOK)return "equipped instance changed during validation";
 if(!valid509)return "inventory list unreadable";
 if(!sample.uniqueEquipped())return sample.units>1?"multiple originals; no swap":"native unique equipped stack not confirmed";
 return nullptr;
}
bool lastHud{},awaiting{},confirmed{},accepted{},gate{},dispatch{},inventory{},fpReady{},rootSeen{},found{},sawBusy{},holdMatch{};
int vm=-99,parts=-1,lastDisplay=-99;
double nextHud{},lastBind{};
static bool unstable(U draw,U gun,bool mouse){
 return (draw!=0&&draw!=3)||gun==4||gun==5||gun==6||gun==7||gun==8||mouse;
}
static const char* vmFault(int code){
 switch(code){
 case -10:return "VM heartbeat expired";
 case -11:return "player dead";
 case -12:return "sprinting";
 case -13:return "terminal already in inventory";
 case -14:return "multiple originals; no swap";
 case -15:return "AddItem count mismatch";
 case -16:return "equipped weapon changed externally";
 case -19:return "Papyrus FormID differs from equipped instance";
 case -18:return "original count zero; no swap";
 case -17:return "PlayIdle rejected";
 case -2:return "previous restore unresolved";
 default:return "equipment script incompatible or failed";
 }
}
void diagnostics(double t,bool force=false){
 if(!opt.tests||(!force&&t<nextHud))return;
 nextHud=t+.12;
 int state=int(flow.step)*10000+vm*32+int(awaiting)*2+int(observed)+int(equipped)*4+int(accepted)*8+int(holdMatch)*16;
 if(!force&&lastDisplay==state&&(!ui.valid()||(!animRequest&&lastHud)))return;
 char data[1280],geometry[40],progressText[40];
 if(parts<0)strcpy_s(geometry,"UNKNOWN");else sprintf_s(geometry,"%d / 15 named shapes",parts);
 if(motion.samples<2)strcpy_s(progressText,"UNKNOWN");else sprintf_s(progressText,"%d / 68",visualFrame);
 auto wait=problem?"UNKNOWN":"WAITING";
 sprintf_s(data,"WFS Runtime Diagnostics\nLoaded Build 5.0.0 RC1   Session ID %u   Test %d\nCurrent State %s   VM %d\nInput Detected PASS (request)\nTerminal Enabled %s\nPlugin Loaded %s\nWEAP Found %s\nInventory Added %s\nEquip Requested %s\nEquip Confirmed %s\nFirst Person 3D %s\nNIF Loaded UNKNOWN (nodes only)\nRoot Node Found %s\nGeometry Count %s\nAnimation Graph UNKNOWN\nAnimation Playing %s\nAnimation Progress %s\nModel Projection UNKNOWN\nVisual confirmation %s\nFallback Reason SKIPPED (locked)\nLast Error %s%s",
 id,flow.test,stepName(flow.step),vm,opt.enabled&&opt.dedicated?"PASS":"SKIPPED",found?"PASS":wait,found?"PASS":wait,inventory?"PASS":vm==-15?"FAIL":wait,
 dispatch?"PASS":wait,equipped?"PASS":wait,fpReady?"PASS":wait,rootSeen?"PASS":wait,geometry,
 flow.test==1||flow.test==2?"SKIPPED":vm==-17?"FAIL":motion.samples>=2?"PASS (Weapon track)":holdMatch?"UNKNOWN (pose match)":wait,progressText,
 accepted?"PASS (user)":awaiting?"WAITING":"UNKNOWN",problem?problem:"SKIPPED",awaiting?"\nConfirm visible PDA to continue":"");
 if(force||state!=lastDisplay){
  for(char* c=data;*c;++c)if(*c=='\n')*c='|';
  record("[WFS][AUDIT] %s",data);
  for(char* c=data;*c;++c)if(*c=='|')*c='\n';
  lastDisplay=state;
 }
 if(ui.valid()){if(!lastHud)ui.api->Show(ui.handle);lastHud=true;ui.api->InteropCall(ui.handle,"wfsProbe",data);}
}

Equipped507 before;
Accessory prop;
Motion507 motion;
bool restoring{},animRequest{},equipped{},signalOnly507{};
double sentAt{},animationAt{},peakAt{},endAt{},retryAt{},sampleAt{},cost{},maxCost{};
U count{},events{};size_t baseMemory{};
int visualFrame{};
bool busy()const{return returning||input.locked||restoring||drawPending524;}
P liveRoot()const{
 return actor&&actor==player()&&accessible(actor,0xb80)&&mem<P>(actor,0xb78)==root?root:0;
}
#include "holster524.inc"
#include "transition518.inc"
#include "join522.inc"
#include "trace519.inc"
#include "trace516.inc"
#include "visual519.inc"
void release(){
 sleeves522.restore();mask517.restore();active516=false;
 Arm::readable={};pose514.release(liveRoot());pose514.clearRight(liveRoot());if(visual519)detach519();else render.finish(liveRoot());prop.hide(liveRoot());link.end();
 if(input.layer||input.locked)input.restore();
}
Result stop(const char* why,double t){
 problem=why;flow.fail(why,t);sleeves522.restore();mask517.restore();
 if(active516&&trace518&&usable()&&liveRoot())report518(t,"stop",false);
 record("[WFS][ERROR] FAILED id=%u reason=%s frame=%d residual=%.3f",id,why,motion.frame,motion.residual);
 return Result::Cancel;
}
#include "perform512.inc"
void begin(P p,P c,double t,int testId=0){
 sleeves522.restore();mask517.restore();*this={};id=sessionId.load();actor=p;cell=mem<P>(p,0xb8);initialState=mem<P>(c,0x28);
 started=lastTick=t;flow.test=testId;flow.enteredAt=flow.since=t;
#ifdef WFS_TEST
 if(!testId)return;
#endif
 rc::Scope beginRC("session_create");
 {
  rc::Scope configRC("settings");
  if(!testId)render.init();
  if(render.active){
   if(prepRC1.configured)act512=prepRC1.motion;
   else if(!act512.init()){native=true;problem="invalid WFS_Motion.ini";return;}
  }
 }
 if(opt.equipmentFree&&(ticket::token||recovery4::route>=0)&&act512.enabled)act512.support=true;
 if(act512.enabled)pose514.configure(act512.support);
 visual519=opt.equipmentFree;
 if(visual519){
  native=true;
  if(!render.active||!act512.enabled||testId||pose514.debug){problem="visual mode requires H and choreography";return;}
  test519=act512.support?5:clamp(GetPrivateProfileIntA("RenderProbe","VisualStage",4,".\\Data\\F4SE\\Plugins\\WastelandFireSupport.ini"),1u,4u);
 }
 if(opt.tests&&cfg.prisma)ui.open();
 if(!testId&&opt.tests&&(!opt.dedicated||opt.padMode()!=1)){native=true;level=1;problem="diagnostic legacy blocked";return;}
 if(!testId&&!render.active&&(!opt.dedicated||opt.padMode()==3)){record("[WFS][TERMINAL] SKIPPED Legacy");return;}
 if(opt.perf)baseMemory=stats41::bytes();
 native=true;level=1;gate=opt.tests&&(testId==0||testId>=4);
 if(render.active)gate=false;
 flow.signal=(!render.active||act512.support)&&(!testId||testId==5)&&opt.signal&&opt.strength>0;
 if(!testId&&!render.active&&opt.padMode()==2){
  if(!flow.signal){native=false;level=4;return;}
  signalOnly507=true;level=3;
  if(!cfg.prisma||!ui.open()){problem="signal UI unavailable";return;}
  ui.expected=id;ui.ack=0;ui.peak=0;return;
 }
 if(initialState!=mem<P>(c,0xe0)){problem="first person required";return;}
 if(call<bool>(0x9893f0,p)){problem="power armor unsupported";return;}
 if(!accessible(p,0xb80)||!(root=mem<P>(p,0xb78))){problem="first person 3D absent";return;}
 fpReady=true;
 double formsRC=rc::enabled?now():0;
 bool boundRC=link.bind(visual519);
 rc::span("form_lookup",formsRC,now());
 if(!boundRC){
  if(visual519){problem="WFS_Free.esp visual globals missing";return;}
  if(!testId&&!render.active&&!opt.tests&&opt.legacy){native=false;level=4;record("[WFS][WEAPON] FAILED missing forms; Legacy before equipment");return;}
  problem="missing WFS_Terminal.esp / WEAP";return;
 }
 found=true;
 if(link.value(1)==-2){problem="equipment restore failed - press End to retry";return;}
 if(link.value(0)!=0||link.value(1)!=0){problem="previous equipment request not cleared";return;}
 if(visual519)record("[WFS][VISUAL] WFS_Free.esp globals bound expected ACTI=%08X",link.form);
 else record("[WFS][WEAPON] VERIFIED WFS_Terminal.esp form=%08X test=%d",link.form,testId);
 if(flow.signal){
  if(!cfg.prisma||!ui.open()){problem="signal UI unavailable";return;}
  ui.expected=id;ui.ack=0;ui.peak=0;
 }
 if(act512.enabled&&!pose514.debug){
  trace516=Config::debugFlag("TraceWrist","RenderProbe","false");
  guard516=Config::debugFlag("RightHandGuard","RenderProbe","true");
  active516=true;
  configure519();
  native524=visual519&&test519>=3&&Config::debugFlag("NativeHolster","RenderProbe","true");
  if(native524){
   hide519=override519=suppress519=false;
   record("[WFS][HOLSTER] native path; no manual arm ramp or gun mask");
  }
  if(!visual519||trace518)pose514.warm(root);
  report518(t,"input",false);
  sampleJoin522(t,"H");
  if(guard516&&!visual519)pose514.right(root,t,0);
  auto pre516=trace516?sample516():Wrist516{};

  if(trace516)log516(t,"begin",pre516);
 }
}
bool restored(){
 Equipped507 current;
 if(!link.valid()||link.value(0)!=0||link.value(1)!=0||!current.read(actor,visual519))return false;
 if((visual519&&!before.sameSet(current,true))||!before.matches(current)||((mem<U>(actor,0x134)>>1)&7)!=(native524&&stowed524?0u:weapon))return false;
 record("[WFS][RESTORE] VERIFIED form=%08X drawn=%d magazine=%s before=%u after=%u sameInstancePointer=%d mods=UNKNOWN favorites=UNKNOWN",
 current.form,((mem<U>(actor,0x134)>>1)&7)==3,before.magazine?"VERIFIED":"UNKNOWN",before.rounds,current.rounds,int(current.instance==before.instance));
 return true;
}
void requestReturn(double t){
 rc::Scope returnRC("terminal_cleanup");
 if(visual519){
  record("[WFS][PUMP] timer=%u F4SE=%u UI=%u peakUpdateMs=%.3f native=%d leftMove=%d tap=%d lift=%d pixels=UNKNOWN",ticks521,tasks521,ui521,maxCost521,nativeClip521,act512.started,act512.contact,act512.lifted);
  Equipped507 cur;bool same=usable()&&same519(cur);
  record("[WFS][VISUAL] exit before=%08X/%p after=%08X/%p same=%d roundsBefore=%u roundsAfter=%u",before.form,(void*)before.instance,cur.form,(void*)cur.instance,same,before.rounds,cur.rounds);
  pose514.clearRight(liveRoot());
 }
 change518(Gate518::RestoringEquipment,t);
 sleeves522.restore();
 if(visual519&&held519)Render511::visible(held519,false);
 if(!raise522)mask517.restore();
 Arm::readable={};pose514.release(liveRoot());if(visual519)detach519();else render.finish(liveRoot());prop.hide(liveRoot());link.end();
 if(raise522&&!pose514.direct520(root,0,0,"exit-low",Pose514::Blend522::Raise)){
  raise522=false;mask517.restore();
 }
 restoring=true;endAt=t;retryAt=t;flow.change(Step::Stow,t);
 record("[WFS][RESTORE] REQUESTED token=%.0f",link.token);
}
bool once(U bit,int f){
 if(visualFrame<f||(events&bit))return false;
 events|=bit;return true;
}
void sync(double t){
 if(once(1,3)){prop.reveal();sound.play(1);flow.change(Step::Draw,t);}
 if(once(2,21))record("[WFS][MODEL] visible marker reached pixels=UNKNOWN");
 if(once(4,25)){flow.change(Step::Dial,t);record("[WFS][DIAL] STARTED contact=UNKNOWN");}
 if(once(8,28)){record("[WFS][DIAL] click 1 marker");sound.play(2);}
 if(once(16,32)){record("[WFS][DIAL] click 2 marker");sound.play(2);}
 if(once(32,34)){if(opt.effects)prop.screen(1);sound.play(3);}
 if(once(64,36)){flow.change(Step::Swipe,t);record("[WFS][SWIPE] STARTED contact=UNKNOWN");}
 if(once(128,39)&&opt.effects)prop.screen(2);
 if(once(256,47))record("[WFS][SWIPE] end marker");
 if(once(512,49)){if(opt.effects)prop.screen(3);sound.play(4);flow.change(Step::Authorize,t);}
 if(once(1024,58)&&(!flow.test||flow.test==5)){
  if(opt.effects)prop.screen(4);
  peakAt=t;flow.change(Step::Signal,t);record("[WFS][SIGNAL] %s",flow.signal?"STARTED":"SKIPPED");
 }
}
void noise(double t){
 if(!uiShown){ui.api->Show(ui.handle);uiShown=true;}
 show(Clock::Static,t,min(.62,(t-peakAt)/opt.duration));
}
Result tick507(P p,double t){
 if(!native)return Result::Enter;
 if(problem)return stop(problem,t);
 if(id!=sessionId.load()||actor!=p||!usable()||!foreground()||(!signalOnly507&&!adopt518()))return stop("actor, cell or focus changed",t);
 P cam=camera();
 if(!accessible(cam,0x1b0)||cam!=pending.c||mem<P>(cam,0x28)!=initialState||!accessible(manager(),0x180)||mem<BYTE>(manager(),0x178)||
    pipMenu()||menuBlocked()||(ui.api&&ui.api->HasAnyActiveFocus()))return stop("camera/menu interrupted",t);

 if(flow.signal&&!ui.valid()&&(!act512.support||peakAt)){
  if(!link.sent&&!restoring&&t-started<1.6)return Result::Wait;
  return stop("signal DOM unavailable",t);
 }
 if(signalOnly507){
  if(!peakAt){
   if(!input.prepareLayer()||!input.blockLayer())return stop("input guard failed",t);
   peakAt=t;record("[WFS][TERMINAL] SKIPPED explicit signal mode");
  }
  noise(t);if(t-peakAt>1.)return stop("signal timeout",t);
  if(ui.peak!=id)return Result::Wait;
  release();if(input.locked)return stop("input pending",t);
  paint=true;native=false;return Result::Enter;
 }
 if(!link.valid())return stop("equipment channel lost",t);
 transition518(t,"timer");
 if(guard516&&!visual519&&!restoring&&!act512.epoch){
  Arm::readable={};pose514.right(root,t,0);
 }
 if(flow.step==Step::Prepare){
  U action=mem<U>(p,0x134),gunState=(action>>14)&15;
  weapon=(action>>1)&7;
  bool mouse=held(VK_RBUTTON)||held(VK_LBUTTON);
  bool wait=unstable(weapon,gunState,mouse);
  if(!sawBusy||!wait||t-started>=1.25)record("[WFS][INPUT] action=%08X draw=%u gun=%u mouse=%d busy=%d",action,weapon,gunState,mouse,wait);
  if(wait){sawBusy=true;if(t-started<1.25)return Result::Wait;return stop("weapon busy: see INPUT",t);}
  if(!before.read(p,visual519))return stop(before.fault,t);
  if(visual519)record("[WFS][PDA-R3] tracked WEAP entries=%u",before.count);
  if(before.form==link.form)return stop("terminal already equipped",t);
  rc::Scope firstRC("input_layer_and_quest");
  if(!input.prepareLayer())return stop("input guard unavailable",t);
  if(!visual519||native524)input.layerMask&=~0x20u; // Preserve ready control during scripted draw. Combat remains blocked.
  if(visual519)input.layerMask&=~3u; // Allow movement without enabling combat.
  if(!input.blockLayer(visual519?0x40u:0x41u))return stop("input guard failed",t);
  if(link.value(0)!=0||link.value(1)!=0)return stop("equipment channel busy",t);

  if(active516)change518(Gate518::LoweringWeapon,t);
  if(visual519){
   if(Render511::find(root,0))return stop("duplicate terminal before start",t);
   if(test519>1){
    if(test519==2)pose514.capture(root);
    link.start(id,0);
   }
   sentAt=t;flow.change(Step::Lower,t);
   record("[WFS][VISUAL] stage=%u original=%08X instance=%p drawn=%u rounds=%u no inventory dispatch",test519,before.form,(void*)before.instance,weapon,before.rounds);
  }else{
  requestedMode509=act512.enabled?2:(gate?3:flow.test);link.start(id,requestedMode509);sentAt=t;flow.change(Step::Lower,t);
  record("[WFS][EQUIP] REQUESTED old=%08X drawn=%u magKnown=%d rounds=%u token=%.0f",before.form,weapon,before.magazine,before.rounds,link.token);
  }
 }
 if(!input.ownsInput())return stop("input layer lost",t);
 if(restoring){
  if(!visual519&&act512.enabled&&pose514.bound){
   Arm::readable={};Equipped507 live;
   if(live.read(actor)&&live.form==link.form)pose514.right(root,t,2.4);
   else pose514.clearRight(root);
  }
  if(flow.signal&&peakAt&&t-endAt<1.)noise(t);
  else if(uiShown&&t-endAt>=1.)return stop("signal cover restore timeout",t);
  if(t-endAt>4.5||link.value(1)==-2)return stop("restore not verified",t);
  if(raise522){
   if(mask517.pending)mask517.maintain521();
   const float w522=riseAt523?Motion512::ease(t-riseAt523,0,.215):0.f;
   if(!pose514.direct520(root,0,w522,"raise",Pose514::Blend522::Raise)){
    raise522=false;pose514.release(liveRoot());mask517.restore();
   }else if(!riseAt523){
    // Observe graph resumption behind the mask; the timeout only releases ownership.
    if(pose514.graphReturned523()){
     riseAt523=t;
     mask517.restore();
     record("[WFS][JOIN] live right arm changed, reveal low elapsed=%.4f",t-endAt);
     return Result::Wait;
    }
    if(t-endAt<.25)return Result::Wait;
    record("[WFS][JOIN] graph return UNKNOWN, release without stale entry");
    raise522=false;pose514.release(liveRoot());mask517.restore();
   }else if(w522<1)return Result::Wait;
   else{
    raise522=false;
    // Final write equals the current unmodified graph sample.
    for(auto &j522:pose514.joints)j522.touched=false;
    pose514.applied=false;
   }
  }
  if(t<retryAt)return Result::Wait;
  retryAt=t+.04;
  if(!restored()){
   if(t>=restoreLog512){
    restoreLog512=t+.35;
    Equipped507 check512;bool valid512=check512.read(actor,visual519);
    record("[WFS][RESTORE] pending vm=%.0f request=%.0f valid=%d current=%08X original=%08X magKnown=%d rounds=%u expected=%u draw=%u expectedDraw=%u",link.value(1),link.value(0),valid512,check512.form,before.form,check512.magazine,check512.rounds,before.rounds,(mem<U>(actor,0x134)>>1)&7,weapon);
   }
   return Result::Wait;
  }
  restoring=false;release();flow.change(Step::Done,t);
  if(input.locked)return stop("input recovery pending",t);
  if((render.active&&!act512.support)||(flow.test&&flow.test!=5))return Result::TestDone;
  if(gate&&!accepted)return stop("user verification missing",t);
  if(flow.test==5){
   if(pending.mode!=Mode::cameraOnly)return stop("unsafe integration mode",t);
   flow.test=0; // Explicitly confirmed camera-only preview; never authorize a strike.
  }
  if(carrierMiss&&visual519&&!flow.test&&!stowAt524&&!held519&&ticket::token&&ticket::valid()){
   native=false;record("[WFS][PDA-R3] verified cleanup, direct targeting");return Result::Enter;
  }
  if(!peakAt||(!(events&512)&&!lateProof524)||(flow.signal&&ui.peak!=id))return stop("handoff evidence missing",t);
  paint=ui.ack==id;native=false;record("[WFS][SUPPORT] REQUESTED one camera handoff");return Result::Enter;
 }
 if(visual519)return tickVisual519(t);
 int code=int(link.value(1));

 if(code!=vm){
  vm=code;record("[WFS][EQUIP] VM=%d request=%.0f mode=%.0f elapsed=%.3f",vm,link.value(0),link.value(3),t-sentAt);
  if(vm<0)return stop(vmFault(vm),t);
  if(vm==1&&flow.test>0&&flow.test<=2)return stop("unexpected PlayIdle - check PEX priority",t);
  if(vm==10||vm==11||vm==12||vm==13||vm==1)inventory=true;
  if(vm==11||vm==12||vm==13||vm==1)dispatch=true;
 }
 if(link.value(0)!=link.token)return stop("quest cleared request before ACK",t);
 link.value(2)=++link.beat;
 if(render.active&&render.cancel()){act512.support=false;requestReturn(t);return Result::Wait;}
 // A live save may still run the old 518 quest. Never require a mesh ACK.
 if(vm==17){
  if(link.value(4)==0&&((mem<U>(actor,0x134)>>1)&7)==0){
   link.value(4)=2;record("[WFS][RECOVERY] old VM17 detected, sheath complete, bypass mesh check");
  }
  if(t-sentAt>5.)return stop("old VM17 did not dispatch; verify script priority",t);
  return Result::Wait;
 }
 if(vm==15||vm==16){
  if(t-sentAt>3.)return stop("inventory handshake timeout",t);
  if(vm==15&&!proof509){
   if(auto err509=checkOriginal509(actor))return stop(err509,t);
   // Low word offset distinguishes the packet from all replay commands.
   link.value(3)=float(int(before.form>>16)-((before.form&0x80000000u)?65536:0));
   link.value(4)=float(65536u+(before.form&65535u));proof509=true;
  }else if(vm==16&&proof509&&link.value(4)>1){
   if(auto err509=checkOriginal509(actor))return stop(err509,t);
   link.value(3)=float(requestedMode509);link.value(4)=0;
   record("[WFS][INVENTORY] VERIFIED unique equipped stack + full FormID; grant pending");
  }
  return Result::Wait;
 }
 if(toggleOff&&flow.test){requestReturn(t);return Result::Wait;}
 Equipped507 current;
 bool read515=current.read(actor);
 bool actual=read515&&current.form==link.form;
 if(!actual&&equipped){record("[WFS][RENDER] equipment changed to %08X",current.form);return stop("terminal unequipped",t);}
 if((vm==12||vm==13||vm==1)&&!actual&&t>=lastBind){
  lastBind=t+.25;
  record("[WFS][WEAPON] VM reports prop, native sample=%08X expected=%08X",current.form,link.form);
 }
 if(actual&&!equipped){equipped=true;record("[WFS][EQUIP] VERIFIED current WEAP=%08X",current.form);}
 if(actual&&render.active){
  Arm::readable={};render.sample(root,t,current.form);

  if(legacy519&&act512.enabled&&pose514.reported<0&&render.moved&&!act512.epoch&&render.object&&Render511::find(root,0)==render.object)
   Render511::visible(render.object,false);
 }
 if(!actual||!(vm==1||vm==13)||link.value(4)!=0){
  if(t-sentAt>5.)return stop(!inventory?"quest or inventory timeout":!actual?"equip confirmation timeout":"draw or IDLE timeout",t);
  return Result::Wait;
 }
 if(act512.enabled){
  auto &seq514=pose514;
  if(vm==13){
   if(seq514.played){
    if(t-sentAt>2.)return stop("IDLE acknowledgement missing",t);
    return Result::Wait;
   }
   Arm::readable={};
   if(!seq514.captured){
    if(t-sentAt>6.)return stop("draw or hand readiness timeout",t);
    if(!render.moved||!render.object||Render511::find(root,0)!=render.object||
       !seq514.drawReady(root,render.object,mem<U>(actor,0x134),t))return Result::Wait;
    bool ok514=seq514.capture(root);
    if(!ok514&&seq514.debug)return stop("inspection rig incomplete",t);
    seq514.issued=t;
   }
   if(seq514.debug){
    if(!seq514.inspect(root,render.object,t))return stop("inspection pose lost",t);
    return Result::Wait;
   }
   // Mode 2 has no PlayIdle. Only dispatch after the VM has acknowledged that state.
   seq514.played=true;link.value(3)=4;link.value(4)=1;sentAt=t;
   record("[WFS][DRAW] settled; one Activate REQUESTED elapsed=%.3f captured=%d",t-started,seq514.captured);
   return Result::Wait;
  }
  if(!seq514.played||vm!=1)return stop("unsolicited IDLE; check script priority",t);
 }
 if(flow.test==1){flow.change(Step::Hold,t);return Result::Wait;}
 if(!animationAt){
  animationAt=t;animRequest=vm==1;
  record("[WFS][ANIMATION] PlayIdle=%s mode=%.0f playback=UNKNOWN",animRequest?"accepted":"skipped",link.value(3));
 }
 Arm::readable={};
 if(render.active){
  if(act512.enabled)return perform512(t);
  if(!render.replay)render.replay=t+1.85;
  if(t>=render.replay){
   link.value(3)=3;link.value(4)=1;sentAt=t;render.replay=t+6.4;
   record("[WFS][RENDER] Hold REQUESTED playback=UNKNOWN; H to exit");
  }
  return Result::Wait;
 }
 if(!observed){
  if(t<lastBind)return Result::Wait;
  lastBind=t+.08;
  static P rootKey{},shapeKeys[15]{};
  static const char* shapeLabels[]={"Body","Trim","Metal","Knurl","Drum","Cap","Index","Buttons","LED","Antenna","Screen0","Screen1","Screen2","Screen3","Screen4"};
  P body=Arm::lookup(root,"WFS_Terminal_Root",rootKey);
  rootSeen=body!=0;parts=0;
  if(body)for(int i=0;i<15;i++){
   char name[64];sprintf_s(name,"WFS_PDA_%s",shapeLabels[i]);
   if(Arm::lookup(body,name,shapeKeys[i]))++parts;
  }
  if(flow.test==2&&body&&prop.nodes[0].bind(root,"WFS_Terminal_Root",rootKey)){
   prop.reveal();observed=true;flow.change(Step::Hold,t);
   record("[WFS][MODEL] VERIFIED terminal root only namedShapes=%d pixels=UNKNOWN",parts);
   return Result::Wait;
  }
  if(!body||flow.test==2||!prop.bind(root)){
   prop={};
   if(t-animationAt>2.)return stop(!body?"terminal root absent":"weapon, hand, LCD or dial path missing",t);
   return Result::Wait;
  }
  observed=true;prop.screen(0);prop.reveal();
  record("[WFS][MODEL] VERIFIED terminal hierarchy namedShapes=%d pixels=UNKNOWN",parts);
 }
 if(flow.test==2?!prop.nodes[0].valid(root):!prop.valid(root))return stop("prop detached",t);
 if(mem<U>(prop.nodes[0].node,0x108)&1)return stop("terminal root recull",t);
 if(flow.test==2){flow.change(Step::Hold,t);return Result::Wait;}
 auto local=Arm::read(prop.nodes[6].node,0x30);
 if(!local.ok())return stop("invalid weapon local",t);
 if(flow.test==3||(gate&&!accepted)){
  float diff=(local.p-Motion507::curve[23]).length();
  if(diff<.7f){
   if(!holdMatch){flow.change(Step::Hold,t);record("[WFS][MODEL] hold Weapon match residual=%.3f pixels=UNKNOWN",diff);}
   holdMatch=true;sampleAt=t;awaiting=gate;
   if(confirmed&&awaiting){
    accepted=true;awaiting=false;holdMatch=false;
    link.value(3)=4;link.value(4)=1;animationAt=0;sentAt=t;animRequest=false;
    record("[WFS][ANIMATION] user visible confirmation; Activate REQUESTED");
    return Result::Wait;
   }
  }else{
   awaiting=confirmed=false;
   if(t-max(animationAt,sampleAt)>1.5)return stop("hold Weapon transform not matched",t);
  }
  if(t-animationAt>6.5&&link.value(4)==0){link.value(4)=1;animationAt=t;sentAt=t;}
  return Result::Wait;
 }
 const bool match=motion.observe(local.p,t,false);
 if(!match&&motion.samples<2&&t-animationAt<1.)return Result::Wait;
 if(motion.samples<2){
  if(t-animationAt>1.)return stop("no Weapon keyframe progression",t);
  return Result::Wait;
 }
 if(!match){
  if(t-motion.lastMove>.29)return stop("animation interrupted",t);
  return Result::Wait;
 }
 if(t-animationAt>(flow.test==3?7.:4.)||t-motion.lastMove>.7)return stop("animation stalled",t);
 if(!visualFrame)record("[WFS][ANIMATION] STARTED Weapon channel readback; annotations=offline");
 visualFrame=motion.frame;
 if((opt.debug||opt.tests)&&t>=sampleAt){sampleAt=t+.15;record("[WFS][BONE] frame=%d residual=%.3f XYZ=%.2f,%.2f,%.2f",visualFrame,motion.residual,local.p.x,local.p.y,local.p.z);}
 sync(t);
 if(prop.shown&&(mem<U>(prop.nodes[0].node,0x108)&1))return stop("prop recull",t);
 if(visualFrame>=25){
  prop.dial.undo(root);auto d=Arm::read(prop.dial.node);
  float angle=.39f*Gesture::ease((visualFrame-25)/3.f)+.42f*Gesture::ease((visualFrame-30)/3.f);
  if(angle>0&&(!d.ok()||!prop.dial.set(root,d.axes.y,-angle)))return stop("dial update lost",t);
 }
 if(peakAt&&flow.signal){
  noise(t);
  if(t-peakAt>1.)return stop("signal not painted",t);
  if(ui.peak!=id)return Result::Wait;
 }
 if(((!flow.test||flow.test==5)&&peakAt&&visualFrame>=61)||(flow.test==4&&visualFrame>=65))requestReturn(t);
 return Result::Wait;
}
Result update(P p,double t){
 double a=now();inUpdate516=true;
 bool traceNow=tracing516(t);
 auto pre516=traceNow?sample516():Wrist516{};
 if(trace518&&active516&&usable()&&liveRoot())sampleJoin522(t,"pre");
 auto result=tick507(p,t);
 if(trace518&&active516&&usable()&&liveRoot())sampleJoin522(t,"post");
 if(traceNow&&usable())log516(t,"tick",pre516);
 inUpdate516=false;++ticks521;maxCost521=max(maxCost521,(now()-a)*1000.);
 if(result==Result::Wait||result==Result::Cancel)diagnostics(t,result==Result::Cancel);
 else if(opt.tests&&ui.valid())ui.api->InteropCall(ui.handle,"wfsProbe","");
 if(opt.perf){double us=(now()-a)*1e6;cost+=us;maxCost=max(maxCost,us);++count;}
 return result;
}

