#pragma once
#include <psapi.h>
#pragma comment(lib,"psapi.lib")
namespace stats41 {
enum Slot {Tick,Gap,Camera,Discovery,Hud,Ray,Shot,Impact,Audio,Spawn,Protection,RoundTrip,Retest,Kills,Screen,FrameGap,Count};
constexpr const char* labels[]={"tick","cameraGap","pose","scan","hud","ray","trigger","explosion","sound","rein","safe","vmLatency","impactCheck","kills","lcd","pumpGap"};
struct Samples {
 array<float,2048> buf{};
 unsigned n{};double sum{},peak{};
 void push(double ms){if(!isfinite(ms)||ms<0)return;buf[n++%buf.size()]=float(ms);sum+=ms;peak=max(peak,ms);}
 void report(int index){
  if(!n)return;
  unsigned m=min(n,unsigned(buf.size()));
  sort(buf.begin(),buf.begin()+m);
  record("W41 metric=%s n=%u avg=%.5f p95=%.5f p99=%.5f max=%.5f",labels[index],n,sum/n,buf[(95*m-1)/100],buf[(99*m-1)/100],peak);
  sum=peak=0;n=0;
 }
};
inline Samples series[Count];
inline bool enabled{};inline int active{};
inline double started{};
inline U sequence{};
inline int scenario{},rays{},picks{},shots{},landed{},cancelled{},cells{},actors{},pending{},enemies{};
inline double obsMax{},fixMax{},shotMax{},impactMax{},edgeMax{};
inline size_t bytes(){
 PROCESS_MEMORY_COUNTERS_EX x{};x.cb=sizeof x;
 return GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&x),sizeof x)?x.PrivateUsage:0;
}
inline size_t initial{};
inline void flush(){
 if(!started)return;
 auto memNow=bytes();
 record("W41 window=%u case=%d active=%d seconds=%.3f private=%zu delta=%lld cells=%d npc=%d enemy=%d queued=%d rays=%d picks=%d shots=%d landed=%d rejected=%d obsM=%.1f fixM=%.1f shotM=%.1f impactM=%.1f gridM=%.1f",
  ++sequence,scenario,active,now()-started,memNow,(long long)memNow-(long long)initial,cells,actors,enemies,pending,rays,picks,shots,landed,cancelled,obsMax,fixMax,shotMax,impactMax,edgeMax);
 for(int i=0;i<Count;i++)series[i].report(i);
 initial=memNow;started=0;rays=picks=shots=landed=cancelled=cells=actors=enemies=pending=0;obsMax=fixMax=shotMax=impactMax=edgeMax=0;
}
inline void window(double t,int on){
 if(!gs.Profile&&!enabled)return;
 bool changed=active!=on||scenario!=gs.Scenario;
 if(started&&(changed||!gs.Profile||t-started>=10))flush();
 enabled=gs.Profile!=0;
 if(enabled&&!started){
  if(changed||!initial)initial=bytes();
  active=on;scenario=gs.Scenario;started=t;
 }
}
struct Timed {
 Slot slot;double since;
 explicit Timed(Slot s):slot(s),since(enabled?now():0){}
 ~Timed(){if(since)series[slot].push((now()-since)*1000);}
};
}
