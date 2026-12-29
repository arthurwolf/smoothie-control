import {expect,test} from 'bun:test';
import {expectedGeometry,glyphMargins,isolateRight} from './fitted-coordinates';
const bounds={width:1904,height:152};
test('1920x720 wide fixture inner canvas 1904x152 native meet plus snap',()=>{
 const p=expectedGeometry(bounds,'before'),q=expectedGeometry(bounds,'after');
 expect(p.scale).toBe(152/88);
 expect(p.box).toEqual({x:1014.1875,y:34.546875,width:138.171875,height:82.90625});
 expect(q.box).toEqual({x:1000.359375,y:34.546875,width:152,height:82.90625});
 expect(p.bar).toEqual({x:1024.546875,y:46.640625,width:117.453125,height:12.09375});
 expect(q.bar).toEqual({x:1017.640625,y:46.640625,width:117.453125,height:12.09375});
 expect(p.label).toEqual({x:1083.265625,y:88.09375});expect(q.label).toEqual({x:1076.359375,y:88.09375});
});
test('1100x560 boundary retains vertical fit, different horizontal translation',()=>{
 expect(expectedGeometry({width:1084,height:152},'before').box).toEqual({x:604.1875,y:34.546875,width:138.171875,height:82.90625});
});
test('actual historical 83.06px advance compared to fitted box, not authored units',()=>{
 const p=expectedGeometry(bounds,'before');
 // Ink/sides are illustrative only: actual centered metrics require browser run.
 const m=glyphMargins(p.box,p.label,p.bar,{advance:83.05726623535156,inkLeft:40,inkRight:40,ascent:10,descent:8});
 expect(m.advance).toBeGreaterThan(27);expect(m.left).toBeGreaterThan(28);expect(m.right).toBeGreaterThan(28);
});
test('only exact right box, closed stroke, bar and label extracted; authored units rejected',()=>{
 const e=expectedGeometry(bounds,'before');
 const p=[{kind:'rounded_rect',...e.box,color:'#111'},{kind:'polyline',closed:true,width:e.strokeWidth,points:[{x:e.box.x,y:e.box.y},{x:e.box.x+e.box.width,y:e.box.y},{x:e.box.x+e.box.width,y:e.box.y+e.box.height},{x:e.box.x,y:e.box.y+e.box.height}],color:'#222'},{kind:'rect',...e.bar,color:'#333'},{kind:'text',...e.label,text:'MACRO',anchor:'middle',baseline:'middle',text_role:'medium_body'},{kind:'circle',x:5,y:5,radius:3}];
 expect(isolateRight(p,bounds,'before','MACRO').unchanged).toEqual([p[4]]);
 expect(()=>isolateRight([{...p[0],x:156,width:80},...p.slice(1)],bounds,'before','MACRO')).toThrow('Fitted draw mismatch');
});

test('passive preview omits animated bar only and retains unrelated primitives',()=>{
 const e=expectedGeometry(bounds,'before');
 const p=[{kind:'rounded_rect',...e.box,color:'#111'},{kind:'polyline',closed:true,width:e.strokeWidth,points:[{x:e.box.x,y:e.box.y},{x:e.box.x+e.box.width,y:e.box.y},{x:e.box.x+e.box.width,y:e.box.y+e.box.height},{x:e.box.x,y:e.box.y+e.box.height}],color:'#222'},{kind:'text',...e.label,text:'MACRO',anchor:'middle',baseline:'middle',text_role:'medium_body'},{kind:'circle',x:5,y:5,radius:3}];
 const result=isolateRight(p,bounds,'before','MACRO','passive');
 expect(result.bar).toBeNull();expect(result.unchanged).toEqual([p[3]]);
 expect(()=>isolateRight(p,bounds,'before','MACRO','runtime')).toThrow('Fitted draw mismatch');
 expect(()=>isolateRight([...p,{kind:'rect',...e.bar,color:'#333'}],bounds,'before','MACRO','passive')).toThrow('Fitted draw mismatch');
 expect(()=>isolateRight(p.filter((_,i)=>i!==1),bounds,'before','MACRO','passive')).toThrow('Fitted draw mismatch');
});
