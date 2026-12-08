// External
import { describe, expect, it } from "bun:test";
// Ours
import type { NodeDefinition, RoundLayout } from "@smoothie-control/contracts";
import { round_geometry } from "../index.ts";
import { Driver, config, frame, screen } from "./runtime_helpers.ts";

describe("layout and input contract",()=>{
 it("should use a contrasting ring only while the focus is on a low-contrast filled control",()=>{
  const driver = new Driver();
  const children: NodeDefinition[] = [
   { id:"accent", kind:"button", text:"Primary", style:{background:"accent",foreground:"on_accent"} },
   { id:"raised", kind:"button", text:"Secondary", style:{background:"raised",foreground:"foreground"} },
  ];
  try {
   const first = frame(driver.load(screen("focus-contrast", children, {initial_focus:"accent"})));
   expect(first.focus_id).toBe("accent");
   expect(first.focus_color).toBe(first.nodes.find(node=>node.id==="accent")?.style.foreground);
   const next = frame(driver.send({kind:"input",event:{
    kind:"focus",node_id:"raised",source:"keyboard",timestamp:driver.now+1,repeat:false,
   }}));
   expect(next.focus_id).toBe("raised");
   expect(next.focus_color).toBeUndefined();
  } finally {
   driver.runtime.dispose();
  }
 });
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
  const children: NodeDefinition[] = ["a","b","c","d","e"].map(id=>({
   id, kind:"button", text:id, layout:{height:40},
  }));
  const layouts: RoundLayout[] = [
   {kind:"safe_square"}, {kind:"chord"},
   ...([1,2,3,4] as const).map(depth=>({kind:"fractal" as const,depth})),
  ];
  for (const round_layout of layouts) {
   const driver = new Driver({viewport:{...config().viewport,...viewport,shape:"round",round_layout}});
   const childrenFrame = frame(driver.load(screen("round",children,{
    root:{id:"root",kind:"container",layout:{direction:"column",gap:4},children},
   }))).nodes.filter(node=>node.id!=="root");
   expect(childrenFrame).toHaveLength(children.length);
   for (const node of childrenFrame) {
    const {x,y,width,height}=node.bounds;
    expect(width).toBeGreaterThan(0);
    for (const cornerX of [x,x+width]) for (const cornerY of [y,y+height]) {
     expect(Math.hypot(cornerX-180,cornerY-180)).toBeLessThanOrEqual(180.05);
    }
   }
  }
 });
 it("should route touch to a visible Fractal control outside the inscribed square",()=>{
  const driver=new Driver({viewport:{...config().viewport,...viewport,shape:"round",round_layout:{kind:"fractal",depth:1}}});
  const children: NodeDefinition[]=[{
   id:"edge",kind:"button",text:"Edge action",layout:{height:48},
  }];
  const scene=frame(driver.load(screen("round-touch",children,{
   root:{id:"root",kind:"container",layout:{direction:"column",justify:"center"},children},
  })));
  const bounds=scene.nodes.find(node=>node.id==="edge")!.bounds;
  expect(bounds.x).toBeLessThan(51);
  expect(bounds.y).toBeLessThan(180);
  expect(bounds.y+bounds.height).toBeGreaterThan(180);
  const event={kind:"pointer_down" as const,source:"touch" as const,timestamp:driver.now+1,repeat:false,id:1,x:51,y:180};
  const touched=frame(driver.send({kind:"input",event}));
  expect(touched.nodes.find(node=>node.id==="edge")?.interaction.pressed).toBe(true);
 });
});
