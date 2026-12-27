FieldRig rig;
bool field{},fieldPreview{};
 const char* rigFailure{};
 void isolateModel(const char* why){
  rigFailure=why;
  flow.test=5;flow.dial=flow.swipe=flow.signal=false;
  record("[FIELD] pose rejected=%s model-only inspection, camera blocked",why);
 }
Result fieldUpdate(P cam,double t){
 if(pipMenu()||mem<P>(cam,0x28)!=initialState)return stop("menu or POV changed",t);
 auto step=flow.step;double d=t-flow.since;
 float age=float(t-started),u=clamp(float(d/flow.scale),0.f,1.f);
 bool modelOnly=flow.test==5;
 bool down=held(opt.confirmVK)||held(VK_RETURN),edge=down&&!rig.keyWas;rig.keyWas=down;
 if(step==Step::Lower){
  static P gunKey{};
  if(weapon==3&&gun.resolve(root,"WEAPON",gunKey)){
   auto viewPose=Arm::read(mem<P>(cam,0x20));
   if(viewPose.ok())gun.set(root,viewPose.axes.x,-.39f*Gesture::ease(u/.7f));
  }
  flow.advance(t,eye,false,false,false,false);
  if(flow.step==Step::Draw){record("[FIELD] request model test=%d preview=%d weapon=%u",flow.test,fieldPreview,weapon);rig.keyWas=down;}
 }else if(step==Step::Stow){
  rig.reset(root,true);tracked=false;eye.menu=false;
  if(rig.shown)return stop("cannot verify carrier removal",t);
  auto gu=ptr(0x30e8930);
  bool restored=accessible(gu,0x1f8)&&!mem<U>(gu,0x1e0)&&!mem<U>(gu,0x1e4)&&!mem<U>(gu,0x1f0)&&!mem<BYTE>(cam,0x1ab)&&!mem<BYTE>(cam,0x1aa);
  flow.advance(t,eye,rig.dialOK,rig.wipeOK,false,restored);
 }else{
  RECT rc{};
  if(!GetClientRect(game,&rc)||rc.bottom<=0)return stop("no viewport",t);
  float draw=step==Step::Draw?Gesture::ease(u/.96f):1.f;
  {
   stats41::Timed measure(stats41::Screen);
   tracked=rig.pose(root,cam,float(rc.right)/rc.bottom,draw,age,step,u,modelOnly,weapon==3);
  }
  if(step==Step::Draw&&!modelOnly&&(rig.fault||(tracked&&draw>=.99f&&d>1.4*flow.scale&&!rig.gripOK))){
   const char* why=rig.fault?rig.fault:"grip out of reach";
   rig.reset(root,true);
   if(rig.shown)return stop("carrier not released",t);
   isolateModel(why);
   rig={};rig.keyWas=down;eye={};modelOnly=true;
   flow.since=t;draw=0;
   Arm::readable={};
   tracked=rig.pose(root,cam,float(rc.right)/rc.bottom,draw,age,step,0,true,weapon==3);
  }
  if(rig.fault){record("[FIELD] fault=%s frame=%.3f depth=%.3f grip=%.3f",rig.fault,age,tracker.relative.y,rig.gripError);return stop(rig.fault,t);}
  if(!rig.loggedPose&&draw>=.99f){
   rig.loggedPose=true;
   auto pos=tracker.relative;
   record("[FIELD] position=%.2f/%.2f/%.2f projected=%d reason=%s gripError=%.2f",pos.x,pos.y,pos.z,tracked,tracker.reason,rig.gripError);
  }
  if(tracked!=rig.seenProject||rig.gripOK!=rig.seenGrip){
   record("[FIELD] projected=%d grip=%d error=%.2f z=%.2f fov=%.2f reason=%s",tracked,rig.gripOK,rig.gripError,tracker.relative.y,tracker.fov,tracker.reason);
   rig.seenProject=tracked;rig.seenGrip=rig.gripOK;
  }
  bool readyPose=tracked&&(modelOnly||rig.gripOK)&&draw>=.99f;
  eye.sample(t,rig.shown,readyPose,true,tracker.relative);
  if(rig.dialOK&&rig.wipeOK)level=1;
  gesture.dialMoved=rig.dialOK;gesture.wipeMoved=rig.wipeOK;
  if(step==Step::Draw){
   bool stable=eye.confirmed(t);
   bool visibility=rig.visibilityGate(stable,edge);
   if(stable&&edge){
    record("[FIELD] operator confirmed visible id=%u elapsed=%.2f",id,age);
   }
   if(d>=1.3*flow.scale&&visibility){observed=true;flow.change(Step::Hold,t);}
   else if(d>12)return stop(!tracked?tracker.reason:!modelOnly&&!rig.gripOK?"left grip not reached":!stable?"unstable draw":"visibility not confirmed",t);
  }else{
   if(!readyPose)return stop(!tracked?"projection lost":"left hand lost grip",t);
   if(!flow.test||flow.test==6){
    if(step==Step::Signal){if(flow.signal)show(Clock::Static,t,min(.62,d/(.4*flow.scale)));}
    else show(step==Step::Hold&&flow.test!=6?Clock::Draw:step==Step::Dial?Clock::Link:step==Step::Swipe?Clock::Wipe:Clock::Authorize,t,u);
   }
   if(step==Step::Hold&&flow.test==6&&d>=flow.scale&&ui.ack!=id)return stop("LCD not acknowledged",t);
   if(step==Step::Authorize&&d>=.6*flow.scale&&ui.ack!=id)return stop("no LCD response",t);
   if(step==Step::Dial&&d>=flow.scale&&!rig.dialOK)return stop("dial contact not verified",t);
   if(step==Step::Swipe&&d>=flow.scale&&!rig.wipeOK)return stop("swipe contact not verified",t);
   flow.advance(t,eye,rig.dialOK,rig.wipeOK,ui.peak==id,false);
   if(flow.step==Step::Stow){if(ui.valid()&&(!flow.signal||flow.test))ui.api->InteropCall(ui.handle,"wfsTerminal","");rig.reset(root,true);record("[FIELD] hide requested shown=%d",rig.shown);}
  }
 }
 if(flow.step==Step::Failed)return stop(flow.fault,t);
 report(t,step!=flow.step);
 if(flow.step!=Step::Done)return Result::Wait;
 release();paint=ui.ack==id;
 if(input.locked||rig.shown||!observed)return stop("field restore gate",t);
 if(rigFailure)return stop(rigFailure,t);
 if(flow.test)return Result::TestDone;
 if(!flow.mayEnter()||!paint)return stop("field camera gate",t);
 native=false;return Result::Enter;
}
