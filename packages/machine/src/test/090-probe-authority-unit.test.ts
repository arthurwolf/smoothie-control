// External
import { expect, it } from 'bun:test';

// Ours
import { validate_request } from '../request_policy';
import { request } from './harness';

for (const target of ['review','start','discard','apply','reconcile'] as const) {
    it('should require the matching panel control when requesting probe '+target,()=>{
        const selection = {session:1,run:target==='review'?0:1,routine:'z_plate',values:{},options:{}};
        const action = request(1,{kind:'probe_cycle',target,selection});
        const origin = {service:'core' as const,session_id:1,screen_instance_id:1,node_id:'probe_'+target};
        expect(validate_request({...action,origin}).ok).toBe(true);
        expect(validate_request({...action,origin:{...origin,node_id:'probe_stop'}}).ok).toBe(false);
        expect(validate_request({...action,origin:{...origin,plugin_id:'foreign'}}).ok).toBe(false);
    });
}
