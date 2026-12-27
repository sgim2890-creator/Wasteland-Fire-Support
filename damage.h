#pragma once
// One synchronous, validated walk per sampling interval. Keep only FormIDs between walks.
struct GunAudit {
 struct Job{U id{};V pos{};double since{};float before{};int phase{};bool retried{};};
 array<Job,8> jobs{};
 unordered_set<U> seen,eligible;
 int attempts{},placed{},damaged{},fatal{},unknown{};
 bool active{},probes{};
 double poll{},ending{};
 void begin(const Route& r){
  *this={};active=true;
  V a=r.ground(0),b=r.ground(r.length);
  record("GUN scheduled test=%d dry=%d begin=(%.1f %.1f %.1f) end=(%.1f %.1f %.1f) length=%.1f width=%.1f heightTolerance=%.1fm damage=%d",
    devTest,strike.preview,a.x,a.y,a.z,b.x,b.y,b.z,r.length,r.width,cfg.VerticalTolerance,cfg.GunDamage);
  probes=bus::channel.bindForms();
  if(probes){
   for(int i=0;i<8;i++)bus::channel.write(bus::State0+i*6,0);
   bus::channel.write(bus::FallbackPower,cfg.DirectFallback?float(cfg.GunDamage):0.f);
   bus::channel.write(bus::Combat,float(1+sessionId.load()%8000000));
  }
 }
 void finish(const char* reason){
  if(!active)return;
  if(probes)bus::channel.write(bus::Combat,0);
  for(auto& job:jobs)if(job.phase>=2)++unknown;
  record("GUN end reason=%s actors=%zu eligibleHostiles=%zu attempts=%d EXPLcreated=%d HPdecreased=%d deadObserved=%d unknownHP=%d",
    reason,seen.size(),eligible.size(),attempts,placed,damaged,fatal,unknown);
  *this={};
 }
 template<class Fn>void actors(Fn fn){
  Grid grid;
  for(U i=0;i<grid.n;i++){
   P cell=grid.at(i);
   if(!exterior(cell)||mem<P>(cell,0xc8)!=own.world)continue;
   auto refs=mem<Array>(cell,0x70);
   if(!refs.sane()||!refs.size||!grid.regions.has(P(refs.data),refs.size*sizeof(P)))continue;
   for(U j=0;j<refs.size;j++){
    P a=refs.data[j];if(!grid.regions.has(a,0x1b)||mem<BYTE>(a,0x1a)!=0x41||!grid.regions.has(a,0x2d4))continue;
    fn(a,mem<U>(a,0x14),mem<V>(a,0xd0));
   }
  }
 }
 const char* rejected(P a,U id,V pos,float from,float to){
  if(!id||!finiteVec(pos))return "invalid position or FormID";
  if(a==player())return "player";
  U life=(mem<U>(a,0x130)>>17)&15;
  if(life==1||life==2||life==5)return "dead/dying/disabled life state";
  auto& r=sortie.route;
  V delta=(pos-r.center)*(1/cfg.UnitsPerMeter);
  float along=dotV(delta,r.forward)+r.length*.5f;
  if(along<from-.001f||along>to+.001f)return "outside swept length";
  if(abs(dotV(delta,r.right))>r.width*.5f+.001f)return "outside width";
  if(abs(pos.z-r.ground(along).z)>cfg.VerticalTolerance*cfg.UnitsPerMeter)return "outside height";
  if(!hostile(a,player()))return "teammate/neutral/nonhostile";
  return nullptr;
 }
 bool apply(Job& j,double t){
  bool found=false;
  actors([&](P a,U id,V pos){
   if(id!=j.id)return;
   if(auto why=rejected(a,id,pos,0,sortie.route.length)){record("GUN skip recheck %08X %s",id,why);return;}
   j.pos=pos;found=true;
  });
  if(!found){record("GUN skip %08X no valid loaded ref",j.id);return false;}
  P form=explosion(true);if(!form){record("GUN missing private EXPL 803");return false;}
  ++attempts;excludedUntil=t+2;
  if(!ticket::valid())return false;
  bool ok=fire(j.pos,own.world,form,true);
  if(ok&&!ticket::begin())record("WFS strafe commit rejected");
  record("GUN attempt=%d id=%08X xyz=%.1f %.1f %.1f attacker=14 radius=%.1f EXPLcreated=%d detail=%s",
    attempts,j.id,j.pos.x,j.pos.y,j.pos.z,mem<float>(form,0x128),ok,ok?"waiting for HP":rejection);
  if(ok){placed++;view.lastImpact=t;}
  return ok;
 }
 void queue(U id,V pos,double t){
  if(strike.preview||!cfg.GunDamage){record("GUN skip %08X dry run or zero damage",id);return;}
  if(probes)for(int i=0;i<8;i++)if(!jobs[i].phase){
   int n=bus::State0+6*i;
   jobs[i]={id,pos,t,0,1};
   bus::channel.write(n+1,float(int16_t(id>>16)));bus::channel.write(n+2,float(id&65535));
   bus::channel.write(n,1);return;
  }
  Job j{id,pos,t};
  if(apply(j,t)){++unknown;record("GUN %08X HP unavailable missing bridge or capacity",id);}
 }
 void scan(float to,double t){
  vector<pair<U,V>> todo;
  actors([&](P a,U id,V pos){
   bool first=seen.insert(id).second;
   if(eligible.contains(id))return;
   auto& r=sortie.route;
   if(auto reason=rejected(a,id,pos,0,r.length)){
    if(first)record("GUN excluded %08X %s xyz=%.0f %.0f %.0f",id,reason,pos.x,pos.y,pos.z);
    return;
   }
   if(!r.inside(pos,sortie.covered,to))return;
   eligible.insert(id);todo.emplace_back(id,pos);
  });
  record("GUN sweep %.1f..%.1fm actors=%zu newHostiles=%zu eligible=%zu",sortie.covered,to,seen.size(),todo.size(),eligible.size());
  for(auto [id,pos]:todo)queue(id,pos,t);
  sortie.covered=to;
 }
 bool stillEligible(U id){
  bool ok=false;
  actors([&](P a,U form,V pos){
   if(form==id&&!rejected(a,id,pos,0,sortie.route.length))ok=true;
  });
  return ok;
 }
 bool process(double t){
  bool pending=false;
  for(int i=0;i<8;i++){
   Job& j=jobs[i];if(!j.phase)continue;
   int n=bus::State0+i*6;auto& ch=bus::channel;
   float state=ch.read(n);
   double dt=t-j.since;
   if(j.phase==1&&(state==2||state<0||dt>.38)){
    bool measured=state==2;
    j.before=ch.read(n+3);
    if(measured&&j.before<=0){record("GUN skip %08X zero HP before",j.id);j={};}
    else if(!apply(j,t))j={};
    else if(!measured){record("GUN %08X HP unknown pre-sample failed state=%g",j.id,state);++unknown;j={};}
    else{record("GUN %08X HPbefore=%.2f",j.id,j.before);j.phase=2;j.since=t;}
   }else if(j.phase==2&&dt>.55){
    ch.write(n,3);j.phase=3;j.since=t;
   }else if(j.phase==4&&(state==6||state==7||state<0||dt>1)){
    record("GUN %08X optional direct fallback state=%.0f (6=attempted 7=guard blocked)",j.id,state);
    if(state==6){j.phase=2;j.since=t;}
    else{if(state!=7)++unknown;j={};}
   }else if(j.phase==3&&(state==4||state<0||dt>.9)){
    if(state==4){
     float hp=ch.read(n+4);bool died=ch.read(n+5)==1,loss=hp<j.before;
     if(!j.retried&&cfg.DirectFallback&&hp==j.before&&hp>0&&!died&&stillEligible(j.id)){
      record("GUN %08X HP unchanged %.2f requesting guarded direct fallback",j.id,hp);
      j.retried=true;j.since=t;j.phase=4;pending=true;excludedUntil=t+2;ch.write(n,5);continue;
     }
     damaged+=loss;fatal+=died;strike.hits+=loss;
     record("GUN %08X HPbefore=%.2f HPafter=%.2f loss=%.2f dead=%d result=%s",j.id,j.before,hp,j.before-hp,died,loss?"HP_DECREASE":"NO_DAMAGE");
    }else{++unknown;record("GUN %08X HP unknown post-sample state=%g",j.id,state);}
    j={};
   }
   if(!j.phase)ch.write(n,0);else pending=true;
  }
  return pending;
 }
} gunAudit;
