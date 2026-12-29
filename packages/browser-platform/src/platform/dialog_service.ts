import type { RenderFrame, DialogDefinition, JsonValue, RequestKey, Result } from '@smoothie-control/contracts';
import { success, failure } from '../result';
import { key_id } from '../composition/session_registry';
import { EntryOverlay } from '../input/entry_screen';
import { EntryModel, default_entry_config } from '../input/entry_model';
interface ActiveDialog {readonly key:RequestKey;readonly dialog:DialogDefinition;readonly resolve:(result:Result<JsonValue>)=>void;readonly element:HTMLDialogElement;readonly cleanup:()=>void;}
/** Accessible host modal. Choices retain origin keys and cannot grant machine authority. */
export class DialogService {
 private active=new Map<string,ActiveDialog>();private disposed=false;private suspended=false;
 constructor(private readonly document:Document,private readonly max_dialogs=8,private readonly viewport?:()=>RenderFrame["viewport"]){}
 show(key:RequestKey,definition:DialogDefinition):Promise<Result<JsonValue>>{
  if(this.disposed)return Promise.resolve(failure('disposed','Dialogs are closed.',false));
  if(this.active.size>=this.max_dialogs||this.active.has(key_id(key)))return Promise.resolve(failure('dialog_limit','Too many dialogs are open.'));
  const element=this.document.createElement('dialog');const text=this.document.createElement('p');text.textContent=definition.text;text.id='dialog-'+key_id(key).replace(':','-');element.setAttribute('aria-labelledby',text.id);element.className='runtime-dialog';element.append(text);
  const reading_dialog=!definition.input&&definition.choices.length===1;
  if(reading_dialog)element.classList.add('runtime-reading-dialog');
  const previous=this.document.activeElement;let input:HTMLInputElement|undefined;
  if(definition.input){input=this.document.createElement('input');input.type=definition.input.kind==='number'?'number':'text';if(definition.input.kind==='number'){input.required=true;input.step='any';}input.setAttribute('aria-label',definition.text);if(definition.input.max_length!==undefined)input.maxLength=definition.input.max_length;if(definition.input.min!==undefined)input.min=String(definition.input.min);if(definition.input.max!==undefined)input.max=String(definition.input.max);element.append(input);}
  // The keyboard edits a draft. Only a dialog choice resolves the caller's request.
  let dismiss: (()=>void) | undefined;
  if(input && input.type==='text' && this.viewport){
   const field=input;
   field.inputMode='none';
   field.addEventListener('click',()=>{
    const viewport=this.viewport?.();
    if(!viewport || dismiss)return;
    const {width,height,shape}=viewport;
    const model=new EntryModel(default_entry_config({initial:field.value,title:definition.text,max_length:definition.input?.max_length??4096}));
    const host=this.document.createElement('div');
    const window=this.document.defaultView;
    const scale=window?Math.min(1,window.innerWidth*.94/width,window.innerHeight*.9/height):1;
    Object.assign(host.style,{position:'relative',width:width+'px',height:height+'px',margin:'0',zoom:String(scale)});
    Object.assign(element.style,{padding:'0',maxWidth:'none',maxHeight:'none'});
    const original=Array.from(element.children) as HTMLElement[];
    original.forEach(node=>node.hidden=true);
    element.append(host);
    const overlay=new EntryOverlay(host,{
     title:definition.text,description:undefined,
     view:()=>model.layout(width,height,shape==='round',Date.now()),
     pick:index=>{
      model.apply({op:'pick',index});
      if(model.outcome==='editing'){overlay.render();return;}
      if(model.outcome==='committed')field.value=model.draft;
      dismiss?.();
     },
    },()=>({viewport}));
    dismiss=()=>{
     dismiss=undefined;
     overlay.dispose();
     host.remove();
     element.style.padding=element.style.maxWidth=element.style.maxHeight='';
     original.forEach(node=>node.hidden=false);
     field.focus();
    };
    overlay.render();
    host.tabIndex=-1;
    host.focus();
   });
  }
  return new Promise(resolve=>{
   let completed=false;const finish=(result:Result<JsonValue>):void=>{if(completed)return;completed=true;dismiss?.();this.active.delete(key_id(key));element.removeEventListener('cancel',cancel);element.removeEventListener('keydown',trap);try{element.close();}catch{}element.remove();try{if(previous instanceof HTMLElement&&previous.isConnected)previous.focus({preventScroll:true});}finally{resolve(result);}};
   const cancel=(event:Event):void=>{event.preventDefault();if(dismiss){dismiss();return;}if(definition.cancelable)finish(success(null));};
   const trap=(event:KeyboardEvent):void=>{if(event.key!=='Tab')return;if(dismiss){event.preventDefault();return;}const focusable=[...element.querySelectorAll<HTMLElement>('p[tabindex="0"],button,input')].filter(node=>!node.hasAttribute('disabled'));const first=focusable[0],last=focusable.at(-1);if(event.shiftKey&&this.document.activeElement===first){event.preventDefault();last?.focus();}else if(!event.shiftKey&&this.document.activeElement===last){event.preventDefault();first?.focus();}};
   for(const choice of definition.choices){const button=this.document.createElement('button');button.type='button';button.textContent=choice.label;button.addEventListener('click',()=>{if(input&&!input.reportValidity())return;const value:JsonValue=definition.input?.kind==='number'?Number(input?.value):input?.value??null;if(typeof value==='number'&&!Number.isFinite(value))return;finish(success({choice:choice.id,value}));});element.append(button);}
   this.active.set(key_id(key),{key,dialog:definition,resolve:finish,element,cleanup:()=>finish(failure('cancelled','Dialog owner retired.'))});element.addEventListener('cancel',cancel);element.addEventListener('keydown',trap);this.document.body.append(element);
   try{
    if(!this.suspended)element.showModal();
    if(this.suspended) return;
    if(reading_dialog&&text.scrollHeight>text.clientHeight){
     text.tabIndex=0;
     text.focus({preventScroll:true});
     text.scrollTop=0;
    }else (input??element.querySelector('button'))?.focus();
   }catch{finish(failure('dialog_unavailable','This browser cannot open a modal dialog.'));}
  });
 }
 set_suspended(suspended:boolean):void{
  if(this.suspended===suspended)return;this.suspended=suspended;
  for(const active of this.active.values()){
   if(suspended){if(active.element.open)active.element.close();}
   else if(!active.element.open){try{active.element.showModal();}catch{active.cleanup();}}
  }
 }
 cancel(key:RequestKey):void{this.active.get(key_id(key))?.cleanup();}
 cancel_ids(ids:readonly string[]):void{for(const active of [...this.active.values()])if(ids.includes(active.dialog.id))active.cleanup();}
 dispose():void{this.disposed=true;let first_error:unknown;for(const active of [...this.active.values()]){try{active.cleanup();}catch(error){first_error??=error;}}if(first_error)throw first_error;}
}
