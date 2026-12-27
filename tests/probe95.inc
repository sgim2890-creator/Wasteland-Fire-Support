{
 const auto savedConfig95=cfg;
 const auto savedGS95=gs;
 const auto balance95=progress;
 const auto cooldown95=raven.cooldown;
 cfg.Master=cfg.HUD=cfg.Overlay=cfg.Air=gs.Enable=1;cfg.prisma=true;
 static U closes95{},starts95{};
 ticket::testProvider95=[](U op,U type,uint64_t id)->uint64_t{
  if(!op)return ticket::linked()?15:8;
  if(type>2||id<800||id>802)return 0;
  if(op==2)++starts95;
  if(op==3)++closes95;
  return 1;
 };
 progress.until=0;raven.cooldown=0;
 auto probe95=WFS_RequestV3(10,0,0);
 CHECK((probe95>>56)==0x95&&(probe95&7)==7&&!(probe95&48));
 CHECK(WFS_RequestV3(0,0,3)==135);
 CHECK(WFS_RequestV3(10,0,0)&32);
 for(U type95=0;type95<3;++type95){
  auto id95=800+type95;
  CHECK(WFS_RequestV3(1,type95,id95)==1);
  CHECK(WFS_RequestV3(1,type95,id95)==1);
  CHECK(quick::queued&&quick::commit==int(type95)&&ticket::token==id95);
  CHECK(WFS_RequestV3(10,0,0)&16);
  CHECK(ticket::valid()&&ticket::begin()&&ticket::begin());
  abortMission("cancel test probe");
  CHECK(!ticket::token&&!quick::queued&&!(WFS_RequestV3(10,0,0)&16));
 }
 CHECK(starts95==3&&closes95==3);
 WFS_RequestV3(0,0,0);CHECK(!(WFS_RequestV3(10,0,0)&32));
 ticket::testProvider95=nullptr;
 cfg=savedConfig95;gs=savedGS95;progress=balance95;raven.cooldown=cooldown95;
 puts("PASS WCB 0.9.5 probe, V3 handshake, artillery/strafe/gunship requests, duplicate, 3 commits, disconnect");
}
