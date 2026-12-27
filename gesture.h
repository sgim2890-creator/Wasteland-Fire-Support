#pragma once
// Local-space, bounded additive rotations. Re-resolve the full attachment
// chain before undoing an edit. Never restore a pose replaced by the graph.
struct Gesture {
 using Vec=pd04::Vec;
 using Basis=pd04::Basis;
 struct Part {
  Arm::Path path;
  P node{};
  Arm::Native before{},after{};
  bool applied{};
  static void refresh(P n){
   alignas(16) BYTE context[64]{};
   call<void>(0x16c8570,n,context);
  }
  bool resolve(P fp,const char* name,P& key){
   if(node&&path.resolve(fp)==node)return true;
   node=Arm::lookup(fp,name,key);
   if(!node||!path.capture(fp,node)){node=0;return false;}
   return true;
  }
  void undo(P fp){
   if(!applied)return;
   applied=false;
   if(!fp||path.resolve(fp)!=node||!accessible(node,0xb0,true))return;
   auto& local=mem<Arm::Native>(node,0x30);
   if(!memcmp(&local,&after,48)){
    memcpy(&local,&before,48);refresh(node);
   }
  }
  bool set(P fp,Vec axis,float angle){
   if(!node||path.resolve(fp)!=node||!accessible(node,0xb0,true)||applied||
      !isfinite(angle)||fabsf(angle)>.85f||axis.length()<.001f)return false;
   P parent=mem<P>(node,0x28);
   if(!parent)return false;
   auto basis=Arm::read(parent),local=Arm::read(node,0x30);
   if(!basis.ok()||!local.ok())return false;
   auto& ref=mem<Arm::Native>(node,0x30);
   before=after=ref;
   auto a=basis.axes.inverse(axis).unit();
   Basis result{spin(local.axes.x,a,angle),spin(local.axes.y,a,angle),spin(local.axes.z,a,angle)};
   if(!result.ok()||memcmp(&ref,&before,sizeof before))return false;
   after.x=result.x;after.y=result.y;after.z=result.z;
   applied=true;memcpy(&ref,&after,48);refresh(node);return true;
  }
 };
 static Vec spin(Vec v,Vec a,float r){
  return v*cosf(r)+a.cross(v)*sinf(r)+a*(a.dot(v)*(1-cosf(r)));
 }
 static float ease(float u){u=clamp(u,0.f,1.f);return u*u*(3-2*u);}
 Part upper,arm,wrist,tip,knob;
 bool dialMoved{},wipeMoved{},failed{};
 float farX=-1;
 void undo(P fp){knob.undo(fp);wrist.undo(fp);arm.undo(fp);upper.undo(fp);}
 bool bindRig(P fp,P mesh,bool dial){
  static P k[5]{};
  return Arm::readable.has(mem<P>(mesh,0x28),0x30)&&upper.resolve(fp,"RArm_UpperArm",k[0])&&arm.resolve(fp,"RArm_ForeArm1",k[1])&&
   wrist.resolve(fp,"RArm_Hand",k[2])&&tip.resolve(fp,"RArm_Finger23",k[3])&&
   (!dial||knob.resolve(fp,"TuneKnob",k[4]))&&Arm::under(tip.node,wrist.node)&&Arm::under(wrist.node,arm.node)&&
   Arm::under(arm.node,upper.node)&&!Arm::under(mesh,upper.node)&&
   (!dial||mem<P>(knob.node,0x28)==mem<P>(mem<P>(mesh,0x28),0x28));
 }
 void aim(Part& part,P fp,Vec target,float limit){
  auto joint=Arm::read(part.node);
  Vec a=(Arm::read(tip.node).p-joint.p).unit(),b=(target-joint.p).unit();
  Vec axis=a.cross(b);
  if(joint.ok()&&a.dot(b)>.45f&&axis.length()>.001f)
   part.set(fp,axis,min(limit,atan2f(axis.length(),a.dot(b))));
 }
 void apply(P fp,float u,bool dial,bool swipe){
  if(failed||u<=0||u>=1||(!dial&&!swipe))return;
  P mesh=tracker.path.resolve(fp);
  if(!mesh||!bindRig(fp,mesh,dial)){failed=true;record("[ANIMATION] no independent arm / TuneKnob path");return;}
  auto face=Arm::read(mesh),control=dial?Arm::read(knob.node):face,finger=Arm::read(tip.node);
  if(!face.ok()||!control.ok()||!finger.ok()||face.scale<.1f||face.scale>5)return;
  Vec normal=face.axes.y*(-1);
  
  float turn=ease((u-.16f)/.59f),slide=ease((u-.18f)/.64f);
  Vec dialPoint=control.p+(normal*.52f+face.axes.x*(.6f*cosf(turn*1.3f))+face.axes.z*(.6f*sinf(turn*1.3f)))*face.scale;
  Vec sweep=face.point({2.6f-slide*6.3f,.30f,-3.65f})+normal*(face.scale*.65f);
  float mix=dial?(swipe?ease((u-.32f)/.18f):0):1;
  Vec target=dialPoint*(1-mix)+sweep*mix;
  float blend=ease(u/.16f)*ease((1-u)/.16f);
  if((target-finger.p).length()>18*face.scale)return;
  target=finger.p+(target-finger.p)*blend;
  aim(upper,fp,target,.22f*blend);
  aim(arm,fp,target,.38f*blend);
  aim(wrist,fp,target,.31f*blend);
  Vec actual=Arm::read(tip.node).p;
  Vec pos=face.axes.inverse(actual-face.p)*(1/face.scale);
  if((actual-face.p).dot(normal)<-.5f*face.scale){undo(fp);return;}
  if(dial&&turn>0&&(actual-control.p).length()<2.1f*face.scale&&
     knob.set(fp,control.axes.y,.52f*turn*blend)){
   auto result=Arm::read(knob.node);
   if(!dialMoved&&result.axes.x.dot(control.axes.x)<.97f){
    dialMoved=true;record("[DIAL] TuneKnob rotation readback, tipDistance=%.2f",(actual-control.p).length());
   }
  }
  if(swipe&&u>.15f&&u<.86f&&fabsf(pos.y-.3f)<1.8f&&pos.z<-.65f&&pos.z>-7.2f){
   float x=(pos.x-lcd[0].x)/(lcd[1].x-lcd[0].x);
   if(x<0||x>1)return;
   tracker.handX=x;farX=max(x,farX);
   if(!wipeMoved&&farX-x>.36f){wipeMoved=true;record("[SWIPE] index finger crossed LCD measured=%.3f",farX-x);}
  }
 }
} gesture;
