import {expect,it} from 'bun:test';
import {capability_inventory} from '../platform/capability_inventory';

it('respects the browser reduced-motion preference without requiring the media API',()=>{
 const environment={fetch,origin:'https://motion-test.invalid',secure_context:true,create_websocket:()=>{throw Error('No network in this test');}};
 const inventory=(matches?:boolean)=>capability_inventory({window:{navigator:{},...(matches===undefined?{}:{matchMedia:(query:string)=>{expect(query).toBe('(prefers-reduced-motion: reduce)');return {matches};}})} as unknown as Window,environment,directory_picker_available:false,audio_available:false});
 expect(inventory(true).motion).toBe(false);
 expect(inventory(false).motion).toBe(true);
 expect(inventory().motion).toBe(true);
});
