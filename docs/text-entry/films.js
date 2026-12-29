(()=>{
const el=id=>document.getElementById(id),still=el('still'),picture=still.querySelector('img'),dot=still.querySelector('span'),slider=el('position'),zoom=el('film-zoom')
let film,index,timer
function pause(){clearTimeout(timer);timer=null;el('play').textContent='Play'}
function show(i){
 index=i;slider.value=i
 const frame=film.steps[i]
 picture.src='text-entry/'+frame.file
 zoom.querySelector('img').src=picture.src
 picture.alt=film.title+' — '+frame.text
 dot.hidden=!frame.point
 if(frame.point){dot.style.left=frame.point[0]+'%';dot.style.top=frame.point[1]+'%'}
 el('film-caption').textContent=(i+1)+' / '+film.steps.length+'　'+frame.text
 el('prev').disabled=i===0;el('next').disabled=i===film.steps.length-1
 if(el('next').disabled){pause();el('play').textContent='Replay'}
}
function run(i){
 pause();show(i)
 if(!el('next').disabled){
 el('play').textContent='Pause'
 timer=setTimeout(()=>run(i+1),film.steps[i].hold||1200)
 }
}
function select(item){
 pause();film=item;slider.max=item.steps.length-1
 still.parentElement.classList.toggle("resizing",item.id==="switch")
 for(const btn of el('film-tabs').children)btn.setAttribute('aria-pressed',String(btn.textContent===item.label))
 for(const key of ['meta','title','story','check'])el('film-'+key).textContent=item[key]
 show(0)
}
for(const item of recordings){
 const btn=document.createElement('button');btn.textContent=item.label;btn.onclick=()=>select(item);el('film-tabs').append(btn)
}
el('film-result').textContent=recordings.length+' checks passed on five display sizes. Choose a recording and press Play, or step through the taps. These are browser captures with a simulated controller.'
el('play').onclick=()=>timer?pause():run(el('next').disabled?0:index)
el('again').onclick=()=>run(0)
el('prev').onclick=()=>{pause();show(index-1)}
el('next').onclick=()=>{pause();show(index+1)}
slider.oninput=()=>{pause();show(Number(slider.value))}
still.onclick=()=>{pause();zoom.querySelector('img').src=picture.src;zoom.showModal()}
zoom.onclick=()=>zoom.close()
el('recordings').ontoggle=()=>{if(!el('recordings').open)pause()}
select(recordings[0])
})()
