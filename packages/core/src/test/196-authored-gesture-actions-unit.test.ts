import {expect,it} from 'bun:test';
import {readFileSync} from 'node:fs';
import {DEFAULT_LIMITS} from '@smoothie-control/contracts';
import {decode_screen} from '../index';
import {Driver,encode,screen} from './runtime_helpers';
it('shares the gesture action catalogue with the authored screen schema',()=>{
 const schema=JSON.parse(readFileSync(new URL('../../../../contracts/schema/screen.schema.json',import.meta.url),'utf8'));
 const action=schema.$defs.action.oneOf.find((entry:{properties:{kind:{const:string}}})=>entry.properties.kind.const==='gesture');
 expect(action?.properties.action.$ref).toBe('#/$defs/gesture_action');
 expect(action?.required).toEqual(['kind','action']);
 expect(action?.additionalProperties).toBe(false);
 const settings=JSON.parse(readFileSync(new URL('../../../../contracts/schema/gesture-settings.schema.json',import.meta.url),'utf8'));
 expect(schema.$defs.gesture_action).toEqual(settings.$defs.action);
},30000);
it('allows an authored contextual button to use the same gesture action dispatcher',()=>{
 const document=encode(JSON.stringify({schema_version:'0.1',id:'context',initial_focus:'home',root:{id:'home',kind:'button',text:'Home',events:{activate:[{kind:'gesture',action:{kind:'home'}}]}}}));
 const driver=new Driver();driver.load(screen('home'),'interface/start.yaml');
 const requested=driver.send({kind:'navigate',target:'custom-context.yaml',mode:'push'}).find(effect=>effect.kind==='read_content');if(!requested||requested.kind!=='read_content')throw Error('Missing read');
 driver.send({kind:'content_loaded',key:requested.key,path:requested.path,bytes:document});
 const effects=driver.send({kind:'input',event:{kind:'activate',timestamp:driver.now+1,source:'button',repeat:false}});
 expect(effects.some(effect=>effect.kind==='read_content'&&effect.path==='interface/start.yaml')).toBe(true);
});
it('rejects invalid gesture parameters in authored actions before rendering',()=>{
 const result=decode_screen(encode(JSON.stringify({schema_version:'0.1',id:'bad',root:{id:'b',kind:'button',events:{activate:[{kind:'gesture',action:{kind:'parent',levels:0}}]}}})),DEFAULT_LIMITS);
 expect(result.ok).toBe(false);
});

it('bounds recursive authored macros with the ordinary action-chain limit',()=>{
 const driver=new Driver({limits:{...DEFAULT_LIMITS,max_actions_per_dispatch:8}});
 driver.load(screen('home',[],{extensions:{'smoothie:gestures':{macros:{loop:[{kind:'gesture',action:{kind:'run_macro',macro_id:'loop'}}]}}}}));
 const result=driver.runtime.dispatch({kind:'gesture_action',action:{kind:'run_macro',macro_id:'loop'},now_ms:driver.now+1});
 expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe('limit_exceeded');
});
