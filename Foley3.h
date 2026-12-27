#pragma once
#include <mmsystem.h>
namespace foley3 {
constexpr const char* names[]={"WFS_PDA_Draw","WFS_PDA_Grip","WFS_PDA_Dial_A","WFS_PDA_Dial_B","WFS_PDA_PowerOn","WFS_PDA_Touch","WFS_PDA_Confirm","WFS_PDA_RadioOpen","WFS_PDA_SignalTransition","WFS_PDA_Stow","WFS_HUD_Select","WFS_HUD_Denied"};
constexpr int defaults[]={55,35,70,70,45,65,75,55,60,45,35,42};
struct Clip{short pcm[12000]{};DWORD bytes{};bool tried{};};
struct Lane{HWAVEOUT device{};WAVEHDR header{};int cue=-1;};
template<int N> struct Bank{
 Clip samples[12]{};
 Lane voices[N]{};
 int warmIndex=0;
 bool enabled=true,diagnostic=false;
 using Logger=void(*)(const char*);
 Logger sink=nullptr;
 void report(int i,const char* action,double phaseF3=0,int code=0){
  if(!sink||(!diagnostic&&!code))return;
  char msg[256];sprintf_s(msg,"[WFS_AUDIO] cue=%s action=%s phaseF3=%.4f code=%d audible=UNKNOWN",names[i],action,phaseF3,code);sink(msg);
 }
 void warm(int first,int count,Logger logger,float master=1){
  if(warmIndex>=count+N)return;
  sink=logger;
  const char* ini=".\\Data\\F4SE\\Plugins\\WFS_Foley.ini";
  if(!warmIndex){
   enabled=GetPrivateProfileIntA("Foley","Enabled",1,ini)!=0;
   diagnostic=GetPrivateProfileIntA("Foley","Diagnostics",0,ini)!=0;
  }
  if(!enabled){warmIndex=count+N;return;}
  int part=warmIndex++;
  if(part>=count){
   WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,24000,48000,2,16,0};
   auto& lane=voices[part-count];
   auto result=waveOutOpen(&lane.device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL);
   if(result){lane.device=nullptr;report(first,"device_failed",0,int(result));}
   return;
  }
  int i=first+part;auto& clip3=samples[i];clip3.tried=true;
  char path3[240];sprintf_s(path3,"Data\\Sound\\FX\\WFS_RC3\\%s.wav",names[i]);
  FILE* fp3=nullptr;unsigned char h3[44]{};
  if(fopen_s(&fp3,path3,"rb")){report(i,"missing",0,1);return;}
  DWORD len3=0;
  bool validF3=fread(h3,1,44,fp3)==44&&!memcmp(h3,"RIFF",4)&&!memcmp(h3+8,"WAVEfmt ",8)&&
   !memcmp(h3+20,"\1\0\1\0\300\135\0\0",8)&&h3[34]==16&&!memcmp(h3+36,"data",4);
  memcpy(&len3,h3+40,4);
  validF3=validF3&&len3&&!(len3&1)&&len3<=sizeof clip3.pcm&&fread(clip3.pcm,1,len3,fp3)==len3;
  fclose(fp3);
  if(!validF3){report(i,"bad_pcm",0,2);return;}
  float gain3=std::clamp(master,0.f,1.f)*float(std::min(100u,GetPrivateProfileIntA("Foley",names[i],defaults[i],ini)))*.01f;
  for(DWORD j3=0;j3<len3/2;++j3)clip3.pcm[j3]=short(clip3.pcm[j3]*gain3);
  clip3.bytes=len3;report(i,"loaded");
 }
 void drain(bool cancel=false){
  for(auto& lane:voices)if(lane.device&&lane.cue>=0){
   auto& h3=lane.header;
   if(cancel&&(h3.dwFlags&WHDR_INQUEUE))waveOutReset(lane.device);
   if(h3.dwFlags&WHDR_INQUEUE)continue;
   if((h3.dwFlags&WHDR_PREPARED)&&waveOutUnprepareHeader(lane.device,&h3,sizeof h3))continue;
   report(lane.cue,cancel?"reset":"buffer_returned");lane.cue=-1;h3={};
  }
 }
 bool play(int i,double phaseF3=0){
  if(!enabled)return false;
  if(!samples[i].bytes){report(i,"not_ready",phaseF3,3);return false;}
  drain();
  for(auto& lane:voices)if(lane.device&&lane.cue<0){
   auto& h3=lane.header;h3={};h3.lpData=(char*)samples[i].pcm;h3.dwBufferLength=samples[i].bytes;lane.cue=i;
   auto e3=waveOutPrepareHeader(lane.device,&h3,sizeof h3);
   if(!e3)e3=waveOutWrite(lane.device,&h3,sizeof h3);
   report(i,e3?"failed":"submitted",phaseF3,int(e3));return !e3;
  }
  report(i,"busy",phaseF3,4);return false;
 }
};
}
