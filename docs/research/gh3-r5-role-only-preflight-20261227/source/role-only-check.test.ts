import {test,expect} from 'bun:test'; 
import {meet} from './fitted-coordinates';
import {measureDrawGeometry,clearance,normalizedDraw} from './role-only-check';
for(const bounds of [{width:1084,height:152},{width:1904,height:152}])test('wide canvas '+bounds.width,()=>{
 const f=meet(bounds);
 const base=[
  {kind:'rounded_rect',...f.rect(4,20,72,48)},
  {kind:'rounded_rect',...f.rect(8,56,64,6)},
  {kind:'text',...f.point(40,44),text:'down',anchor:'middle',baseline:'middle',text_role:'caption'},
  {kind:'rounded_rect',...f.rect(156,20,80,48)},
  {kind:'rect',...f.rect(162,27,68,7)},
  {kind:'text',...f.point(196,51),text:'MACRO',anchor:'middle',baseline:'middle',text_role:'caption'}
 ];
 const candidate=base.map(d=>d.kind==='text'?{...d,text_role:'medium_body'}:d);
 const a=measureDrawGeometry(base,bounds,'caption','down','MACRO');
 const b=measureDrawGeometry(candidate,bounds,'medium_body','down','MACRO');
 expect(a).toEqual(b);expect(normalizedDraw(base)).toEqual(normalizedDraw(candidate));
 expect(b.right.box.width).toBeGreaterThan(138);
 const m=clearance(b.right,{advance:83.057,inkLeft:40,inkRight:41,ascent:10,descent:10},'right');
 expect(m.advance).toBeGreaterThan(27);
 expect(m.top).toBeGreaterThan(19);
 const wrong=base.map((d,i)=>i===3?{...d,width:80}:d);
 expect(()=>measureDrawGeometry(wrong,bounds,'caption','down','MACRO')).toThrow();
});
test('detected other draw mutation',()=>{
 const a=[{kind:'text',text:'MACRO',text_role:'caption',x:5},{kind:'rect',x:1}];
 expect(normalizedDraw(a)).not.toEqual(normalizedDraw([{...a[0],text_role:'medium_body'},{kind:'rect',x:2}]));
});
