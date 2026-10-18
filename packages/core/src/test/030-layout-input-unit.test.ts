// External
import { describe, expect, it } from "bun:test";
// Ours
import type { InputEvent, NodeDefinition, RoundLayout } from "@smoothie-control/contracts";
import { route_input, type InputState } from "../input/input_router.ts";
import { contains, intersect, safe_rect } from "../layout/geometry.ts";
import { round_geometry } from "../layout/round.ts";
import { Driver, config, frame, screen } from "./runtime_helpers.ts";

/** Actual scene layout supplies the hit regions used by the input router. */
function controls() {
 const children:NodeDefinition[]=[{id:"first",kind:"button",text:"First",layout:{width:80,height:20}},{id:"second",kind:"button",text:"Second",layout:{width:80,height:20}}];
 const driver=new Driver();const definition=screen("controls",children,{initial_focus:"first"});
 return {scene:frame(driver.load(definition)),definitions:new Map(children.map(node=>[node.id,node]))};
}
/** Keep input time/source explicit while changing only the tested event. */
function pointer(kind:"pointer_down"|"pointer_up",timestamp:number):InputEvent {return {kind,timestamp,source:"pointer",repeat:false,id:1,x:4,y:4};}
describe("layout and input contract",()=>{
 it("should distribute indivisible flex units in source order when three controls grow equally",()=>{
  const driver=new Driver({viewport:{...config().viewport,width:100,height:40}});
  const children:NodeDefinition[]=["a","b","c"].map(id=>({id,kind:"button",layout:{basis:0,grow:1,height:20}}));
  const rendered=frame(driver.load(screen("flex",children,{root:{id:"root",kind:"container",layout:{direction:"row"},children}})));
  expect(rendered.nodes.filter(node=>node.id!=="root").map(node=>node.bounds.width)).toEqual([33.34375,33.328125,33.328125]);
  expect(rendered.nodes.filter(node=>node.id!=="root").map(node=>node.bounds.x)).toEqual([0,33.34375,66.671875]);
 });
 it("should redistribute growth after a child reaches its maximum",()=>{
  const driver=new Driver({viewport:{...config().viewport,width:100,height:40}});const children:NodeDefinition[]=[{id:"a",kind:"button",layout:{basis:0,grow:1,max_width:20,height:20}},{id:"b",kind:"button",layout:{basis:0,grow:1,height:20}},{id:"c",kind:"button",layout:{basis:0,grow:1,height:20}}];
  const scene=frame(driver.load(screen("clamp",children,{root:{id:"root",kind:"container",layout:{direction:"row"},children}})));
  expect(scene.nodes.filter(node=>node.id!=="root").map(node=>node.bounds.width)).toEqual([20,40,40]);
 });
 it("should exclude a hidden child from allocation and focus traversal",()=>{
  const driver=new Driver();const scene=frame(driver.load(screen("hidden",[{id:"hidden",kind:"button",text:"Hidden",visible_when:"false"},{id:"visible",kind:"button",text:"Visible"}])));
  expect(scene.nodes.map(node=>node.id)).toEqual(["root","visible"]);expect(scene.nodes.find(node=>node.id==="visible")?.bounds.y).toBe(0);
 });
 it("should retain unknown progress instead of displaying a fabricated zero",()=>{
  const driver=new Driver();const scene=frame(driver.load(screen("unknown",[{id:"progress",kind:"progress",bindings:{value:"machine.missing"}}])));const progress=scene.nodes.find(node=>node.id==="progress");expect(progress?.value).toBeNull();expect(progress?.interaction.unknown).toBe(true);
 });
 it("should activate a short captured press and cancel a held press",()=>{
  const {scene,definitions}=controls();const down=route_input({event:pointer("pointer_down",0),state:{},frame:scene,definitions,instance_id:1});
  expect(route_input({event:pointer("pointer_up",599),state:down.state,frame:scene,definitions,instance_id:1}).activate_id).toBe("first");
  expect(route_input({event:pointer("pointer_up",600),state:down.state,frame:scene,definitions,instance_id:1}).activate_id).toBeUndefined();
  expect(route_input({event:pointer("pointer_up",20),state:down.state,frame:scene,definitions,instance_id:2}).activate_id).toBeUndefined();
 });
 it("should gate repeat focus events by initial matching event and elapsed delay",()=>{
  const {scene,definitions}=controls();const event=(timestamp:number,repeat:boolean):InputEvent=>({kind:"focus_next",source:"encoder",timestamp,repeat});
  const route=(input:InputEvent,state:InputState)=>route_input({event:input,state,frame:scene,definitions,instance_id:1}).state;
  expect(route(event(400,true),{focus_id:"first"}).focus_id).toBe("first");const start=route(event(0,false),{focus_id:"first"});expect(start.focus_id).toBe("second");
  const early=route(event(349,true),start);expect(early.focus_id).toBe("second");const admitted=route(event(350,true),early);expect(admitted.focus_id).toBe("first");expect(route(event(429,true),admitted).focus_id).toBe("first");expect(route(event(430,true),admitted).focus_id).toBe("second");
 });
 it("should ignore adjustment when the focused control is not adjustable",()=>{
  const {scene,definitions}=controls();expect(route_input({event:{kind:"adjust",source:"encoder",timestamp:0,repeat:false,delta:1},state:{focus_id:"first"},frame:scene,definitions,instance_id:1}).adjust).toBeUndefined();
 });
 it("should use half-open hit bounds and nonnegative empty intersections",()=>{
  expect(contains({x:0,y:0,width:10,height:10},10,5)).toBe(false);expect(contains({x:0,y:0,width:10,height:10},9.99,5)).toBe(true);expect(intersect({x:0,y:0,width:1,height:1},{x:2,y:3,width:1,height:1})).toEqual({x:2,y:3,width:0,height:0});
  const round=safe_rect({...config().viewport,width:100,height:100,shape:"round"});expect(round).toEqual({x:14.640625,y:14.640625,width:70.703125,height:70.703125});
 });
 it("should cancel a draft before navigating when Back is pressed during text editing",()=>{
  const driver=new Driver();driver.load(screen("text",[{id:"edit",kind:"text_input",value:"saved",layout:{width:80,height:20}}],{initial_focus:"edit"}));
  driver.send({kind:"input",event:{kind:"text",source:"keyboard",timestamp:driver.now+1,repeat:false,text:"changed",edit_mode:"replace"}});
  const restored=frame(driver.send({kind:"input",event:{kind:"back",source:"keyboard",timestamp:driver.now+1,repeat:false}}));expect(restored.nodes.find(node=>node.id==="edit")?.value).toBe("saved");expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
 });
});
describe("round layout floats",()=>{
 const viewport={width:360,height:360,safe_insets:{top:0,right:0,bottom:0,left:0}};
 it("should keep every float outside the circle at each fractal depth",async ()=>{
  const {round_geometry}=await import("../layout/round.ts");
  for(const depth of [1,2,3,4] as const){const g=round_geometry(viewport,{kind:"fractal",depth});expect(g.floats.length).toBeGreaterThanOrEqual(4*depth);
   for(const f of g.floats){const nx=Math.max(f.x,Math.min(g.cx,f.x+f.width)),ny=Math.max(f.y,Math.min(g.cy,f.y+f.height));expect(Math.hypot(nx-g.cx,ny-g.cy)).toBeGreaterThanOrEqual(g.radius-0.05);}}
 });
 it("should flow rows into wider spans as depth grows and never exceed the chord",async ()=>{
  const {round_geometry,row_span}=await import("../layout/round.ts");
  const widths=([1,2,3,4] as const).map(depth=>{const l={kind:"fractal",depth} as const;const g=round_geometry(viewport,l);const s=row_span(g,l,30,50);return s.right-s.left;});
  // Floats approximate the circle from outside: deeper levels narrow the span toward, never below, the exact chord.
  const chord={kind:"chord"} as const;const g=round_geometry(viewport,chord);const s=row_span(g,chord,30,50);const exact=s.right-s.left;
  expect(exact).toBeCloseTo(2*Math.sqrt(g.radius**2-(g.cy-30)**2),2);
  for(let i=1;i<widths.length;i++)expect(widths[i]).toBeLessThanOrEqual(widths[i-1] as number);
  for(const w of widths)expect(w).toBeGreaterThanOrEqual(exact-0.01);
 });
 it("should place scene nodes inside the circle for every round layout",()=>{
  const children:NodeDefinition[]=["a","b","c","d","e"].map(id=>({id,kind:"button",text:id,layout:{height:40}}));
  const floats_only=(x:number,y:number,layout:RoundLayout):boolean=>round_geometry({width:360,height:360,safe_insets:{top:0,right:0,bottom:0,left:0}},layout).floats.every(f=>!(x>f.x+0.05&&x<f.x+f.width-0.05&&y>f.y+0.05&&y<f.y+f.height-0.05));
  for(const round_layout of [{kind:"fractal",depth:1},{kind:"fractal",depth:3},{kind:"chord"}] as const){
   const driver=new Driver({viewport:{...config().viewport,width:360,height:360,shape:"round",round_layout}});
   const rendered=frame(driver.load(screen("round",children,{root:{id:"root",kind:"container",layout:{direction:"column",gap:4},children}})));
   for(const node of rendered.nodes.filter(n=>n.id!=="root")){const b=node.bounds;for(const [x,y] of [[b.x,b.y],[b.x+b.width,b.y],[b.x,b.y+b.height],[b.x+b.width,b.y+b.height]] as const){expect(floats_only(x,y,round_layout)).toBe(true);if(round_layout.kind==='chord')expect(Math.hypot(x-180,y-180)).toBeLessThanOrEqual(180.5);}}
  }
 });
});
