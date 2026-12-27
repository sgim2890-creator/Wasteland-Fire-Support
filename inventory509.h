#pragma once
// Fallout 4 1.11.240. BGSInventoryList::items and lock per F4SE 0.7.9.
// Read only. No engine pointer leaves the lock.
struct Inventory509 {
 int units{},stacks{},equippedUnits{};
 bool read(P actor509,U id509){
  *this={};
  if(!id509||!accessible(actor509,0x100))return false;
  P list509=mem<P>(actor509,0xf8);
  if(!accessible(list509,0x80)||!accessible(list509+0x78,8,true))return false;
  struct ReadLease {
   P address;
   explicit ReadLease(P a):address(a){call<void>(0x1659400,address);}
   ~ReadLease(){call<void>(0x16596d0,address);}
  } lease509(list509+0x78);
  auto items=mem<Array>(list509,0x58);
  if(!items.sane()||items.size>32768||(items.size&&!accessible(P(items.data),size_t(items.size)*16)))return false;
  for(U i=0;i<items.size;i++){
   P slot=P(items.data)+i*16,f=mem<P>(slot);
   if(!f)continue;
   if(!accessible(f,0x20))return false;
   if(mem<U>(f,0x14)!=id509)continue;
   if(mem<BYTE>(f,0x1a)!=43)return false;
   for(P stack=mem<P>(slot,8);stack;stack=mem<P>(stack,0x10)){
    if(!accessible(stack,0x26)||++stacks>256)return false;
    int n=mem<int>(stack,0x20);
    if(n<1||n>100000)return false;
    units+=n;
    if(mem<WORD>(stack,0x24)&7)equippedUnits+=n;
   }
  }
  return true;
 }
 bool uniqueEquipped()const{return units==1&&stacks==1&&equippedUnits==1;}
};

