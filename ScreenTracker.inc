#include "Corners.inc"
struct ScreenTracker{
 using V=pd04::Vec;
 Arm::Path path;
 P lastNode{};
 struct XY{float x,y;};
 XY q[4]{};
 const char* reason="not sampled";
 pd04::Vec relative{};bool poseValid{};
 float fov=0,handX=-1; Arm::Path handPath;
 bool fail(const char* why){reason=why;return false;}
 static bool valid(const XY* p){
  for(int i=0;i<4;i++){
   auto a=p[i],b=p[(i+1)%4],c=p[(i+2)%4];
   if(!(a.x>=0&&a.y>=0&&a.x<=1&&a.y<=1))return false;
   if(!((b.x-a.x)*(c.y-b.y)-(b.y-a.y)*(c.x-b.x)>.002f))return false;
  }
  return true;
 }
 bool track(float aspect){
  if(!Arm::first())return fail("not first person");
  P fp=Arm::root();if(!fp)return fail("no skeleton");
  P mesh=path.resolve(fp);
  if(!mesh){
   static P key{};
   P body=Arm::locate(fp,2);
   P screen=Arm::locate(body?body:fp,3);
   if(!screen)return fail("Screen missing");
   mesh=Arm::lookup(screen,"Screen:0",key);
   if(!mesh||Arm::mem(mesh,0x28)!=screen||!path.capture(fp,mesh))return fail("no Screen:0 path");
   if(lastNode!=mesh)record("[SCREEN] Screen:0 path validated");
   lastNode=mesh;
  }

  auto pc=Arm::mem(Arm::base()+0x30e6e58),camera=Arm::mem(pc,0x20);
  if(!camera)return fail("camera missing");
  auto eye=Arm::read(camera),face=Arm::read(mesh);
  fov=Arm::mem<float>(pc,0x16c);
  if(!(eye.ok()&&face.ok()&&fov>25&&fov<145&&aspect>.65&&aspect<5))return fail("camera/FOV");
  relative=eye.axes.inverse(face.p-eye.p);poseValid=true;
  if(Arm::mem<U>(mesh,0x108)&1)return fail("hidden mesh");
  for(U i=0;i<path.count;i++)if(Arm::mem<U>(path.links[i].parent,0x108)&1)return fail("hidden ancestor");
  float tanH=tanf(fov*.00872664626f);
  for(int i=0;i<4;i++){
   V p=eye.axes.inverse(face.point(lcd[i])-eye.p);
   if(!(p.y>1&&p.y<140))return fail("depth");
   q[i]={.5f+.5f*p.x/(p.y*tanH),.5f-.5f*p.z*aspect/(p.y*tanH)};
  }
  if(!valid(q))return fail("outside or winding");
  handX=-1;
  P hand=handPath.resolve(fp);
  if(!hand){hand=Arm::locate(fp,6);if(hand&&!handPath.capture(fp,hand))hand=0;}
  if(hand){
   V h=face.axes.inverse(Arm::read(hand).p-face.p)*(1/face.scale);
   if(h.length()<24)handX=(h.x-lcd[0].x)/(lcd[1].x-lcd[0].x);
  }
  reason="first-person FOV";return true;
 }
};
