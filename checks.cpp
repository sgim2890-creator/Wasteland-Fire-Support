#include <chrono>
#define WFS_TEST
#include "plugin.cpp"
alignas(16) BYTE image[0x3400000]{},camBuf[512]{},managerBuf[512]{},cellBuf[256]{},freeBuf[128]{};
alignas(16) BYTE originalBuf[128]{},rootBuf[0x140]{};
P wrapper[1],flags[1],oldState=P(originalBuf),vt[17]{};
U layerData[2]{0,2};
bool rejectInput{};
int released{};
void forceMove(P m,U mask,bool set){auto& f=mem<U>(m,0x120);if(set)f|=mask;else f&=~mask;}
void forceOther(P m,U mask,bool set){auto& f=mem<U>(m,0x124);if(set)f|=mask;else f&=~mask;}
void toggle(P c,bool){
 bool leaving=mem<P>(c,0x28)==P(freeBuf);
 mem<P>(c,0x28)=leaving?oldState:P(freeBuf);
 mem<BYTE>(P(freeBuf),0x24)=!leaving;
 if(leaving)mem<P>(P(managerBuf),0x120)=0;
 else forceMove(P(managerBuf),3,true);
}
void stateChange(P c,P state){mem<P>(c,0x28)=state;}
bool setEvents(P m,U,U mask,bool enable,int){
 if(!rejectInput){
  if(enable)flags[0]|=mask;else flags[0]&=~P(mask);
  mem<U>(m,0x118)=U(flags[0]);
 }
 return true;
}
bool setOther(P m,U,U mask,bool enable,int){
 if(!rejectInput){
  if(enable)flags[0]|=P(mask)<<32;else flags[0]&=~(P(mask)<<32);
  mem<U>(m,0x11c)=U(flags[0]>>32);
 }
 return true;
}
bool newLayer(P,P* result,const char*){*result=P(layerData);return true;}
U releaseLayer(P){++released;return 1;}
float setterGain=1;
void timeChange(P timer,float value,bool){if(timer)value*=setterGain;mem<float>(base+0x2f4ba38)=mem<float>(base+0x2f4ba3c)=value;}
int nativeCount{},fired{},cosmetic{},rocketMoves{};
void positionRocket(P ref,V* pos){mem<V>(ref,0xd0)=*pos;}
void refreshRocket(P,bool warp){if(warp)++rocketMoves;}
bool shellCell(P tes,P cell,bool flag){return tes==ptr(0x32dd158)&&cell==P(cellBuf)&&!flag;}
P createShell(ExplosionSpawn* a){
 alignas(16) static BYTE fake[0x5b0]{};
 if(!a->attacker&&a->form==explosion(false,true)&&a->cell==P(cellBuf)&&!a->source&&a->scale==cfg.CannonScale){
  ++cosmetic;return P(fake);
 }
 if(!a->attacker||a->attacker!=player()||a->cell!=P(cellBuf)||(a->form!=explosion()&&a->form!=explosion(true))||
    a->scale!=1||a->source||!finiteVec(a->position)||excludedUntil.load()<now())return 0;
 ++fired;return P(fake);
}
void rotation(P,float* q){q[0]=.70710678f;q[1]=-.70710678f;q[2]=q[3]=0;}
void updateCamera(P self,P){mem<V>(self,0x28)={1,2,3};}


void notification(const char* text,const char* sound,bool throttle,bool warning){
 if(text&&strstr(text,"WFS")&&!sound&&!throttle&&!warning)++nativeCount;
}
U surface=13,alternate{},picks{},below{};
void noop(BYTE*){}
void setRay(BYTE*,V*,V*){}
P pick(P,BYTE* data){++picks;mem<U>(P(data),0xac)=below&&picks>=4?below:alternate&&mem<U>(P(data),12)==42?alternate:surface;return 1;}
bool hasHit(BYTE* data){return mem<U>(P(data),0xac)!=0;}
float fraction(BYTE*){return 0.5f;}
bool hostileTestTarget{};
void mockRefresh(P n,void*){mem<terminal::Arm::Native>(n,0x70)=mem<terminal::Arm::Native>(n,0x30);}
bool neutral(P,P){return hostileTestTarget;}
int readDepth509{};
void mockRead509(P){++readDepth509;}
void mockUnlock509(P){--readDepth509;}
P simKey508(P* dest,const char* name){return *dest=P(name);}
bool simNoMenu508(P,P){return false;}
bool simNoArmor508(P){return false;}
P leasedCarrier3{};
P lookupCarrier3(U id3){return leasedCarrier3&&mem<U>(leasedCarrier3,0x14)==id3?leasedCarrier3:0;}
P mockSceneNode3(P node3){return node3;}
__declspec(noinline) P simulated(P r){

 switch(r){
 case 0x311b80:return P(lookupCarrier3);
 case 0x1659400:return P(mockRead509);
 case 0x16596d0:return P(mockUnlock509);
 case 0x167c1e0:return P(simKey508);
 case 0x1a80320:return P(simNoMenu508);
 case 0x9893f0:return P(simNoArmor508);
 case 0x16c8570:return P(mockRefresh);
 case 0xc7bba0:return P(neutral);
 case 0x1668e20:return P(forceMove);
 case 0x1668f20:return P(forceOther);
 case 0x2cfd20:return P(shellCell);
 case 0x513db0:return P(positionRocket);
 case 0x4f4640:return P(refreshRocket);
 case 0xe25970:return P(createShell);
 case 0x10223d0:return P(updateCamera);
 case 0xa37270:return P(notification);
 case 0xcbbb40:case 0xc1e820:return P(noop);
 case 0xe23850:return P(setRay);
 case 0x4cab60:return P(pick);
 case 0x1878c50:return P(hasHit);
 case 0x1878c70:return P(fraction);
 case 0x1027920:return P(toggle);
 case 0x827dd0:return P(stateChange);
 case 0x166a7b0:return P(setOther);
 case 0x166a620:return P(setEvents);
 case 0x16688c0:return P(newLayer);
 case 0x166ad20:return P(releaseLayer);
 case 0x165bae0:return P(timeChange);
 default:fprintf(stderr,"missing simulated RVA %llx\n",r);abort();
 }
}
bool rayTest(){
 alignas(16) BYTE tes[64]{},grid[64]{};
 int coord[]{-1,0};P cell=P(cellBuf);
 mem<P>(base+0x32dd158)=P(tes);mem<P>(P(tes),0x18)=P(grid);
 mem<U>(P(grid),0x10)=1;mem<P>(P(grid),0x18)=P(&cell);mem<P>(cell,0x50)=P(coord);
 V target{},eye{-2,100,7000};
 if(!trace(eye,1,target)||target.z!=-3500||trace(eye,2,target))return false;
 surface=1;if(!trace(eye,1,target))return false;
 for(U layer:{2,3,9,10,13,17,26,29,55}){
  surface=layer;picks=0;if(!trace(eye,1,target)||picks!=1)return false;
 }
 for(U layer:{0,8,22,30}){
  surface=layer;alternate=17;picks=0;
  if(!trace(eye,1,target)||lastLayer!=17||picks!=2)return false;
 }
 alternate=0;
 for(U layer:{8,11,22,30}){
  surface=layer;below=17;picks=0;
  if(!trace(eye,1,target)||lastLayer!=17||firstLayer!=int(layer)||picks!=4)return false;
 }
 below=0;surface=22;if(trace(eye,1,target))return false;
 surface=11;if(trace(eye,1,target))return false;
 surface=0;if(trace(eye,1,target))return false;
 surface=17;mem<BYTE>(cell,0x44)=4;
 return !trace(eye,1,target);
}
bool recovery(){
 base=P(image);
 P c=P(camBuf),m=P(managerBuf),parent=P(cellBuf);
 mem<P>(base+0x30e6e58)=c;mem<P>(base+0x30e88b0)=m;
 mem<P>(c,0x28)=mem<P>(c,0xe0)=oldState;
 mem<P>(c,0x20)=P(rootBuf);
 vt[12]=P(noop);
 for(P s:{oldState,P(freeBuf)}){mem<P>(s)=P(vt);mem<P>(s,0x18)=c;}
 mem<P>(c,0xf8)=P(freeBuf);mem<U>(P(freeBuf),0x20)=3;
 mem<BYTE>(parent,0x44)=8;mem<P>(parent,0xd0)=mem<P>(parent,0xc8)=1;
 mem<Array>(m,0x148)={wrapper,1,0,1,0};wrapper[0]=P(layerData);
 mem<Array>(m,0x130)={flags,1,0,1,0};flags[0]=0x05bf0000ffffULL;
 mem<U>(m,0x118)=0xffff;
 auto& speed=mem<float>(base+0x2f4ba38);
 timeChange(0,1,true);
 if(!own.take(c,parent)||speed!=.1f||mem<P>(c,0x28)!=P(freeBuf)||flags[0]&1)return false;
 own.restore();own.restore();
 if(speed!=1||mem<P>(c,0x28)!=oldState||flags[0]!=0x05bf0000ffffULL||released!=1)return false;
 rejectInput=true;
 if(own.take(c,parent))return false;
 own.restore();rejectInput=false;
 if(mem<P>(c,0x28)!=oldState||speed!=1||own.locked||released!=2)return false;
 if(!own.take(c,parent))return false;
 timeChange(0,.45f,true);mem<P>(c,0x28)=7890;mem<P>(P(managerBuf),0x120)=0;
 own.restore();
 return speed==.45f&&mem<P>(c,0x28)==7890&&flags[0]==0x05bf0000ffffULL&&released==3;
}
bool isolation(){
 P c=P(camBuf),m=P(managerBuf),parent=P(cellBuf);
 mem<P>(c,0x28)=oldState;
 timeChange(0,1,true);
 Config savedCfg=cfg;cfg.Diagnostics=1;
 for(int i=0;i<8;i++){
  cfg.Camera=i&1;cfg.TimeScale=(i>>1)&1;cfg.InputBlock=(i>>2)&1;
  int before=released;
  if(!own.take(c,parent))return false;
  if(own.cam!=(cfg.Camera?c:0)||own.slow!=bool(cfg.TimeScale)||own.locked!=bool(cfg.InputBlock))return false;
  if(mem<float>(base+0x2f4ba38)!=(cfg.TimeScale?cfg.Slow:1.f))return false;
  if(mem<P>(c,0x28)!=(cfg.Camera?P(freeBuf):oldState))return false;
  own.restore();
  if(released!=before+cfg.InputBlock||own.active||own.layer||own.cam||own.slow||own.locked)return false;
 }
 mem<P>(P(freeBuf),0x18)=0;
 if(own.take(c,parent))return false;
 mem<P>(P(freeBuf),0x18)=c;
 mem<BYTE>(m,0x178)=1;
 if(own.take(c,parent))return false;
 mem<BYTE>(m,0x178)=0;
 cfg.HUD=cfg.Voice=cfg.Mouse=0;
 radio.add(Request);hud.paint(1,false,{},true);keys.begin();
 if(!radio.queue.empty()||hud.hwnd||keys.mouse)return false;
 cfg=savedCfg;return true;
}
#define CHECK(x) if(!(x)){printf("failed line %d\n",__LINE__);return 1;}
void basis(P node,float degrees){
 float a=degrees*rad;
 mem<V>(node,0x70)={1,0,0};
 mem<V>(node,0x80)={0,cosf(a),-sinf(a)};
 mem<V>(node,0x90)={0,sinf(a),cosf(a)};
}
int opticsTests(){
 Config saved=cfg;P root=P(rootBuf);
 for(float h:{20.f,50.f,80.f,100.f})for(float a:{60.f,75.f,85.f,89.f}){
  cfg.angle=a;cfg.Altitude=h;
  obs.init({0,0,5},{0,0,120},0);
  float prev=0;
  for(int i=0;i<=100;i++){
   obs.move(cfg.Ascent*i/100.,0,0,false,0,0,0);
   CHECK(finiteVec(obs.eye)&&obs.eye.z>=prev);prev=obs.eye.z;
  }
  CHECK(fabs(prev-5-h*cfg.UnitsPerMeter)<.1f);
  basis(root,a);Lens l(root);CHECK(l.ok&&facesGround(l.forward)&&abs(l.pitch()+a)<.01);
  basis(root,-a);CHECK(!facesGround(Lens(root).forward));
 }
 cfg.hold95=true;obs.init({},{},0);CHECK(!obs.move(2,1,0,false,0,0,0));
 V v=obs.eye;CHECK(!obs.move(3,1,0,false,0,0,0)&&dist(obs.eye,v)==0);
 mem<float>(root,0x84)=NAN;CHECK(!Lens(root).ok);
 alignas(16) BYTE buf[0x1a0]{};
 P child=P(buf);mem<P>(root,0x128)=P(&child);
 mem<unsigned short>(root,0x130)=mem<unsigned short>(root,0x132)=1;
 mem<P>(child)=base+0x2685e80;
 mem<V>(child,0x70)={0,0,-1};mem<V>(child,0x80)={0,1,0};mem<V>(child,0x90)={1,0,0};
 mem<V>(child,0x150)={0,0,-1};mem<float>(child,0x170)=1;mem<float>(child,0x174)=30000;
 CHECK(Lens(root).ok&&Lens(root).forward.z==-1);
 mem<float>(child,0x120)=1;mem<float>(child,0x134)=1;
 Lens frozen(root);float sx{},sy{};
 CHECK(frozen.project({10,5,-100},1000,1000,80,sx,sy)&&abs(sx-550)<.01f&&abs(sy-475)<.01f);
 mem<float>(child,0x120)=2;
 CHECK(frozen.project({10,5,-100},1000,1000,80,sx,sy)&&abs(sx-550)<.01f);
 CHECK(Lens(root).project({10,5,-100},1000,1000,80,sx,sy)&&abs(sx-600)<.01f);
 mem<float>(child,0x120)=INFINITY;CHECK(!Lens(root).ok);
 mem<unsigned short>(root,0x132)=0;cfg=saved;basis(root,cfg.angle);
 puts("PASS 16 ascent/angle pairs, hold, nonfinite rejection and perspective basis");
 return 0;
}
#include "tests/scan40.inc"
bool benchmarkMode{};
int exerciseMission(){
 Config old=cfg;cfg.Enabled=true;cfg.VerboseLogging=false;
 cfg.Cinema=0;cfg.Mouse=cfg.HUD=cfg.Voice=0;
 cfg.Camera=cfg.InputBlock=cfg.TimeScale=cfg.Raycast=1;
 cfg.DryRun=cfg.Diagnostics=0;cfg.Radius=5;progress={};
 alignas(16) BYTE actor[0x160]{},ui[0x220]{},tes[64]{},grid[64]{},db[0x1000]{},form[0x150]{};
 P cell=P(cellBuf),p=P(actor),c=P(camBuf),root=P(rootBuf),obj=P(form);
 int coord[]{0,0};
 mem<P>(base+0x32dd370)=p;mem<P>(base+0x30e8930)=P(ui);
 mem<P>(base+0x32dd158)=P(tes);mem<P>(P(tes),0x18)=P(grid);
 mem<U>(P(grid),0x10)=1;mem<P>(P(grid),0x18)=P(&cell);
 mem<P>(cell,0x50)=P(coord);mem<BYTE>(cell,0x44)=8;
 mem<U>(p,0x14)=0x14;mem<BYTE>(p,0x1a)=0x41;mem<P>(p,0xb8)=cell;mem<P>(p,0xf0)=p;
 mem<V>(p,0xd0)={2000,2000,0};
 mem<P>(base+0x30e7100)=P(db);
 mem<Array>(P(db),0x68+24*0x5a)={&obj,1,0,1,0};
 mem<U>(obj,0x14)=0xae812;mem<BYTE>(obj,0x1a)=0x5a;mem<float>(obj,0x128)=1000;
 {
  alignas(16) BYTE signal[64]{},effect[0x150]{};
  alignas(16) char tag[]="WFS030_BatterySignal";
  P a=P(signal),forms[]{obj,P(effect)};
  mem<Array>(P(db),0x68+24*0x0b)={&a,1,0,1,0};
  mem<U>(a,0x14)=0xfe001800;mem<BYTE>(a,0x1a)=0x0b;mem<P>(a,0x20)=P(tag);
  CHECK(batterySignal()==a&&!battery.request(1,true)&&battery.running());
  CHECK(mem<float>(a,0x30)<0&&!battery.request(1.2,false));
  mem<float>(a,0x30)=0;CHECK(!battery.request(1.4,false)&&!battery.running());
  CHECK(!battery.request(2,true));mem<float>(a,0x30)=1;
  CHECK(battery.request(2.3,false)&&!battery.request(2.4,false));
  CHECK(!battery.request(3,true));mem<float>(a,0x30)=0;
  CHECK(!battery.request(3.2,false)&&!battery.running());
  CHECK(!battery.request(4,true));CHECK(!battery.request(15,false)&&!battery.running());
  mem<Array>(P(db),0x68+24*0x5a)={forms,2,0,2,0};
  mem<U>(P(effect),0x14)=0xfe001802;mem<BYTE>(P(effect),0x1a)=0x5a;
  mem<float>(obj,0x120)=200;cfg.damage=350;
  CHECK(explosion()==P(effect)&&mem<float>(P(effect),0x120)==350&&mem<float>(obj,0x120)==200);
  swap(forms[0],forms[1]);CHECK(explosion()==P(effect));
  mem<BYTE>(P(effect),0x1a)=0;CHECK(!explosion());
  mem<BYTE>(P(effect),0x1a)=0x5a;mem<U>(P(effect),0x14)=0xfe001803;CHECK(!explosion());
  mem<U>(P(effect),0x14)=0xfe001802;CHECK(explosion()==P(effect));
  swap(forms[0],forms[1]);
  cfg.damage=200;CHECK(explosion()==obj);
  mem<Array>(P(db),0x68+24*0x0b)={};
  mem<Array>(P(db),0x68+24*0x5a)={&obj,1,0,1,0};
  puts("PASS battery handshake, denial, removal, timeout, isolated damage form");
 }
 mem<P>(c,0x28)=oldState;vt[12]=P(rotation);
 alignas(16) BYTE friendly[0x300]{};P ref=P(friendly);
 mem<BYTE>(ref,0x1a)=0x41;
 mem<Array>(cell,0x70)={&ref,1,0,1,0};
 for(bool companion:{false,true}){
  mem<U>(ref,0x2d0)=companion?1u<<26:0;
  bool& allow=companion?cfg.AllowTargetNearCompanions:cfg.AllowTargetNearAllies;
  CHECK(safe({},obj,true)&&nearbyFriendly&&!safe({},obj));
  mem<U>(ref,0x130)=2u<<17;CHECK(safe({},obj));mem<U>(ref,0x130)=0;
  allow=false;CHECK(safe({},obj,true));allow=true;
  cfg.FriendlyDamage=1;CHECK(safe({},obj));cfg.FriendlyDamage=0;
 }
 mem<Array>(cell,0x70)={};
 V self=mem<V>(p,0xd0);
 cfg.PlayerDamage=0;CHECK(safe(self,obj,true)&&!safe(self,obj));
 cfg.PlayerDamage=1;CHECK(safe(self,obj,true)&&safe(self,obj));cfg.PlayerDamage=0;
 puts("PASS self targeting, vertical recast after three blocked filters");
 puts("PASS ally and teammate approval independent from shell protection");
 gameThread=GetCurrentThreadId();ready=true;registered=true;surface=13;
 cfg.Mouse=1;keys.begin();CHECK(keys.mouse);
 MSG msg{};msg.message=WM_MOUSEMOVE;keys.sample(msg);msg.pt.x=11;keys.sample(msg);
 msg.message=WM_MOUSEWHEEL;msg.wParam=120u<<16;keys.sample(msg);
 msg.message=WM_LBUTTONDOWN;keys.sample(msg);msg.message=WM_RBUTTONDOWN;keys.sample(msg);
 CHECK(Keys::tacticalDown(msg));
 msg.message=WM_KEYDOWN;
 for(int vk:{int('R'),int('H'),VK_RETURN,VK_ESCAPE,VK_SHIFT}){
  msg.wParam=vk;CHECK(Keys::tacticalDown(msg));
 }
 msg.wParam='B';CHECK(!Keys::tacticalDown(msg));
 msg.wParam='R';msg.message=WM_KEYUP;CHECK(!Keys::tacticalDown(msg));
 auto delta=keys.poll();CHECK(delta.lX==11&&delta.lZ==120&&keys.left==1&&keys.right==1);
 keys.end();CHECK(!keys.mouse&&!keys.poll().lX);cfg.Mouse=0;
 puts("PASS passive mouse observer attach, synthetic move/scroll/buttons, detach");
 auto tap=[](int code){if(code==cfg.RequestKey){testOffset+=.6;tick();}testKeys[code]=true;tick();testKeys[code]=false;tick();};
#include "tests/perf.inc"
#include "tests/response.inc"
 tap(cfg.PingKey);CHECK(nativeCount>=2);
 tap(cfg.PreviewKey);CHECK(own.active&&mode==Mode::cameraOnly&&!own.slow);
 basis(root,-cfg.angle);obs.begin=now()-.2;tick();tick();tick();
 CHECK(own.flipped&&own.pitch<0);
 basis(root,cfg.angle);tick();CHECK(own.flipped&&own.pitch<0);
 tap(cfg.RecoveryKey);CHECK(!own.active&&!own.layer);
 for(int i=0;i<12;i++){
  mem<U>(P(managerBuf),0x120)=0x2000;mem<U>(P(managerBuf),0x124)=0x40;
  mem<V>(P(freeBuf),0x28)={8,9,10};
  tap(cfg.PreviewKey);CHECK(own.active);
  tap(cfg.RecoveryKey);abortMission("duplicate recovery");
  CHECK(!own.active&&!own.layer&&!own.cam&&!freeUpdate::state&&mem<P>(c,0x28)==oldState);
  CHECK(mem<U>(P(managerBuf),0x120)==0x2000&&mem<U>(P(managerBuf),0x124)==0x40);
  CHECK(mem<V>(P(freeBuf),0x28).z==10&&flags[0]==0x05bf0000ffffULL);
 }
 audit.check(now()+1.1);CHECK(!audit.before);
 puts("PASS 12 re-entry/duplicate exit cycles and pre-existing input masks");
 tap(cfg.PreviewKey);tap(VK_RBUTTON);CHECK(!own.active&&!own.layer);
 tap(cfg.PreviewKey);tap(VK_ESCAPE);CHECK(own.active);tap('Y');CHECK(!own.active&&!own.layer);
 tap(cfg.PreviewKey);obs.begin=now()-cfg.Timeout-1;tick();CHECK(!own.active&&!own.layer);
 tap(cfg.PreviewKey);dead=true;tick();CHECK(!own.active&&!own.layer);
 tap(cfg.PreviewKey);clearSession();applyLifecycle();CHECK(!own.active&&!own.layer);
 ready=true;registered=true;
 puts("PASS opposite pitch sign, RMB, ESC, timeout, death and reload");
 tap(cfg.TargetKey);CHECK(own.active&&mode==Mode::targetOnly);
 obs.begin=now()-1;tick();mem<V>(root,0xa0)=obs.eye;basis(root,cfg.angle);
 tap(1);CHECK(fixedMarker&&!strike.active&&own.active);
 tap(cfg.RecoveryKey);
 tap(cfg.RequestKey);CHECK(own.active&&own.slow&&!testMode&&!progress.charges);
 obs.begin=now()-1;tick();mem<V>(root,0xa0)=obs.eye;
 tick();CHECK(phase==Phase::Targeting&&valid);
 mem<Array>(cell,0x70)={&ref,1,0,1,0};
 mem<U>(ref,0x14)=0xabc;mem<U>(ref,0x2d0)=0;hostileTestTarget=true;
 V enemy=mark;enemy.x+=25*cfg.UnitsPerMeter;mem<V>(ref,0xd0)=enemy;
 tap('R');CHECK(!strike.active&&radar.hits.size()==1&&own.slow);
 double scanTime=radar.start;
 CHECK(!radar.hits[0].visible(scanTime+.5)&&radar.hits[0].visible(scanTime+.7));
 CHECK(!radar.hits[0].visible(scanTime+10.7));
 tap('R');CHECK(radar.start==scanTime&&!strike.active);
 CHECK(!radar.begin(scanTime+4.99,mark));
 enemy.y+=50;mem<V>(ref,0xd0)=enemy;
 radar.refresh(scanTime+.75,p,own.world);
 CHECK(radar.hits.size()==1&&radar.hits[0].pos.y==enemy.y);
 auto packet=prisma.packet(scanTime+.75,1920,1080,true,mark,false,L"");
 CHECK(count(packet.begin(),packet.end(),' ')==221);
 {
  auto frameAt=[&](int w=1920){return prisma.packet(scanTime+.75,w,1080,true,mark,false,L"");};
  CHECK(frameAt()==packet);
  auto checkFresh=[&](int w=1920){
   const auto cached=frameAt(w);prisma.circleData.clear();
   return cached==frameAt(w);
  };
  auto prevFov=mem<float>(c,0x168);mem<float>(c,0x168)=60;CHECK(checkFresh());
  CHECK(checkFresh(2560));mark.x+=110;CHECK(checkFresh());mark.x-=110;
  auto radius=cfg.Radius;cfg.Radius=17;CHECK(checkFresh());cfg.Radius=radius;
  mem<V>(root,0xa0).x+=70;CHECK(checkFresh());mem<V>(root,0xa0).x-=70;
  basis(root,cfg.angle-8);CHECK(checkFresh());basis(root,cfg.angle);
  mem<float>(c,0x168)=prevFov;CHECK(frameAt()==packet);
  puts("PASS HUD ring reuse and invalidation on viewport, FOV, pose, radius and target changes");
 }
 mem<U>(ref,0x130)=2u<<17;radar.refresh(scanTime+1,p,own.world);CHECK(radar.hits.empty());
 mem<U>(ref,0x130)=0;hostileTestTarget=false;radar.refresh(scanTime+1.5,p,own.world);CHECK(radar.hits.empty());
 hostileTestTarget=true;mem<Array>(cell,0x70)={};radar.refresh(scanTime+2,p,own.world);CHECK(radar.hits.empty());
 radar.refresh(scanTime+11,p,own.world);CHECK(radar.tracks.empty());
 CHECK(radar.begin(scanTime+12,mark));
 mem<Array>(cell,0x70)={&ref,1,0,1,0};enemy.x=mark.x+51*cfg.UnitsPerMeter;mem<V>(ref,0xd0)=enemy;
 radar.refresh(scanTime+12,p,own.world);CHECK(radar.hits.empty());
 mem<Array>(cell,0x70)={};hostileTestTarget=false;
 puts("PASS R no fire, pulse, cooldown, expiry, movement, death, friendly, unload, range, HUD packet");
 freeUpdate::state=P(freeBuf);freeUpdate::afterUpdate(P(freeBuf),0);
 CHECK(freeUpdate::calls==1&&freeUpdate::overwrites==1&&dist(mem<V>(P(freeBuf),0x28),obs.eye)<.01);
 freeUpdate::state=0;
 CHECK((flags[0]&(P(0x20)<<32|0x108))==0);
 tap(VK_RETURN);CHECK(!strike.active&&!draft.count);
 tap(2);CHECK(!draft.count&&own.active);
 hud.next=now()+10;
 MSG quick{};quick.message=WM_LBUTTONDOWN;keys.latch(quick);tick();tick();
 CHECK(draft.count==1&&!strike.active&&own.slow&&hud.next==0);
 V first=draft.point(0).pos;
 for(int i=0;i<8;i++)tap(1);
 CHECK(draft.count==8&&!strike.active&&dist(first,draft.point(7).pos)<.1f);
 tap(2);CHECK(draft.count==7&&!strike.active);
 V saved=draft.slots[0].pos;
 draft.slots[1].pos.x+=120;
 tap(VK_RETURN);CHECK(strike.plan.count==7&&!draft.count);
 CHECK(strike.active&&own.active&&own.locked&&!own.slow&&view.active);
 V pinned=strike.center;tap(1);tap(cfg.RequestKey);CHECK(dist(pinned,strike.center)==0&&strike.index==0);
 tap(2);CHECK(strike.active&&!own.active&&!own.layer&&!own.slow&&mem<P>(c,0x28)==oldState);
 CHECK(flags[0]==0x05bf0000ffffULL);
 for(int i=0;i<cfg.Shells;i++){
  CHECK(strike.center.x==saved.x+(i==1?120:0));
  strike.next=0;tick();
 }
 CHECK(fired==cfg.Shells&&!strike.active&&!progress.charges);
 mem<U>(ref,0x2d0)=0;mem<U>(ref,0x14)=0xabc;hostileTestTarget=true;
 listener.process({ref,p,true},0);
 CHECK(deaths.empty()&&!killsPending&&progress.count==0);
 double cutoff=excludedUntil.exchange(0);
 listener.process({ref,p,true},0);
 CHECK(deaths.size()==1&&killsPending);
 deaths.clear();killsPending=false;hostileTestTarget=false;excludedUntil=cutoff;
 puts("PASS player attacker on every shell; WFS death sink excluded during strike");
 tap(cfg.RequestKey);CHECK(own.active);
 obs.begin=now()-1;tick();mem<V>(root,0xa0)=obs.eye;basis(root,cfg.angle);tick();tap(1);tap(VK_RETURN);
 CHECK(view.active&&strike.active);
 for(int i=0;i<cfg.Shells;i++){strike.next=0;tick();}
 CHECK(own.active&&!strike.active&&view.returnAt==view.lastImpact+2.5);
 view.returnAt=now()-.1;tick();CHECK(view.returning);view.returnAt=now()-.5;tick();CHECK(!own.active&&!view.active&&!own.locked&&!own.slow);
 tap(cfg.RequestKey);obs.begin=now()-1.2;tick();mem<V>(root,0xa0)=obs.eye;basis(root,cfg.angle);tick();
 tap(1);tap(1);CHECK(draft.count==2&&!strike.active);tap('Y');
 CHECK(!draft.count&&!strike.active&&!own.slow&&!own.locked&&flags[0]==0x05bf0000ffffULL);
 testOffset+=1;tick();testKeys[cfg.RequestKey]=true;tick();
 CHECK(phase==Phase::Requesting&&pending.p&&!own.active);
 testKeys[cfg.RequestKey]=false;testKeys[cfg.exitKey]=true;tick();testKeys[cfg.exitKey]=false;tick();
 CHECK(phase==Phase::Idle&&!pending.p&&!own.active&&!own.locked&&!own.slow);
 testOffset+=.3;tick();testKeys[cfg.RequestKey]=true;tick();testKeys[cfg.RequestKey]=false;tick();
 CHECK(own.active&&phase==Phase::Ascending);
 MSG cancelTap{};cancelTap.message=WM_KEYDOWN;cancelTap.wParam=cfg.exitKey;
 keys.latch(cancelTap);tick();
 CHECK(phase==Phase::Idle&&!own.active&&!own.locked&&!own.slow);
 puts("PASS pending Y cancel, H re-entry at 300 ms, short Y exit");
 U beforeSessions=sessionId;
 testOffset+=1;tick();testKeys[cfg.RequestKey]=true;tick();tick();
 CHECK(own.active&&sessionId==beforeSessions+1);
 for(int i=0;i<1000;i++){
  testOffset+=.01;
  if(i==25)tap('Y');
  tick();
 }
 CHECK(!own.active&&sessionId==beforeSessions+1);
 testKeys[cfg.RequestKey]=false;tick();testOffset+=.1;tick();
 CHECK(sessionId==beforeSessions+1);
 testKeys[cfg.RequestKey]=true;tick();tick();CHECK(own.active);
 for(int i=0;i<18;i++){
  testKeys[cfg.RequestKey]=false;tick();testOffset+=.025;
  testKeys[cfg.RequestKey]=true;tick();testOffset+=.01;
 }
 tap('Y');testKeys[cfg.RequestKey]=false;tick();testOffset+=.12;tick();
 testKeys[cfg.RequestKey]=true;tick();testKeys[cfg.RequestKey]=false;tick();
 CHECK(phase==Phase::Idle&&sessionId==beforeSessions+2);
 for(int i=0;i<3600;++i){testOffset+=1;tick();}
 CHECK(sessionId==beforeSessions+2&&phase==Phase::Idle);
 puts("PASS H hold 10s through cancel, release, spam, debounce, 1h virtual idle");
 timeChange(0,.85f,true);
 auto scale=[](){return mem<float>(base+0x2f4ba38);};
 tap(cfg.RequestKey);CHECK(abs(scale()-.085f)<.00001f);
 tap('Y');CHECK(phase==Phase::Idle&&scale()==.85f);
 setterGain=.85f;
 tap(cfg.RequestKey);CHECK(own.slow);
 setterGain=1;timeChange(0,.1f,true);tick();
 CHECK(own.active&&own.slow&&abs(scale()-.085f)<.00001f);
 tap('Y');CHECK(scale()==.85f&&!trigger.blocked);
 setterGain=.85f;timeChange(0,.85f*.85f,true);tick();CHECK(abs(scale()-.85f)<.00001f);
 tap(cfg.RequestKey);CHECK(own.active);
 setterGain=1;timeChange(0,.1f,true);tap('Y');CHECK(scale()==.85f&&!own.active);
 puts("PASS delayed 0.085 -> 0.1 shift, cancel before and after sync, post-camera restore and reentry");
 setterGain=.85f;
 for(int round=0;round<200;++round){
  U previous=sessionId;int shells=fired;
  tap(cfg.RequestKey);
  CHECK(sessionId==previous+1&&phase==Phase::Ascending&&!view.returning&&!strike.active);
  CHECK(abs(scale()-.085f)<.00001f);
  timeChange(0,1,true);obs.begin=now()-1.2;tick();
  CHECK(abs(scale()-.085f)<.00001f);
  CHECK(abs(obs.eye.z-obs.anchor.z-cfg.Altitude*cfg.UnitsPerMeter)<.01f);
  mem<V>(root,0xa0)=obs.eye;basis(root,cfg.angle);tick();
  CHECK(phase==Phase::Targeting&&valid);
  U rays=picks;nextPick=now()+.066;tick();CHECK(picks==rays);
  const int n=1+round%8;
  for(int j=0;j<n;j++)tap(1);
  CHECK(phase==Phase::Targeting&&draft.count==n&&!strike.active);
  tap(VK_RETURN);CHECK(strike.plan.count==n&&!draft.count);
  CHECK(picks>rays&&phase==Phase::Spectating&&scale()==.85f);
  timeChange(0,1,true);tick();CHECK(scale()==.85f);
  if(round==5){
   double due=strike.next;
   mem<U>(P(ui),0x1e0)=1;tick();
   CHECK(pausedAt&&!own.active&&!own.locked&&!own.cam&&!own.slow&&strike.active);
   testOffset+=30;tick();CHECK(fired==shells);
   mem<U>(P(ui),0x1e0)=0;tick();
   CHECK(!pausedAt&&strike.next>=due+29.99&&strike.index==0);
  }
  if(round==4){
   tap(2);CHECK(phase==Phase::Idle&&strike.active);
   alignas(16) BYTE neighbor4[0x100]{};
   memcpy(neighbor4,(void*)cell,0xd8);
   mem<P>(p,0xb8)=P(neighbor4);tick();CHECK(strike.active&&own.cell==P(neighbor4));
   mem<P>(p,0xb8)=cell;tick();CHECK(strike.active&&own.cell==cell);
  }
  for(int i=0;i<cfg.Shells;i++){strike.next=0;tick();}
  CHECK(fired-shells==cfg.Shells&&!strike.active);
  if(view.active){view.returnAt=now()-.1;tick();CHECK(view.returning);view.returnAt=now()-.5;tick();}
  CHECK(phase==Phase::Idle&&!view.returning&&!own.active&&!own.locked&&scale()==.85f);
  CHECK(!draft.count&&!strike.plan.count);
  CHECK(!own.cell&&!own.world&&!nextPick&&!pending.p&&!freeUpdate::state&&!keys.mouse);
 }
#include "tests/preview513.inc"
 {
  for(int roundRC=0;roundRC<30;++roundRC){
   terminal::Motion512 sampleRC{};
   sampleRC.started=true;
   sampleRC.observeGestureRC({16.91f,-5.14f,-4.68f},.505);
   sampleRC.dialSeen=true;
   sampleRC.observeGestureRC({16.81f,-5.32f,-5.02f},2.095);
   CHECK(!sampleRC.withdrawnRC);
   sampleRC.observeGestureRC({3.88f,-2.21f,-1.37f},1.596);
   CHECK(sampleRC.atPanelRC&&!sampleRC.withdrawnRC);
   sampleRC.observeGestureRC({16.81f,-5.32f,-5.02f},2.095);
   CHECK(sampleRC.withdrawnRC&&!sampleRC.contact);
  }
  puts("PASS RC1 30 session-2 sparse observations without fabricating contact");
 }
 {
  using namespace selectionRC2;
  Button e{};e.device=1;
  for(U key=0;key<12;++key){e.key=key;CHECK(wheel(&e)==(key==8||key==9));}
  e.key=8;e.type=1;CHECK(!wheel(&e));e.type=0;e.device=0;CHECK(!wheel(&e));
  for(int i=0;i<16;i++)CHECK(permitBlock(i&1,i&2,i&4,(i&8)?0x52433201ull:0)==(i==15));
  for(int hz:{60,120,144,165}){
   for(int frameRC2=0;frameRC2<hz;++frameRC2){
    double t=double(frameRC2)/hz;
    CHECK(!terminal::session.holdRC2(false,true,t));
    CHECK(!terminal::session.holdRC2(true,false,t));
    CHECK(terminal::session.holdRC2(true,true,t)==(t<.24));
   }
  }
  unsigned callsRC2=0;
  auto passRC2=[&](void*,Button*){++callsRC2;};
  for(int cycleRC2=0;cycleRC2<30;++cycleRC2){
   e.device=1;e.type=0;e.key=9;e.value=1;
   auto savedRC2=e;
   CHECK(route(nullptr,&e,true,passRC2));
   CHECK(!memcmp(&savedRC2,&e,sizeof(e)));
   CHECK(!route(nullptr,&e,false,passRC2));
   e.type=1;CHECK(!route(nullptr,&e,true,passRC2));
   e.type=0;e.key=1;CHECK(!route(nullptr,&e,true,passRC2));
   CHECK(callsRC2==3u*unsigned(cycleRC2+1));
  }
  puts("PASS RC2 wheel routing, state gates, first key watchdog at 60/120/144/165 Hz");
 }
#include "tests/extended41.inc"
#include "tests/raven.inc"
#include "tests/recovery4.inc"
#include "tests/standalone.inc"
#include "tests/restore411.inc"
#include "tests/lease508.inc"
#include "tests/render511.inc"
#include "tests/motion512.inc"
#include "tests/pose514.inc"
#include "tests/terminal.inc"
#include "cinema_checks.h"
#include "alpha4_checks.h"
 setterGain=1;
 setterGain=.1f;
 tap(cfg.RequestKey);CHECK(phase==Phase::Idle&&trigger.blocked&&scale()==.85f&&!own.locked);
 U stopped=sessionId;tap(cfg.RequestKey);CHECK(stopped==sessionId);
 setterGain=1;tap(cfg.RecoveryKey);CHECK(!trigger.blocked);
 tap(cfg.RequestKey);CHECK(own.active);
 for(int i=0;i<4;i++){timeChange(0,1,true);tick();}
 CHECK(!own.active&&!own.slow&&!own.locked&&trigger.blocked&&phase==Phase::Idle&&scale()==.85f);
 tap(cfg.RecoveryKey);timeChange(0,.85f,true);
 testOffset+=1;tick();testKeys[cfg.RequestKey]=true;tick();
 CHECK(phase==Phase::Requesting&&pending.p);
 ++pending.id;testKeys[cfg.RequestKey]=false;tick();
 CHECK(phase==Phase::Idle&&trigger.blocked&&!pending.p&&!own.active);
 tap(cfg.RecoveryKey);
 puts("PASS invalid gain rollback, timer contention, stale task interlock and manual rearm");
 puts("PASS 200 full missions, repeat altitude, early exit, 0.85 -> 0.085 -> 0.85 with camera reset");
 for(int i=0;i<6;i++){
  tap(cfg.RequestKey);CHECK(own.slow);
  if(!i)dead=true;
  else if(i==1)clearSession();
  else if(i==2)obs.begin=now()-cfg.Timeout-1;
  else if(i==3)mem<U>(P(ui),0x1e0)=1;
  else if(i==4)mem<P>(p,0xb8)=0;
  else {Message saveEvent{"F4SE",4,0,nullptr};message(&saveEvent);}
  applyLifecycle();tick();CHECK(scale()==.85f&&phase==Phase::Idle);
  CHECK(!keys.mouse&&!own.layer&&!own.cam&&!own.locked&&!freeUpdate::state&&!strike.active);
  mem<P>(p,0xb8)=cell;mem<U>(P(ui),0x1e0)=0;
  ready=true;registered=true;
 }
 timeChange(0,1,true);
 puts("PASS death, reload, timeout, menu, detached cell, pre-save and paused barrage");
 CHECK(prisma.changed(1,"abc")&&!prisma.changed(1.1,"abc")&&prisma.changed(1.2,"def")&&prisma.changed(1.7,"def"));
 prisma.hide();CHECK(prisma.changed(1.72,"def"));prisma.hide();
 ReadRegions regions;CHECK(!regions.has(1,8)&&!regions.has(UINTPTR_MAX-7,16));
 CHECK(!Grid{}.find({INFINITY,0,0},1));
 puts("PASS HUD deduplication, refresh, session invalidation and invalid address checks");
 cfg.Voice=1;
 radio.clear();radio.play(Vertibird_Approaching);CHECK(!radio.wave&&!radio.duration);
 for(Clip k:{Wind,Blast,Motor,Burst,Spin,StopGun,Ringing,Report,CannonFX,Thrust}){
  radio.play(k);CHECK(radio.duration>0&&radio.duration<3&&!radio.pcm.empty());
 }
 puts("PASS missing voice and 10 synthesized effect decodes");
 radio.clear();radio.play(ConfirmTone);CHECK(radio.pcm.size()==5071);
 const int samples[]={115872,117008,109056,77248};
 for(int i=0;i<4;i++){
  radio.play(Clip(Request+i));
  CHECK(radio.pcm.size()==size_t(samples[i])&&abs(radio.duration-samples[i]/44100.)<.000001);
  printf("PASS decoded %s.wav %.3f sec\n",names[Request+i],radio.duration);
 }
 radio.clear();radio.play(ScanPing);
 CHECK(radio.pcm.size()==15434||radio.pcm.size()==15435);
 radio.clear();radio.add(ScanCall);radio.add(ScanPing);
 CHECK(radio.queue.front()==ScanCall&&radio.queue.back()==ScanPing);
 puts("PASS scan WAV decode and radio order");
 radio.clear();
 auto& fire=radio.catalog[!cfg.RadioFilter][Artillery_Fire];
 fire.firstKnown=fire.first=true;
 radio.confirm(1);
 CHECK(radio.queue.size()==3 && radio.queue.back()==Artillery_Fire);
 for(auto clip:radio.queue){CHECK(clip!=LoadShell);radio.playing=clip;radio.finished(2);}
 CHECK(!radio.waitApproval(3));radio.clear();radio.resetCatalog();
 puts("PASS artillery approval without optional shell sound");
 for(int round=0;round<10;round++){
  radio.clear();radio.add(Request);radio.add(CoordinateRequest);radio.confirm(1);
  CHECK(radio.waitApproval(1)&&radio.queue.size()==4);
  for(Clip clip:{Request,CoordinateRequest,CoordinateConfirmed,FireApproved}){
   CHECK(radio.queue.front()==clip);radio.queue.pop_front();
   radio.playing=clip;radio.finished(5);
   CHECK(abs(radio.end-5.2)<.001&&radio.waitApproval(5)==(clip!=FireApproved));
  }
  radio.confirm(6);radio.clear();CHECK(!radio.waitApproval(7)&&radio.queue.empty());
 }
 puts("PASS repeated radio queue, approval gate, cancellation and gap simulations");
 radio.clear();radio.schedule(Incoming,4);radio.tick(4.2);
 CHECK(!radio.wave&&radio.caption.empty()&&radio.queue.empty());
 radio.play(Request,1,.1);CHECK(radio.missed);
 radio.play(Request,1,10);CHECK(!radio.missed&&radio.duration>1);
 radio.approvalPending=true;radio.releaseClip=Artillery_Fire;radio.playing=FireApproved;radio.finished(1);
 CHECK(radio.approvalPending);
 radio.playing=Artillery_Fire;radio.finished(2);CHECK(!radio.approvalPending);
 radio.clear();puts("PASS stale warning, measured speech window and firing order guard");
 tap(cfg.ChargeKey);CHECK(progress.charges==1);
 cfg=old;progress={};ready=false;registered=false;gameThread=0;hud.until=0;
 puts("PASS synthetic input -> camera -> marker -> live branch -> restore -> mock shell calls");
 return 0;
}
Save saved;int reads;
int main(int argc,char** argv){
 setvbuf(stdout,nullptr,_IONBF,0);
 Config c;settings=&c;c.Camera=c.TimeScale=c.InputBlock=c.Voice=c.Raycast=1;
 benchmarkMode=argc==2&&!strcmp(argv[1],"--benchmark");
 if(argc==2&&(!strcmp(argv[1],"--dub")||!strcmp(argv[1],"--dub-silent"))){
  c.radioVoice=c.PlayerVoice=true;c.Volume=1;c.voiceGap=.2;
  for(bool wet:{false,true}){
   c.RadioFilter=wet;
   int total=0;
   for(int i=0;i<int(size(events));++i){
    if(!*events[i])continue;
    Clip clip=Clip(i);
    int variants=clip==Request||clip==FireApproved?2:1;
    for(int n=0;n<variants;++n){
     int prev=radio.lastVariant[i];radio.play(clip);
     CHECK(!radio.custom.empty()&&!radio.pcm.empty()&&radio.duration>.25);
     CHECK(variants==1||radio.lastVariant[i]!=prev);
     CHECK(radio.duration<=(wet?dubWet[i]:dubDry[i])+.001);
     ++total;
    }
   }
   CHECK(total==25);
   auto probes=Radio::probes;
   for(int n=0;n<20;++n){CHECK(radio.has(Artillery_Fire));radio.play(Artillery_Fire);CHECK(!radio.pcm.empty());}
   CHECK(Radio::probes==probes);
   Radio::resetCatalog();CHECK(radio.has(Artillery_Fire));
   CHECK(Radio::probes==probes+1);
   radio.play(Artillery_Fire);CHECK(Radio::probes==probes+16&&!radio.pcm.empty());
   radio.confirm(4);CHECK(radio.waitApproval(5)&&radio.releaseClip==Artillery_Fire);
   radio.playing=FireApproved;radio.finished(6);CHECK(radio.waitApproval(6));
   radio.playing=Artillery_Fire;radio.finished(8);CHECK(!radio.waitApproval(8));
   radio.clear();radio.play(Incoming,1,radio.lead(Incoming)+.15);CHECK(!radio.missed);
   radio.add(Vertibird_Firing);radio.clear();CHECK(!radio.busyVoice());
  }
  puts("PASS dry/wet lookup reuse and lifecycle invalidation");
  puts("PASS 23 events, 25 clips x dry/wet, UTF-8 captions, approval and cancellation");
  if(!strcmp(argv[1],"--dub-silent"))return 0;
  if(!waveOutGetNumDevs()){puts("SKIP no waveOut device");return 0;}
  base=P(image);timeChange(0,.10f,true);testWaveOut=true;c.Volume=.025f;c.Noise=0;
  double start=now();radio.add(Incoming);radio.add(Vertibird_Firing);radio.tick(start);
  CHECK(radio.wave&&radio.playing==Incoming);
  double seconds=radio.duration;
  while(now()-start<seconds+2&&radio.playing==Incoming){Sleep(10);radio.tick(now());}
  CHECK(radio.playing==Vertibird_Firing&&radio.wave);
  CHECK(abs(now()-start-seconds-c.voiceGap)<.5);
  printf("PASS waveOut scale=%.2f clip=%.3f elapsed including gap=%.3f\n",mem<float>(base+0x2f4ba38),seconds,now()-start);
  radio.clear();CHECK(!radio.busyVoice());return 0;
 }
 gameThread=GetCurrentThreadId();
 auto timer=SetTimer(nullptr,0,16,fallback);
 CHECK(timer);
 auto deadline=now()+1;
 while(!frame.last&&now()<deadline){
  MSG msg{};
  if(PeekMessageW(&msg,nullptr,WM_TIMER,WM_TIMER,PM_REMOVE))DispatchMessageW(&msg);
  else Sleep(5);
 }
 KillTimer(nullptr,timer);CHECK(frame.last>0);
 puts("PASS Windows main-thread timer dispatch");
 {
  Settings menu;
  CHECK(menu.apply("[Support]\niMode=1\niShells=12\niDamage=350\niRadius=27\niCooldown=25\niSlow=30\niRange=44\niDuration=7\niRadio=36\niFx=14\niRequest=6\niScan=7\niExit=8\niConfirm=9\n"));
  CHECK(c.linked&&c.Shells==12&&c.damage==350&&c.Radius==27&&c.supportDelay==25&&c.Slow==.3f);
  CHECK(c.scanRadius==44&&c.scanHold==7&&c.Volume==.36f&&c.fx==.14f);
  CHECK(c.RequestKey=='F'&&c.scanKey=='G'&&c.exitKey=='J'&&c.confirmKey=='K'&&c.RecoveryKey==VK_END);
  CHECK(!menu.apply("iScan=0\n")&&c.scanKey=='R');
  CHECK(menu.apply("")&&!c.linked&&c.exitKey=='Y'&&c.confirmKey==VK_RETURN);
  char fixture[MAX_PATH]{};
  CHECK(GetTempFileNameA(".","wfs",0,fixture));
  FILE* ini{};CHECK(!fopen_s(&ini,fixture,"wb"));
  fputs("[Support]\niShells=17\niMode=1\niRadio=35\niExit=7\n",ini);fclose(ini);
  Settings fresh;fresh.readSettings(1,fixture);
  CHECK(c.Shells==17&&c.linked&&c.Volume==.35f&&c.exitKey=='G');
  CHECK(DeleteFileA(fixture));fresh.readSettings(3,fixture);
  CHECK(!c.linked&&c.Shells==8&&c.exitKey=='Y');
  puts("PASS MCM overrides, fresh file read, volumes, duplicate keys and defaults");
 }
 CHECK(recovery());CHECK(isolation());CHECK(opticsTests()==0);
 c.HUD=1;
 CHECK(c.Enabled&&progress.available(0));
 c.Enabled=false;
 CHECK(balanceOnly(true,false,100)&&noticeQueued&&!own.active&&!hud.hwnd&&!own.layer);
 noticeQueued=false;showBalance(100);CHECK(nativeCount==1);
 c.HUD=0;CHECK(balanceOnly(true,false,100)&&!noticeQueued);showBalance(100);CHECK(nativeCount==1);
 CHECK(!balanceOnly(false,true,100));
 progress.charges=1;progress.until=105;
 CHECK(balanceOnly(true,false,104)&&!balanceOnly(true,false,105));
 progress={};
 CHECK(rayTest());puts("PASS solid layers, fallback actor/zone/miss, unloaded and world rejection");CHECK(exerciseMission()==0);if(benchmarkMode)return 0;
 if(argc>3){
  c.HUD=1;
  game=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"",WS_POPUP,-30000,-30000,2560,1080,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
  CHECK(game);
  hud.say(L"지원 횟수와 대기시간을 확인하세요");
  DWORD warmHandles{},peakHandles{};
  for(int i=0;i<100;i++){
   CHECK(SetWindowPos(game,nullptr,-30000,-30000,i%2?1920:1280,i%2?1080:720,SWP_NOACTIVATE|SWP_NOZORDER));
   hud.say(L"test");hud.paint(now(),false,{},true);
   auto first=hud.buffer;auto font=hud.font;auto dc=hud.dc;
   CHECK(first&&font&&dc&&hud.redPen&&hud.greenPen);
   peakHandles=max(peakHandles,GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS));
   hud.paint(now()+.05,false,{},true);CHECK(hud.buffer==first&&hud.font==font&&hud.dc==dc);
   if(i==0){
    CHECK(SetWindowPos(game,nullptr,-30000,-30000,1600,900,SWP_NOACTIVATE|SWP_NOZORDER));
    hud.paint(now()+.11,false,{},true);CHECK(hud.bw==1600&&hud.bh==900&&hud.font);
   }
   hud.hide();CHECK(!hud.buffer&&!hud.dc&&!hud.font&&!hud.greenPen&&!hud.redPen&&!hud.next);
   if(i==9)warmHandles=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
  }
  CHECK(hud.hwnd);
  DWORD lastHandles=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
  printf("GDI handles peak=%lu after 10=%lu after 100=%lu\n",peakHandles,warmHandles,lastHandles);
  CHECK(peakHandles>=lastHandles+5&&lastHandles<=warmHandles+1);
  hud.hide();DestroyWindow(hud.hwnd);hud.hwnd=nullptr;DestroyWindow(game);game=nullptr;
  puts("PASS offscreen GDI notice x100, resource reuse, resize and cleanup");
 }
 CHECK(argc>1);
 auto lib=LoadLibraryA(argv[1]);CHECK(lib);
 auto loadfn=(decltype(&F4SEPlugin_Load))GetProcAddress(lib,"F4SEPlugin_Load");
 auto metadata=(Metadata*)GetProcAddress(lib,"F4SEPlugin_Version");
 CHECK(loadfn&&metadata&&metadata->plugin==0x05000102&&metadata->versions[0]==runtime);
 CHECK(!loadfn(nullptr));
 CHECK(!bind("nonexistent.bin"));
 for(U i=1;i<=24;i++){CHECK(progress.kill(i,i));CHECK(!progress.kill(i,i));}
 CHECK(progress.charges==3&&progress.count==0);
 progress.kill(25,30);progress.expire(211);CHECK(!progress.count);
 Serial s{};
 s.write=[](U,U,const void* p,U){saved=*(const Save*)p;return true;};
 s.next=[](U* id,U* v,U* n){*id=uid;*v=1;*n=sizeof(Save);return !reads++;};
 s.read=[](void* p,U n){memcpy(p,&saved,n);return n;};
 publishSave();save(&s);progress={};load(&s);applyLifecycle();CHECK(progress.charges==3);
 obs.init({},{},0);CHECK(!obs.move(.4,0,0,false,0,0,0));
 CHECK(obs.move(1,1,1,true,5000,5000,80));
 CHECK(hypot(obs.dx,obs.dy)>200.01&&obs.height==cfg.Minimum&&cfg.Minimum==20);
 for(int n=1;n<=8;++n){
  FirePlan targets;
  for(int j=0;j<n;j++)CHECK(targets.add({float(j*5000),1,0},float(j+4000)));
  strike.arm(targets.point(0).pos,0,false);strike.plan=targets;
  int counts[8]{};
  for(int j=0;j<8;j++){
   int slot=j%n;counts[slot]++;
   CHECK(strike.center.x==slot*5000&&strike.plan.point(j).altitude==slot+4000);
   CHECK(dist(strike.target(),strike.center)<=(j<n?0:1050.01));
   strike.advance(1,true);
  }
  for(int j=0;j<n;j++)CHECK(counts[j]==8/n+(j<8%n));
 }
 puts("PASS 1-8 point ordered allocation, pinned heights, dispersion, duplicates, undo, Enter, Favorites mask");
 strike.arm({1,2,3},0,false);CHECK(strike.next==5);
 for(int i=0;i<8;i++){
  double t=strike.next;CHECK(dist(strike.target(),strike.center)<=(i?1050.01:0));
  strike.advance(t,true);CHECK(strike.next-t>=.349&&strike.next-t<=.651);
 }
 CHECK(!strike.active&&strike.hits==8);
 strike.arm({},0,false);charged=true;progress.charges=2;abortMission("test");abortMission("test");
 CHECK(progress.charges==3);
 radio.add(Request);radio.tick(1);CHECK(!radio.caption.empty());radio.clear();
 if(argc>2){CHECK(bind(argv[2]));}
 puts("PASS");
}

