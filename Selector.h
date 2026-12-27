#pragma once
extern "C" __declspec(dllexport) uint64_t WFS_RequestV3(U,U,uint64_t) noexcept;
namespace standalone {
inline bool installed{};
inline HHOOK messages{};
inline void stop(bool lock){
 pressed=expanded=false;blockedKey=lock;wheelRC.end(lock);
}
inline void reset(State s){
 stop(true);hide();error=0;refreshAt=saveAt=0;
 // Apply MCM limits before restoring stacked tickets.
 mcm().next=0;mcm().refresh(now());
 bank.restore(s,now());bank.selected=cfg.DefaultSupport;
 for(auto& hit:hits)hit.store(0);
}
inline void recover(){
 __try{stop(true);hide();submitting=false;abortMission("Standalone exception");}
 __except(EXCEPTION_EXECUTE_HANDLER){ready=false;}
}
#ifndef WFS_TEST
inline LRESULT CALLBACK wheelMessage(int code,WPARAM w,LPARAM l){
 if(code==HC_ACTION&&w==PM_REMOVE&&local&&wheelRC.eligible&&!wheelRC.cancelled&&held(cfg.RequestKey)&&foreground()){
  auto& m=*reinterpret_cast<MSG*>(l);
  if(m.message==WM_MOUSEWHEEL){
   wheelRC.wheelMessage(GET_WHEEL_DELTA_WPARAM(m.wParam));m.message=WM_NULL;
  }else if(m.message==WM_INPUT){
   RAWINPUT raw{};UINT n=sizeof raw;
   if(GetRawInputData((HRAWINPUT)m.lParam,RID_INPUT,&raw,&n,sizeof(RAWINPUTHEADER))!=UINT(-1)&&
      raw.header.dwType==RIM_TYPEMOUSE&&(raw.data.mouse.usButtonFlags&RI_MOUSE_WHEEL))
    wheelRC.wheelMessage(SHORT(raw.data.mouse.usButtonData),true);
  }
 }
 return CallNextHookEx(messages,code,w,l);
}
void integrate(){
 if(installed)return;
 installed=true;
 auto dll=GetModuleHandleW(L"WCB.dll");
 stock=dll&&!GetProcAddress(dll,"WCB_CoexistV1");
 if(!dll)record("[Standalone] head evidence=%d",installEvidence());
 record("[Standalone] WCB present=%d legacy=%d",dll!=nullptr,stock);
}
inline void attach(double t){
 if(!messages)messages=SetWindowsHookExW(WH_GETMESSAGE,wheelMessage,nullptr,gameThread);
 if(t<receivers.retry)return;
 receivers.retry=t+3;
 receivers.installed=receivers.attach(ptr(0x31f0b80));
 auto menu=ptr(0x30e8b10);if(menu)receivers.attach(menu,true);
}
#endif
inline void route(bool useExternal){
 if(ticket::token||quick::queued)return;
 if(local==!useExternal&&external==useExternal)return;
 stop(true);hide();
 ticket::handshake=false;ticket::flags=0;ticket::api=nullptr;
 external=useExternal;local=!external;owner=local;
 if(local)ticket::refresh();
 record("[Standalone] input owner=%s mode=%d",local?"WFS":"WCB",opt.mode);
}
inline uint64_t issue(int i){
 ticket::refresh();
 auto id=provider(1,i,0);
 if(!id)return 5;
 submitting=true;
 auto result=WFS_RequestV3(1,i,id);
 submitting=false;
 if(result!=1)provider(3,i,id);
 return result;
}
inline bool selectInput(double t,bool down,U types){
 if(!down&&!pressed){blockedKey=false;wheelRC.cancelled=false;wheelRC.delta=0;}
 wheelRC.eligible=!blockedKey;

 if(held(VK_RBUTTON)||held(VK_ESCAPE)||held(cfg.exitKey)||wheelRC.cancelled||held(VK_CONTROL)||held(VK_MENU)){
  if(pressed)cue(t,11);
  stop(down);
 }
 if(down&&!pressed&&!blockedKey){
  pressed=true;startedAt=t;error=0;++revision;cue(t);
  if(!cfg.Remember)bank.selected=cfg.DefaultSupport;
  if(!(types&(1u<<bank.selected)))bank.selected=0;
 }
 if(pressed){
  int steps=std::exchange(wheelRC.delta,0);
  if(steps||t-startedAt>=opt.hold*.001)expanded=true;
  if(steps){
   for(int n=0;n<min(100,abs(steps));++n)bank.selected=WheelRC::choice(bank.selected,steps>0?1:-1,types);
   ++revision;cue(t);
  }
  if(!down){
   int i=bank.selected;
   stop(false);++revision;
   auto result=bank.wait(i,t)?256ull:issue(i);
   if(result==1){cue(t);panel.hide();return true;}
   error=result>=256?6:result?int(result):7;cue(t,11);
  }
 }
 return false;
}
#ifndef WFS_TEST
inline void update(double t,bool idle){
 if(!installed)integrate();
 if(idle&&ready&&!ticket::token){
  if(opt.mode==5&&!GetModuleHandleW(L"WCB.dll")){
   record("[Standalone] missing optional WCB, using free calls");opt.mode=0;
   supportMessage("WFS · WCB 미설치로 자유 호출을 사용합니다.");
  }
  route(stock||opt.mode==5);
 }
 if(!local)return;
 bool down=held(cfg.RequestKey);
 if(!ready||!idle||ticket::token||!cfg.Master||!cfg.HUD||!cfg.Overlay||!cfg.prisma||dead||trigger.blocked||!foreground()){
  stop(down);panel.hide();return;
 }
 static bool menu=true;
 if(t>=refreshAt||down!=pressed){
  menu=terminal::menuBlocked()||terminal::pipMenu();refreshAt=t+.1;
 }
 if(menu){stop(down);panel.hide();return;}
 selectionRC2::install();
 attach(t);
 cues.warm(10,2,[](const char* m){record("%s",m);});cues.drain();
 U types=1u|(cfg.Air?2u:0u)|(gs.Enable?4u:0u);
 if(selectInput(t,down,types))return;
 static double drawAt{};
 if(!pressed&&t<drawAt)return;
 drawAt=t+.05;
 if(!opt.hud&&!pressed&&(!opt.popup||!opt.score||t>=bank.popupEnd)){panel.hide();return;}
 P p=player(),cell=accessible(p,0x140)?mem<P>(p,0xb8):0;
 panel.paint(t,types,accessible(cell,0xd8)&&(mem<BYTE>(cell,0x40)&1));
}
#endif
}
