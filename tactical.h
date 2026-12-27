#pragma once
#include <atomic>
#include <charconv>
#include <unordered_map>
#include "sdk/PrismaUI_F4_API.h"
#include "flight.h"
#include "packet.h"

// Retain only form IDs and positions between game-thread samples.
struct Sweep {
 struct Contact {
  V pos{};
  double from{},until{},sample=-1;
  bool visible(double t)const{return t>=from&&t<until;}
 };
 unordered_map<U,Contact> tracks;
 vector<Contact> hits;
 V center{};
 double readyAt{},start{},next{};
 bool capture{},running{};
 void reset(){tracks.clear();hits.clear();running=capture=false;next=start=0;}
 bool begin(double t,V point){
  if(!cfg.scan||t<readyAt||!finiteVec(point))return false;
  center=point;start=t;readyAt=t+cfg.scanDelay;next=t;running=capture=true;
  return true;
 }
 void refresh(double t,P p,P world){
  if(!running||t<next)return;
  next=t+.125;
  hits.clear();
  erase_if(tracks,[&](auto& item){return item.second.until<=t;});
  if(!capture&&tracks.empty()){running=t<start+cfg.pulse;return;}
  Grid grid;
  if(!world||!p||!grid.n){capture=false;return;}
  const bool newOnly=capture&&tracks.empty();
  const double radius=cfg.scanRadius*cfg.UnitsPerMeter;
  for(U i=0;i<grid.n;i++){
   P cell=grid.at(i);
   if(!exterior(cell)||mem<P>(cell,0xc8)!=world)continue;
   if(newOnly){
    P xy=mem<P>(cell,0x50);
    if(grid.regions.has(xy,8)){
     double x=double(mem<int>(xy))*4096,y=double(mem<int>(xy,4))*4096;
     if(center.x+radius<x||center.x-radius>x+4096||center.y+radius<y||center.y-radius>y+4096)continue;
    }
   }
   auto refs=mem<Array>(cell,0x70);
   if(!refs.sane()||!refs.size||!grid.regions.has(P(refs.data),refs.size*sizeof(P)))continue;
   for(U j=0;j<refs.size;j++){
    P a=refs.data[j];
    if(a==p||!grid.regions.has(a,0x1b)||mem<BYTE>(a,0x1a)!=0x41)continue;
    U id=mem<U>(a,0x14);
    if(!id)continue;
    auto it=tracks.find(id);
    if(it==tracks.end()&&!capture)continue;
    if(it!=tracks.end()&&it->second.sample==t)continue;
    if(!grid.regions.has(a,0x2d4))continue;
    V pos=mem<V>(a,0xd0);
    if(!finiteVec(pos))continue;
    double d=capture?dist(pos,center):0;
    if(d>radius&&it==tracks.end())continue;
    U life=(mem<U>(a,0x130)>>17)&15;
    if(life==1||life==2||life==5||!hostile(a,p))continue;
    pos.z+=cfg.UnitsPerMeter;
    if(it==tracks.end())it=tracks.try_emplace(id).first;
    auto& track=it->second;
    if(capture&&d<=radius){
     double reveal=start+cfg.pulse*d/radius;
     if(!track.visible(t))track.from=reveal;
     track.until=reveal+cfg.scanHold;
    }
    track.sample=t;track.pos=pos;hits.push_back(track);
    if(!capture&&hits.size()==tracks.size())return;
   }
  }
  capture=false;
 }
} radar;

struct TacticalHUD {
 PRISMA_UI_API::IVPrismaUI1* api{};
 PrismaView handle{};
 inline static atomic<PrismaView> loaded{};
 static void ready(PrismaView v){loaded.store(v);}
 bool showing{};
 double retry{},sentAt{};
 string previous,frameData;
 // Retain only numeric inputs and the 48 already serialized screen positions.
 // Never reuse a raycast, an actor pointer or a camera pointer.
 struct CircleKey{
  int width,height;
  bool matrix;
  array<float,18> inputs;
  array<float,16> projection;
  bool operator==(const CircleKey&)const=default;
 } circleKey{};
 string circleData;
 bool changed(double t,const string& data){
  if(!previous.empty()&&previous==data&&t-sentAt<.45)return false;
  previous=data;sentAt=t;return true;
 }
 void hide(){
  previous.clear();circleData.clear();
  if(showing){showing=false;if(api&&api->IsValid(handle))api->Hide(handle);}
 }
 bool connect(double t){
  if(!cfg.prisma)return false;
  if(!handle){
   if(t<retry)return false;
   retry=t+5;
   api=PRISMA_UI_API::RequestPluginAPI<PRISMA_UI_API::IVPrismaUI1>();
   if(!api)return false;
   loaded=0;
   handle=api->CreateView("WastelandFireSupport/index.html",ready);
   record("PrismaUI F4 view=%llu",handle);
   if(!handle)return false;
  }
  if(loaded.load()!=handle)return false;
  if(!api->IsValid(handle)){handle=0;showing=false;previous.clear();return false;}
  if(!showing){api->Show(handle);showing=true;}
  return true;
 }
 static string utf8(const wstring& value){
  if(value.empty())return {};
  char buf[1024];
  if(!WideCharToMultiByte(CP_UTF8,0,value.c_str(),-1,buf,sizeof buf,nullptr,nullptr))return {};
  string s(buf);replace(s.begin(),s.end(),'|',' ');return s;
 }
 const string& packet(double t,int w,int h,bool valid,V target,bool test,const wstring& notice){
  Lens lens(mem<P>(own.cam,0x20));
  float fov=mem<float>(own.cam,0x168);
  if(!isfinite(fov))fov=80;
  auto& data=frameData;data.clear();
  if(data.capacity()<2048)data.reserve(2048);
  auto put=[&](int v){
   char buf[16];auto result=to_chars(buf,buf+sizeof buf,v);
   data.append(buf,result.ptr);data+=' ';
  };
  auto project=[&](V pos){
   float x{},y{};
   if(!lens.project(pos,w,h,fov,x,y)){put(-99999);put(-99999);return;}
   put(int(clamp(x,-100000.f,100000.f)));put(int(clamp(y,-100000.f,100000.f)));
  };
  auto circle=[&](V pos,double meters){
   static const auto unitCircle=[]{
    array<V,48> points{};
    for(size_t k=0;k<points.size();k++){
     double angle=double(k)*6.283185307/48;
     points[k]={float(cos(angle)),float(sin(angle)),0};
    }
    return points;
   }();
   float r=float(meters*cfg.UnitsPerMeter);
   for(auto pt:unitCircle)project({pos.x+r*pt.x,pos.y+r*pt.y,pos.z});
  };
  put(w);put(h);put(view.active);put(valid);put(test);
  put(cfg.Shells-(view.active?strike.index:0));put(cfg.Shells);
  put(view.active?(cfg.ShowCountdown&&strike.active&&!strike.index?int(ceil(max(0.,strike.next-t)*10)):-1):int(ceil(max(0.,cfg.Timeout-t+obs.begin)*10)));
  put(int(obs.height));put(int(cfg.Radius));put(cfg.scan?int(ceil(max(0.,radar.readyAt-t)*10)):-1);
  if(standalone::local){
   auto& b=standalone::bank;auto& o=standalone::opt;int i=b.selected;
   put(b.data.charges[i]);put(b.data.points);put(-1-o.mode);put(o.limit[i]);
  }else{put(progress.charges);put(progress.count);put(cfg.Kills);put(cfg.MaxCharges);}
  put(valid?int(dist(target,obs.anchor)/cfg.UnitsPerMeter):-1);
  put(cfg.scanKey);put(standalone::local?standalone::bank.wait(standalone::bank.selected,t):int(ceil(max(0.,progress.until-t))));
  project(obs.anchor);
  bool locked=view.active&&cfg.ShowTargetMarker;
  V aim=locked?strike.center:target;
  if(locked||(!view.active&&valid)){
   project(aim);
   auto a=lens.origin,b=lens.forward,r=lens.right,u=lens.up;
   CircleKey key{w,h,lens.child!=0,
    {aim.x,aim.y,aim.z,float(cfg.Radius*cfg.UnitsPerMeter),fov,lens.nearZ,
     a.x,a.y,a.z,b.x,b.y,b.z,r.x,r.y,r.z,u.x,u.y,u.z},lens.projection};
   if(lens.ok&&!circleData.empty()&&key==circleKey)data+=circleData;
   else{
    auto start=data.size();circle(aim,cfg.Radius);
    if(lens.ok){circleKey=key;circleData.assign(data,start,string::npos);}
   }
  }else {put(-99999);put(-99999);for(int k=0;k<96;k++)put(-99999);}
  bool wave=radar.running&&t>=radar.start&&t<radar.start+cfg.pulse;
  put(wave);
  if(wave)circle(radar.center,cfg.scanRadius*(t-radar.start)/cfg.pulse);
  for(auto& hit:radar.hits)if(hit.visible(t))project(hit.pos);
  data+='|';data+=utf8(radio.caption);data+='|';data+=utf8(notice);data+='|';
  const FirePlan& points=view.active?strike.plan:draft;
  put(points.count);put(points.limit());put(cfg.exitKey);put(cfg.confirmKey);
  if(!view.active||cfg.ShowTargetMarker)
   for(int i=0;i<points.count;i++)project(points.slots[i].pos);
  if(!(ticket::token&&sortie.menu)&&(sortie.menu||sortie.air()||director.live))cinematicPacket(data,t,put,project);
  return data;
 }
 bool paint(double t,int w,int h,bool valid,V target,bool test,const wstring& notice){
  if(!connect(t))return false;
  const auto& data=packet(t,w,h,valid,target,test,notice);
  if(changed(t,data))api->InteropCall(handle,"wfsFrame",data.c_str());
  return true;
 }
} prisma;
