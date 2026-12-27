// Visual mode owns only gun shapes. Never gate PlayIdle or equipment on culling.
enum class Gate518 {WeaponVisible,LoweringWeapon,TransitionHidden,PreparingTerminal,TerminalPoseReady,RevealingTerminal,TerminalActive,RestoringEquipment};
Gate518 gate518{};
bool trace518{},legacy519{},check519{},grip519{},visual519{},hide519{},override519{},suppress519{};
unsigned test519{},ui521{},tasks521{},ticks521{};
double maxCost521{},lastQueue521{},report521{};
bool nativeClip521{};
static bool dispatch521(double stamp,double start,double end){
 return stamp-start>=.012&&stamp-end>=.009;
}
bool direct521()const{return visual519&&!nativeClip521;}
double maskAt519{};
const char* prev519="Idle";
const char* fallback519="none";
void configure519(){
 auto flag=[](const char* key,bool d=false){return Config::debugFlag(key,"RenderProbe",d?"true":"false");};
 trace518=flag("EnableDetailedFrameTrace")||flag("TraceTransition");
 legacy519=!visual519&&flag("EnableLegacyWorkingAnimation",true);
 check519=flag("EnablePoseReadyCheck",true);
 hide519=flag("EnableTransitionHiding",visual519);
 override519=flag("EnableVisibilityOverride",true);
 suppress519=flag("EnableDefaultPoseSuppression",true);
 nativeClip521=visual519&&test519>=3&&flag("NativeClip",true);
 mask517.gunOnly=visual519;
 record("[WFS][ROUTE] EquipmentFree=%d stage=%u legacy=%d hide=%d override=%d gripCheck=%d",visual519,test519,legacy519,hide519,override519,check519);
}
unsigned sample518{};
const char* state518()const{
 static constexpr const char* names518[]={"WeaponVisible","LoweringWeapon","TransitionHidden","PreparingTerminal","TerminalPoseReady","RevealingTerminal","TerminalActive","RestoringEquipment"};
 return names518[int(gate518)];
}
void change518(Gate518 state,double t){
 if(gate518==state)return;
 prev519=state518();gate518=state;
 record("[WFS][TRANSITION] state=%s dt=%.5f sample=%u",state518(),t-started,sample518);
}
bool adopt518(){
 if(liveRoot())return true;
 if((visual519&&!(native524&&!render.moved&&!restoring&&!act512.epoch))||!active516||!usable()||(act512.epoch&&!restoring))return false;
 P replacement=mem<P>(actor,0xb78);
 if(!replacement||!Render511::node(replacement))return false;
 Arm::readable={};
 if(!Arm::locate(replacement,5)||!Arm::locate(replacement,6))return false;
 record("[WFS][TRANSITION] fp replacement %p -> %p",(void*)root,(void*)replacement);
 pose514.clearRight(0);pose514.release(0);
 if(!restoring){
  pose514.captured=false;pose514.seen=false;pose514.stable=false;
  render.object=render.source=render.hand=0;render.moved=render.tried=render.second=false;render.next=0;
 }
 root=replacement;return true;
}
