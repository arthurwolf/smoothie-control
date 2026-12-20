import type { InputEvent, Result, ScError } from '@smoothie-control/contracts';
/** One delegated edit path includes IME and paste; content remains plain Unicode text. */
export function bind_composition(input:{surface:HTMLElement;now_ms:()=>number;emit:(event:InputEvent)=>Result<void>;report:(error:ScError)=>void;max_text_bytes:number}):()=>void{
 let composition_target:HTMLInputElement|HTMLTextAreaElement|undefined;let composing=false;let disposed=false;let committed_composition:string|undefined;let composition_initial='';const {surface}=input;
 const base=():{source:'keyboard';timestamp:number;repeat:false}=>({source:'keyboard',timestamp:input.now_ms(),repeat:false});
 const bounded=(text:string):boolean=>{if(new TextEncoder().encode(text).byteLength<=input.max_text_bytes)return true;input.report({code:'text_limit',message:'Text exceeds the configured input limit. Shorten it before committing.',retryable:true});return false;};
 const start=(event:CompositionEvent):void=>{const target=event.target;if(!(target instanceof HTMLInputElement||target instanceof HTMLTextAreaElement))return;composition_target=target;composition_initial=target.value;composing=true;committed_composition=undefined;input.emit({...base(),kind:'composition_start'});};
 const update=(event:CompositionEvent):void=>{if(bounded(event.data))input.emit({...base(),kind:'composition_update',text:event.data});};
 // The focused DOM field owns its displayed value until blur. Mirror the
 // engine's integer-prefix edit there without replacing incomplete decimals.
 const sync_numeric=(target:HTMLInputElement|HTMLTextAreaElement):void=>{
  if(target.type!=='number'||!/^[-]?0[0-9]/.test(target.value))return;
  target.value=target.value.replace(/^(-?)0+(?=[0-9])/,'$1');
 };
 const finish_composition=(target:HTMLInputElement|HTMLTextAreaElement):void=>{
  composing=false;composition_target=undefined;
  if(!bounded(target.value))target.value=new TextEncoder().encode(composition_initial).byteLength<=input.max_text_bytes?composition_initial:'';
  sync_numeric(target);
  committed_composition=target.value;input.emit({...base(),kind:'composition_end',text:target.value,edit_mode:'replace'});
 };
 const end=(event:CompositionEvent):void=>{const target=event.target;if(target instanceof HTMLInputElement||target instanceof HTMLTextAreaElement)finish_composition(target);};
 const edit=(event:Event):void=>{
  if(disposed||composing)return;const target=event.target;if(!(target instanceof HTMLInputElement||target instanceof HTMLTextAreaElement))return;
  if(committed_composition===target.value){committed_composition=undefined;return;}committed_composition=undefined;
  sync_numeric(target);
  if(bounded(target.value))input.emit({...base(),kind:'text',text:target.value,edit_mode:'replace'});
 };
 const paste=(event:ClipboardEvent):void=>{const text=event.clipboardData?.getData('text/plain');if(text!==undefined&&!bounded(text))event.preventDefault();};
 const blur=():void=>{if(composing&&composition_target)finish_composition(composition_target);};
 surface.addEventListener('compositionstart',start);surface.addEventListener('compositionupdate',update);surface.addEventListener('compositionend',end);surface.addEventListener('input',edit);surface.addEventListener('paste',paste);surface.ownerDocument.defaultView?.addEventListener('blur',blur);
 return ()=>{blur();disposed=true;surface.removeEventListener('compositionstart',start);surface.removeEventListener('compositionupdate',update);surface.removeEventListener('compositionend',end);surface.removeEventListener('input',edit);surface.removeEventListener('paste',paste);surface.ownerDocument.defaultView?.removeEventListener('blur',blur);};
}
