// Diagnostic samples run on the game thread. Queue dispatch is not a GPU fence.
bool trace516{},guard516{},active516{},inUpdate516{};
unsigned frame516{};
using Joint516=Arm::Native;
struct Wrist516 {
 Joint516 hand{},parent{},world{},digits[15]{};
 unsigned valid{};
};
Wrist516 last516{};
static void quat516(char* dst,size_t len,const Joint516& v){
 using namespace DirectX;
 XMMATRIX m(v.x.x,v.x.y,v.x.z,0,v.y.x,v.y.y,v.y.z,0,v.z.x,v.z.y,v.z.z,0,0,0,0,1);
 XMFLOAT4 q{};
 XMStoreFloat4(&q,XMQuaternionNormalize(XMQuaternionRotationMatrix(m)));
 sprintf_s(dst,len,"%.4f,%.4f,%.4f,%.4f",q.x,q.y,q.z,q.w);
}
Wrist516 sample516(){
 Wrist516 s{};
 P fp=liveRoot();
 if(!fp)return s;
 Arm::readable={};
 P w=Arm::locate(fp,6);
 if(!accessible(w,0xb0))return s;
 P par=mem<P>(w,0x28);
 if(!accessible(par,0xb0)||par!=Pose514::resolveBone(fp,8))return s;
 s.hand=mem<Joint516>(w,0x30);s.parent=mem<Joint516>(par,0x70);s.world=mem<Joint516>(w,0x70);
 s.valid=1;
 for(int i=0;i<15;i++){
  P ptr=pose514.bound?pose514.digits[i].path.resolve(w):Pose514::resolveBone(fp,25+i);
  if(!accessible(ptr,0xb0)||!Arm::under(ptr,w))continue;
  s.digits[i]=mem<Joint516>(ptr,0x30);s.valid|=2u<<i;
 }
 return s;
}
bool tracing516(double t)const{
 return trace516&&active516&&id==sessionId.load()&&usable()&&
  (act512.epoch?t-act512.epoch<=1.:t-started<=6.);
}
void log516(double t,const char* origin,const Wrist516& pre){
 auto post=sample516();
 Equipped507 equip;bool known=equip.read(actor);
 U action=mem<U>(actor,0x134);
 record("[WFS][WRIST] seq=%u source=%s dt=%.5f state=%s VM=%d gearKnown=%d form=%08X draw=%u gun=%u IDLEaccepted=%d movement=%d guard=%d valid=%04X/%04X",
  ++frame516,origin,t-started,stepName(flow.step),vm,known,equip.form,(action>>1)&7,(action>>14)&15,vm==1,act512.started,guard516,pre.valid,post.valid);
 if(!pre.valid||!post.valid){last516={};return;}
 char q[5][80]{};
 quat516(q[0],80,pre.hand);quat516(q[1],80,post.hand);quat516(q[2],80,post.parent);
 quat516(q[3],80,pre.world);quat516(q[4],80,post.world);
 float next=-1;
 if(last516.valid==65535&&pre.valid==65535){
  next=0;for(int i=0;i<15;i++)next=max(next,Pose514::diff(last516.digits[i],pre.digits[i]));
 }
 auto &v=post.world;
 record("[WFS][WRIST] seq=%u localBefore=%s localAfter=%s ForeArm3World=%s worldBefore=%s worldAfter=%s p=%.4f,%.4f,%.4f scale=%.4f nextHandAxisDelta=%.5f nextDigitAxisDelta=%.5f",
  frame516,q[0],q[1],q[2],q[3],q[4],v.p.x,v.p.y,v.p.z,v.scale,last516.valid?Pose514::diff(last516.world,pre.world):-1.f,next);
 for(int j=0;j<2;j++){
  char buf[1024]{};size_t used=0;const auto& s=j?post:pre;
  for(int i=0;i<15;i++){
   char part[80]="UNKNOWN";if(s.valid&(2u<<i))quat516(part,sizeof part,s.digits[i]);
   used+=sprintf_s(buf+used,sizeof(buf)-used," %d%d=%s",1+i/3,1+i%3,part);
  }
  record("[WFS][WRIST] seq=%u digits%s%s",frame516,j?"After":"Before",buf);
 }
 last516=post;
}
void queue516(){
 if(!active516||inUpdate516||!native||problem||id!=sessionId.load()||!usable()||!foreground()||!adopt518())return;
 double t=now();
 ++tasks521;
 if(t-lastQueue521<.003)return;
 lastQueue521=t;
 transition518(t,"F4SE");
 if(restoring)return;
 // Also catch short contacts between 16ms timer ticks. No state-machine re-entry.
 if((!visual519||test519>3)&&act512.epoch&&act512.started&&act512.dialSeen&&!act512.lifted&&act512.instance){
  double elapsed517=t-act512.epoch,phase517=act512.sample(elapsed517);
  if(phase517>1.13&&phase517<2.1){
   Arm::readable={};
   if(act512.observe(root,act512.instance,t,elapsed517,phase517))approve517(t);
  }
 }
 bool trace=tracing516(t);
 if(!trace&&!guard516)return;
 auto sample=trace?sample516():Wrist516{};
 if(guard516&&!visual519){
  Arm::readable={};
  pose514.right(root,t,act512.epoch?act512.sample(t-act512.epoch):0.);
 }
 if(trace)log516(t,"F4SE",sample);
}
