import {expect,it} from 'bun:test';
import {validate_favorite_configuration} from '../input/favorites';
import {COMPONENT_REGISTRY} from '@smoothie-control/contracts';
import {Driver,frame,screen} from './runtime_helpers';
it('accepts bounded stable favorites and rejects ambiguous identifiers, unsafe paths and executable payloads',()=>{
 const entry={id:'prepare',label:'Prepare printer',action:{kind:'open_screen',path:'prepare.yaml'}};
 expect(validate_favorite_configuration({version:1,entries:[entry,{id:'park',label:'Park',action:{kind:'run_macro',macro_id:'park'}}]})).toBe(true);
 for(const value of [{version:2,entries:[]},{version:1,entries:[entry,entry]},{version:1,entries:[{...entry,id:'../x'}]},{version:1,entries:[{...entry,label:''}]},{version:1,entries:[{...entry,label:'é'.repeat(65)}]},{version:1,entries:[{...entry,action:{kind:'open_screen',path:'../unsafe.yaml'}}]},{version:1,entries:[{...entry,action:{kind:'home'}}]},{version:1,entries:[{...entry,extra:'ignored'}]},{version:1,entries:Array.from({length:33},(_,index)=>({...entry,id:`entry-${index}`}))}])expect(validate_favorite_configuration(value)).toBe(false);
 expect(validate_favorite_configuration({version:1,entries:[]})).toBe(true);
});
it('projects saved favorites into the authored template and runs only an explicitly activated shortcut',async()=>{
 const driver=new Driver({registry:COMPONENT_REGISTRY});driver.load(screen('origin'));
 const effects=driver.send({kind:'gesture_action',action:{kind:'favorites'},favorites:{version:1,entries:[{id:'prepare',label:'Preparation',action:{kind:'open_screen',path:'prepare.yaml'}}]}});
 const read=effects.find(effect=>effect.kind==='read_content');if(!read||read.kind!=='read_content')throw Error('No favorites read');
 const bytes=new Uint8Array(await Bun.file(new URL('../../../../examples/shared-screens/gestures-v1/favorites.yaml',import.meta.url)).arrayBuffer());
 const opened=driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes});const list=frame(opened).nodes.find(node=>node.kind==='list');if(!list)throw Error('No favorites list');
 expect(list.list_items).toEqual([{key:'prepare',text:'Preparation',value:{kind:'open_screen',path:'prepare.yaml'}}]);expect(opened.some(effect=>effect.kind==='machine_request'||effect.kind==='read_content')).toBe(false);
 driver.send({kind:'input',event:{kind:'focus',node_id:list.id,source:'button',timestamp:driver.now+1,repeat:false}});
 const activated=driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}});
 expect(activated.find(effect=>effect.kind==='read_content')?.path).toBe('prepare.yaml');expect(activated.some(effect=>effect.kind==='machine_request')).toBe(false);
});
