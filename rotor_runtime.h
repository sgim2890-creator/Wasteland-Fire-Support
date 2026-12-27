#pragma once
#include "mesh_builder.h"
namespace rotors {
bool available{};
void prepare(const std::filesystem::path& data=L"Data",const std::filesystem::path& archive=L"Data/Fallout4 - Meshes.ba2"){
 available=false;
 using namespace wfsmesh;
 try{
  filesystem::path dest=data/L"Meshes/WastelandFireSupport/Flight304.nif";
  auto expected=build(source(archive));
  if(!filesystem::exists(dest)){
   filesystem::create_directories(dest.parent_path());
   HANDLE f=CreateFileW(dest.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
   if(f==INVALID_HANDLE_VALUE){record("ROTOR cannot create own loose NIF error=%lu",GetLastError());return;}
   DWORD n=0;BOOL ok=WriteFile(f,expected.data(),DWORD(expected.size()),&n,nullptr);
   CloseHandle(f);require(ok&&n==expected.size());
  }
  require(filesystem::file_size(dest)==expected.size());
  ifstream f(dest,ios::binary);
  Bytes readback(expected.size());
  require(bool(f.read(reinterpret_cast<char*>(readback.data()),readback.size()))&&readback==expected);
  available=true;record("ROTOR Flight304.nif verified size=%zu controller pair WFSRotor1 WFSRotor-1",expected.size());
 }catch(const exception& e){record("ROTOR static fallback: %s",e.what());}
}
struct Track{
 U ref{},cellIndex{},slot{};
 bool found[2]{},direct[2]{},moving[2]{};
 V sample[2]{};
 double first[2]{};
};
struct Monitor{
 Track tracks[3]{};
 double next{},start{};
 int expected{};
 bool warned{};
 bool enabled{};
 void begin(int count,double t){
  *this={};start=t;expected=count;enabled=available&&cfg.Rotor;
  record("ROTOR count=%d selection=%s rpm=%d",count,enabled?"ACTI 809 split":"ACTI 804 static",cfg.Rpm);
 }
 void drive(Track& track,int index,int side,P node,double t){
  if(!accessible(node,0x70,true))return;
  P ctrl=mem<P>(node,0x18);
  bool controller=accessible(ctrl,0x48,true)&&mem<P>(ctrl,0x38)==node&&
      mem<float>(ctrl,0x1c)==0&&mem<float>(ctrl,0x20)==1;
  float phase=.047f*index+.079f*side;
  auto& row=mem<V>(node,0x40);
  if(!track.found[side]){
   track.found[side]=true;track.sample[side]=row;track.first[side]=t;
   if(controller){
    mem<float>(ctrl,0x14)=cfg.Rpm/60.f;mem<float>(ctrl,0x18)=phase;
    mem<uint16_t>(ctrl,0x10)|=8;
   }
   record("ROTOR ref=%08X node=WFSRotor%s1 bound=1 controller=%d phase=%.3f",track.ref,side?"-":"",controller,phase);
  }
  if(!track.moving[side]&&dist(row,track.sample[side])>.04f){
   track.moving[side]=true;record("ROTOR ref=%08X side=%d local rotation change detected method=%s",track.ref,side,track.direct[side]?"transform":"controller");
  }
  if(!track.direct[side]&&(!controller||(!track.moving[side]&&t-track.first[side]>.48))){
   track.direct[side]=true;
   if(controller)mem<uint16_t>(ctrl,0x10)&=uint16_t(0xfff7);
   record("ROTOR ref=%08X side=%d local X transform fallback: controller missing or stationary",track.ref,side);
  }
  if(track.direct[side]){
   float angle=(side?-1.f:1.f)*360*rad*(float(t-start)*cfg.Rpm/60.f+phase);
   float c=cosf(angle),s=sinf(angle);
   row={0,c,-s};mem<V>(node,0x50)={0,s,c};
  }
 }
 void inspect(P root,U id,double t){
  if(!accessible(root,0x138))return;
  P children=mem<P>(root,0x128);unsigned n=mem<uint16_t>(root,0x132);
  if(!n||n>32||n>mem<uint16_t>(root,0x130)||!accessible(children,n*8))return;
  for(int i=0;i<expected;++i){
   auto& track=tracks[i];if(track.ref&&track.ref!=id)continue;
   track.ref=id;
   for(unsigned j=0;j<n;j++){
    P node=mem<P>(children,8*j);if(!accessible(node,0x70)||mem<P>(node,0x28)!=root)continue;
    P name=mem<P>(node,0x10);if(!accessible(name,12))continue;
    for(int side:{0,1}){
     if(strcmpBounded(name,side))continue;
     V pivot=mem<V>(node,0x60);
     if(dist(pivot,{-271,side?-490.f:490.f,450})<.2f)drive(track,i,side,node,t);
    }
   }
   break;
  }
 }
 static bool strcmpBounded(P name,int side){
  return memcmp(reinterpret_cast<const void*>(name),side?"WFSRotor-1":"WFSRotor1",side?11:10)!=0;
 }
 void update(double t){
  if(!enabled||t<next)return;
  bool direct=false,complete=true;
  for(int i=0;i<expected;i++)for(int s:{0,1}){
   direct|=tracks[i].direct[s];complete&=tracks[i].moving[s];
  }
  if(complete&&!direct)return;
  next=t+(direct?0:.057);
  Grid grid;
  bool located[3]{};
  auto visit=[&](U ci,U slot,U required){
   P cell=grid.at(ci);if(!exterior(cell))return;
   auto refs=mem<Array>(cell,0x70);
   if(!refs.sane()||slot>=refs.size||!grid.regions.has(P(refs.data),refs.size*sizeof(P)))return;
   P ref=refs.data[slot];if(!grid.regions.has(ref,0xf8)||mem<BYTE>(ref,0x1a)!=0x40)return;
   U id=mem<U>(ref,0x14);if(id>>24!=0xff||(required&&required!=id))return;
   P object=mem<P>(ref,0xe0),loaded=mem<P>(ref,0xf0);
   if(!grid.regions.has(object,0x20)||mem<U>(object,0x14)!=bus::channel.first-7||!grid.regions.has(loaded,16))return;
   inspect(mem<P>(loaded,8),id,t);
   for(int k=0;k<expected;++k)if(tracks[k].ref==id){
    tracks[k].cellIndex=ci;tracks[k].slot=slot;located[k]=true;return;
   }
  };
  for(int k=0;k<expected;++k)if(tracks[k].ref)visit(tracks[k].cellIndex,tracks[k].slot,tracks[k].ref);
  for(U i=0;i<grid.n&&find(located,located+expected,false)!=located+expected;i++){
   P cell=grid.at(i);if(!exterior(cell))continue;
   auto refs=mem<Array>(cell,0x70);
   if(!refs.sane()||!refs.size||!grid.regions.has(P(refs.data),refs.size*sizeof(P)))continue;
   for(U j=0;j<refs.size;++j){
    P ref=refs.data[j];if(!grid.regions.has(ref,0xf8)||mem<BYTE>(ref,0x1a)!=0x40)continue;
    U id=mem<U>(ref,0x14);if(id>>24!=0xff)continue;
    bool known=false;
    for(int k=0;k<expected;k++)if(located[k]&&tracks[k].ref==id)known=true;
    if(!known)visit(i,j,0);
   }
  }
  if(!warned&&t-start>2){
   warned=true;
   for(int i=0;i<expected;i++)if(!tracks[i].found[0]||!tracks[i].found[1])
    record("ROTOR craft=%d left=%d right=%d missing loaded ref, direct child or pivot mismatch",i,tracks[i].found[0],tracks[i].found[1]);
  }
 }
} monitor;
}
