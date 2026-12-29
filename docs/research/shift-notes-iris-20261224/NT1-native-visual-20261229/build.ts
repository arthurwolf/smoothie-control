import {join} from 'node:path';
const root=process.cwd(),out=process.argv[2];
const result=await Bun.build({entrypoints:[join(root,'web/scripts/screen-review-capture.ts')],target:'browser',format:'esm',outdir:out,naming:'capture.js',external:['node:*'],plugins:[{name:'exact-workspace-package-resolution',setup(build){build.onResolve({filter:/^@smoothie-control\//},args=>{const [name,sub]=args.path.slice('@smoothie-control/'.length).split('/');return {path:join(root,'packages',name,'src',sub==='preview'?'preview.ts':sub==='displays'?'display_presets.ts':'index.ts')};});}}]});
console.log(result.success,result.logs,result.outputs.map(x=>({path:x.path,size:x.size}))); if(!result.success)process.exit(1);
