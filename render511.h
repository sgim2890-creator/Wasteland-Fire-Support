// Only the private subtree from this instance of the equipped WEAP may move.
// NiNode ABI from F4SE 0.7.9. Run on the existing game task, never the input timer.
struct Render511 {
 bool active{},attach{},cube{},down{},switchDown{},moved{},tried{},second{},exiting{};
 P object{},source{},hand{};
 Arm::Native original{};
 double next{},replay{},first{},stamp{};
 static P find(P fp,int i){
  static P probeKeys[9]{};
  static const char* probeNames[]={"WFS_Terminal_Root","WFS_Device","WFS_Cube","WFS_Source","WFS_PDA_Body","WFS_Beacon","Weapon","WEAPON","WFS_PDA_Screen0"};
  return fp?Arm::lookup(fp,probeNames[i],probeKeys[i]):0;
 }
 void init(){
  active=Config::debugFlag("HoldOnH","RenderProbe","false");
  if(!active)return;
  attach=Config::debugFlag("LeftHandMount","RenderProbe");
  cube=Config::debugFlag("ShowCube","RenderProbe","false");
  down=(!ticket::localSelector()&&held(cfg.RequestKey));
  record("[WFS][RENDER] HOLD active left=%d cube=%d fallback=OFF support=OFF",attach,cube);
 }
 bool cancel(){
  bool h=(!ticket::localSelector()&&held(cfg.RequestKey));exiting|=h&&!down;down=h;return exiting;
 }
 static P slot(P n,int k){
  if(!accessible(n,0x110)||!accessible(mem<P>(n),0x40*8))return 0;
  P fn=mem<P>(mem<P>(n),8*k);
  return fn>=Arm::base()&&fn<Arm::base()+0x2440000&&executable(fn)?fn:0;
 }
 static bool node(P n){
  auto f=slot(n,3);return f&&reinterpret_cast<P(*)(P)>(f)(n)==n;
 }
 static bool move(P child,P from,P to,const Arm::Native &pose){
  if(!node(from)||!node(to)||!node(child)||!accessible(child,0x110,true)||
     Arm::under(to,child)||mem<P>(child,0x28)!=from||from==to)return false;
  auto pop=slot(from,0x3c),push=slot(to,0x3a),undo=slot(from,0x3a),del=slot(child,1);
  if(!pop||!push||!undo||!del)return false;
  auto old=mem<Arm::Native>(child,0x30);
  P retained{};
  reinterpret_cast<void(*)(P,P,P*)>(pop)(from,child,&retained);
  if(retained!=child){record("[WFS][RENDER] DetachChild failed out=%p",(void*)retained);return false;}
  if(!mem<P>(child,0x28)){
   mem<Arm::Native>(child,0x30)=pose;
   reinterpret_cast<void(*)(P,P,bool)>(push)(to,child,true);
  }
  bool ok=mem<P>(child,0x28)==to;
  if(!mem<P>(child,0x28)){
   mem<Arm::Native>(child,0x30)=old;
   reinterpret_cast<void(*)(P,P,bool)>(undo)(from,child,true);
  }
  if(mem<P>(child,0x28))Gesture::Part::refresh(child);
  // Release precisely the NiPointer returned by DetachChild.
  if(InterlockedDecrement(reinterpret_cast<volatile LONG*>(retained+8))==0)
   reinterpret_cast<void(*)(P)>(del)(retained);
  return ok;
 }
 static void visible(P n,bool show){
  if(!accessible(n,0x110,true))return;
  auto &flags=mem<U>(n,0x108);
  flags=show?flags&~1u:flags|1u;
 }
 void finish(P fp){
  if(!active||!object)return;
  bool live=fp&&find(fp,0)==object&&Arm::under(object,fp);
  if(live){
   visible(find(object,1),true);visible(find(object,2),false);
   if(moved&&mem<P>(object,0x28)==hand&&Arm::locate(fp,5)==hand){
    bool back=find(fp,3)==source&&Arm::under(source,fp)&&move(object,hand,source,original);
    if(!back&&find(hand,0)==object&&mem<P>(object,0x28)==hand&&node(hand)){
     auto remove=slot(hand,0x3d);
     if(remove)reinterpret_cast<void(*)(P,P)>(remove)(hand,object);
    }
    record("[WFS][RENDER] returned=%d stillOnHand=%d",back,find(hand,0)==object);
   }
  }
  record("[WFS][RENDER] cleanup live=%d observedSpan=%.3f pixels=UNKNOWN",live,stamp-first);
  object=0;moved=false;
 }
 static int hidden(P n){
  for(int i=0;i<48&&Arm::readable.has(n,0x110);++i,n=mem<P>(n,0x28))
   if(mem<U>(n,0x108)&1)return i;
  return -1;
 }
 static void reportPose(const char* label,P n,int off){
  auto q=Arm::read(n,off);auto a=q.axes;
  record("[WFS][RENDER] %s xyz=%.2f,%.2f,%.2f scale=%.4f X=%.3f,%.3f,%.3f Y=%.3f,%.3f,%.3f Z=%.3f,%.3f,%.3f",label,q.p.x,q.p.y,q.p.z,q.scale,a.x.x,a.x.y,a.x.z,a.y.x,a.y.y,a.y.z,a.z.x,a.z.y,a.z.z);
 }
 static void projection(P n){
  P pc=camera();if(!accessible(pc,0x170))return;
  auto eye=Arm::read(mem<P>(pc,0x20)),world=Arm::read(n);
  float f=mem<float>(pc,0x16c);RECT rc{};
  if(!eye.ok()||!world.ok()||!(f>25&&f<145)||!GetClientRect(game,&rc)||rc.bottom<=0){record("[WFS][RENDER] projection=UNKNOWN");return;}
  auto v=eye.axes.inverse(world.p-eye.p);
  float z=v.y*tanf(f*.00872664626f);
  float x=z>0?.5f+.5f*v.x/z:-1.f,y=z>0?.5f-.5f*v.z*float(rc.right)/float(rc.bottom)/z:-1.f;
  record("[WFS][RENDER] eye=%.2f,%.2f,%.2f centerEstimate=%.3f,%.3f inside=%d fov=%.1f nearClip=UNKNOWN pixels=UNKNOWN",v.x,v.y,v.z,x,y,x>=0&&x<=1&&y>=0&&y<=1,f);
 }
 void mountGrip(P n,P left){
   // inverse(pad^-1 * LArm_Hand) from bake507.py, constant for the full clip.
   const Arm::Native grip=
#include "grip514.inc"
   ;
   moved=move(n,source,left,grip);
   // Infer actual storage from the translated child, once after native Update.
   if(moved){
    auto parentPose=Arm::read(left),childPose=Arm::read(n);
    if(parentPose.ok()&&childPose.ok()){
     auto delta=(childPose.p-parentPose.p)*(1.f/parentPose.scale);
     float cols=(parentPose.axes.apply(grip.p)-delta).length(),rows=(parentPose.axes.inverse(grip.p)-delta).length();
     record("[WFS][RENDER] matrix residual columns=%.4f rows=%.4f",cols,rows);
     if(rows<.03f&&cols>.1f){
      auto &r=mem<Arm::Native>(n,0x30);
      r.x={grip.x.x,grip.y.x,grip.z.x};r.y={grip.x.y,grip.y.y,grip.z.y};r.z={grip.x.z,grip.y.z,grip.z.z};
      Gesture::Part::refresh(n);
     }
    }
   }
 }
 void sample(P fp,double t,U form){
  bool key=held(VK_CONTROL)&&held(VK_F8);
  bool change=key&&!switchDown;switchDown=key;
  if(change){cube=!cube;next=0;}
  if(t<next)return;
  P n=find(fp,0),left=Arm::locate(fp,5),weaponNode=find(fp,6);
  if(!weaponNode)weaponNode=find(fp,7);
  if(!n||!Arm::under(n,fp)){
   static P flareKey{};
   P flare=Arm::lookup(fp,"FlaregunReceiver",flareKey);
   if(flare){record("[WFS][RENDER] pistol marker=%p hiddenDepth=%d",(void*)flare,hidden(flare));projection(flare);}
   record("[WFS][RENDER] form=%08X root=ABSENT previous=%p Weapon=%p LArm_Hand=%p",form,(void*)object,(void*)weaponNode,(void*)left);
   next=t+(object?1.:.25);return;
  }
  if(object&&object!=n){record("[WFS][RENDER] root replaced old=%p new=%p",(void*)object,(void*)n);finish(fp);tried=false;second=false;}
  if(!object){object=n;first=t;reportPose("original",n,0x30);}
  stamp=t;
  P deviceNode=find(n,1),box=find(n,2);
  if(attach&&!tried&&deviceNode&&box&&left&&Arm::under(left,fp)&&find(fp,3)==mem<P>(n,0x28)){
   source=mem<P>(n,0x28);hand=left;original=mem<Arm::Native>(n,0x30);tried=true;
   mountGrip(n,left);
   record("[WFS][RENDER] hand attach=%d source=%p target=%p",moved,(void*)source,(void*)left);
   second=false;
  }
  if(deviceNode&&box&&(change||!second)){
   visible(deviceNode,!cube);visible(box,cube);Gesture::Part::refresh(n);
  }
  P shape=find(n,cube?5:4);
  static const char* probeNames[]={"Body","Trim","Metal","Knurl","Drum","Cap","Index","Buttons","LED","Antenna","Screen0","Screen1","Screen2","Screen3","Screen4"};
  static P probeKeys[15]{};int count=0;
  for(int i=0;i<15;i++){char label[64];sprintf_s(label,"WFS_PDA_%s",probeNames[i]);P s=Arm::lookup(n,label,probeKeys[i]);auto fn=slot(s,8);if(fn&&reinterpret_cast<P(*)(P)>(fn)(s))++count;}
  record("[WFS][RENDER] form=%08X asset=Weapons/WFS/Terminal.nif marker=%d elapsed=%.3f root=%p parent=%p hand=%p handChild=%d geometry=%d/15 cube=%d shape=%p hiddenDepth=%d radius=%.3f",form,!!deviceNode,t-first,(void*)n,(void*)mem<P>(n,0x28),(void*)left,left&&mem<P>(n,0x28)==left,count,cube,(void*)shape,shape?hidden(shape):-2,mem<float>(n,0xbc));
  reportPose("local",n,0x30);reportPose("world",n,0x70);projection(n);
  next=second?t+(t-first<2.3?.2:1.):t;second=true;
 }
};


