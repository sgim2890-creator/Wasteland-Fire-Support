// Executed on the game task. Use the same WFS-only IDLE for all normal calls.
// Inspection uses local transforms from the baked skeleton instead of pausing the game.
struct Pose514 {
 using N=Arm::Native;
 #include "poses514.inc"
 struct Sample {Arm::Path path{};P ptr{};N entry{},basePose{},last{};bool touched{};};
 Sample joints[42]{};
 #include "right517.inc"
 inline static P ids[40]{};
 Sample digits[15]{};
 double reportAt{},retryBind{};
 bool bound{},warned{};
 static float diff(const N& a,const N& b){
  return max((a.x-b.x).length(),max((a.y-b.y).length(),(a.z-b.z).length()));
 }
 static P resolveBone(P fp,int i){
  P scope=i>=10?Arm::locate(fp,i>=25?6:5):fp;
  P found=scope?Arm::lookup(scope,labels[i],ids[i]):0;
  return found?found:Arm::lookup(fp,labels[i],ids[i]);
 }
 void warm(P fp){
  Arm::readable={};
  int found=0;
  for(int i=0;i<40;i++)if(resolveBone(fp,i))found++;
  record("[WFS][RIGHT] pre-equip lookup=%d/40 (binding pending)",found);
 }
 static float phaseFit(const Sample *j,float frame){
  // If native HKX already supplies a coherent nearby pose, keep its timing.
  float best=.12f,chosen=frame;
  for(int k=max(0,int(frame)-5);k<=min(72,int(frame)+2);k++){
   float sum=0;
   for(int i:{0,1,3,4,6,7,10,13}){
    sum+=diff(mem<N>(j[i].ptr,0x30),fingers[k][i]);
    if(sum>=best*8)break;
   }
   float score=sum/8+.004f*fabsf(frame-k);
   if(score<best){best=score;chosen=float(k);}
  }
  return chosen;
 }
 void clearRight(P fp){
  P wrist=fp?Arm::locate(fp,6):0;
  bool changed=false;
  for(auto &j:digits)if(j.touched){
   if(wrist&&j.path.resolve(wrist)==j.ptr&&accessible(j.ptr,0xb0,true)){
    auto &ref=mem<N>(j.ptr,0x30);
    if(!memcmp(&ref,&j.last,sizeof(N))){ref=j.basePose;changed=true;}
   }
   j.touched=false;
  }
  if(changed)Gesture::Part::refresh(wrist);
  bound=false;
 }
 void right(P fp,double t,double u){
  // Let the baked index follow the real wrist instead of forcing a timer-based
  // finger pose onto an HKX which may be a few tenths behind wall time.
  if(debug||!fp||t<retryBind||(u>1.13&&u<2.08))return;
  P wrist=Arm::locate(fp,6);
  bool ok=wrist!=0;
  for(int i=0;i<15;i++){
   auto &j=digits[i];
   if(!bound){
    j.ptr=resolveBone(fp,i+25);
    if(!j.ptr||!j.path.capture(wrist,j.ptr))ok=false;
   }
   if(!j.ptr||j.path.resolve(wrist)!=j.ptr||!accessible(j.ptr,0xb0,true)||!Arm::read(j.ptr,0x30).ok())ok=false;
  }
  if(!ok){
   clearRight(fp);retryBind=t+.004;
   if(!warned){record("[WFS][RIGHT] live path unavailable; native HKX only; retry");warned=true;}
   return;
  }
  if(!bound)record("[WFS][RIGHT] hand and 15 finger joints bound");
  bound=true;
  float f=float(std::clamp(u*30.,0.,72.));if(u>.48&&u<2.15){
   int fresh=0;
   for(auto &j:digits)if(j.touched&&diff(mem<N>(j.ptr,0x30),j.last)>.003f)fresh++;
   if(fresh>=3)f=phaseFit(digits,f);
  }
  int a=int(f),b=min(72,a+1);
  float drift=0,error=0,shift=0,after=0;int prior=0,writes=0;
  for(int i=0;i<15;i++){
   auto &j=digits[i];auto &ref=mem<N>(j.ptr,0x30);
   N target=mix(fingers[a][i],fingers[b][i],f-a);
   if(j.touched){
    prior++;drift=max(drift,diff(ref,j.last));shift=max(shift,(ref.p-j.last.p).length());
   }
   if(!j.touched||memcmp(&ref,&j.last,sizeof(N)))j.basePose=ref;
   float e=diff(ref,target);error=max(error,e);
   // Leave matching native channels alone. Preserve live length and scale.
   if(e>.035f){
    target.p=ref.p;target.scale=ref.scale;ref=target;writes++;
   }
   j.last=ref;j.touched=true;
  }
  if(writes)Gesture::Part::refresh(wrist);
  if(t>=reportAt){
   for(auto &j:digits)after=max(after,diff(mem<N>(j.ptr,0x30),j.last));
   record("[WFS][RIGHT] phase=%.3f poseFrame=%.2f prior=%d nextAxisDelta=%.4f nextLocalShift=%.4f targetError=%.4f corrected=%d afterRefresh=%.4f pixels=UNKNOWN",u,f,prior,drift,shift,error,writes,after);
   reportAt=t+.14;
  }
 }

 bool debug{},captured{},played{},prevDown{},nextDown{},applied{},stable{},seen{},ended{};
 int pose=2,reported=-1,prevKey=219,nextKey=221;
 double since{},lastAt{},lastLog{},issued{},endAt{};
 pd04::Vec lp{},rp{},lx{},rx{};
 void configure(bool realSupport){
  debug=!realSupport&&Config::debugFlag("PoseInspector","RenderProbe","false");
  if(!debug)return;
  prevKey=int(Config::read("PreviousPoseKey",219,1,254,"RenderProbe"));
  nextKey=int(Config::read("NextPoseKey",221,1,254,"RenderProbe"));
  prevDown=held(prevKey);nextDown=held(nextKey);
 }
 bool settled(bool ok,double t){
  if(!ok){stable=false;return false;}
  if(!stable){since=t;stable=true;}
  return t-since>=.10;
 }
 bool drawReady(P fp,P n,U state,double t){
  auto l=Arm::locate(fp,5),r=Arm::locate(fp,6);
  auto a=Arm::read(l),b=Arm::read(r);
  unsigned draw=(state>>1)&7,gun=(state>>14)&15;
  bool readyNow=l&&r&&n&&Arm::under(n,l)&&draw==3&&gun==0&&a.ok()&&b.ok();
  float dt=float(t-lastAt);
  bool quiet=readyNow&&seen&&dt>0&&dt<.2f&&
   max((a.p-lp).length(),(b.p-rp).length())<.11f+12.f*dt&&
   max((a.axes.x-lx).length(),(b.axes.x-rx).length())<.012f+1.8f*dt;
  if(!seen||t>=lastLog){
   record("[WFS][DRAW] state=%u gun=%u mounted=%d stableSample=%d L=%.2f,%.2f,%.2f R=%.2f,%.2f,%.2f",draw,gun,int(n!=0),quiet,a.p.x,a.p.y,a.p.z,b.p.x,b.p.y,b.p.z);
   lastLog=t+.25;
  }
  lp=a.p;rp=b.p;lx=a.axes.x;rx=b.axes.x;lastAt=t;seen=true;
  return settled(quiet,t);
 }
 bool capture(P fp){
  bool complete=true;
  for(int i=0;i<40;i++){
   auto &j=joints[i];
   j.ptr=resolveBone(fp,i);
   if(!j.ptr||!j.path.capture(fp,j.ptr)||!accessible(j.ptr,0xb0,true)||!Arm::read(j.ptr,0x30).ok()){
    if(complete)record("[WFS][POSE] capture unavailable bone=%s",labels[i]);complete=false;continue;
   }
   j.entry=mem<N>(j.ptr,0x30);
  }
  if(!complete)return false;
  captured=true;record("[WFS][POSE] captured 40 local transforms");return true;
 }
 static N mix(const N& a,const N& b,float w){
  using namespace DirectX;
  auto q=[](const N& v){
   XMMATRIX m(v.x.x,v.x.y,v.x.z,0,v.y.x,v.y.y,v.y.z,0,v.z.x,v.z.y,v.z.z,0,0,0,0,1);
   return XMQuaternionNormalize(XMQuaternionRotationMatrix(m));
  };
  XMFLOAT4X4 m{};
  XMStoreFloat4x4(&m,XMMatrixRotationQuaternion(XMQuaternionSlerp(q(a),q(b),w)));
  return {{m._11,m._12,m._13},0,{m._21,m._22,m._23},0,{m._31,m._32,m._33},0,a.p+(b.p-a.p)*w,b.scale};
 }
 #include "direct520.inc"
 void release(P fp){
  if(!applied)return;
  for(auto &j:joints)if(j.touched){
   if(fp&&j.path.resolve(fp)==j.ptr&&accessible(j.ptr,0xb0,true)){
    auto &ref=mem<N>(j.ptr,0x30);
    if(!memcmp(&ref,&j.last,sizeof(N)))ref=j.basePose;
   }
   j.touched=false;
  }
  for(int i:{collars520?40:0,collars520?41:5})if(fp&&joints[i].ptr&&joints[i].path.resolve(fp)==joints[i].ptr)Gesture::Part::refresh(joints[i].ptr);
  applied=false;
 }
 bool apply(P fp,float w,int visualKey=-1){
  if(!captured)return false;
  for(auto &j:joints)if((&j-joints<25||debug)&& (j.path.resolve(fp)!=j.ptr||!accessible(j.ptr,0xb0,true)||!Arm::read(j.ptr,0x30).ok()))return false;
  for(int i=0;i<(debug?40:25);i++){
   auto &j=joints[i];auto &ref=mem<N>(j.ptr,0x30);
   if(!j.touched||memcmp(&ref,&j.last,sizeof(N)))j.basePose=ref;
   N target=visualKey>=0?poses[visualKey][i]:(debug?poses[pose][i]:j.basePose);
   target.scale=j.basePose.scale;
   j.last=w>=1?target:mix(j.entry,target,w);
   ref=j.last;j.touched=true;
  }
  applied=true;
  for(int i:{0,5})Gesture::Part::refresh(joints[i].ptr);
  return true;
 }
 void step(bool previous,bool forward){
  if(previous&&!prevDown)pose=max(0,pose-1);
  if(forward&&!nextDown)pose=min(6,pose+1);
  prevDown=previous;nextDown=forward;
 }
 bool inspect(P fp,P n,double t){
  if(!n||Render511::find(fp,0)!=n||mem<P>(n,0x28)!=Arm::locate(fp,5))return false;
  step(held(prevKey),held(nextKey));
  if(!apply(fp,Motion512::ease(t-issued,0,.15)))return false;
  if(reported!=pose){
   static constexpr int pct[]={0,20,40,55,70,85,100},panel514[]={0,0,0,1,2,3,4};
   reported=pose;Render511::visible(n,true);
   Motion512::screen(n,panel514[pose]);Motion512::dial(n,pose<3?0.f:pose==3?.36f:.74f);
   char msg[48];sprintf_s(msg,"PDA pose %d%%",pct[pose]);notify(msg);
   record("[WFS][POSE] %s previous=%d next=%d",msg,prevKey,nextKey);
  }
  return true;
 }
};

