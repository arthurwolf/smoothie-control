/** Portable fixed decimal formatter: round magnitude half up, suppress negative zero. */
export function format_number(value:number,precision:number,trim=false):string|undefined{
 const factor=10**precision;if(!Number.isFinite(value)||!Number.isInteger(precision)||precision<0||precision>6||Math.abs(value)*factor>9007199254740990)return undefined;
 const scaled=Math.floor(Math.abs(value)*factor+0.5);let digits=scaled.toString().padStart(precision+1,"0");
 if(precision)digits=digits.slice(0,-precision)+"."+digits.slice(-precision);if(trim&&precision)digits=digits.replace(/0+$/u,"").replace(/\.$/u,"");
 return (value<0&&scaled!==0?"-":"")+digits;
}
export function scalar_text(value:unknown):string|undefined{if(typeof value==="string")return value;if(value===null)return "null";if(typeof value==="boolean")return value?"true":"false";if(typeof value==="number")return format_number(value,6,true);return undefined;}
