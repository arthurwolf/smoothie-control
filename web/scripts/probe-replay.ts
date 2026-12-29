// Ours
import './probe-render';
import type {MachineSnapshot, JsonValue} from '@smoothie-control/contracts';

interface Recording {
    defaults:Record<string,JsonValue>;
    timeline:MachineSnapshot[];
    shape:string;
    group:string;
    variation?:string;
}
interface Archive {
    displays:number[][];
    review:string;
    themes:Record<string,string>;
    recordings:Record<string,Recording>;
}
type Position=readonly number[];
const element=(id:string):HTMLElement=>document.getElementById(id)!;
const select=(id:string):HTMLSelectElement=>element(id) as HTMLSelectElement;
const archive:Archive=JSON.parse(element('recordings').textContent!);
const canvas=element('mill') as HTMLCanvasElement;
const brush=canvas.getContext('2d')!;
const seek=element('seek') as HTMLInputElement;
const detail=element('detail') as HTMLInputElement;
const recording=():Recording=>archive.recordings[select('variation').value]!;
const display=select('display');
const theme=select('theme');
const devices=select('devices');
for(const [w,h] of archive.displays)display.add(new Option(w+' × '+h+(w===h?' round':''),w+'x'+h));
for(const key of Object.keys(archive.themes))theme.add(new Option(key,key));
display.value='480x320';
theme.value='light';
let cursor=0;
let timer:number|undefined;

/** Draw the external test fixture separately from the panel's evidence. */
function mill(record:Recording, index:number):void{
    const frames=record.timeline.slice(0,index+1);
    const state=frames.at(-1)!.probing!;
    const path=frames.map(f=>f.probing!.position.length?f.probing!.position:f.probing!.leg_start).filter(p=>p.length===3);
    const pos=path.at(-1);
    const setter=record.group==='setter';
    const scale=detail.checked?22:11;
    const origin=detail.checked&&pos?pos:[0,0,setter?0:-4];
    const project=([x=0,y=0,z=0]:Position):[number,number]=>[
        480+scale*.866*(x-origin[0]!-y+origin[1]!),365+scale*(.44*(x-origin[0]!+y-origin[1]!)-.85*(z-origin[2]!))];
    const draw=(points:Position[],color:string,fill=false):void=>{
        brush.beginPath();
        for(const p of points)brush.lineTo(...project(p));
        if(fill){brush.closePath();brush.fillStyle=color;brush.fill();}
        else{brush.strokeStyle=color;brush.stroke();}
    };
    const disc=(p:Position,r:number,color:string):void=>{
        brush.beginPath();brush.ellipse(...project(p),r*scale,r*scale*.51,0,0,Math.PI*2);
        brush.fillStyle=color;brush.fill();
    };
    brush.clearRect(0,0,960,680);
    brush.lineWidth=2;
    const block=(half:number,z:number,base:number):void=>{
        const a=[-half,half,z],b=[half,half,z],c=[half,-half,z],d=[half,half,base];
        draw([a,b,d,[-half,half,base]],'#3c5466',true);
        draw([c,b,d,[half,-half,base]],'#294357',true);
        draw([a,b,c,[-half,-half,z]],'#658192',true);
    };
    block(23,-12,-15);
    for(let i=-20;i<=20;i+=5)draw([[i,-23,-12],[i,23,-12]],'#314a5e');
    if(setter){
        for(let z=-12;z<=0;z+=.2)disc([0,0,z],4,z<0?'#97633a':'#ffc779');
    }else if(record.shape==='sphere'){
        const [x,y]=project([0,0,-9]);
        const r=9*scale;
        const shade=brush.createRadialGradient(x-.32*r,y-.45*r,0,x,y,r);
        shade.addColorStop(0,'#e1faff');shade.addColorStop(1,'#306477');
        brush.fillStyle=shade;brush.beginPath();brush.arc(x,y,r,0,Math.PI*2);brush.fill();
    }else if(['boss','arc','taper'].includes(record.shape)){
        for(let z=-12;z<=0;z+=.25)disc([0,0,z],11,z<0?'#394f61':'#7798a9');
    }else if(!record.variation||state.routine!=='part_presence'){
        block(15,0,-12);
        if(record.shape==='bore')disc(record.variation?[1,-1,0]:[0,0,0],10,'#152431');
        if(record.shape==='pattern'){
            const count=state.routine==='bolt_circle'?6:2;
            for(let i=0;i<count;i++){
                const angle=8*Math.PI/180+i*2*Math.PI/count;
                disc([12*Math.cos(angle),12*Math.sin(angle),0],4.5,'#152431');
            }
        }
        if(['slot','pocket'].includes(record.shape)){
            const w=record.shape==='slot'?6:11;
            draw([[-w,-10,0],[w,-10,0],[w,10,0],[-w,10,0]],'#243a4b',true);
        }
    }
    brush.lineWidth=3;
    draw([[-2,0,0],[2,0,0]],'#fff');draw([[0,-2,0],[0,2,0]],'#fff');
    draw(path,'#86f4d8');
    for(let i=0;i<state.contacts.length;i+=6)disc(state.contacts.slice(i,i+3),.56,'#ffb34e');
    if(pos){
        if(state.destination.length===3){
            brush.setLineDash([9,7]);draw([pos,state.destination],'#ffb34e');brush.setLineDash([]);
        }
        const [x,y]=project(pos);
        brush.fillStyle='#97b4ca';brush.fillRect(x-19,y-300,38,220);
        brush.fillStyle='#d3e4eb';brush.fillRect(x-24,y-110,48,30);
        brush.fillStyle='#c0d4db';brush.fillRect(x-(setter?14:4),y-80,setter?28:8,80);
        if(!setter){
            brush.fillStyle='#f03963';brush.beginPath();brush.arc(x,y,10,0,Math.PI*2);brush.fill();
            brush.fillStyle='white';brush.beginPath();brush.arc(x-3,y-4,2,0,Math.PI*2);brush.fill();
        }
    }
    element('readout').textContent=state.stage+' · '+state.contacts.length/6+(state.contacts.length===6?' contact\n':' contacts\n')+
        (pos?(state.position.length?'Observed ':'Last ')+pos.map((v,i)=>'XYZ'[i]+v.toFixed(3)).join('  ')+' mm':'Position unavailable');
}

/** Paint only recorded observations. No application or transport is constructed. */
function render():void{
    const current=recording();
    const [width,height]=display.value.split('x').map(Number);
    const input={width:width!,height:height!,theme:archive.themes[theme.value]!,review:archive.review,
        defaults:current.defaults,snapshot:current.timeline[cursor]!};
    const surface=element('surface');
    surface.style.width=width+'px';surface.style.height=height+'px';
    surface.style.borderRadius=width===height?'50%':'0';
    const frame=window.paint(input);
    surface.dataset.scene=frame.alarm?'alarm':'review';
    seek.max=String(current.timeline.length-1);
    seek.value=String(cursor);
    element('count').textContent=(cursor+1)+' / '+current.timeline.length;
    mill(current,cursor);
}
/** Cancel the only playback clock before stepping or changing routines. */
function pause():void{
    window.clearTimeout(timer);timer=undefined;
    element('play').textContent=cursor===recording().timeline.length-1?'Replay':'Play';
}
/** Bound seeks to the selected recording. */
function jump(index:number):void{
    cursor=Math.max(0,Math.min(index,recording().timeline.length-1));
    pause();render();
}
/** Advance in observation order, without estimating intermediate coordinates. */
function advance():void{
    if(cursor===recording().timeline.length-1){pause();return;}
    element('play').textContent='Pause';
    timer=window.setTimeout(()=>{cursor++;render();advance();},650/Number(select('speed').value));
}
element('play').onclick=()=>{
    if(timer!==undefined){pause();return;}
    if(cursor===recording().timeline.length-1)jump(0);
    advance();
};
element('next').onclick=()=>jump(cursor+1);
element('back').onclick=()=>jump(cursor-1);
element('reset').onclick=()=>jump(0);
/** Only offer variations recorded for this routine. */
function choose():void{
    const key=select('routine').value;
    const cases=select('variation');
    cases.replaceChildren(new Option('Nominal',key));
    const other=archive.recordings[key+'.variant'];
    if(other?.variation)cases.add(new Option(other.variation,key+'.variant'));
    cases.disabled=!other;
    jump(0);
}
// Device changes only select recordings. They never alter a controller snapshot.
/** Stop playback before removing unavailable routines and their fault cases. */
function filter_devices():void{
    window.clearTimeout(timer);
    timer=undefined;
    const routines=select('routine');
    const previous=routines.value||'reference_sphere';
    routines.replaceChildren();
    select('variation').replaceChildren();
    for(const [key,record] of Object.entries(archive.recordings)){
        if(record.variation)continue;
        const device=record.group==='setter'?'setter':'probe';
        if(devices.value==='both'||devices.value===device)routines.add(new Option(key.replaceAll('_',' '),key));
    }
    const available=routines.length>0;
    for(const id of ['routine','variation','speed','theme','display','detail'])element(id).parentElement!.hidden=!available;
    element('panels').hidden=element('playback').hidden=!available;
    element('unavailable').hidden=available;
    if(!available){
        element('surface').replaceChildren();
        brush.clearRect(0,0,canvas.width,canvas.height);
        element('readout').textContent='';
        return;
    }
    if([...routines.options].some(option=>option.value===previous))routines.value=previous;
    choose();
}
devices.onchange=filter_devices;
select('routine').onchange=choose;
select('variation').onchange=()=>jump(0);
seek.oninput=()=>jump(seek.valueAsNumber);
detail.onchange=display.onchange=theme.onchange=render;
filter_devices();
