// First-person transition only. NiAVObject::flags is 64-bit. Own only AppCulled.
// F4SE 0.7.9 NiObjects, BSGeometry, BSSkin. Retain modified shapes until release.
struct ArmMask517 {
 enum { Left=1,Right=2,Weapon=4 };
 struct Entry {P shape{},del{};};
 Entry saved[96]{};
 int used{},budget{},found{},visible{},unexpected{},overrides{},reopened{},missing{};
 bool gunOnly{};
 ArmMask517* sleeve522{};
 P sample522[3]{};
 bool pending{},complete{},failed{};
 P bones[10]{},terminalRoot{},weaponRoot{},weaponAlt{};
 static int classify(const Array& list,const P* targets){
  if(!list.sane()||!list.size||list.size>512||!accessible(P(list.data),list.size*sizeof(P)))return 0;
  int mask=0;
  for(U i=0;i<list.size;i++)if(list.data[i])
   for(int j=0;j<10;j++)if(targets[j]==list.data[i])mask|=j<5?Left:Right;
  return mask;
 }
 static bool culled(P n){return (mem<U>(n,0x108)&1)!=0;}
 static void set(P n,bool hide){
  auto word=reinterpret_cast<volatile LONG*>(n+0x108);
  if(hide)InterlockedOr(word,1);else InterlockedAnd(word,~1L);
 }
 void own(P n,P del,int kind){
  if(culled(n))return; // Pre-hidden nodes stay owned by the engine.
  for(int i=0;i<used;i++)if(saved[i].shape==n){
   ++reopened;unexpected|=kind;set(n,true);return;
  }
  if(!del||used>=96){failed=true;return;}
  InterlockedIncrement(reinterpret_cast<volatile LONG*>(n+8));
  saved[used++]={n,del};
  if(pending)unexpected|=kind;
  set(n,true);++overrides;
 }
 void visit(P n,int depth,bool weapon,bool parentHidden,bool enforce){
  if(!n||n==terminalRoot)return;
  if(depth>36||--budget<0){failed=true;return;}
  if(!Arm::readable.has(n,0x110))return;
  // Never propagate weapon classification through a shared arm joint.
  for(auto bone:bones)if(n==bone)weapon=false;
  weapon=weapon||n==weaponRoot||n==weaponAlt;
  if(Render511::node(n)){
   if(!Arm::readable.has(n,0x138))return;
   auto children=mem<P>(n,0x128);
   auto size=mem<uint16_t>(n,0x132);
   if(!size)return;
   if(size>1024||size>mem<uint16_t>(n,0x130)||!Arm::readable.has(children,8ull*size)){failed=true;return;}
   bool hidden=parentHidden||culled(n);
   for(int i=0;i<size&&budget>0;i++)visit(mem<P>(children,8*i),depth+1,weapon,hidden,enforce);
   return;
  }
  auto geo=Render511::slot(n,8);
  if(!geo||reinterpret_cast<P(*)(P)>(geo)(n)!=n||!accessible(n,0x148,true))return;
  P skin=mem<P>(n,0x140);
  int kind=weapon?Weapon:0;
  if(Arm::readable.has(skin,0x50))kind|=classify(mem<Array>(skin,0x10),bones);
  if(!kind)return;
  found|=kind;
  for(int i=0;i<3;i++)if((kind&(1<<i))&&!sample522[i])sample522[i]=n;
  // One traversal. Never retain the prop, parent nodes or mixed weapon skins.
  if(enforce&&sleeve522&&!weapon&&!parentHidden&&(kind&3)){
   sleeve522->own(n,Render511::slot(n,1),kind);
   sleeve522->pending=sleeve522->used!=0;
  }
  if(enforce&&eligible(kind,gunOnly))own(n,Render511::slot(n,1),kind);
  if(!parentHidden&&!culled(n))visible|=kind;
 }
 static bool eligible(int kind,bool guns){
  return guns?kind==Weapon:(!(kind&Weapon)&&(kind&3)!=0);
 }
 bool scan(P fp,bool enforce){
  found=visible=unexpected=0;failed=false;for(auto &sample:sample522)sample=0;
  if(!fp)return false;
  Arm::readable={};
  for(int i=0;i<10;i++)bones[i]=Pose514::resolveBone(fp,i);
  terminalRoot=Render511::find(fp,0);weaponRoot=Render511::find(fp,6);weaponAlt=Render511::find(fp,7);
  int was=used;
  budget=2048;visit(fp,0,false,false,enforce);
  if(enforce){
   if(!pending||used!=was)record("[WFS][MASK] retained=%d foundLRW=%d unexpected=%d overrides=%d",used,found,unexpected,overrides);
   pending=true;
  }
  return budget>0&&!failed;
 }
 // These shapes are retained until restore. No tree traversal on repeated samples.
 void maintain521(){
  if(!pending||complete)return;
  for(int i=0;i<used;i++)if(!culled(saved[i].shape)){
   ++reopened;set(saved[i].shape,true);
  }
 }
 void restore(){
  if(pending)record("[WFS][MASK] restore=%d reopened=%d overrides=%d",used,reopened,overrides);
  while(used){
   auto e=saved[--used];set(e.shape,false);
   if(InterlockedDecrement(reinterpret_cast<volatile LONG*>(e.shape+8))==0)
    reinterpret_cast<void(*)(P)>(e.del)(e.shape);
   saved[used]={};
  }
  pending=false;complete=true;
 }
};
