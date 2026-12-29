import {createHash} from 'node:crypto';
import {load_screen_compiler} from '../../../packages/screen-compiler/src/index.ts';
const root=new URL('../../../',import.meta.url), d='docs/research/shift-notes-iris-20261224/X446I-cloud-identity-20261229/';
const mappings:Record<string,string>={
 'universal-small/spindles.yaml':d+'spindles-split-candidate.yaml',
 'universal-small/spindle-indexed.yaml':d+'spindle-indexed-candidate.yaml',
 'universal-small/spindle.yaml':d+'spindle-exact.yaml',
 'universal-small/package.yaml':d+'package-inputs/package.yaml',
 'universal-small/interface.yaml':d+'package-inputs/interface.yaml',
 'universal-small/theme.yaml':d+'package-inputs/theme.yaml',
};
const bytes:Record<string,Uint8Array>={};for(const [name,path]of Object.entries(mappings))bytes[name]=await Bun.file(new URL(path,root)).bytes();
const hash=(b:Uint8Array)=>createHash('sha256').update(b).digest('hex');
const before=Object.fromEntries(Object.entries(bytes).map(([n,b])=>[n,hash(b)]));
const compiler=await load_screen_compiler(),records=[],errors=[];
for(const source_path of ['universal-small/spindles.yaml','universal-small/spindle-indexed.yaml','universal-small/spindle.yaml'])for(const target of ['rect-800x480','rect-640x172','rect-256x144','round-360','round-240','rect-480x220']){
 const reads:string[]=[],missing:string[]=[];
 const result=compiler.compile_source({source_path,target,read:path=>{reads.push(path);const b=bytes[path];if(!b){missing.push(path);return null;}return {bytes:b,mtime:0}},pc_stamps:false});
 if(!result.ok){errors.push({source_path,target,reads,missing,diagnostics:result.diagnostics});continue;}
 records.push({source_path,target,reads,missing,packBytes:result.pack.length,sha256:hash(result.pack)});
}
const after=Object.fromEntries(await Promise.all(Object.entries(mappings).map(async([n,p])=>[n,hash(await Bun.file(new URL(p,root)).bytes())])));
const stable=JSON.stringify(before)===JSON.stringify(after);
console.log(JSON.stringify({scope:'Exact three local screen pack compiler inputs plus current package/theme/interface metadata; bounded compilation only. Full project package graph/asset traversal not implied.',before,stable,records,errors},null,2));if(errors.length||records.length!==18||!stable)process.exitCode=1;
