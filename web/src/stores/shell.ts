import { defineStore } from 'pinia';
import { computed, shallowRef, ref } from 'vue';
import type { HostSnapshot, BrowserApplication } from '@smoothie-control/browser-platform';
import type { Result } from '@smoothie-control/contracts';
/** Presentation state contains immutable service snapshots and visible operation feedback. */
export const use_shell=defineStore('shell',()=>{
 const snapshot=shallowRef<HostSnapshot>();const error=ref<string>();const message=ref<string>();const busy=ref(0);const application=shallowRef<BrowserApplication>();let unsubscribe:(()=>void)|undefined;const flushers=new Set<()=>Promise<void>>();
 const ignored_error=shallowRef<unknown>();
 const current_error=computed(()=>snapshot.value?.error===ignored_error.value?undefined:snapshot.value?.error);
 function attach(value:BrowserApplication):void{unsubscribe?.();application.value=value;unsubscribe=value.subscribe(next=>snapshot.value=next);}
 async function perform<T>(operation:()=>Promise<Result<T>>,success_message?:string):Promise<Result<T>|undefined>{busy.value++;error.value=undefined;try{const result=await operation();if(!result.ok)error.value=result.error.message;else if(success_message)message.value=success_message;return result;}catch{error.value='The browser operation failed. Open diagnostics and retry explicitly.';return undefined;}finally{busy.value--;}}
 const storage_blocked=ref(false);
 let storage_block_generation=0;
 function mark_storage_blocked():void{
  storage_block_generation++;
  storage_blocked.value=true;
 }
 async function recover_storage(options?:Parameters<BrowserApplication['recover_storage']>[0]):Promise<void>{
  const owner=application.value;
  if(!owner)return;
  const generation=storage_block_generation;
  const result=await perform(()=>owner.recover_storage(options));
  if(result?.ok&&owner===application.value&&generation===storage_block_generation)storage_blocked.value=false;
 }
 function register_flush(flush:()=>Promise<void>):()=>void{flushers.add(flush);return ()=>flushers.delete(flush);}
 async function flush_preferences():Promise<void>{await Promise.allSettled([...flushers].map(flush=>flush()));}
 function detach():void{unsubscribe?.();unsubscribe=undefined;application.value=undefined;}
 return {snapshot,error,current_error,ignored_error,message,busy,application,storage_blocked,mark_storage_blocked,recover_storage,attach,perform,detach,register_flush,flush_preferences};
});
