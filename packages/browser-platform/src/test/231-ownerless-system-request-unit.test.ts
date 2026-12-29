import { expect, it } from 'bun:test';
import type { CoreEffect } from '@smoothie-control/contracts';
import { is_ownerless_system_request, is_screen_unlock } from '../composition/system_machine_request';

it('retains the live alarm overlay identity when an interrupted review owns the screen',()=>{
 const active={session_id:2,screen_instance_id:5};
 const effect:Extract<CoreEffect,{kind:'machine_request'}>={kind:'machine_request',key:{session_id:2,request_id:4},
  intent:{kind:'unlock'},direct_activation:true,origin:{...active,service:'core',node_id:'~alarm.unlock'}};
 expect(is_screen_unlock(effect,active)).toBe(true);
 expect(is_ownerless_system_request(effect,2)).toBe(false);
 expect(is_screen_unlock(effect,{...active,screen_instance_id:6})).toBe(false);
 expect(is_screen_unlock({...effect,origin:{...effect.origin,node_id:'probe_start'}},active)).toBe(false);
 const {direct_activation:_,...indirect}=effect;
 expect(is_screen_unlock(indirect,active)).toBe(false);
});

it('accepts only exact ownerless runtime controls from the live session', () => {
 const request = (node_id: string, kind: string, direct_activation: boolean) => ({ kind:'machine_request', key:{session_id:1,request_id:4}, origin:{service:'core',session_id:1,node_id}, intent:{kind}, ...(direct_activation ? {direct_activation:true} : {}) } as Extract<CoreEffect,{kind:'machine_request'}>);
 for (const [node,kind,direct] of [['~alarm.unlock','unlock',true],['~alarm.home','unlock',true],['~alarm.reconnect','connect',true],['~home.axis','home',true],['~alarm.refresh','refresh_status',false]] as const) expect(is_ownerless_system_request(request(node,kind,direct),1)).toBe(true);
 expect(is_ownerless_system_request(request('~alarm.unlock','unlock',false),1)).toBe(false);
 expect(is_ownerless_system_request(request('~alarm.unlock','home',true),1)).toBe(false);
 expect(is_ownerless_system_request(request('~alarm.unlock','unlock',true),2)).toBe(false);
 expect(is_ownerless_system_request({...request('~alarm.unlock','unlock',true),origin:{service:'core',session_id:1,node_id:'~alarm.unlock',plugin_id:'bad'}},1)).toBe(false);
});
