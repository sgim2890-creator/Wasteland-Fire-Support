#pragma once
namespace gunship {
struct Cluster {U id;V pos;int count;};
struct Radar41 {
 using Contact=RavenState::Contact;
 struct Tile {int x{},y{};U form{},cursor{};double due{},full{};U size{};vector<Contact> list,building;};
 array<Tile,961> tiles{};
 vector<Cluster> groups;
 U next{},todo{};double publish{},cycle{};
 bool ready{};int count{};
 void clear(){
  for(auto& cell:tiles){cell.list.clear();cell.building.clear();cell.cursor=0;cell.form=0;cell.due=0;}
  groups.clear();next=todo=0;publish=cycle=0;ready=false;count=0;
 }
 static bool alive(P a,P p,ReadRegions& region){
  if(!a||a==p||!region.has(a,0x1b)||mem<BYTE>(a,0x1a)!=0x41||!region.has(a,0x2d4))return false;
  return mem<U>(a,0x14)&&mem<P>(a,0xf0)&&!((mem<U>(a,0x130)>>17)&15)&&finiteVec(mem<V>(a,0xd0));
 }
 void retire(U id){
  if(!id)return;
  auto drop=[&](auto& list){erase_if(list,[&](auto& a){return a.id==id;});};
  drop(raven.contacts);for(auto& cell:tiles)if(cell.form){drop(cell.list);drop(cell.building);}
  if(nav.target==id)nav.moving=false;
  publish=0;
 }
 void visibility(const Contact& item){
  for(auto& tile:tiles)if(tile.form){
   for(auto& a:tile.list)if(a.id==item.id){a.visible=item.visible;return;}
  }
 }
 void group(){
  groups.clear();
  for(auto& a:raven.contacts){
   if(a.kind!=1)continue;
   auto it=find_if(groups.begin(),groups.end(),[&](auto& b){return horizontal(b.pos,a.pos)<cfg.UnitsPerMeter*22;});
   if(it==groups.end()){if(groups.size()<128)groups.push_back({a.id,a.pos,1});}
   else {it->pos=mixV(it->pos,a.pos,1.f/++it->count);it->id=min(a.id,it->id);}
  }
  sort(groups.begin(),groups.end(),[](auto& a,auto& b){return a.id<b.id;});
 }
 bool current(U id,P p){
  auto it=find_if(raven.contacts.begin(),raven.contacts.end(),[&](auto& a){return a.id==id;});
  if(it==raven.contacts.end())return false;
  Grid grid;P cell=grid.find(it->pos,own.world);
  if(!cell)return false;
  auto refs=mem<Array>(cell,0x70);
  if(!refs.sane()||!grid.regions.has(P(refs.data),sizeof(P)*refs.size))return false;
  if(it->slot>=refs.size)return false;
  P a=refs.data[it->slot];
  return alive(a,p,grid.regions)&&mem<U>(a,0x14)==id&&hostile(a,p);
 }
 void advance(P p,double t){
  if(groups.empty())return;
  auto start=upper_bound(groups.begin(),groups.end(),nav.cursor,[](U id,const Cluster& g){return id<g.id;});
  for(size_t j=0;j<groups.size();j++){
   auto& b=groups[(size_t(start-groups.begin())+j)%groups.size()];
   if(meters(b.pos)>gs.Range||!current(b.id,p))continue;
   V goal=b.pos;goal.z-=1.85f*cfg.UnitsPerMeter;nav.cursor=b.id;nav.travel(goal,b.id,t);break;
  }
 }
 void sample(P p,double t){
  if(ready&&!todo&&t<cycle&&t<publish)return;
  Grid grid;
  if(!grid.n){clear();raven.contacts.clear();raven.enemies=0;if(nav.target)nav.moving=false;return;}
  if(t>=cycle&&!todo){todo=grid.n;next=0;cycle=t+.15;}
  int budget=1100;
  for(int n=0;n<5&&todo&&budget>0;n++){
   if(next>=grid.n){todo=0;break;}
   U idx=next++;--todo;auto& tile=tiles[idx];P cell=grid.at(idx);
   auto invalidate=[&](){tile.form=tile.cursor=tile.size=0;tile.full=0;tile.list.clear();tile.building.clear();};
   if(!exterior(cell)||mem<P>(cell,0xc8)!=own.world){invalidate();continue;}
   auto xy=mem<P>(cell,0x50);
   if(!grid.regions.has(xy,8)){invalidate();continue;}
   int x=mem<int>(xy),y=mem<int>(xy,4);U form=mem<U>(cell,0x14);
   if(tile.x!=x||tile.y!=y||tile.form!=form){invalidate();tile.x=x;tile.y=y;tile.form=form;tile.due=0;}
   V middle{float(x)*4096+2048,float(y)*4096+2048,obs.anchor.z};
   if(horizontal(middle,obs.anchor)>gs.Distance*cfg.UnitsPerMeter+2897){invalidate();continue;}
   if(t<tile.due)continue;
   auto refs=mem<Array>(cell,0x70);
   if(!refs.sane()||!refs.size||!grid.regions.has(P(refs.data),refs.size*sizeof(P))){invalidate();continue;}
   // Only indices survive between scans. Check both index and form before using a position.
   bool nearFocus=horizontal(middle,raven.focus)<100*cfg.UnitsPerMeter;
   if(!tile.cursor&&tile.size==refs.size&&t<tile.full&&tile.list.size()<=size_t(budget)){
    bool clean=true;
    for(auto& rec:tile.list){
     --budget;
     P a=rec.slot<refs.size?refs.data[rec.slot]:0;
     if(!alive(a,p,grid.regions)||mem<U>(a,0x14)!=rec.id){clean=false;break;}
     V pos=mem<V>(a,0xd0);pos.z+=1.85f*cfg.UnitsPerMeter;
     if(meters(pos)>gs.Distance){clean=false;break;}
     rec.prior=rec.pos;rec.pos=pos;rec.span=t-rec.updated;rec.updated=t;
    }
    if(clean){tile.due=t+(nearFocus?.12:.28);continue;}
    tile.full=0;
   }
   if(tile.cursor>=refs.size){tile.cursor=0;tile.building.clear();}
   U stop=min(refs.size,tile.cursor+U(budget));budget-=int(stop-tile.cursor);
   for(;tile.cursor<stop;tile.cursor++){
    P a=refs.data[tile.cursor];if(!alive(a,p,grid.regions))continue;
    V pos=mem<V>(a,0xd0);if(meters(pos)>gs.Distance)continue;
    int kind=(mem<U>(a,0x2d0)&(1u<<26))?2:hostile(a,p)?1:0;
    pos.z+=1.85f*cfg.UnitsPerMeter;
    U id=mem<U>(a,0x14);
    Contact c{pos,kind,!gs.Occlusion,id,pos,t,0,tile.cursor};
    auto prev=find_if(tile.list.begin(),tile.list.end(),[&](auto& old){return old.id==id;});
    if(prev!=tile.list.end()&&prev->kind==kind&&dist(prev->pos,pos)<15*cfg.UnitsPerMeter){
     c.prior=prev->pos;c.span=t-prev->updated;c.visible=prev->visible;
    }
    tile.building.push_back(c);
   }
   if(tile.cursor<refs.size){--next;++todo;break;}
   tile.cursor=0;tile.list.swap(tile.building);tile.building.clear();
   tile.size=refs.size;tile.full=t+(nearFocus?.40:.56);
   tile.due=t+(nearFocus?.12:.28);
  }
  if(!todo)ready=true;
  if(t<publish)return;
  publish=t+.095;
  auto& r=raven;r.contacts.clear();r.enemies=0;count=0;
  for(U i=0;i<grid.n;i++){
   auto& tile=tiles[i];if(!tile.form)continue;
   P c=grid.at(i);
   if(!exterior(c)||mem<P>(c,0xc8)!=own.world||mem<U>(c,0x14)!=tile.form)continue;
   ++count;
   for(auto& item:tile.list)if(t-item.updated<.85)r.contacts.push_back(item);
  }
  sort(r.contacts.begin(),r.contacts.end(),[](auto& a,auto& b){return a.id<b.id;});
  r.contacts.erase(unique(r.contacts.begin(),r.contacts.end(),[](auto& a,auto& b){return a.id==b.id;}),r.contacts.end());
  for(auto& a:r.contacts)if(a.kind==1)++r.enemies;
  group();
  if(nav.moving&&nav.target&&!current(nav.target,p))nav.moving=false;
  if(stats41::enabled){stats41::cells=count;stats41::actors=int(r.contacts.size());stats41::enemies=r.enemies;}
 }
} radar41;
inline V display(const RavenState::Contact& a,double t){
 if(a.span<=0||a.span>.6)return a.pos;
 return a.pos+bounded((a.pos-a.prior)*float(clamp((t-a.updated)/a.span,0.,.75)),{},cfg.UnitsPerMeter*1.6f);
}
}
