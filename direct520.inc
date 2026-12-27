// Reuse the exact first-person Activate clip in hand-local space.
// Only the arms, their parents and fingers are owned; no Weapon or camera tracks.
#include "clip520.inc"
bool collars520{};
double log520{};
static N key520(int i,double seconds){
 const double x=clamp(seconds*30.,0.,72.);
 const int a=int(x);
 return a==72?clip520[72][i]:mix(clip520[a][i],clip520[a+1][i],float(x-a));
}
bool preparedRC2(P fp){
 if(!fp||!captured||applied)return false;
 Arm::readable={};
 for(int i=0;i<(collars520?42:40);++i){
  auto& j=joints[i];
  if(j.path.resolve(fp)!=j.ptr||!accessible(j.ptr,0xb0,true)||!Arm::read(j.ptr,0x30).ok())return false;
 }
 return true;
}
bool bind520(P fp){
 Arm::readable={};
 if(!capture(fp))return false;
 static P key[2]{};
 collars520=true;
 for(int i=0;i<2;i++){
  auto &j=joints[40+i];
  j.ptr=Arm::lookup(fp,i?"RArm_Collarbone":"LArm_Collarbone",key[i]);
  if(!j.ptr||!j.path.capture(fp,j.ptr)||!accessible(j.ptr,0xb0,true)||
     !Arm::under(joints[i*5].ptr,j.ptr)||!Arm::read(j.ptr,0x30).ok()){collars520=false;break;}
  j.entry=mem<N>(j.ptr,0x30);
 }
 record("[WFS][DIRECT] bound=%d clip=Activate keys=73 duration=2.400",collars520?42:40);
 return true;
}
// Handoff reverses the blend against the actual graph, never the prior correction.
N exit522[42]{};
static bool nearLow522(const N& upper,const N& fore,const N& hand){
 return diff(upper,clip520[72][0])<.19f&&diff(fore,clip520[72][1])<.19f&&diff(hand,clip520[72][4])<.22f;
}
bool lowReached522(P fp){
 if(!fp||!captured||applied)return false;
 Arm::readable={};
 for(int i:{0,1,4}){
  auto &j=joints[i];
  if(j.path.resolve(fp)!=j.ptr||!Arm::read(j.ptr,0x30).ok())return false;
 }
 return nearLow522(mem<N>(joints[0].ptr,0x30),mem<N>(joints[1].ptr,0x30),mem<N>(joints[4].ptr,0x30));
}
bool saveExit522(P fp){
 if(!fp||!captured||applied)return false;
 Arm::readable={};
 for(int i=0;i<(collars520?42:40);i++){
  auto &j=joints[i];
  if(j.path.resolve(fp)!=j.ptr||!Arm::read(j.ptr,0x30).ok())return false;
  exit522[i]=mem<N>(j.ptr,0x30);
 }
 return true;
}
// A sample identical to our own write never advances the graph target.
bool graphReturned523()const{
 for(int i:{5,6,9}){
  const auto &j=joints[i];
  if(j.touched&&(diff(j.basePose,exit522[i])>.04f||
     (j.basePose.p-exit522[i].p).length()>.2f))return true;
 }
 return false;
}
enum class Blend522 {Lower,Graph,Raise,LiveLower};
bool direct520(P fp,double u,float weight,const char* origin,Blend522 direction522=Blend522::Lower){
 if(!captured||!fp||!isfinite(u))return false;
 Arm::readable={};
 int total=collars520?42:40;
 for(int i=0;i<total;i++){
  auto &j=joints[i];
  if(j.path.resolve(fp)!=j.ptr||!accessible(j.ptr,0xb0,true)||!Arm::read(j.ptr,0x30).ok())return false;
 }
 int rewritten=0;
 for(int i=0;i<total;i++){
  auto &j=joints[i];auto &ref=mem<N>(j.ptr,0x30);
  if(!j.touched||memcmp(&ref,&j.last,sizeof(N))){
   if(j.touched)++rewritten;
   j.basePose=ref;
  }
  auto target=key520(i,u);
  target.scale=j.basePose.scale;
  if(direction522==Blend522::Raise){
   j.last=weight>=1?j.basePose:mix(exit522[i],j.basePose,weight);
   j.last.scale=j.basePose.scale;
  }else if(direction522==Blend522::Graph){
   j.last=mix(target,j.basePose,weight);
  }else if(direction522==Blend522::LiveLower){
   j.last=weight>=1?target:mix(j.basePose,target,weight);
  }else j.last=weight>=1?target:mix(j.entry,target,weight);
  ref=j.last;j.touched=true;
 }
 applied=true;
 for(int i:{0,1})Gesture::Part::refresh(joints[collars520?40+i:i*5].ptr);
 if(u>=log520){
  float residual520=0;
  for(int i=0;i<total;i++){
   auto &j=joints[i];auto &actual520=mem<N>(j.ptr,0x30);
   residual520=max(residual520,max(diff(j.last,actual520),(j.last.p-actual520.p).length()));
  }
  record("[WFS][DIRECT] src=%s phase=%.4f key=%.2f changedSincePrior=%d afterRefreshError=%.5f pixels=UNKNOWN",origin,u,30.*u,rewritten,residual520);
  log520=u+.15;
 }
 return true;
}
