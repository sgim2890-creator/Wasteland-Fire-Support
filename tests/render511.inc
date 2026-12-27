{
 using R511=terminal::Render511;
 R511 test511{};
 test511.down=true;testKeys[cfg.RequestKey]=true;CHECK(!test511.cancel());
 testKeys[cfg.RequestKey]=false;CHECK(!test511.cancel());
 testKeys[cfg.RequestKey]=true;CHECK(test511.cancel());testKeys[cfg.RequestKey]=false;
 alignas(16) BYTE graph511[3][0x150]{};
 P table511[64]{},from511=P(graph511[0]),to511=P(graph511[1]),mesh511=P(graph511[2]);
 for(auto& row511:graph511)mem<P>(P(row511))=P(table511);
 table511[1]=P(+[](P){abort();});
 table511[3]=P(+[](P v)->P{return v;});
 table511[0x3c]=P(+[](P parent511,P child511,P* out511){
  if(mem<P>(child511,0x28)==parent511){mem<P>(child511,0x28)=0;*out511=child511;}
 });
 table511[0x3a]=P(+[](P parent511,P child511,bool){
  if(!mem<U>(parent511,0x120)){mem<P>(child511,0x28)=parent511;++mem<U>(child511,8);}
 });
 mem<P>(mesh511,0x28)=from511;mem<U>(mesh511,8)=1;
 terminal::Arm::Native pose511{};pose511.p.x=6;pose511.scale=1;
 for(int j511=0;j511<32;++j511){
  CHECK(R511::move(mesh511,from511,to511,pose511));
  CHECK(mem<P>(mesh511,0x28)==to511&&mem<U>(mesh511,8)==1);
  CHECK(!R511::move(mesh511,from511,to511,pose511));
  CHECK(R511::move(mesh511,to511,from511,{}));
  CHECK(mem<U>(mesh511,8)==1);
 }
 mem<U>(to511,0x120)=1;
 CHECK(!R511::move(mesh511,from511,to511,pose511));
 CHECK(mem<P>(mesh511,0x28)==from511&&mem<U>(mesh511,8)==1&&mem<terminal::Arm::Native>(mesh511,0x30).p.x==0);
 R511::visible(mesh511,false);CHECK(R511::hidden(mesh511)==0);
 R511::visible(mesh511,true);CHECK(R511::hidden(mesh511)==-1);
 {
  terminal::Session free519;
  table511[0x3d]=P(+[](P h,P n){if(mem<P>(n,0x28)==h){mem<P>(n,0x28)=0;--mem<U>(n,8);}});
  mem<U>(to511,0x120)=0;
  alignas(16) BYTE visualCell[0x100]{},visualRef[0x110]{},visualBase[0x40]{},visualLoaded[0x20]{},global519[64]{};
  P reference=P(visualRef);
  free519.cell=P(visualCell);free519.link.slots[3]=P(global519);free519.link.value(3)=134.0f;
  free519.link.form=0xfe000800;
  mem<Array>(P(visualCell),0x70)={&reference,1,0,1,0};
  mem<BYTE>(reference,0x1a)=0x40;mem<U>(reference,0x14)=0xff000086;
  mem<P>(reference,0xe0)=P(visualBase);mem<P>(reference,0xf0)=P(visualLoaded);
  mem<P>(P(visualLoaded),8)=from511;
  CHECK(!free519.source519());
  mem<U>(P(visualBase),0x14)=free519.link.form;
  CHECK(free519.source519()==from511);
  free519.link.value(3)=135.f;CHECK(!free519.source519());
  for(int k519=0;k519<32;k519++){
   mem<P>(mesh511,0x28)=from511;mem<U>(mesh511,8)=3;
   free519.deleter519=table511[1];free519.held519=mesh511;free519.render.hand=to511;free519.render.source=from511;
   free519.render.mountGrip(mesh511,to511);
   CHECK(free519.render.moved&&mem<P>(mesh511,0x28)==to511);
   free519.detach519();free519.detach519();
   CHECK(mem<U>(mesh511,8)==1&&!mem<P>(mesh511,0x28));
  }
  puts("PASS 519 mock ACTI lookup, stale ID rejection, grip mount and double detach x32");
 }
 puts("PASS Render511 simulated scene ownership, 32 cycles, rejected attach rollback, visibility and H edge");
}

