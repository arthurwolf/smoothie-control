import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

const detailsViewports = [
 {label:"default",width:800,height:480,shape:"rect" as const},
 {label:"wide",width:1200,height:600,shape:"rect" as const},
 {label:"wide short",width:1800,height:600,shape:"rect" as const},
 {label:"large wide",width:1800,height:900,shape:"rect" as const},
 {label:"extra wide",width:3000,height:1200,shape:"rect" as const},
 {label:"narrow portrait",width:240,height:320,shape:"rect" as const},
 {label:"large landscape",width:1600,height:700,shape:"rect" as const},
 {label:"large portrait",width:700,height:1200,shape:"rect" as const},
 {label:"compact landscape",width:640,height:172,shape:"rect" as const},
 {label:"micro landscape",width:400,height:140,shape:"rect" as const},
 {label:"round 360",width:360,height:360,shape:"round" as const},
 {label:"round 240",width:240,height:240,shape:"round" as const},
 {label:"round 200",width:200,height:200,shape:"round" as const},
];

const archiveSnapshot = {
 sample_cube:"main",sample_boat:"archive",sample_bracket:"main",sample_id:"sample_boat",
 chosen_sample_id:"sample_boat",chosen_filename:"Benchy",chosen_duration:"1 h 25 min",
 sample_folder:"main",
};

async function openDetails(driver:Driver) {
 const request=driver.send({kind:"navigate",target:"file-details.yaml",mode:"push"})
  .find(effect=>effect.kind==="read_content");
 if(!request||request.kind!=="read_content")throw new Error("Missing file details route");
 const bytes=await Bun.file(new URL("../../../../demos/3d-printer/file-details.yaml",import.meta.url)).bytes();
 return driver.send({kind:"content_loaded",path:request.path,key:request.key,bytes});
}

for(const viewport of detailsViewports)it(`shows verified sample metadata and folder state at ${viewport.label}`,async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,
  width:viewport.width,height:viewport.height,shape:viewport.shape}});
 try{
  driver.load(screen("origin",[],{session_defaults:archiveSnapshot}));
  const effects=await openDetails(driver);
  expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
  const nodes=frame(effects).nodes;
  const renderedText=nodes.flatMap(node=>node.text?[node.text]:[]).join(" ");
  expect(renderedText).toContain("Benchy");
  expect(renderedText).toContain("1 h 25 min");
  expect(renderedText).not.toContain("Calibration cube");
  expect(renderedText).not.toContain("20 min");
  const folder=nodes.find(node=>node.text==="Archive");
  expect(folder).toBeDefined();
  expect(folder?.clip).toEqual(folder?.bounds);
  expect(nodes.some(node=>node.id==="restore_file")).toBe(true);
  expect(nodes.some(node=>node.id==="archive_file")).toBe(false);
 }finally{driver.runtime.dispose();}
});

const staleSelections = [
 {reason:"different sample",change:{chosen_sample_id:"sample_cube",chosen_filename:"Calibration cube",chosen_duration:"20 min"}},
 {reason:"wrong id",change:{chosen_sample_id:"sample_cube"}},
 {reason:"wrong name",change:{chosen_filename:"Calibration cube"}},
 {reason:"wrong duration",change:{chosen_duration:"20 min"}},
 {reason:"deleted sample",change:{sample_boat:"deleted"}},
] as const;

for(const viewport of detailsViewports)for(const {reason,change} of staleSelections)
it(`rejects a stale sample tuple at ${viewport.label} (${reason})`,async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,
  width:viewport.width,height:viewport.height,shape:viewport.shape}});
 try{
  driver.load(screen("origin",[],{session_defaults:{...archiveSnapshot,...change}}));
  const effects=await openDetails(driver);
  expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
  const nodes=frame(effects).nodes;
  const renderedText=nodes.flatMap(node=>node.text?[node.text]:[]).join(" ");
  expect(nodes.some(node=>node.id.startsWith("sample_missing.")&&node.text==="Sample unavailable")).toBe(true);
  expect(nodes.some(node=>node.id==="sample_missing.action")).toBe(true);
  expect(nodes.some(node=>node.id==="restore_file"||node.id==="archive_file"||
   node.id==="remove_sample"||node.id==="confirm_remove"||
   ["standard-17","wide-28","compact-15"].includes(node.id))).toBe(false);
  expect(renderedText).not.toContain("Calibration cube");
  expect(renderedText).not.toContain("20 min");
  expect(renderedText).not.toContain("Benchy");
  expect(renderedText).not.toContain("1 h 25 min");
 }finally{driver.runtime.dispose();}
});
