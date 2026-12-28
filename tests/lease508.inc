{
 // Synthetic engine memory and VM replies. Exercise the actual diagnostic state machine.
 auto savedOpt508=terminal::opt;
 bool oldPrisma508=cfg.prisma;
 cfg.prisma=false;terminal::opt.tests=true;terminal::opt.equipmentFree=false; // legacy synthetic fixture
 auto oldPending508=pending;
 auto oldActor508=player();
 auto oldFormList508=mem<Array>(P(db),0x68+24*11);
 auto oldWeapons508=mem<Array>(P(db),0x68+24*43);
 alignas(16) BYTE body508[0xc00]{},proc508[32]{},high508[0x300]{},stack508[40]{},weap508[0x400]{},slots508[5][64]{};
 P pa508=P(body508),ids508[5]{},form508=P(weap508);
 const char* globals508[]={"WFS507_Request","WFS507_Status","WFS507_Pulse","WFS507_Mode","WFS507_Replay"};
 for(U i=0;i<5;i++){
  ids508[i]=P(slots508[i]);mem<U>(ids508[i],0x14)=0xfe0c5805+i;
  mem<BYTE>(ids508[i],0x1a)=11;mem<P>(ids508[i],0x20)=P(globals508[i]);
 }
 mem<Array>(P(db),0x68+24*11)={ids508,5,0,5,0};
 mem<Array>(P(db),0x68+24*43)={&form508,1,0,1,0};
 mem<U>(form508,0x14)=0xfe0c5800;mem<BYTE>(form508,0x1a)=43;
 mem<P>(base+0x32dd370)=pa508;mem<P>(pa508,0xb8)=cell;mem<P>(pa508,0xb78)=root;
 mem<P>(pa508,0x300)=P(proc508);mem<P>(P(proc508),8)=P(high508);mem<P>(P(stack508))=form508;
 auto& items508=mem<Array>(P(high508),0x288);items508={reinterpret_cast<P*>(stack508),1,0,0,0};
 mem<U>(pa508,0x134)=2<<14;
 pending={pa508,c,mem<P>(c,0x28),cell,Mode::full,sessionId.load()};
 {
  terminal::opt.functionKeys=true;testKeys[VK_CONTROL]=true;
  int k509=0;
  for(int vk509:{VK_F1,VK_F2,VK_F3,VK_F4,VK_F6,VK_F7}){
   testKeys[vk509]=true;CHECK(terminal::probeKey()==++k509);CHECK(terminal::probeKey()==0);
   testKeys[vk509]=false;CHECK(terminal::probeKey()==0);
  }
  testKeys[VK_CONTROL]=false;
  alignas(16) BYTE list509[0x80]{},stack509[0x30]{},rifle509[0x400]{};
  P pair509[]{P(rifle509),P(stack509)};
  mem<P>(pa508,0xf8)=P(list509);mem<Array>(P(list509),0x58)={pair509,1,0,1,0};
  mem<U>(P(rifle509),0x14)=0xfe0c048f;mem<BYTE>(P(rifle509),0x1a)=43;
  mem<int>(P(stack509),0x20)=1;mem<WORD>(P(stack509),0x24)=1;
  items508.size=1;mem<P>(P(stack508))=P(rifle509);
  terminal::Session check509;double start509=now();check509.begin(pa508,c,start509,3);
  using Reply509=terminal::Result;
  CHECK(check509.update(pa508,start509+.01)==Reply509::Wait&&check509.before.form==0xfe0c048f);
  check509.link.value(1)=15;
  CHECK(check509.update(pa508,start509+.1)==Reply509::Wait&&check509.proof509);
  CHECK(int(check509.link.value(3))*65536+int(check509.link.value(4))-65536==int(0xfe0c048fu));
  check509.link.value(1)=16;
  CHECK(check509.update(pa508,start509+.2)==Reply509::Wait&&check509.link.value(3)==3&&check509.link.value(4)==0);
  mem<int>(P(stack509),0x20)=2;CHECK(check509.checkOriginal509(pa508)!=nullptr);
  mem<int>(P(stack509),0x20)=1;mem<WORD>(P(stack509),0x24)=0;CHECK(check509.checkOriginal509(pa508)!=nullptr);
  mem<P>(P(stack509),0x10)=P(stack509);CHECK(check509.checkOriginal509(pa508)!=nullptr&&readDepth509==0);
  check509.release();check509.link.value(1)=0;mem<P>(pa508,0xf8)=0;
  items508.size=0;mem<P>(P(stack508))=form508;
  puts("PASS 509 synthetic FE0C048F / zero count handshake, ID roundtrip, duplicate, unmarked, cyclic stack, lock balance, six key edges");
 }
 {
  // Native inventory and VM acknowledgement must agree. No WFS equip commands.
  alignas(16) BYTE records510[3][0x400]{},list510[0x80]{},stacks510[3][0x30]{};
  P pointers510[3]{},pairs510[6]{};
  mem<P>(pa508,0xf8)=P(list510);
  for(int i=0;i<3;i++){
   auto fid510=0xfe0c5800u+manual510::offsets[i];
   pointers510[i]=pairs510[i*2]=P(records510[i]);
   pairs510[i*2+1]=P(stacks510[i]);
   mem<U>(pointers510[i],0x14)=fid510;mem<BYTE>(pointers510[i],0x1a)=43;
   mem<int>(P(stacks510[i]),0x20)=1;
   CHECK(manual510::which(0xfe0c5800u,fid510)==i);
  }
  auto& arr510=mem<Array>(P(list510),0x58);arr510={pairs510,3,0,0,0};
  mem<Array>(P(db),0x68+24*43)={pointers510,3,0,3,0};
  manual510::Monitor mon510;
  double tm510=now();
  mon510.run(tm510,true,true);mon510.run(tm510+=1,true,true);CHECK(mon510.bound);
  for(int i=0;i<3;i++){
   mon510.run(tm510+=1,true,true);
   CHECK(mon510.channel.value(4)==float(510+i)&&mon510.channel.value(0)==0);
   ++arr510.size;mon510.channel.value(4)=521;
   mon510.run(tm510+=.3,true,true);
   CHECK(mon510.rows[i].before==0&&mon510.rows[i].after==1);
  }
  mon510.run(tm510+=4,true,true);for(auto& r510:mon510.rows)CHECK(r510.delayed&&r510.last==1);
  mon510.reset();
  for(int n=0;n<6;n++){mon510.run(tm510+=1,true,true);CHECK(mem<float>(ids508[4],0x30)==0);}
  CHECK(mon510.cursor==3);
  items508.size=1;mem<P>(P(stack508))=pointers510[2];auto mask510=flags[0];
  mon510.run(tm510+=1,true,true);CHECK(mon510.combat.locked&&(flags[0]&0x40)==0);
  items508.size=0;mon510.run(tm510+=1,true,true);
  CHECK(!mon510.combat.locked&&flags[0]==mask510);
  mem<P>(P(stack508))=form508;mem<P>(pa508,0xf8)=0;
  mem<Array>(P(db),0x68+24*43)={&form508,1,0,1,0};
  puts("PASS 510 synthetic manual grant x3, delayed count, reload dedup, manual equip and combat mask release");
 }
 for(int n508=0;n508<32;++n508){
  terminal::Session trial508;double at508=now();auto prevFlags508=flags[0];
  trial508.begin(pa508,c,at508,1);CHECK(!trial508.problem&&trial508.found);
  auto tick508=[&](double dt508){return trial508.update(pa508,at508+dt508);};
  using R508=terminal::Result;
  CHECK(tick508(.03)==R508::Wait&&trial508.link.sent&&trial508.input.locked);
  auto& status508=trial508.link.value(1);
  CHECK(trial508.link.value(3)==1&&trial508.link.value(0)>0);
  if(n508%2){
   status508=-14;CHECK(tick508(.1)==R508::Cancel&&!trial508.equipped);
   trial508.finish(trial508.problem,false);
  }else{
   status508=10;CHECK(tick508(.1)==R508::Wait&&trial508.inventory&&!trial508.dispatch);
   status508=11;CHECK(tick508(.2)==R508::Wait&&trial508.dispatch&&!trial508.equipped);
   items508.size=1;status508=13;
   CHECK(tick508(.3)==R508::Wait&&trial508.equipped);
   CHECK(tick508(60.)==R508::Wait&&!trial508.animRequest&&!trial508.events&&!trial508.cameraOK);
   trial508.toggleOff=true;CHECK(tick508(60.1)==R508::Wait);
  }
  CHECK(!trial508.link.sent&&trial508.restoring&&trial508.link.value(0)==0);
  items508.size=0;status508=0;
  if(n508%2){auto copy508=pending;pending={};trial508.poll(now()+1);pending=copy508;}
  else CHECK(tick508(60.3)==R508::TestDone);
  CHECK(!trial508.busy()&&prevFlags508==flags[0]);
 }
 {
  terminal::Session v519;
  terminal::opt.equipmentFree=true;
  v519.begin(pa508,c,now(),3);
  CHECK(v519.problem&&!v519.link.sent); // refuse the previous equip-test route
  const char* keys519[]={"WFS519_Request","WFS519_Status","WFS519_Pulse","WFS519_Mode","WFS519_Replay"};
  for(int i=0;i<5;i++)mem<P>(ids508[i],0x20)=P(keys519[i]);
  mem<Array>(P(db),0x68+24*43)={}; // no WEAP table
  CHECK(v519.link.bind(true));
  {
   alignas(16) BYTE carrier[256]{},loadedData[16]{},actBase[40]{};
   P ref3=P(carrier),out3{};U id3=0xff002345;
   mem<BYTE>(ref3,0x1a)=0x40;mem<U>(ref3,0x14)=id3;
   mem<P>(ref3,0xe0)=P(actBase);mem<U>(P(actBase),0x14)=v519.link.form;
   CHECK(v519.carrierRoot(0,id3,out3)==1);
   CHECK(v519.carrierRoot(ref3,id3+1,out3)==2);
   CHECK(v519.carrierRoot(ref3,id3,out3)==4);
   mem<P>(ref3,0xf0)=P(loadedData);
   CHECK(v519.carrierRoot(ref3,id3,out3)==5);
   mem<P>(P(loadedData),8)=root;
   CHECK(!v519.carrierRoot(ref3,id3,out3)&&out3==root);
   alignas(16) P fakeNode3[40]{},slots3[64]{};
   fakeNode3[0]=P(slots3);slots3[3]=P(mockSceneNode3);
   mem<P>(P(loadedData),8)=P(fakeNode3);
   leasedCarrier3=ref3;v519.link.value(3)=float(id3&0xffffffu);
   auto oldCell3=v519.cell;v519.cell=0;
   CHECK(v519.source519()==P(fakeNode3));
   v519.link.value(3)+=1;CHECK(!v519.source519());
   v519.cell=oldCell3;leasedCarrier3=0;v519.link.value(3)=0;
   mem<U>(P(actBase),0x14)++;
   CHECK(v519.carrierRoot(ref3,id3,out3)==3&&!out3);
   puts("PASS PDA-R3 leased carrier outside player list, exact ID/base, unloaded and missing 3D");
  }
  items508.size=1;mem<P>(P(stack508))=form508;
  mem<P>(P(stack508),8)=P(stack508);
  CHECK(v519.before.read(pa508));
  terminal::Equipped507 same519a{},replaced519{};
  CHECK(v519.same519(same519a));
  mem<P>(P(stack508),8)=0;
  CHECK(!v519.same519(replaced519));
  items508.size=0;
  {
   alignas(16) BYTE pair[80]{},otherWeapon[0x400]{};
   P second=P(otherWeapon);mem<U>(second,0x14)=0xfe0c5901;mem<BYTE>(second,0x1a)=43;
   mem<P>(P(pair))=form508;mem<P>(P(pair),40)=second;
   items508={reinterpret_cast<P*>(pair),2,0,2,0};
   terminal::Equipped507 guard{};
   CHECK(!guard.read(pa508)&&!strcmp(guard.fault,"multiple_weapons"));
   CHECK(v519.before.read(pa508,true)&&v519.before.count==2);
   CHECK(v519.same519(guard));
   std::swap(mem<P>(P(pair)),mem<P>(P(pair),40));
   CHECK(v519.same519(guard));
   mem<P>(P(pair),8)=P(otherWeapon);
   CHECK(!v519.same519(guard));
   mem<P>(P(pair),8)=0;items508.size=1;CHECK(!v519.same519(guard));
   items508={reinterpret_cast<P*>(stack508),1,0,0,0};
   puts("PASS PDA-R2 multi-WEAP visual gate, reorder, replacement, removal and strict inventory guard");
  }
  puts("PASS 519 visual-only globals without WEAP, no diagnostic equip, changed instance rejected");
 }
 mem<P>(base+0x32dd370)=oldActor508;pending=oldPending508;
 mem<Array>(P(db),0x68+24*11)=oldFormList508;mem<Array>(P(db),0x68+24*43)=oldWeapons508;
 cfg.prisma=oldPrisma508;terminal::opt=savedOpt508;
 puts("PASS synthetic 508 actual Session / 16 equip-only holds at +60s, 16 rejected stacks, input restore, zero handoff");
}

