#pragma once
// F4SE 0.7.9 GameInput.h, InputMap.h. Single producer/consumer on game thread.
namespace standalone {
struct WheelRC {
 struct Button {uintptr_t vt,device,type,next;uint32_t unknown,handled;uintptr_t control;uint32_t key,flags;float down,timer;};
 static_assert(sizeof(Button)==0x40 && offsetof(Button,key)==0x30 && offsetof(Button,handled)==0x24);
 // One detent can reach us as WM_INPUT, WM_MOUSEWHEEL and an engine button.
 // Match direction and ordinal over a short window. Keep multiple real detents.
 struct Pair { ULONGLONG at{}; unsigned seen[3]{}; } pairs[2]{};
 int fraction[2]{};
 unsigned windows{},rawCount{},camera{},early{};
 void notch(int step,unsigned source,ULONGLONG time){
  auto& pair=pairs[step>0];
  if(time-pair.at>55)pair={};
  pair.at=time;
  auto count=++pair.seen[source];
  for(unsigned n:pair.seen)if(n>count)return;
  for(unsigned i=0;i<3;++i)if(i!=source&&pair.seen[i]==count)return;
  delta+=step;claimed=true;
 }
 void wheelMessage(int amount,bool raw=false){
  if(raw)++rawCount;else ++windows;
  int& part=fraction[raw];
  part+=amount;
  while(abs(part)>=120){
   int sign=part>0?1:-1;
   notch(-sign,raw?2:1,GetTickCount64());part-=sign*120;
  }
 }
 int delta{};unsigned consumed{},offs{};bool eligible{},cancelled{},claimed{};
 bool filter(Button& e,bool down,bool focused){
  if(e.device!=1||e.type!=0||(e.key!=8&&e.key!=9)||!eligible||cancelled||!focused||!down)return false;
  if(e.down!=0){
   notch(e.key==8?-1:1,false,GetTickCount64());++consumed;
  }else ++offs;
  e.handled=1; // GameInput.h: continue only for 2
  e.down=0;e.timer=0;e.key=0xff;
  return true;
 }
 void end(bool lock){pairs[0]=pairs[1]={};fraction[0]=fraction[1]=delta=0;claimed=false;cancelled=lock;eligible=false;}
 static int choice(int index,int step,unsigned mask){
  for(int i=0;i<3;++i){index=(index+step+3)%3;if(!mask||(mask&(1u<<index)))break;}
  return index;
 }
} wheelRC;
}

namespace standalone {
// Same virtual slots and size as PlayerInputHandler. No game executable code patched.
struct ReceiverRC {
 virtual ~ReceiverRC()=default;
 virtual bool should(void* event){
  auto e=static_cast<WheelRC::Button*>(event);
  if(e&&e->device==1&&!e->type&&(e->key==8||e->key==9)&&GetCurrentThreadId()==gameThread&&
     wheelRC.eligible&&!ticket::token&&
     wheelRC.filter(*e,held(cfg.RequestKey),foreground())){
   ++wheelRC.early;return false;
  }
  return true;
 }
 virtual void kinect(void*){} virtual void device(void*){} virtual void stick(void*){}
 virtual void cursor(void*){} virtual void mouse(void*){} virtual void character(void*){}
 virtual void button(WheelRC::Button* e){
  if(!e||e->device!=1||e->type||GetCurrentThreadId()!=gameThread||!wheelRC.eligible||ticket::token)return;
  if(e->key==1&&e->down>0){wheelRC.end(true);return;}
  if(e->key==8||e->key==9)wheelRC.filter(*e,held(cfg.RequestKey),foreground());
 }
 virtual void other(){} virtual void other2(void*){}
 bool enabled=true;unsigned char pad[39]{};
} receiverRC,menuReceiver95;
static_assert(sizeof(ReceiverRC)==0x30);
struct SupportInput {
 bool pressed{},installed{};double since{},retry{};P controls{};unsigned reported{};
 static bool range(P ptrRC,size_t bytes){
  MEMORY_BASIC_INFORMATION mi{};
  return ptrRC>65535&&!(ptrRC&7)&&VirtualQuery((void*)ptrRC,&mi,sizeof mi)&&mi.State==MEM_COMMIT&&
   !(mi.Protect&(PAGE_GUARD|PAGE_NOACCESS))&&(mi.Protect&(PAGE_READWRITE|PAGE_WRITECOPY))&&
   bytes<=mi.RegionSize-(ptrRC-P(mi.BaseAddress));
 }
 bool attach(P pc,bool menu=false){
  // PlayerControls::inputEvents1. Mirrors tArray::Grow, using the matching game heap.
  struct List {P* data;U cap,pad,count,pad2;};
  auto offset=menu?0x18:0x90;
  P receiver=menu?P(&menuReceiver95):P(&receiverRC);
  if(!range(pc,offset+sizeof(List)))return false;
  auto& list=*reinterpret_cast<List*>(pc+offset);
  if(!list.count||list.count>list.cap||list.cap>512||!range(P(list.data),8ull*list.cap))return false;
  for(U i=0;i<list.count;i++)if(list.data[i]==receiver)return true;
  if(list.count==list.cap){
   if(menu)return false; // never grow the shared MenuControls list
   P heap=base+0x3E74AB0;
   auto fresh=reinterpret_cast<P*(*)(P,size_t,size_t,bool)>(base+0x1657DE0)(heap,(list.cap+8ull)*8,0,false);
   if(!fresh)return false;
   auto old=list.data;memcpy(fresh,old,8ull*list.count);list.data=fresh;list.cap+=8;
   reinterpret_cast<void(*)(P,P,bool)>(base+0x1658240)(heap,P(old),false);
  }
  memmove(list.data+1,list.data,8ull*list.count);
  list.data[0]=receiver;++list.count;
  return true;
 }
} receivers;
}
