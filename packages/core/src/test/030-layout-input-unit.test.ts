// External
import { describe, expect, it } from "bun:test";
// Ours
import type { NodeDefinition, RoundLayout } from "@smoothie-control/contracts";
import { round_geometry } from "../index.ts";
import { Driver, config, frame, screen } from "./runtime_helpers.ts";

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
 it("should cancel a draft before navigating when Back is pressed during text editing",()=>{
  const driver=new Driver();driver.load(screen("text",[{id:"edit",kind:"text_input",value:"saved",layout:{width:80,height:20}}],{initial_focus:"edit"}));
  driver.send({kind:"input",event:{kind:"text",source:"keyboard",timestamp:driver.now+1,repeat:false,text:"changed",edit_mode:"replace"}});
  const restored=frame(driver.send({kind:"input",event:{kind:"back",source:"keyboard",timestamp:driver.now+1,repeat:false}}));expect(restored.nodes.find(node=>node.id==="edit")?.value).toBe("saved");expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
 });
});
describe("round layout floats",()=>{
 const viewport={width:360,height:360,safe_insets:{top:0,right:0,bottom:0,left:0}};
 it("should keep every float outside the circle at each fractal depth",()=>{
  for(const depth of [1,2,3,4] as const){const g=round_geometry(viewport,{kind:"fractal",depth});expect(g.floats.length).toBeGreaterThanOrEqual(4*depth);
   for(const f of g.floats){const nx=Math.max(f.x,Math.min(g.cx,f.x+f.width)),ny=Math.max(f.y,Math.min(g.cy,f.y+f.height));expect(Math.hypot(nx-g.cx,ny-g.cy)).toBeGreaterThanOrEqual(g.radius-0.05);}}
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
