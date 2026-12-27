#pragma once
struct FlightTargetCamera {
 float yaw{},floorHeight{},initialHeight{},heightBase{};
 double start{},probe{};
 V previous{};
 bool active{};
 void reset(){
  if(active)director.yaw=0;
  *this={};
 }
 bool move(double t,DIMOUSESTATE2 m,bool allow,bool manualZoom){
  if(!active){start=t;heightBase=initialHeight=obs.height;previous=obs.eye;active=true;}
  float dt=clamp(float(t-obs.last),0.f,.1f);
  float oldYaw=yaw;
  yaw+=(held(VK_RIGHT)-held(VK_LEFT))*cfg.PanDegrees*dt*rad;
  float x=float(held('D')-held('A')),y=float(held('W')-held('S'));
  float step=cfg.PanSpeed*dt/max(1.f,hypotf(x,y));
  float across=allow?x*step+cfg.Sensitivity*m.lX:0;
  float forward=allow?y*step-cfg.Sensitivity*m.lY:0;
  float s=sinf(yaw),c=cosf(yaw),u=cfg.UnitsPerMeter;
  float oldHeight=obs.height;
  float gain=ease(float(t-start)/.55f)-ease(float(obs.last-start)/.55f);
  if(forward||across)sortie.pin=false;
  float zoom=manualZoom?(held(VK_NEXT)-held(VK_PRIOR))*cfg.ZoomStep*dt*5:0;
  heightBase=clamp(heightBase+(cfg.TacticalHeight-initialHeight)*gain-zoom,cfg.Minimum,cfg.Maximum);
  sortie.smoothZoom(dt);
  float height=clamp(heightBase*sortie.ratio,cfg.Minimum,max(cfg.Maximum,cfg.TacticalHeight*cfg.ZoomHi));
  float slope=1/tanf(cfg.angle*rad);
  float dx=obs.dx+across*c+forward*s+(oldHeight*sinf(oldYaw)-height*s)*slope;
  float dy=obs.dy-across*s+forward*c+(oldHeight*cosf(oldYaw)-height*c)*slope;
  if(sortie.pin&&sortie.air()&&!view.active){
   auto aim=(sortie.pinned-obs.anchor)*(1/u);
   dx=aim.x-(height-aim.z)*s*slope;dy=aim.y-(height-aim.z)*c*slope;
  }
  V eye=obs.anchor+V{dx,dy,height}*u;
  if(t>=probe||dist(eye,previous)>2*u||zoom!=0){
   probe=t+.055;V floor{};
   if(!trace(eye+V{0,0,100*u},own.world,floor)){
    yaw=oldYaw;obs.last=t;return false;
   }
   floorHeight=(floor.z-obs.anchor.z)/u+9;
  }
  if(floorHeight>cfg.Maximum){yaw=oldYaw;obs.last=t;return false;}
  obs.height=max(height,floorHeight);obs.dx=dx;obs.dy=dy;
  eye.z=obs.anchor.z+obs.height*u;
  if(obs.height>height){
   obs.dx-=(obs.height-height)*s*slope;obs.dy-=(obs.height-height)*c*slope;
   eye=obs.anchor+V{obs.dx,obs.dy,obs.height}*u;
  }
  previous=obs.eye=eye;obs.last=t;director.yaw=yaw;
  return true;
 }
} airTarget;
