import {expect,it} from 'bun:test';
import {LineDecoder} from '../protocol/line_decoder';
import {harness,writes,completions} from './harness';

it('should preserve every byte across all two-way splits of a Unicode listing',()=>{
  const bytes=new TextEncoder().encode('Begin file list\r\ncafé.nc\r\nEnd file list\r\nok\r\n');
  for(let split=0;split<=bytes.length;split++){
    const decoder=new LineDecoder(256,64);decoder.append(bytes.slice(0,split));const first=decoder.drain(32,256);expect(first.ok).toBe(true);
    decoder.append(bytes.slice(split));const second=decoder.drain(32,256);expect(second.ok).toBe(true);
    if(first.ok&&second.ok)expect([...first.value,...second.value]).toEqual(['Begin file list','café.nc','End file list','ok']);
  }
});
it('should keep a compound status request owned until both observations arrive',()=>{
  const h=harness();const channel=h.open();expect(writes(h.send(2,{kind:'query',query_kind:'status'}))).toEqual(['$G\n']);
  const modal=h.data(channel,'[GC:G21 G90]\nok\n');expect(completions(modal)).toHaveLength(0);expect(writes(modal)).toEqual(['get status\n']);
  const status=h.data(channel,'Idle|WPos:10,0,0|MPos:20,0,0\nok\n');
  expect(completions(status)).toHaveLength(1);expect(completions(status)[0]?.result).toMatchObject({ok:true,value:{machine_state:'Idle',work:{linear:{value:10,unit:'mm'}},machine:{linear:{value:20,unit:'mm'}}}});
});
it('should list exact names with explicit selectable identity',()=>{
  const h=harness();const channel=h.open();expect(writes(h.send(2,{kind:'job_list'}))).toEqual(['M20\n']);
  const completed=completions(h.data(channel,'Begin file list\npart one.nc\ncafé.nc\nEnd file list\nok\n'))[0];
  expect(completed?.result).toMatchObject({ok:true,value:{complete:true,entries:[{path:'/sd/part one.nc',selectable:true},{path:'/sd/café.nc',selectable:false}]}});
});
it('should report partial refresh fields without erasing successful observations',()=>{
  const h=harness();const channel=h.open();let effects=h.send(2,{kind:'refresh_status'});const seen:string[]=[];
  const replies:Record<string,string>={'$G\n':'[GC:G21]\nok\n','get status\n':'Idle|WPos:1,0,0\nok\n','M114\n':'X:1\nok\n','M105\n':'ok\n','M119\n':'X_min:0\nok\n','G28.6\n':'X:1\nok\n','M27\n':'Not SD printing\nok\n'};
  for(let turn=0;turn<10;turn++){
    const commands=writes(effects);if(!commands.length)break;const command=commands[0];if(!command||!replies[command])throw new Error('unexpected refresh command');seen.push(command);effects=h.data(channel,replies[command]);
  }
  expect(seen).toEqual(['$G\n','get status\n','$G\n','M114\n','M105\n','M119\n','G28.6\n','M27\n']);
  expect(completions(effects)[0]?.result).toMatchObject({ok:true,value:{partial:true,fields:{temperature:{ok:false},status:{ok:true}}}});
});
