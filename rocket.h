#pragma once
// Papyrus owns creation and deletion. Resolve only our temporary ACTI in the
// attached grid. Retain a form ID and a cell index, never an engine pointer.
struct Rocket {
 float token{};
 U id{},cellIndex{};
 V initial{};
 int frames{};
 bool vm{};
 double retry{};
 P find(){
  Grid grid;
  for(U pass=0;pass<grid.n;pass++){
   U i=(cellIndex+pass)%grid.n;
   P cell=grid.at(i);
   if(!exterior(cell)||mem<P>(cell,0xc8)!=own.world)continue;
   auto refs=mem<Array>(cell,0x70);
   if(!refs.sane()||!refs.size||!grid.regions.has(P(refs.data),refs.size*sizeof(P)))continue;
   for(U j=0;j<refs.size;j++){
    P ref=refs.data[j];
    if(!grid.regions.has(ref,0xf8)||mem<BYTE>(ref,0x1a)!=0x40)continue;
    U candidate=mem<U>(ref,0x14);
    if((id&&candidate!=id)||candidate>>24!=0xff)continue;
    P object=mem<P>(ref,0xe0),loaded=mem<P>(ref,0xf0);
    if(!grid.regions.has(object,0x20)||mem<U>(object,0x14)!=bus::channel.first-10||
       !grid.regions.has(loaded,0x10)||!mem<P>(loaded,8))continue;
    P table=mem<P>(ref);
    if(!grid.regions.has(table,0x288)||mem<P>(table,0x280)!=base+0x4f4640)continue;
    if(!id&&dist(initial,mem<V>(ref,0xd0))>100)continue;
    id=candidate;cellIndex=i;return ref;
   }
  }
  return 0;
 }
 void move(P ref,V pos){
  call<void>(0x513db0,ref,&pos);
  call<void>(0x4f4640,ref,true);
 }
 void begin(V target){
  using namespace bus;
  if(!channel.bindForms())return;
  static U seq=GetTickCount()%3000000;
  token=float(1+(++seq%8000000));
  initial=target+V{0,-.32f,1}*(cfg.UnitsPerMeter*cfg.FallHeight);
  channel.write(RocketCmd,0);channel.write(RocketReady,0);channel.write(RocketVM,0);
  channel.write(RocketX,initial.x);channel.write(RocketY,initial.y);channel.write(RocketZ,initial.z);
  channel.write(RocketSize,cfg.RocketScale);channel.write(RocketBeat,0);
  channel.write(RocketCmd,token);
  record("ROCKET request ACTI 806 Effects/Rocket01Projectile.nif token=%.0f",token);
 }
 void step(double t){
  using namespace bus;
  if(!token||channel.read(RocketCmd)!=token)return;
  channel.write(RocketBeat,float(fmod(t,10000.)));
  if(!director.falling||channel.read(RocketReady)!=token||t<retry)return;
  if(vm){
   channel.write(RocketX,director.shell.x);channel.write(RocketY,director.shell.y);channel.write(RocketZ,director.shell.z);
   return;
  }
  if(P ref=find()){
   move(ref,director.shell);
   retry=0;if(!frames++)record("ROCKET Is3DLoaded and native movement ref=%08X",id);
  }else if(retry>0){
   vm=true;
   channel.write(RocketX,director.shell.x);channel.write(RocketY,director.shell.y);channel.write(RocketZ,director.shell.z);
   channel.write(RocketVM,token);record("ROCKET no verified native reference, using Papyrus SetPosition");
  }else retry=t+.04;
 }
 void stop(bool impact=false){
  using namespace bus;
  if(!token)return;
  float status=channel.read(RocketReady);
  if(channel.read(RocketCmd)==token){
   if(impact&&id&&status==token)if(P ref=find())move(ref,director.shell-V{0,0,10*cfg.UnitsPerMeter});
   channel.write(RocketCmd,0);channel.write(RocketVM,0);
  }
  record("ROCKET release frames=%d status=%.0f (0 no response, -1 failed, -2 awaiting mesh, positive + zero frames: check loaded grid/reference)",frames,status);
  gunSound.clear();*this={};
 }
} rocket;
