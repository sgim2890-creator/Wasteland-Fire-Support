const fs=require("fs"),vm=require("vm"),assert=require("assert/strict");
const marks=[],labels=[],queue=[],status=[];
const ctx=new Proxy({
 drawImage(x){if(x.src)marks.push(x.src)},fillText(s){labels.push(s)},
 createRadialGradient:()=>({addColorStop(){}})
},{get:(o,k)=>o[k]||((...a)=>a.forEach(x=>{if(typeof x==="number")assert(Number.isFinite(x))}))});
const canvas={getContext:()=>ctx};
let missing=false;
const app={document:{getElementById:()=>canvas,createElement:()=>canvas},window:{wfsFilmStatus:s=>status.push(s)},setTimeout:()=>{},Image:class{
 set src(s){this.path=s;queue.push(()=>missing?this.onerror():this.onload())} get src(){return this.path}
}};
const html=fs.readFileSync("index.html","utf8");
for(let s of [html.split("<script>")[1].split("</script>")[0],...["film.js","gunhud.js"].map(f=>fs.readFileSync(f,"utf8"))])vm.runInNewContext(s,app);
const w=app.window;
function flush(){while(queue.length)queue.shift()()}
w.wfsPrepare('101');flush();assert.deepEqual(status,['101:1']);
for(let i=0;i<180;i++){
 w.wfsGun("1280 720 "+i);flush();
 assert.equal(marks[i],"film/"+i+".jpg");
}
w.wfsEnd();missing=true;w.wfsPrepare('102');flush();assert(status.includes('102:0'));w.wfsEnd();
for(const [x,y] of [[1280,720],[1920,1200],[3440,1440],[5120,1440]])for(let m=0;m<4;m++){
 labels.length=0;
 w.wfsGun([x,y,-1,m,180,90,59,100,1,3,0,100,95,10,8,0,0,89,86,84,0,1,80,146,79,500,10,0,0,0,1,1,250,240,2,410,330].join(" "));
 for(const s of ['33MM AUTO CANNON','과열 · 냉각 중','▼','◆'])assert(labels.includes(s));
}
labels.length=0;
w.wfsGun([1280,720,-1,0,180,0,-1,100,12,4,0,100,95,10,8,0,0,89,86,84,0,0,500,146,-1,500,10,0,0,1,1,112,340,200].join(" "));
for(const s of ["▼ ×12","관측 전용 · 셀 경계 밖","잔여","∞","관측 500 / 500 m"])assert(labels.includes(s));
const packet=(scale,en=0)=>[1280,720,-1,0,15,85,9,1200,30,2,0,scale,95,10,8,0,en,89,86,84,0,1,80,146,79,500,10,0,0,0,1,
 1,640,360,1,641,360,1,280,250,1,285,250,1,640,450,1,640,660].join(" ");
labels.length=0;w.wfsGun(packet(100));
assert.equal(labels.filter(x=>x==="▼").length,2);
for(const x of ["보호 범위 · 사격 제한","15","85%","9 s"])assert(labels.includes(x));
labels.length=0;w.wfsGun(packet(100));assert.equal(labels.length,0);
w.wfsEnd();w.wfsGun(packet(100));assert(labels.includes("탄약"));
for(const scale of [60,100,140])for(const en of [0,1]){
 labels.length=0;w.wfsGun(packet(scale,en));
 assert(labels.includes(en?"HOLD FIRE":"보호 범위 · 사격 제한"));
}
console.log("PASS 4.1.1 HUD collisions, cache invalidation, scale and language");
console.log("PASS mock Prisma callbacks, 180 frame order, missing image, 16 mode/aspect combinations");
