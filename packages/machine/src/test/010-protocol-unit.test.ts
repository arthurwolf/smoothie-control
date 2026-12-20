import {describe, expect, it} from 'bun:test';
import {LineDecoder} from '../protocol/line_decoder';
import {parse_decimal, format_decimal} from '../protocol/numeric_fields';
import {ResponseAssembler} from '../protocol/response_assembler';
import {board_path} from '../board_paths';

/** These inputs catch framing truncation, coercive parsing and premature acknowledgments. */
describe('bounded wire framing', () => {
  it('should retain fragmented UTF-8 and CRLF without aliasing adapter bytes', () => {
    const decoder = new LineDecoder(64, 32);
    const bytes = new Uint8Array([0x63,0x61,0x66,0xc3]);
    expect(decoder.append(bytes).ok).toBe(true); bytes.fill(0);
    expect(decoder.drain(2,64)).toEqual({ok:true,value:[]});
    expect(decoder.append(new Uint8Array([0xa9,13])).ok).toBe(true);
    expect(decoder.drain(2,64)).toEqual({ok:true,value:[]});
    expect(decoder.append(new Uint8Array([10])).ok).toBe(true);
    expect(decoder.drain(2,64)).toEqual({ok:true,value:['café']});
    expect(decoder.buffered()).toBe(false);
  });
  it.each([{bytes:[13,65,10]},{bytes:[0xff,10]},{bytes:[0,10]},{bytes:[127,10]}])('should reject malformed framing %j', ({bytes}) => {
    const decoder = new LineDecoder(32,8); decoder.append(new Uint8Array(bytes));
    expect(decoder.drain(4,32).ok).toBe(false);
  });
  it('should stop at receive, line and per-turn budgets', () => {
    const decoder = new LineDecoder(8,3);
    expect(decoder.append(new TextEncoder().encode('ab\ncd\n')).ok).toBe(true);
    expect(decoder.drain(1,8)).toEqual({ok:true,value:['ab']});
    expect(decoder.drain(1,1)).toEqual({ok:true,value:[]});
    expect(decoder.drain(1,8)).toEqual({ok:true,value:['cd']});
    expect(decoder.append(new Uint8Array(9)).ok).toBe(false);
    decoder.append(new TextEncoder().encode('abcd\n'));
    expect(decoder.drain(4,8).ok).toBe(false);
  });
});
describe('lossless command values', () => {
  it.each(['Infinity','NaN','0x10',' 1','1 ','1e100','1e999','1000000000001',''])('should reject nondecimal or excessive number %j', text => expect(parse_decimal(text).ok).toBe(false));
  it.each([['-.5',-0.5],['1e2',100],['1e-2',0.01]])('should parse supported decimal %s', (text,value) => expect(parse_decimal(text)).toEqual({ok:true,value}));
  it.each([[1.2345675,'1.234568'],[-1.2345675,'-1.234568'],[-0.0000001,'0'],[1000000000,'1000000000']])('should serialize decimal %s without exponents', (value,text) => expect(format_decimal(value)).toEqual({ok:true,value:text}));
  it.each(['../file.nc','/sd/../file.nc','a//b','a\nb','a -x',' café.nc','file;M112','a/./b'])('should reject ambiguous board path %j', text => expect(board_path(text,120,'v2').ok).toBe(false));
  it('should preserve spaces and case while rejecting V1 command splitting', () => {
    expect(board_path('/sd/parts/Tool one.nc',120,'v2')).toEqual({ok:true,value:{relative:'parts/Tool one.nc',absolute:'/sd/parts/Tool one.nc'}});
    expect(board_path('PartG.nc',120,'v1').ok).toBe(false);
  });
});
describe('generation-specific acknowledgment ownership', () => {
  it('should require supported query observation before acknowledging', () => {
    const matcher = new ResponseAssembler('temperature');
    expect(matcher.accept('ok','v2',false).result?.ok).toBe(false);
  });
  it('should distinguish the V1 status terminator from V2 trailing ok', () => {
    expect(new ResponseAssembler('status').accept('<Idle|MPos:0,0,0>','v1',true).terminal).toBe(true);
    const matcher = new ResponseAssembler('status');
    expect(matcher.accept('Idle|MPos:0,0,0','v2',true).terminal).toBe(false);
    expect(matcher.accept('ok','v2',false).result?.ok).toBe(true);
  });
  it('should retain V1 error ownership until its acknowledgment', () => {
    const matcher = new ResponseAssembler('console_command');
    expect(matcher.accept('error: invalid parameter','v1',false).terminal).toBe(false);
    expect(matcher.accept('ok','v1',false).result?.ok).toBe(false);
  });
  it('rejects an acknowledged status query containing only an unsolicited job event', () => {
    for (const event of ['File selected','Suspended','Done printing file','Done printing file.']) {
      const matcher = new ResponseAssembler('status');
      expect(matcher.accept(event,'v2',true).terminal).toBe(false);
      expect(matcher.accept('ok','v2',false).result?.ok).toBe(false);
    }
  });
  it('should not mistake suspend clearing for completed V1 abort', () => {
    const matcher = new ResponseAssembler('abort');
    expect(matcher.accept('Suspend cleared','v1',false).terminal).toBe(false);
    expect(matcher.accept('Not currently playing','v1',false).result?.ok).toBe(true);
  });
  it('should reject a file selection lacking selection evidence', () => expect(new ResponseAssembler('job_select').accept('ok','v2',false).result?.ok).toBe(false));
  it('should retain the parent and byte count of a V2 folder without a trailing ok', () => {
    const matcher = new ResponseAssembler('job_list',1024,8,'ls /sd/Programs');
    for (const line of ['----A 2026/12/17 02:35      6299  Face.nc','   1 File(s),      6299 bytes total'])
      expect(matcher.accept(line,'v2',false).terminal).toBe(false);
    expect(matcher.accept('   0 Dir(s),   202400 bytes free','v2',false).acknowledged).toBe(true);
    expect(matcher.export_listing()).toEqual({ complete:true, entries:[
      {path:'/sd/',kind:'directory',selectable:false},
      {path:'/sd/Programs/Face.nc',kind:'unknown',bytes:'6299',selectable:true}
    ]});
  });
  it('should flag an overflowing listing incomplete rather than truncate to success', () => {
    const matcher = new ResponseAssembler('job_list',1024,1);
    for (const line of ['Begin file list','one.nc','two.nc','End file list']) matcher.accept(line,'v2',false);
    const result = matcher.accept('ok','v2',false).result;
    expect(result?.ok).toBe(true);
    if (result?.ok) expect(result.value).toMatchObject({complete:false});
  });
});
