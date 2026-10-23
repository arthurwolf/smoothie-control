import {DEFAULT_LIMITS,failure,success,type ComponentDefinition,type ComponentOrigin,type ComponentRegistry,type JsonValue,type Limits,type PropDefinition,type Result,type ThemePartStyle} from "@smoothie-control/contracts";
import {parse_binding} from "../state/binding_parser.ts";
import {normalize_content_path} from "../content/path_rules.ts";
import {enum_members,enum_row,find_component} from "./registry.ts";
import {evaluate_condition,fold_expression,literal_text,plain_text,scan,type Placeholder,type Resolved} from "./template.ts";
/**
 * Template expander (components-v0.1 section 5). Turns one author node of a registry kind into the primitive node tree
 * it stands for. Output is plain JSON that the screen decoder validates exactly like hand-written nodes; the side tables
 * in ExpansionState carry what must not live in authored JSON (origin, author source pointer, expansion level).
 */
type Obj={[key:string]:JsonValue};
export interface ExpansionState {
 readonly registry:ComponentRegistry;readonly limits:Limits;
 /** Generated or spliced raw node to the author pointer used for diagnostics. */
 readonly pointers:WeakMap<object,string>;
 /** Generated library-kind node to the expansion level its own expansion starts at. */
 readonly levels:WeakMap<object,number>;
 /** Generated primitive node to the component instance that produced it. */
 readonly origins:WeakMap<object,ComponentOrigin>;
 /** `<id>.<name>` screen-scope state defaults of every instance expanded so far. */
 readonly state_defaults:Record<string,JsonValue>;
 /** `<id>.<name>` session-scope defaults (seeded into the session store only when the key is absent). */
 readonly session_defaults:Record<string,JsonValue>;
 /** Generated library-kind node to the id of the author-level component use that produced it (budget accounting). */
 readonly owners:WeakMap<object,string>;
 /** Template nodes generated per author-level component use. */
 readonly node_counts:Map<string,{kind:string;nodes:number}>;
 expanded:number;
}
export function create_expansion_state(registry:ComponentRegistry,limits:Limits):ExpansionState{return {registry,limits,pointers:new WeakMap(),levels:new WeakMap(),origins:new WeakMap(),owners:new WeakMap(),node_counts:new Map(),state_defaults:{},session_defaults:{},expanded:0};}
/** Per-screen expansion budget (components-v0.1 section 10.10): which author-level component contributed how many nodes. */
export interface ExpansionReport {readonly limit:number;readonly used:number;readonly components:readonly {readonly id:string;readonly kind:string;readonly nodes:number}[]}
const reports=new WeakMap<object,ExpansionReport>();
export function summarize_expansion(st:ExpansionState):ExpansionReport{return {limit:max_of(st.limits,"max_expanded_nodes"),used:st.expanded,components:[...st.node_counts].map(([id,v])=>({id,kind:v.kind,nodes:v.nodes})).sort((a,b)=>b.nodes-a.nodes||(a.id<b.id?-1:a.id>b.id?1:0))};}
export function attach_expansion_report(definition:object,st:ExpansionState):void{reports.set(definition,summarize_expansion(st));}
/** Expansion budget of a decoded screen; absent when the screen used no library component. */
export function expansion_report(definition:object):ExpansionReport|undefined{return reports.get(definition);}
class Problem extends Error{constructor(readonly code:string,message:string,readonly pointer?:string,readonly details?:Record<string,JsonValue>){super(message);}}
const bad=(message:string,pointer?:string):never=>{throw new Problem("invalid_content",message,pointer);};
const expansion=(message:string):never=>{throw new Problem("expansion_error",message);};
const is_obj=(v:unknown):v is Obj=>typeof v==="object"&&v!==null&&!Array.isArray(v);
const BASE_FIELDS=["kind","id","layout","style","a11y","visible_when","enabled_when","bindings","events","on_change","animate","extensions"];
const BINDABLE_LAYOUT=["grow","shrink","basis","width","height","min_width","max_width","min_height","max_height","gap"];
const SKIP_TEMPLATE_KEYS=new Set(["kind","part","if","for","slot"]);
const ITEM_FIELDS:Readonly<Record<string,PropDefinition>>={key:{type:"string"},text:{type:"text"},icon:{type:"icon"},value:{type:"any"},enabled:{type:"boolean"}};
const MAPPABLE_PRIMITIVE=new Set(["text","value","selected_key"]);
type PropValue={readonly kind:"value";readonly value:JsonValue}|{readonly kind:"unset"}|{readonly kind:"bound";readonly expression:string};
interface Loop {readonly name:string;readonly index:number;readonly count:number;readonly value:JsonValue}
interface StateEntry {scope:string;key:string;lookup:string;per_item?:boolean;default_value?:JsonValue}
interface Scope {
 readonly st:ExpansionState;readonly owner:string;readonly kind:string;readonly id:string;readonly def:ComponentDefinition;readonly pointer:string;readonly level:number;readonly use:Obj;
 readonly props:Map<string,PropValue>;readonly locals:Map<string,JsonValue>;readonly slots:Map<string,Obj[]>;
 readonly state:Map<string,StateEntry>;readonly loops:readonly Loop[];readonly variant?:string;
 readonly parts:Readonly<Record<string,Omit<ThemePartStyle,"variants">>>;readonly events:Obj;
}
const max_of=(limits:Limits,key:keyof Limits):number=>limits[key] ?? DEFAULT_LIMITS[key];

/* ---- prop values ------------------------------------------------------------------------------------------------- */
function check_value(prop:PropDefinition,value:JsonValue,where:string,def:ComponentDefinition,limits:Limits):JsonValue{
 const type=String(prop.type);
 const number=(integer:boolean):JsonValue=>{
  if(typeof value!=="number"||!Number.isFinite(value)||Math.abs(value)>16777216)return bad(`${where} must be a bounded number`);
  if(integer&&!Number.isInteger(value))return bad(`${where} must be an integer`);
  if(prop.min!==undefined&&value<prop.min)return bad(`${where} is below the minimum ${prop.min}`);if(prop.max!==undefined&&value>prop.max)return bad(`${where} is above the maximum ${prop.max}`);return value;
 };
 const text=():JsonValue=>{
  if(typeof value!=="string")return bad(`${where} must be text`);
  if(prop.max_length!==undefined&&Array.from(value).length>prop.max_length)return bad(`${where} is longer than ${prop.max_length} characters`);
  if(value.length>max_of(limits,"max_string_bytes"))return bad(`${where} is too long`);return value;
 };
 switch(type){
  case "number":return number(false);case "integer":return number(true);
  case "boolean":return typeof value==="boolean"?value:bad(`${where} must be true or false`);
  case "string":case "text":return text();
  case "expression":return typeof value==="string"&&value.length<=512?value:bad(`${where} must be an expression string of at most 512 characters`);
  case "enum":return typeof value==="string"&&enum_members(prop).includes(value)?value:bad(`${where} must be one of ${enum_members(prop).join(", ")}`);
  case "color":return typeof value==="string"&&value.length>0&&value.length<=64?value:bad(`${where} must be a color token or #rrggbb`);
  case "length":return typeof value==="number"&&value>=0&&value<=16777216||value==="auto"||is_obj(value)&&Object.keys(value).length===1&&typeof value.percent==="number"&&value.percent>=0&&value.percent<=100?value:bad(`${where} must be a number, auto or {percent: n}`);
  case "state_key":return typeof value==="string"&&/^[A-Za-z_][A-Za-z0-9_.]*$/u.test(value)&&value.length<=128?value:bad(`${where} must be a state key such as my_value`);
  case "asset":case "icon":{if(typeof value!=="string")return bad(`${where} must be a content path`);const p=normalize_content_path(value);return p.ok?p.value:bad(`${where}: ${p.error.message}`);}
  case "any":return typeof value==="string"||typeof value==="number"||typeof value==="boolean"?value:bad(`${where} must be a scalar`);
  case "action":return is_obj(value)?value:bad(`${where} must be an action mapping`);
  case "actions":return Array.isArray(value)&&value.length<=max_of(limits,"max_actions_per_dispatch")&&value.every(is_obj)?value:bad(`${where} must be a list of action mappings`);
  case "object":{
   if(!is_obj(value))return bad(`${where} must be a mapping`);const fields=prop.fields ?? {};const out:Obj={};
   for(const key of Object.keys(value))if(!Object.hasOwn(fields,key))return bad(`${where} has unknown field ${key}`);
   for(const [name,sub] of Object.entries(fields)){const v=value[name];if(v===undefined){if(sub.required===true)bad(`${where}.${name} is required`);if(sub.default!==undefined)out[name]=sub.default;continue;}out[name]=check_value(sub,v,`${where}.${name}`,def,limits);}
   return out;
  }
  default:{
   const list=/^list<([a-z][a-z0-9_]*)>$/u.exec(type);
   if(!list)return bad(`${where} has unsupported type ${type}`);
   if(!Array.isArray(value))return bad(`${where} must be a list`);
   const cap=Math.min(prop.max_items ?? max_of(limits,"max_sequence_items"),max_of(limits,"max_sequence_items"));
   if(value.length>cap)return bad(`${where} has more than ${cap} entries`);
   const item_type=list[1] as string;const record=item_type==="item"?ITEM_FIELDS:def.types?.[item_type];
   return value.map((entry,i)=>record?check_value({type:"object",fields:record},entry,`${where}[${i}]`,def,limits):check_value({type:item_type},entry,`${where}[${i}]`,def,limits));
  }
 }
}

/* ---- placeholder resolution -------------------------------------------------------------------------------------- */
function resolver(sc:Scope):(ref:Placeholder)=>Resolved{
 return ref=>{
  if(ref.expr!==undefined){const folded=fold_expression(ref.expr,resolver(sc));return folded.ok?{kind:"value",value:folded.value}:{kind:"error",message:`{{= ${ref.expr}}}: ${folded.message}`};}
  const [head,...rest]=ref.path as [string,...string[]];
  for(let i=sc.loops.length-1;i>=0;i--){const loop=sc.loops[i] as Loop;if(loop.name!==head)continue;
   if(rest.length===0)return is_obj(loop.value)?{kind:"error",message:`Loop variable ${head} is a record; use ${head}.<field>`}:{kind:"value",value:loop.value};
   if(rest.length===1&&rest[0]==="index")return {kind:"value",value:loop.index};
   if(rest.length===1&&is_obj(loop.value)){const v=loop.value[rest[0] as string];if(v!==undefined)return {kind:"value",value:v};}
   if(rest.length===1&&rest[0]==="first")return {kind:"value",value:loop.index===0};
   if(rest.length===1&&rest[0]==="last")return {kind:"value",value:loop.index===loop.count-1};
   if(rest.length===1&&rest[0]==="count")return {kind:"value",value:loop.count};
   if(rest.length===1&&is_obj(loop.value))return {kind:"unset"};
   return {kind:"error",message:`Unknown loop field ${ref.path.join(".")}`};}
  if(head==="state"){
   const name=rest[0];const found=name===undefined?undefined:sc.state.get(name);if(!found)return {kind:"error",message:`State ${name ?? ""} is not declared`};
   const st=per_item_state(sc,found);
   if(rest.length===1)return {kind:"lookup",text:st.lookup};if(rest.length===2&&rest[1]==="key")return {kind:"value",value:st.key};if(rest.length===2&&rest[1]==="scope")return {kind:"value",value:st.scope};
   return {kind:"error",message:"Use {{state.<name>}}, {{state.<name>.key}} or {{state.<name>.scope}}"};
  }
  if(head==="slots"){if(rest.length===2&&rest[1]==="count"&&sc.slots.has(rest[0] as string))return {kind:"value",value:(sc.slots.get(rest[0] as string) as Obj[]).length};return {kind:"error",message:"Use {{slots.<name>.count}} with a declared slot"};}
  if(rest.length===0){
   if(head==="id")return {kind:"value",value:sc.id};
   if(sc.locals.has(head))return {kind:"value",value:sc.locals.get(head) as JsonValue};
   const prop=sc.props.get(head);if(prop)return prop.kind==="value"?{kind:"value",value:prop.value}:prop.kind==="bound"?{kind:"bound",expression:prop.expression}:{kind:"unset"};
   if(head==="variant"||head==="size"||head==="density"||head==="color")return {kind:"unset"};
   return {kind:"error",message:`Unknown placeholder ${ref.path.join(".")}`};
  }
  const prop=sc.props.get(head);
  if(prop?.kind==="value"&&is_obj(prop.value)&&rest.length===1){const v=prop.value[rest[0] as string];return v===undefined?{kind:"unset"}:{kind:"value",value:v};}
  if(prop?.kind==="unset"&&rest.length===1)return {kind:"unset"};
  return {kind:"error",message:`Unknown placeholder ${ref.path.join(".")}`};
 };
}
/** A `per_item` state entry used inside a loop gets one key per loop position (`<key>.<i>[.<j>]`) and seeds its default there. */
function per_item_state(sc:Scope,entry:StateEntry):StateEntry{
 if(entry.per_item!==true||sc.loops.length===0)return entry;
 const key=`${entry.key}.${sc.loops.map(loop=>loop.index).join(".")}`;const lookup=`${entry.scope}.${key}`;const parsed=parse_binding(lookup,sc.st.limits);
 if(!parsed.ok||parsed.value.kind!=="lookup")return expansion(`State key "${key}" is not addressable from expressions`);
 seed_default(sc.st,entry.scope,key,entry.default_value);return {...entry,key,lookup};
}
function seed_default(st:ExpansionState,scope:string,key:string,value:JsonValue|undefined):void{
 if(value===undefined)return;const table=scope==="screen"?st.state_defaults:scope==="session"?st.session_defaults:undefined;if(table&&!Object.hasOwn(table,key))table[key]=value;
}
const scan_or_throw=(text:string):readonly Placeholder[]=>{const s=scan(text);if(!s.ok)return expansion(s.message);return s.refs;};

/** Substitute placeholders in an "=" expression or binding: textual, bound props become (expr). */
function expression_text(text:string,sc:Scope):string{
  const refs=scan_or_throw(text);if(refs.length===0)return text;const resolve=resolver(sc);let out="",at=0;
  for(const ref of refs){
   out+=text.slice(at,ref.start);const r=resolve(ref);
   if(r.kind==="error")expansion(r.message);
   else if(r.kind==="unset")out+="null";
   else if(r.kind==="bound")out+=`(${r.expression})`;
   else if(r.kind==="lookup")out+=r.text;
   else{const lit=literal_text(r.value);if(lit===undefined)expansion(`Placeholder ${ref.path.join(".")} cannot appear in an expression`);out+=lit as string;}
   at=ref.end;
  }
  return out+text.slice(at);
}
interface Mode {readonly mappable?:boolean;readonly text?:boolean;readonly draw?:boolean}
type Sub={readonly value:JsonValue|undefined;readonly bound?:undefined}|{readonly bound:string;readonly value?:undefined};
function concat_text(text:string,refs:readonly Placeholder[],sc:Scope):string{
 const resolve=resolver(sc);const pieces:string[]=[];let at=0;
 const lit=(s:string):void=>{if(s)pieces.push(literal_text(s) as string);};
 for(const ref of refs){lit(text.slice(at,ref.start));const r=resolve(ref);
  if(r.kind==="bound")pieces.push(`(${r.expression})`);else if(r.kind==="value"){const t=literal_text(r.value);if(t===undefined)expansion(`Placeholder ${ref.path.join(".")} is not a scalar`);pieces.push(t as string);}
  else if(r.kind==="lookup")pieces.push(r.text);else if(r.kind==="unset")expansion(`Placeholder ${ref.path.join(".")} is unset inside text`);else expansion((r as {message:string}).message);
  at=ref.end;}
 lit(text.slice(at));
 return pieces.length===1?(pieces[0] as string):`concat(${pieces.join(", ")})`;
}
/** Substitute placeholders in one JSON value. */
function plain(value:JsonValue,sc:Scope,mode:Mode,key=""):Sub{
 if(typeof value==="string"){
  if(value.startsWith("="))return {value:`=${expression_text(value.slice(1),sc)}`};
  const refs=scan_or_throw(value);if(refs.length===0)return {value};
  const resolve=resolver(sc);
  if(refs.length===1&&(refs[0] as Placeholder).start===0&&(refs[0] as Placeholder).end===value.length){
   const r=resolve(refs[0] as Placeholder);
   if(r.kind==="error")return expansion(r.message);
   if(r.kind==="unset")return {value:undefined};
   if(r.kind==="value")return {value:mode.text===true&&(typeof r.value==="number"||typeof r.value==="boolean")?plain_text(r.value):r.value};
   if(r.kind==="lookup")return expansion(`State lookup ${value} can only be used inside bindings or "=" expressions`);
   if(mode.mappable)return {bound:r.expression};
   if(mode.draw)return {value:`=(${r.expression})`};
   return expansion(`Bound prop ${value} is used in ${key||"a field"} that cannot be bound; use it in text, a value field or an "=" expression`);
  }
  let bound=false;for(const ref of refs){const r=resolve(ref);if(r.kind==="bound")bound=true;}
  if(bound){
   const text=concat_text(value,refs,sc);
   if(mode.mappable&&mode.text)return {bound:text};if(mode.draw)return {value:`=${text}`};
   return expansion(`A bound prop is mixed into ${key||"a field"} that cannot be bound`);
  }
  let out="",at=0;for(const ref of refs){out+=value.slice(at,ref.start);const r=resolve(ref);if(r.kind==="error")return expansion(r.message);if(r.kind==="unset")return expansion(`Placeholder ${ref.path.join(".")} is unset inside text`);if(r.kind!=="value")return expansion(`Placeholder ${ref.path.join(".")} cannot be used inside text`);const t=plain_text(r.value);if(t===undefined)return expansion(`Placeholder ${ref.path.join(".")} is not a scalar`);out+=t;at=ref.end;}
  return {value:out+value.slice(at)};
 }
 if(Array.isArray(value)){const out:JsonValue[]=[];for(const entry of value){const s=plain(entry,sc,{draw:mode.draw},key);if(s.bound!==undefined)return expansion("A bound prop cannot appear inside a list");if(s.value===undefined)return expansion("An unset placeholder appears inside a list");out.push(s.value);}return {value:out};}
 if(is_obj(value)){
  const out:Obj={};
  for(const [k,v] of Object.entries(value)){
   if(k==="expr"&&typeof v==="string"){out[k]=expression_text(v,sc);continue;}
   const s=plain(v,sc,{draw:mode.draw},k);if(s.bound!==undefined)return expansion(`A bound prop cannot be used in ${k}`);if(s.value!==undefined)out[k]=s.value;
  }
  return {value:out};
 }
 return {value};
}

/* ---- the template walk ------------------------------------------------------------------------------------------- */
function origin_for(sc:Scope,part:string):ComponentOrigin{return {kind:sc.kind,part,...(sc.variant!==undefined?{variant:sc.variant}:{}),parts:sc.parts};}
function node_id(sc:Scope,part:string,root:boolean):string{if(root)return sc.id;let id=`${sc.id}.${part}`;for(const loop of sc.loops)id+=`.${loop.index}`;return id;}
function slot_nodes(name:string,sc:Scope,st:ExpansionState):Obj[]{
 const nodes=sc.slots.get(name);if(!nodes)return expansion(`Slot ${name} is not declared`);void st;return nodes;
}
/** Fills fields the author left out on a slot child from the recipe's `defaults` ({<kind>: ..., "*": ...}, kind first); author values always win and `layout`/`style` merge key-wise. */
function with_slot_defaults(node:Obj,defaults:JsonValue|undefined):Obj{
 if(!is_obj(defaults))return node;
 const out:Obj={...node};
 for(const key of [String(node.kind),"*"]){
  const set=defaults[key];if(!is_obj(set))continue;
  for(const [field,value] of Object.entries(set)){
   const have=out[field];
   if(have===undefined)out[field]=value;
   else if((field==="layout"||field==="style")&&is_obj(have)&&is_obj(value))out[field]={...value,...have};
  }
 }
 return out;
}
function guard(t:Obj,sc:Scope,key:"if"|"when"):boolean{
 const text=t[key];if(text===undefined)return true;if(typeof text!=="string")return expansion(`${key} must be a condition string`);
 const r=evaluate_condition(text,resolver(sc));if(!r.ok)return expansion(`${key} "${text}": ${r.message}`);return r.value;
}
function walk_nodes(list:JsonValue|undefined,sc:Scope,st:ExpansionState,child_def:ComponentDefinition|undefined):Obj[]{
 if(list===undefined)return [];if(!Array.isArray(list))return expansion("children must be a list");
 const out:Obj[]=[];
 for(const entry of list){
  if(!is_obj(entry))return expansion("A template child must be a mapping");
  if(entry.slot!==undefined){if(!guard(entry,sc,"if"))continue;if(typeof entry.slot!=="string")return expansion("slot must name a slot");out.push(...slot_nodes(entry.slot,sc,st).map(node=>with_slot_defaults(node,entry.defaults)));continue;}
  out.push(...template_node(entry,sc,st,false));
 }
 void child_def;return out;
}
function template_node(t:Obj,sc:Scope,st:ExpansionState,root:boolean):Obj[]{
 if(!guard(t,sc,"if"))return [];
 const spec=t.for;
 if(spec!==undefined){
  if(!is_obj(spec)||typeof spec.as!=="string"||(typeof spec.each==="string")===(spec.count!==undefined))return expansion("for needs {each, as} or {count, as}");
  if(sc.loops.length>=3)return expansion("for loops nest at most 3 deep");
  let items:readonly JsonValue[];
  if(typeof spec.each==="string"){const list=sc.props.get(spec.each);items=list?.kind==="value"&&Array.isArray(list.value)?list.value:[];}
  else{
   // Count loop (section 10.7): the count is a number or a placeholder / {{= expr}} string folded at decode time; the loop variable is the index.
   const c=plain(spec.count as JsonValue,sc,{},"for.count");const n=c.value;
   if(typeof n!=="number"||!Number.isInteger(n)||n<0)return expansion("for.count must resolve to a non-negative integer");
   if(n>max_of(st.limits,"max_sequence_items"))return expansion(`for.count ${n} exceeds the sequence limit`);
   if(typeof spec.max==="number"&&n>spec.max)return expansion(`for.count ${n} exceeds for.max ${spec.max}`);
   items=Array.from({length:n},(_,i)=>i);
  }
  const out:Obj[]=[];items.forEach((value,index)=>{out.push(...build_node(t,{...sc,loops:[...sc.loops,{name:spec.as as string,index,count:items.length,value}]},st,root));});return out;
 }
 return build_node(t,sc,st,root);
}
function draw_items(list:JsonValue,sc:Scope,depth:number):JsonValue[]{
 if(!Array.isArray(list))return expansion("draw must be a list");if(depth>16)return expansion("draw nesting is too deep");
 const out:JsonValue[]=[];
 for(const item of list){
  if(!is_obj(item))return expansion("A draw item must be a mapping");
  if(!guard(item,sc,"when"))continue;
  const built:Obj={};
  for(const [key,value] of Object.entries(item)){
   if(key==="when")continue;
   if((key==="items"||key==="draw")&&Array.isArray(value)){built[key]=draw_items(value,sc,depth+1);continue;}
   const s=plain(value,sc,{draw:true},key);if(s.bound!==undefined)return expansion("Unexpected bound value in draw");if(s.value!==undefined)built[key]=s.value;
  }
  out.push(built);
 }
 return out;
}
function events_of(value:JsonValue,sc:Scope,pointer:string):Obj{
 if(!is_obj(value))return expansion("events must be a mapping");const out:Obj={};
 for(const [event,list] of Object.entries(value)){
  if(!Array.isArray(list))return expansion(`events.${event} must be a list of actions`);const actions:JsonValue[]=[];
  for(const action of list){
   if(is_obj(action)&&Object.hasOwn(action,"emit")){
    const name=action.emit;if(typeof name!=="string"||Object.keys(action).some(k=>k!=="emit"&&k!=="if"))return expansion("{emit: name} takes only the event name and an optional if condition");
    const authored=sc.events[name];if(!Array.isArray(authored))continue;
    // Conditional emit (section 10.9): the condition is AND-combined into the `if` of every spliced action.
    const cond=typeof action.if==="string"?expression_text(action.if,sc):undefined;
    if(action.if!==undefined&&cond===undefined)return expansion("emit if must be an expression string");
    for(const a of authored)actions.push(cond===undefined||!is_obj(a)?a:{...a,if:and_expression(cond,typeof a.if==="string"?a.if:undefined) as string});continue;
   }
   if(is_obj(action)&&typeof action.if==="string"){const {if:cond,...rest}=action;const s=plain(rest,sc,{},`events.${event}`);if(s.bound!==undefined||s.value===undefined||!is_obj(s.value))return expansion("Invalid action template");actions.push({...s.value,if:expression_text(cond,sc)});continue;}
   const s=plain(action,sc,{},`events.${event}`);if(s.bound!==undefined||s.value===undefined)return expansion("Invalid action template");actions.push(s.value);
  }
  out[event]=actions;
 }
 void pointer;return out;
}
function and_expression(a:string|undefined,b:string|undefined):string|undefined{return a===undefined?b:b===undefined?a:`(${a}) && (${b})`;}
function build_node(t:Obj,sc:Scope,st:ExpansionState,root:boolean):Obj[]{
 if(typeof t.kind!=="string")return expansion("A template node needs a kind");
 const part=typeof t.part==="string"?t.part:root?"root":undefined;if(part===undefined)return expansion(`Template node of kind ${t.kind} needs a part`);
 if(++st.expanded>max_of(st.limits,"max_expanded_nodes")){
  const report=summarize_expansion(st);
  throw new Problem("limit_exceeded",`Component expansion node budget exceeded (${report.limit} nodes per screen); largest: ${report.components.slice(0,3).map(c=>`${c.id} (${c.kind}) ${c.nodes}`).join(", ")}`,undefined,{budget:report as unknown as JsonValue});
 }
 {const entry=st.node_counts.get(sc.owner);if(entry)entry.nodes++;else st.node_counts.set(sc.owner,{kind:sc.def.kind,nodes:1});}
 const child_def=find_component(st.registry,t.kind);
 const out:Obj={kind:t.kind,id:node_id(sc,part,root)};const bindings:Record<string,string>={};let visible_when:string|undefined,enabled_when:string|undefined;
 for(const [key,value] of Object.entries(t)){
  if(SKIP_TEMPLATE_KEYS.has(key)||key==="id"||key==="style")continue;
  if(key==="children"||child_def?.slots&&Object.hasOwn(child_def.slots,key)){const nodes=walk_nodes(value,sc,st,child_def);if(nodes.length||key!=="children")out[key]=nodes;continue;}
  if(key==="draw"&&t.kind==="canvas"){out.draw=draw_items(value as JsonValue,sc,0);continue;}
  if(key==="events"){out.events=events_of(value as JsonValue,sc,sc.pointer);continue;}
  if(key==="on_change"){out.on_change=trigger_templates(value as JsonValue,sc);continue;}
  if(key==="bindings"){if(!is_obj(value))return expansion("bindings must be a mapping");for(const [k,v] of Object.entries(value)){if(typeof v!=="string")return expansion(`bindings.${k} must be an expression string`);bindings[k]=expression_text(v,sc);}continue;}
  if(key==="visible_when"||key==="enabled_when"){if(typeof value!=="string")return expansion(`${key} must be an expression string`);const text=expression_text(value,sc);if(key==="visible_when")visible_when=text;else enabled_when=text;continue;}
  const mappable=child_def?child_def.props?.[key]?.bindable===true:MAPPABLE_PRIMITIVE.has(key);
  const s=plain(value as JsonValue,sc,{mappable,text:key==="text"||child_def?.props?.[key]?.type==="text"||child_def?.props?.[key]?.type==="string"},key);
  if(s.bound!==undefined){if(Object.hasOwn(bindings,key))return expansion(`Both a binding and a bound prop set ${key}`);bindings[key]=s.bound;}
  else if(s.value!==undefined)out[key]=s.value;
 }
 if(visible_when!==undefined)out.visible_when=visible_when;if(enabled_when!==undefined)out.enabled_when=enabled_when;
 if(root)merge_author(out,bindings,sc);
 if(Object.keys(bindings).length)out.bindings=bindings;
 st.pointers.set(out,sc.pointer);
 if(child_def){st.levels.set(out,sc.level+1);st.owners.set(out,sc.owner);}else st.origins.set(out,origin_for(sc,part));
 return [out];
}
/** Author common fields land on the root generated node. */
/** Trigger watch and action expressions use the same namespaced substitutions as event guards. */
function trigger_templates(value:JsonValue,sc:Scope):JsonValue{
 if(!Array.isArray(value))return expansion("on_change must be an array");return value.map(item=>{
  if(!is_obj(item)||typeof item.watch!=="string"||!Array.isArray(item.then))return expansion("Invalid on_change template");
  const {watch,then,...fields}=item;const normalized=plain(fields,sc,{},"on_change");if(normalized.bound!==undefined||!is_obj(normalized.value))return expansion("Invalid on_change template");
  const actions=item.then.map(action=>{if(!is_obj(action))return expansion("Invalid trigger action");const {if:condition,...fields}=action;const result=plain(fields,sc,{},"on_change.then");if(result.bound!==undefined||!is_obj(result.value))return expansion("Invalid trigger action");const out={...result.value};if(typeof action.if==="string")out.if=expression_text(action.if,sc);if(is_obj(action.value)&&typeof action.value.expr==="string")out.value={expr:expression_text(action.value.expr,sc)};return out;});
  return {...normalized.value,watch:expression_text(item.watch,sc),then:actions};
 });
}
function merge_author(out:Obj,bindings:Record<string,string>,sc:Scope):void{
 const use=sc.use;
 if(use.on_change!==undefined){const authored=use.on_change;if(!Array.isArray(authored))return bad("on_change must be an array",sc.pointer);out.on_change=[...(Array.isArray(out.on_change)?out.on_change:[]),...(Array.isArray(authored)?authored:[])];}
 if(use.layout!==undefined){if(!is_obj(use.layout))return bad("layout must be a mapping",sc.pointer);out.layout={...(is_obj(out.layout)?out.layout:{}),...use.layout};}
 if(use.style!==undefined)out.style=use.style;
 const label_prop=sc.def.a11y?.label_from!==undefined?sc.props.get(sc.def.a11y.label_from):undefined;
 const a11y:Obj={...(is_obj(out.a11y)?out.a11y:{}),...(is_obj(use.a11y)?use.a11y:{})};
 if(a11y.label===undefined&&label_prop?.kind==="value"&&typeof label_prop.value==="string")a11y.label=label_prop.value;
 if(typeof sc.def.a11y?.role==="string"&&a11y.role===undefined)a11y.role=sc.def.a11y.role;
 if(sc.def.a11y?.label_required===true&&a11y.label===undefined)return bad(`${sc.kind} requires a11y.label`,sc.pointer);
 if(Object.keys(a11y).length)out.a11y=a11y;
 if(use.extensions!==undefined)out.extensions=use.extensions;
 if(use.animate!==undefined)out.animate=use.animate;
 const own=(typeof use.visible_when==="string"?use.visible_when:undefined);
 if(own!==undefined){const combined=and_expression(own,typeof out.visible_when==="string"?out.visible_when:undefined);if(combined!==undefined)out.visible_when=combined;}
 const own_enabled=(typeof use.enabled_when==="string"?use.enabled_when:undefined);
 if(own_enabled!==undefined){const combined=and_expression(own_enabled,typeof out.enabled_when==="string"?out.enabled_when:undefined);if(combined!==undefined)out.enabled_when=combined;}
 const author_bindings=is_obj(use.bindings)?use.bindings:{};
 for(const [key,text] of Object.entries(author_bindings)){
  if(sc.props.get(key)?.kind==="bound")continue;
  if(typeof text!=="string")return bad(`bindings.${key} must be an expression string`,sc.pointer);
  if(key==="visible"||key==="enabled"){const combined=and_expression(text,bindings[key]);if(combined!==undefined)bindings[key]=combined;continue;}
  if(Object.hasOwn(bindings,key))return bad(`bindings.${key} conflicts with the ${sc.kind} template`,sc.pointer);
  bindings[key]=text;
 }
}

/* ---- entry point ------------------------------------------------------------------------------------------------- */
function build_scope(use:Obj,pointer:string,level:number,def:ComponentDefinition,st:ExpansionState):Scope{
 const kind=def.kind;const limits=st.limits;
 const id=use.id;if(typeof id!=="string"||!id)return bad("Missing id",pointer);
 const allowed=new Set(BASE_FIELDS);if(def.variants)allowed.add("variant");if(def.sizes)allowed.add("size");
 for(const extra of def.common ?? [])if(extra==="density"||extra==="color")allowed.add(extra);
 for(const name of Object.keys(def.props ?? {}))allowed.add(name);for(const name of Object.keys(def.slots ?? {}))allowed.add(name);
 for(const key of Object.keys(use))if(!allowed.has(key))throw new Problem("unknown_field",`Unknown field ${key} on ${kind}`,pointer);
 const bindings=use.bindings===undefined?{}:use.bindings;if(!is_obj(bindings))return bad("bindings must be a mapping",pointer);
 const events=use.events===undefined?{}:use.events;if(!is_obj(events))return bad("events must be a mapping",pointer);
 for(const [event,list] of Object.entries(events)){if(!def.events||!Object.hasOwn(def.events,event))return bad(`${kind} has no event ${event}`,pointer);if(!Array.isArray(list))return bad(`events.${event} must be a list of actions`,pointer);}
 const props=new Map<string,PropValue>(),locals=new Map<string,JsonValue>();
 for(const [name,prop] of Object.entries(def.props ?? {})){
  const where=`${kind}.${name}`;const bound=bindings[name];const authored=use[name];
  if(bound!==undefined){
   if(prop.bindable!==true)return bad(`${where} cannot be bound`,pointer);if(authored!==undefined)return bad(`${where} is both set and bound`,pointer);
   if(typeof bound!=="string"||!bound.trim()||bound.length>max_of(limits,"max_string_bytes"))return bad(`bindings.${name} must be an expression string`,pointer);
   props.set(name,{kind:"bound",expression:bound});continue;
  }
  if(authored!==undefined){
   const checked=wrap_check(()=>check_value(prop,authored as JsonValue,where,def,limits),pointer);props.set(name,{kind:"value",value:checked});
   if(prop.type==="enum"&&typeof checked==="string"){const row=enum_row(prop,checked);if(row)for(const [field,v] of Object.entries(row))if(field!=="doc")locals.set(`${name}_${field}`,v);}
   continue;
  }
  if(prop.required===true)return bad(`${where} is required`,pointer);
  if(prop.default!==undefined){
   props.set(name,{kind:"value",value:prop.default});
   if(prop.type==="enum"&&typeof prop.default==="string"){const row=enum_row(prop,prop.default);if(row)for(const [field,v] of Object.entries(row))if(field!=="doc")locals.set(`${name}_${field}`,v);}
  }else props.set(name,{kind:"unset"});
 }
 for(const name of Object.keys(bindings))if(!Object.hasOwn(def.props ?? {},name)&&![...["text","value","visible","enabled","selected_key","items"],...BINDABLE_LAYOUT].includes(name))return bad(`Unknown binding ${name} on ${kind}`,pointer);
 let variant:string|undefined;
 const section=(name:"variants"|"sizes"):string|undefined=>{
  const s=def[name];if(!s)return undefined;const key=name==="variants"?"variant":"size";const chosen=use[key]===undefined?s.default:use[key];
  if(typeof chosen!=="string"||!Object.hasOwn(s.values,chosen))return bad(`${key} must be one of ${Object.keys(s.values).join(", ")}`,pointer);
  locals.set(key,chosen);const row=s.values[chosen] as Readonly<Record<string,string|number|boolean>>;for(const [field,v] of Object.entries(row))if(field!=="doc")locals.set(`${key}_${field}`,v);return chosen;
 };
 variant=section("variants");section("sizes");
 for(const key of ["density","color"] as const)if(use[key]!==undefined){const v=use[key];if(typeof v!=="string"&&typeof v!=="number")return bad(`${key} must be text or a number`,pointer);locals.set(key,v);}
 const slots=new Map<string,Obj[]>();
 for(const [name,slot] of Object.entries(def.slots ?? {})){
  const list=use[name];if(list===undefined){slots.set(name,[]);continue;}
  if(!Array.isArray(list)||!list.every(is_obj))return bad(`${name} must be a list of nodes`,pointer);
  const cap=Math.min(slot.max_items ?? max_of(limits,"max_nodes"),max_of(limits,"max_nodes"));if(list.length>cap)return bad(`${name} accepts at most ${cap} nodes`,pointer);
  list.forEach((node,i)=>{if(!st.pointers.has(node))st.pointers.set(node,`${pointer}/${name}/${i}`);});slots.set(name,list as Obj[]);
 }
 const sc0:Scope={st,owner:st.owners.get(use) ?? id,kind,id,def,pointer,level,use,props,locals,slots,state:new Map(),loops:[],...(variant!==undefined?{variant}:{}),parts:{},events};
 // state entries
 const state=new Map<string,StateEntry>();
 const sc1:Scope={...sc0,state};
 for(const [name,s] of Object.entries(def.state ?? {})){
  const auto=`${id}.${name}`;let key=auto,author_key=false;
  if(s.key!==undefined){
   const refs=scan_or_throw(s.key);let out="",at=0;const resolve=resolver(sc1);
   for(const ref of refs){
    out+=s.key.slice(at,ref.start);
    if(ref.filter==="auto"){const p=props.get(ref.path[0] as string);if(p?.kind==="value"&&typeof p.value==="string"){out+=p.value;author_key=true;}else out+=auto;}
    else{const r=resolve(ref);if(r.kind!=="value"||plain_text(r.value)===undefined)return bad(`State key of ${name} is not resolvable`,pointer);out+=plain_text(r.value) as string;}
    at=ref.end;
   }
   key=out+s.key.slice(at);
  }
  const lookup=`${s.scope}.${key}`;const parsed=parse_binding(lookup,limits);
  if(!parsed.ok||parsed.value.kind!=="lookup")return bad(`State key "${key}" is not addressable from expressions; use an id of letters, digits and underscores (${kind} ${id})`,pointer);
  // The registry default seeds the key even when the author named it (section 10.8); the first component to declare a key wins and screen-level defaults override.
  const d=s.default!==undefined?plain(s.default,sc1,{},`state.${name}`):undefined;const default_value=d&&d.value!==undefined&&d.bound===undefined?d.value:undefined;
  void author_key;state.set(name,{scope:s.scope,key,lookup,...(s.per_item===true?{per_item:true}:{}),...(default_value!==undefined?{default_value}:{})});
  if(s.per_item!==true)seed_default(st,s.scope,key,default_value);
 }
 // instance part styles (registry defaults with the variant merged and placeholders substituted)
 const parts:Record<string,Omit<ThemePartStyle,"variants">>={};
 for(const [name,part] of Object.entries(def.parts ?? {})){
  const merged={...(part.defaults ?? {}),...((variant!==undefined?part.variants?.[variant]:undefined) ?? {})};
  const style:Record<string,JsonValue>={};
  for(const [prop,value] of Object.entries(merged)){const s=plain(value as JsonValue,sc1,{},`parts.${name}.${prop}`);if(s.bound!==undefined)return expansion(`parts.${name}.${prop} cannot use a bound prop`);if(s.value!==undefined)style[prop]=s.value;}
  parts[name]=style as Omit<ThemePartStyle,"variants">;
 }
 return {...sc1,parts};
}
function wrap_check<T>(fn:()=>T,pointer:string):T{try{return fn();}catch(error){if(error instanceof Problem&&error.pointer===undefined)throw new Problem(error.code,error.message,pointer);throw error;}}
/**
 * Expand one author node of a registry kind. `level` is 0 for authored nodes and grows for library nodes
 * produced by templates. Errors carry `details.content_pointer` of the author node (or of the offending slot child).
 */
export function expand_component(use:Obj,pointer:string,level:number,st:ExpansionState):Result<Obj>{
 const kind=use.kind;const def=typeof kind==="string"?find_component(st.registry,kind):undefined;
 if(!def)return failure("invalid_content","Unknown primitive kind",{details:{content_pointer:pointer}});
 if(level>max_of(st.limits,"max_expansion_depth"))return failure("limit_exceeded","Component expansion is nested too deeply",{details:{content_pointer:pointer}});
 try{
  const scope=build_scope(use,pointer,level,def,st);
  const nodes=template_node(def.expand as unknown as Obj,scope,st,true);
  if(nodes.length!==1)return failure("expansion_error",`Template of ${def.kind} did not produce exactly one root node`,{details:{content_pointer:pointer}});
  return success(nodes[0] as Obj);
 }catch(error){
  if(error instanceof Problem)return failure(error.code,`${typeof kind==="string"?kind:"component"} ${typeof use.id==="string"?use.id:""}: ${error.message}`.replace("  "," "),{details:{...(error.details ?? {}),content_pointer:error.pointer ?? pointer}});
  throw error;
 }
}
