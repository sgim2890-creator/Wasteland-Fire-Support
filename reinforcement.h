#pragma once
namespace gunship {
struct Reinforcements {
 float token{},order{},beat{};
 int budget=-1,spawned{},fails{},squad{},member{},attempt{},faction{},probes{},ticks{};
 double next{},deadline{},heartbeat{},inspect{};
 V center{},best{},candidate{};
 float score=-1;
 bool have{},pendingPoint{},disabled{};
 vector<V> occupied;
 struct Sample{V probe{},hit{};double expires{};bool ok{};};
 array<Sample,96> terrain{};
 unsigned head{},cached{},slope{};double issued{};
 void remember(V p,V h,bool good){
  terrain[head++%terrain.size()]={p,h,now()+(good?1.5:7.),good};
 }
 bool terrainAt(V point,V& hit){
  float u=cfg.UnitsPerMeter;
  double t=now();Grid g;
  if(!attached(g,point))return false;
  for(auto& e:terrain)if(t<e.expires&&horizontal(point,e.probe)<(e.ok?.1f:2.f)*u){
   ++cached;if(e.ok)hit=e.hit;return e.ok;
  }
  V q{};bool ok=trace(point,own.world,q)&&(lastLayer==13||lastLayer==17)&&abs(q.z-obs.anchor.z)<=25*u;
  remember(point,q,ok);if(ok)hit=q;return ok;
 }
 mt19937 rng;
 int quota(int enemies){
  if(gs.Mode==0)return 0;
  if(gs.Mode==1)return max(0,gs.Total-enemies);
  if(gs.Mode==3)return uniform_int_distribution<int>(1,gs.Total)(rng);
  return gs.Total;
 }
 void start(){
  using namespace bus;
  *this=Reinforcements{};
  rng.seed(GetTickCount()^sessionId.load());token=float(1+rng()%8000000);
  if(!channel.first){record("RAVEN missing quest globals");disabled=true;return;}
  channel.write(GOrder,0);channel.write(GReply,0);channel.write(GShield,float(gs.Shield));
  channel.write(GKeep,float(gs.Keep));channel.write(GLoot,float(gs.LootTime));
  channel.write(GHealth,1);channel.write(GVision,0);channel.write(GBeat,++beat);channel.write(GSession,token);
 }
 void stop(){
  if(disabled)return;
  using namespace bus;
  if(channel.read(GSession)==token){channel.write(GSession,0);channel.write(GOrder,0);channel.write(GShield,0);channel.write(GVision,0);}
  record("RAVEN reinforcements spawn=%d reject=%d probes=%d cache=%u",spawned,fails,probes,cached);
  occupied.clear();terrain={};
  disabled=true;
 }
 bool ground(V at,V& hit){
  float u=cfg.UnitsPerMeter;at.z=obs.anchor.z+80*u;
  if(!terrainAt(at,hit))return false;
  float d=dist(hit,obs.anchor);
  if(d<gs.Near*u||d>gs.Far*u)return false;
  for(auto& c:raven.contacts)if(dist(c.pos,hit)<6*u)return false;
  for(auto& p:occupied)if(dist(p,hit)<1.7f*u)return false;
  return true;
 }
 void search(){
  float u=cfg.UnitsPerMeter;
  float angle=float(rng()%62832)*.0001f;
  Grid g;float limit=reach(g,obs.anchor,{cosf(angle),sinf(angle),0},gs.Far*u)/u;
  float d=lerp(float(gs.Near),max(float(gs.Near),limit-2.f),float(rng()%1000)*.001f)*u;
  V q{};++probes;
  if(limit>gs.Near&&ground(obs.anchor+V{cosf(angle)*d,sinf(angle)*d,0},q)){
   float rating=100-abs(q.z-obs.anchor.z)/u;
   Lens lens(mem<P>(own.cam,0x20));float x{},y{};
   if(lens.project(q,1280,720,mem<float>(own.cam,0x168),x,y)&&x>=0&&x<1280&&y>=0&&y<720)rating-=30;
   if(rating>score){score=rating;best=q;}
  }
  if(++ticks<32)return;
  if(score<0){
   if(gs.Debug)record("RAVEN no loaded terrain in range %d..%d",gs.Near,gs.Far);
   next=now()+2;++fails;
  }else{
   center=best;have=true;member=attempt=0;++squad;
   faction=gs.Faction==6?int(rng()%6):gs.Faction;
  }
  score=-1;ticks=0;
 }
 void update(double t){
  using namespace bus;
  if(disabled||(t<heartbeat&&t<next))return;
  if(channel.read(GSession)!=token)return;
  if(t>=heartbeat){
   heartbeat=t+.1;channel.write(GBeat,++beat);
   int preset=gs.Light*3+gs.Contrast;
   channel.write(GVision,float(raven.vision==0?(preset==4?1:preset+3):raven.vision==1?2:0));
  }
  if(gs.Debug&&t>=inspect){
   inspect=t+3;record("RAVEN bridge ready=%d vision=%d alive=%.0f pathOK=%d lastCleanup=%.1f",channel.read(GReady)==token,raven.vision,channel.read(GAlive),channel.read(GAI)==token,channel.read(GClean));
  }
  if(!gs.Mode||testMode||gs.Near>=gs.Far||channel.read(GReady)!=token||t<next)return;
  if(!radar41.ready)return;
  if(budget<0)budget=quota(raven.enemies);
  if(spawned>=budget)return;
  if(order){
   float reply=channel.read(GReply);
   if(abs(reply)!=order){
    if(t>deadline){record("RAVEN spawn timeout, disarm orders");channel.write(GOrder,0);budget=spawned;}
    return;
   }
   if(stats41::enabled)stats41::series[stats41::RoundTrip].push(1000*(t-issued));
   if(reply>0){++spawned;++member;occupied.push_back(candidate);}
   else {remember(candidate,{},false);++fails;if(gs.Debug)record("RAVEN VM rejected slot/navmesh");}
   order=0;
   int load=max(raven.enemies,int(channel.read(GAlive)));
   next=t+.13+(gs.Adaptive?min(.65,load*.008+raven.contacts.size()*.002):0.);
   if(member>=gs.Group){have=false;next=t+gs.Interval;}
   return;
  }
  if(channel.read(GAlive)>=gs.Cap||(gs.Mode==4&&raven.enemies>=gs.Cap)){next=t+.6;return;}
  if(!have){search();return;}
  if(!raven.combat())return;
  float u=cfg.UnitsPerMeter;
  if(!pendingPoint){
   if(attempt>=gs.Group*4){have=false;next=t+gs.Interval;return;}
   int n=attempt++;float d=gs.Spacing*.1f*u;
   V p=center+V{float(n%5-2)*d,float(n/5-1)*d,0};
   slope=0;pendingPoint=ground(p,candidate);
   if(!pendingPoint||abs(candidate.z-center.z)>3*u){pendingPoint=false;++fails;}
   return;
  }
  static constexpr V dirs[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
  V check{};
  if(!ground(candidate+dirs[slope]*(.65f*u),check)||abs(check.z-candidate.z)>.32f*u){
   pendingPoint=false;remember(candidate,{},false);++fails;return;
  }
  if(++slope<4)return;
  pendingPoint=false;Grid liveGrid;
  if(!attached(liveGrid,candidate))return;
  issued=t;order=float(1+rng()%8000000);deadline=t+3;
  channel.write(GX,candidate.x);channel.write(GY,candidate.y);channel.write(GZ,candidate.z+8);
  channel.write(GTarget,0);
  if(faction==7)for(auto& contact:raven.contacts)if(contact.kind==1){
   channel.write(GTX,contact.pos.x);channel.write(GTY,contact.pos.y);
   channel.write(GTZ,contact.pos.z-1.85f*u);channel.write(GTarget,1);break;
  }
  channel.write(GFaction,float(faction));channel.write(GSquad,float(squad));channel.write(GReply,0);channel.write(GOrder,order);
 }
} rein;
}
