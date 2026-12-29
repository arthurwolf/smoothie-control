// Exact native equations: draw_eval.cpp:view_transform(meet), internal.hpp:snap.
// Draw primitive points are local to canvas, NOT viewport or DOM coordinates.
export type Bounds={width:number;height:number};
export type Point={x:number;y:number};
export type Rect=Point&Bounds;
const snap=(v:number)=>Math.max(-16777216,Math.min(16777216,Math.floor(v*64+0.5)/64));
export function meet(bounds:Bounds){
 if(!Number.isFinite(bounds.width)||!Number.isFinite(bounds.height)||bounds.width<=0||bounds.height<=0)throw Error('Invalid local draw bounds');
 const scale=Math.min(bounds.width/240,bounds.height/88);
 const tx=(bounds.width-240*scale)/2,ty=(bounds.height-88*scale)/2;
 const point=(x:number,y:number):Point=>({x:snap(tx+x*scale),y:snap(ty+y*scale)});
 const rect=(x:number,y:number,w:number,h:number):Rect=>{const a=point(x,y),b=point(x+w,y+h);return {...a,width:b.x-a.x,height:b.y-a.y}};
 return {scale,tx,ty,point,rect,snap};
}
export function expectedGeometry(bounds:Bounds,side:'before'|'after'){
 const f=meet(bounds),after=side==='after';
 return {scale:f.scale,box:f.rect(after?148:156,20,after?88:80,48),bar:f.rect(after?158:162,27,68,7),label:f.point(after?192:196,51),strokeWidth:snap(f.scale)};
}
export function glyphMargins(box:Rect,label:Point,bar:Rect,glyph:{advance:number;inkLeft:number;inkRight:number;ascent:number;descent:number}){
 // measureText with textAlign=center, textBaseline=middle, exactly the renderer.
 return {left:label.x-box.x-glyph.inkLeft,right:box.x+box.width-label.x-glyph.inkRight,advance:(box.width-glyph.advance)/2,top:label.y-glyph.ascent-(bar.y+bar.height),bottom:box.y+box.height-label.y-glyph.descent};
}
const sameRect=(p:any,r:Rect)=>p.x===r.x&&p.y===r.y&&p.width===r.width&&p.height===r.height;
const boundsOf=(pts:Point[]):Rect=>{const x=Math.min(...pts.map(p=>p.x)),y=Math.min(...pts.map(p=>p.y));return {x,y,width:Math.max(...pts.map(p=>p.x))-x,height:Math.max(...pts.map(p=>p.y))-y}};
export function isolateRight(draw:any[],bounds:Bounds,side:'before'|'after',label:string,clock:'runtime'|'passive'='runtime'){
 const e=expectedGeometry(bounds,side);
 const indices=(pred:(d:any)=>boolean)=>draw.map((d,i)=>pred(d)?i:-1).filter(i=>i>=0);
 const box=indices(d=>d.kind==='rounded_rect'&&sameRect(d,e.box));
 const bar=indices(d=>d.kind==='rect'&&sameRect(d,e.bar));
 const text=indices(d=>d.kind==='text'&&d.text===label&&d.x===e.label.x&&d.y===e.label.y&&d.anchor==='middle'&&d.baseline==='middle'&&d.text_role==='medium_body');
 // Native stroke_line emits a closed polyline for this plain unclipped outline.
 // Enforce exact expected fitted bounds and line width, no broad region ignore.
 const outline=indices(d=>d.kind==='polyline'&&d.closed===true&&d.width===e.strokeWidth&&Array.isArray(d.points)&&d.points.length>3&&sameRect(boundsOf(d.points),e.box));
 // Native render_screen_edit_preview has no BindingClock; animated opacity cannot resolve.
 const requiredBarCount=clock==='runtime'?1:0;
 if([box,text,outline].some(x=>x.length!==1)||bar.length!==requiredBarCount)throw Error('Fitted draw mismatch '+JSON.stringify({side,clock,expected:e,box,bar,text,outline,draw}));
 const selected=new Set([box[0],text[0],outline[0],...bar]);
 return {expected:e,box:draw[box[0]],bar:clock==='runtime'?draw[bar[0]]:null,label:draw[text[0]],outline:draw[outline[0]],unchanged:draw.filter((_,i)=>!selected.has(i))};
}
