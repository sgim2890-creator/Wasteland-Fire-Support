#pragma once
#include <atomic>
namespace standalone {
struct Options {
 int mode=0,score=0,basePoints=100,head=50,legend=150,hold=250,popup=1,hud=1,x=97,y=55,scale=100,opacity=94,pda=1,sound=1,bypass=0;
 int cost[3]{500,900,2200},delay[3]{30,60,120},limit[3]{1,1,1};
 void set(const char* k,double v){
#define OPTION(key,field,lo,hi) if(!_stricmp(k,"i" #key)){field=int(std::clamp(v,double(lo),double(hi)));return;}
  OPTION(CallMode,mode,0,5) OPTION(ScoreEnabled,score,0,1) OPTION(KillPoints,basePoints,0,5000)
  OPTION(HeadBonus,head,0,5000) OPTION(LegendBonus,legend,0,5000) OPTION(HoldMs,hold,100,1500)
  OPTION(ScorePopup,popup,0,1) OPTION(SupportHUD,hud,0,1) OPTION(HudX,x,0,100) OPTION(HudY,y,0,100)
  OPTION(HudSize,scale,50,180) OPTION(HudOpacity,opacity,10,100) OPTION(PDA,pda,0,1) OPTION(BypassPDA,bypass,0,1) OPTION(ControlsAudio,sound,0,1)
  OPTION(ArtCost,cost[0],1,50000) OPTION(AirCost,cost[1],1,50000) OPTION(GunCost,cost[2],1,50000)
  OPTION(ArtDelay,delay[0],0,3600) OPTION(AirDelay,delay[1],0,3600) OPTION(GunDelay,delay[2],0,3600)
  OPTION(ArtLimit,limit[0],1,99) OPTION(AirLimit,limit[1],1,99) OPTION(GunLimit,limit[2],1,99)
#undef OPTION
 }
};
inline Options opt;
struct State {
 int points{},earned[3]{},charges[3]{};
 float remaining[3]{};
};
static_assert(sizeof(State)==40);
struct Bank {
 State data{};
 double until[3]{},popupEnd{};
 int selected{},gain{},reason{};
 U serial{},kind{};
 uint64_t token{},sequence{};
 bool spent{};
 int policy()const{
  // Keep cooldown independent. Legacy policy 5 migrates in settings.
  if(!opt.score)return opt.mode==1||opt.mode==4?1:0;
  return opt.mode==3?3:opt.mode==1||opt.mode==4?4:2;
 }
 bool timed()const{return opt.mode==1||opt.mode==4;}
 bool purchase()const{return policy()==2||policy()==4;}
 int wait(int i,double t)const{return timed()?int(ceil(std::max(0.,until[i]-t))):0;}
 bool can(int i,double t)const{
  if(i<0||i>2||wait(i,t))return false;
  return purchase()?data.points>=opt.cost[i]:policy()!=3||data.charges[i]>0;
 }
 U mask(double t)const{return U(can(0,t))|U(can(1,t))*2|U(can(2,t))*4;}
 void normalize(){
  data.points=std::clamp(data.points,0,1000000000);
  for(int i=0;i<3;i++){
   data.charges[i]=std::clamp(data.charges[i],0,opt.limit[i]);
   data.earned[i]=data.charges[i]==opt.limit[i]?0:std::clamp(data.earned[i],0,opt.cost[i]-1);
  }
 }
 void award(bool head,bool legendary,double t){
  if(!opt.score)return;
  int n=opt.basePoints+head*opt.head+legendary*opt.legend;
  if(!n)return;
  if(policy()==3){
   for(int i=0;i<3;i++){
    if(data.charges[i]>=opt.limit[i])continue;
    int sum=data.earned[i]+n;
    data.charges[i]+=std::min(opt.limit[i]-data.charges[i],sum/opt.cost[i]);
    data.earned[i]=data.charges[i]==opt.limit[i]?0:sum%opt.cost[i];
   }
  }else data.points=std::min(1000000000,data.points+n);
  bool fresh=t>=popupEnd;
  gain=std::min(1000000000,(fresh?0:gain)+n);
  reason=(fresh?0:reason)|(head?1:0)|(legendary?2:0);
  popupEnd=t+1.3;++serial;
 }
 uint64_t call(U op,U i,uint64_t id,double t){
  if(i>2)return 0;
  if(!op)return 8|mask(t);
  if(op==1){
   if(token||!can(i,t))return 0;
   spent=false;kind=i;if(!++sequence)++sequence;return token=sequence;
  }
  if(!id||id!=token||i!=kind)return 0;
  if(op==3){token=0;spent=false;return 1;}
  if(op==6)return 1;
  if(op!=2)return 0;
  if(spent)return 1;
  if(!can(i,t))return 0;
  if(purchase())data.points-=opt.cost[i];
  if(policy()==3)--data.charges[i];
  if(timed())until[i]=t+opt.delay[i];
  spent=true;return 1;
 }
 State snapshot(double t)const{
  State s=data;
  for(int i=0;i<3;i++)s.remaining[i]=float(std::max(0.,until[i]-t));
  return s;
 }
 void restore(State s,double t){
  auto seq=sequence;auto rev=serial;*this={};sequence=seq;serial=rev;
  data=s;
  for(int i=0;i<3;i++)until[i]=t+(std::isfinite(s.remaining[i])?std::clamp(s.remaining[i],0.f,3600.f):0.f);
  normalize();
 }
};
inline Bank bank;
inline bool local=false;
inline uint64_t provider(U op,U i,uint64_t id){return bank.call(op,i,id,now());}
}
