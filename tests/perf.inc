// Compile this same fixture in both Release builds. No live game calls or audio output.
if(benchmarkMode){
 using Clock=std::chrono::steady_clock;
 // Use the same allowed CPU for both short-lived measurement processes.
 // No affinity changes are made by the plugin or by normal regression checks.
 DWORD_PTR allowed{},systemMask{};
 CHECK(GetProcessAffinityMask(GetCurrentProcess(),&allowed,&systemMask)&&allowed);
 DWORD_PTR cpu=allowed&(~allowed+1);
 auto originalMask=SetThreadAffinityMask(GetCurrentThread(),cpu);
 CHECK(originalMask);
 printf("Benchmark CPU mask=%llu\n",static_cast<unsigned long long>(cpu));
 auto measure=[](const char* label,int count,auto op,int repetitions=1){
  std::vector<double> values;
  values.reserve(count);
  for(int i=-8;i<count;++i){
   auto start=Clock::now();
   for(int cycle=0;cycle<repetitions;++cycle)op();
   double elapsed=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
   if(i>=0)values.push_back(elapsed/repetitions);
  }
  std::sort(values.begin(),values.end());
  printf("METRIC %s %d %.3f %.3f\n",label,count,values[count/2],values[(count*95)/100]);
 };
 cfg.BypassKillRequirement=cfg.BypassCooldown=cfg.UnlimitedSupport=true;
 cfg.ShowNotifications=true;cfg.Overlay=1;cfg.HUD=0;
 cfg.Mouse=0;cfg.Voice=0;cfg.Diagnostics=0;cfg.VerboseLogging=false;
 // Earlier eligibility tests deliberately queue a denial. An idle sample
 // must not include a deferred voice or HUD request.
 radio.clear();hud.until=0;noticeQueued=false;announced=true;
 CHECK(phase==Phase::Idle&&!own.active&&!pending.p&&!radio.busyVoice()&&!strike.active);
 wchar_t file[MAX_PATH]{};
 CHECK(GetTempFileNameW(L".",L"wfb",0,file));wcscpy_s(logPath,file);
 tick();
 measure("idle_1000",41,[&](){for(int i=0;i<1000;++i){testOffset+=.016;tick();}},100);
 bool ok=true;
 measure("request_cancel",181,[&](){
  tap(cfg.RequestKey);ok&=own.active;tap('Y');ok&=!own.active&&!own.locked&&!own.cam&&phase==Phase::Idle;
 });
 CHECK(ok);
 tap(cfg.RequestKey);CHECK(own.active);
 obs.begin=now()-2;basis(root,cfg.angle);tick();mem<V>(root,0xa0)=obs.eye;tick();
 CHECK(phase==Phase::Targeting&&valid);
 measure("aim_120",81,[&](){
  obs.begin=now()-2;
  for(int i=0;i<120;++i){testOffset+=.016;mem<V>(root,0xa0).x=obs.eye.x+i*.5f;tick();}
 });
 CHECK(valid&&own.active);
 mem<float>(c,0x168)=80.f;
 float sx{},sy{};CHECK(Lens(root).project(mark,2560,1080,80.f,sx,sy));
 for(int i=0;i<8;++i)CHECK(draft.add(mark,obs.eye.z));
 size_t bytes=0;
 measure("hud_120",101,[&](){
  for(int i=0;i<120;++i){
   const auto& data=prisma.packet(now()+double(i)/60,2560,1080,true,mark,false,L"");
   bytes+=data.size();
  }
 });
 measure("moving_hud_120",101,[&](){
  for(int i=0;i<120;++i){
   mem<V>(root,0xa0).x=obs.eye.x+i*4.f;
   const auto& data=prisma.packet(now()+double(i)/60,2560,1080,true,mark,false,L"");
   bytes+=data.size();
  }
 });
 CHECK(bytes>0);
 tap('Y');CHECK(!own.active);
 logPath[0]=0;CHECK(DeleteFileW(file));
 {
  // A large mod list with a global and an explosion at the end of each array.
  constexpr int count=4096;
  vector<array<P,8>> globals(count);
  vector<array<P,42>> forms(count);
  vector<P> globalSlots(count),formSlots(count);
  for(int i=0;i<count;i++){globalSlots[i]=P(globals[i].data());formSlots[i]=P(forms[i].data());}
  alignas(16) char name[]="WFS030_BatterySignal";
  const P signal=globalSlots.back(),blast=formSlots.back();
  mem<U>(signal,0x14)=0xfe001800;mem<BYTE>(signal,0x1a)=0x0b;mem<P>(signal,0x20)=P(name);
  mem<U>(blast,0x14)=0xfe001802;mem<BYTE>(blast,0x1a)=0x5a;
  mem<Array>(P(db),0x68+24*0x0b)={globalSlots.data(),count,0,count,0};
  mem<Array>(P(db),0x68+24*0x5a)={formSlots.data(),count,0,count,0};
  cfg.damage=350;
  measure("forms_16",61,[&](){for(int i=0;i<16;++i)ok&=explosion()==blast;});
  CHECK(ok&&mem<float>(blast,0x120)==350);
  swap(globalSlots.front(),globalSlots.back());swap(formSlots.front(),formSlots.back());
  CHECK(explosion()==blast);
  mem<U>(signal,0x14)=0;CHECK(!explosion());
  cfg.damage=200;
  mem<Array>(P(db),0x68+24*0x0b)={};
  mem<Array>(P(db),0x68+24*0x5a)={&obj,1,0,1,0};
 }
 cfg.Voice=1;cfg.radioVoice=true;cfg.RadioFilter=true;
 measure("voice_probe",201,[&](){
  float level=1;FILE* audio=radio.variant(Artillery_Fire,level);
  if(audio)fclose(audio);else ok=false;
 });
 CHECK(ok);
 measure("voice_play",151,[&](){radio.play(Artillery_Fire);ok&=!radio.pcm.empty();});
 CHECK(ok);
 CHECK(SetThreadAffinityMask(GetCurrentThread(),originalMask));
 printf("PASS benchmark hud_bytes=%zu\n",bytes);
 return 0;
}
