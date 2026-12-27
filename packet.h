#pragma once
// Extend the legacy packet without changing radar or target indices.
template<class Put,class Project>
void cinematicPacket(string& data,double t,Put put,Project project){
 auto& a=sortie;auto& r=a.route;auto& d=director;
 data+='|';
 put(a.menu?1:a.air()?2:d.live?3:0);
 put(a.choice);put(cfg.Air);put(int(fmod(t,10.)*1000));put(int(r.length));put(int(r.width));
 put(view.active?int((t-view.start)*1000):0);
 put(a.firing);put(cfg.Quality==3?cfg.Tracers:cfg.Quality*2+1);put(cfg.Quality==3?cfg.Dust:cfg.Quality*3+1);
 put(0);put(0);put(0);put(0);
 put(d.flash?int((t-d.flash)*1000):99999);project(d.flashAt);put(cfg.Flash);put(int(cfg.BlastScale*100));
 put(cfg.Telemetry);put(int(obs.eye.x));put(int(obs.eye.y));put(int(obs.eye.z));
 if(a.menu){
  int i=0;for(auto& item:registry()){
   data+='|';data+=item.icon;data+=';';data+=item.title;
   data+=';';data+=item.english;data+=';';data+=item.help;
   data+=';';
   if(!ticket::has(i))data+="WFS LOCKED";
   else if(i==2)data+=!gs.Enable?"비활성":raven.wait(t)?to_string(raven.wait(t))+"초 대기":"";
   else if(raven.batteryDenied)data+="포대 확인 필요";
   else if(!progress.available(t))data+=progress.until>t?to_string(int(ceil(progress.until-t)))+"초 대기":"횟수 부족";
   ++i;
  }
  return;
 }
 if(!a.air())return;
 for(int i=0;i<=8;i++){
  float x=i*r.length/8;
  project(r.ground(x,-r.width*.5f));project(r.ground(x,r.width*.5f));
 }
 put(0);put(0);
 put(int(cfg.CannonScale*100));put(int(cfg.SmokeTime*1000));
 for(auto& spark:a.cannon.sparks){
  float elapsed=float(t-spark.time);
  if(!spark.time||elapsed<0||elapsed>max(.24f,cfg.SmokeTime))continue;
  project(spark.from);project(spark.to);put(int(elapsed*1000));put(spark.tracer);
 }
}
