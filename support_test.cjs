const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync('support.html','utf8');
const nodes={};
for(const [,id] of html.matchAll(/id="([^"]+)"/g)){
 assert(!nodes[id],id);nodes[id]={style:{},hidden:true,offsetWidth:300,offsetHeight:260};
}
let t=1,frame;
const app={document:{getElementById:id=>nodes[id]},performance:{now:()=>t},window:{addEventListener(){}},
 requestAnimationFrame:f=>frame=f,setTimeout(){},clearTimeout(){},innerWidth:1920,innerHeight:1080};
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0],app);
const line=[0,500,0,0,72,97,55,100,94,500,900,2200,1,0,0,0,0,0,7,7,1,1,300,3,0,0,50,100,200,2,2,2,1,1,0];
const draw=()=>app.window.supportFrame(line.join(','));
draw();assert.match(nodes.qty0.textContent,/자유 호출/);assert(!nodes.rewards.hidden);
t=400;frame();assert.equal(nodes.gain.textContent,'+300');assert(+nodes.scoreBody.style.opacity>.96);
assert.match(nodes.why0.textContent+nodes.why1.textContent,/헤드샷/);
line[21]=2;line[22]=400;draw();t=640;frame();assert.equal(nodes.gain.textContent,'+400');
t=2400;frame();assert(nodes.score.hidden);
for(let i=0;i<3;i++){
 line[2]=i;line[3]=1;line[0]=3;line[21]=0;draw();
 assert(nodes['reward'+i].className.includes('picked'));assert.equal(nodes.rewards.className,'expanded');
 assert.match(nodes['qty'+i].textContent,/호출권/);
}
line[0]=4;line[17]=45;line[19]=1;draw();assert.match(nodes.detail2.textContent,/45초/);
line[7]=130;line[8]=55;draw();assert.equal(nodes.rewards.style.opacity,.55);assert.match(nodes.rewards.style.transform,/1.3/);
line[32]=0;draw();assert(nodes.rewards.hidden);
console.log('PASS standalone UI, three rows, ticket limits, selection, cooldown, popup animation and hide');
