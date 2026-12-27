const assert=require("node:assert/strict"),fs=require("fs"),vm=require("vm");
const warp=require("./terminal.js");
for(const [w,h] of [[1280,720],[1920,1080],[3440,1440],[3840,2160]]){
 for(let i=0;i<120;i++){
  let a=i*.0008;
  let q=[.3+a,.25,.72,.18+a,.8,.73,.25,.75-a];
  let m=warp(q,w,h);assert(m);
  [[0,0],[640,0],[640,504],[0,504]].forEach(([x,y],j)=>{
   let z=m[3]*x+m[7]*y+1;
   assert(Math.abs((m[0]*x+m[4]*y+m[12])/z-q[j*2]*w)<1e-6);
   assert(Math.abs((m[1]*x+m[5]*y+m[13])/z-q[j*2+1]*h)<1e-6);
  });
 }
}
assert.equal(warp(Array(8).fill(1),100,100),null);
let t=0,tick,painted=[],tiles=0;
const ctx=new Proxy({createImageData:(x,y)=>({data:new Uint8ClampedArray(x*y*4)})},{get:(o,k)=>o[k]||(()=>{})});
const canvas=()=>({style:{},getContext:()=>ctx}),lcd=canvas(),signal=canvas(),probe=canvas();
let win={wfsPainted:k=>painted.push(k)};
vm.runInNewContext(fs.readFileSync(__dirname+"/terminal.js","utf8"),{
 window:win,innerWidth:1920,innerHeight:1080,performance:{now:()=>t},
 requestAnimationFrame:fn=>{tick=fn;return 1},cancelAnimationFrame:()=>{tick=null},
 document:{getElementById:k=>k==="lcd"?lcd:k==="probe"?probe:signal,createElement:()=>{tiles++;return canvas()}}
});
win.wfsProbe("Current State  Draw");
assert.equal(probe.style.display,"block");assert.match(probe.textContent,/UNKNOWN/);
win.wfsProbe("");assert.equal(probe.style.display,"none");
for(let id=1;id<=30;id++){
 for(let s=1;s<=7;s++){
  win.wfsTerminal([id,s,id%4,Number(s<5),.65,.8,1,1,1,id%2,.6,.2,.2,.8,.2,.8,.8,.2,.8,.25,1].join(" "));
  t+=25;tick();
  if(s<5)assert.match(lcd.style.transform,/matrix3d/);
  if(s===5)assert.equal(signal.style.display,"block");
 }
 win.wfsTerminal("");assert.equal(lcd.style.display,"none");assert.equal(signal.style.display,"none");
}
assert.equal(tiles,4);assert.equal(painted.length,60);assert.equal(painted.filter(x=>x.endsWith("/peak")).length,30);
console.log("PASS 480 LCD homographies / 30 complete JS transitions / four reused noise tiles");
