import { expect, it } from 'bun:test';
import type { CoreEffect } from '@smoothie-control/contracts';
import { is_ownerless_system_request } from '../composition/system_machine_request';

it('accepts only exact ownerless runtime controls from the live session', () => {
 const request = (node_id: string, kind: string, direct_activation: boolean) => ({ kind:'machine_request', key:{session_id:1,request_id:4}, origin:{service:'core',session_id:1,node_id}, intent:{kind}, ...(direct_activation ? {direct_activation:true} : {}) } as Extract<CoreEffect,{kind:'machine_request'}>);
 for (const [node,kind,direct] of [['~alarm.unlock','unlock',true],['~alarm.home','unlock',true],['~alarm.reconnect','connect',true],['~home.axis','home',true],['~alarm.refresh','refresh_status',false]] as const) expect(is_ownerless_system_request(request(node,kind,direct),1)).toBe(true);
 expect(is_ownerless_system_request(request('~alarm.unlock','unlock',false),1)).toBe(false);
 expect(is_ownerless_system_request(request('~alarm.unlock','home',true),1)).toBe(false);
 expect(is_ownerless_system_request(request('~alarm.unlock','unlock',true),2)).toBe(false);
 expect(is_ownerless_system_request({...request('~alarm.unlock','unlock',true),origin:{service:'core',session_id:1,node_id:'~alarm.unlock',plugin_id:'bad'}},1)).toBe(false);
});
