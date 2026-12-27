#pragma once
// Real-time minimum dwell times. Menu and geometry gates are independent of time.
enum class Step {Prepare,Lower,Draw,Hold,Dial,Swipe,Authorize,Signal,Stow,Done,Failed,Tap};
const char* stepName(Step s){
 static constexpr const char* namesPda[]={"Preparing","LoweringWeapon","DrawingPDA","HoldingPDA","Dial","Swipe","Authorizing","Signal","Stowing","Completed","Failed","Tap"};
 return namesPda[int(s)];
}
struct Evidence {
 bool menu{},projected{},moving{},motionSeen{},opened{};
 double visibleSince=-1,lastMotion=-1,lastSeen=-1;
 pd04::Vec prev{},origin{};
 bool havePose{};
 void sample(double t,bool open,bool visible,bool pose,pd04::Vec at){
  menu=open;opened|=open;projected=visible;
  if(pose){
   if(!havePose){origin=prev=at;havePose=true;}
   if((at-prev).length()>.09f){lastMotion=t;prev=at;}
   if((at-origin).length()>.8f)motionSeen=true;
  }
  moving=lastMotion>=0&&t-lastMotion<.16;
  if(!open||!visible){visibleSince=-1;return;}
  if(visibleSince<0||t-lastSeen>.25)visibleSince=t;
  lastSeen=t;
 }
 bool confirmed(double t)const{return menu&&projected&&visibleSince>=0&&t-visibleSince>=.16&&motionSeen;}
};
struct Flow {
 Step step=Step::Prepare;
 int test{}; // 0 live, 1 sequence, 2 draw/hold, 3 dial, 4 swipe
 double since{},enteredAt{},scale=1,stable=-1;
 bool dial{},swipe{},signal{},signalOnly{};
 const char* fault=nullptr;
 void change(Step to,double t){
  if(step==to)return;
  record("[PDA] from=%s dwell=%.3f to=%s test=%d",stepName(step),t-enteredAt,stepName(to),test);
  step=to;enteredAt=since=t;stable=-1;
 }
 void fail(const char* why,double t){fault=why;change(Step::Failed,t);record("[PDA] FAILED reason=%s fallback=blocked",why);}
 bool performing()const{return step>=Step::Hold&&step<=Step::Signal&&!signalOnly;}
 void advance(double t,const Evidence& e,bool dialRead,bool swipeRead,bool peak,bool restored){
  double d=t-since;
  if(performing()&&(!e.menu||!e.projected)){
   if(!e.menu||t-e.lastSeen>.22)fail(e.menu?"projection lost":"PipboyMenu interrupted",t);
   return;
  }
  switch(step){
   case Step::Lower:if(d>=.7*scale)change(Step::Draw,t);break;
   case Step::Draw:
    if(d>=1.3*scale&&e.confirmed(t))change(Step::Hold,t);
    else if(d>1.3*scale+2.5)fail(!e.menu?"no PipboyMenu":!e.projected?"no visible Screen:0":!e.motionSeen?"no draw motion evidence":"unstable projection",t);
    break;
   case Step::Hold:
    if(d>=(test==1||test==2||test==5||test==6?10.:scale))change(dial?Step::Dial:swipe?Step::Swipe:test?Step::Stow:Step::Authorize,t);
    break;
   case Step::Dial:
    if(d>=scale){
     if(!dialRead&&!test)fail("dial movement not observed",t);
     else change(swipe?Step::Swipe:test?Step::Stow:Step::Authorize,t);
    }
    break;
   case Step::Swipe:
    if(d>=scale){
     if(!swipeRead&&!test)fail("swipe not observed",t);
     else change(test?Step::Stow:Step::Authorize,t);
    }
    break;
   case Step::Authorize:
    if(d>=(signalOnly?5.6:.6)*scale)change(Step::Signal,t);
    break;
   case Step::Signal:
    if(d>=.4*scale&&(!signal||peak))change(Step::Stow,t);
    else if(d>.4*scale+.8)fail("signal peak not acknowledged",t);
    break;
   case Step::Stow:
    if(!e.menu&&restored){
     if(stable<0)stable=t;
     if(t-stable>=.12)change(Step::Done,t);
    }else stable=-1;
    if(step==Step::Stow&&d>3)fail("menu/camera did not return",t);
    break;
   default:break;
  }
 }
 bool mayEnter()const{return !test&&!fault&&step==Step::Done;}
};
#ifdef WFS_TEST
struct Pulse {
 WORD scan{};double upAt{};
 bool emit(bool up){
  INPUT ev{};ev.type=INPUT_KEYBOARD;ev.ki.wScan=scan;ev.ki.dwFlags=KEYEVENTF_SCANCODE|(up?KEYEVENTF_KEYUP:0);
  return SendInput(1,&ev,sizeof ev)==1;
 }
 bool start(int vk,double t){
  if(scan||!foreground()||held(vk)||held(VK_MENU)||held(VK_CONTROL)||held(VK_SHIFT)||held(VK_LWIN)||held(VK_RWIN))return false;
  scan=WORD(MapVirtualKeyW(vk,MAPVK_VK_TO_VSC));
  if(!scan||!emit(false)){scan=0;return false;}
  upAt=t+.072;return true;
 }
 void tick(double t,bool force=false){
  if(scan&&(force||t>=upAt||!foreground())&&emit(true)){
   record("[PDA] native key released scan=%u held=%.3f",unsigned(scan),t-upAt+.072);scan=0;
  }
 }
} pulse;
#endif
bool menuBlocked(){
 static const char* other[]={"MainMenu","LoadingMenu","PauseMenu","Console","VATSMenu","DialogueMenu","ContainerMenu","BarterMenu","WorkshopMenu","SaveGameMenu","DeathMenu","TerminalMenu","LockpickingMenu","MessageBoxMenu","LevelUpMenu","HolotapeMenu"};
 static P ids[std::size(other)]{};
 P u=ptr(0x30e8930);
 if(!accessible(u,0x1f8))return true;
 for(int i=0;i<int(std::size(other));++i){
  if(!ids[i])call<P>(0x167c1e0,ids+i,other[i]);
  if(!ids[i]||call<bool>(0x1a80320,u,ids+i))return true;
 }
 return false;
}
int probeKey(){
 if(!opt.tests)return 0;
 static bool last[6]{};
 static constexpr int extra509[]={VK_F1,VK_F2,VK_F3,VK_F4,VK_F6,VK_F7};
 int result=0;
 for(int i=0;i<6;i++){
  int k=opt.testKeys[i];if(opt.functionKeys&&k&&held(extra509[i]))k=extra509[i];bool down=k&&held(k);
  if(down&&!last[i]&&held(VK_CONTROL)&&!held(VK_SHIFT)&&!held(VK_MENU)&&k!=cfg.RequestKey&&k!=cfg.RecoveryKey&&
     k!=cfg.exitKey&&k!=gunship::directKey()&&k!=cfg.PreviewKey&&k!=cfg.TargetKey&&k!=cfg.ChargeKey&&foreground())result=i+1;
  last[i]=down;
 }
 return result;
}
bool modelChord(bool edge,bool ctrl,bool alt,bool shift){
 return opt.chord&&edge&&ctrl&&!alt&&!shift;
}
