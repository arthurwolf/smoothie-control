// External
import {describe,expect,it} from 'bun:test';
// Ours
import {Driver,config,frame} from './runtime_helpers.ts';
const NOZZLE='input-cfe63d95b580ee4b';
describe('unfinished edit across a viewport change',()=>{
 it('keeps the typed draft in the frame after the display shape changes and back',async()=>{
  const text=await Bun.file(new URL('../../../../demos/3d-printer/temperature.yaml',import.meta.url)).text();
  const square={...config().viewport,width:360,height:360,shape:'rect' as const};
  const d=new Driver({viewport:square});
  const started=d.send({kind:'start',interface_id:'fixture-revision',entry_screen:'temperature.yaml'});
  const read=started.find(e=>e.kind==='read_content');if(!read||read.kind!=='read_content')throw new Error('Expected content read');
  frame(d.send({kind:'content_loaded',key:read.key,path:read.path,bytes:new TextEncoder().encode(text)} as never));
  const base={source:'keyboard' as const,timestamp:1,repeat:false as const};
  d.send({kind:'input',event:{...base,source:'platform',kind:'focus',node_id:NOZZLE}} as never);
  const typed=frame(d.send({kind:'input',event:{...base,kind:'text',text:'219',edit_mode:'replace'}} as never));
  expect(typed.nodes.find(n=>n.id===NOZZLE)?.text).toBe('219');
  const round=frame(d.send({kind:'viewport_changed',viewport:{...square,shape:'round'}}));
  expect(round.nodes.find(n=>n.id===NOZZLE)?.text).toBe('219');
  const back=frame(d.send({kind:'viewport_changed',viewport:square}));
  expect(back.nodes.find(n=>n.id===NOZZLE)?.text).toBe('219');
 });
});
