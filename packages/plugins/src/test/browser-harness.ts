/** Headless browser qualification only: synthetic guests, no product screens or hardware. */
import { BrowserWorkerEngine } from '../browser/worker_host';
import { DEFAULT_BUDGETS } from '../limits';
import type { PluginEvent } from '../../../contracts/src/index';
import { fixture_module } from './fixture-module';
export async function qualify_browser(worker_url: string): Promise<{ passed: number; cases: string[] }> {
  const cases: string[] = [];
  for (const scenario of ['lifecycle', 'trap', 'loop'] as const) {
    const queued: PluginEvent[] = []; let receive: ((event: PluginEvent) => void) | undefined;
    const next = (): Promise<PluginEvent> => queued.length ? Promise.resolve(queued.shift()!) : new Promise(resolve => { receive = resolve; });
    const engine = new BrowserWorkerEngine({ worker_url: new URL(worker_url, location.href), now_ms: () => performance.now(), enqueue: event => { if (receive) { const callback = receive; receive = undefined; callback(event); } else queued.push(event); } });
    const require = (condition: boolean, message: string): void => { if (!condition) throw new Error(`${scenario}: ${message}`); };
    try {
      require(engine.load({ session_id: 1, key: { session_id: 1, request_id: 1 }, bytes: fixture_module({ trap_init: scenario === 'trap', loop_init: scenario === 'loop' }), limits: { ...DEFAULT_BUDGETS, deadline_ms: 2000 }, grants: { declared: [], host: [], user: [], machine: [], active: true, revision: 1 }, delivery_mode: 'push' }).ok, 'load admission');
      require((await next()).kind === 'execution_finished', 'engine readiness');
      require(engine.call({ session_id: 1, key: { session_id: 1, request_id: 2 }, method: 'sc_init', envelope: {} }).ok, 'init scheduling');
      const initialized = await next();
      require(initialized.kind === (scenario === 'trap' ? 'execution_trapped' : scenario === 'loop' ? 'deadline_expired' : 'execution_finished'), 'init outcome');
      if (scenario === 'lifecycle') {
        require(engine.call({ session_id: 1, key: { session_id: 1, request_id: 3 }, method: 'sc_shutdown' }).ok, 'shutdown scheduling');
        require((await next()).kind === 'execution_finished', 'shutdown outcome');
      }
      cases.push(scenario);
    } finally { engine.dispose(); }
  }
  return { passed: cases.length, cases };
}
/** Exercise the actual Worker import/export bridge with all four compiled SDK guests. */
export async function qualify_sdk_guests(worker_url:string,directory:string):Promise<{passed:number;cases:string[]}> {
  const cases:string[]=[];
  const capabilities=['scene','navigation','dialogs','state','assets','sound','machine.observe'];
  for(const language of ['c','cpp','assemblyscript','rust'])for(const delivery_mode of ['push','pull'] as const){
    const label=`${language}/${delivery_mode}`,response=await fetch(`${directory}/${language}.wasm`);
    if(!response.ok)throw new Error(`${label}: compiled fixture unavailable`);
    const queued:PluginEvent[]=[];let receive:((event:PluginEvent)=>void)|undefined;
    const next=():Promise<PluginEvent>=>queued.length?Promise.resolve(queued.shift()!):new Promise(resolve=>{receive=resolve;});
    const engine=new BrowserWorkerEngine({worker_url:new URL(worker_url,location.href),now_ms:()=>performance.now(),enqueue:event=>{if(receive){const callback=receive;receive=undefined;callback(event);}else queued.push(event);}});
    const require=(condition:boolean,message:string):void=>{if(!condition)throw new Error(`${label}: ${message}`);};
    let request_id=1;
    try{
      require(engine.load({session_id:1,key:{session_id:1,request_id:request_id++},bytes:new Uint8Array(await response.arrayBuffer()),limits:{...DEFAULT_BUDGETS,deadline_ms:5000},grants:{declared:capabilities,host:capabilities,user:capabilities,machine:capabilities,active:true,revision:1},delivery_mode}).ok,'load admission');
      const loaded=await next();require(loaded.kind==='execution_finished'&&loaded.result.ok,`readiness ${JSON.stringify(loaded)}`);
      require(engine.call({session_id:1,key:{session_id:1,request_id:request_id++},method:'sc_init',envelope:{abi_version:1,instance_id:1,session_id:1,package_revision:'fixture',locale:null,theme_id:null,viewport:null,entry:'test',payload:null,capabilities,limits:{...DEFAULT_BUDGETS},delivery_mode}}).ok,'initialization admission');
      const accepted:number[]=[];
      for(;;){
        const event=await next();
        if(event.kind==='guest_request'){require(event.request.request_id===accepted.length+1,'host assigned request identity');accepted.push(event.request.request_id);continue;}
        require(event.kind==='execution_finished'&&event.result.ok,`initialization ${JSON.stringify(event)}`);break;
      }
      require(accepted.length===10,'all ten operations accepted');
      for(const id of accepted){
        require(engine.call({session_id:1,key:{session_id:1,request_id:request_id++},method:'sc_on_event',envelope:{abi_version:1,request_id:id,ok:true,result:{text:'€ 🛠'}}}).ok,'terminal admission');
        const event=await next();require(event.kind==='execution_finished'&&event.result.ok,`terminal ${id}: ${JSON.stringify(event)}`);
      }
      require(engine.call({session_id:1,key:{session_id:1,request_id:request_id++},method:'sc_shutdown'}).ok,'shutdown admission');
      const stopped=await next();require(stopped.kind==='execution_finished'&&stopped.result.ok,`shutdown ${JSON.stringify(stopped)}`);cases.push(label);
    }finally{engine.dispose();}
  }
  return {passed:cases.length,cases};
}
Object.assign(globalThis, { qualify_browser, qualify_sdk_guests });
