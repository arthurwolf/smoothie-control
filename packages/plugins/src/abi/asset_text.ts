import type { Result } from '@smoothie-control/contracts';
import { failure } from './errors';
/** Return a strict UTF-8 prefix and only a genuinely incomplete trailing scalar. */
export function decode_asset_text(bytes:Uint8Array):Result<{text:string;trailing_bytes:number[]}>{
  let position=0;
  while(position<bytes.length){
    const begin=position,lead=bytes[position++];if(lead===undefined)return failure('invalid_encoding','Asset UTF-8 missing lead');if(lead<128)continue;
    const count=lead>=0xc2&&lead<=0xdf?1:lead>=0xe0&&lead<=0xef?2:lead>=0xf0&&lead<=0xf4?3:0;
    if(!count)return failure('invalid_encoding','Asset UTF-8 lead byte');
    const available=Math.min(count,bytes.length-position);
    for(let n=0;n<available;n++){
      const byte=bytes[position+n];if(byte===undefined||(byte&0xc0)!==0x80)return failure('invalid_encoding','Asset UTF-8 continuation');
      if(n===0&&(lead===0xe0&&byte<0xa0||lead===0xed&&byte>=0xa0||lead===0xf0&&byte<0x90||lead===0xf4&&byte>=0x90))return failure('invalid_encoding','Asset UTF-8 scalar range');
    }
    if(available<count)return {ok:true,value:{text:new TextDecoder('utf-8',{fatal:true,ignoreBOM:true}).decode(bytes.subarray(0,begin)),trailing_bytes:Array.from(bytes.subarray(begin))}};
    position+=count;
  }
  return {ok:true,value:{text:new TextDecoder('utf-8',{fatal:true,ignoreBOM:true}).decode(bytes),trailing_bytes:[]}};
}
