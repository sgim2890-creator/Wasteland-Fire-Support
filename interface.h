#pragma once
#include "engine.h"
#include <dinput.h>
#include <mmsystem.h>
#include <deque>
#include <vector>
#include <string>
HWND game{};
#ifdef WFS_TEST
bool testKeys[256]{};
bool foreground(){return true;}
bool held(int key){return testKeys[key];}
#else
bool foreground(){
 HWND h=GetForegroundWindow();DWORD pid{};
 if(!h||!GetWindowThreadProcessId(h,&pid)||pid!=GetCurrentProcessId())return false;
 game=h;return true;
}
bool held(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
#endif
struct Keys{
 bool was[256]{};
 bool press(int k){bool old=was[k];was[k]=held(k);return was[k]&&!old;}

 HHOOK mouse{};
 DIMOUSESTATE2 raw{},legacy{};
 POINT last{};
 bool havePoint{},rawXY{},rawWheel{};
 double monitorUntil{};
 unsigned lookSamples{},moves{},left{},right{},wheel{};
 HWND focus{},capture{};
 void status(const char* tag){
  record("mouse %s focus=%p/%p capture=%p/%p hwnd=%p hook=%p events=move:%u L:%u R:%u wheel:%u held=%d/%d",
   tag,focus,GetFocus(),capture,GetCapture(),game,mouse,moves,left,right,wheel,held(1),held(2));
 }
 static LRESULT CALLBACK message(int code,WPARAM w,LPARAM l);
 void begin(){
  press(1);press(2);press(cfg.exitKey);press(cfg.confirmKey);press(cfg.scanKey);
  monitorUntil=0;raw=legacy={};havePoint=rawXY=rawWheel=false;
  moves=left=right=wheel=0;focus=GetFocus();capture=GetCapture();
  if(!cfg.Mouse)return;
  if(!mouse)mouse=SetWindowsHookExW(WH_GETMESSAGE,message,nullptr,GetCurrentThreadId());
  if(!mouse)record("mouse observer failed err=%lu",GetLastError());
  status("begin");
 }
 // Sample first; filter only this game window. Keep releases, WM_INPUT
 // and system shortcuts intact so keys held on entry can still be released.
 static bool tacticalDown(const MSG& msg){
  if(msg.message==WM_MOUSEWHEEL||msg.message==WM_LBUTTONDOWN||msg.message==WM_RBUTTONDOWN||
     msg.message==WM_LBUTTONDBLCLK||msg.message==WM_RBUTTONDBLCLK)return true;
  if(msg.message!=WM_KEYDOWN)return false;
  const int k=int(msg.wParam);
  return k==cfg.RequestKey||k==cfg.RecoveryKey||(cfg.scan&&k==cfg.scanKey)||
   k==cfg.confirmKey||k==cfg.exitKey||k==VK_ESCAPE||k==VK_NEXT||k==VK_PRIOR||k==VK_SHIFT||
   k=='W'||k=='A'||k=='S'||k=='D';
 }
 void sample(const MSG& msg){
  if(msg.message==WM_INPUT){
   RAWINPUT r{};UINT n=sizeof r;
   if(GetRawInputData((HRAWINPUT)msg.lParam,RID_INPUT,&r,&n,sizeof(RAWINPUTHEADER))!=UINT(-1)&&r.header.dwType==RIM_TYPEMOUSE){
    auto& m=r.data.mouse;
    if(!(m.usFlags&MOUSE_MOVE_ABSOLUTE)&&(m.lLastX||m.lLastY)){
     rawXY=true;raw.lX+=m.lLastX;raw.lY+=m.lLastY;++moves;
    }
    if(m.usButtonFlags&RI_MOUSE_WHEEL){rawWheel=true;raw.lZ+=SHORT(m.usButtonData);++wheel;}
    if(m.usButtonFlags&RI_MOUSE_LEFT_BUTTON_DOWN)++left;
    if(m.usButtonFlags&RI_MOUSE_RIGHT_BUTTON_DOWN)++right;
   }
  }else if(msg.message==WM_MOUSEMOVE){
   if(havePoint){legacy.lX+=msg.pt.x-last.x;legacy.lY+=msg.pt.y-last.y;}
   havePoint=true;last=msg.pt;++moves;
  }else if(msg.message==WM_MOUSEWHEEL){legacy.lZ+=GET_WHEEL_DELTA_WPARAM(msg.wParam);++wheel;}
  else if(msg.message==WM_LBUTTONDOWN)++left;
  else if(msg.message==WM_RBUTTONDOWN)++right;
 }
 DIMOUSESTATE2 poll(){
  auto m=rawXY?raw:legacy;m.lZ=rawWheel?raw.lZ:legacy.lZ;
  raw=legacy={};return m;
 }
 void detach(){
  if(mouse&&UnhookWindowsHookEx(mouse))mouse=nullptr;
  if(mouse)record("mouse detach error=%lu",GetLastError());
  monitorUntil=0;
 }
 void end(){
  if(mouse){status("exit");detach();}
  raw=legacy={};lookSamples=moves=left=right=wheel=0;
  if(cfg.Enabled&&cfg.VerboseLogging)monitorUntil=now()+5;
 }
 void check(double t){
  if(!monitorUntil)return;
  if(held(1))++left;
  if(held(2))++right;
  POINT pt{};
  if(GetCursorPos(&pt)){if(havePoint&&(pt.x!=last.x||pt.y!=last.y))++moves;last=pt;havePoint=true;}
  if(t>=monitorUntil){status("post5s OS-held-samples");monitorUntil=0;}
 }
} keys;
LRESULT CALLBACK Keys::message(int code,WPARAM w,LPARAM l){
 if(code==HC_ACTION&&w==PM_REMOVE&&own.active&&keys.mouse&&l){
  auto& msg=*reinterpret_cast<MSG*>(l);
  keys.sample(msg);
  if(own.locked&&game&&msg.hwnd==game&&tacticalDown(msg)){
   msg.message=WM_NULL;msg.wParam=0;msg.lParam=0;
  }
 }
 return CallNextHookEx(nullptr,code,w,l);
}
enum Clip{RadioStart,Request,CoordinateRequest,CoordinateConfirmed,FireApproved,Incoming,MissionComplete,Cancel,RadioEnd,ScanCall,ScanPing,ConfirmTone};
const char* names[]={"RadioStart","Request","Received","Coordinates","Approved","Incoming","MissionComplete","Cancel","RadioEnd","Scan","ScanPing","ConfirmTone"};
const wchar_t* lines[]={L"",L"포격 지원을 요청한다!",L"네, 장군님. 수신했습니다.",L"좌표 송신 완료.",L"한바탕 쓸어버리죠!",L"포탄 접근!",L"탄착 확인. 임무 종료.",L"지원 요청 취소.",L"",L"",L"",L""};
struct Radio{
 HWAVEOUT wave{};WAVEHDR header{};vector<short> pcm;
 deque<Clip> queue;
 double end{},deadline{};
 bool approvalPending{};
 Clip playing=RadioStart;
 wstring caption;
 void confirm(double t){
  approvalPending=cfg.Voice&&cfg.radioVoice;
  deadline=t+25;
  add(CoordinateConfirmed);add(FireApproved);
 }
 bool waitApproval(double t){
  if(approvalPending&&t>=deadline){record("audio approval timeout");clear();}
  return approvalPending;
 }
 void finished(double t){
  if(cfg.Diagnostics||cfg.VerboseLogging)record("audio finish %s",names[playing]);
  if(playing==FireApproved){
   approvalPending=false;
   if(strike.active&&!strike.index)strike.next=max(strike.next,t+cfg.voiceGap);
  }
  end=t+cfg.voiceGap;
 }
 // Never recycle the PCM buffer while the driver still owns its header.
 bool closing{};
 double retryClose{};
 void close(){
  if(!wave)return;
  if(closing&&now()<retryClose)return;
  closing=true;retryClose=now()+.1;
  if(header.dwFlags&WHDR_INQUEUE)waveOutReset(wave);
  if((header.dwFlags&WHDR_PREPARED)&&waveOutUnprepareHeader(wave,&header,sizeof header)==WAVERR_STILLPLAYING)return;
  if(waveOutClose(wave)==WAVERR_STILLPLAYING)return;
  wave=nullptr;header={};closing=false;
 }
 void clear(){queue.clear();close();approvalPending=false;playing=RadioStart;deadline=end=0;caption.clear();}
 void add(Clip c){
  if(!cfg.Voice)return;
  if(c==Incoming&&find(queue.begin(),queue.end(),Incoming)!=queue.end())return;
  if(queue.size()<16)queue.push_back(c);
 }
 double duration{};
 void play(Clip id){
  duration=0;
  char path[180];sprintf_s(path,"Data\\Sound\\FX\\WastelandFireSupport\\%s.wav",names[id]);
#ifdef WFS_TEST
  sprintf_s(path,"sound\\%s.wav",names[id]);
#endif
  const bool speech=(id>=Request&&id<=FireApproved)||id==ScanCall||id==Cancel||id==MissionComplete;
  float level=speech?cfg.Volume:cfg.fx;
  FILE* fp{};if(!level||(!cfg.radioVoice&&((id>=Request&&id<=FireApproved)||id==ScanCall)))return;
  if(fopen_s(&fp,path,"rb")){
   if(id<CoordinateRequest||id>FireApproved)return;
   const char* legacy[]={"CoordinateRequest","CoordinateConfirmed","FireApproved"};
   sprintf_s(path,"Data\\Sound\\FX\\WastelandFireSupport\\%s.wav",legacy[id-CoordinateRequest]);
   if(fopen_s(&fp,path,"rb"))return;
  }
  WAVEFORMATEX f{};U riff[3]{},chunk[2]{};pcm.clear();
  if(fread(riff,12,1,fp)&&riff[0]==0x46464952&&riff[2]==0x45564157){
   for(int i=0;i<64&&fread(chunk,8,1,fp);i++){
    U n=chunk[1];if(n>16000000)break;
    long pos=ftell(fp);
    if(chunk[0]==0x20746d66&&n>=16&&fread(&f,16,1,fp)!=1)break;
    if(chunk[0]==0x61746164&&n&&!(n%2)){
     pcm.resize(n/2);if(!fread(pcm.data(),n,1,fp))pcm.clear();break;
    }
    if(fseek(fp,pos+n+(n&1),SEEK_SET))break;
   }
  }
  fclose(fp);
  if(pcm.empty()||f.wFormatTag!=1||f.wBitsPerSample!=16||f.nChannels<1||f.nChannels>2||
    f.nSamplesPerSec<8000||f.nSamplesPerSec>96000||f.nBlockAlign!=2*f.nChannels||
    f.nAvgBytesPerSec!=f.nBlockAlign*f.nSamplesPerSec||pcm.size()%f.nChannels)return;
  duration=double(pcm.size())/f.nChannels/f.nSamplesPerSec;
  if(cfg.Diagnostics||cfg.VerboseLogging)record("audio file=%s duration=%.3f rate=%u volume=%g",path,double(pcm.size())/f.nChannels/f.nSamplesPerSec,unsigned(f.nSamplesPerSec),level);
  for(auto& s:pcm)s=short(s*level);
#ifdef WFS_TEST
  return; // Decode the same source files without opening the user's speakers.
#endif
  if(waveOutOpen(&wave,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=0){wave=nullptr;return;}
  header={};header.lpData=(char*)pcm.data();header.dwBufferLength=DWORD(pcm.size()*2);
  if(waveOutPrepareHeader(wave,&header,sizeof header)||waveOutWrite(wave,&header,sizeof header))close();
 }
 void tick(double t){
  if(closing){close();if(wave)return;}
  if(wave){if(!(header.dwFlags&WHDR_DONE))return;close();finished(t);if(wave)return;}
  if(t<end)return;
  caption.clear();
  while(!queue.empty()){
   auto id=queue.front();queue.pop_front();
   if(cfg.Diagnostics)record("BEFORE sound %s",names[id]);
   playing=id;play(id);
   if(cfg.Diagnostics||cfg.VerboseLogging)record("audio start %s wave=%d pending=%d",names[id],wave!=nullptr,approvalPending);
   if(!wave&&id==FireApproved)approvalPending=false;
   if(cfg.Subtitles)caption=lines[id];

   end=t+(caption.empty()?0:id==Incoming?.2:1.25);
   if(wave||end>t)break;
  }
 }
} radio;
bool fixedMarker{};V markerPos{};
#include "tactical.h"
LRESULT CALLBACK overlayWindow(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_NCHITTEST)return HTTRANSPARENT;
 if(msg==WM_PAINT){
  PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);
  if(dc)FillRect(dc,&ps.rcPaint,(HBRUSH)GetStockObject(BLACK_BRUSH));
  EndPaint(h,&ps);return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
struct Overlay{
 HWND hwnd{};double until{},next{};wstring notice;
 HBITMAP buffer{};
 int bw{},bh{};
 void releaseBuffer(){
  if(buffer){DeleteObject(buffer);buffer=nullptr;}
  bw=bh=0;
 }
 void hide(){
  prisma.hide();
  if(hwnd&&IsWindowVisible(hwnd))ShowWindow(hwnd,SW_HIDE);
  releaseBuffer();
 }
 void say(wstring s,double seconds=3){notice=s;until=now()+seconds;next=0;}
 void paint(double t,bool valid,V mark,bool test){
  if(!cfg.HUD||!cfg.Overlay||(!own.active&&!strike.active&&t>until&&radio.caption.empty())){hide();return;}
  if(t<next)return;
  next=t+cfg.hudPeriod;
  RECT rc{};POINT pt{};
  if(!GetClientRect(game,&rc)||!ClientToScreen(game,&pt))return;
  int w=rc.right,h=rc.bottom,x=w/2,y=h/2;
  if(w<100||h<100)return;
  if(own.active&&own.cam&&prisma.paint(t,w,h,valid,mark,test,t<until?notice:L"")){
   if(hwnd&&IsWindowVisible(hwnd)){ShowWindow(hwnd,SW_HIDE);releaseBuffer();}
   return;
  }
  prisma.hide();
  bool creating=!hwnd;
  if(!hwnd){
   step("BEFORE CreateWindowEx");
   WNDCLASSW wc{};wc.lpfnWndProc=overlayWindow;wc.hInstance=GetModuleHandleW(nullptr);
   wc.lpszClassName=L"WFS_Transparent_013";
   if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS){record("overlay class error %lu",GetLastError());return;}
   hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,wc.lpszClassName,L"",WS_POPUP,
    pt.x,pt.y,w,h,game,nullptr,GetModuleHandleW(nullptr),nullptr);
   step("AFTER CreateWindowEx");
   if(!hwnd){record("overlay error %lu",GetLastError());return;}
   step("BEFORE layered attributes");
   if(!SetLayeredWindowAttributes(hwnd,0,255,LWA_COLORKEY)){
    record("layered attributes error %lu",GetLastError());DestroyWindow(hwnd);hwnd=nullptr;return;
   }
   step("AFTER layered attributes");
  }
  if(creating)step("BEFORE overlay show");
  RECT bounds{};
  if(!IsWindowVisible(hwnd)||!GetWindowRect(hwnd,&bounds)||bounds.left!=pt.x||bounds.top!=pt.y||bw!=w||bh!=h){
   if(!SetWindowPos(hwnd,HWND_TOP,pt.x,pt.y,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW))return;
   UpdateWindow(hwnd);
  }
  if(creating)step("AFTER overlay show / BEFORE GDI");
  HDC out=GetDC(hwnd),dc=out?CreateCompatibleDC(out):nullptr;
  if(bw!=w||bh!=h)releaseBuffer();
  if(!buffer&&out&&dc){buffer=CreateCompatibleBitmap(out,w,h);bw=w;bh=h;}
  if(!out||!dc||!buffer){
   if(dc)DeleteDC(dc);
   if(out)ReleaseDC(hwnd,out);
   hide();record("GDI allocation failed");return;
  }
  auto prev=SelectObject(dc,buffer);PatBlt(dc,0,0,w,h,BLACKNESS);
  auto font=CreateFontW(-clamp(h/45,16,32),0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,0,L"Malgun Gothic");
  auto oldFont=SelectObject(dc,font);SetTextAlign(dc,TA_CENTER|TA_TOP);SetBkColor(dc,RGB(12,22,24));
  COLORREF green=RGB(118,255,180),red=RGB(255,80,60);
  auto label=[&](int row,const wchar_t* s,COLORREF color){SetTextColor(dc,color);TextOutW(dc,x,row,s,int(wcslen(s)));};
  wchar_t s[320];
  swprintf_s(s,L"WFS   %d / %d    지원 %d / %d    대기 %.0fs    %s",progress.count,cfg.Kills,progress.charges,cfg.MaxCharges,
    max(0.,progress.until-t),test?L"TEST":L"LIVE");label(h/12,s,green);
  if(own.active&&own.cam){
   auto color=valid?green:red;
   auto pen=CreatePen(PS_SOLID,2,color);auto orig=SelectObject(dc,pen);
   auto brush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
   if(!view.active){MoveToEx(dc,x-20,y,nullptr);LineTo(dc,x+21,y);MoveToEx(dc,x,y-20,nullptr);LineTo(dc,x,y+21);}
   float fov=mem<float>(own.cam,0x168);fov=isfinite(fov)?clamp(fov,40.f,140.f):80.f;
   float scale=x/tan(fov*.008726646f)/max(1.f,valid?(obs.eye.z-mark.z)/cfg.UnitsPerMeter:obs.height);
   int r=int(clamp(scale*cfg.Radius,4.f,float(w*2)));
   if(!view.active)Ellipse(dc,x-r,y-r,x+r,y+r);
   Lens lens(mem<P>(own.cam,0x20));
   float sx{},sy{};
   for(auto& hit:radar.hits)if(hit.visible(t)&&lens.project(hit.pos,w,h,fov,sx,sy)&&sx>=0&&sx<w&&sy>=0&&sy<h){
    SetTextColor(dc,RGB(255,66,67));TextOutW(dc,int(sx),int(sy),L"\u25C7",1);
   }
   const auto& points=view.active?strike.plan:draft;
   if(!view.active||cfg.ShowTargetMarker){
    for(int i=0;i<points.count;i++){
     if(!lens.project(points.slots[i].pos,w,h,fov,sx,sy)||sx<0||sy<0||sx>w||sy>h)continue;
     wchar_t id[8];swprintf_s(id,L"%d",i+1);
     SetTextColor(dc,RGB(255,200,40));TextOutW(dc,int(sx),int(sy)-28,id,1);
    }
   }
   swprintf_s(s,L"POINTS %d / %d",points.count,points.limit());label(h*2/3,s,green);
   if(fixedMarker&&lens.project(markerPos,w,h,fov,sx,sy)&&sx>=0&&sx<w&&sy>=0&&sy<h){
    if(view.active)Ellipse(dc,int(sx)-r,int(sy)-r,int(sx)+r,int(sy)+r);
    SetTextColor(dc,RGB(255,200,40));TextOutW(dc,int(sx),int(sy),L"◇",1);
   }
   if(lens.project(obs.anchor,w,h,fov,sx,sy)){
    SetTextColor(dc,RGB(255,235,110));TextOutW(dc,int(clamp(sx,18.f,float(w-18))),int(clamp(sy,18.f,float(h-30))),L"P",1);
   }
   SelectObject(dc,orig);SelectObject(dc,brush);DeleteObject(pen);
   if(view.active){
    if(cfg.ShowCountdown&&strike.active&&!strike.index)swprintf_s(s,L"포격 개시 %.1fs",max(0.,strike.next-t));
    else swprintf_s(s,L"관전   %d / %d   탄착 %d   %s",strike.index,cfg.Shells,strike.hits,strike.active?L"진행 중":L"종료");
   }else swprintf_s(s,L"%s   거리 %.0fm   고도 %.0fm   반경 %.0fm   %.1fs",valid?L"지정 가능":L"지정 불가",
    valid?hypot(mark.x-obs.anchor.x,mark.y-obs.anchor.y)/cfg.UnitsPerMeter:hypot(obs.dx,obs.dy),obs.height,cfg.Radius,max(0.,cfg.Timeout-t+obs.begin));label(h*3/4,s,color);
   if(t<until)label(h/7,notice.c_str(),red);
  }else if(strike.active){
   V a=strike.center;swprintf_s(s,L"◇  %.0f  %.0f  %.0f     %d / %d    %.1fs",a.x,a.y,a.z,strike.index,cfg.Shells,max(0.,strike.next-t));
   label(h/7,s,green);
   P c=camera(),root=mem<P>(c,0x20);
   Lens lens(root);float px{},py{};
   if(lens.project(a,w,h,mem<float>(c,0x168),px,py)&&px>=0&&px<w&&py>=0&&py<h){
    SetTextColor(dc,RGB(255,180,45));TextOutW(dc,int(px),int(py),L"◇",1);
   }
  }else if(t<until)label(h/7,notice.c_str(),green);
  if(!radio.caption.empty())label(h*7/8,radio.caption.c_str(),RGB(246,246,246));
  BitBlt(out,0,0,w,h,dc,0,0,SRCCOPY);
  SelectObject(dc,oldFont);DeleteObject(font);SelectObject(dc,prev);DeleteDC(dc);ReleaseDC(hwnd,out);
  if(creating)step("AFTER GDI");
 }
} hud;
