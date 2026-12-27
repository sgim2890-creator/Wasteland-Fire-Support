#pragma once
namespace gunship {
inline float horizontal(V a,V b){return hypotf(a.x-b.x,a.y-b.y);}
inline float meters(V v){return horizontal(v,obs.anchor)/cfg.UnitsPerMeter;}
inline V bounded(V v,V center,float limit){
 float d=horizontal(v,center);
 if(d<=limit||d<.001f)return v;
 float z=v.z;v=center+(v-center)*(limit/d);v.z=z;return v;
}
inline bool attached(Grid& g,V point){
 P cell=g.find(point,own.world),tes=ptr(0x32dd158);
 return cell&&tes&&call<bool>(0x2cfd20,tes,cell,false);
}
// Traverse grid boundaries instead of sampling a distant LOD plane. Bounds are horizontal.
inline float reach(Grid& g,V start,V heading,float cap){
 if(!finiteVec(start)||!finiteVec(heading)||!g.find(start,own.world))return 0;
 float stepX=abs(heading.x)<1e-6f?1e12f:4096.f/abs(heading.x);
 float stepY=abs(heading.y)<1e-6f?1e12f:4096.f/abs(heading.y);
 auto edge=[](float pos,float dir){
  if(abs(dir)<1e-6f)return 1e12f;
  return ((floorf(pos/4096.f)+(dir>0?1.f:0.f))*4096.f-pos)/dir;
 };
 float x=edge(start.x,heading.x),y=edge(start.y,heading.y);
 for(unsigned k=0;k<65;k++){
  float d=min(x,y);
  if(d>=cap)return cap;
  if(!g.find(start+heading*(d+.25f),own.world))return max(0.f,d-2.f);
  if(x<=d)x+=stepX;
  if(y<=d)y+=stepY;
 }
 return 0;
}
inline bool covered(Grid& g,V from,V dest){
 float d=horizontal(from,dest);
 return d<1?g.find(dest,own.world)!=0:reach(g,from,(dest-from)*(1/d),d)>=d;
}
enum Reason {OK=0,NoHit=1,Protected=2,Heat=3,Outside=4,Unloaded=5,NoSurface=6,Tracking=7};
inline bool impactStillValid(const RavenState::Round& shot){
 stats41::Timed recheck(stats41::Retest);
 Grid g;V dir{},hit{};
 if(!finiteVec(shot.point)||!finiteVec(shot.origin)||meters(shot.point)>gs.Range||
    !attached(g,shot.point)||!covered(g,shot.origin,shot.point)||!directionTo(shot.origin,shot.point,dir))return false;
 if(!finiteVec(shot.forward))return false;
 if(dotV(shot.forward,shot.forward)>.5f)dir=shot.forward;
 return trace(shot.origin,own.world,hit,dir)&&dist(hit,shot.point)<=.55f*cfg.UnitsPerMeter;
}
inline int homeKey(){return array{VK_SPACE,VK_HOME,VK_BACK}[gs.HomeKey];}
inline int groupKey(){return array{VK_TAB,VK_NEXT,int('P')}[gs.NextKey];}
struct Navigation {
 V center{},velocity{},fine{},mouseDebt{},start{},destination{},lastSurface{};
 float edgeX{},edgeY{},limit{},requested{},seenMax{},landedMax{};
 double started{},duration{},deadline{};
 int reason=Tracking;U target{},cursor{};
 bool moving{},pressedHome{},pressedNext{};
 void travel(V point,U id,double t){
  start=center;destination=point;target=id;moving=true;started=t;
  duration=clamp(.28+horizontal(point,start)/(cfg.UnitsPerMeter*420.),.32,1.4);
  velocity=fine=mouseDebt={};edgeX=edgeY=0;
 }
 void manual(double t,float dt,DIMOUSESTATE2 m,float s,float c){
  auto& r=raven;float u=cfg.UnitsPerMeter;
  static constexpr int codes[][4]={{'W','A','S','D'},{VK_UP,VK_LEFT,VK_DOWN,VK_RIGHT},{'I','J','K','L'}};
  auto& k=codes[gs.MoveSet];
  float x=float(held(k[3])-held(k[1])),y=float(held(k[0])-held(k[2]));
  float dx=float(m.lX),dy=-float(m.lY);
  if(dx||dy||x||y){moving=false;target=0;}
  V right{c,-s,0},forward{s,c,0};
  if(moving){
   float a=ease(float((t-started)/duration));center=mixV(start,destination,a);
   if(a>=1){moving=false;target=0;}
  }else{
   if(gs.Edge){
    edgeX=clamp(edgeX+dx/560.f,-1.f,1.f);edgeY=clamp(edgeY+dy/340.f,-1.f,1.f);
    auto edge=[](float v){return copysignf(max(0.f,abs(v)-.85f)/.15f,v);};
    x+=edge(edgeX);y+=edge(edgeY);
   }
   float boost=held(gs.FastKey?VK_CONTROL:VK_SHIFT)?float(gs.Boost):1.f;
   float rate=gs.Pan*boost*u/sqrtf(r.zoom);
   V desired=(right*x+forward*y)*(rate/max(1.f,hypotf(x,y)));
   float tau=gs.Ease*.001f,b=1-expf(-dt/tau);
   center=center+desired*dt+(velocity-desired)*(tau*b);
   velocity=mixV(velocity,desired,b);
   float gain=.0012f*gs.Sensitivity*u/r.zoom*(held(2)?.45f:1.f);
   mouseDebt=bounded(mouseDebt+(right*dx+forward*dy)*gain,{},14*u);
   V delta=mouseDebt*(1-expf(-dt/min(.045f,tau)));
   mouseDebt=mouseDebt-delta;fine=fine+delta;
   V clipped=bounded(fine,{},12*u);
   center=center+(fine-clipped);fine=clipped;
  }
  center=bounded(center,obs.anchor,gs.Range*u);
  V requestedPoint=bounded(center+fine,obs.anchor,gs.Range*u);
  fine=requestedPoint-center;fine.z=0;
  r.focus.x=requestedPoint.x;r.focus.y=requestedPoint.y;
 }
 void boundary(Grid& grid){
  V d=raven.focus-obs.anchor;float len=hypotf(d.x,d.y);
  V heading=len>1?V{d.x/len,d.y/len,0}:V{0,1,0};
  requested=len/cfg.UnitsPerMeter;
  limit=reach(grid,obs.anchor,heading,gs.Range*cfg.UnitsPerMeter)/cfg.UnitsPerMeter;
  if(stats41::enabled)stats41::edgeMax=max(stats41::edgeMax,double(limit));
 }
} nav;
}
