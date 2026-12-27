(()=>{
"use strict";
const make=(tag,host,text,cls)=>{
 const el=document.createElement(tag);if(text)el.textContent=text;if(cls)el.className=cls;host.appendChild(el);return el;
};
const style=make("style",document.head);
style.textContent=`
#alignment{position:absolute;z-index:14;left:1.2vw;top:3vh;width:clamp(258px,21vw,380px);max-height:94vh;box-sizing:border-box;overflow-y:auto;pointer-events:auto;background:rgba(7,20,20,.96);border:1px solid #48736d;border-top:3px solid #a4f7c8;padding:1em;color:#d6ebe1;font:clamp(11px,1.38vh,17px)/1.4 "Malgun Gothic",sans-serif}
#alignment header{font:bold 1.12em Consolas;letter-spacing:.08em;color:#a4f7c8;padding-bottom:.6em}
#alignment .bar{display:flex;gap:.3em;align-items:center;margin:.45em 0}
#alignment .label{width:5em}#alignment output{width:4.3em;text-align:right;color:#b2f9d0;font:1.05em Consolas}
#alignment input{min-width:0;flex:1;width:28%;accent-color:#8bd8ac;cursor:pointer;margin:0}
#alignment button{font:inherit;color:#d6ebe1;background:#173532;border:1px solid #355751;padding:.34em .55em;cursor:pointer}
#alignment .wide button{flex:1}#alignment button:hover{color:#152928;background:#ade5c0}
#alignment .line{border-top:1px solid #315450;padding-top:.55em;margin-top:.75em}
#alignment pre{font:.97em/1.4 Consolas,monospace;color:#96b7b3;margin:.5em 0;white-space:pre-wrap}
#alignment .status{color:#ffcb7d}#alignCanvas{z-index:11;pointer-events:none;width:100vw;height:100vh}
`;
const pane=make("section",document.body),canvas=make("canvas",document.body);
pane.id="alignment";canvas.id="alignCanvas";
const ctx=canvas.getContext("2d");
let id=0,highest=0,edited=-1,until=0,values=[],last=[];
const send=(op,v=0)=>{if(id&&typeof window.wfsAdjust==="function")window.wfsAdjust(id+" "+op+" "+v)};
const btn=(parent,label,fn)=>{const b=make("button",parent,label);b.onclick=fn;return b};
const row=(wide=false)=>make("div",pane,"",wide?"bar wide":"bar");
make("header",pane,"FIELD-05   /   ALIGNMENT");
const status=make("div",pane,"","status");
const read=make("pre",pane);
const spec=[["좌우",-50,50],["상하",-50,50],["전후",-60,100],["Pitch",-180,180],["Yaw",-180,180],["Roll",-180,180],["배율",.1,4],["이동 감도",.01,3],["회전 감도",.1,15]];
const sliders=[],labels=[];
function step(i){return i<3?values[7]:i<6?values[8]:[.01,.01,.1][i-6]}
function update(i){
 const u=sliders[i];u.value=String(values[i]);
 labels[i].textContent=values[i].toFixed(i>=3&&i<=5?1:2);
}
function edit(i,x){
 const [,min,max]=spec[i];
 values[i]=Math.max(min,Math.min(max,Math.round(x*1000)/1000));
 edited=i;until=Date.now()+170;update(i);send(i,values[i]);
}
spec.forEach(([name,min,max],i)=>{
 const div=row();if([0,3,6,7].includes(i))div.className+=" line";
 make("span",div,name,"label");
 btn(div,"−",()=>edit(i,values[i]-step(i)));
 const u=sliders[i]=make("input",div);u.type="range";u.min=min;u.max=max;u.step=.01;
 u.oninput=()=>{const n=step(i);edit(i,Math.round(Number(u.value)/n)*n)};
 btn(div,"+",()=>edit(i,values[i]+step(i)));
 labels[i]=make("output",div);
});
const pair=(a,b)=>{const r=row(true);return [a,b].map(([name,op])=>btn(r,name,()=>{edited=-1;send(op)}))};
pair(["중앙 정렬",12],["액정 정면",13]);pair(["저장",14],["불러오기",15]);
const modes=row(true);
const guides=btn(modes,"가이드",()=>send(9,1-values[9]));
const lens=btn(modes,"투영",()=>send(10,1-values[10]));
pair(["초기화",11],["패널 숨김 · F1",16]);
const extra=make("pre",pane);
make("div",pane,"F1  패널  /  호출 조합키로 종료","line");
function hide(){pane.style.display=canvas.style.display="none";id=0;last=[];edited=-1}
hide();
const colors=["#ff8b7b","#93ffae","#8bd5ff"];
function draw(p){
 const w=innerWidth,h=innerHeight;
 if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h}
 ctx.clearRect(0,0,w,h);ctx.font="bold 14px Consolas";ctx.lineWidth=1.6;
 const at=i=>[p[i*2]*w,p[i*2+1]*h];
 function line(a,b,col){ctx.strokeStyle=col;ctx.beginPath();ctx.moveTo(...a);ctx.lineTo(...b);ctx.stroke()}
 function dot([x,y],col,tag){
  ctx.fillStyle=col;ctx.beginPath();ctx.arc(x,y,4,0,Math.PI*2);ctx.fill();if(tag)ctx.fillText(tag,x+7,y-7);
 }
 const mid=[w/2,h/2];
 for(let i=0;i<8;i++)for(const mask of [1,2,4])if(!(i&mask))line(at(i),at(i|mask),"rgba(190,234,245,.55)");
 for(let i=0;i<4;i++){line(at(14+i),at(14+(i+1)%4),"#87ffca");dot(at(14+i),"#87ffca",String(i+1))}
 line([mid[0]-9,mid[1]],[mid[0]+9,mid[1]],"#fff");line([mid[0],mid[1]-9],[mid[0],mid[1]+9],"#fff");
 for(let i=0;i<3;i++){line(at(8),at(9+i),colors[i]);dot(at(9+i),colors[i],"XYZ"[i])}
 dot(at(8),"#fff","");dot(at(12),"#ffce77","L");dot(at(13),"#ffce77","R");
 const [x,y]=at(8),dx=x-w/2,dy=y-h/2;
 if(x<0||y<0||x>w||y>h){
  const r=Math.max(Math.abs(dx)/(w*.43),Math.abs(dy)/(h*.42));
  const px=Math.max(w/2+dx/r,pane.style.display==="block"?((pane.offsetWidth||0)+w*.012+24):16),py=h/2+dy/r;
  ctx.save();ctx.translate(px,py);ctx.rotate(Math.atan2(dy,dx));ctx.fillStyle="#ffb55a";
  ctx.beginPath();ctx.moveTo(15,0);ctx.lineTo(-9,-10);ctx.lineTo(-9,10);ctx.fill();ctx.restore();
 }
}
window.wfsAlignment=raw=>{
 if(!raw){highest=Math.max(highest,id+1);hide();return}
 const data=String(raw).split(" "),tag=data[11];data[11]=0;
 const a=data.map(Number);
 if(a.length!==63||!a.every(Number.isFinite)||a[0]<highest)return;
 if(id!==a[0]){highest=id=a[0];edited=-1;send(17)}
 pane.style.display=a[1]?"block":"none";
 values=a.slice(13,24);const p=a.slice(24,60);
 for(let i=0;i<9;i++){
  if(i===edited&&Date.now()<until){values[i]=Number(sliders[i].value);continue}
  if(values[i]!==last[i])update(i);
 }
 last=values.slice();
 const on=values[9]===1;
 guides.textContent=on?"가이드 켜짐":"가이드 꺼짐";
 lens.textContent=values[10]?"카메라 원본":"1인칭 보정";
 canvas.style.display=on?"block":"none";if(on)draw(p);
 const label={SAVE_ERROR:"저장 실패",READ_ERROR:"파일 확인 필요",SAVED:"저장 완료",LOADED:"불러옴",RESET:"기본값",EDIT:"조정 중",FACE:"정면",FIT:"중앙 정렬"};
 status.textContent=(label[tag]||"위치 조정")+"   /   "+a[2].toFixed(1)+" s"+(a[62]?"":"   /   마우스 포커스 없음");
 read.textContent="LCD "+(a[3]?"IN":"OUT")+"   BOX "+(a[4]?"IN":"OUT")+"   CLIP "+(a[5]?"OK":"NEAR")+"\nFOV "+a[7].toFixed(1)+"   Z "+a[61].toFixed(2)+"   ×"+a[60].toFixed(2);
 const xy=i=>Math.round(p[i*2]*innerWidth)+","+Math.round(p[2*i+1]*innerHeight);
 extra.textContent="LCD px   "+xy(14)+"   "+xy(15)+"\n         "+xy(17)+"   "+xy(16)+"\nNEAR "+a[6].toFixed(2)+"  WRITES "+a[9]+"  CULL "+a[10]+"\n"+(a[12]?"MATRIX":"FOV FALLBACK")+"   GPU PIXELS UNKNOWN";
};
})();
