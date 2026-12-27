#pragma once
// UI messages are numbers only. The game thread owns all transforms and files.
struct Tune {
 enum {X,Z,Depth,Pitch,Yaw,Roll,Scale,MoveStep,TurnStep,Guides,RawLens,N};
 inline static constexpr const char* key[N]={"Right","Up","Distance","Pitch","Yaw","Roll","Scale","MoveStep","TurnStep","Guides","CameraMatrix"};
 inline static constexpr float low[N]={-50,-50,-60,-180,-180,-180,.1f,.01f,.1f,0,0};
 inline static constexpr float high[N]={50,50,100,180,180,180,4,3,15,1,1};
 float v[N]={0,0,0,0,0,0,1,.25f,1,1,0};
 void set(int i,float x){
  if(i>=0&&i<N&&isfinite(x))v[i]=i>=Guides?float(x>=.5f):clamp(x,low[i],high[i]);
 }
 bool io(bool save,const wchar_t* file){
  if(!file||!*file)return false;
  if(!save){
   if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES)return false;
   wchar_t section[128]{};
   if(!GetPrivateProfileStringW(L"Field05",nullptr,L"",section,128,file))return false;
   Tune next;
   for(int i=0;i<N;i++){
    wchar_t value[64]{},k[48]{};
    swprintf_s(k,L"%hs",key[i]);
    if(!GetPrivateProfileStringW(L"Field05",k,L"",value,64,file))continue;
    wchar_t* endPtr{};double x=wcstod(value,&endPtr);
    if(endPtr==value||*endPtr||!isfinite(x))return false;
    next.set(i,float(clamp(x,-1000.,1000.)));
   }
   *this=next;return true;
  }
  wchar_t tmp[MAX_PATH+32]{};
  swprintf_s(tmp,L"%ls.tmp",file);
  FILE* fp{};if(_wfopen_s(&fp,tmp,L"wb"))return false;
  fprintf(fp,"[Field05]\r\n");
  for(int i=0;i<N;i++)fprintf(fp,"%s=%.6f\r\n",key[i],v[i]);
  bool ok=!ferror(fp);
  return fclose(fp)==0&&ok&&MoveFileExW(tmp,file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
 }
};
struct Adjustment {
 Tune saved{},live{};
 bool initialized{},visible=true,wasPanel{};
 wchar_t filename[MAX_PATH+16]{};
 const char* status="READY";
 struct Command{U id;int op;float value;};
 inline static mutex guard;
 inline static deque<Command> queue;
 inline static atomic<U> active{};
 static void receive(const char* text){
  Command c{};char extra{};
  if(!text||!active||sscanf_s(text,"%u %d %f %c",&c.id,&c.op,&c.value,&extra,1u)!=3||
     !isfinite(c.value)||c.op<0||c.op>17)return;
  lock_guard lk(guard);
  if(!c.id||active!=c.id)return;
  if(!queue.empty()&&c.op<Tune::N&&queue.back().op==c.op)queue.back()=c;
  else if(queue.size()<128)queue.push_back(c);
 }
 void end(){
  lock_guard lk(guard);active=0;queue.clear();
 }
 void begin(U id,bool tuneActive){
  end();
  if(!initialized&&*logPath){
   wcscpy_s(filename,logPath);
   auto slash=wcsrchr(filename,L'\\');
   if(slash){
    wcscpy_s(slash+1,std::size(filename)-size_t(slash+1-filename),L"WFS-Field05.ini");
    initialized=true;
    record("[ALIGN] settings read=%d",saved.io(false,filename));
   }
  }
  live=saved;visible=true;wasPanel=held(VK_F1);status="READY";
  if(tuneActive)active=id;
 }
 bool pump(U id){
  bool dirty=false;
  bool down=held(VK_F1);
  if(down&&!wasPanel){visible=!visible;dirty=true;}
  wasPanel=down;
  for(int count=0;count<128;++count){
   Command c{};
   {lock_guard lk(guard);if(queue.empty())break;c=queue.front();queue.pop_front();}
   if(c.id!=id||active!=id)continue;
   dirty=true;status="EDIT";
   if(c.op<Tune::N)live.set(c.op,c.value);
   else switch(c.op){
    case 11:live=Tune{};status="RESET";break;
    case 12:live.v[0]=live.v[1]=live.v[2]=0;live.v[6]=1;status="FIT";break;
    case 13:live.v[3]=live.v[4]=live.v[5]=0;status="FACE";break;
    case 14:if(live.io(true,filename)){saved=live;status="SAVED";}else status="SAVE_ERROR";break;
    case 15:if(saved.io(false,filename)){live=saved;status="LOADED";}else status="READ_ERROR";break;
    case 16:visible=false;break;
    case 17:status="PANEL";break;
   }
   if(c.op>=11)record("[ALIGN] action=%d status=%s offset=%.2f/%.2f/%.2f rotation=%.2f/%.2f/%.2f scale=%.3f",c.op,status,live.v[0],live.v[1],live.v[2],live.v[3],live.v[4],live.v[5],live.v[6]);
  }
  return dirty;
 }
} adjust;
struct FitCamera {
 using Vec=pd04::Vec;using T=pd04::Transform;using XY=ScreenTracker::XY;
#include "fieldBounds.inc"
 float tx=1,ty=1,nearPlane=1,cx=.5f,cy=.5f;
 bool matrix{},relative{};
 static Vec corner(int i){return {i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z};}
 static Vec lcdPoint(int i){return {i==0||i==3?lcdMin.x:lcdMax.x,lcdMin.y,i<2?lcdMax.z:lcdMin.z};}
 static Vec center(){return (hi+lo)*.5f;}
 XY project(Vec v)const{
  float z=max(.01f,v.y);
  return {clamp(cx+.5f*v.x/(tx*z),-50.f,51.f),clamp(cy-.5f*v.z/(ty*z),-50.f,51.f)};
 }
 T fit(const Tune& tune)const{
  const float* v=tune.v;
  Vec half=(hi-lo)*.5f;
  // Nearest face fills half the viewport. Reserve vertical room for the antenna.
  float d=max(half.x/(.50f*tx),half.z/(.84f*ty));
  float scale=max(1.f,(nearPlane+1.f)/d)*v[Tune::Scale];
  float depth=(d+half.y)*max(1.f,(nearPlane+1.f)/d)+v[Tune::Depth];
  auto axes=pd04::rotate(v[Tune::Pitch],v[Tune::Roll],v[Tune::Yaw]);
  float extent=scale*(fabsf(axes.x.y)*half.x+fabsf(axes.y.y)*half.y+fabsf(axes.z.y)*half.z);
  depth=max(depth,nearPlane+.5f+extent);
  Vec c{2*(.5f-cx)*depth*tx+v[Tune::X],depth,2*(cy-.55f)*(depth-extent)*ty+v[Tune::Z]};
  return {axes,c-axes.apply(center())*scale,scale};
 }
};
