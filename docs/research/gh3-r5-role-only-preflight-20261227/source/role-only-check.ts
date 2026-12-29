import {meet,type Bounds,type Point,type Rect} from './fitted-coordinates';
const sameRect=(a:Rect,b:Rect)=>a.x===b.x&&a.y===b.y&&a.width===b.width&&a.height===b.height;
const samePoint=(a:Point,b:Point)=>a.x===b.x&&a.y===b.y;
function unique(draw:any[],description:string,predicate:(d:any)=>boolean){
 const results=draw.filter(predicate);
 if(results.length!==1)throw Error('Expected exactly one '+description+'; got '+results.length+'; draw='+JSON.stringify(draw));
 return results[0];
}
export function measureDrawGeometry(draw:any[],bounds:Bounds,role:string,leftText:string,rightText:string){
 const f=meet(bounds);
 function side(name:'left'|'right',box:Rect,bar:Rect,label:Point,text:string){
  const actualBox=unique(draw,name+' box',d=>d.kind==='rounded_rect'&&sameRect(d,box));
  const actualBar=unique(draw,name+' bar',d=>d.kind===(name==='left'?'rounded_rect':'rect')&&sameRect(d,bar));
  const actualLabel=unique(draw,name+' label',d=>d.kind==='text'&&d.text===text&&d.anchor==='middle'&&d.baseline==='middle'&&d.text_role===role&&samePoint(d,label));
  // Retain actual local CSS-space geometry, not authored view-box dimensions.
  return {box:{x:actualBox.x,y:actualBox.y,width:actualBox.width,height:actualBox.height},bar:{x:actualBar.x,y:actualBar.y,width:actualBar.width,height:actualBar.height},label:{x:actualLabel.x,y:actualLabel.y}};
 }
 return {left:side('left',f.rect(4,20,72,48),f.rect(8,56,64,6),f.point(40,44),leftText),right:side('right',f.rect(156,20,80,48),f.rect(162,27,68,7),f.point(196,51),rightText)};
}
type Glyph={advance:number;inkLeft:number;inkRight:number;ascent:number;descent:number};
export function clearance({box,bar,label}:{box:Rect;bar:Rect;label:Point},g:Glyph,side:'left'|'right'){
 return {left:label.x-box.x-g.inkLeft,right:box.x+box.width-label.x-g.inkRight,advance:(box.width-g.advance)/2,
  top:label.y-g.ascent-(side==='left'?box.y:bar.y+bar.height),
  bottom:(side==='left'?bar.y:box.y+box.height)-label.y-g.descent};
}
export function normalizedDraw(draw:any[]){return draw.map(d=>d.kind==='text'?{...d,text_role:'role-only'}:d)}
