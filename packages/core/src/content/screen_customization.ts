import { failure, success, type Bytes, type ComponentRegistry, type JsonValue, type Limits, type Result, type ScreenCustomization, type ScreenCustomizationResult } from '@smoothie-control/contracts';
import { read_yaml_document, type YamlDocument } from './yaml_reader';
import { decode_screen } from './screen_decoder';
import { json_source_ranges } from './json_source_ranges';

type Mapping=Readonly<Record<string,JsonValue>>;
const mapping=(value:JsonValue|undefined):value is Mapping=>value!==null&&typeof value==='object'&&!Array.isArray(value);
interface Target {node:Mapping;pointer:string}
/** Find authored IDs before expansion. Duplicate IDs and unnamed generated nodes cannot be edited ambiguously. */
function find_target(document:YamlDocument,request:ScreenCustomization):Result<Target>{
 if(!mapping(document.value)||document.value.id!==request.screen_id)return failure('edit_conflict','The authored screen identity changed');
 const root=request.variant===undefined?document.value.root:Array.isArray(document.value.variants)?document.value.variants[request.variant]:undefined;
 const selected=request.variant===undefined?root:mapping(root)?root.root:undefined;
 const matches:Target[]=[];
 const visit=(node:JsonValue|undefined,pointer:string):void=>{if(!mapping(node))return;if(node.id===request.node_id)matches.push({node,pointer});if(Array.isArray(node.children))node.children.forEach((child,index)=>visit(child,`${pointer}/children/${index}`));};
 visit(selected,request.variant===undefined?'/root':`/variants/${request.variant}/root`);
 return matches.length===1?success(matches[0]!):failure('edit_conflict','The selected authored node is missing or its identifier is duplicated');
}
const same_ids=(a:readonly string[],b:readonly string[]):boolean=>a.length===b.length&&a.every((id,index)=>id===b[index]);
function sequence(target:Target):Result<{items:readonly Mapping[];ids:readonly string[];pointer:string}>{
 const property=target.node.kind==='list'?'items':'children';const items=target.node[property];
 if(!Array.isArray(items)||items.length<2||!items.every(mapping))return failure('edit_unavailable','This node has no reorderable collection');
 if(property==='children'&&items.some(item=>!['button','number_input','text_input','toggle','list'].includes(String(item.kind))))return failure('edit_unavailable','Reordering cannot cross authored group boundaries');
 const ids=items.map(item=>property==='items'?item.key:item.id);
 if(!ids.every((id):id is string=>typeof id==='string'&&id.length>0)||new Set(ids).size!==ids.length)return failure('edit_unavailable','Reordering requires unique stable identifiers');
 return success({items,ids,pointer:`${target.pointer}/${property}`});
}
/** Pure optimistic transform. Storage must reread, commit a new coherent revision, and verify readback separately. */
export function customize_screen_yaml(args:{base:Bytes;current:Bytes;customization:ScreenCustomization;limits:Limits;registry?:ComponentRegistry}):Result<ScreenCustomizationResult>{
 const {base,current,customization:request,limits,registry}=args;
 if(!request.screen_id||!request.node_id||request.variant!==undefined&&(!Number.isInteger(request.variant)||request.variant<0))return failure('edit_invalid','Invalid customization target');
 const before=read_yaml_document(base,limits),latest=read_yaml_document(current,limits);
 if(!before.ok)return before;if(!latest.ok)return latest;
 const valid=decode_screen(current,limits,'',{registry});if(!valid.ok)return valid;
 const original=find_target(before.value,request),target=find_target(latest.value,request);if(!original.ok)return original;if(!target.ok)return target;
 if(original.value.node.kind!==target.value.node.kind)return failure('edit_conflict','The selected node type changed since editing began');
 const text=new TextDecoder('utf-8',{ignoreBOM:true}).decode(current),lines=text.match(/[^\n]*\n|[^\n]+$/gu)??[];
 const ranges=json_source_ranges(text);
 let output=text;
 if(request.change.kind==='increment'){
  const step=request.change.step;
  if(!Number.isFinite(step)||step<=0||step>1e9)return failure('edit_invalid','Increment must be a positive finite number');
  if(target.value.node.kind!=='number_input')return failure('edit_unavailable','Only numeric inputs have remembered increments');
  if(target.value.node.step===step)return success({bytes:current.slice(),changed:false,target_pointer:target.value.pointer});
  if(original.value.node.step!==target.value.node.step)return failure('edit_conflict','The input increment changed since editing began; reload before retrying');
  const location=latest.value.locations[`${target.value.pointer}/step`];
  if(ranges){
   const scalar=ranges.get(`${target.value.pointer}/step`),node=ranges.get(target.value.pointer);
   if(!node)return failure('edit_format','Input source range is missing');
   output=scalar?text.slice(0,scalar.start)+step+text.slice(scalar.end):text.slice(0,node.end-1)+`${Object.keys(target.value.node).length?',':''}"step":${step}`+text.slice(node.end-1);
  }else if(location){
   const index=location.source_line-1,line=lines[index];
   if(line===undefined||!/^\s*step\s*:/u.test(line))return failure('edit_format','This inline input needs a source-aware flow edit');
   lines[index]=line.replace(/^(\s*step\s*:\s*)(?:[^#\r\n]*?)([ \t]*(?:#[^\r\n]*)?)(\r?\n)?$/u,(_whole,prefix:string,suffix:string,ending:string|undefined)=>`${prefix}${step}${suffix}${ending??''}`);
  }else{
   const kind=latest.value.locations[`${target.value.pointer}/kind`],index=(kind?.source_line??0)-1,line=lines[index];
   if(!kind||!line||!/^\s*kind\s*:/u.test(line))return failure('edit_format','This input needs an explicit block mapping before it can be customized');
   const indent=/^\s*/u.exec(line)?.[0]??'',ending=line.endsWith('\r\n')?'\r\n':'\n';
   lines.splice(index+1,0,`${indent}step: ${step}${ending}`);
  }
  if(!ranges)output=lines.join('');
 }else{
  const old_sequence=sequence(original.value),current_sequence=sequence(target.value);if(!old_sequence.ok)return old_sequence;if(!current_sequence.ok)return current_sequence;
  const desired=request.change.ids,existing=current_sequence.value.ids;
  if(desired.length!==existing.length||new Set(desired).size!==desired.length||desired.some(id=>!existing.includes(id)))return failure('edit_invalid','The saved order must contain every existing entry exactly once');
  if(same_ids(desired,existing))return success({bytes:current.slice(),changed:false,target_pointer:target.value.pointer});
  if(!same_ids(old_sequence.value.ids,existing))return failure('edit_conflict','The collection order changed since editing began; reload before retrying');
  if(ranges){
   const array=ranges.get(current_sequence.value.pointer),items=existing.map((_id,index)=>ranges.get(`${current_sequence.value.pointer}/${index}`));
   if(!array||items.some(item=>!item))return failure('edit_format','Collection source ranges are missing');
   const chunks=new Map(existing.map((id,index)=>[id,text.slice(items[index]!.start,items[index]!.end)]));
   let replacement=text.slice(array.start,items[0]!.start);
   desired.forEach((id,index)=>{replacement+=chunks.get(id)!;if(index<items.length-1)replacement+=text.slice(items[index]!.end,items[index+1]!.start);});
   replacement+=text.slice(items[items.length-1]!.end,array.end);
   output=text.slice(0,array.start)+replacement+text.slice(array.end);
  }else{
  const starts:number[]=[];
  for(let index=0;index<existing.length;index++){
   const location=latest.value.locations[`${current_sequence.value.pointer}/${index}`];if(!location)return failure('edit_format','Collection source location is missing');
   let start=location.source_line-1;
   if(!/^\s*-\s*/u.test(lines[start]??'')){
    while(start>0&&!/^\s*-\s*(?:\r?\n)?$/u.test(lines[start-1]??'')&&/^[ \t]*(?:#[^\r\n]*)?\r?\n$/u.test(lines[start-1]??''))start--;
    if(start===0||!/^\s*-\s*(?:\r?\n)?$/u.test(lines[start-1]??''))return failure('edit_format','This collection needs a source-aware flow edit');
    start--;
   }
   if(starts.length&&start<=starts[starts.length-1]!)return failure('edit_format','Overlapping collection source ranges');starts.push(start);
  }
  const indent=/^[ \t]*/u.exec(lines[starts[0]!]??'')?.[0].length??0;
  let end=starts[starts.length-1]!+1;
  while(end<lines.length){const line=lines[end]??'',trimmed=line.trim();const depth=/^[ \t]*/u.exec(line)?.[0].length??0;if(trimmed&&depth<=indent)break;end++;}
  const chunks=new Map(existing.map((id,index)=>[id,lines.slice(starts[index],starts[index+1]??end).join('')]));
  output=lines.slice(0,starts[0]).join('')+desired.map(id=>chunks.get(id)!).join('')+lines.slice(end).join('');
  }
 }
 const bytes=new TextEncoder().encode(output);const checked=decode_screen(bytes,limits,'',{registry});if(!checked.ok)return checked;
 return success({bytes,changed:output!==text,target_pointer:target.value.pointer});
}
