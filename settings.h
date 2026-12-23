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
  Config c=baseConfig;
  int assigned[]={c.RequestKey,c.scanKey,c.exitKey,c.confirmKey};
  while(text&&*text){
   const char* end=strchr(text,'\n');if(!end)end=text+strlen(text);
   const char* eq=static_cast<const char*>(memchr(text,'=',end-text));
   if(eq){
    string key(text,eq);key.erase(remove_if(key.begin(),key.end(),[](char v){return v==' '||v=='\t';}),key.end());
    char* tail{};double x=strtod(eq+1,&tail);
    if(tail!=eq+1&&tail<=end&&isfinite(x)){
     auto is=[&](const char* k){return !_stricmp(key.c_str(),k);};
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
  cfg=c;return ok;
 }
 void readSettings(double t,const char* path){
  if(t<next)return;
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
  record("MCM file=%d linked=%d shells=%d damage=%d cooldown=%.1f keysValid=%d",exists,cfg.linked,cfg.Shells,cfg.damage,cfg.supportDelay,ok);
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
