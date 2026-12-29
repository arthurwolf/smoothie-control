import {open_capture,machine} from './capture-case';
import {createHash} from 'node:crypto';
import {mkdir} from 'node:fs/promises';
import {join} from 'node:path';
const [project,bundle,exe,out]=process.argv.slice(2);
if (!process.env.NI_BUILD_REMOTE_JOB || !project || !bundle || !exe || !out) throw Error('Queued remote execution required');
await mkdir(out,{recursive:true});const input=await Bun.file(join(project,'iris-r5-cases.json')).json();const browser=await open_capture(project,bundle,exe);const results:any[]=[];
const hash=(x:string|Uint8Array)=>createHash('sha256').update(x).digest('hex');
const measure=(value:number,unit:string,validity='known')=>({value,unit,observed_at:900,validity});
function fixture(item:any,kind:string){
 const m:any=structuredClone(machine);m.timestamp=1000;m.status_observed_at=1000;
 // Passive synthetic observations only; no transport exists in this renderer.
 m.capabilities=Object.fromEntries(Object.entries(m.capabilities).map(([k,v])=>[k,k.startsWith('query.')?v:false]));
 m.capabilities['query.machine_config']=true;
 m.interface_profile={...m.interface_profile,status:'ready',source:'Synthetic controller profile / long source name'};
 m.machine_state='Idle';m.connection_state='connected';m.job={state:'selected',path:'/sd/example-precision-part.nc'};
 m.work_offset=measure(6,'index');
 m.network={connected:true,ip:'2001:db8:85a3::8a2e:370:7334',ssid:'Workshop instrumentation network east',rssi:measure(-74,'dbm','stale')};
 return {machine:m,fixture:'r27-passive-connection-facts-v1-'+kind};
}
try{for(const d of input.drafts){
 const orig=await Bun.file(join(project,d.case.source)).text(),draft=await Bun.file(join(project,d.file)).text();if(hash(orig)!==d.baseline_sha256)throw Error('Baseline source hash mismatch');const f=fixture(d.case,d.fixture_kind);const fixtureSha=hash(JSON.stringify(f));
 for(const [side,source] of [['before',orig],['draft',draft]]){
  const tag=d.name+'-'+side;
  try{const cap=await browser.capture(d.case,{source,...f});const id=cap.context.case_id,file=id+'-'+tag+'.png';const entry={item:d.case,tag,context:cap.context,renderer_revision:cap.renderer_revision,source_sha256:hash(cap.source),png_sha256:hash(cap.png),png:file,status:'captured-unreviewed',mockup:side==='draft',fixture_sha256:fixtureSha,fixture:f,frame_nodes:(cap.frame?.nodes??[]).map((n:any)=>({id:n.id,kind:n.kind,text:n.text,bounds:n.bounds,clip:n.clip}))};await Bun.write(join(out,file),cap.png);await Bun.write(join(out,file+'.json'),JSON.stringify(entry,null,2)+'\n');results.push(entry);
  }catch(e){results.push({item:d.case,tag,status:'capture-error',mockup:side==='draft',error:String(e)});}
 }
}}finally{await browser.close();}
await Bun.write(join(out,'batch.json'),JSON.stringify(results,null,2)+'\n');if(!results.some(r=>r.status==='captured-unreviewed'))process.exitCode=1;
