let film=null;
function movieWindow(i){
 const f=film;if(!f)return;
 for(let j=i;j<Math.min(i+12,180);j++){
  if(f.frames[j])continue;
  const img=new Image();
  f.frames[j]=img;
  img.onload=()=>{
   if(f!==film)return;
   img.ready=true;
   if(!f.started&&f.frames.slice(0,5).filter(x=>x.ready).length===5){
    f.started=true;window.wfsFilmStatus(f.id+":1");
   }
  };
  img.onerror=()=>{if(f===film)window.wfsFilmStatus(f.id+":0")};
  img.src="film/"+j+".jpg";
 }
 for(let j=f.first;j<i-2;j++)delete f.frames[j];
 f.first=Math.max(0,i-2);
}
window.wfsPrepare=id=>{
 film={frames:[],id,first:0};
 movieWindow(0);
};
window.wfsEnd=()=>{film=null;hudPacket="";if(typeof glass!=="undefined"){glass=null;glassKey=""}previousFrame="";g.clearRect(0,0,screenLayer.width,screenLayer.height)};
function movieFrame(i,w,h){
 g.fillStyle="#111614";g.fillRect(0,0,w,h);
 if(!film)return;
 movieWindow(i);
 for(let k=i;k>=i-2;k--)if(film.frames[k]?.ready){
  film.last=film.frames[k];break;
 }
 if(film.last){
  const s=Math.min(w/1280,h/720);
  g.drawImage(film.last,(w-s*1280)/2,(h-s*720)/2,s*1280,s*720);
 }
}
