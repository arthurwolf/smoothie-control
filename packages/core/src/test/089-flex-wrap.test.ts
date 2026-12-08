// External
import {describe,expect,it} from 'bun:test';
// Ours
import {success,type LayoutDefinition,type NodeDefinition,type RenderFrame} from '@smoothie-control/contracts';
import {Driver,config,frame,screen} from './runtime_helpers.ts';
const button=(id:string,layout:LayoutDefinition={}):NodeDefinition=>({id,kind:'button',layout:{width:40,height:20,...layout}});
function render(children:readonly NodeDefinition[],layout:LayoutDefinition={},width=100,height=100):RenderFrame{
 return frame(new Driver({viewport:{...config().viewport,width,height}}).load(screen('wrap',children,{root:{id:'root',kind:'container',layout:{direction:'row',wrap:true,gap:4,...layout},children}})));
}
const box=(f:RenderFrame,id:string)=>f.nodes.find(n=>n.id===id)!.bounds;
describe('multi-line child flex geometry',()=>{
 it('measures wrapped intrinsic height so the following sibling is not overlapped',()=>{
  const children=[{id:'group',kind:'container',layout:{direction:'row',wrap:true,gap:4,width:100},children:[button('a'),button('b'),button('c')]},button('after') ] as const;
  const f=render(children,{direction:'column',wrap:false,align:'start'},100,120);
  expect(box(f,'group').height).toBe(44);expect(box(f,'after').y).toBe(48);
 });
 it('clamps basis before deciding membership',()=>{
  const f=render([button('a',{basis:90,max_width:40}),button('b',{basis:90,max_width:40})]);
  expect(box(f,'b')).toEqual({x:44,y:0,width:40,height:20});
 });
 it('packs empty, singleton, exact-fit and just-over boundaries',()=>{
  expect(render([]).nodes.length).toBe(1);
  expect(box(render([button('a')]),'a')).toEqual({x:0,y:0,width:40,height:20});
  expect(box(render([button('a',{width:48}),button('b',{width:48})]),'b').y).toBe(0);
  expect(box(render([button('a',{width:48}),button('b',{width:48.015625})]),'b').y).toBe(24);
 });
 it('keeps oversized singleton minimums and clips overflow',()=>{
  const f=render([button('a',{width:140,min_width:120}),button('b')]);
  expect(box(f,'a').width).toBe(120);expect(box(f,'b').y).toBe(24);
  expect(f.nodes.find(n=>n.id==='a')!.clip.width).toBe(100);
 });
 it('resolves percentages against the entire inner axis and grows each line independently',()=>{
  const f=render([button('a',{width:{percent:40},grow:1}),button('b',{width:{percent:40},grow:1}),button('c',{width:40,grow:1})]);
  expect(box(f,'a').width).toBe(48);expect(box(f,'b').x).toBe(52);expect(box(f,'c')).toEqual({x:0,y:24,width:100,height:20});
 });
 it('clamps a wrapping container before its intrinsic line measurement',()=>{
  const group:NodeDefinition={id:'group',kind:'container',layout:{direction:'row',wrap:true,max_width:84,gap:4},children:[button('a'),button('b'),button('c')]};
  const f=render([group,button('after')],{direction:'column',wrap:false,align:'start'},200,140);
  expect(box(f,'group')).toEqual({x:0,y:0,width:84,height:44});expect(box(f,'after').y).toBe(48);
 });
 it('uses final ratio cross extent when a line grows',()=>{
  const f=render([button('a',{width:40,height:'auto',grow:1,aspect_ratio:2}),button('b',{width:80})]);
  expect(box(f,'a').height).toBe(50);expect(box(f,'b').y).toBe(54);
 });
 it('wraps columns and honors cross and main alignment independently',()=>{
  const f=render([button('a',{width:20,height:40}),button('b',{width:30,height:40}),button('c',{width:20,height:40})],{direction:'column',align:'center',justify:'end'},100,100);
  expect(box(f,'a')).toEqual({x:5,y:16,width:20,height:40});expect(box(f,'c')).toEqual({x:34,y:60,width:20,height:40});
 });
 it('uses remeasured nested cross size after singleton shrink',()=>{
  const nested:NodeDefinition={id:'nested',kind:'container',layout:{direction:'row',wrap:true,width:140,gap:4},children:[button('a'),button('b'),button('c')]};
  const f=render([nested,button('after',{width:100})]);
  expect(box(f,'nested').height).toBe(44);expect(box(f,'after').y).toBe(48);
 });
 it('reforms lines and clamps scroll after viewport changes',()=>{
  const children=[button('a'),button('b'),button('c'),button('d'),button('e')];
  const d=new Driver({viewport:{...config().viewport,width:84,height:30}});
  d.load(screen('scrollwrap',children,{root:{id:'root',kind:'container',layout:{direction:'row',wrap:true,gap:4,overflow:'scroll'},children}}));
  const f=frame(d.send({kind:'input',event:{kind:'scroll',node_id:'root',source:'pointer',timestamp:1,repeat:false,dx:0,dy:1000}}));
  // The overflowing viewport reserves 6 px at each edge until the content fits.
  expect(box(f,'a').y).toBe(-44);expect(box(f,'e').y).toBe(4);
  const wide=frame(d.send({kind:'viewport_changed',viewport:{...config().viewport,width:240,height:100}}));
  expect(box(wide,'a').y).toBe(0);expect(box(wide,'e').y).toBe(0);
 });
 it('remeasures wrapped text at its final allocated main size',()=>{
  const children:NodeDefinition[]=[{id:'text',kind:'text',text:'x'.repeat(32),wrap:'char',layout:{width:140}},button('after',{width:100})];
  const d=new Driver({viewport:{...config().viewport,width:100,height:140},measurement_port:{...config().measurement_port,measure_text:r=>success({width:Math.min(r.text.length*8,r.max_width),height:Math.ceil(r.text.length*8/Math.max(1,r.max_width))*16,baseline:12})}});
  const f=frame(d.load(screen('textwrap',children,{root:{id:'root',kind:'container',layout:{direction:'row',wrap:true,gap:4},children}})));
  expect(box(f,'text').height).toBe(48);expect(box(f,'after').y).toBe(52);
 });
 it('keeps percentage text constraints relative to the full parent axis',()=>{
  const children:NodeDefinition[]=[{id:'text',kind:'text',text:'x'.repeat(32),wrap:'char',layout:{width:140,max_width:{percent:50}}},button('after',{width:100})];
  const d=new Driver({viewport:{...config().viewport,width:100,height:200},measurement_port:{...config().measurement_port,measure_text:r=>success({width:Math.min(r.text.length*8,r.max_width),height:Math.ceil(r.text.length*8/Math.max(1,r.max_width))*16,baseline:12})}});
  const f=frame(d.load(screen('textpercent',children,{root:{id:'root',kind:'container',layout:{direction:'row',wrap:true,gap:4},children}})));
  expect(box(f,'text').width).toBe(50);expect(box(f,'text').height).toBe(96);expect(box(f,'after').y).toBe(100);
 });
 it('remeasures an advisory inside a sidebar body at its allocated width',()=>{
  const children:NodeDefinition[]=[
   {id:'sidebar',kind:'container',layout:{width:40,shrink:0}},
   {id:'body',kind:'container',layout:{direction:'column',grow:1,basis:0,overflow:'scroll',gap:4},children:[
    {id:'advisory',kind:'text',text:'x'.repeat(12),wrap:'char',layout:{height:'auto',shrink:0}},
    button('after'),
   ]},
  ];
  const d=new Driver({viewport:{...config().viewport,width:100,height:140},measurement_port:{...config().measurement_port,measure_text:r=>success({width:Math.min(r.text.length*8,r.max_width),height:Math.ceil(r.text.length*8/Math.max(1,r.max_width))*16,baseline:12})}});
  const f=frame(d.load(screen('sidebarwrap',children,{root:{id:'root',kind:'container',layout:{direction:'row',align:'stretch',gap:4},children}})));
  expect(box(f,'body').width).toBe(56);
  expect(box(f,'advisory').height).toBe(32);
  expect(box(f,'after').y).toBe(36);
  const compact=frame(d.send({kind:'viewport_changed',viewport:{...config().viewport,width:100,height:50}}));
  expect(box(compact,'advisory').height).toBe(32);
  expect(compact.nodes.find(n=>n.id==='after')!.clip.height).toBeLessThan(20);
  const end=frame(d.send({kind:'input',event:{kind:'scroll',node_id:'body',source:'pointer',timestamp:1,repeat:false,dx:0,dy:1000}}));
  expect(end.nodes.find(n=>n.id==='after')!.clip).toEqual(box(end,'after'));
  expect(box(end,'sidebar')).toEqual(box(compact,'sidebar'));
 });
 it('wraps explicit-width groups inside the allocated chord band',()=>{
  const children:NodeDefinition[]=[{id:'group',kind:'container',layout:{direction:'row',wrap:true,width:200,height:60,gap:4},children:[button('a'),button('b'),button('c')]}];
  const f=frame(new Driver({viewport:{...config().viewport,width:200,height:200,shape:'round'}}).load(screen('chordwrap',children)));
  expect(box(f,'group').width).toBeLessThan(200);expect(box(f,'a').y).toBe(box(f,'b').y);expect(box(f,'c').y).toBe(box(f,'a').y+24);
 });
 it('keeps wrapped round roots inside the inscribed safe rectangle',()=>{
  const children=[button('a',{width:60}),button('b',{width:60}),button('c',{width:60})];
  const f=frame(new Driver({viewport:{...config().viewport,width:200,height:200,shape:'round'}}).load(screen('roundwrap',children,{root:{id:'root',kind:'container',layout:{direction:'row',wrap:true,gap:4},children}})));
  expect(box(f,'a').y).toBe(box(f,'b').y);expect(box(f,'c').y).toBe(box(f,'a').y+24);
  for(const n of f.nodes.filter(n=>n.id!=='root')){const b=n.bounds;for(const [x,y] of [[b.x,b.y],[b.x+b.width,b.y+b.height]])expect(Math.hypot(x!-100,y!-100)).toBeLessThanOrEqual(100.03);}
 });
});
