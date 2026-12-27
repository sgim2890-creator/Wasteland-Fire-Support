const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
let text=[],lines=[],jobs=[];
const ctx=new Proxy({fillText:(t)=>text.push(t),stroke(){lines.push(this.strokeStyle)}},{get:(o,k)=>o[k]||((...a)=>a.forEach(v=>{if(typeof v==='number')assert(Number.isFinite(v))}))});
const canvas={getContext:()=>ctx};
const app={window:{},document:{getElementById:()=>canvas},setTimeout:f=>jobs.push(f)};
vm.runInNewContext(fs.readFileSync('index.html','utf8').split('<script>')[1].split('</script>')[0],app);
for(const [w,h] of [[1280,720],[1920,1080],[3440,1440],[3840,2160]]){
 for(let i=0;i<300;i++){
  lines=[];text=[];
  let a=[w,h,+(i>100),1,0,8-i%9,8,i>150?-1:20,50,15,0,2,1,8,3,40,82,0,310,410,350,550,...Array(96).fill(400),+(i<40)];
  if(i<40)a.push(...Array(96).fill(500));
  a.push(200,350);
  app.window.wfsFrame(a.join(" ")+" |좌표 송신 완료.||3 8 89 13 200 300 200 300 420 380");
  assert(text.includes("1·2")&&text.includes("3")&&text.includes("지정  3 / 8"));
  assert(text.includes("좌표 송신 완료.")&&text.includes((8-i%9)+" / 8"));
  assert(lines.includes("#ff5262")&&lines.includes("#43fff2")===(i<40));
  assert.equal(canvas.width,w);assert.equal(canvas.height,h);
 }
}
assert.equal(jobs.length,1);
console.log("PASS 1200 mock canvas frames across 4 resolutions, scan, contacts, subtitles, salvo and timeout scheduling");
for(const [w,h] of [[1280,720],[1920,1080],[3440,1440],[3840,2160]])for(let mode=1;mode<=3;mode++){
 for(let i=0;i<90;i++){
  text=[];let a=Array(119).fill(0);
  const watch=+(i>=30);
  a.splice(0,5,w,h,watch,+(i!==0),0);
  let ext=[mode,1,1,i*30,55,16,i*30,1,3,4,1,500,500,500,i*4,600,600,40,100,1,1,2,3];
  for(let j=0;j<=8;j++)ext.push(500,500-j*40,620,500-j*40);
  ext.push(0,0,120,850,350,155,520,500,i*5,1);
  app.window.wfsFrame(a.join(" ")+"|응답||0 8 89 13|"+ext.join(" ")+"|◎;포격;Artillery;좌표|⋀;편대;Strafe;경로");
  if(mode===1)assert(text.includes("Strafe"));
  else assert(text.includes("응답"));
 }
}
console.log("PASS 1080 selection, arrow, ground route, cannon and impact frames");
