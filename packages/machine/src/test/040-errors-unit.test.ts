import {describe,expect,it} from 'bun:test';
import {config,harness,writes,completions,request} from './harness';
import {create_machine_service} from '../service';

describe('bounded public error paths',()=>{
  it.each([{accepted:1,delivery:'partially_sent' as const},{accepted:0,delivery:'not_sent' as const}])('should retire incomplete write receipt %j',({accepted,delivery})=>{
    const h=harness();h.open();const sent=h.send(2,{kind:'query',query_kind:'temperature'});const wire=sent.find(effect=>effect.kind==='write_bytes');if(!wire||wire.kind!=='write_bytes')throw new Error('no wire');
    const effects=h.dispatch({kind:'transport_write_completed',key:wire.key,accepted_bytes:accepted,delivery_state:delivery,now_ms:2});
    expect(effects.some(effect=>effect.kind==='close_transport')).toBe(true);expect(writes(effects)).toEqual([]);
    expect(completions(effects)[0]?.delivery_state).toBe(delivery);
    expect(completions(effects)[0]?.result).toMatchObject({ok:false,error:{code:delivery==='not_sent'?'transport_error':'outcome_unknown'}});
  });
  it('should distinguish write-receipt timeout from acknowledged delivery',()=>{
    const h=harness();h.open();h.send(2,{kind:'query',query_kind:'temperature'});
    const effects=h.dispatch({kind:'tick',now_ms:51});expect(completions(effects)[0]?.delivery_state).toBe('outcome_unknown');expect(effects.some(effect=>effect.kind==='close_transport')).toBe(true);
  });
  it('should keep snapshots detached across later turns',()=>{
    const h=harness();const channel=h.open();h.send(2,{kind:'query',query_kind:'temperature'});
    const first=h.data(channel,'T:20 /0\nok\n').find(effect=>effect.kind==='snapshot_changed');
    h.send(3,{kind:'query',query_kind:'temperature'});h.data(channel,'T:30 /0\nok\n');
    expect(first).toMatchObject({snapshot:{temperatures:{T:{value:20}}}});
  });
  it('should reject backward time atomically while leaving current query usable',()=>{
    const h=harness();const channel=h.open();h.send(2,{kind:'query',query_kind:'temperature'},10);
    expect(h.service.dispatch({kind:'tick',now_ms:9})).toMatchObject({ok:false,error:{code:'invalid_time'}});
    expect(completions(h.data(channel,'T:20 /0\nok\n',10))[0]?.result.ok).toBe(true);
  });
  it('should terminate every admitted parent once on shutdown',()=>{
    const h=harness();h.open();h.send(2,{kind:'query',query_kind:'temperature'});h.send(3,{kind:'query',query_kind:'endstops'});
    const effects=h.dispatch({kind:'shutdown',now_ms:2});expect(completions(effects).map(effect=>effect.key.request_id).sort()).toEqual([2,3]);
    expect(effects.some(effect=>effect.kind==='close_transport')).toBe(true);expect(writes(effects)).toEqual([]);
  });
  it('should never publish configured wire capabilities for an unknown generation',()=>{
    const base=config();const result=create_machine_service({...base,profile:{...base.profile,firmware_generation:'unknown'}});expect(result.ok).toBe(true);
    if(!result.ok)throw new Error('factory');const effects=result.value.dispatch({kind:'request',request:request(1,{kind:'query',query_kind:'capabilities'}),now_ms:1});
    expect(effects.ok).toBe(true);if(effects.ok)expect(completions(effects.value)[0]?.result).toMatchObject({ok:true,value:{protocol_capabilities:{jog:false,home:false,stop:false}}});
  });
  it('should coalesce polling and avoid accumulating work while a reply is outstanding',()=>{
    const base=config();const h=harness({...base,telemetry_policy:{...base.telemetry_policy,poll_interval_ms:10}});h.open();
    expect(writes(h.dispatch({kind:'tick',now_ms:11}))).toEqual(['$G\n']);
    expect(writes(h.dispatch({kind:'tick',now_ms:21}))).toEqual([]);
    expect(writes(h.dispatch({kind:'tick',now_ms:31}))).toEqual([]);
  });
});

it('should cancel a pending disconnect parent while allowing transport closure to finish',()=>{
  const h=harness();const channel=h.open();h.send(2,{kind:'disconnect'});
  const effects=h.dispatch({kind:'cancel_request',key:{session_id:1,request_id:2},now_ms:2});
  expect(completions(effects)).toHaveLength(1);
  expect(completions(effects)[0]?.result).toMatchObject({ok:false,error:{code:'canceled'}});
  const closed=h.dispatch({kind:'transport_closed',key:channel,now_ms:3});
  expect(completions(closed)).toHaveLength(0);
  expect(closed.find(effect=>effect.kind==='snapshot_changed')).toMatchObject({snapshot:{connection_state:'disconnected'}});
});
