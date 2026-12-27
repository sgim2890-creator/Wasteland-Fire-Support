#pragma once
// Bounded producer. No game pointer or CRT file operation on the worker's producer path.
namespace rc {
inline bool enabled{};
struct Batch {char text[131072];size_t used{};};
inline Batch buffers[2]{};
inline SRWLOCK lock=SRWLOCK_INIT;
inline unsigned current{};
inline bool scheduled{};
inline atomic<unsigned> dropped{};
inline void CALLBACK writer(PTP_CALLBACK_INSTANCE,void*){
 for(;;){
  AcquireSRWLockExclusive(&lock);
  auto& data=buffers[current];
  if(!data.used){scheduled=false;ReleaseSRWLockExclusive(&lock);return;}
  current^=1;
  ReleaseSRWLockExclusive(&lock);
  FILE* fp{};
  if(!_wfopen_s(&fp,logPath,L"ab")){
   fwrite(data.text,1,data.used,fp);
   if(auto n=dropped.exchange(0))fprintf(fp,"[RC1] dropped=%u\r\n",n);
   fclose(fp);
  }else ++dropped;
  data.used=0;
 }
}
inline void append(const char* line,size_t n){
 if(!TryAcquireSRWLockExclusive(&lock)){++dropped;return;}
 auto& b=buffers[current];
 if(n<=sizeof b.text-b.used){memcpy(b.text+b.used,line,n);b.used+=n;}else ++dropped;
 bool queue=!scheduled;scheduled=true;
 ReleaseSRWLockExclusive(&lock);
 if(queue&&!TrySubmitThreadpoolCallback(writer,nullptr,nullptr)){
  AcquireSRWLockExclusive(&lock);scheduled=false;ReleaseSRWLockExclusive(&lock);
 }
}
}
void record(const char* fmt,...){
 if(!*logPath)return;
 char line[3072];SYSTEMTIME ts{};GetLocalTime(&ts);
 int pos=sprintf_s(line,"%02u:%02u:%02u.%03u tid=%lu %.3f session=%u ",ts.wHour,ts.wMinute,ts.wSecond,ts.wMilliseconds,GetCurrentThreadId(),now(),sessionId.load());
 va_list a;va_start(a,fmt);_vsnprintf_s(line+pos,sizeof(line)-pos-2,_TRUNCATE,fmt,a);va_end(a);
 auto n=strlen(line);line[n++]='\r';line[n++]='\n';rc::append(line,n);
}
namespace rc {
inline double until{},prior{},frameTime{};
inline U ordinal{};
inline void span(const char* name,double begin,double end){
 if(enabled&&begin>0)record("[RC1] call=%u step=%s start=%.6f end=%.6f ms=%.4f",ordinal,name,begin,end,1000*(end-begin));
}
struct Scope{
 const char* key;double begin;
 explicit Scope(const char* k):key(k),begin(enabled?now():0){}
 ~Scope(){if(begin)span(key,begin,now());}
};
inline void triggerRC(int kind){
 if(!enabled)return;
 ++ordinal;until=now()+6;
 record("[RC1] call=%u kind=%d priorPumpMs=%.4f",ordinal,kind,prior);
}
inline void sample(double t,double last){
 if(!enabled||!last)return;
 prior=(t-last)*1000;
 if(t<=until)span("pump_gap",last,t);
}
inline void gameFrame(){
 if(!enabled)return;
 auto t=now();if(frameTime&&t<=until)span("game_task_gap",frameTime,t);
 frameTime=t;
}
}

namespace rc {
// Populate the Windows cache for the installed loose files, one task at a time.
// No game handles, reference creation, renderer calls or retained file data.
inline atomic<bool> loading{};
inline constexpr const char* assets[]={
 "Meshes/Weapons/WFS/Terminal.nif","Meshes/Animations/WFS/WFS_Terminal_Activate.hkx",
 "Materials/WFS502/case.bgsm","Materials/WFS502/lit.bgsm",
 "Materials/WFS502/panel0.bgsm","Materials/WFS502/panel1.bgsm","Materials/WFS502/panel2.bgsm","Materials/WFS502/panel3.bgsm","Materials/WFS502/panel4.bgsm",
 "Textures/WFS502/field_d.dds","Textures/WFS502/field_n.dds","Textures/WFS502/field_s.dds",
 "Textures/WFS502/panel0_d.dds","Textures/WFS502/panel1_d.dds","Textures/WFS502/panel1_g.dds",
 "Textures/WFS502/panel2_d.dds","Textures/WFS502/panel2_g.dds","Textures/WFS502/panel3_d.dds",
 "Textures/WFS502/panel3_g.dds","Textures/WFS502/panel4_d.dds","Textures/WFS502/panel4_g.dds"};
inline void CALLBACK readAsset(PTP_CALLBACK_INSTANCE,void* arg){
 const auto name=assets[reinterpret_cast<size_t>(arg)];
 double t=now();char path[160];sprintf_s(path,"Data/%s",name);
 FILE* fp{};size_t bytes=0;bool done=false;
 if(!fopen_s(&fp,path,"rb")){
  char buf[32768];
  while(bytes<16*1024*1024){
   size_t got=fread(buf,1,sizeof buf,fp);bytes+=got;if(!got)break;
  }
  done=bytes&&feof(fp);fclose(fp);
 }
 if(enabled){
  span(name[0]=='T'?"dds_read":name[1]=='a'?"bgsm_read":strstr(name,".hkx")?"hkx_read":"nif_read",t,now());
  record("[RC1] cache file=%s bytes=%zu read=%d GPU=UNKNOWN",name,bytes,done);
 }
 loading=false;
}
inline void preload(size_t i){
 if(i>=size(assets)||loading.exchange(true))return;
 if(!TrySubmitThreadpoolCallback(readAsset,reinterpret_cast<void*>(i),nullptr))loading=false;
}
}
