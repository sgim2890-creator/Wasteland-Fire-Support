{
 for(int hz512:{60,120,144,165,240})for(int slow512:{1,2,4}){
  terminal::Motion512 m512;
  for(auto &v512:m512.k)v512*=slow512;
  m512.mapTime();int hit512=0;
  for(int j512=0;j512<=hz512*12;j512++){
   double t512=double(j512)/hz512;
   auto u512=m512.sample(t512);
   CHECK(fabs(u512-min(2.4,t512/slow512))<.0001);
   if(m512.once(4,u512,.97)){++hit512;CHECK(fabs(t512-.97*slow512)<=1.001/hz512);}
   if(m512.once(8,u512,1.66)){++hit512;CHECK(fabs(t512-1.66*slow512)<=1.001/hz512);}
  }
  CHECK(hit512==2);m512.reset(0);CHECK(m512.cycle==1&&m512.fired==0);
 }
 puts("PASS Motion512 phase mapping 60/120/144/165/240 Hz at 1x, 0.5x, 0.25x, marker deduplication");
}
