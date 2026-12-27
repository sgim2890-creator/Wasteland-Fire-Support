#pragma once
// Camera-relative carrier, constrained by the left hand. The skeleton owns all
// nodes. Writes are leased for one update and restored only on an exact match.
struct FieldRig {
 using Vec=pd04::Vec;using B=pd04::Basis;using T=pd04::Transform;
 using Native=Arm::Native;
 struct Joint {
  P node{};Arm::Path path;Native old{},last{};bool changed{},hidden{};
  bool bind(P fp,const char* name,P& key){
   if(node)return valid(fp);
   node=Arm::lookup(fp,name,key);
   return node&&path.capture(fp,node)&&accessible(node,0x110,true);
  }
  bool valid(P fp)const{return fp&&node&&path.resolve(fp)==node&&accessible(node,0x110,true);}
  void hide(){
   auto& flags=mem<U>(node,0x108);
   if(!(flags&1)){flags|=1;hidden=true;}
  }
  void undo(P fp,bool end){
   if(!(changed||(end&&hidden)))return;
   if(valid(fp)){
    auto& local=mem<Native>(node,0x30);
    if(changed&&!memcmp(&local,&last,sizeof last)){local=old;Gesture::Part::refresh(node);}
    if(end&&hidden)mem<U>(node,0x108)&=~1u;
   }
   changed=false;if(end)hidden=false;
  }
 };
 enum Index {Device,Panel,Knob,Weapon,Pip,LUpper,LElbow,LHand,LThumb,LIndex,LMiddle,LRing,LPinky,RUpper,RElbow,RHand,RThumb,RIndex,RTip,RThumbTip,Count};
 // Rigid markers exported by device/model.py, in the device's local space.
 // No runtime NiNode references are needed for these four points.
 struct Anchors { Vec grip,pin,start,end; };
 static constexpr Anchors localMarkers{
#include "fieldMarkers.inc"
 };
 static Anchors markers(const T& device){
  auto m=localMarkers;
  return {device.point(m.grip),device.point(m.pin),device.point(m.start),device.point(m.end)};
 }
 Joint j[Count]{};
 bool loggedPose{},bound{},columns{},shown{},gripOK{},dialOK{},wipeOK{},confirmed{},keyWas{},seenGrip{},seenProject{},rightOK{};
 float span=-1,gripError=-1,tipError=-1;
 const char* fault{};
 T eye{},frame{},cameraPose{};
 FitCamera lensFit;
 U rewrites{},samples{},reculls{};
 float worldFov{};
 double nextTrace{};
 bool within{},clipSafe{};

 static T flip(T a){a.axes=a.axes.inverse(B{});return a;}
 T read(P n,int offset=0x70)const{auto a=Arm::read(n,offset);return columns?flip(a):a;}
 T world(int i)const{return read(j[i].node);}
 bool write(int i,T a){
  auto& q=j[i];
  if((q.changed&&i!=Device)||!a.ok()||a.p.length()>600||!accessible(q.node,0xb0,true))return false;
  if(columns)a=flip(a);
  auto& ref=mem<Native>(q.node,0x30);
  if(!q.changed)q.old=ref;
  else if(memcmp(&q.last,&ref,sizeof ref)!=0)++rewrites;
  q.last=ref;
  q.last.x=a.axes.x;q.last.y=a.axes.y;q.last.z=a.axes.z;q.last.p=a.p;q.last.scale=a.scale;
  q.changed=true;ref=q.last;Gesture::Part::refresh(q.node);return true;
 }
 void reset(P fp,bool end){
  if(end&&shown&&j[Device].valid(fp)){mem<U>(j[Device].node,0x108)|=1;shown=false;}
  for(int i=Count-1;i>=(end?0:1);--i)j[i].undo(fp,end);
 }
 bool fail(const char* why){fault=why;return false;}
 bool resolve(P fp,bool modelOnly,bool gunOut){
  static const char* fieldNames[]={"WFS_PDA_Root","WFS_PDA_Screen","WFS_PDA_Dial","WEAPON","PipboyRoot",
   "LArm_UpperArm","LArm_ForeArm1","LArm_Hand","LArm_Finger11","LArm_Finger21","LArm_Finger31","LArm_Finger41","LArm_Finger51",
   "RArm_UpperArm","RArm_ForeArm1","RArm_Hand","RArm_Finger11","RArm_Finger21","RArm_Finger23","RArm_Finger13"};
  static_assert(std::size(fieldNames)==Count);
  static P fieldKeys[Count]{};
  for(int i=0;i<(modelOnly?LUpper:Count);i++){
   if(modelOnly&&i==Knob)continue;
   if(!j[i].bind(fp,fieldNames[i],fieldKeys[i])){
    if((i==Pip||(!gunOut&&i==Weapon))&&!j[i].node)continue;
    record("[FIELD] binding failed name=%s found=%d pathLength=%u",fieldNames[i],j[i].node!=0,j[i].path.count);return fail(fieldNames[i]);
   }
   if(i>Device&&i<=Knob&&mem<P>(j[i].node,0x28)!=j[Device].node)return fail("invalid device hierarchy");
  }
  if(!bound){
   auto parent=mem<P>(j[Device].node,0x28);
   if(parent!=Arm::locate(fp,4)||!(mem<U>(j[Device].node,0x108)&1))return fail("carrier parent or cull flag");
   if(!modelOnly&&(!Arm::under(j[RThumbTip].node,j[RThumb].node)||!Arm::under(j[LHand].node,j[LElbow].node)||!Arm::under(j[RHand].node,j[RElbow].node)||
     !Arm::under(j[LElbow].node,j[LUpper].node)||!Arm::under(j[RElbow].node,j[RUpper].node)||!Arm::under(j[RTip].node,j[RHand].node)))return fail("arm hierarchy");
   float err[2]{};
   for(int i:{int(Device),int(LHand),int(RHand)}){
    if(!j[i].node)continue;
    P n=i==Device?parent:j[i].node;
    for(int c=0;c<2;c++){
     columns=c!=0;
     auto predicted=read(mem<P>(n,0x28)).child(read(n,0x30)),measured=read(n);
     err[c]+=(predicted.p-measured.p).length()+(predicted.axes.y-measured.axes.y).length();
    }
   }
   columns=err[1]+.01f<err[0];bound=true;
   record("[FIELD] skeleton loaded=1 anchors=Field05-local independentNifLoad=0 columns=%d errors=%.3f/%.3f pixels=UNKNOWN",columns,err[0],err[1]);
  }
  if(j[Weapon].node)j[Weapon].hide();
  if(j[Pip].node)j[Pip].hide();
  return true;
 }
 static bool elbow(Vec shoulder,Vec goal,Vec pole,float a,float b,Vec& out){
  Vec delta=goal-shoulder;float d=delta.length();
  if(!(a>.1f&&b>.1f&&d>fabsf(a-b)+.001f&&d<a+b-.001f))return false;
  Vec dir=delta.unit(),side=(pole-dir*pole.dot(dir)).unit();
  if(side.length()<.99f)return false;
  float along=(d*d+a*a-b*b)/(2*d);
  out=shoulder+dir*along+side*sqrtf(max(0.f,a*a-along*along));return true;
 }
 bool rotateJoint(int i,Vec axis,float angle){
  if(fabsf(angle)<.0001f)return true;
  auto parent=read(mem<P>(j[i].node,0x28)),a=read(j[i].node,0x30);
  if(!parent.ok()||!a.ok()||axis.length()<.001f)return false;
  auto v=parent.axes.inverse(axis.unit());
  auto spin=[&](Vec p){return Gesture::spin(p,v,angle);};
  a.axes={spin(a.axes.x),spin(a.axes.y),spin(a.axes.z)};
  return write(i,a);
 }
 bool align(int i,Vec from,Vec to,float cap){
  auto axis=from.unit().cross(to.unit());
  if(axis.length()<.0001f)return from.dot(to)>0;
  return rotateJoint(i,axis,min(cap,atan2f(axis.length(),from.unit().dot(to.unit()))));
 }
 bool solve(int i,Vec target,float blend){
  Vec shoulder=world(i).p,mid=world(i+1).p,wrist=world(i+2).p;
  Vec goal=wrist+(target-wrist)*blend;
  float a=(mid-shoulder).length(),b=(wrist-mid).length();
  Vec ray=goal-shoulder;
  if(!(a>1&&b>1&&a<60&&b<60&&ray.length()>.05f))return false;
  goal=shoulder+ray.unit()*clamp(ray.length(),fabsf(a-b)+.02f,a+b-.02f);
  Vec pole=eye.axes.apply(Vec{i==LUpper?-.78f:.78f,-.25f,-1});
  Vec bend;
  if(!elbow(shoulder,goal,(mid-shoulder).unit()*(1-blend)+pole*blend,a,b,bend))return false;
  if(!align(i,mid-shoulder,bend-shoulder,2.65f))return false;
  mid=world(i+1).p;
  return align(i+1,world(i+2).p-mid,goal-mid,2.55f);
 }
 bool optics(P cam,float aspect){
  Lens lens(mem<P>(cam,0x20));if(!lens.ok)return fail("invalid optics");
  auto cv=[](auto v){return Vec{v.x,v.y,v.z};};
  eye={{cv(lens.right),cv(lens.forward),cv(lens.up)},cv(lens.origin),1};
  frame=read(mem<P>(j[Device].node,0x28));
  tracker.fov=mem<float>(cam,0x16c);worldFov=mem<float>(cam,0x168);
  if(!eye.ok()||!frame.ok()||!(tracker.fov>25&&tracker.fov<155&&aspect>.6f&&aspect<5))return fail("invalid first person lens");
  FitCamera fit;
  fit.tx=tanf(tracker.fov*.00872664626f);fit.ty=fit.tx/aspect;
  if(lens.child){
   const auto& m=lens.projection;
   Vec w{m[12],m[13],m[14]},x{m[0],m[1],m[2]},z{m[4],m[5],m[6]};
   float ox=x.dot(w),oz=z.dot(w);
   x=x-w*ox;z=z-w*oz;
   B basis{x.unit(),w.unit(),z.unit()};
   float fx=x.length(),fy=z.length();
   if(basis.ok()&&fx>.05f&&fy>.05f&&fabsf(ox)<.5f&&fabsf(oz)<.5f){
    eye.axes=basis;
    fit.matrix=true;fit.cx=.5f+.5f*ox;fit.cy=.5f-.5f*oz;
    float factor=1;
    if(!adjust.live.v[Tune::RawLens]&&worldFov>25&&worldFov<155)
     factor=fit.tx/tanf(worldFov*.00872664626f);
    fit.tx=factor/fx;fit.ty=factor/fy;
   }
   if(lens.nearZ>0&&lens.nearZ<100)fit.nearPlane=lens.nearZ;
  }
  if((eye.p-frame.p).length()>300){eye={frame.axes,frame.p,1};fit.relative=true;}
  lensFit=fit;
  return true;
 }
 bool project(){
  T actual=world(Device),face=world(Panel);
  cameraPose=actual.relative(eye);
  if(!cameraPose.ok()||!face.ok())return tracker.fail("invalid panel");
  within=clipSafe=true;
  for(int i=0;i<8;++i){
   Vec v=cameraPose.point(FitCamera::corner(i));auto screen=lensFit.project(v);
   clipSafe&=v.y>lensFit.nearPlane;
   within&=screen.x>=0&&screen.x<=1&&screen.y>=0&&screen.y<=1;
  }
  for(int i=0;i<4;i++){
   Vec v=eye.axes.inverse(face.point(FitCamera::lcdPoint(i))-eye.p);
   tracker.q[i]=lensFit.project(v);
  }
  if((mem<U>(j[Panel].node,0x108)&1))return tracker.fail("panel culled");
  for(U k=0;k<j[Panel].path.count;k++)if(mem<U>(j[Panel].path.links[k].parent,0x108)&1)return tracker.fail("carrier culled");
  if(!clipSafe)return tracker.fail("near clip");
  if(!ScreenTracker::valid(tracker.q))return tracker.fail("LCD outside");
  tracker.reason="Field-05 projected";return true;
 }
 void tracePose(float age,T goal,T actual){
  ++samples;
  if(age<nextTrace)return;
  nextTrace=age+(samples==1?1.:10.);
  T local=read(j[Device].node,0x30);
  record("[ALIGN] camera forward=%.3f,%.3f,%.3f panelNormal=%.3f,%.3f,%.3f localForward=%.3f,%.3f,%.3f lcd=%.4f,%.4f %.4f,%.4f %.4f,%.4f %.4f,%.4f",
   eye.axes.y.x,eye.axes.y.y,eye.axes.y.z,-actual.axes.y.x,-actual.axes.y.y,-actual.axes.y.z,local.axes.y.x,local.axes.y.y,local.axes.y.z,
   tracker.q[0].x,tracker.q[0].y,tracker.q[1].x,tracker.q[1].y,tracker.q[2].x,tracker.q[2].y,tracker.q[3].x,tracker.q[3].y);
  record("[ALIGN] elapsed=%.3f samples=%u rewritten=%u recull=%u fpFov=%.2f worldFov=%.2f matrix=%d relative=%d tan=%.3f,%.3f near=%.3f local=%.3f,%.3f,%.3f/%.3f world=%.3f,%.3f,%.3f/%.3f camera=%.3f,%.3f,%.3f err=%.4f bounds=%d clipSafe=%d lcd=%s pixels=UNKNOWN",
   age,samples,rewrites,reculls,tracker.fov,worldFov,lensFit.matrix,lensFit.relative,lensFit.tx,lensFit.ty,lensFit.nearPlane,
   local.p.x,local.p.y,local.p.z,local.scale,actual.p.x,actual.p.y,actual.p.z,actual.scale,cameraPose.p.x,cameraPose.p.y,cameraPose.p.z,
   (goal.p-actual.p).length(),within,clipSafe,tracker.reason);
 }
 bool visibilityGate(bool stable,bool edge){
  if(!stable)confirmed=false;
  else if(edge)confirmed=true;
  return stable&&confirmed;
 }
 bool pose(P fp,P cam,float aspect,float draw,float age,Step step,float u,bool modelOnly,bool gunOut){
  if(!resolve(fp,modelOnly,gunOut))return false;
  if(!optics(cam,aspect))return false;
  T pose=lensFit.fit(adjust.live);
  float depth=pose.p.y;
  pose.p.z-=14.f*(1-draw);
  T goal=eye.child(pose);
  if(!modelOnly){
   Vec grip=markers(goal).grip;
   Vec palm=goal.axes.apply(Vec{-1.45f,-1.3f,-2.55f});
   if(!solve(LUpper,grip+palm,draw))return fail("left IK unreachable");
   Vec wrist=world(LHand).p;
   if(!align(LHand,world(LMiddle).p-wrist,grip-wrist,1.12f*draw))return fail("left wrist");
   for(int k=LThumb;k<=LPinky;k++)if(!rotateJoint(k,goal.axes.z,(k==LThumb?-.32f:.52f)*draw))return fail("grip fingers");
   Vec delta=world(LHand).p-palm-grip;gripError=delta.length();
   gripOK=draw>.99f&&gripError<1.0f;
   // The calibrated device is authoritative. IK cannot move it.
  }
  if(!write(Device,goal.relative(frame)))return fail("carrier transform");
  auto actual=world(Device);
  if(!actual.ok()||(actual.p-goal.p).length()>.25f)return fail("carrier readback mismatch");
  auto targets=markers(actual);
  if(!modelOnly&&gripOK){
   Vec localPalm=actual.axes.inverse(world(LHand).p-targets.grip);
   if((localPalm-Vec{-1.45f,-1.3f,-2.55f}).length()>1.01f)return fail("left palm readback");
  }
  if(!shown||(mem<U>(j[Device].node,0x108)&1)){bool first=!shown;if(!first)++reculls;shown=true;mem<U>(j[Device].node,0x108)&=~1u;if(first)record("[FIELD] uncull requested; pixels=UNKNOWN");}
  tracker.relative=eye.axes.inverse(actual.p-eye.p);tracker.poseValid=true;
  tracker.handX=-1;
  if(!modelOnly){
   bool dial=step==Step::Dial,swipe=step==Step::Swipe;
   float turn=dial?Gesture::ease((u-.2f)/.56f):dialOK?1.f:0.f;
   auto baseKnob=world(Knob);
   if(turn>0&&!rotateJoint(Knob,actual.axes.y,turn*.8f))return fail("dial transform");
   float engage=(dial||swipe)?Gesture::ease(u/.19f)*Gesture::ease((1-u)/.19f):0;
   Vec target=dial?targets.pin+world(Knob).axes.x*(.55f*actual.scale):targets.start+(targets.end-targets.start)*Gesture::ease((u-.2f)/.6f);
   target=target-actual.axes.y*.25f;
   Vec rest=eye.point({11,depth-5,-11});
   Vec tipGoal=rest+(target-rest)*engage;
   Vec offset=world(RTip).p-world(RHand).p;
   Vec reach=actual.axes.apply(Vec{-.47f,.69f,.55f}).unit()*offset.length();
   // Roll the wrist with the dial, aligned about the hand-to-index axis.
   float roll=turn*engage*.39f;
   if(!solve(RUpper,tipGoal-reach,draw))return fail("right IK unreachable");
   Vec w=world(RHand).p;
   auto from=(world(RTip).p-w).unit(),to=(tipGoal-w).unit();
   auto axis=from.cross(to);
   float swing=min(1.48f*draw,atan2f(axis.length(),from.dot(to)));
   auto fore=read(mem<P>(j[RHand].node,0x28)),localHand=read(j[RHand].node,0x30);
   if(!fore.ok()||!localHand.ok()||to.length()<.99f)return fail("right wrist frame");
   auto wristTurn=[&](Vec v){
    Vec a=fore.axes.apply(v);
    if(axis.length()>.001f)a=Gesture::spin(a,axis.unit(),swing);
    return fore.axes.inverse(Gesture::spin(a,to,roll));
   };
   auto h=localHand.axes;
   localHand.axes={wristTurn(h.x),wristTurn(h.y),wristTurn(h.z)};
   if(!write(RHand,localHand))return fail("right wrist");
   if(engage>.01f&&!align(RIndex,world(RTip).p-world(RIndex).p,target-world(RIndex).p,.3f*engage))return fail("index");
   if(dial){
    // Pinch the opposite edge while the index follows the knob.
    auto thumb=world(RThumb);
    Vec thumbGoal=targets.pin-world(Knob).axes.x*(.56f*actual.scale);
    if(engage>.01f&&!align(RThumb,world(RThumbTip).p-thumb.p,thumbGoal-thumb.p,.53f*engage))return fail("thumb");
   }
   Vec tip=world(RTip).p;
   tipError=(tip-target).length();
   if(engage>.9f&&tipError<1.45f){
    rightOK=true;
    if(dial&&turn>.74f&&baseKnob.axes.x.dot(world(Knob).axes.x)<.84f&&!dialOK){
     dialOK=true;record("[DIAL] angle and index proximity verified distance=%.2f thumbDistance=%.2f",tipError,(world(RThumbTip).p-targets.pin).length());
    }
    if(swipe){
     Vec v=actual.axes.inverse(tip-actual.p)*(1/actual.scale);float x=(v.x+5.285f)/9.87f;
     if(x>=0&&x<=1&&v.y<-.8f&&fabsf(v.z)<1.6f){
      tracker.handX=x;span=max(span,x);
      if(!wipeOK&&span-x>.46f){wipeOK=true;record("[SWIPE] tip crossed panel fraction=%.2f",span-x);}
     }
    }
   }
  }
  bool projected=project();tracePose(age,goal,actual);return projected;
 }
};
