/** One owner for visibility, resume ticks and unload outcome uncertainty. */
export function bind_visibility(input:{document:Document;window:Window;changed:(visible:boolean)=>void;unloading:()=>void;tick:()=>void;tick_ms:number}):()=>void{
 let disposed=false;let timer:number|undefined;
 const arm=():void=>{if(disposed)return;timer=input.window.setTimeout(()=>{timer=undefined;input.tick();arm();},input.document.hidden?Math.max(1000,input.tick_ms):input.tick_ms);};
 const change=():void=>{input.changed(!input.document.hidden);input.tick();if(timer!==undefined)input.window.clearTimeout(timer);arm();};
 const unload=():void=>{input.unloading();};input.document.addEventListener('visibilitychange',change);input.window.addEventListener('pagehide',unload);arm();
 return ()=>{disposed=true;if(timer!==undefined)input.window.clearTimeout(timer);input.document.removeEventListener('visibilitychange',change);input.window.removeEventListener('pagehide',unload);};
}
