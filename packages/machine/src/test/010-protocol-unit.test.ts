import {describe, expect, it} from 'bun:test';
import {LineDecoder} from '../protocol/line_decoder';
import {parse_decimal, format_decimal} from '../protocol/numeric_fields';
import {ResponseAssembler} from '../protocol/response_assembler';
import {board_path} from '../board_paths';

describe('controller installation marker', () => {
  const identifier = '626f1b82d25d354c2080f7ca681e0855';
  const marker = 'sc-installation-v1:' + identifier;

  it('should return the exact installation identifier only on V2', () => {
    const query = new ResponseAssembler('installation_identity');
    expect(query.accept(marker,'v2',false)).toEqual({
      terminal:true, acknowledged:true, result:{ok:true,value:{installation_id:identifier}},
    });
    expect(query.copy().accept(marker,'v1',false)).toMatchObject({
      terminal:true, acknowledged:false, result:{ok:false,error:{code:'malformed_response'}},
    });
  });

  it.each(['ok', marker + ' ', marker + '\n', marker.slice(0,-1), marker + '0',
    marker.replace(identifier,identifier.toUpperCase()), marker.replace('v1:','v2:')])(
    'should reject malformed installation reply %j', line => {
      expect(new ResponseAssembler('installation_identity').accept(line,'v2',false)).toMatchObject({
        terminal:true, acknowledged:false, result:{ok:false,error:{code:'malformed_response'}},
      });
    });

  it('should distinguish missing installation media from a matching marker', () => {
    const query = new ResponseAssembler('installation_identity');
    expect(query.accept('File not found: /sd/www/sc-installation-id.txt','v2',false)).toMatchObject({
      terminal:true, acknowledged:false, result:{ok:false,error:{code:'installation_identity_missing'}},
    });
  });
});

/** These inputs catch framing truncation, coercive parsing and premature acknowledgments. */
describe('bounded wire framing', () => {
  it('should isolate partial text and decoding errors across channels', () => {
    const first = new LineDecoder(64,32);
    const second = new LineDecoder(64,32);
    first.append(new Uint8Array([0xc3]));
    expect(first.drain(1,64)).toEqual({ok:true,value:[]});
    second.append(new Uint8Array([0xc3,10]));
    expect(second.drain(1,64).ok).toBe(false);
    first.append(new Uint8Array([0xa9,10]));
    expect(first.drain(1,64)).toEqual({ok:true,value:['é']});
    second.clear();
    second.append(new TextEncoder().encode('ok\n'));
    expect(second.drain(1,64)).toEqual({ok:true,value:['ok']});
  });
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
  it('keeps console lines across dispatches and excludes unrelated job events', () => {
    const matcher = new ResponseAssembler('console_command');
    matcher.accept('X:12.500','v2',true);
    matcher.accept('Done printing file.','v2',false);
    expect(matcher.copy().accept('ok','v2',false).result).toMatchObject({
      ok:true,value:{console_reply:'X:12.500\nok'}
    });
  });
  it('limits console output without splitting characters', () => {
    const matcher = new ResponseAssembler('console_command');
    matcher.accept('界'.repeat(320),'v2',false);
    expect(matcher.accept('ok','v2',false).result).toMatchObject({
      ok:true,value:{console_reply:'...\n'+'界'.repeat(253)+'\nok'}
    });
  });
  it('should retain V1 error ownership until its acknowledgment', () => {
    const matcher = new ResponseAssembler('console_command');
    expect(matcher.accept('error: invalid parameter','v1',false).terminal).toBe(false);
    expect(matcher.accept('ok','v1',false).result?.ok).toBe(false);
  });
  it.each([
    ['status','<Idle|WPos:10,0,0>'],
    ['position','C: X:-5 Y:0 Z:0'],
    ['temperature','Head:20 /200'],
    ['endstops','X_min:1'],
    ['homing','X:1 A:0'],
    ['job_progress','SD printing byte 25/100'],
    ['job_time','SD print is paused at 25/100'],
    ['modal_state','[GC:G54 G21]'],
  ] as const)('rejects %s with only an unsolicited job event', (kind,report) => {
    for (const event of ['File selected','Suspended','Done printing file','Done printing file.']) {
      const matcher = new ResponseAssembler(kind);
      expect(matcher.accept(event,'v2',true).terminal).toBe(false);
      expect(matcher.accept('ok','v2',false).result?.ok).toBe(false);
      const matched = new ResponseAssembler(kind);
      expect(matched.accept(event,'v2',true).terminal).toBe(false);
      expect(matched.accept(report,'v2',true).terminal).toBe(false);
      expect(matched.accept('ok','v2',false).result?.ok).toBe(true);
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
  for (const prefix of ['', 'Face', 'Missing', 'F']) {
    it(`keeps a one-row subfolder usable with prefix '${prefix}'`, () => {
      const matcher = new ResponseAssembler('job_list',1024,1,'ls /sd/Programs',prefix);
      for (const name of ['Other.nc','Face.nc','Finish.nc'])
        matcher.accept('----A 2026/12/17 02:35      10  '+name,'v2',false);
      matcher.accept('3 File(s), 30 bytes total','v2',false);
      expect(matcher.accept('0 Dir(s)','v2',false).acknowledged).toBe(true);
      const found = prefix.startsWith('F');
      expect(matcher.export_listing()).toEqual({...(prefix ? {prefix} : {}),complete:prefix==='Face'||prefix==='Missing',entries:[
        found ? {path:'/sd/Programs/Face.nc',kind:'unknown',bytes:'10',selectable:true}
          : {path:'/sd/',kind:'directory',selectable:false},
      ]});
    });
  }
  it('should flag an overflowing listing incomplete rather than truncate to success', () => {
    const matcher = new ResponseAssembler('job_list',1024,1);
    for (const line of ['Begin file list','one.nc','two.nc','End file list']) matcher.accept(line,'v2',false);
    const result = matcher.accept('ok','v2',false).result;
    expect(result?.ok).toBe(true);
    if (result?.ok) expect(result.value).toMatchObject({complete:false});
  });
});

describe("synthetic 200-file listing", () => {
  for (const generation of ["v1", "v2"] as const) {
    it(`finds file 170 before retention on ${generation} and preserves the filter on copy`, () => {
      const wire = generation === "v1" ? "M20" : "ls /sd";
      let response = new ResponseAssembler("job_list", 65536, 1, wire, "part 170");
      if (generation === "v1") response.accept("Begin file list", generation, false);
      for (let index = 1; index <= 200; ++index) {
        if (index === 129) response = response.copy();
        const name = "part " + index + ".nc";
        response.accept(generation === "v1" ? name : "----A 2026/12/17 02:35      6299  " + name, generation, false);
      }
      if (generation === "v1") response.accept("End file list", generation, false);
      if (generation === "v2") response.accept(" 200 File(s),   1259800 bytes total",generation,false);
      response.accept(generation === "v1" ? "ok" : "   0 Dir(s),   202400 bytes free", generation, false);
      expect(response.export_listing()).toMatchObject({prefix:"part 170",complete:true,entries:[{path:"/sd/part 170.nc"}]});
      expect(response.export_listing().entries).toHaveLength(1);
    });
    it(`distinguishes retained capacity from wire truncation on ${generation}`, () => {
      const wire = generation === "v1" ? "M20" : "ls /sd";
      for (const [sent, capacity] of [[200, 128], [200, 200], [128, 200]] as const) {
        const response = new ResponseAssembler("job_list", 65536, capacity, wire);
        if (generation === "v1") response.accept("Begin file list", generation, false);
        for (let index = 1; index <= sent; ++index) {
          const name = "part " + index + ".nc";
          const line = generation === "v1" ? name : "----A 2026/12/17 02:35      6299  " + name;
          expect(response.accept(line, generation, false).terminal).toBe(false);
        }
        if (generation === "v1") response.accept("End file list", generation, false);
        if (generation === "v2") response.accept(`${sent} File(s), ${6299*sent} bytes total`,generation,false);
        const end = generation === "v1" ? "ok" : "   0 Dir(s),   202400 bytes free";
        expect(response.accept(end, generation, false).result?.ok).toBe(true);
        const listing = response.export_listing();
        expect(listing.entries.length).toBe(Math.min(sent, capacity));
        expect(listing.complete).toBe(sent <= capacity);
        expect(listing.entries.some(entry => entry.path === "/sd/part 170.nc")).toBe(sent >= 170 && capacity >= 170);
        expect(listing.entries[0]?.path).toBe("/sd/part 1.nc");
      }
    });
  }
});

it.each([
  ['1 File(s), 6299 bytes total',0,true],
  ['2 File(s), 12598 bytes total',0,false],
  ['1 File(s), 6300 bytes total',0,false],
  ['1 File(s), 6299 bytes total',1,false],
  ['',0,false],
] as const)('checks V2 folder totals before declaring a filtered search complete (%s, %i folders)',(summary,folders,complete)=>{
  const response=new ResponseAssembler('job_list',1024,1,'ls /sd','part 170');
  response.accept('----A 2026/12/17 02:35      6299  other.nc','v2',false);
  const resumed=response.copy();
  if(summary)resumed.accept(summary,'v2',false);
  expect(resumed.accept(`${folders} Dir(s)`,'v2',false).terminal).toBe(true);
  expect(resumed.export_listing()).toEqual({prefix:'part 170',entries:[],complete});
});
