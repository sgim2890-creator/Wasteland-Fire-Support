#pragma once
namespace standalone {
void integrate();
void reset(State);
inline bool external{},submitting{},stock{};
inline atomic_bool owner{true};
inline foley3::Bank<2> cues;
inline double cueAt{},refreshAt{},startedAt{},saveAt{};
inline bool pressed{},blockedKey=true,expanded{};
inline int error{};
inline U revision{};
inline void cue(double t,int n=10){
 if(opt.sound&&(t>=cueAt||n==11)){cues.play(n);cueAt=t+.065;}
}
struct SupportView {
 PRISMA_UI_API::IVPrismaUI1* api{};
 PrismaView handle{};
 inline static atomic<PrismaView> loaded{};
 static void mounted(PrismaView v){loaded=v;}
 bool showing{};
 double retry{};
 string previous;
 void hide(){
  if(showing&&api&&api->IsValid(handle))api->Hide(handle);
  showing=false;previous.clear();
 }
 void paint(double t,U types,bool inside){
  if(!handle){
   if(t<retry)return;
   retry=t+5;
   api=PRISMA_UI_API::RequestPluginAPI<PRISMA_UI_API::IVPrismaUI1>();
   if(!api)return;
   loaded=0;handle=api->CreateView("WastelandFireSupport/support.html",mounted);
   record("[Standalone] HUD=%llu",handle);return;
  }
  if(loaded!=handle){if(t>=retry&&!api->IsValid(handle))handle=0;return;}
  if(!api->IsValid(handle)){handle=0;showing=false;previous.clear();return;}
  if(!showing){api->Show(handle);showing=true;}
  auto& s=bank.data;
  auto popup=opt.popup&&opt.score&&t<bank.popupEnd;
  char buffer[512];
  sprintf_s(buffer,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
   opt.mode,s.points,bank.selected,int(expanded),cfg.RequestKey,opt.x,opt.y,opt.scale,opt.opacity,
   opt.cost[0],opt.cost[1],opt.cost[2],s.charges[0],s.charges[1],s.charges[2],bank.wait(0,t),bank.wait(1,t),bank.wait(2,t),
   types,bank.mask(t)&types,revision,popup?bank.serial:0,bank.gain,bank.reason,error,int(inside),
   s.earned[0],s.earned[1],s.earned[2],opt.limit[0],opt.limit[1],opt.limit[2],opt.hud,opt.score,int(pressed));
  if(previous!=buffer){previous=buffer;api->InteropCall(handle,"supportFrame",buffer);}
 }
} panel;
inline void hide(){panel.hide();cues.drain(true);}
inline bool saveDue(double t){
 static State last{};
 if(!memcmp(&last,&bank.data,sizeof last)&&t<saveAt)return false;
 last=bank.data;saveAt=t+.1;return true;
}
}
extern "C" __declspec(dllexport) U WFS_LocalOwner(){return standalone::owner.load()?1:0;}
