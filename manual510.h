#pragma once
namespace manual510 {
const bool enabled=Config::debugFlag("Enabled","ManualEquipment","false");
const bool grant=Config::debugFlag("AutoGrant","ManualEquipment","false");
const bool compare=Config::debugFlag("GrantComparisonPair","ManualEquipment","false");
constexpr U offsets[]={0,11,12};
constexpr const char* labels[]={"[WFS] 전술 지원 PDA","[WFS TEST] 장착 검증용","[WFS TEST] 전술 지원 PDA"};
int which(U origin,U form){
 for(int i=0;i<3;i++)if(origin&&form==origin+offsets[i])return i;
 return -1;
}
struct Sample {
 int before=-1,after=-1,last=-1;
 double delay{},next{};
 bool pending{},delayed{},done{};
};
struct Monitor {
 terminal::PropChannel channel;
 Sample rows[3];
 Ownership combat;
 U equippedID{};
 int cursor{},selected=-1;
 bool tried{},bound{},guardError{},reported{},model{},missing{};
 double next{},scan{},sent{},mounted{},modelNext{};
 void reset(){
  if(combat.layer||combat.locked)combat.restore();
  if(combat.locked)return;
  *this=Monitor{};
 }
 void failure(int i,const char* why){
  record("[WFS][MANUAL] FAILED index=%d reason=%s RemovalReason=none",i,why);
  char line[224];sprintf_s(line,"%s %s",i>=0?labels[i]:"PDA",why);notify(line);
 }
 bool bind(){
  if(!channel.bind())return false;
  P dh=ptr(0x30e7100);
  if(!accessible(dh,0x68+24*44))return false;
  static U hints[3]{};
  ReadRegions regions;
  for(int i=0;i<3;i++){
   U target=channel.form+offsets[i];
   P f=findForm(mem<Array>(dh,0x68+24*43),hints[i],regions,[&](P a){
    return regions.has(a,32)&&mem<BYTE>(a,0x1a)==43&&mem<U>(a,0x14)==target;
   });
   if(!f)return false;
   record("[WFS][MANUAL] PluginName=WFS_Terminal.esp LocalFormID=%03X RuntimeFormID=%08X FormType=WEAP(43) DisplayName=%s source=package",target&0xfff,target,labels[i]);
  }
  return true;
 }
 void sample(int i,const char* field,int qty){
  record("[WFS][MANUAL] RuntimeFormID=%08X %s=%d EquippedFormID=%08X RemovalReason=none",channel.form+offsets[i],field,qty,equippedID);
 }
 void observe(P p,double t){
  terminal::Equipped507 current;
  if(!current.read(p))return;
  int idx=which(channel.form,current.form);
  if(current.form!=equippedID){
   if(selected>=0)record("[WFS][MANUAL] previous=%08X EquippedFormID=%08X replacementSource=UNKNOWN RemovalReason=none",equippedID,current.form);
   equippedID=current.form;selected=idx;mounted=t;modelNext=0;model=missing=false;
   if(idx>=0){
    record("[WFS][MANUAL] EQUIP VERIFIED EquippedFormID=%08X manualOnly=1",current.form);
    notify(idx==1?"장착 검증용 무기 장착 확인":"PDA 장착 확인");
   }
  }
  if(idx<0){
   if(combat.layer||combat.locked)combat.restore();
   guardError=false;return;
  }
  if(!combat.ownsInput()||!combat.locked){
   if(combat.layer||combat.locked)combat.restore();
   if(!combat.locked&&combat.prepareLayer()){
    combat.layerMask&=0x40u;combat.layerOther=0;
    if(combat.blockLayer(0x40)){guardError=false;record("[WFS][MANUAL] combat input blocked");}
    else combat.restore();
   }
   if(!combat.locked&&!guardError){failure(idx,"공격 입력 차단 실패");guardError=true;}
  }
  if(t<modelNext||!accessible(p,0xb80))return;
  modelNext=t+.25;
  P c=camera(),fp=mem<P>(p,0xb78);
  if(!fp||!accessible(c,0xe8)||mem<P>(c,0x28)!=mem<P>(c,0xe0)||((mem<U>(p,0x134)>>1)&7)!=3){
   mounted=t;model=false;return;
  }
  using A=terminal::Arm;
  A::readable={};
  static P keys510[7]{};
  P parent=A::lookup(fp,"WEAPON",keys510[0]);
  P baseNode=idx==1?A::lookup(fp,"BatonLowHandle001",keys510[1]):A::lookup(fp,"WFS_Terminal_Root",keys510[2]);
  P mesh=idx==1?A::lookup(fp,"BatonLowHandle001:0",keys510[3]):A::lookup(fp,"WFS_PDA_Body",keys510[4]);
  P lcd=idx==1?0:A::lookup(fp,"WFS_PDA_Screen0",keys510[5]);
  P hand=A::lookup(fp,"RArm_Hand",keys510[6]);
  bool seen=baseNode&&mesh&&A::under(mesh,baseNode)&&(idx==1||(lcd&&A::under(lcd,baseNode)));
  if(seen!=model||(!seen&&!missing&&t-mounted>=2.)){
   record("[WFS][MANUAL] MODEL EquippedFormID=%08X root=%p mesh=%p screen=%p WEAPON=%p hand=%p underWeapon=%d underHand=%d attached=%.2fs visiblePixels=UNKNOWN",
    current.form,(void*)baseNode,(void*)mesh,(void*)lcd,(void*)parent,(void*)hand,parent&&baseNode&&A::under(baseNode,parent),hand&&baseNode&&A::under(baseNode,hand),t-mounted);
   if(seen)notify("1인칭 모델 로드 확인 (노드 기준)");
   else notify("1인칭 모델 노드 미확인");
   model=seen;missing=!seen;
  }
 }
 void poll(P p,double t){
  if(t<scan)return;
  scan=t+.2;
  for(int i=0;i<3;i++){
   auto& row=rows[i];
   if(!row.done||t<row.next)continue;
   row.next=t+(row.delayed?1.:.2);
   terminal::Inventory509 inv;
   if(!inv.read(p,channel.form+offsets[i]))continue;
   if(inv.units!=row.last){
    record("[WFS][MANUAL] RuntimeFormID=%08X countChanged=%d->%d EquippedFormID=%08X RemovalReason=UNKNOWN WFSRemove=0",channel.form+offsets[i],row.last,inv.units,equippedID);
    if(row.last>0&&!inv.units)notify("장비 수량 감소 감지 / 원인 미확인");
    row.last=inv.units;
   }
   if(!row.delayed&&t>=row.delay){sample(i,"InventoryCountDelayed",inv.units);row.delayed=true;}
  }
 }
 void run(double t,bool autoGrant=grant,bool comparison=compare){
  if(!ready||dead||!foreground())return;
  P p=player(),u=ptr(0x30e8930);
  if(!accessible(p,0xb80)||!mem<P>(p,0xb8)||!accessible(u,0x1f8)||mem<U>(u,0x1e0)||mem<U>(u,0x1e4)||mem<U>(u,0x1f0)||terminal::pipMenu()||terminal::menuBlocked())return;
  if(!tried){tried=true;notify("플러그인 로드 성공");next=t+.6;return;}
  if(!bound){
   if(t<next)return;
   next=t+3.;
   if(!(bound=bind())){if(!reported)failure(-1,"WEAP 또는 제어 레코드 누락");reported=true;return;}
   notify("PDA 레코드 검색 성공");next=t+.6;
  }
  observe(p,t);
  poll(p,t);
  if(cursor>=3||t<next)return;
  if(!channel.valid()){failure(cursor,"지급 채널 유실");cursor=3;return;}
  auto& row=rows[cursor];
  terminal::Inventory509 inv;
  if(!inv.read(p,channel.form+offsets[cursor])){
   if(row.before<0||t-sent>6){failure(cursor,"인벤토리 읽기 실패");cursor=3;}
   return;
  }
  if(row.before<0){
   row.before=inv.units;sample(cursor,"InventoryCountBefore",inv.units);
   if(!inv.units&&autoGrant&&(!cursor||comparison)){
    if(channel.value(0)!=0||channel.value(1)!=0){failure(cursor,"이전 임시 장비 세션 미정리");cursor=3;return;}
    channel.value(3)=-510;channel.value(4)=float(510+cursor);sent=t;row.pending=true;
    record("[WFS][MANUAL] AddItem REQUESTED RuntimeFormID=%08X",channel.form+offsets[cursor]);return;
   }
  }
  if(row.pending){
   int ack=int(channel.value(4));
   if(ack>=510&&ack<=520&&t-sent<6)return;
   if(ack==523&&!inv.units&&t-sent<2)return;
   channel.value(3)=0;channel.value(4)=0;
   record("[WFS][MANUAL] grantReply=%d elapsed=%.3f",ack,t-sent);
   if(ack==521&&row.before==0&&inv.units==1){
    notify(cursor==0?"전술 지원 PDA 지급 완료 / 보유량 1":cursor==1?"장착 검증용 지급 완료 / 보유량 1":"테스트 PDA 지급 완료 / 보유량 1");
    sample(cursor,"GrantVerified",1);
   }else if(ack==522&&inv.units>0)notify("이미 보유 / 추가 지급 생략");
   else failure(cursor,ack==-510?"모드에서 Form 조회 실패":ack==-511?"플레이어 준비 실패":ack==523?"지급 후 수량 불일치":ack==521?"엔진 보유량 미확인":"지급 스크립트 응답 시간 초과");
  }else if(!cursor&&inv.units>0)notify("전술 지원 PDA 보유 중 / 지급 생략");
  row.after=row.last=inv.units;sample(cursor,"InventoryCountAfter",row.after);
  row.delay=t+3.;row.done=true;++cursor;next=t+.6;
 }
};
inline Monitor monitor;
}

