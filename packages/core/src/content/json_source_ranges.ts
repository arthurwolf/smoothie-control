/** Character ranges for already validated JSON-form YAML. No serialization means unrelated source stays byte-identical. */
export interface JsonSourceRange {start:number;end:number}
export function json_source_ranges(text:string):Map<string,JsonSourceRange>|undefined{
 const offset=text.charCodeAt(0)===0xfeff?1:0;
 try{JSON.parse(text.slice(offset));}catch{return undefined;}
 const ranges=new Map<string,JsonSourceRange>();let cursor=offset;
 const whitespace=():void=>{while(/\s/u.test(text[cursor]??'')&&cursor<text.length)cursor++;};
 const string=():string=>{const start=cursor++;while(cursor<text.length){const character=text[cursor++];if(character==='\\'){cursor++;continue;}if(character==='"')break;}return JSON.parse(text.slice(start,cursor)) as string;};
 const visit=(pointer:string):void=>{
  whitespace();const start=cursor,character=text[cursor];
  if(character==='{'){
   cursor++;whitespace();
   while(text[cursor]!=='}'){
    const key=string();whitespace();cursor++;visit(`${pointer}/${key.replaceAll('~','~0').replaceAll('/','~1')}`);whitespace();
    if(text[cursor]!==',')break;cursor++;whitespace();
   }
   cursor++;
  }else if(character==='['){
   cursor++;whitespace();let index=0;
   while(text[cursor]!==']'){visit(`${pointer}/${index++}`);whitespace();if(text[cursor]!==',')break;cursor++;whitespace();}cursor++;
  }else if(character==='"'){string();}
  else{while(cursor<text.length&&!/[\s,}\]]/u.test(text[cursor]!))cursor++;}
  ranges.set(pointer,{start,end:cursor});
 };
 visit('');return ranges;
}
