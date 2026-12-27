// Prisma interop. The engine owns world shading. Only draw the instrument glass here.
window.wfsRelease=()=>{
 hudPacket="";last=Date.now();
 const w=screenLayer.width,h=screenLayer.height;
 g.fillStyle="#081613";g.fillRect(w/2-215,h/2-25,430,50);g.fillStyle="white";
 g.font="bold 18px Malgun Gothic";g.textAlign="center";g.fillText("마우스 버튼을 놓으면 복귀합니다",w/2,h/2+6);
};
let glass=null,glassKey="";
function overlay(w,h,lines,noise){
 const key=[w,h,lines,noise].join("/");
 if(key!==glassKey){
  glassKey=key;glass=document.createElement("canvas");glass.width=w;glass.height=h;
  const p=glass.getContext("2d"),v=p.createRadialGradient(w/2,h/2,h*.28,w/2,h/2,w*.62);
  v.addColorStop(0,"transparent");v.addColorStop(1,"rgba(0,4,6,.7)");
  p.fillStyle=v;p.fillRect(0,0,w,h);
  p.fillStyle="rgba(0,0,0,"+lines/100+")";
  for(let y=0;y<h;y+=4)p.fillRect(0,y,w,1);
  p.fillStyle="rgba(255,255,255,"+noise/100+")";
  for(let i=0;i<noise*380;i++)p.fillRect(Math.random()*w,Math.random()*h,2,1);
 }
 g.drawImage(glass,0,0);
}
// Reuse marker bounds, with space for the optional edge indicator.
const markerBounds=new Float32Array(68*4);
const optics=["WHITE HOT","NIGHT VISION","STANDARD","MINIMAL"];
const alerts=[["","충돌 지점 없음","보호 범위 · 사격 제한","과열 · 냉각 중","관측 전용 · 셀 경계 밖","셀 미확인 · 사격 차단","지면 없음","시점 정렬 중"],
 ["","NO COLLISION","HOLD FIRE","OVERHEAT","OBSERVE ONLY","CELL NOT READY","NO SURFACE","ALIGNING"]];
let hudPacket="";
window.wfsGun=msg=>{
 if(last&&hudPacket===msg&&!previousFrame){last=Date.now();return}
 const a=msg.trim().split(" ").map(Number);
 const [w,h,i,mode,ammo,heat,sec,zoom,count,state,kick,scale,alpha,lines,noise,style,en,exit,v,t,dry,confirm,range,bound,hit,maxRange,warnAt,ex,ey,edge,groups]=a;
 if(!last)setTimeout(expire,1000);
 last=Date.now();previousFrame="";
 hudPacket=i===-1?msg:"";
 if(screenLayer.width!==w||screenLayer.height!==h){screenLayer.width=w;screenLayer.height=h}
 g.clearRect(0,0,w,h);
 if(i!==-1){movieFrame(Math.max(0,i),w,h);return}
 film=null;
 if(mode<2)overlay(w,h,lines,noise);
 const s=Math.min(w/1360,h/800)*scale/100,x=w/2,y=h/2;
 const c="#e6fff2",warn="#ffb264",dark="rgba(5,15,15,.72)";
 g.save();g.globalAlpha=alpha/100;g.translate(x,y);g.scale(s,s);
 const X=w/2/s-38,Y=h/2/s-35;
 function textAt(str,x,y,size=17,col=c,align="left"){
  g.textAlign=align;g.textBaseline="middle";g.font="bold "+size+"px Consolas, Malgun Gothic";
  g.fillStyle=col;g.fillText(str,x,y);
 }
 function rect(x,y,w,h,col){g.fillStyle=col;g.fillRect(x,y,w,h)}
 function line(x,y,u,v,col=c,l=2){g.strokeStyle=col;g.lineWidth=l;g.beginPath();g.moveTo(x,y);g.lineTo(u,v);g.stroke()}
 const black="rgba(0,8,10,.94)",r=15+kick*.085,col=state?warn:c;
 // Both strokes follow the same path. No per-marker blur on the full canvas.
 function reticle(width,color){
  g.lineWidth=width;g.strokeStyle=color;g.beginPath();
  for(let k=-1;k<=1;k+=2){
   g.moveTo(k*r,0);g.lineTo(k*53,0);
   g.moveTo(0,k*r);g.lineTo(0,k*41);
  }
  if(!style){g.moveTo(r,0);g.arc(0,0,r,0,Math.PI*2)}
  g.stroke();
 }
 reticle(4.5,black);reticle(2,col);
 rect(-3,-3,6,6,black);rect(-1.6,-1.6,3.2,3.2,col);
 let used=0;
 function reserve(l,t,b,d){
  if(l<-X||b>X||t<-Y||d>Y||used+4>markerBounds.length)return false;
  if(t<-Y+65&&(l<-X+235||b>X-245))return false;
  if(d>Y-78&&(l<246&&b>-246||l<-X+179||b>X-124))return false;
  if(state&&d>64&&t<105&&l<157&&b>-157)return false;
  if(confirm&&d>-108&&t<-70&&l<42&&b>-42)return false;
  for(let j=0;j<used;j+=4){
   if(l<markerBounds[j+2]&&b>markerBounds[j]&&t<markerBounds[j+3]&&d>markerBounds[j+1])return false;
  }
  markerBounds[used++]=l;markerBounds[used++]=t;markerBounds[used++]=b;markerBounds[used++]=d;return true;
 }
 function symbol(str,u,v,size,color,align="center"){
  g.font="bold "+size+"px Consolas, Malgun Gothic";
  g.textAlign=align;g.textBaseline="middle";g.strokeStyle=black;g.lineWidth=3.5;
  g.strokeText(str,u,v);g.fillStyle=color;g.fillText(str,u,v);
 }
 // The center dot is the aim reference; targets inside it get a raised chevron.
 let onTarget=false;
 // Keep the actual marker X position on near misses.
 reserve(-10,-12,10,12);
 for(let n=31;n+2<a.length;n+=3){
  const k=a[n],u=(a[n+1]-x)/s,v=(a[n+2]-y)/s,enemy=k===1||k>=102;
  if(Math.abs(u)<13&&Math.abs(v)<13){
   if(enemy)onTarget=true;
   continue;
  }
  const row=v-(enemy?11:0);
  if(Math.abs(u)<13&&Math.abs(row)<14){if(enemy)onTarget=true;continue}
  let group=k>=102;
  if(group&&!reserve(u-13,row-14,u+61,row+14))group=false;
  if(!group&&!reserve(u-13,row-14,u+13,row+14))continue;
  if(enemy){
   if(group)symbol("▼ ×"+(k-100),u-10,row,18,"#ff6969","left");
   else symbol("▼",u,row,21,"#ff6262");
  }else symbol(k===2?"◆":k===3?"◇":"⊕",u,row,18,k===2?"#41ffee":k===3?white:warn);
 }
 if(onTarget&&reserve(-13,-66,13,-40))symbol("▼",0,-53,19,"#ff6262");
 if(confirm)symbol(en?"KILL":"처치",0,-88,16,mint);
 if(edge&&(Math.abs(ex)>85||Math.abs(ey)>85)){
  const u=ex*.01*(X-18),v=-ey*.01*(Y-18);
  if(reserve(u-14,v-14,u+14,v+14))symbol("◇",u,v,20,warn);
 }
 rect(-X,-Y,225,56,dark);rect(-X,-Y,3,56,dry?warn:mint);
 textAt("RAVEN 01   /   "+(dry?"SIM":"LIVE"),-X+15,-Y+16,17,dry?warn:mint);
 textAt("33MM AUTO CANNON",-X+15,-Y+39,18);
 rect(X-235,-Y,235,56,dark);
 textAt(optics[mode],X-13,-Y+16,16,c,"right");
 textAt((zoom/100).toFixed(1)+"×   "+(en?"HOSTILE ":"적대 ")+count,X-13,-Y+39,18,mint,"right");
 rect(-X,Y-62,171,62,dark);
 textAt((en?"VIEW ":"관측 ")+range+" / "+maxRange+" m",-X+10,Y-44,15);
 textAt((en?"GRID ":"경계 ")+bound+" m",-X+10,Y-19,15,hit<0?warn:mint);
 rect(-238,Y-68,476,68,dark);
 line(-102,Y-56,-102,Y-12,"#526661",1);
 line(102,Y-56,102,Y-12,"#526661",1);
 textAt(en?"AMMO":"탄약",-170,Y-52,14,mint,"center");
 textAt(ammo<0?"∞":String(ammo),-170,Y-23,30,ammo>=0&&ammo<=15?warn:c,"center");
 const hot=heat>=80||state===3;
 textAt(en?"HEAT":"발열",-81,Y-47,15,hot?warn:mint);
 textAt(heat+"%",81,Y-47,16,hot?warn:c,"right");
 for(let i=0;i<12;i++)rect(-82+14*i,Y-28,11,12,i*100<heat*12?(hot?warn:mint):"#41524f");
 textAt(en?"TIME":"잔여",170,Y-52,14,mint,"center");
 textAt(sec<0?"∞":sec+" s",170,Y-23,28,sec>=0&&sec<=warnAt?warn:c,"center");
 rect(X-116,Y-62,116,62,dark);
 textAt((en?"HIT ":"표적 ")+(hit<0?"—":hit+" m"),X-9,Y-44,15,hit<0?warn:c,"right");
 const key=exit>=112?"F"+(exit-111):String.fromCharCode(exit);
 textAt(key+(en?"  RTB":"  종료"),X-9,Y-19,15,mint,"right");
 if(state){
  rect(-148,70,296,31,dark);
  textAt(alerts[en][state],0,85,18,warn,"center");
 }
 g.restore();
};
