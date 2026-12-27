#pragma once
// 1.11.240: direct NiCamera child of the camera root, exact vtable match only.
P childOfReadableRoot(P root){
 P data=mem<P>(root,0x128);auto n=mem<unsigned short>(root,0x132);
 if(!n||n>32||n>mem<unsigned short>(root,0x130)||!accessible(data,n*8))return 0;
 for(U i=0;i<n;++i){
  P a=mem<P>(data,i*8);
  if(accessible(a,0x1a0)&&mem<P>(a)==base+0x2685e80&&mem<BYTE>(a,0x178)==0)return a;
 }
 return 0;
}
struct Lens{
 P child{};
 V origin{},forward{},right{},up{};
 float nearZ{},farZ{},det{},matrixError{};
 mutable float cachedFov{},halfTangent{};
 array<float,16> projection{};
 bool rotationOK{},projectionOK{},ok{};
 explicit Lens(P root){
  if(accessible(root,0x138))child=childOfReadableRoot(root);
  else if(!accessible(root,0xb0))return;
  P a=child?child:root;
  origin=mem<V>(a,0xa0);
  V rows[]={mem<V>(a,0x70),mem<V>(a,0x80),mem<V>(a,0x90)};
  auto [x,y,z]=rows[0];V b=rows[1],c=rows[2];
  det=x*(b.y*c.z-b.z*c.y)-y*(b.x*c.z-b.z*c.x)+z*(b.x*c.y-b.y*c.x);
  rotationOK=isfinite(det)&&fabs(det-1)<.04f;
  for(int i=0;i<3;i++)for(int j=0;j<3;j++){
   float err=abs(dotV(rows[i],rows[j])-(i==j?1.f:0.f));
   if(!isfinite(err)||err>.03f)rotationOK=false;
   matrixError=max(matrixError,err);
  }
  if(child){
   nearZ=mem<float>(a,0x170);farZ=mem<float>(a,0x174);
   projectionOK=isfinite(nearZ)&&isfinite(farZ)&&nearZ>0&&farZ>nearZ;
   memcpy(projection.data(),(void*)(a+0x120),sizeof projection);
   for(float xform:projection)projectionOK&=isfinite(xform);
   // For a perspective camera W is the forward distance in world space.
   forward={projection[12],projection[13],projection[14]};right=rows[2];up=rows[1];
   projectionOK=projectionOK&&unit(forward)&&dotV(forward,rows[0])>.99f;
  }else{
   // Root has a different local basis. Use the Y axis, not the Z row's Y component.
   forward=rows[1];right=rows[0];up=rows[2];
  }
  ok=finiteVec(origin)&&rotationOK&&unit(forward)&&unit(right)&&unit(up)&&(!child||projectionOK);
 }
 float pitch()const{return asinf(clamp(forward.z,-1.f,1.f))/rad;}
 float yaw()const{return atan2f(forward.x,forward.y)/rad;}
 float roll()const{return atan2f(right.z,up.z)/rad;}
 bool project(V world,int w,int h,float fov,float& x,float& y)const{
  if(!ok||!finiteVec(world)||!isfinite(fov)||fov<=1||fov>=179)return false;
  V d{world.x-origin.x,world.y-origin.y,world.z-origin.z};
  float depth=dotV(forward,d);
  if(depth<=max(1.f,nearZ))return false;
  if(child){
   auto row=[&](int n){return dotV({projection[n],projection[n+1],projection[n+2]},world)+projection[n+3];};
   float clip=row(12);if(!(clip>0))return false;
   x=w*.5f*(1+row(0)/clip);y=h*.5f*(1-row(4)/clip);
  }else{
   if(fov!=cachedFov){cachedFov=fov;halfTangent=tanf(fov*rad*.5f);}
   float scale=w*.5f/(depth*halfTangent);
   x=w*.5f+scale*dotV(d,right);y=h*.5f-scale*dotV(d,up);
  }
  return isfinite(x)&&isfinite(y);
 }
};
