import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";

const viewport={...config().viewport,width:1800,height:900,shape:"rect" as const};

async function openAuthored(driver:Driver,path:"files.yaml"|"file-details.yaml",file_mode:"manage"|"pick"="manage") {
 const navigation=path==="files.yaml"
  ?driver.send({kind:"navigate",target:path,mode:"push",arguments:{file_mode}})
  :driver.send({kind:"navigate",target:path,mode:"push"});
 const request=navigation
  .find(effect=>effect.kind==="read_content");
 if(!request||request.kind!=="read_content")throw new Error(`Missing ${path} route`);
 const bytes=await Bun.file(new URL(`../../../../demos/3d-printer/${path}`,import.meta.url)).bytes();
 return driver.send({kind:"content_loaded",path:request.path,key:request.key,bytes});
}

function activate(driver:Driver,id:string) {
 const focused=driver.send({kind:"input",event:{kind:"focus",node_id:id,source:"button",
  timestamp:driver.now+1,repeat:false}});
 expect(focused.some(effect=>effect.kind==="machine_request")).toBe(false);
 return driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
}

it("keeps the original sample name and cancels when selection changes during deletion",async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport,controls:"two_button"});
 try{
  driver.load(screen("origin",[],{session_defaults:{sample_cube:"main",sample_boat:"main",sample_bracket:"main"}}));
  await openAuthored(driver,"files.yaml");
  const selected=activate(driver,"wide-28");
  expect(selected.some(effect=>effect.kind==="machine_request")).toBe(false);
  const read=selected.find(effect=>effect.kind==="read_content");
  expect(read?.kind==="read_content"?read.path:undefined).toBe("file-details.yaml");
  if(read?.kind!=="read_content")throw new Error("Missing selected sample details");
  const detailBytes=await Bun.file(new URL("../../../../demos/3d-printer/file-details.yaml",import.meta.url)).bytes();
  const details=frame(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes:detailBytes}));
  expect(details.nodes.some(node=>node.id==="remove_sample")).toBe(true);

  const removing=frame(activate(driver,"remove_sample"));
  expect(removing.nodes.some(node=>node.text==="Delete demo sample: Benchy?")).toBe(true);
  expect(removing.nodes.find(node=>node.id==="confirm_remove")?.interaction.enabled).toBe(true);

  driver.load(screen("selection",[{id:"change_sample",kind:"button",text:"Change sample",events:{activate:[
   {kind:"set_state",scope:"session",key:"sample_id",value:"sample_cube"},
  ]}}]));
  const changed=activate(driver,"change_sample");
  expect(changed.some(effect=>effect.kind==="machine_request")).toBe(false);
  const returned=driver.send({kind:"input",event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}});
  const pending=frame(returned);
  expect(pending.nodes.some(node=>node.text==="Sample changed. Cancel and try again.")).toBe(true);
  const disabled=pending.nodes.find(node=>node.id==="confirm_remove");
  if(!disabled)throw new Error("Missing disabled confirmation");
  expect(disabled.interaction.enabled).toBe(false);
  const {x,y,width,height}=disabled.clip;
  expect(width).toBeGreaterThan(0);
  expect(height).toBeGreaterThan(0);
  for(const kind of ["pointer_down","pointer_up"] as const){
   const effects=driver.send({kind:"input",event:{kind,id:1,source:"pointer",timestamp:driver.now+1,
    repeat:false,x:x+width/2,y:y+height/2}});
   expect(effects.some(effect=>effect.kind==="machine_request"||effect.kind==="setting_write"||effect.kind==="read_content")).toBe(false);
  }
  expect(driver.runtime.get_snapshot().screen_path).toBe("file-details.yaml");

  const cancelled=activate(driver,"cancel_remove");
  expect(cancelled.some(effect=>effect.kind==="machine_request")).toBe(false);
  const chooseEffects=activate(driver,"sample_missing.action");
  const chooseRead=chooseEffects.find(effect=>effect.kind==="read_content");
  if(chooseRead?.kind!=="read_content")throw new Error("Missing sample list route");
  const filesBytes=await Bun.file(new URL("../../../../demos/3d-printer/files.yaml",import.meta.url)).bytes();
  const chooseFile=frame(driver.send({kind:"content_loaded",path:chooseRead.path,key:chooseRead.key,bytes:filesBytes}));
  expect(chooseFile.nodes.some(node=>node.text?.includes("Benchy"))).toBe(true);
  expect(chooseFile.nodes.some(node=>node.text?.includes("Calibration cube"))).toBe(true);
 }finally{driver.runtime.dispose();}
});

it("deletes only the selected sample after an explicit name-labelled confirmation",async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport,controls:"two_button"});
 try{
  driver.load(screen("origin",[],{session_defaults:{sample_cube:"main",sample_boat:"main",sample_bracket:"main"}}));
  await openAuthored(driver,"files.yaml");
  const selected=activate(driver,"wide-28");
  const read=selected.find(effect=>effect.kind==="read_content");
  if(read?.kind!=="read_content")throw new Error("Missing selected sample details");
  const bytes=await Bun.file(new URL("../../../../demos/3d-printer/file-details.yaml",import.meta.url)).bytes();
  const details=frame(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes}));
  expect(details.nodes.some(node=>node.id==="remove_sample"&&node.interaction.enabled)).toBe(true);
  expect(details.nodes.some(node=>node.id==="confirm_remove")).toBe(false);
  const removing=frame(activate(driver,"remove_sample"));
  expect(removing.nodes.find(node=>node.text==="Delete demo sample: Benchy?")).toBeDefined();
  expect(removing.nodes.find(node=>node.id==="confirm_remove")?.interaction.enabled).toBe(true);
  const returned=activate(driver,"confirm_remove");
  expect(returned.some(effect=>effect.kind==="machine_request"||effect.kind==="setting_write")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_path).toBe("files.yaml");
  const files=frame(returned);
  expect(files.nodes.some(node=>node.text?.includes("Benchy"))).toBe(false);
  expect(files.nodes.some(node=>node.text?.includes("Calibration cube"))).toBe(true);
  expect(files.nodes.some(node=>node.text?.includes("Bracket"))).toBe(true);
 }finally{driver.runtime.dispose();}
});

it.each([
 {width:800,height:600,shape:"rect"},
 {width:360,height:360,shape:"round"},
 {width:256,height:144,shape:"rect"},
] as const)("keeps sample management distinct and confirms the three-folder restore at $width × $height ($shape)",async viewport=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,...viewport},controls:"two_button"});
 try{
  driver.load(screen("origin",[],{session_defaults:{sample_cube:"archive",sample_boat:"archive",sample_bracket:"archive"}}));
  const loaded=frame(await openAuthored(driver,"files.yaml","manage"));
  expect(loaded.nodes.some(node=>node.text==="Manage samples")).toBe(true);
  expect(loaded.nodes.some(node=>node.id==="reset_samples")).toBe(true);
  const selected=activate(driver,"sample_folder_tabs.tab.1");
  expect(selected.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(frame(selected).nodes.some(node=>node.text?.includes("Calibration cube"))).toBe(true);
  expect(frame(selected).nodes.some(node=>node.text?.includes("Benchy"))).toBe(true);
  expect(frame(selected).nodes.some(node=>node.text?.includes("Bracket"))).toBe(true);

  const opened=activate(driver,"reset_samples");
  expect(opened.some(effect=>effect.kind==="machine_request"||effect.kind==="setting_write")).toBe(false);
  expect(frame(opened).nodes.some(node=>node.id==="reset_samples_confirmation.panel")).toBe(true);
  expect(frame(opened).nodes.find(node=>node.id==="restore_samples_summary")?.text)
   .toBe("Return Calibration cube, Benchy, and Bracket to Main? This only changes their folders.");
  const cancelled=activate(driver,"restore_samples_cancel");
  expect(cancelled.some(effect=>effect.kind==="machine_request")).toBe(false);
  expect(frame(cancelled).nodes.some(node=>node.id==="reset_samples_confirmation.panel")).toBe(false);
  expect(frame(cancelled).nodes.some(node=>node.text?.includes("Calibration cube"))).toBe(true);

  const reopened=activate(driver,"reset_samples");
  expect(frame(reopened).nodes.some(node=>node.id==="reset_samples_confirmation.panel")).toBe(true);
  const restored=activate(driver,"restore_samples_confirm");
  expect(restored.some(effect=>effect.kind==="machine_request")).toBe(false);
  const after=frame(restored);
  expect(after.nodes.some(node=>node.id==="reset_samples_confirmation.panel")).toBe(false);
  expect(after.nodes.some(node=>node.text?.includes("Calibration cube"))).toBe(false);
  expect(after.nodes.some(node=>node.text?.includes("Benchy"))).toBe(false);
  expect(after.nodes.some(node=>node.text?.includes("Bracket"))).toBe(false);
  expect(after.nodes.some(node=>node.id.startsWith("sample_files_empty"))).toBe(true);
 }finally{driver.runtime.dispose();}
});

it("names the sample picker and management modes in the page heading",async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY,viewport,controls:"two_button"});
 try{
  driver.load(screen("origin"));
  expect(frame(await openAuthored(driver,"files.yaml","manage")).nodes.some(node=>node.text==="Manage samples")).toBe(true);
  driver.load(screen("origin"));
  expect(frame(await openAuthored(driver,"files.yaml","pick")).nodes.some(node=>node.text==="Choose a sample")).toBe(true);
  expect(driver.runtime.get_snapshot().screen_path).toBe("files.yaml");
 }finally{driver.runtime.dispose();}
});
