#pragma once
// MCM persists only changed settings. Rebuild from the startup INI on every change.
struct Settings {
 Config baseConfig=cfg;
 double next{};
 FILETIME stamp{};
 bool present{},seen{};
 static constexpr char file[]="Data\\MCM\\Settings\\WastelandFireSupport.ini";
 static constexpr int keys[]={'H','R','Y',VK_RETURN,'B','C','F','G','J','K','L','M','N','P','T','U','V','X','Z',VK_F2,VK_F3,VK_F4,VK_F6,VK_F8,VK_F10,VK_F11};
 bool apply(const char* text){
  standalone::Options options;
  Config c=baseConfig;RavenSettings nextGun;
  int assigned[]={c.RequestKey,c.scanKey,c.exitKey,c.confirmKey};
  while(text&&*text){
   const char* end=strchr(text,'\n');if(!end)end=text+strlen(text);
   const char* eq=static_cast<const char*>(memchr(text,'=',end-text));
   if(eq){
    string key(text,eq);key.erase(remove_if(key.begin(),key.end(),[](char v){return v==' '||v=='\t';}),key.end());
    char* tail{};double x=strtod(eq+1,&tail);
    if(tail!=eq+1&&tail<=end&&isfinite(x)){
     options.set(key.c_str(),x);nextGun.set(key.c_str(),x);auto is=[&](const char* k){return !_stricmp(key.c_str(),k);};
     if(is("iTerminalMode"))c.terminalMode=int(clamp(x,0.,3.));
     if(is("iReducedFlash"))c.reducedFlash=int(clamp(x,0.,1.));
     if(is("iRotor"))c.Rotor=(x>=1);
     if(is("iRpm"))c.Rpm=int(clamp(x,60.,240.));
     if(is("iFreeZoom"))c.FreeZoom=(x>=1);
     if(is("iAirDistance"))c.AirDistance=float(clamp(x,95.,420.)/1.);
     if(is("iZoomLo"))c.ZoomLo=float(clamp(x,25.,100.)/100.);
     if(is("iZoomHi"))c.ZoomHi=float(clamp(x,100.,500.)/100.);
     if(is("iZoomStepRatio"))c.ZoomStepRatio=float(clamp(x,3.,50.)/100.);
     if(is("iZoomEase"))c.ZoomEase=float(clamp(x,40.,800.)/1000.);
     if(is("iKeepZoom"))c.KeepZoom=(x>=1);
     if(is("iPlayerVoice"))c.PlayerVoice=(x>=1);
     if(is("iRadioFilter"))c.RadioFilter=(x>=1);
     if(is("iNoise"))c.Noise=int(clamp(x,0.,100.));
     if(is("iMaster"))c.Master=int(clamp(x,0.,1.));
     if(is("iDefaultSupport"))c.DefaultSupport=int(clamp(x,0.,2.));
     if(is("iRemember"))c.Remember=int(clamp(x,0.,1.));
     if(is("iCinema"))c.Cinema=int(clamp(x,0.,1.));
     if(is("iFollow"))c.Follow=int(clamp(x,0.,1.));
     if(is("iOverview"))c.Overview=int(clamp(x,0.,1.));
     if(is("iImpactSlowMs"))c.ImpactSlowMs=int(clamp(x,0.,700.));
     if(is("iGapMs"))c.GapMs=int(clamp(x,500.,4000.));
     if(is("iFlash"))c.Flash=int(clamp(x,0.,80.));
     if(is("iZoom"))c.Zoom=int(clamp(x,0.,24.));
     if(is("iAir"))c.Air=int(clamp(x,0.,1.));
     if(is("iShips"))c.Ships=int(clamp(x,1.,3.));
     if(is("iVelocity"))c.Velocity=int(clamp(x,10.,80.));
     if(is("iFlightHeight"))c.FlightHeight=int(clamp(x,18.,100.));
     if(is("iSpacing"))c.Spacing=int(clamp(x,22.,60.));
     if(is("iWidth"))c.Width=int(clamp(x,5.,40.));
     if(is("iLength"))c.Length=int(clamp(x,20.,140.));
     if(is("iGunDamage"))c.GunDamage=int(clamp(x,0.,1000.));
     if(is("iQuality"))c.Quality=int(clamp(x,0.,3.));
     if(is("iTracers"))c.Tracers=int(clamp(x,0.,6.));
     if(is("iDust"))c.Dust=int(clamp(x,0.,10.));
     if(is("iEngineVolume"))c.EngineVolume=int(clamp(x,0.,100.));
     if(is("iRing"))c.Ring=int(clamp(x,0.,1.));
     if(is("iTelemetry"))c.Telemetry=int(clamp(x,0.,1.));
     if(is("iVoiceOn"))c.radioVoice=(x>=1);
     if(is("iSubtitles"))c.Subtitles=(x>=1);
     if(is("iSkip"))c.AllowEarlyExit=(x>=1);
     if(is("iAfterMs"))c.ReturnDelayAfterLastImpact=float(clamp(x,0.,8000.)/1000);
     if(is("iShake"))c.ImpactShakeStrength=float(clamp(x,0.,300.)/100);
     if(is("iBlast"))c.BlastScale=float(clamp(x,0.,300.)/100);
     if(is("iShotMin"))c.IntervalMin=float(clamp(x,100.,5000.)/1000);
     if(is("iShotMax"))c.IntervalMax=float(clamp(x,100.,8000.)/1000);
     if(is("iMode"))c.linked=x==1;
     if(is("iShells"))c.Shells=int(clamp(x,1.,64.));
     if(is("iDamage"))c.damage=int(clamp(x,0.,1000.));
     if(is("iRadius"))c.Radius=float(clamp(x,0.,100.));
     if(is("iCooldown"))c.supportDelay=float(clamp(x,0.,3600.));
     if(is("iRange"))c.scanRadius=clamp(x,1.,150.);
     if(is("iDuration"))c.scanHold=clamp(x,1.,60.);
     if(is("iSlow"))c.Slow=float(clamp(x,1.,100.)/100);
     if(is("iRadio"))c.Volume=float(clamp(x,0.,100.)/100);
     if(is("iFx"))c.fx=float(clamp(x,0.,100.)/100);
     for(int j=0;j<4;j++){
      constexpr const char* namesK[]={"iRequest","iScan","iExit","iConfirm"};
      if(is(namesK[j])&&x>=0&&x<size(keys))assigned[j]=keys[int(x)];
     }
    }
   }
   text=*end?end+1:end;
  }
  bool ok=true;
  for(int i=0;i<4;i++){
   for(int j=0;j<i;j++)if(assigned[i]==assigned[j])ok=false;
   if(assigned[i]==VK_ESCAPE||assigned[i]==VK_END||
      (c.Enabled&&(assigned[i]==c.PingKey||assigned[i]==c.TargetKey||assigned[i]==c.PreviewKey||assigned[i]==c.ChargeKey)))ok=false;
  }
  if(ok){c.RequestKey=assigned[0];c.scanKey=assigned[1];c.exitKey=assigned[2];c.confirmKey=assigned[3];}
  else{c.RequestKey='H';c.scanKey='R';c.exitKey='Y';c.confirmKey=VK_RETURN;}
  c.IntervalMax=max(c.IntervalMax,c.IntervalMin);
  gs=nextGun.Reset?RavenSettings{}:nextGun;
  if(gs.MoveSet==2&&(gs.VisionKey!=0||c.exitKey=='I'||c.exitKey=='J'||c.exitKey=='K'||c.exitKey=='L'))gs.MoveSet=1;
  if(!gs.MoveSet&&(c.exitKey=='W'||c.exitKey=='A'||c.exitKey=='S'||c.exitKey=='D'))gs.MoveSet=1;
  if(gs.NextKey==2&&(c.exitKey=='P'||c.RequestKey=='P'))gs.NextKey=0;
  if("VJKL"[gs.VisionKey]==c.exitKey)gs.VisionKey=c.exitKey=='V'?1:0;
  if("TBNM"[gs.TrackKey]==c.exitKey)gs.TrackKey=c.exitKey=='T'?1:0;
  gs.Recover=nextGun.Recover;if(gs.Recover)gs.Enable=0;cfg=c;if(options.mode==5){options.mode=0;options.score=0;record("[WFS] retired external mode -> free local calls, balances preserved");}
  standalone::opt=options;standalone::bank.normalize();return ok;
 }
 void readSettings(double t,const char* path){
  if(standalone::bank.token||t<next)return;
  next=t+1;
  WIN32_FILE_ATTRIBUTE_DATA a{};
  bool exists=GetFileAttributesExA(path,GetFileExInfoStandard,&a)!=0;
  if(!exists){
   DWORD error=GetLastError();
   if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return;
  }
  if(seen&&present==exists&&(!exists||CompareFileTime(&stamp,&a.ftLastWriteTime)==0))return;
  string data;
  if(exists){
   if(a.nFileSizeHigh||!a.nFileSizeLow||a.nFileSizeLow>65536)return;
   FILE* f{};if(fopen_s(&f,path,"rb"))return;
   data.resize(a.nFileSizeLow);
   auto bytes=fread(data.data(),1,data.size(),f);fclose(f);if(bytes!=data.size())return;
   if(data.starts_with("\xEF\xBB\xBF"))data.erase(0,3);
  }
  bool ok=apply(data.c_str());
  stamp=a.ftLastWriteTime;present=exists;seen=true;
  record("MCM file=%d policy=%d shells=%d damage=%d cooldown=%.1f keysValid=%d",exists,standalone::bank.policy(),cfg.Shells,cfg.damage,cfg.supportDelay,ok);
  if(!ok)hud.say(L"단축키 중복 · H / R / Y / Enter 기본값 적용");
 }
 void refresh(double t){
#ifndef WFS_TEST
  readSettings(t,file);
#else
  (void)t;
#endif
 }
};
Settings& mcm(){static Settings instance;return instance;}
