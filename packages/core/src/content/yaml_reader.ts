import {failure,success,type Bytes,type JsonValue,type Limits,type Result,type ScError,type SourceLocation} from "@smoothie-control/contracts";
import {is_scalar_text,utf8_size,validate_limits} from "./limits.ts";
interface Line {indent:number;text:string;raw:string;number:number;offset:number}
export interface YamlDocument {readonly value:JsonValue;readonly locations:Readonly<Record<string,SourceLocation>>}
const pointer_child=(parent:string,key:string):string=>parent+"/"+key.replace(/~/gu,"~0").replace(/\//gu,"~1");
/** Deliberately small, bounded YAML reader. No constructors, references or executable values. */
class RestrictedReader {
 private index=0;private error:ScError|undefined;private readonly lines:Line[];private readonly locations:Record<string,SourceLocation>=Object.create(null) as Record<string,SourceLocation>;
 constructor(text:string,private readonly limits:Limits,private readonly path:string,bom_bytes=0){let offset=bom_bytes;this.lines=text.split("\n").map((original,i)=>{const raw=original.endsWith("\r")?original.slice(0,-1):original;const indent=/^[ \t]*/u.exec(raw)?.[0].length??0;const line={indent,text:raw.slice(indent),raw,number:i+1,offset};offset+=utf8_size(original)+1;return line;});if(text.endsWith("\n"))this.lines.pop();}
 private locate(pointer:string,line:Line):void{if(pointer==="#key")return;this.locations[pointer]={path:this.path,byte_offset:line.offset+utf8_size(line.raw.slice(0,line.indent)),source_line:line.number,source_column:line.indent+1,end_byte_offset:line.offset+utf8_size(line.raw),end_line:line.number,end_column:Array.from(line.raw).length+1};}

 private fail(message:string,line:Line,code="yaml_syntax"):null{this.error??={code,message,retryable:false,path:this.path,source_line:line.number,source_column:line.indent+1,details:{byte_offset:line.offset+utf8_size(line.raw.slice(0,line.indent))}};return null;}
 private clean(text:string):string{let quote="",depth=0;for(let i=0;i<text.length;i++){const c=text[i]??"";if(quote){if(c==="\\"&&quote==='"'){i++;continue;}if(c===quote){if(quote==="'"&&text[i+1]==="'"){i++;continue;}quote="";}continue;}if(c==='"'||c==="'"){quote=c;continue;}if(c==="["||c==="{")depth++;if(c==="]"||c==="}")depth--;if(c==="#"&&(i===0||/[ \t]/u.test(text[i-1]??""))&&depth===0)return text.slice(0,i).replace(/[ \t]+$/u,"");}return text.replace(/[ \t]+$/u,"");}
 private skip():void{while(this.index<this.lines.length){const l=this.lines[this.index];if(!l||this.clean(l.text)===""){this.index++;continue;}break;}}
 private colon(text:string,flow=false):number{let quote="",depth=0;for(let i=0;i<text.length;i++){const c=text[i]??"";if(quote){if(c==="\\"&&quote==='"'){i++;continue;}if(c===quote){if(quote==="'"&&text[i+1]==="'"){i++;continue;}quote="";}continue;}if(c==='"'||c==="'"){quote=c;continue;}if(c==="["||c==="{")depth++;if(c==="]"||c==="}")depth--;if(c===":"&&depth===0&&(flow||i+1===text.length||/[ \t]/u.test(text[i+1]??"")))return i;}return -1;}
 private split_flow(text:string,line:Line):string[]{const pieces:string[]=[];let start=0,quote="",depth=0;for(let i=0;i<text.length;i++){const c=text[i]??"";if(quote){if(c==="\\"&&quote==='"'){i++;continue;}if(c===quote){if(quote==="'"&&text[i+1]==="'"){i++;continue;}quote="";}continue;}if(c==='"'||c==="'")quote=c;else if(c==="["||c==="{")depth++;else if(c==="]"||c==="}")depth--;else if(c===","&&depth===0){pieces.push(text.slice(start,i).replace(/^[ \t]+|[ \t]+$/gu,""));start=i+1;}if(depth<0)this.fail("Unbalanced flow collection",line);}if(quote||depth!==0)this.fail("Unclosed flow collection",line);pieces.push(text.slice(start).replace(/^[ \t]+|[ \t]+$/gu,""));return pieces;}
 private scalar(text:string,line:Line,depth:number,pointer=""):JsonValue{
 this.locate(pointer,line);if(depth>this.limits.max_depth)return this.fail("YAML depth exceeded",line,"limit_exceeded");
 if(text==="")return null;
 if(text==="true")return true;if(text==="false")return false;if(text==="null")return null;
 if(text.startsWith("[")||text.startsWith("{")){
  const array=text[0]==="[",closing=array?"]":"}";if(!text.endsWith(closing))return this.fail("Unclosed collection",line);
  const inside=text.slice(1,-1).replace(/^[ \t]+|[ \t]+$/gu,"");if(!inside)return array?Object.freeze([]):Object.freeze(Object.create(null) as Record<string,JsonValue>);
  const pieces=this.split_flow(inside,line);if(pieces.some(piece=>piece===""))return this.fail("Empty flow entries and trailing commas are forbidden",line);if(pieces.length>(array?this.limits.max_sequence_items:this.limits.max_mapping_properties))return this.fail("Collection limit exceeded",line,"limit_exceeded");
  if(array)return Object.freeze(pieces.map((p,i)=>this.scalar(p,line,depth+1,pointer_child(pointer,String(i)))));
  const object:Record<string,JsonValue>=Object.create(null) as Record<string,JsonValue>;for(const piece of pieces){const c=this.colon(piece,true);if(c<0)return this.fail("Expected mapping colon",line);const key=this.key(piece.slice(0,c).replace(/^[ \t]+|[ \t]+$/gu,""),line);if(key===null)return null;if(Object.hasOwn(object,key))return this.fail("Duplicate key",line,"duplicate_key");object[key]=this.scalar(piece.slice(c+1).replace(/^[ \t]+|[ \t]+$/gu,""),line,depth+1,pointer_child(pointer,key));}return Object.freeze(object);
 }
 if(text[0]==='"'){
  try{const value:unknown=JSON.parse(text);if(typeof value!=="string")return this.fail("Expected quoted string",line);return this.string(value,line);}catch{return this.fail("Invalid JSON string escapes",line);}
 }
 if(text[0]==="'"){if(text.length<2||!text.endsWith("'"))return this.fail("Unclosed single quote",line);const body=text.slice(1,-1);if(/(^|[^'])'(?!')/u.test(body))return this.fail("Single quote must be doubled",line);return this.string(body.replace(/''/g,"'"),line);}
 if(/^[+-]?(?:NaN|Infinity)$/iu.test(text))return this.fail("Nonfinite representation is forbidden",line);if(/^[&*!|>]/u.test(text)||text==="---"||text==="..."||text==="<<")return this.fail("Unsupported YAML construct",line);
 if(/^-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?$/u.test(text)){const n=Number(text);if(!Number.isFinite(n)||n===0&&/[1-9]/u.test(text.split(/[eE]/u)[0]??"")||Number.isInteger(n)&&!Number.isSafeInteger(n))return this.fail("Inexact or nonfinite number",line);return n;}
 if(/^[+-]?[0-9.]/u.test(text)&&!/^\d{4}-\d\d-\d\d/u.test(text)||/^[+-]?\.(?:inf|nan)$/iu.test(text))return this.fail("Invalid decimal representation",line);
 return this.string(text,line);
 }
 private string(text:string,line:Line):JsonValue{if(!is_scalar_text(text))return this.fail("Unpaired surrogate",line);if(utf8_size(text)>this.limits.max_string_bytes)return this.fail("Excessive scalar text",line,"limit_exceeded");return text;}
 private key(text:string,line:Line):string|null{if(!text)return this.fail("Empty mapping key",line);const value=text.startsWith("'")||text.startsWith('"')?this.scalar(text,line,0,"#key"):this.string(text,line);if(typeof value!=="string"||["__proto__","prototype","constructor","<<"].includes(value))return this.fail("Invalid mapping key",line);return value;}
 private block_string(marker:string,parent:number,line:Line):JsonValue{
  const mode=marker[0],chomp=marker[1]??"";if(!/^[|>][+-]?$/u.test(marker))return this.fail("Unsupported block indicator",line);
  const collected:string[]=[];let indent:number|undefined;let j=this.index;
  for(;j<this.lines.length;j++){const l=this.lines[j];if(!l)break;if(l.raw.replace(/^[ \t]+|[ \t]+$/gu,"")===""){collected.push("");continue;}if(l.indent<=parent)break;indent??=l.indent;if(l.indent<indent)break;collected.push(l.raw.slice(indent));}
  this.index=j;let out="";for(let i=0;i<collected.length;i++){const current=collected[i]??"",next=collected[i+1];out+=current;out+=mode===">"&&current!==""&&next!==undefined&&next!==""&&!current.startsWith(" ")&&!next.startsWith(" ")?" ":"\n";}
  if(chomp==="-")out=out.replace(/\n+$/u,"");else if(chomp!=="+")out=out.replace(/\n*$/u,"")+(collected.length?"\n":"");return this.string(out,line);
 }
 private value(rest:string,parent:number,line:Line,depth:number,pointer=""):JsonValue{this.locate(pointer,line);if(rest.startsWith("|")||rest.startsWith(">"))return this.block_string(rest,parent,line);if(rest)return this.scalar(rest,line,depth,pointer);this.skip();const next=this.lines[this.index];return next&&next.indent>parent?this.block(next.indent,depth,pointer):null;}
 private map(indent:number,depth:number,first?:Line,pointer=""):JsonValue{
  const location=first??this.lines[this.index];if(location){if(depth>this.limits.max_depth)return this.fail("YAML depth exceeded",location,"limit_exceeded");this.locate(pointer,location);}
  const object:Record<string,JsonValue>=Object.create(null) as Record<string,JsonValue>;let line=first;
  while(!this.error){if(!line){this.skip();const next=this.lines[this.index];if(!next||next.indent<indent)break;if(next.indent!==indent)return this.fail("Unexpected indentation",next);line={...next,text:this.clean(next.text)};this.index++;}
   if(Object.keys(object).length>=this.limits.max_mapping_properties)return this.fail("Mapping limit exceeded",line,"limit_exceeded");const c=this.colon(line.text);if(c<0)return this.fail("Expected key: value",line);const key=this.key(line.text.slice(0,c).replace(/^[ \t]+|[ \t]+$/gu,""),line);if(key===null)return null;if(Object.hasOwn(object,key))return this.fail("Duplicate mapping key",line,"duplicate_key");object[key]=this.value(line.text.slice(c+1).replace(/^[ \t]+|[ \t]+$/gu,""),indent,line,depth+1,pointer_child(pointer,key));line=undefined;
  }return Object.freeze(object);
 }
 private block(indent:number,depth:number,pointer=""):JsonValue{
  if(depth>this.limits.max_depth)return this.fail("YAML depth exceeded",this.lines[this.index]??{number:1,indent:0,text:"",raw:"",offset:0},"limit_exceeded");this.skip();const first=this.lines[this.index];if(!first)return null;
  this.locate(pointer,first);if(!/^-(?:[ \t]|$)/u.test(this.clean(first.text))){if(this.colon(this.clean(first.text))<0){this.index++;return this.scalar(this.clean(first.text),first,depth,pointer);}return this.map(indent,depth,undefined,pointer);}
  const array:JsonValue[]=[];while(!this.error){this.skip();const line=this.lines[this.index];if(!line||line.indent<indent)break;if(line.indent!==indent||!/^-(?:[ \t]|$)/u.test(this.clean(line.text)))return this.fail("Misaligned sequence",line);if(array.length>=this.limits.max_sequence_items)return this.fail("Sequence limit exceeded",line,"limit_exceeded");this.index++;const rest=this.clean(line.text).slice(1).replace(/^[ \t]+/u,"");array.push(this.colon(rest)>=0?this.map(indent+2,depth+1,{...line,indent:indent+2,text:rest},pointer_child(pointer,String(array.length))):this.value(rest,indent,line,depth+1,pointer_child(pointer,String(array.length))));}return Object.freeze(array);
 }
 read():Result<YamlDocument>{for(const l of this.lines)if(/^[ \t]*\t/u.test(l.raw)||l.raw.includes("\r"))this.fail("Tabs in indentation or bare CR",l);this.skip();const first=this.lines[this.index];const value=first?this.block(first.indent,0):null;this.skip();if(this.index<this.lines.length)this.fail("Trailing document",this.lines[this.index] as Line);return this.error?{ok:false,error:this.error}:success({value,locations:Object.freeze(this.locations)});}
}
/** Decode strict UTF-8 before parsing, without executing authored content. */
export function read_yaml_document(bytes:Bytes,limits:Limits,path=""):Result<YamlDocument>{
 const budget=validate_limits(limits);if(!budget.ok)return budget;if(bytes.byteLength>limits.max_document_bytes)return failure("limit_exceeded","Document byte limit exceeded",{path});
 let text:string;try{text=new TextDecoder("utf-8",{fatal:true,ignoreBOM:false}).decode(bytes);}catch{return failure("invalid_utf8","Document is not strict UTF-8",{path});}return new RestrictedReader(text,limits,path,bytes[0]===239&&bytes[1]===187&&bytes[2]===191?3:0).read();
}
export function read_restricted_yaml(bytes:Bytes,limits:Limits,path=""):Result<JsonValue>{const document=read_yaml_document(bytes,limits,path);return document.ok?success(document.value.value):document;}
