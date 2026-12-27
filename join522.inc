// Short native-clip handoff. Neither sample validity nor shape detection gates PlayIdle.
ArmMask517 sleeves522{};
bool bridge522{},raise522{},preparedArmRC2{};
static bool holdRC2(bool stowed,bool waiting,double elapsed){
 return stowed&&waiting&&elapsed>=0&&elapsed<.24;
}
double sleeveAt522{},riseAt523{};
void endBridge522(){
 bridge522=false;
 sleeves522.restore();
 pose514.release(liveRoot());
}
Arm::Path traces522[3]{};
Arm::Native last522[2]{};
bool prior522[2]{};
unsigned seq522{};
double stamp522{};
Arm::Native gunLast523[2]{};
P gunNode523[2]{};
void sampleGun523(const char* src523){
 for(int k523=0;k523<2;++k523){
  P n523=Render511::find(root,6+k523);
  if(!n523||!Arm::read(n523).ok()||!Arm::read(n523,0x30).ok()){
   gunNode523[k523]=0;continue;
  }
  auto current523=mem<Arm::Native>(n523,0x70);
  char q523[80],local523[80];
  quat516(q523,sizeof q523,current523);
  quat516(local523,sizeof local523,mem<Arm::Native>(n523,0x30));
  bool valid523=gunNode523[k523]==n523;
  record("[WFS][GUN] sample=%u src=%s node=%d t=%.5f world=%.4f,%.4f,%.4f q=%s localQ=%s move=%.4f deg=%.4f masked=%d pose=%d rise=%d vm=%d writer=UNKNOWN render=UNKNOWN",
   seq522,src523,k523,now()-started,current523.p.x,current523.p.y,current523.p.z,q523,local523,
   valid523?(current523.p-gunLast523[k523].p).length():-1.f,valid523?angle522(current523,gunLast523[k523]):-1.f,
   mask517.used,int(pose514.applied),int(raise522),vm);
  gunNode523[k523]=n523;gunLast523[k523]=current523;
 }
}
void cacheJoin522(){
 for(int i=0;i<3;i++){
  traces522[i].count=0;
  if(mask517.sample522[i])traces522[i].capture(root,mask517.sample522[i]);
 }
}
static float angle522(const Arm::Native &a,const Arm::Native &b){
 return acosf(clamp((a.x.dot(b.x)+a.y.dot(b.y)+a.z.dot(b.z)-1.f)*.5f,-1.f,1.f))*57.2957795f;
}
void sampleJoin522(double t,const char* source522){
 if(!trace518||!visual519||!liveRoot())return;
 if(act512.epoch&&!restoring&&t-act512.epoch>.85&&t-act512.epoch<2.03)return;
 Arm::readable={};
 auto visible522=[](P n){return n?(Render511::hidden(n)<0?"yes":"no"):"UNKNOWN";};
 double measured522=now();
 ++seq522;
 sampleGun523(source522);
 record("[WFS][JOIN] sample=%u src=%s dt=%.5f gapMs=%.3f vm=%d stage=%s L=%s R=%s gun=%s attached=%d pad=%s low=%d raise=%d renderFrame=UNKNOWN",
 seq522,source522,measured522-started,stamp522?(measured522-stamp522)*1000.:0.,vm,state518(),
 visible522(traces522[0].resolve(root)),visible522(traces522[1].resolve(root)),visible522(traces522[2].resolve(root)),
 render.moved,visible522(held519?Render511::find(held519,4):0),bridge522,raise522);
 stamp522=measured522;
 for(int i=0;i<2;i++){
  P hand522=Arm::locate(root,5+i);
  if(!hand522||!Arm::read(hand522).ok()||!Arm::read(hand522,0x30).ok()){prior522[i]=false;continue;}
  auto pose522=mem<Arm::Native>(hand522,0x70);
  char q522[80],local522[80];
  quat516(q522,sizeof q522,pose522);quat516(local522,sizeof local522,mem<Arm::Native>(hand522,0x30));
  record("[WFS][JOIN] sample=%u hand=%c world=%.3f,%.3f,%.3f q=%s localQ=%s prior=%d move=%.3f deg=%.3f",
   seq522,i?'R':'L',pose522.p.x,pose522.p.y,pose522.p.z,q522,local522,int(prior522[i]),
   prior522[i]?(pose522.p-last522[i].p).length():0.f,prior522[i]?angle522(pose522,last522[i]):0.f);
  last522[i]=pose522;prior522[i]=true;
 }
}
