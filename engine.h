#pragma once
#include "core.h"
#include <deque>
#include <vector>
#include "raven.h"
#include <shlobj.h>
#include <io.h>
#include <atomic>
std::atomic<U> sessionId{};
thread_local bool traceCalls=false;
DWORD gameThread{};
wchar_t logPath[MAX_PATH]{};
#include "perfRC.h"
#include "metrics.h"
template<class T>T& mem(P a,P n=0){return *reinterpret_cast<T*>(a+n);}
P base{};
#ifdef WFS_TEST
P simulated(P r);
#else
P simulated(P r){return base+r;}
#endif
void step(const char* name){if(cfg.Diagnostics||(cfg.Enabled&&cfg.VerboseLogging))record("%s",name);}
template<class R,class... A>R call(P r,A... a){
 auto fn=reinterpret_cast<R(*)(A...)>(simulated(r));
 if(traceCalls)record("BEFORE engine +%llX",r);
 if constexpr(is_void_v<R>){
  fn(a...);
  if(traceCalls)record("AFTER engine +%llX",r);
 }else{
  R value=fn(a...);
  if(traceCalls)record("AFTER engine +%llX",r);
  return value;
 }
}
bool accessible(P p,size_t n,bool write=false){
 MEMORY_BASIC_INFORMATION m{};
 if(p<65536||p%8||!VirtualQuery((void*)p,&m,sizeof m)||m.State!=MEM_COMMIT||
    (m.Protect&(PAGE_GUARD|PAGE_NOACCESS))||n>m.RegionSize-(p-P(m.BaseAddress)))return false;
 return !write||(m.Protect&(PAGE_READWRITE|PAGE_WRITECOPY|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
bool executable(P p){
 MEMORY_BASIC_INFORMATION m{};
 return p&&VirtualQuery((void*)p,&m,sizeof m)&&m.State==MEM_COMMIT&&!(m.Protect&PAGE_GUARD)&&
   (m.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
bool stateOK(P s,P c,U id){
 return accessible(s,id==3?0x58:0x28,id==3)&&mem<P>(s,0x18)==c&&mem<U>(s,0x20)==id&&
   accessible(mem<P>(s),0x70)&&executable(mem<P>(mem<P>(s),0x60));
}
// Caller checked the complete camera header in the same read sequence.
bool cameraFieldsOK(P c){
 if(!accessible(mem<P>(c,0x20),0xb0))return false;
 P s=mem<P>(c,0x28);
 if(!accessible(s,0x28))return false;
 U id=mem<U>(s,0x20);
 return id<13&&s==mem<P>(c,0xe0+8*id)&&stateOK(s,c,id);
}
bool cameraOK(P c){return accessible(c,0x1b0)&&cameraFieldsOK(c);}
P ptr(P r){return mem<P>(base+r);}
bool bind(const char* path){
 struct Addr{P id,rva;};
 Addr ids[]={{2267897,0x1659400},{2267903,0x16596d0},{2284747,0x1a80320},{2270101,0x16c8570},{2268666,0x167c1e0},{2219437,0x9893f0},{2201138,0x513db0},{2200740,0x4f4640},{1305073,0x2685e80},{4799306,0x31f0b80},{2268250,0x1668e20},{2268251,0x1668f20},{2248280,0x10223d0},{2222440,0xa37270},{4796065,0x30e6e58},{2698073,0x32dd370},{4796314,0x30e8930},{4796135,0x30e7100},
 {2698044,0x32dd158},{2703179,0x339f420},{2666307,0x2f4ba38},{2666308,0x2f4ba3c},
 {2267970,0x165bae0},{2248368,0x1027920},{2214742,0x827dd0},{2230668,0xcbbb40},
 {2228517,0xc1e820},{2236622,0xe23850},{2200263,0x4cab60},{2277770,0x1878c50},
 {2277771,0x1878c70},{2192040,0x2cfd20},{2236642,0xe25970},{2201833,0x531490},{2229968,0xc7bba0},
 {4471522,0x1e02a0},{2267872,0x1657de0},{2267874,0x1658240},{4796297,0x30e88b0},
 {2268244,0x16688c0},{2268263,0x166a620},{2268265,0x166a7b0},{2268272,0x166ad20}};
 FILE* fp{};
 if(fopen_s(&fp,path,"rb"))return false;
 P n{};Addr a{};
 bool ok=fread(&n,8,1,fp)&&n<=2000000;
 for(P i=0;ok&&i<n;i++){
  ok=fread(&a,sizeof a,1,fp)==1;
  for(auto& b:ids)if(a.id&&a.id==b.id&&a.rva==b.rva)b.id=0;
 }
 fclose(fp);
 for(auto b:ids)if(b.id){record("Missing ID %llu",b.id);return false;}
 base=P(GetModuleHandleW(nullptr));return ok;
}
P player(){return ptr(0x32dd370);}
P camera(){return ptr(0x30e6e58);}
P manager(){return ptr(0x30e88b0);}
bool hostile(P a,P p){return !(mem<U>(a,0x2d0)&(1u<<26))&&call<bool>(0xc7bba0,a,p);}
bool exterior(P c){return c&&!(mem<BYTE>(c,0x40)&1)&&mem<BYTE>(c,0x44)==8&&mem<P>(c,0xd0)&&mem<P>(c,0xc8);}
#include "optics.h"
// Scoped to one synchronous grid walk. No cached pointer survives a tick.
struct ReadRegions{
 struct Span{P first{},end{};};
 array<Span,8> recent{};
 unsigned cursor{};
 bool has(P a,size_t bytes){
  if(a<65536||a%8||a>UINTPTR_MAX-bytes)return false;
  for(auto r:recent)if(a>=r.first&&a+bytes<=r.end)return true;
  MEMORY_BASIC_INFORMATION m{};
  if(!VirtualQuery((void*)a,&m,sizeof m)||m.State!=MEM_COMMIT||
     (m.Protect&(PAGE_GUARD|PAGE_NOACCESS))||!(m.Protect&0xee))return false;
  Span r{P(m.BaseAddress),P(m.BaseAddress)+m.RegionSize};
  recent[cursor++%recent.size()]=r;
  if(a+bytes<=r.end)return true;
  // A single readable reference can straddle a copy-on-write boundary.
  // Check every contiguous range before publishing the combined span.
  P end=r.end;
  while(end<a+bytes){
   MEMORY_BASIC_INFORMATION more{};
   if(!VirtualQuery((void*)end,&more,sizeof more)||more.State!=MEM_COMMIT||
      more.AllocationBase!=m.AllocationBase||P(more.BaseAddress)!=end||
      (more.Protect&(PAGE_GUARD|PAGE_NOACCESS))||!(more.Protect&0xee)||
      !more.RegionSize||end>UINTPTR_MAX-more.RegionSize)return false;
   end+=more.RegionSize;
  }
  recent[cursor++%recent.size()]={r.first,end};
  return true;
 }
};
struct Grid{
 ReadRegions regions;
 P previous{};
 P cells{};U n{};
 Grid(){
  P tes=ptr(0x32dd158),g=regions.has(tes,0x20)?mem<P>(tes,0x18):0;
  if(regions.has(g,0x20)){cells=mem<P>(g,0x18);U s=mem<U>(g,0x10);if(s&&s<=31&&regions.has(cells,s*s*sizeof(P)))n=s*s;}
 }
 P at(U i){
  if(i>=n)return 0;
  P cell=mem<P>(cells,i*8);return regions.has(cell,0xd8)?cell:0;
 }
 P find(V v,P world){
  if(!world||!finiteVec(v))return 0;
  double x=floor(double(v.x)/4096),y=floor(double(v.y)/4096);
  auto matches=[&](P c){
   if(!exterior(c)||mem<P>(c,0xc8)!=world)return false;
   P xy=mem<P>(c,0x50);
   return regions.has(xy,8)&&mem<int>(xy)==x&&mem<int>(xy,4)==y;
  };
  if(previous&&matches(previous))return previous;
  for(U i=0;i<n;i++){
   P c=at(i);if(c!=previous&&matches(c)){previous=c;return c;}
  }
  return 0;
 }
};
struct Pick{
 alignas(16) BYTE data[0xe0]{};
 Pick(){call<void>(0xcbbb40,data);}
 ~Pick(){call<void>(0xc1e820,data);}
};
int lastLayer=-1;
const char* rayReason="not attempted";
float lastFraction{};
bool miss(const char* why){rayReason=why;return false;}
// Solid layers from Fallout4.esm COLL. Actor volumes, triggers and water
// require a second pick, never an estimated impact point.
bool solidLayer(int layer){
 switch(layer){
 case 1:case 2:case 3:case 4:case 9:case 10:case 13:case 14:case 17:
 case 19:case 20:case 26:case 28:case 29:case 31:case 55:return true;
 default:return false;
 }
}
int firstLayer=-1;
bool trace(V from,P world,V& out,V dir={0,0,-1}){
 stats41::Timed timedRay(stats41::Ray);if(stats41::enabled)++stats41::rays;
 firstLayer=lastLayer=-1;lastFraction=0;
 if(!finiteVec(from))return miss("R01 invalid origin");
 if(!world)return miss("R02 missing world");
 if(!unit(dir)||dir.z>=-.04f)return miss("R03 invalid downward direction");
 Grid grid;
 P cell=grid.find(from,world);
 if(!cell)return miss("R04 origin cell unloaded");
 constexpr U filters[]={41,42,46};
 float depth=max(1024.f,(obs.anchor.z-200*cfg.UnitsPerMeter-from.z)/dir.z);
 V obstruction{};int blocker=-1;
 // A filter change alone can hit the very same actor volume. After the
 // original casts, restart vertically below it, advancing past nested volumes.
 for(int i=0;i<9;i++){
  if(i>=3){
   if(blocker<0)break;
   from=obstruction;from.z-=i==3?2.f:8.f;
   dir={0,0,-1};
   cell=grid.find(from,world);
   if(!cell)return miss("R05 obstruction cell unloaded");
  }
  float length=i?max(depth,65536.f):depth;
  V end{from.x+dir.x*length,from.y+dir.y*length,from.z+dir.z*length};
  if(!finiteVec(end))return miss("R06 invalid endpoint");
  if(stats41::enabled)++stats41::picks;
  Pick q;
  call<void>(0xe23850,q.data,&from,&end);
  mem<U>(P(q.data),12)=filters[i<3?i:1];
  call<P>(0x4cab60,cell,q.data);
  if(!call<bool>(0x1878c50,q.data)){
   rayReason="R07 no collision";
   if(i>=3)return miss("R08 no ground below obstruction");
   continue;
  }
  lastLayer=mem<U>(P(q.data),0xac)&127;
  if(i==0)firstLayer=lastLayer;
  float f=call<float>(0x1878c70,q.data);lastFraction=f;
  if(!isfinite(f)||f<0||f>1)return miss("R09 invalid hit fraction");
  V hit{lerp(from.x,end.x,f),lerp(from.y,end.y,f),lerp(from.z,end.z,f)};
  if(!finiteVec(hit))return miss("R10 nonfinite hit");
  if(!grid.find(hit,world))return miss("R11 hit cell unloaded");
  if(!solidLayer(lastLayer)){
   if(blocker<0||i>=3){obstruction=hit;blocker=lastLayer;}
   rayReason="R12 nested non-solid obstruction";continue;
  }
  if(f==0){rayReason="R13 inside geometry";continue;}
  out=hit;rayReason=i>=3?"ground below obstruction":i?"fallback surface":"surface";return true;
 }
 return false;
}
struct Array{P* data;U cap,pad,size,pad2;bool sane()const{return size<=cap&&size<100000&&(!size||data);}};
static_assert(sizeof(Array)==24);
// A hint is an array index, never a persisted game address. The current
// list and candidate are validated on every hit, including after loading.
template<class Match>
P findForm(const Array& list,U& hint,ReadRegions& region,Match match){
 if(!list.sane()||!list.size||!region.has(P(list.data),list.size*sizeof(P)))return 0;
 if(hint<list.size&&match(list.data[hint]))return list.data[hint];
 for(U i=0;i<list.size;i++)if(i!=hint&&match(list.data[i])){
  hint=i;return list.data[i];
 }
 return 0;
}
P batterySignal(){
 P d=ptr(0x30e7100);
 if(!accessible(d,0x68+24*0xc))return 0;
 ReadRegions region;
 static U hint=UINT32_MAX;
 return findForm(mem<Array>(d,0x68+24*0x0b),hint,region,[&](P a){
  if(!region.has(a,0x38)||(mem<U>(a,0x14)&0xfff)!=0x800||mem<BYTE>(a,0x1a)!=0x0b)return false;
  P name=mem<P>(a,0x20);
  return accessible(name,sizeof("WFS030_BatterySignal"))&&!strcmp((const char*)name,"WFS030_BatterySignal")&&accessible(a,0x38,true);
 });
}
P explosion(bool gun=false,bool visual=false){
 P d=ptr(0x30e7100);
 if(!accessible(d,0x68+24*0x5b))return 0;
 U wanted=0xae812;
 if(visual||gun||cfg.damage!=200){
  P a=batterySignal();if(!a)return 0;
  wanted=mem<U>(a,0x14)+(visual?8:gun?3:2);
 }
 static U hints[4]{UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};
 auto& hint=hints[visual?3:gun?2:cfg.damage!=200?1:0];
 ReadRegions region;
 P a=findForm(mem<Array>(d,0x68+24*0x5a),hint,region,[&](P form){
  return region.has(form,0x130)&&mem<U>(form,0x14)==wanted&&mem<BYTE>(form,0x1a)==0x5a;
 });
 if(!a)return 0;
 if(visual)return region.has(a,0x148)&&mem<float>(a,0x120)==0&&mem<float>(a,0x128)==0?a:0;
 if(wanted!=0xae812){
  if(!accessible(a,0x148,true))return 0;
  mem<float>(a,0x120)=float(gun?cfg.GunDamage:cfg.damage);
 }
 return a;
}
bool nearbyFriendly{};
const char* rejection="";
bool deny(const char* reason){rejection=reason;return false;}
bool safe(V target,P form,bool approval=false,bool gun=false,bool gsRound=false){
 stats41::Timed timedSafe(stats41::Protection);
 rejection="";
 if(approval)nearbyFriendly=false;
 if(!finiteVec(target))return deny("S01 invalid target");
 if(!form)return deny("S02 missing explosion");
 float radius=mem<float>(form,0x128);
 if(!(radius>0&&radius<20000)){record("13 EXPL invalid radius=%g",radius);return deny("S03 invalid blast radius");}
 radius+=gsRound?gs.Margin*.1f*cfg.UnitsPerMeter:(gun?cfg.GunMargin:cfg.SafetyMargin)*cfg.UnitsPerMeter;
 P p=player();
 if(!approval&&(gsRound?gs.Self:!cfg.PlayerDamage)&&dist(target,mem<V>(p,0xd0))<=radius){
  if(!gsRound||gs.Debug)record("12/13 player distance=%.1f exclusion=%.1f",dist(target,mem<V>(p,0xd0)),radius);return deny("S04 PlayerDamage=0");
 }
 if(!approval&&(gsRound?!gs.Friends:cfg.FriendlyDamage))return true;
 bool warnOnly=approval;
 if(warnOnly&&!cfg.WarnFriendlyNearby)return true;
 float warningRadius=radius+(approval?cfg.Radius*cfg.UnitsPerMeter:0);
 Grid grid;
 for(U i=0;i<grid.n;i++){
  P c=grid.at(i);if(!exterior(c)||mem<P>(c,0xc8)!=mem<P>(mem<P>(p,0xb8),0xc8))continue;
  P xy=mem<P>(c,0x50);
  if(grid.regions.has(xy,8)){
   float x=float(mem<int>(xy))*4096.f,y=float(mem<int>(xy,4))*4096.f;
   if(target.x+warningRadius<x||target.x-warningRadius>x+4096||
      target.y+warningRadius<y||target.y-warningRadius>y+4096)continue;
  }
  auto refs=mem<Array>(c,0x70);if(!refs.sane()||(refs.size&&!grid.regions.has(P(refs.data),refs.size*sizeof(P)))){
   if(approval)continue;
   return deny("S05 invalid protection scan");
  }
  for(U j=0;j<refs.size;j++){
   P a=refs.data[j];
   if(a!=p&&grid.regions.has(a,0x1b)&&mem<BYTE>(a,0x1a)==0x41&&grid.regions.has(a,0x2d4)){
    U life=(mem<U>(a,0x130)>>17)&15;
    if(life==1||life==2||(gsRound&&life==5))continue;
   }
   if(a!=p&&grid.regions.has(a,0x1b)&&mem<BYTE>(a,0x1a)==0x41&&grid.regions.has(a,0x2d4)&&dist(target,mem<V>(a,0xd0))<=warningRadius&&!hostile(a,p)){
    bool companion=(mem<U>(a,0x2d0)&(1u<<26))!=0;
    if(approval){
     nearbyFriendly=true;return true;
    }
    if(!gsRound||gs.Debug)record("12/13 friendly=%08X distance=%.1f exclusion=%.1f",mem<U>(a,0x14),dist(target,mem<V>(a,0xd0)),radius);return deny(companion?"S06 companion FriendlyDamage=0":"S07 nonhostile FriendlyDamage=0");
   }
  }
 }
 return grid.n>0||deny("S08 no loaded cells");
}
// FO4 1.11.240: the EXPL branch at +2E6570 builds this data and calls
// +E25970. Supply the actor before the engine creates the attack cause.
struct alignas(16) ExplosionSpawn{
 P form{},cell{},attacker{},source{},other[4]{};
 V position{};float pad{};
 float rotation[3][4]{{1,0,0,0},{0,1,0,0},{0,0,1,0}};
 float scale=1.f;U reserved[3]{};
};
static_assert(offsetof(ExplosionSpawn,attacker)==0x10&&offsetof(ExplosionSpawn,position)==0x40&&
 offsetof(ExplosionSpawn,rotation)==0x50&&offsetof(ExplosionSpawn,scale)==0x80&&sizeof(ExplosionSpawn)==0x90);
bool fire(V v,P world,P form,bool gun=false,bool gsRound=false){
 if(!form)return deny("F01 missing EXPL 000AE812");
 P actor=player(),tes=ptr(0x32dd158);
 if(!accessible(actor,0x140)||mem<U>(actor,0x14)!=0x14||mem<BYTE>(actor,0x1a)!=0x41)
  return deny("F08 player unavailable");
 if(!safe(v,form,false,gun,gsRound))return false;
 P cell=Grid{}.find(v,world);
 if(!cell||!tes||!call<bool>(0x2cfd20,tes,cell,false))return deny("F09 unavailable impact cell");
 ExplosionSpawn data;
 data.form=form;data.cell=cell;data.attacker=gsRound&&!gs.Credit?0:actor;
 data.position=v;data.position.z+=12;
 P blast{};{ticket::Impact origin(gsRound?2u:gun?1u:0u);stats41::Timed explosionCost(stats41::Impact);blast=call<P>(0xe25970,&data);}
 if(!gsRound&&!gun)record("[WFS_EXPLOSION] form=%08X xyz=%.1f,%.1f,%.1f nativeRef=%p damage=UNKNOWN",mem<U>(form,0x14),v.x,v.y,v.z,(void*)blast);
 if(!blast)return deny("F02 explosion creation failed");
 // Borrowed engine reference. Do not assign a second cause or award XP here.
 if((gsRound?gs.Debug:cfg.Enabled)&&accessible(blast,0x5a8))
  record("13 native EXPL player=00000014 attackerHandle=%08X cause=%d",mem<U>(blast,0x590),mem<P>(blast,0x5a0)!=0);
 return true;
}
struct Ownership{
 P cam{},original{},freeState{},input{},layer{},cell{},world{};
 bool locked{},slow{},active{};
 float old{},owned{};
 bool timed{};
 U corrections{};
 float gain=1,entryGain=1;
 double verifyUntil{};
 bool shifted(float value)const{
  return entryGain!=1&&matches(value,owned/entryGain);
 }
 // A real-time Raven session releases the targeting slowdown but still
 // owns its delayed camera conversion until the original camera returns.
 bool touchedTimer{},lostTimer{};
 float entryTarget{};
 bool atBaseline()const{
  return !lostTimer&&isfinite(old)&&old==entryTarget&&
   matches(mem<float>(base+0x2f4ba38),old)&&matches(mem<float>(base+0x2f4ba3c),entryTarget);
 }
 void reportTime(const char* where)const{
  record("08 %s baseline=%.9g/%.9g measured=%.9g/%.9g owned=%.9g gain=%.9g/%.9g slow=%d touched=%d external=%d",
   where,old,entryTarget,mem<float>(base+0x2f4ba38),mem<float>(base+0x2f4ba3c),owned,gain,entryGain,slow,touchedTimer,lostTimer);
 }
 void yieldTime(){
  lostTimer=true;timed=slow=touchedTimer=false;verifyUntil=0;
  reportTime("external timer preserved");
 }
 bool converted(float value,float source)const{
  return !matches(entryGain,1.f)&&matches(value,source*entryGain);
 }
 void verifyReturn(){
  if(!verifyUntil||active||cam)return;
  if(now()>verifyUntil||lostTimer||!touchedTimer){
   verifyUntil=0;reportTime("settled");return;
  }
  float cur=mem<float>(base+0x2f4ba38),goal=mem<float>(base+0x2f4ba3c);
  if(cur!=goal){yieldTime();return;}
  if(matches(cur,old))return;
  if(!converted(cur,old)&&!converted(cur,owned)&&!shifted(cur)){yieldTime();return;}
  reportTime("post-camera before");
  verifyUntil=0;gain=entryGain;
  writeSpeed(old);
  reportTime("post-camera after");
 }
 // A stable external slowdown is not evidence of an orphaned WFS timer.
 bool resetResidual(){
  float cur=mem<float>(base+0x2f4ba38),goal=mem<float>(base+0x2f4ba3c);
  if(active||cam||slow||lostTimer||!touchedTimer||cur!=goal||old!=entryTarget||
     !(converted(cur,old)||converted(cur,owned)||shifted(cur))){
   reportTime("manual reset refused");return false;
  }
  gain=entryGain;verifyUntil=0;
  bool ok=writeSpeed(old);
  if(ok)touchedTimer=false;
  return ok;
 }
 bool timeFault{};
 static bool matches(float a,float b){return isfinite(a)&&abs(a-b)<=max(.0000001f,abs(b)*.00001f);}
 // The installed timer setter can scale its argument. Measure its synchronous result,
 // never feed a modified speed back as the next session's starting value.
 bool writeSpeed(float desired){
  auto& cur=mem<float>(base+0x2f4ba38);auto& goal=mem<float>(base+0x2f4ba3c);
  auto accepted=[&]{
   if(!matches(cur,desired)||!matches(goal,desired))return false;
   touchedTimer=true;
   if(desired==old){cur=old;goal=entryTarget;}
   reportTime("setter after");return true;
  };
  reportTime("setter before");
  float arg=desired/gain;
  call<void>(0x165bae0,base+0x339f420,arg,true);
  if(accepted())return true;
  record("08 setter argument=%g expected=%g measured=%g/%g",arg,desired,cur,goal);
  float measured=goal/arg;
  if(cur==goal&&isfinite(measured)&&measured>=.5f&&measured<=2.f&&desired/measured<=4.f){
   gain=measured;
   call<void>(0x165bae0,base+0x339f420,desired/gain,true);
   record("08 compensated gain=%g result=%g/%g",gain,cur,goal);
   if(accepted())return true;
  }
  // Same main-thread call, no intervening frame. Undo only this failed write.
  cur=old;goal=entryTarget;timeFault=true;timed=slow=false;
  record("08 unsafe setter result rolled back=%g",old);
  return false;
 }
 void syncSpeed(){
  if(!active||!cam||camera()!=cam||mem<P>(cam,0x28)!=freeState)return;
  float cur=mem<float>(base+0x2f4ba38),goal=mem<float>(base+0x2f4ba3c);
  // A camera conversion can precede the state-change notification by one tick.
  if(touchedTimer&&cur==goal&&converted(cur,slow?owned:old)){
   reportTime("camera conversion before state change");
   timeFault=true;return;
  }
  if(!timed){
   if(touchedTimer&&!slow&&!atBaseline())yieldTime();
   return;
  }
  float wanted=slow?owned:old;
  if(matches(cur,wanted)&&matches(goal,wanted))return;
  if(slow&&cur==goal&&shifted(cur)){
   record("08 free camera changed gain actual=%g desired=%g",cur,wanted);
   gain=1;
  }else if(cur!=goal||(goal!=1.f&&!matches(goal,old))){
   record("08 external change current=%g target=%g wanted=%g",cur,goal,wanted);
   yieldTime();return;
  }
  if(++corrections>3){
   record("08 repeated timer overwrite; restore baseline once and exit");
   if(!matches(cur,old))writeSpeed(old);
   timed=false;slow=false;timeFault=true;return;
  }
  writeSpeed(wanted);
 }
 // Movement, look, actions, menus, MainFour and combat. Preserve console.
 static constexpr U mask=0xfef;
 // OtherInputEvents: activation, POV, VATS, favorites, running, sprint.
 static constexpr U otherMask=0x53a;
 U layerOther{};
 U initialMask{},forceBefore{},forceOtherBefore{},layerMask{};
 P forceManager{};
 bool touchedFree{},checkedBegin{},flipped{};
 float pitch{};
 array<BYTE,0x14> freeBefore{};
 void guardFreeInput(){
  if(checkedBegin||!cam||!locked||!ownsInput()||!mem<BYTE>(freeState,0x24))return;
  checkedBegin=true;
  // FreeCameraState::Begin forces Move/Look on. Remove only the two new bits.
  U f=mem<U>(input,0x120);
  U added=(f&3u)&~forceBefore;
  if(added&&f==(forceBefore|3u)){
   call<void>(0x1668e20,input,added,false);
   record("FreeCamera Begin forced=%08X added=%08X now=%08X",f,added,mem<U>(input,0x120));
  }
 }
 bool ownsInput(){
  if(!accessible(layer,8)||!accessible(input,0x180)||input!=manager())return false;
  auto& wrappers=mem<Array>(input,0x148);
  if(!wrappers.sane()||!accessible(P(wrappers.data),wrappers.size*8ull))return false;
  for(U i=0;i<wrappers.size;i++)if(wrappers.data[i]==layer)return mem<U>(layer)==i;
  return false;
 }
 void controls(bool enable){
  const U id=mem<U>(layer);
  if(layerMask)call<bool>(0x166a620,input,id,layerMask,enable,3);
  if(layerOther)call<bool>(0x166a7b0,input,id,layerOther,enable,3);
 }
 void restoreSpeed(){
  if(!slow)return;
  try{
   float cur=mem<float>(base+0x2f4ba38),goal=mem<float>(base+0x2f4ba3c);
   reportTime("restore before");
   if(cur!=goal||lostTimer){yieldTime();return;}
   if(!matches(cur,old)){
    if(shifted(cur))gain=1;
    else if(converted(cur,owned))gain=entryGain;
    else if(!matches(cur,owned)&&!(timed&&cur==1.f)){yieldTime();return;}
    writeSpeed(old);
   }
   slow=false;
   reportTime("restore after");
  }catch(...){record("08 timer restore failed");}
 }
 void restore(){
  active=false;restoreSpeed();
  if(cam&&touchedTimer&&!lostTimer&&!verifyUntil){verifyUntil=now()+2.;reportTime("camera return armed");}
  if(cam){
   try{
    if(cam==camera()&&cameraOK(cam)&&mem<P>(cam,0x28)==freeState&&
      stateOK(original,cam,original==mem<P>(cam,0xe0)?0:8)&&
      (original==mem<P>(cam,0xe0)||original==mem<P>(cam,0x120))){
     P m=manager();
     bool sameManager=m==forceManager&&accessible(m,0x180);
     U beforeEnd=sameManager?mem<U>(m,0x120):0;
     U otherEnd=sameManager?mem<U>(m,0x124):0;
     // Balance ToggleFreeCameraMode's saved-state stack before a direct fallback.
     call<void>(0x1027920,cam,false);
     if(camera()==cam&&cameraOK(cam)){
      P next=mem<P>(cam,0x28);
      if(next!=original&&(next==freeState||next==mem<P>(cam,0xe0)||next==mem<P>(cam,0x120)))
       call<void>(0x827dd0,cam,original);
     }
     if(camera()==cam&&accessible(cam,0x1b0)&&mem<P>(cam,0x28)!=freeState){
      // End clears both forced masks. Keep the state that was still present at exit.
      if(sameManager&&manager()==m){
       U lost=(beforeEnd&(~3u|forceBefore))&~mem<U>(m,0x120);
       U lostOther=otherEnd&~mem<U>(m,0x124);
       if(lost)call<void>(0x1668e20,m,lost,true);
       if(lostOther)call<void>(0x1668f20,m,lostOther,true);
      }
      if(touchedFree&&mem<P>(cam,0xf8)==freeState&&stateOK(freeState,cam,3)){
       memcpy((void*)(freeState+0x28),freeBefore.data(),freeBefore.size());
      }
      touchedFree=false;
     }
    }
    if(cam!=camera()||!accessible(cam,0x30)||mem<P>(cam,0x28)!=freeState)cam=0;
   }catch(...){record("camera restore failed");}
  }
  if(!cam&&verifyUntil){reportTime("camera returned");verifyReturn();}
  if(locked){
   try{
    if(ownsInput()){
     controls(true);
     auto& layers=mem<Array>(input,0x130);U i=mem<U>(layer);
     locked=layers.sane()&&i<layers.size&&accessible(P(layers.data),layers.size*8ull)&&
      ((U(layers.data[i])&layerMask)!=layerMask||
        (U(layers.data[i]>>32)&layerOther)!=layerOther);
    }else locked=false;
   }catch(...){record("input restore failed");}
  }
  if(!locked)layerMask=layerOther=0;
  if(!locked&&layer&&!ownsInput()){record("stale layer detached");layer=0;}
  if(!locked&&layer){
   try{P oldLayer=layer;layer=0;call<U>(0x166ad20,oldLayer);}
   catch(...){record("release input layer failed");}
  }
 }
 const char* failure="none";
 bool reject(const char* why){
  failure=why;record("07 blocked: %s cam=%p original=%p free=%p input=%p layer=%p active=%d locked=%d slow=%d",
   why,(void*)cam,(void*)original,(void*)freeState,(void*)input,(void*)layer,active,locked,slow);
  return false;
 }
 bool prepareLayer(){
  step("BEFORE input layer allocation");
  if(!ownsInput()){
   input=manager();layer=0;
   if(!accessible(input,0x180,true))return reject("input manager inaccessible");
   if(mem<BYTE>(input,0x178))return reject("input manager save/load=1");
   if(!call<bool>(0x16688c0,input,&layer,"WastelandFireSupport"))return reject("AllocateNewLayer returned 0");
   if(!ownsInput())return reject("layer not registered");
  }
  auto& layers=mem<Array>(input,0x130);
  if(!layers.sane()||!accessible(P(layers.data),layers.size*8ull)||mem<U>(layer)>=layers.size)return reject("layer index outside manager");
  initialMask=U(layers.data[mem<U>(layer)])&mask;
  layerMask=initialMask;
  layerOther=U(layers.data[mem<U>(layer)]>>32)&otherMask;
  step("AFTER input layer allocation");
  return true;
 }
 bool blockLayer(U requiredOff=0x41){
  if(!ownsInput())return reject("layer lost after camera change");
  step("BEFORE input block");
  locked=true;controls(false);guardFreeInput();
  if(!ownsInput())return reject("input layer changed during lock");
  const auto& applied=mem<Array>(input,0x130);
  U slot=mem<U>(layer);
  if(!applied.sane()||slot>=applied.size||!accessible(P(applied.data),applied.size*8ull)||
     (applied.data[slot]&(P(layerOther)<<32|layerMask)))return reject("tactical input layer incomplete");
  if((mem<U>(input,0x118)|mem<U>(input,0x120))&requiredOff){
   record("07 input enabled=%08X forced=%08X",mem<U>(input,0x118),mem<U>(input,0x120));
   return reject("movement or attack still enabled");
  }
  step("AFTER input block");
  return true;
 }
 bool take(P c,P parent,bool cameraOnly=false){
  failure="none";timeFault=false;
  bool cameraOn=cfg.Camera,inputOn=cfg.InputBlock,timeOn=cfg.TimeScale&&!cameraOnly&&cfg.Slow<1.f;
  step("BEFORE ownership validation");
  if(cam||locked||slow||!c||!exterior(parent))return reject("ownership pending or cell not exterior");
  checkedBegin=touchedFree=flipped=false;layerMask=layerOther=0;
  original=mem<P>(c,0x28);freeState=mem<P>(c,0xf8);
  if(!original||(cameraOn&&(!stateOK(freeState,c,3)||!cameraOK(c)))||
    (original!=mem<P>(c,0xe0)&&original!=mem<P>(c,0x120)))return reject("invalid first/third/free camera state");
  forceManager=manager();
  const bool haveManager=accessible(forceManager,0x180);
  forceBefore=haveManager?mem<U>(forceManager,0x120):0;
  forceOtherBefore=haveManager?mem<U>(forceManager,0x124):0;
  verifyReturn();
  old=mem<float>(base+0x2f4ba38);entryTarget=mem<float>(base+0x2f4ba3c);
  touchedTimer=lostTimer=false;owned=0;
  if(timeOn&&(!(isfinite(old)&&old>0&&old*cfg.Slow>0)||mem<float>(base+0x2f4ba3c)!=old)){
   record("08 preserve other time owner current=%g target=%g",old,mem<float>(base+0x2f4ba3c));timeOn=false;
  }
  timed=timeOn;corrections=0;entryGain=gain=1;verifyUntil=0;
  reportTime("capture");
  if(timeOn&&old<.10f){timeFault=true;return reject("unstable low timer baseline; refusing further slowdown");}
  cell=parent;world=mem<P>(cell,0xc8);
  record("AFTER validation cam=%p current=%p free=%p cell=%p world=%p time=%.3f",(void*)c,(void*)original,(void*)freeState,(void*)cell,(void*)world,old);
  if(inputOn){
  if(!prepareLayer())return false;
  }
  if(cameraOn){
  if(camera()!=c||!cameraOK(c)||mem<P>(c,0x28)!=original)return reject("camera changed before switch");
  memcpy(freeBefore.data(),(void*)(freeState+0x28),freeBefore.size());
  touchedFree=true;cam=c;step("BEFORE camera switch");
  call<void>(0x1027920,cam,false);
  step("AFTER camera switch");
  if(camera()!=cam||!cameraOK(cam)||mem<P>(cam,0x28)!=freeState)return reject("free state did not become current");
  record("09 current free state id=3 object=%p",(void*)freeState);
  }
  if(inputOn){
  if(!blockLayer())return false;
  }
  if(timeOn&&!atBaseline()){
   timed=timeOn=false;reportTime("changed before first write");
  }
  if(timeOn){
  step("BEFORE slow");
  owned=old*cfg.Slow;slow=true;
  record("08 request baseline=%g factor=%g requested=%g",old,cfg.Slow,owned);
  if(!writeSpeed(owned))return reject("timer verification failed");
  entryGain=gain;
  step("AFTER slow");
  }
  record("08 set=%d current=%g target=%g requested=%g",slow,mem<float>(base+0x2f4ba38),mem<float>(base+0x2f4ba3c),slow?owned:old);
  active=true;return true;
 }
 void pose(){
  if(!finiteVec(obs.eye)||!isfinite(pitch))return;
  mem<V>(freeState,0x28)=obs.eye;
  mem<float>(freeState,0x34)=pitch;
  mem<float>(freeState,0x38)=0;
 }
 void calibrate(){
  // +34 is the game's pitch. Verify its sign against the live perspective camera.
  pitch=cfg.angle*rad;
  pose();
  record("pitch requested down=%.2f radians=%.5f",cfg.angle,pitch);
 }
} own;

