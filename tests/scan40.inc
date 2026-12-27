void scanBaseline(P p,double t){
 auto& r=raven;if(t<r.nextScan)return;
 r.nextScan=t+.3;r.contacts.clear();r.visibility=0;r.enemies=0;
 Grid grid;
 for(U i=0;i<grid.n;i++){
  P c=grid.at(i);if(!exterior(c)||mem<P>(c,0xc8)!=own.world)continue;
  auto refs=mem<Array>(c,0x70);
  if(!refs.sane()||!refs.size||!grid.regions.has(P(refs.data),refs.size*sizeof(P)))continue;
  for(U j=0;j<refs.size;++j){
   P a=refs.data[j];if(a==p||!grid.regions.has(a,0x1b)||mem<BYTE>(a,0x1a)!=0x41||!grid.regions.has(a,0x2d4))continue;
   V pos=mem<V>(a,0xd0);
   if(!mem<P>(a,0xf0)||!finiteVec(pos)||dist(pos,r.focus)>gs.Distance*cfg.UnitsPerMeter||((mem<U>(a,0x130)>>17)&15))continue;
   int kind=(mem<U>(a,0x2d0)&(1u<<26))?2:hostile(a,p)?1:0;
   if(kind==1)++r.enemies;
   pos.z+=1.85f*cfg.UnitsPerMeter;
   r.contacts.push_back({pos,kind,!gs.Occlusion});
  }
 }
 sort(r.contacts.begin(),r.contacts.end(),[&](auto& a,auto& b){return dist(a.pos,r.focus)<dist(b.pos,r.focus);});
}
