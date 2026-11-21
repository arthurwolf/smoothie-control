import {MAX_DEPTH,MAX_JSON} from './abi';
/** Bounded JSON tree; no JavaScript JSON global, DOM or npm runtime is assumed. */
export class Json {
  kind:i32=0; boolean:bool=false; number:f64=0; text:string='';
  array:Array<Json>=new Array<Json>(); object:Map<string,Json>=new Map<string,Json>();
  static nil():Json{return new Json();}
  static bool(value:bool):Json{const out=new Json();out.kind=1;out.boolean=value;return out;}
  static num(value:f64):Json{const out=new Json();out.kind=2;out.number=value;return out;}
  static str(value:string):Json{const out=new Json();out.kind=3;out.text=value;return out;}
  static list(value:Array<Json>):Json{const out=new Json();out.kind=4;out.array=value;return out;}
  static map():Json{const out=new Json();out.kind=5;return out;}
  set(key:string,value:Json):Json{this.object.set(key,value);return this;}
  get(key:string):Json|null{return this.object.has(key)?this.object.get(key):null;}
}
export class Parsed {constructor(public value:Json|null,public status:i32) {}}
class Reader {
 at:i32=0;nodes:i32=0;status:i32=0;
 constructor(public source:string){}
 ws():void{while(this.at<this.source.length){const c=this.source.charCodeAt(this.at);if(c!=32&&c!=9&&c!=10&&c!=13)break;this.at++;}}
 take(c:i32):bool{this.ws();if(this.at<this.source.length&&this.source.charCodeAt(this.at)==c){this.at++;return true;}return false;}
 fail():Json{this.status=-1;return Json.nil();}
 hex():i32{let value:i32=0;for(let n=0;n<4;n++){if(this.at>=this.source.length){this.status=-1;return 0;}const c=this.source.charCodeAt(this.at++);const v=c>=48&&c<=57?c-48:c>=65&&c<=70?c-55:c>=97&&c<=102?c-87:16;if(v>15){this.status=-1;return 0;}value=(value<<4)|v;}return value;}
 string():string{
  if(!this.take(34)){this.status=-1;return '';}
  let out='';while(this.at<this.source.length){let c=this.source.charCodeAt(this.at++);if(c==34)return out;if(c<32){this.status=-1;return '';}
   if(c==92){if(this.at>=this.source.length){this.status=-1;return '';}c=this.source.charCodeAt(this.at++);if(c==117){let cp=this.hex();if(cp>=0xd800&&cp<=0xdbff){if(this.source.charCodeAt(this.at++)!=92||this.source.charCodeAt(this.at++)!=117){this.status=-1;return '';}const low=this.hex();if(low<0xdc00||low>0xdfff){this.status=-1;return '';}out+=String.fromCharCode(cp,low);continue;}if(cp>=0xdc00&&cp<=0xdfff){this.status=-1;return '';}out+=String.fromCharCode(cp);continue;}if(c==98)c=8;else if(c==102)c=12;else if(c==110)c=10;else if(c==114)c=13;else if(c==116)c=9;else if(c!=34&&c!=92&&c!=47){this.status=-1;return '';}}
   out+=String.fromCharCode(c);
  }this.status=-1;return '';
 }
 value(depth:i32):Json{
  this.ws();if(depth><i32>MAX_DEPTH||++this.nodes><i32>MAX_JSON){this.status=-5;return Json.nil();}if(this.at>=this.source.length)return this.fail();const c=this.source.charCodeAt(this.at);
  if(c==34)return Json.str(this.string());
  if(c==123){this.at++;const object=Json.map();if(this.take(125))return object;for(;;){const key=this.string();if(this.status<0||object.object.has(key)||object.object.size>=256||!this.take(58))return this.fail();object.set(key,this.value(depth+1));if(this.status<0)return object;if(this.take(125))return object;if(!this.take(44))return this.fail();}}
  if(c==91){this.at++;const items=new Array<Json>();if(this.take(93))return Json.list(items);for(;;){items.push(this.value(depth+1));if(this.status<0)return Json.list(items);if(this.take(93))return Json.list(items);if(!this.take(44))return this.fail();}}
  if(this.source.substr(this.at,4)=='true'){this.at+=4;return Json.bool(true);}if(this.source.substr(this.at,5)=='false'){this.at+=5;return Json.bool(false);}if(this.source.substr(this.at,4)=='null'){this.at+=4;return Json.nil();}
  const begin=this.at;if(c==45)this.at++;if(this.at>=this.source.length)return this.fail();let digit=this.source.charCodeAt(this.at);
  if(digit==48)this.at++;else{if(digit<49||digit>57)return this.fail();while(this.at<this.source.length){digit=this.source.charCodeAt(this.at);if(digit<48||digit>57)break;this.at++;}}
  if(this.source.charCodeAt(this.at)==46){this.at++;const start=this.at;while(this.at<this.source.length){digit=this.source.charCodeAt(this.at);if(digit<48||digit>57)break;this.at++;}if(start==this.at)return this.fail();}
  digit=this.source.charCodeAt(this.at);if(digit==69||digit==101){this.at++;digit=this.source.charCodeAt(this.at);if(digit==43||digit==45)this.at++;const start=this.at;while(this.at<this.source.length){digit=this.source.charCodeAt(this.at);if(digit<48||digit>57)break;this.at++;}if(start==this.at)return this.fail();}
  const n=F64.parseFloat(this.source.substring(begin,this.at));if(!isFinite(n)||(Math.floor(n)==n&&Math.abs(n)>9007199254740991.0))return this.fail();return Json.num(n);
 }
}
/** Strict UTF-8 validation precedes managed decoding; replacement decoding is never admission. */
export function valid_utf8(ptr:usize,len:u32):bool{
 let at:u32=0;while(at<len){let cp:u32=load<u8>(ptr+at++);if(cp<128)continue;const count:u32=cp>=0xc2&&cp<=0xdf?1:cp>=0xe0&&cp<=0xef?2:cp>=0xf0&&cp<=0xf4?3:0;if(count==0||count>len-at)return false;const minimum:u32=count==1?128:count==2?2048:65536;cp&=count==1?31:count==2?15:7;for(let n:u32=0;n<count;n++){const next:u32=load<u8>(ptr+at++);if((next&192)!=128)return false;cp=(cp<<6)|(next&63);}if(cp<minimum||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;}return true;
}
export function parse_utf8(ptr:usize,len:u32):Parsed{
 const size:u64=<u64>memory.size()<<16;if(ptr==0||len==0||len>MAX_JSON||<u64>ptr>size||<u64>len>size-<u64>ptr||!valid_utf8(ptr,len))return new Parsed(null,-1);
 const reader=new Reader(String.UTF8.decodeUnsafe(ptr,len,false));const value=reader.value(0);reader.ws();if(reader.at!=reader.source.length||reader.status<0)return new Parsed(null,reader.status<0?reader.status:-1);return new Parsed(value,0);
}
function quote(s:string):string{if(<u32>s.length>MAX_JSON)unreachable();let out='"';for(let n=0;n<s.length;n++){const c=s.charCodeAt(n);if(c==34||c==92)out+='\\'+String.fromCharCode(c);else if(c<32)out+='\\u'+c.toString(16).padStart(4,'0');else{if(c>=0xd800&&c<=0xdbff){if(n+1>=s.length)unreachable();const low=s.charCodeAt(++n);if(low<0xdc00||low>0xdfff)unreachable();out+=String.fromCharCode(c,low);}else if(c>=0xdc00&&c<=0xdfff)unreachable();else out+=String.fromCharCode(c);}}return out+'"';}
export function stringify(value:Json,depth:i32=0):string{
 if(depth><i32>MAX_DEPTH)unreachable();let out='';
 if(value.kind==0)return 'null';if(value.kind==1)return value.boolean?'true':'false';if(value.kind==2){if(!isFinite(value.number)||(Math.floor(value.number)==value.number&&Math.abs(value.number)>9007199254740991.0))unreachable();return value.number.toString();}if(value.kind==3)return quote(value.text);
 if(value.kind==4){out='[';for(let n=0;n<value.array.length;n++){if(n)out+=',';out+=stringify(value.array[n],depth+1);if(<u32>out.length>MAX_JSON)unreachable();}return out+']';}
 if(value.kind!=5||value.object.size>256)unreachable();out='{';const keys=value.object.keys();for(let n=0;n<keys.length;n++){if(n)out+=',';out+=quote(keys[n])+':'+stringify(value.object.get(keys[n]),depth+1);if(<u32>out.length>MAX_JSON)unreachable();}return out+'}';
}
