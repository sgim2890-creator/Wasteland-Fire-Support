#pragma once
namespace gunship {
void releaseRig4();
Radio track;
atomic<int> decoder{};
atomic<U> playing{};
int skipKey(){return array{VK_SPACE,VK_TAB,VK_BACK}[gs.Skip];}
int sightKey(){return "VJKL"[gs.VisionKey];}
int markerKey(){return "TBNM"[gs.TrackKey];}
int directKey(){return array{0,VK_F2,VK_F3,VK_F4,VK_F6,VK_F8,VK_F9,VK_F10,VK_F11}[gs.Key];}
void status(const char* msg){
 if(!msg)return;
 char* tail{};U id=strtoul(msg,&tail,10);
 if(!id||playing.load()!=id||*tail!=':')return;
 decoder=tail[1]=='1'?1:-1;
}
void sound(){
 if(!gs.Voice||track.wave)return;
 FILE* fp{};
 if(fopen_s(&fp,"Data\\PrismaUI_F4\\views\\WastelandFireSupport\\film\\Raven.pcm","rb")){record("RAVEN missing PCM");return;}
 track.pcm.resize(576000);
 auto n=fread(track.pcm.data(),2,track.pcm.size(),fp);fclose(fp);
 if(n!=track.pcm.size())return;
 for(auto& v:track.pcm)v=short(int(v)*gs.Voice/100);
 WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
 if(waveOutOpen(&track.wave,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)){track.wave=nullptr;return;}
 auto& h=track.header;h={};h.lpData=(char*)track.pcm.data();h.dwBufferLength=1152000;
 if(waveOutPrepareHeader(track.wave,&h,sizeof h)||waveOutWrite(track.wave,&h,sizeof h))track.close();
}
void close(){
 if(!raven.running())return;
 watchDeaths=false;{lock_guard guard(eventLock);gone41.clear();}
 radar41.clear();
 record("W41 exit maxCenterM=%.1f maxImpactM=%.1f pending=%zu",nav.seenMax,nav.landedMax,raven.rounds.size());
 nav={};rein.stop();raven.stage=Stage::Restoring;playing=0;track.clear();stopSounds();
 if(prisma.showing&&prisma.api&&prisma.api->IsValid(prisma.handle))prisma.api->InteropCall(prisma.handle,"wfsEnd","");
 record("[WFS_GUNSHIP] RAVEN restore session=%u shots=%d impact=%d",sessionId.load(),raven.shots,raven.landed);
 raven.reset();decoder=0;releaseRig4();
}
bool open(double t){
 auto& r=raven;
 if(!gs.Enable||r.wait(t)||!own.locked||!own.cam||!cfg.Raycast)return false;
#ifndef WFS_TEST
 if(!prisma.connect(t))return false;
#endif
 r.reset();r.stage=Stage::Validation;
 radio.clear();stopSounds();sortie.menu=false;sortie.choice=sortie.last=2;
 transition(Phase::Targeting,"RAVEN");
 if(own.slow){own.restoreSpeed();own.timed=false;if(!Ownership::matches(mem<float>(base+0x2f4ba3c),own.old))return false;}
 own.reportTime("RAVEN handoff");
 if(own.timeFault||own.slow||own.lostTimer)return false;
 if(cfg.TimeScale&&gs.Speed<100){
  if(!own.atBaseline()||own.old<.1f)return false;
  own.timed=own.slow=true;own.owned=own.old*gs.Speed*.01f;
  if(!own.writeSpeed(own.owned))return false;
  if(own.entryGain==1)own.entryGain=own.gain;
 }
 director.basePitch=own.pitch;director.baseline=director.written=mem<float>(own.cam,0x168);
 director.fovOwned=director.baseline>=30&&director.baseline<=145;
 nav={};nav.center=obs.anchor;radar41.clear();watchDeaths=true;r.focus=obs.anchor;r.last=r.start=t;r.vision=gs.Vision;r.markers=gs.Scan!=0;
 rein.start();decoder=0;playing=sessionId.load();
 bool movie=gs.Movie==0||(gs.Movie==1&&!r.seen);
 r.stage=Stage::Preparing;r.next=t+(movie?1.5:.18);
 if(movie){
  static PrismaView bound{};
  if(bound!=prisma.handle){bound=prisma.handle;prisma.api->RegisterJSListener(prisma.handle,"wfsFilmStatus",status);}
  prisma.api->InteropCall(prisma.handle,"wfsPrepare",to_string(playing.load()).c_str());
 }else decoder=-1;
 record("RAVEN session=%u prepare movie=%d",playing.load(),movie);
 return true;
}
void film(double t,bool readyPose){
 auto& r=raven;
 bool skip=keys.press(skipKey());
 if(r.stage==Stage::Preparing&&decoder==1&&!skip&&t<r.next){
  r.start=t;r.stage=Stage::Cinematic;sound();record("RAVEN film ready %.3f",t);
 }
 if(r.stage==Stage::Preparing||r.stage==Stage::Cinematic){
  bool movie=r.stage==Stage::Cinematic;
  if(movie&&t-r.start>=6)r.seen=true;
  if(skip||decoder<0||(movie?t-r.start>=6:t>=r.next)){
   if(!gs.Tail||!skip)track.clear();
   playing=0;
   if(!readyPose){decoder=-1;r.stage=Stage::Preparing;return;}
   r.activate(t);record("RAVEN control %.3f skip=%d decoder=%d",t,skip,decoder.load());
  }
 }
 if(track.wave&&(track.header.dwFlags&WHDR_DONE))track.close();
}
}
