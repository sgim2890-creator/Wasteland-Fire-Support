#pragma once
// Same read-only equipped stack layout as WTA 3.1 on 1.11.240. Never write item data.
struct Equipped507 {
 U form{},rounds{};P instance{};bool magazine{};
 const char* fault="none";
 // The visual quest never selects an inventory item. Track the whole
 // equipment set; only the old inventory route requires a unique weapon.
 struct Entry{U id{},ammo{};P ref{};bool known{};};
 Entry entries[16]{};
 U count{};
 bool sameSet(const Equipped507& other,bool ammo=false)const{
  if(count!=other.count||form!=other.form||instance!=other.instance)return false;
  for(U i=0;i<count;++i){
   auto& a=entries[i];auto& b=other.entries[i];
   if(a.id!=b.id||a.ref!=b.ref||(ammo&&a.known&&(!b.known||a.ammo!=b.ammo)))return false;
  }
  return true;
 }
 bool read(P p,bool visual=false){
  *this={};
  auto fail=[&](const char* why){fault=why;return false;};
  if(!accessible(p,0x308))return fail("player");
  P proc=mem<P>(p,0x300);if(!accessible(proc,16))return fail("process");
  P high=mem<P>(proc,8);if(!accessible(high,0x2a0))return fail("high_process");if(mem<P>(high,0x280))return fail("equipment_guard_280");
  auto list=mem<Array>(high,0x288);
  if(!list.sane()||list.size>16||(list.size&&!accessible(P(list.data),list.size*40ull)))return fail("equipment_list");
  for(U i=0;i<list.size;i++){
   P item=P(list.data)+40*i,f=mem<P>(item,0);
   if(!accessible(f,0x20)||mem<BYTE>(f,0x1a)!=43)continue;
   if(count&&!visual)return fail("multiple_weapons");
   rounds=0;magazine=false;
   form=mem<U>(f,0x14);instance=mem<P>(item,8);
   P info=instance?instance:f+0x198,e=mem<P>(item,0x20);
   if(accessible(info,0x138)&&mem<BYTE>(info,0x137)==9&&accessible(e,0x1c)&&mem<P>(e,0x10)){
    rounds=mem<U>(e,0x18);magazine=rounds<100000;
   }
   Entry entry{form,rounds,instance,magazine};
   U pos=count++;
   while(pos){
    auto& prev=entries[pos-1];
    if(prev.id<entry.id||(prev.id==entry.id&&prev.ref<entry.ref))break;
    if(prev.id==entry.id&&prev.ref==entry.ref&&prev.ammo<=entry.ammo)break;
    entries[pos]=prev;--pos;
   }
   entries[pos]=entry;
  }
  if(count){
   // Representative for logging only. ActionSheath/Draw use the actor.
   const auto& first=entries[0];
   form=first.id;instance=first.ref;rounds=first.ammo;magazine=first.known;
  }
  return true;
 }
 bool matches(const Equipped507& after)const{
  return form==after.form&&(!magazine||(after.magazine&&rounds==after.rounds));
 }
};
struct PropChannel {
 P slots[5]{};U form{};float token{},beat{};bool sent{};
 bool bind(bool visual=false){
  P dh=ptr(0x30e7100);if(!accessible(dh,0x68+24*44))return false;
  static U hints[6]{};ReadRegions region;
  static constexpr const char* visualNames[]={"WFS519_Request","WFS519_Status","WFS519_Pulse","WFS519_Mode","WFS519_Replay"};
  static constexpr const char* propNames[]={"WFS507_Request","WFS507_Status","WFS507_Pulse","WFS507_Mode","WFS507_Replay"};
  for(int i=0;i<5;i++){
   const char* lookupName=visual?visualNames[i]:propNames[i];
   slots[i]=findForm(mem<Array>(dh,0x68+24*11),hints[i],region,[&](P a){
    if(!region.has(a,0x38)||mem<BYTE>(a,0x1a)!=11)return false;
    P n=mem<P>(a,0x20);return accessible(n,strlen(lookupName)+1)&&!strcmp((const char*)n,lookupName);
   });
   if(!slots[i])return false;
  }
  form=mem<U>(slots[0],0x14)-5;
  if((form&0xfff)!=0x800||!valid())return false;
  if(visual)return true; // Dedicated globals offset from ACTI, no WEAP lookup.
  return findForm(mem<Array>(dh,0x68+24*43),hints[5],region,[&](P a){
   return region.has(a,32)&&mem<BYTE>(a,0x1a)==43&&mem<U>(a,0x14)==form;
  })!=0;
 }
 bool valid()const{
  for(U i=0;i<5;i++)if(!accessible(slots[i],0x38,true)||mem<U>(slots[i],0x14)!=form+5+i||mem<BYTE>(slots[i],0x1a)!=11)return false;
  return true;
 }
 float& value(int i){return mem<float>(slots[i],0x30);}
 void start(U sid,int terminalClip507){
  token=float(1+(sid%1000000));value(4)=0;value(3)=float(terminalClip507);value(2)=0;value(0)=token;sent=true;
 }
 void end(){if(sent&&valid()&&value(0)==token)value(0)=0;sent=false;}
};
struct Motion507 {
 // Offline HKX Weapon channel in RArm_Hand local space. Never drive either arm.
 static constexpr pd04::Vec curve[]={
#include "motion507.inc"
 };
 int frame=-1,samples{};double lastMove{};float residual{};
 bool observe(pd04::Vec p,double t,bool holding){
  float best=1e6f;int nearest=-1;
  int lo=max(0,frame-1),hi=frame<0?21:min(holding?24:68,frame+9);
  for(int k=lo;k<=hi;k++){
   float dist=(p-curve[k]).length();
   if(dist<best){nearest=k;best=dist;}
  }
  residual=best;
  if(best>.85f||nearest<0)return false;
  if(nearest>frame){frame=nearest;++samples;lastMove=t;}
  return true;
 }
};
struct Accessory {
 using Joint=FieldRig::Joint;
 Joint nodes[7]{};Gesture::Part dial;
 int lcd=-1;bool shown{};
 bool bind(P fp){
  static P ids[8]{};
  static const char* propNames[]={"WFS_Terminal_Root","WFS_LCD0","WFS_LCD1","WFS_LCD2","WFS_LCD3","WFS_LCD4","WEAPON"};
  for(int i=0;i<7;i++)if(!nodes[i].bind(fp,propNames[i],ids[i]))return false;
  if(!dial.resolve(fp,"WFS_PDA_Dial",ids[7]))return false;
  P body=nodes[0].node;
  for(int i=1;i<=5;i++)if(mem<P>(nodes[i].node,0x28)!=body)return false;
  return Arm::under(body,nodes[6].node)&&mem<P>(dial.node,0x28)==body&&Arm::under(nodes[6].node,Arm::locate(fp,6));
 }
 bool valid(P fp)const{
  for(auto& j:nodes)if(!j.valid(fp))return false;
  return dial.node&&dial.path.resolve(fp)==dial.node;
 }
 void screen(int target){
  if(target==lcd)return;
  for(int i=1;i<6;i++)mem<U>(nodes[i].node,0x108)|=1u;
  mem<U>(nodes[target+1].node,0x108)&=~1u;
  lcd=target;record("[WFS][SCREEN] mesh=%d flags=VERIFIED pixels=UNKNOWN",lcd);
 }
 void reveal(){
  if(shown)return;
  mem<U>(nodes[0].node,0x108)&=~1u;shown=true;
  record("[WFS][MODEL] root unculled pixels=UNKNOWN");
 }
 void hide(P fp){
  dial.undo(fp);
  if(shown&&nodes[0].valid(fp))mem<U>(nodes[0].node,0x108)|=1u;
  shown=false;
 }
};


