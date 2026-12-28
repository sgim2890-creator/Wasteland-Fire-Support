// Included inside Session. No world placement or left arm transforms.
struct ConfirmEdge {
 bool last=true;
 bool sample(bool down,bool eligible){
  bool hit=eligible&&down&&!last;last=down;return hit;
 }
} confirm;
struct Shell {
 static constexpr const char* names[]={
#include "padShapes.inc"
 };
 static constexpr const char* groups[]={"WFS_PDA_Root","WFS_PDA_Dial","WFS_PDA_Screen","WFS_Authorized"};
 FieldRig::Joint original[std::size(names)]{},added[4]{};
 bool active{},display{},authorized{};
 bool bind(P fp){
  static P meshKeys[std::size(names)]{},extra[4]{};
  P anchor=Arm::locate(fp,1);
  if(!anchor){record("[PAD] missing PipboyRoot");return false;}
  for(size_t i=0;i<std::size(names);++i){
   if(!original[i].bind(fp,names[i],meshKeys[i])||!Arm::under(original[i].node,anchor)){
    record("[PAD] missing native mesh %s",names[i]);return false;
   }
  }
  for(int i=0;i<4;i++){
   if(!added[i].bind(fp,groups[i],extra[i])||!Arm::under(added[i].node,anchor)||!(mem<U>(added[i].node,0x108)&1)){
    record("[PAD] missing or already visible group %s",groups[i]);return false;
   }
  }
  for(auto& j:original)j.hide();
  for(int i=0;i<2;i++)mem<U>(added[i].node,0x108)&=~1u;
  active=true;return true;
 }
 bool valid(P fp)const{
  for(auto& j:original)if(!j.valid(fp)||!(mem<U>(j.node,0x108)&1))return false;
  for(int i=0;i<4;i++){
   bool visible=i<2||(i==2?display&&!authorized:authorized);
   if(!added[i].valid(fp)||bool(mem<U>(added[i].node,0x108)&1)==visible)return false;
  }
  return true;
 }
 void lcdMode(bool approve){
  display=true;authorized=approve;
  mem<U>(added[2].node,0x108)|=1u;
  mem<U>(added[approve?3:2].node,0x108)&=~1u;
 }
 void restore(P fp){
  if(!active)return;
  int lost=0;
  for(auto& j:added){
   if(j.valid(fp))mem<U>(j.node,0x108)|=1u;
   else ++lost;
  }
  for(auto& j:original){
   if(j.hidden&&!j.valid(fp))++lost;
   j.undo(fp,true);
  }
  record("[PAD] restore invalidPaths=%d",lost);active=false;
 }
} shell;
bool padRoute{},requested{},closing{},toggleOff{},verifiedNative{},verifiedCase{},verifiedLCD{};
double changedAt{};
const char* prompt="Waiting for native Tab";
bool samplePad(double t){
 P mesh=tracker.path.resolve(root);
 if(!mesh){
  static P key{};
  P body=Arm::locate(root,2),screen=body?Arm::locate(body,3):0;
  mesh=screen?Arm::lookup(screen,"Screen:0",key):0;
  if(!accessible(mesh,0x110)||mem<P>(mesh,0x28)!=screen||!tracker.path.capture(root,mesh)){
   tracker.reason="no Screen:0 path";return false;
  }
 }
 if(!accessible(mesh,0x110)||!Arm::read(mesh).ok())return false;
 bool visible=!(mem<U>(mesh,0x108)&1);
 for(U i=0;i<tracker.path.count;i++)if(mem<U>(tracker.path.links[i].parent,0x108)&1)visible=false;
 eye.sample(t,pipMenu(),visible,true,Arm::read(mesh).p);
 tracker.reason=visible?"Screen:0 path clear / pixels UNKNOWN":"culled path";
 return visible;
}
Result padUpdate(double t,P cam){
 undoPose();
 const auto s=flow.step;
 const double d=t-flow.since;
 const bool open=pipMenu();
 const bool down=held(opt.confirmVK)||(!ticket::localSelector()&&held(cfg.RequestKey));
 if(s!=Step::Hold)confirm.sample(down,false);
 report(t);
 if(s==Step::Lower){
  if(open)return stop("user Pipboy already open",t);
  samplePad(t);
  if(d>4)return stop("release chord / native key blocked",t);
  if(d>=.7*flow.scale&&!(!ticket::localSelector()&&held(cfg.RequestKey))&&pulse.start(opt.pipKey,t)){
   requested=true;flow.change(Step::Draw,t);
   record("[PAD] Tab sent id=%u menu=0 pixels=UNKNOWN",id);
  }
  return Result::Wait;
 }
 if(s==Step::Stow){
  if(shell.active)shell.restore(root);
  eye.menu=open;prompt="Waiting for native menu / camera return";
  if(flow.signal&&!flow.test)show(Clock::Static,t,.62);
  if(d>4)return stop("native stow timeout",t);
  if(open&&!closing&&!held(opt.pipKey)&&pulse.start(opt.pipKey,t)){
   closing=true;record("[PAD] native stow sent");
  }
  P u=ptr(0x30e8930);
  bool readyNow=!open&&!pulse.scan&&accessible(u,0x1f8)&&!mem<U>(u,0x1e0)&&!mem<U>(u,0x1e4)&&!mem<U>(u,0x1f0)&&
   mem<P>(cam,0x28)==initialState&&!mem<BYTE>(cam,0x1ab)&&!mem<BYTE>(cam,0x1aa);
  if(!readyNow)flow.stable=-1;
  else if(flow.stable<0)flow.stable=t;
  else if(t-flow.stable>=.15){
   flow.change(Step::Done,t);release();
   if(input.locked)return stop("input restore pending",t);
   if(flow.test)return Result::TestDone;
   if(!verifiedLCD||!verifiedCase||!verifiedNative||(flow.signal&&ui.peak!=id))return stop("native handoff blocked",t);
   native=false;paint=ui.ack==id;return Result::Enter;
  }
  return Result::Wait;
 }
 eye.opened|=open;eye.menu=open;
 if(open&&!pulse.scan&&d>.25&&held(opt.pipKey)){closing=true;return stop("manual Tab takeover",t);}
 bool clear=samplePad(t);
 if(s==Step::Draw){
  if(d>6)return stop(open?"native LCD absent or hidden":"Tab did not open menu",t);
  if(open&&clear&&d>=1.3*flow.scale&&eye.visibleSince>=0&&t-eye.visibleSince>.18){
   flow.change(Step::Hold,t);changedAt=t;
   prompt="1 Original grip visible? H / Num7";
   record("[PAD] PipboyMenu=1 LCD path clear motion=%d pixels=UNKNOWN",eye.motionSeen);
  }
  return Result::Wait;
 }
 if(!open){closing=true;return stop("native menu closed externally",t);}
 if(!clear)return stop("native path lost",t);
 if(shell.active&&!shell.valid(root))return stop("shell ownership changed",t);
 if(toggleOff&&s!=Step::Hold){flow.change(Step::Stow,t);return Result::Wait;}
 if(s==Step::Hold){
  if(toggleOff){flow.change(Step::Stow,t);return Result::Wait;}
  if(!confirm.sample(down,t-changedAt>.3))return Result::Wait;
  changedAt=t;
  if(!verifiedNative){
   verifiedNative=true;record("[PAD] original grip USER confirmed");
   if(flow.test==5){prompt="Native only / Ctrl+H to close";return Result::Wait;}
   if(!shell.bind(root))return stop("PIP-Pad variant unavailable",t);
   record("[PAD] patched NIF markers found root=%p dial=%p", (void*)shell.added[0].node,(void*)shell.added[1].node);
   prompt="2 WFS shell visible? H / Num7";record("[PAD] swapped 23 shapes pixels=UNKNOWN");
  }else if(!verifiedCase&&shell.active){
   verifiedCase=true;record("[PAD] shell USER confirmed");
   if(flow.test==2){flow.change(Step::Stow,t);return Result::Wait;}
   shell.lcdMode(false);sound.play(Clock::Link);
   prompt="3 WFS link screen visible? H / Num7";
  }else if(!verifiedLCD&&shell.display){
   verifiedLCD=true;record("[PAD] link screen USER confirmed");prompt="Testing controls";
   flow.change(flow.dial?Step::Dial:flow.swipe?Step::Swipe:Step::Authorize,t);
  }
  return Result::Wait;
 }
 if(s==Step::Dial||s==Step::Swipe){
  const bool dial=s==Step::Dial;
  gesture.apply(root,float(d/flow.scale),dial,!dial);
  if(gesture.failed)return stop("right arm path unavailable",t);
  if(d>=flow.scale){
   if(dial?!gesture.dialMoved:!gesture.wipeMoved)return stop(dial?"dial readback missing":"swipe readback missing",t);
   if(dial&&flow.swipe){sound.play(Clock::Wipe);flow.change(Step::Swipe,t);}
   else flow.change(Step::Authorize,t);
  }
 }else if(s==Step::Authorize){
  if(!shell.authorized){shell.lcdMode(true);sound.play(Clock::Authorize);prompt="Support authorized";}
  if(d>=(flow.test?2.:.65*flow.scale))flow.change(flow.test||!flow.signal?Step::Stow:Step::Signal,t);
 }else if(s==Step::Signal){
  show(Clock::Static,t,min(.62,d/opt.duration));
  if(d>=opt.duration*.62&&ui.peak==id)flow.change(Step::Stow,t);
  else if(d>opt.duration+1)return stop("signal peak missing",t);
 }
 return Result::Wait;
}

