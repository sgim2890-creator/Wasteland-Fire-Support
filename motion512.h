// In-game playback is the existing first-person IDLE. Only the private NIF dial
// and LCD flags change here. No arm writes and no game-time scaling.
struct Motion512 {
 bool enabled{},support{},seeded{},started{},dialSeen{},contact{};
 double tangent[7]{};
 double k[7]{0,.25,.8,1.16,1.66,2.1,2.4};
 static constexpr double phase[7]={0,.25,.8,1.16,1.66,2.1,2.4};
 double epoch{},next{},report{};
 int lcd=-1,cycle{};
 U fired{};
 P instance{};
 pd04::Vec origin{};
 float angle{};
 bool hover{},lifted{};
 bool referenceRC{},atPanelRC{},withdrawnRC{};
 pd04::Vec restRC{};
 void observeGestureRC(pd04::Vec tip,double phaseRC){
  if(!started)return;
  if(phaseRC>=.44&&phaseRC<.74&&!dialSeen){restRC=tip;referenceRC=true;}
  if(!dialSeen||!referenceRC)return;
  // Distal joint near the panel, followed by return to this clip's measured rest.
  // Does not assert contact, trigger click, or advance the animation clock.
  if(phaseRC>1.25&&phaseRC<1.90&&fabs(tip.x-3.12f)<1.45f&&
     fabs(tip.z+1.169f)<1.05f&&tip.y<-.9f&&tip.y>-3.f)atPanelRC=true;
  if(atPanelRC&&phaseRC>=1.85&&phaseRC<2.45&&(tip-restRC).length()<1.1f)withdrawnRC=true;
 }
 double touchedAt{};
 bool tapSample(pd04::Vec tip,double t){
  // Centroid of the distal pad, in terminal local units. Plane normal (0,-1,0).
  float dx=tip.x-3.12f,dz=tip.z+1.04f,gap=-1.169f-tip.y-.51f;
  float lateral=dx*dx+dz*dz;
  if(!contact){
   if(lateral<.52f*.52f&&gap>.4f&&gap<2.4f)hover=true;
   if(hover&&lateral<.33f*.33f&&gap>=-.10f&&gap<.14f){
    contact=true;touchedAt=t;return true;
   }
  }else if(gap>.37f&&lateral<.65f*.65f)lifted=true;
  return false;
 }

 static double setting(const char* name,double fallback){
  char buf[64]{};
  if(!GetPrivateProfileStringA("Motion",name,"",buf,sizeof buf,".\\Data\\F4SE\\Plugins\\WFS_Motion.ini"))return fallback;
  char* tail{};double v=strtod(buf,&tail);
  return tail!=buf&&!*tail&&isfinite(v)?v:fallback;
 }
 bool init(){
  enabled=Config::debugFlag("UseChoreography","RenderProbe","false");
  if(!enabled)return true;
  support=Config::debugFlag("EnableSupport","RenderProbe","false");

  for(int i=0;i<7;i++){
   char label[8];sprintf_s(label,"K%d",i);
   k[i]=setting(label,-1);
   if(i==0?k[i]!=0:k[i]-k[i-1]<.075||k[i]>14)return false;
  }
  mapTime();
  record("[WFS][MOTION] duration=%.3f support=%d repeat=0 asset=HKX",k[6],support);
  return fabs(k[6]-setting("Duration",-1))<.001;
 }
 void mapTime(){
  // Same monotone Hermite slopes as the offline PCHIP time map.
  double gaps[6],slopes[6];
  for(int j=0;j<6;j++){
   gaps[j]=k[j+1]-k[j];slopes[j]=(phase[j+1]-phase[j])/gaps[j];
  }
  for(int j=1;j<6;j++){
   double w1=2*gaps[j]+gaps[j-1],w2=gaps[j]+2*gaps[j-1];
   tangent[j]=(w1+w2)/(w1/slopes[j-1]+w2/slopes[j]);
  }
  auto border=[&](int i,int j){return max(0.,((2*gaps[i]+gaps[j])*slopes[i]-gaps[i]*slopes[j])/(gaps[i]+gaps[j]));};
  tangent[0]=border(0,1);tangent[6]=border(5,4);
 }
 double sample(double dt)const{
  for(int i=1;i<7;i++)if(dt<k[i]){
   double gap=k[i]-k[i-1],x=clamp((dt-k[i-1])/gap,0.,1.);
   return phase[i-1]+(phase[i]-phase[i-1])*x*x*(3-2*x)
    +gap*x*(1-x)*((1-x)*tangent[i-1]-x*tangent[i]);
  }
  return phase[6];
 }
 static float ease(double t,double a,double b){
  auto x=clamp((t-a)/(b-a),0.,1.);return float(x*x*x*(10+x*(-15+6*x)));
 }
 bool once(U bit,double t,double markerTime){
  if(t<markerTime||(fired&bit))return false;
  fired|=bit;return true;
 }
 static void screen(P n,int state){
  static P ids[5]{};
  P panels[5]{};
  for(int i=0;i<5;i++){
   char label[24];sprintf_s(label,"WFS_LCD%d",i);
   panels[i]=Arm::lookup(n,label,ids[i]);
   if(!accessible(panels[i],0x110,true)||!Arm::under(panels[i],n)){
    record("[WFS][SCREEN] missing %s",label);return;
   }
  }
  for(int i=0;i<5;i++)Render511::visible(panels[i],false);
  Render511::visible(panels[state],true);
  record("[WFS][SCREEN] selected=%d flag=%u pixels=UNKNOWN",state,mem<U>(panels[state],0x108)&1);
 }
 static void dial(P n,float a){
  static P id512{};
  P d=Arm::lookup(n,"WFS_PDA_Dial",id512);
  if(!accessible(d,0x110,true)||!Arm::under(d,n))return;
  // Baked dial pivot has identity rotation. Absolute angle, no accumulation.
  auto &r=mem<Arm::Native>(d,0x30);
  float c=cosf(a),s=sinf(a);
  r.x={c,0,s};r.y={0,1,0};r.z={-s,0,c};
  Gesture::Part::refresh(d);
 }
 void reset(P n){
  if(n){screen(n,0);dial(n,0);}
  ++cycle;epoch=next=report=0;angle=0;fired=0;touchedAt=0;hover=lifted=false;lcd=0;
  referenceRC=atPanelRC=withdrawnRC=false;
  seeded=started=dialSeen=contact=false;
 }
 bool observe(P fp,P n,double t,double dt,double u){
  if(t<next)return true;
  next=t+(u>1.12&&u<2.1?.003:.016);
  if(!fp||!n)return false;
  P leftRC=Arm::locate(fp,5);
  if(!leftRC||mem<P>(n,0x28)!=leftRC||Render511::find(leftRC,0)!=n)return false;
  static P rightKey{};
  auto pad=Arm::read(n),finger=Arm::read(Arm::lookup(fp,"RArm_Finger23",rightKey));
  if(!pad.ok())return false;
  auto tip=finger.ok()?pad.axes.inverse(finger.p-pad.p)*(1.f/pad.scale):pd04::Vec{999,999,999};
  if(!seeded){origin=pad.p;seeded=true;}
  if(!started&&u>.28&&u<1.1&&(pad.p-origin).length()>3){
   started=true;record("[WFS][MOTION] left movement observed elapsed=%.3f playback phase=estimated",dt);
  }
  if(finger.ok()&&u>.66&&u<1.36&&(tip-pd04::Vec{6.51f,-1.75f,2.73f}).length()<2.35f)dialSeen=true;
  if(finger.ok()&&dt<2.5)observeGestureRC(tip,u);
  if(finger.ok()&&started&&dialSeen&&u>1.13&&u<2.1){
   auto centre=tip+pad.axes.inverse(finger.axes.x)*(.93f*finger.scale/pad.scale);
   if(tapSample(centre,t))record("[WFS][TAP] contact proxy x=%.3f y=%.3f z=%.3f elapsed=%.3f",centre.x,centre.y,centre.z,dt);
  }
  if(t>=report){
   report=t+.14;
   record("[WFS][MOTION] cycle=%d elapsed=%.3f phaseEstimate=%.3f leftMove=%d tip=%.2f,%.2f,%.2f dialNear=%d tap=%d lifted=%d",cycle,dt,u,started,tip.x,tip.y,tip.z,dialSeen,contact,lifted);
  }
  return true;
 }
};

