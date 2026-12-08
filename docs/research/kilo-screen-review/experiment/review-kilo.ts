// Reuse the scanner's exact paid proxy selection, HTTP checks and retries.
import { Effect } from "/home/arthur/dev/ai/model-scanner/node_modules/effect/dist/index.js";
import { KiloGateway, UnsupportedImageInputError } from "/home/arthur/dev/ai/model-scanner/src/adapters/kilo";
import { load_paid_proxies } from "/home/arthur/dev/ai/model-scanner/src/adapters/money";
import { readdir, rename } from "node:fs/promises";
import { homedir } from "node:os";

interface Screen { id:string; image:string }
interface Candidate { id:string; advertised_vision:boolean; visual_completed:number; visual_score:number; max_output_tokens:number|null }
interface Scan { completed_at:string; scan_id:string; models:Candidate[] }
const root=import.meta.dir;
const transcript=Bun.argv[2];
const source=homedir()+"/.model-scanner/latest-scan.json";
const scan:Scan=await Bun.file(source).json();
const completed=scan.models.filter(model=>model.visual_score>0);
const metadata={source,scan_id:scan.scan_id,completed_at:scan.completed_at,selection:"At least one correct answer using image input, including automatic routes",models:completed.map(model=>({
 id:model.id,advertised_vision:model.advertised_vision,visual_completed:model.visual_completed,visual_score:model.visual_score
}))};
const selection=Bun.file(root+"/models.json");
if (await selection.exists()) {
 const previous=await selection.json();
 if (JSON.stringify(previous.models.map((model:Candidate)=>model.id))!==JSON.stringify(metadata.models.map(model=>model.id))) throw Error("Scanner roster changed. Preserve the experiment roster before resuming.");
} else await Bun.write(selection,JSON.stringify(metadata,null,2));
const screens:Screen[]=await Bun.file(root+"/screens.json").json();
if(screens.length!==20||completed.length===0) throw Error("Expected 20 screens and measured vision routes");
const prompt=await Bun.file(root+"/rubric.txt").text();
const gateway=new KiloGateway(await load_paid_proxies());
const tasks=screens.flatMap(screen=>completed.map((model,index)=>({model,index,screen})));
const todo=tasks.slice();
const prior=new Set(await readdir(root+"/results"));
await Promise.all(Array.from({length:10},async()=>{
 for(let task=todo.shift();task;task=todo.shift()){
  const {model,index,screen}=task;
  const name="kilo-"+index+"-"+screen.id+".json";
  const path=root+"/results/"+name;
  if(prior.has(name)&&(await Bun.file(path).json()).status==="ok") continue;
  const base={model:model.id,id:screen.id};
  let row;
  try {
   const png=Buffer.from(await Bun.file(root+"/"+screen.image).arrayBuffer()).toString("base64");
   const request=gateway.request("chat/completions",{
    model:model.id,temperature:0,...(model.max_output_tokens?{max_tokens:model.max_output_tokens}:{}),
    messages:[{role:"system",content:prompt},{role:"user",content:[{type:"text",text:"Screenshot ID: "+screen.id},{type:"image_url",image_url:{url:"data:image/png;base64,"+png}}]}]
   });
   let payload:unknown;
   for(let attempt=1;attempt<=4;attempt++){
    try {payload=await Effect.runPromise(request);break;}
    catch(error) {
     if(model.id!=="kilo-auto/free" || !(error instanceof UnsupportedImageInputError) || attempt===4) throw error;
    }
   }
   const response=payload as {model?:string;choices:{message:{content:string};finish_reason?:string}[];usage?:unknown};
   const raw=response.choices[0].message.content;
   try {
    const result=JSON.parse(raw.trim().replace(/^```(?:json)?\s*|\s*```$/gi,""));
    const item=result.screens?.[0];
    if(result.screens?.length!==1||item.id!==screen.id||
      !Array.isArray(item.problems)||!Array.isArray(item.improvements)||
      !item.problems.every((p:Record<string,string>)=>typeof p.location==="string"&&typeof p.evidence==="string"&&["high","medium","low"].includes(p.impact))||
      !item.improvements.every((p:Record<string,string>)=>["location","change","benefit"].every(key=>typeof p[key]==="string"))) throw Error("Invalid review format or screenshot ID");
    row={...base,status:"ok",result:item,raw,returned_model:response.model,usage:response.usage};
   } catch(error) {row={...base,status:"format_error",error:String(error),raw,returned_model:response.model,usage:response.usage};}
  } catch(error) {row={...base,status:"unavailable",error:String(error)};}
  await Bun.write(path+".tmp",JSON.stringify(row,null,2));
  await rename(path+".tmp",path);
  console.log(JSON.stringify({type:"result",model:model.id,id:screen.id,status:row.status,path}));
  if (transcript) {
   const report=Bun.spawnSync(["python3",root+"/build-report.py",transcript]);
   if (report.exitCode!==0) console.error(report.stderr.toString());
  }
 }
}));
