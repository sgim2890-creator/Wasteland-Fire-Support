const fs=require("fs"),vm=require("vm"),assert=require("assert").strict;
const elements=[],events=[];
let lines=0;
const ctx=new Proxy({stroke:()=>lines++},{get:(o,k)=>o[k]||(()=>{})});
const box=()=>({appendChild:e=>elements.push(e),style:{},getContext:()=>ctx});
const window={wfsAdjust:s=>events.push(s)};
const document={body:box(),head:box(),createElement:tag=>({...box(),tag})};
const env={document,window,innerWidth:3440,innerHeight:1440};
vm.runInNewContext(fs.readFileSync("adjust.js","utf8"),env);
const msg=[25,1,10000,1,1,1,5,130,90,6,1,"READY",1,0,0,0,0,0,0,1,.25,1,1,0,...Array(36).fill(.5),1,15,1];
const call=()=>window.wfsAlignment(msg.join(" "));
call();assert.equal(events[0],"25 17 0");assert(lines>=21);
const pane=elements.find(e=>e.id==="alignment"),canvas=elements.find(e=>e.id==="alignCanvas");
const inputs=elements.filter(e=>e.tag==="input"),buttons=elements.filter(e=>e.tag==="button");
assert.equal(inputs.length,9);assert.equal(pane.style.display,"block");
for(let i=0;i<9;i++){
 inputs[i].value=1;inputs[i].oninput();
 assert.equal(events.at(-1),"25 "+i+" 1");
 buttons[2*i].onclick();buttons[2*i+1].onclick();
}
for(let i=18;i<buttons.length;i++)buttons[i].onclick();
for(let op=9;op<18;op++)assert(events.some(e=>e.split(" ")[1]==op));
msg[40]=2;call();
msg[1]=0;msg[22]=0;call();assert.equal(pane.style.display,"none");assert.equal(canvas.style.display,"none");
msg[0]=24;msg[1]=1;call();assert.equal(pane.style.display,"none");
window.wfsAlignment("");inputs[0].oninput();assert.equal(events.at(-1),"25 16 0");
console.log("PASS alignment 63-field packet, 9 controls, guides, action dispatch, stale session, hide and reset");
