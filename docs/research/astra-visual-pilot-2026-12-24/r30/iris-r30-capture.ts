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
 // Typed synthetic job/path observations; no controller transport exists.
 const short=kind.endsWith('-short'),root=kind.replace(/-short$/,'');
 const path=short?'/sd/part.nc':'/sd/prototypes/assembly-17/precision-bracket_revision-04_final-pass.nc';
 m.connection_state='connected';m.machine_state=root==='running'?'Run':root==='recovery'?'Hold':'Idle';
 m.timestamp=1000;m.alarms=[];
 m.job={state:root==='running'?'running':root==='recovery'?'paused':'selected',path,reported_name:path,elapsed_s:measure(125,'second'),percent:measure(57,'percent')};
 if(root==='browser')m.job_listing={entries:[{path,kind:'unknown',selectable:true,bytes:'4096'}],complete:true,prefix:'/sd'};
 m.capabilities['job.start']=false;
 return {machine:m,fixture:'r30-typed-job-path-v1-'+kind};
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
