(function(){
"use strict";
function warp(q,w,h){
 const [a,b,c,d,e,f,g,k]=q;
 const u=c-e,v=g-e,r=d-f,s=k-f,x=a-c+e-g,y=b-d+f-k;
 const det=u*s-v*r;
 if(Math.abs(det)<1e-7)return null;
 const p=(x*s-y*v)/det,t=(y*u-x*r)/det;
 const m=[(c-a+p*c)*w/640,(d-b+p*d)*h/640,0,p/640,(g-a+t*g)*w/504,(k-b+t*k)*h/504,0,t/504,0,0,1,0,a*w,b*h,0,1];
 return m.every(Number.isFinite)?m:null;
}
if(typeof module!=="undefined"){module.exports=warp;return}
const screen=document.getElementById("lcd"),signal=document.getElementById("signal");
const ctx=screen.getContext("2d"),fx=signal.getContext("2d");
const tiles=[];
let packet=null,latest=0,peak=0,ack=0,raf=0,changed=0,stamp=0,phase=-1,painted="",previous=0;
const clamp=x=>Math.max(0,Math.min(1,x));
function hide(){
 packet=null;phase=-1;painted="";screen.style.display=signal.style.display="none";
 if(raf)cancelAnimationFrame(raf);raf=0;
}
const probe=document.getElementById("probe");
window.wfsProbe=function(raw){
 probe.textContent=raw?String(raw)+"\n* Geometry evidence only. Pixels / clip UNKNOWN.":"";
 probe.style.display=raw?"block":"none";
};
function grain(){
 for(let j=0;j<4;j++){
  const tile=document.createElement("canvas");tile.width=384;tile.height=216;
  const g=tile.getContext("2d"),pixels=g.createImageData(384,216);
  for(let i=0;i<pixels.data.length;i+=4){
   const n=Math.random()*186;
   pixels.data[i]=n*.79;pixels.data[i+1]=n;pixels.data[i+2]=n*.93;pixels.data[i+3]=255;
  }
  g.putImageData(pixels,0,0);tiles.push(tile);
 }
}
function drawLCD(p){
 const [,stage,kind,tracked,frac,,,scan,,,hand]=p;
 const connected=stage>=4,exit=stage===7;
 if(stage===6||(!tracked&&stage<4)){screen.style.display="none";return}
 let m;
 if(tracked)m=warp(p.slice(11,19),innerWidth,innerHeight);
 else{
  const z=Math.min(innerWidth/1600,innerHeight/1020);
  m=[z,0,0,0,0,z,0,0,0,0,1,0,(innerWidth-640*z)/2,(innerHeight-504*z)/2,0,1];
 }
 if(!m){screen.style.display="none";return}
 screen.style.transform="matrix3d("+m.join(",")+")";screen.style.display="block";
 const wipe=stage===3&&p[20],cut=wipe?clamp(hand>=0&&hand<=1?1-hand:frac):1;
 screen.style.opacity=wipe?".48":"1";
 const key=[stage,kind,tracked,Math.round(cut*32),Math.round(frac*16),scan].join("/");
 if(key===painted)return;painted=key;
 const c=ctx,green="#a0ffda";
 c.clearRect(0,0,640,504);c.save();
 if(tracked){
  c.fillStyle="#041814";c.fillRect(0,0,640,504);
  c.fillStyle="#11332a";
  for(let x=0;x<640;x+=32)c.fillRect(x,0,1,504);
  for(let y=0;y<504;y+=32)c.fillRect(0,y,640,1);
  c.strokeStyle="#59bd97";c.lineWidth=2;c.strokeRect(24,24,592,456);
  c.fillStyle=green;c.font="bold 28px Consolas";c.fillText("WFS   /   TACTICAL TERMINAL",49,79);
  for(let i=0;i<5;i++){c.fillStyle=i<=frac*7?green:"#254f41";c.fillRect(516+14*i,78-i*6,9,8+i*6)}
  c.fillStyle="#396e5e";c.fillRect(47,107,546,2);
  c.fillStyle=green;c.font="24px Consolas";c.fillText("NET  04    /    SECURE VOICE",49,446);
  c.fillRect(48,366,Math.round(544*clamp(frac*1.45)),6);
 }else{
  c.fillStyle="rgba(2,19,17,.92)";c.fillRect(26,157,588,186);
  c.fillStyle=green;c.fillRect(26,157,6,186);
 }
 if(wipe){c.beginPath();c.rect(640*(1-cut),112,640*cut,248);c.clip()}
 c.fillStyle=green;c.textAlign="center";c.shadowColor="#20ab80";c.shadowBlur=10;
 c.font="bold 49px Malgun Gothic, sans-serif";
 c.fillText(exit?"연결 종료":connected||wipe?["전술 지원 연결","포격 개시","항공 지원 연결","건십 연결 완료"][kind]:stage===1?"WFS":"전술 지원 연결 중",320,242);
 c.font="bold 25px Consolas";
 c.fillText(exit?"TACTICAL FEED OFFLINE":stage===5?"TACTICAL FEED CONNECTED":connected||wipe?(kind===1?"FIRE SUPPORT AUTHORIZED":"LINK AUTHORIZED"):stage===1?"SYSTEM ONLINE":"ESTABLISHING LINK",320,301);
 c.restore();
 if(scan){c.fillStyle="rgba(0,8,4,.21)";for(let y=tracked?0:158;y<(tracked?504:342);y+=5)c.fillRect(tracked?0:26,y,tracked?640:588,1)}
}
function frame(){
 raf=0;if(!packet)return;
 const t=performance.now(),p=packet,s=p[1],dt=(t-changed)/1000,span=p[19];
 if(t-stamp>1200){hide();return}
 const a=s===5?clamp(p[4]/.55):s===6?clamp(1-dt/(span*.38)):s===7?clamp(1-dt/span):0;
 if(s===6&&!a){hide();return}
 if(a&&p[5]){
  signal.style.display="block";
  if(t-previous>=16){
   previous=t;
   const low=p[9],strength=p[5]*(low ? .32 : 1);
   fx.globalAlpha=1;fx.fillStyle="#061511";fx.fillRect(0,0,384,216);
   if(p[6]){
    if(!tiles.length)grain();
    fx.globalAlpha=strength;fx.drawImage(tiles[(t/33|0)%4],0,0);
   }
   if(!low)for(let i=0;i<8;i++){
    const y=Math.random()*216;
    fx.globalAlpha=strength*.5;fx.fillStyle="#b3ffdb";fx.fillRect(Math.random()*38,y,368,1+Math.random()*4);
    if(p[8]){fx.fillStyle="#fb5576";fx.fillRect(-5,y-1,384,1);fx.fillStyle="#44eaff";fx.fillRect(8,y+2,384,1)}
   }
   if(p[7]){fx.fillStyle="#001b14";fx.globalAlpha=.32;for(let y=0;y<216;y+=3)fx.fillRect(0,y,384,1)}
  }
  signal.style.opacity=String(a);
 }else signal.style.display="none";
 if(s===5&&!peak&&a>=.97&&typeof window.wfsPainted==="function"){
  peak=p[0];window.wfsPainted(peak+"/peak");
 }
 if(!ack&&(screen.style.display==="block"||signal.style.display==="block")&&typeof window.wfsPainted==="function"){
  ack=p[0];window.wfsPainted(String(ack));
 }
 raf=requestAnimationFrame(frame);
}
window.wfsTerminal=function(raw){
 if(!raw){hide();return}
 const p=raw.split(" ").map(Number);
 if(p.length!==21||!p.every(Number.isFinite)||p[0]<latest)return;
 if(latest!==p[0]){hide();latest=p[0];peak=ack=0}
 stamp=performance.now();
 if(phase!==p[1]){phase=p[1];changed=stamp}
 packet=p;drawLCD(p);if(!raf)raf=requestAnimationFrame(frame);
};
})();
