bool calibrating{},focusOwned{},focusTried{};
double alignSend{},litSince{};
void focusPanel(){
 if(!ui.valid())return;
 if(adjust.visible&&!focusTried){
  focusTried=true;
  focusOwned=ui.api->Focus(ui.handle,false,true);
  record("[ALIGN] panel focus request=%d observed=%d",focusOwned,ui.api->HasFocus(ui.handle));
 }else if(!adjust.visible){
  if(focusOwned)ui.api->Unfocus(ui.handle);
  focusOwned=focusTried=false;
 }
}
void endPanel(){
 adjust.end();
 if(ui.valid()){
  if(focusOwned)ui.api->Unfocus(ui.handle);
  ui.api->InteropCall(ui.handle,"wfsAlignment","");
 }
 focusOwned=focusTried=false;
}
void sendPanel(double t,bool changed){
 if(!ui.valid()||(!changed&&t<alignSend))return;
 alignSend=t+.05;
 char msg[2048];
 int n=sprintf_s(msg,"%u %d %.3f %d %d %d %.3f %.2f %.2f %u %u %s %d",id,adjust.visible,t-litSince,
   tracked,rig.within,rig.clipSafe,rig.lensFit.nearPlane,tracker.fov,rig.worldFov,rig.rewrites,rig.reculls,adjust.status,rig.lensFit.matrix);
 auto add=[&](float x){if(n>=0&&n<1900)n+=sprintf_s(msg+n,sizeof(msg)-n," %.6f",x);};
 for(float v:adjust.live.v)add(v);
 auto pt=[&](ScreenTracker::XY xy){add(xy.x);add(xy.y);};
 auto point=[&](FieldRig::Vec v){pt(rig.lensFit.project(rig.cameraPose.point(v)));};
 for(int i=0;i<8;i++)point(FitCamera::corner(i));
 auto c=FitCamera::center();
 point(c);point(c+FieldRig::Vec{3,0,0});point(c+FieldRig::Vec{0,3,0});point(c+FieldRig::Vec{0,0,3});
 point(FieldRig::localMarkers.grip);point(FieldRig::localMarkers.pin);
 for(auto xy:tracker.q)pt(xy);
 add(rig.cameraPose.scale);add(rig.cameraPose.p.y);
 add(float(ui.api->HasFocus(ui.handle)));
 ui.api->InteropCall(ui.handle,"wfsAlignment",msg);++packets;
}
Result alignUpdate(P cam,double t){
 if(pipMenu()||mem<P>(cam,0x28)!=initialState)return stop("alignment POV changed",t);
 RECT rect{};
 if(!GetClientRect(game,&rect)||rect.bottom<=0)return stop("no viewport",t);
 bool changed=adjust.pump(id);
 focusPanel();
 Arm::readable={};
 stats41::Timed measure(stats41::Screen);
 tracked=rig.pose(root,cam,float(rect.right)/rect.bottom,1,float(t-started),Step::Hold,0,true,weapon==3);
 if(rig.fault)return stop(rig.fault,t);
 if(!litSince){
  litSince=t;rig.keyWas=held(VK_RETURN)||held(opt.confirmVK);
  record("[ALIGN] begin id=%u parent=Camera timer=off IK=off cameraEntry=blocked",id);
 }
 bool visualKey=held(VK_RETURN)||held(opt.confirmVK);
 if(visualKey&&!rig.keyWas){
  rig.confirmed=true;
  record("[ALIGN] operator reported visible seconds=%.3f projected=%d",t-litSince,tracked);
 }
 rig.keyWas=visualKey;
 rig.seenProject=tracked;
 sendPanel(t,changed);
 return Result::Wait;
}

