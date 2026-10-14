import type { Result } from '@smoothie-control/contracts';
import { failure, success } from '../result';
interface Waiter {readonly signal:AbortSignal;readonly abort:()=>void;readonly resolve:(result:Result<()=>void>)=>void;}
/** Bound simultaneous file buffers separately from the coordinator's inventory length. */
export class ReadGate {
 private active=0;private queue:Waiter[]=[];private closed=false;
 constructor(private readonly concurrency=4,private readonly max_pending=4096){}
 enter(signal:AbortSignal):Promise<Result<()=>void>>{
  if(this.closed||signal.aborted)return Promise.resolve(failure('cancelled','Package read ownership retired.'));
  if(this.active<this.concurrency){this.active++;return Promise.resolve(success(this.release()));}
  if(this.queue.length>=this.max_pending)return Promise.resolve(failure('read_queue_limit','Too many queued package reads.'));
  return new Promise(resolve=>{const abort=():void=>{const index=this.queue.findIndex(waiter=>waiter.resolve===resolve);if(index>=0)this.queue.splice(index,1);resolve(failure('cancelled','Queued package read retired.'));};this.queue.push({signal,abort,resolve});signal.addEventListener('abort',abort,{once:true});});
 }
 private release():()=>void{let released=false;return ()=>{if(released)return;released=true;this.active--;while(this.queue.length){const next=this.queue.shift();if(!next)return;next.signal.removeEventListener('abort',next.abort);if(this.closed||next.signal.aborted){next.resolve(failure('cancelled','Queued package read retired.'));continue;}this.active++;next.resolve(success(this.release()));return;}};}
 dispose():void{this.closed=true;for(const waiter of this.queue){waiter.signal.removeEventListener('abort',waiter.abort);waiter.resolve(failure('cancelled','Package reader closed.'));}this.queue=[];}
}
