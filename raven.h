#pragma once
struct RavenSettings {
#define G(k,d,lo,hi) int k=d;
#include "raven.inc"
#undef G
 void set(const char* key,double x){
#define G(k,d,lo,hi) if(!_stricmp(key,"iGS"#k))k=int(clamp(x,double(lo),double(hi)));
#include "raven.inc"
#undef G
 }
} gs;
enum class Stage{Idle,Validation,Cinematic,Preparing,Active,Overheated,Exiting,Restoring,Emergency};
struct RavenState {
 Stage stage{};
 bool running()const{return stage!=Stage::Idle;}
 bool combat()const{return stage==Stage::Active||stage==Stage::Overheated;}
 double next{},last{},finish{},release{},start{},cooldown{},nextShot{},nextScan{},nextAim{},lastShot{},lockUntil{};
 bool direct{},seen{},armed{},markers{},batteryDenied{};
 int ammo{},shots{},landed{},vision{},enemies{};double confirmed{};
 float heat{},kick{},angle{},zoom=1,want=1;
 V focus{},delta{};
 struct Round{V point;double due;V origin{},forward{};};
 deque<Round> rounds;
 size_t visibility{};struct Contact{V pos;int kind;bool visible{};U id{};V prior{};double updated{},span{};U slot{};};
 vector<Contact> contacts;
 int wait(double t)const{return standalone::local?0:int(ceil(max(0.,cooldown-t)));}
 void reset(){
  bool prior=seen;double until=cooldown;
  *this={};seen=prior;cooldown=until;
 }
 void activate(double t){
  stage=Stage::Active;next=0;finish=gs.Endless?numeric_limits<double>::infinity():t+gs.Duration;if(!standalone::local)cooldown=t+gs.Cooldown;ammo=gs.Ammo;
  nextShot=t;armed=false;
 }
 bool shoot(double t,bool down,bool clear){
  if(stage==Stage::Overheated){
   heat=float(max(0.,(lockUntil-t)/gs.Cool));
   if(t<lockUntil)return false;
   stage=Stage::Active;
  }
  if(!down||!clear||!ammo||t+1e-6<nextShot||stage!=Stage::Active)return false;
  if(!gs.Infinite)--ammo;
  ++shots;lastShot=t;nextShot=(t-nextShot>.04?t:nextShot)+1./gs.Rate;
  kick=1;
  if(gs.Heat){
   heat+=1.f/(gs.Rate*gs.Burst);
   if(heat>=.99999f){heat=1;stage=Stage::Overheated;lockUntil=t+gs.Cool;}
  }
  return true;
 }
} raven;
