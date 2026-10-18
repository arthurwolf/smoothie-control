import type {JsonValue} from "@smoothie-control/contracts";
/**
 * Lexical side of component templates (components-v0.1 section 5): `{{placeholder}}` scanning and the decode-time
 * condition grammar used by `if:` and `when:`. Mirrors contracts/components/lib/template_language.ts so the registry
 * tooling and the runtime agree on what a template means.
 */
export interface Placeholder {readonly path:readonly string[];readonly filter?:string;/** `{{= expr}}`: decode-time arithmetic (components-v0.1 section 10.7); `path` is empty. */readonly expr?:string;readonly start:number;readonly end:number}
const PATTERN=/\{\{([^{}]*)\}\}/gu;
const BODY=/^([a-z][a-z0-9_]*(?:\.[a-z0-9_]+)*)(?:\|([a-z]+))?$/u;
export type ScanResult={readonly ok:true;readonly refs:readonly Placeholder[]}|{readonly ok:false;readonly message:string};
export function scan(text:string):ScanResult{
 if(!text.includes("{{")&&!text.includes("}}"))return {ok:true,refs:[]};
 const refs:Placeholder[]=[];
 for(const match of text.matchAll(PATTERN)){
  const body=(match[1] ?? "").trim();if(body.startsWith("=")){const expr=body.slice(1).trim();if(!expr||expr.length>MAX_FOLD)return {ok:false,message:`Malformed placeholder ${match[0]}`};const at=match.index ?? 0;refs.push({path:[],expr,start:at,end:at+match[0].length});continue;}
  const parsed=BODY.exec(body);if(!parsed)return {ok:false,message:`Malformed placeholder ${match[0]}`};
  const filter=parsed[2];if(filter!==undefined&&filter!=="auto")return {ok:false,message:`Unknown placeholder filter ${filter}`};
  const start=match.index ?? 0;refs.push({path:(parsed[1] as string).split("."),...(filter?{filter}:{}),start,end:start+match[0].length});
 }
 const rest=text.replace(PATTERN,"");if(rest.includes("{{")||rest.includes("}}"))return {ok:false,message:"Unbalanced braces in template text"};
 return {ok:true,refs};
}
/** Resolution of one placeholder. */
export type Resolved={readonly kind:"value";readonly value:JsonValue}|{readonly kind:"unset"}|{readonly kind:"bound";readonly expression:string}|{readonly kind:"lookup";readonly text:string}|{readonly kind:"error";readonly message:string};
export type Resolver=(ref:Placeholder)=>Resolved;
/** Expression text for a literal substituted into an "=" expression. */
export function literal_text(value:JsonValue|undefined):string|undefined{
 if(value===undefined||value===null)return "null";
 if(typeof value==="number")return !Number.isFinite(value)?undefined:value<0||Object.is(value,-0)?`(${String(value)})`:String(value);
 if(typeof value==="boolean")return value?"true":"false";
 if(typeof value==="string")return `'${value.replace(/\\/gu,"\\\\").replace(/'/gu,"\\'")}'`;
 return undefined;
}
/** Plain-text form of a scalar substituted into the middle of text. */
export function plain_text(value:JsonValue):string|undefined{return typeof value==="string"?value:typeof value==="number"?(Number.isFinite(value)?String(value):undefined):typeof value==="boolean"?String(value):undefined;}

/* ---- conditions -------------------------------------------------------------------------------------------------- */
type Token={readonly t:"ref";readonly ref:Placeholder}|{readonly t:"lit";readonly v:JsonValue}|{readonly t:"unset"}|{readonly t:"op";readonly op:string};
export type ConditionResult={readonly ok:true;readonly value:boolean}|{readonly ok:false;readonly message:string};
const MAX_CONDITION=512;
function tokenize(text:string):Token[]|string{
 const tokens:Token[]=[];let i=0;
 while(i<text.length){
  const rest=text.slice(i);const space=/^\s+/u.exec(rest);if(space){i+=space[0].length;continue;}
  const ph=/^\{\{[^{}]*\}\}/u.exec(rest);if(ph){const s=scan(ph[0]);if(!s.ok||s.refs.length!==1)return s.ok?"Malformed placeholder":s.message;tokens.push({t:"ref",ref:s.refs[0] as Placeholder});i+=ph[0].length;continue;}
  const str=/^'(?:[^'\\]|\\.)*'|^"(?:[^"\\]|\\.)*"/u.exec(rest);if(str){tokens.push({t:"lit",v:str[0].slice(1,-1).replace(/\\(.)/gu,"$1")});i+=str[0].length;continue;}
  const num=/^-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?/u.exec(rest);if(num){tokens.push({t:"lit",v:Number(num[0])});i+=num[0].length;continue;}
  const word=/^[a-z]+/u.exec(rest);if(word){if(word[0]==="true"||word[0]==="false")tokens.push({t:"lit",v:word[0]==="true"});else if(word[0]==="unset")tokens.push({t:"unset"});else return `Unknown word ${word[0]} in condition`;i+=word[0].length;continue;}
  const op=/^(?:==|!=|<=|>=|&&|\|\||<|>|!|\(|\))/u.exec(rest);if(op){tokens.push({t:"op",op:op[0]});i+=op[0].length;continue;}
  return `Unexpected character ${rest[0] ?? ""} in condition`;
 }
 return tokens;
}
/** A condition operand: a value, "unset", or a bound prop (only its presence may be tested). */
type Operand={readonly k:"value";readonly v:JsonValue}|{readonly k:"unset"}|{readonly k:"bound"};
/**
 * Evaluate `or := and ('||' and)*`, `and := compare ('&&' compare)*`, `compare := unary (op unary)?`,
 * `unary := '!' unary | '(' or ')' | placeholder | literal | unset`. Comparison with unset tests presence;
 * ordering comparisons need two numbers or two strings; `&&`, `||`, `!` need booleans.
 */
export function evaluate_condition(text:string,resolve:Resolver):ConditionResult{
 if(text.length>MAX_CONDITION)return {ok:false,message:"Condition is too long"};
 const tokens=tokenize(text);if(typeof tokens==="string")return {ok:false,message:tokens};
 let position=0;let problem:string|undefined;const fail=(message:string):undefined=>{problem??=message;return undefined;};
 const peek=():Token|undefined=>tokens[position];
 const take_op=(op:string):boolean=>{const t=peek();if(t?.t==="op"&&t.op===op){position++;return true;}return false;};
 const operand=(token:Token):Operand|undefined=>{
  if(token.t==="lit")return {k:"value",v:token.v};if(token.t==="unset")return {k:"unset"};
  if(token.t==="ref"){const r=resolve(token.ref);if(r.kind==="error")return fail(r.message);if(r.kind==="lookup")return fail("A state lookup is not available in decode-time conditions");if(r.kind==="unset")return {k:"unset"};if(r.kind==="bound")return {k:"bound"};return {k:"value",v:r.value};}
  return undefined;
 };
 const truth=(o:Operand|undefined,what:string):boolean|undefined=>{if(!o)return undefined;if(o.k==="unset")return false;if(o.k==="bound")return fail(`A bound prop cannot be used as a value in ${what}; only compare it with unset`);if(typeof o.v!=="boolean")return fail(`${what} needs a boolean`);return o.v;};
 const unary=():Operand|undefined=>{
  const token=peek();if(!token)return fail("Condition ends unexpectedly");
  if(token.t==="op"&&token.op==="!"){position++;const inner=unary();const b=truth(inner,"!");return b===undefined?undefined:{k:"value",v:!b};}
  if(token.t==="op"&&token.op==="("){position++;const v=disjunction();if(!take_op(")"))return fail("Missing closing parenthesis");return v===undefined?undefined:{k:"value",v};}
  if(token.t==="op")return fail(`Unexpected ${token.op}`);
  position++;return operand(token);
 };
 const equal=(a:Operand,b:Operand):boolean|undefined=>{
  if(a.k==="unset"||b.k==="unset"){const other=a.k==="unset"?b:a;if(other.k==="unset")return true;return other.k==="bound"?false:false;}
  if(a.k==="bound"||b.k==="bound")return fail("A bound prop can only be compared with unset");
  return a.v===b.v;
 };
 const compare=():Operand|undefined=>{
  const left=unary();const token=peek();
  if(token?.t==="op"&&["==","!=","<","<=",">",">="].includes(token.op)){
   position++;const right=unary();if(!left||!right)return undefined;
   if(token.op==="=="||token.op==="!="){
    const presence_left=left.k==="unset",presence_right=right.k==="unset";
    if((left.k==="bound"||right.k==="bound")&&!(presence_left||presence_right))return fail("A bound prop can only be compared with unset");
    const same=equal(left,right);if(same===undefined)return undefined;
    // bound vs unset: the prop is present, so it differs from unset
    return {k:"value",v:token.op==="=="?same:!same};
   }
   if(left.k!=="value"||right.k!=="value")return {k:"value",v:false};
   const a=left.v,b=right.v;
   if(typeof a==="number"&&typeof b==="number")return {k:"value",v:token.op==="<"?a<b:token.op==="<="?a<=b:token.op===">"?a>b:a>=b};
   if(typeof a==="string"&&typeof b==="string")return {k:"value",v:token.op==="<"?a<b:token.op==="<="?a<=b:token.op===">"?a>b:a>=b};
   return fail("Ordering comparison needs two numbers or two strings");
  }
  return left;
 };
 const conjunction=():boolean|undefined=>{
  const first=truth(compare(),"&&");if(first===undefined)return undefined;let value=first;
  while(take_op("&&")){const next=truth(compare(),"&&");if(next===undefined)return undefined;value=value&&next;}
  return value;
 };
 function disjunction():boolean|undefined{
  const first=conjunction();if(first===undefined)return undefined;let value=first;
  while(take_op("||")){const next=conjunction();if(next===undefined)return undefined;value=value||next;}
  return value;
 }
 const result=disjunction();
 if(problem!==undefined)return {ok:false,message:problem};
 if(position<tokens.length)return {ok:false,message:"Unexpected trailing tokens in condition"};
 return result===undefined?{ok:false,message:"Condition could not be evaluated"}:{ok:true,value:result};
}

/* ---- decode-time arithmetic: {{= expr}} (components-v0.1 section 10.7) ------------------------------------------------ */
const MAX_FOLD=256;
export type FoldResult={readonly ok:true;readonly value:JsonValue}|{readonly ok:false;readonly message:string};
class FoldError extends Error{}
type Tok={readonly t:"num";readonly v:number}|{readonly t:"str";readonly v:string}|{readonly t:"id";readonly v:string}|{readonly t:"op";readonly v:string};
function fold_tokens(text:string):Tok[]{
 const out:Tok[]=[];let i=0;
 while(i<text.length){
  const rest=text.slice(i);const space=/^\s+/u.exec(rest);if(space){i+=space[0].length;continue;}
  const num=/^(?:0|[1-9][0-9]*)(?:\.[0-9]+)?/u.exec(rest);if(num){out.push({t:"num",v:Number(num[0])});i+=num[0].length;continue;}
  const str=/^'(?:[^'\\]|\\.)*'|^"(?:[^"\\]|\\.)*"/u.exec(rest);if(str){out.push({t:"str",v:str[0].slice(1,-1).replace(/\\(.)/gu,"$1")});i+=str[0].length;continue;}
  const id=/^[a-z_][a-z0-9_]*(?:\.[a-z0-9_]+)*/u.exec(rest);if(id){out.push({t:"id",v:id[0]});i+=id[0].length;continue;}
  const op=/^(?:==|!=|<=|>=|&&|\|\||[-+*\/%<>!(),])/u.exec(rest);if(op){out.push({t:"op",v:op[0]});i+=op[0].length;continue;}
  throw new FoldError(`Unexpected character ${rest[0] ?? ""} in arithmetic`);
 }
 return out;
}
const FOLD_FUNCTIONS:Readonly<Record<string,(args:readonly number[])=>number>>={
 min:a=>Math.min(...a),max:a=>Math.max(...a),abs:a=>Math.abs(a[0] as number),floor:a=>Math.floor(a[0] as number),ceil:a=>Math.ceil(a[0] as number),
 round:a=>Math.floor((a[0] as number)+0.5),clamp:a=>Math.max(a[1] as number,Math.min(a[2] as number,a[0] as number)),
};
const FOLD_ARITY:Readonly<Record<string,readonly [number,number]>>={min:[2,8],max:[2,8],abs:[1,1],floor:[1,1],ceil:[1,1],round:[1,1],clamp:[3,3]};
/**
 * Fold `{{= expr}}` to one constant. Grammar: `or := and ('||' and)*`, `and := eq ('&&' eq)*`, `eq := rel (('=='|'!=') rel)*`,
 * `rel := add (('<'|'<='|'>'|'>=') add)*`, `add := mul (('+'|'-') mul)*`, `mul := unary (('*'|'/'|'%') unary)*`,
 * `unary := ('-'|'!') unary | primary`, `primary := number | string | true | false | unset | name | fn '(' args ')' | len '(' name ')' | if '(' c ',' a ',' b ')' | '(' or ')'`.
 * Names resolve through `resolve` (props, locals, loop variables); a bound or lookup prop is an error. Numbers stay finite.
 */
export function fold_expression(text:string,resolve:Resolver):FoldResult{
 try{
  const tokens=fold_tokens(text);let at=0;
  const peek=():Tok|undefined=>tokens[at];const op=(v:string):boolean=>{const t=peek();if(t?.t==="op"&&t.v===v){at++;return true;}return false;};
  const num=(v:JsonValue|undefined,what:string):number=>{if(typeof v!=="number"||!Number.isFinite(v))throw new FoldError(`${what} needs a number`);return v;};
  const fin=(v:number):number=>{if(!Number.isFinite(v)||Math.abs(v)>16777216)throw new FoldError("Arithmetic result is out of range");return v;};
  const bool=(v:JsonValue|undefined,what:string):boolean=>{if(typeof v!=="boolean")throw new FoldError(`${what} needs a boolean`);return v;};
  const name=(id:string):JsonValue|undefined=>{
   const parts=id.split(".");const r=resolve({path:parts,start:0,end:0});
   if(r.kind==="error")throw new FoldError(r.message);if(r.kind==="unset")return undefined;
   if(r.kind==="bound")throw new FoldError(`Bound prop ${id} cannot be used in decode-time arithmetic`);if(r.kind==="lookup")throw new FoldError(`State lookup ${id} cannot be used in decode-time arithmetic`);
   return r.value;
  };
  let depth=0;
  const enter=():void=>{if(++depth>16)throw new FoldError("Arithmetic is nested too deeply");};
  const primary=():JsonValue|undefined=>{
   const t=tokens[at++];if(!t)throw new FoldError("Arithmetic ends unexpectedly");
   if(t.t==="num"||t.t==="str")return t.v;
   if(t.t==="op"){if(t.v==="("){enter();const v=or();depth--;if(!op(")"))throw new FoldError("Missing closing parenthesis");return v;}throw new FoldError(`Unexpected ${t.v}`);}
   if(t.v==="true")return true;if(t.v==="false")return false;if(t.v==="unset")return undefined;
   if(op("(")){
    const args:(JsonValue|undefined)[]=[];
    if(t.v==="len"){const id=tokens[at++];if(id?.t!=="id")throw new FoldError("len takes a prop name");if(!op(")"))throw new FoldError("Missing closing parenthesis");const v=name(id.v);if(Array.isArray(v))return v.length;if(typeof v==="string")return Array.from(v).length;if(v===undefined)return 0;throw new FoldError("len needs a list or text");}
    if(t.v==="if"){enter();const c=bool(or(),"if");if(!op(","))throw new FoldError("if takes three arguments");const a=or();if(!op(","))throw new FoldError("if takes three arguments");const b=or();depth--;if(!op(")"))throw new FoldError("Missing closing parenthesis");return c?a:b;}
    const fn=FOLD_FUNCTIONS[t.v];if(!fn)throw new FoldError(`Unknown function ${t.v}`);
    if(!op(")")){do{enter();args.push(or());depth--;}while(op(","));if(!op(")"))throw new FoldError("Missing closing parenthesis");}
    const [lo,hi]=FOLD_ARITY[t.v] as readonly [number,number];if(args.length<lo||args.length>hi)throw new FoldError(`${t.v} takes ${lo===hi?lo:`${lo} to ${hi}`} arguments`);
    return fin(fn(args.map(a=>num(a,t.v))));
   }
   return name(t.v);
  };
  const unary=():JsonValue|undefined=>{if(op("-")){enter();const v=num(unary(),"-");depth--;return fin(-v);}if(op("!")){enter();const v=bool(unary(),"!");depth--;return !v;}return primary();};
  const mul=():JsonValue|undefined=>{let left=unary();for(;;){const t=peek();if(t?.t!=="op"||!["*","/","%"].includes(t.v))return left;at++;const l=num(left,t.v),r=num(unary(),t.v);if((t.v==="/"||t.v==="%")&&r===0)throw new FoldError("Division by zero");left=fin(t.v==="*"?l*r:t.v==="/"?l/r:l-Math.trunc(l/r)*r);}};
  const add=():JsonValue|undefined=>{let left=mul();for(;;){const t=peek();if(t?.t!=="op"||(t.v!=="+"&&t.v!=="-"))return left;at++;const right=mul();if(t.v==="+"&&(typeof left==="string"||typeof right==="string")){const a=left===undefined?undefined:plain_text(left),b=right===undefined?undefined:plain_text(right);if(a===undefined||b===undefined)throw new FoldError("+ needs numbers or text");left=a+b;}else left=fin(t.v==="+"?num(left,"+")+num(right,"+"):num(left,"-")-num(right,"-"));}};
  const rel=():JsonValue|undefined=>{let left=add();for(;;){const t=peek();if(t?.t!=="op"||!["<","<=",">",">="].includes(t.v))return left;at++;const right=add();if(typeof left==="number"&&typeof right==="number")left=t.v==="<"?left<right:t.v==="<="?left<=right:t.v===">"?left>right:left>=right;else if(typeof left==="string"&&typeof right==="string")left=t.v==="<"?left<right:t.v==="<="?left<=right:t.v===">"?left>right:left>=right;else throw new FoldError("Ordering comparison needs two numbers or two texts");}};
  const eq=():JsonValue|undefined=>{let left=rel();for(;;){const t=peek();if(t?.t!=="op"||(t.v!=="=="&&t.v!=="!="))return left;at++;const right=rel();const same=left===right;left=t.v==="=="?same:!same;}};
  const and=():JsonValue|undefined=>{let left=eq();while(op("&&")){const right=eq();left=bool(left,"&&")&&bool(right,"&&");}return left;};
  function or():JsonValue|undefined{let left=and();while(op("||")){const right=and();left=bool(left,"||")||bool(right,"||");}return left;}
  const value=or();if(at<tokens.length)throw new FoldError("Unexpected trailing tokens in arithmetic");
  if(value===undefined)return {ok:false,message:"Arithmetic produced an unset value"};
  if(typeof value==="object"&&value!==null)return {ok:false,message:"Arithmetic must produce a number, text or boolean"};
  return {ok:true,value};
 }catch(error){if(error instanceof FoldError)return {ok:false,message:error.message};throw error;}
}
