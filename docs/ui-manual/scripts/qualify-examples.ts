import {decode_package_metadata,decode_screen,read_restricted_yaml,decode_theme,decode_screen_value} from '../../../packages/core/src/index.ts';
import {COMPONENT_REGISTRY,DEFAULT_LIMITS,type JsonValue} from '../../../packages/contracts/src/index.ts';
import {readdir,stat} from 'node:fs/promises';
import {join} from 'node:path';
if(!process.env.NI_BUILD_REMOTE_JOB)throw new Error('Run through the isolated remote whole-job route.');
// Library components (chip, card, ...) expand only when the decoder is given the generated registry.
const decode_options={registry:COMPONENT_REGISTRY};
const root='docs/ui-manual';let packages=0,screens=0,snippets=0;
for(const folder of await readdir(root+'/examples',{withFileTypes:true})){
 if(!folder.isDirectory())continue;
 const base=root+'/examples/'+folder.name;
 // package.yaml is metadata only: the files in the folder are the content (no inventory or hashes).
 const metadata=decode_package_metadata(new Uint8Array(await Bun.file(base+'/package.yaml').arrayBuffer()),DEFAULT_LIMITS);
 if(!metadata.ok)throw new Error(base+': '+metadata.error.message);
 const present:string[]=[];
 for(const name of (await readdir(base,{recursive:true})).map(item=>item.split('\\').join('/')).sort()){if((await stat(base+'/'+name)).isFile()&&name!=='package.yaml')present.push(name);}
 const inventory=new Set(present);
 for(const path of present){
  const file={path};
  const bytes=new Uint8Array(await Bun.file(base+'/'+file.path).arrayBuffer());
  if(!file.path.endsWith('.yaml'))continue;
  const decoded=decode_screen(bytes,DEFAULT_LIMITS,file.path,decode_options);if(!decoded.ok)throw new Error(base+'/'+file.path+': '+decoded.error.message);
  const visit=(value:unknown):void=>{if(!value||typeof value!=='object')return;if(Array.isArray(value)){for(const item of value)visit(item);return;}const object=value as Record<string,unknown>;if(typeof object.asset==='string'&&!inventory.has(object.asset))throw new Error('Missing asset '+object.asset);if(object.kind==='navigate'&&typeof object.target==='string'&&!inventory.has(object.target))throw new Error('Missing target '+object.target);if(object.kind==='machine_request'||object.kind==='run_plugin')throw new Error('Learning package unexpectedly requests a machine or plugin');for(const item of Object.values(object))visit(item);};
  visit(decoded.value);screens++;
 }
 packages++;
}
// Code fences are teaching material too: parse every YAML fence, and fully decode
// complete screen/theme documents and node fragments. Structural partial fragments
// (variants/actions/manifests) receive syntax checks only and are labelled as such.
for(const path of ['index.md',...(await readdir(root+'/pages')).filter(name=>name.endsWith('.md')).map(name=>'pages/'+name)]){
 const markdown=await Bun.file(join(root,path)).text();
 for(const match of markdown.matchAll(/```yaml\n([\s\S]*?)```/g)){
  const bytes=new TextEncoder().encode(match[1]);const parsed=read_restricted_yaml(bytes,DEFAULT_LIMITS,path);if(!parsed.ok)throw new Error(path+' YAML fence: '+parsed.error.message);
  const value=parsed.value;if(value&&typeof value==='object'&&!Array.isArray(value)){
   const object=value as Record<string,JsonValue>;
   if(object.schema_version==='0.1'&&object.root){const result=decode_screen(bytes,DEFAULT_LIMITS,path,decode_options);if(!result.ok)throw new Error(path+' screen fence: '+result.error.message);}
   else if(object.schema_version==='0.1'&&object.colors){const result=decode_theme(bytes,DEFAULT_LIMITS,path);if(!result.ok)throw new Error(path+' theme fence: '+result.error.message);}
   else if(typeof object.kind==='string'&&typeof object.id==='string'){const result=decode_screen_value({schema_version:'0.1',id:'fragment',root:value},DEFAULT_LIMITS,path,decode_options);if(!result.ok)throw new Error(path+' node fence: '+result.error.message);}
  }
  snippets++;
 }
}
console.log(JSON.stringify({type:'summary',packages,screens,yaml_snippets:snippets,result:'passed'}));
