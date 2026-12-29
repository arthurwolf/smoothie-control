import {describe,expect,it} from 'bun:test';
import {config} from './harness';
import {parse_interface_profile} from '../interface_profile';

const spindle = '[switch]\nspindle.enable = true\nspindle.input_on_command = M3\n';

describe('machine roles from configuration', () => {
  it.each([
    {type: '', cnc: true, lathe: false},
    {type: 'lathe', cnc: false, lathe: true},
    {type: 'lathe,cnc', cnc: true, lathe: true},
  ])('should report milling and turning for declared type "$type"', ({type, cnc, lathe}) => {
    const text = spindle + (type ? `[ui]\nmachine_type = ${type}\n` : '');
    const result = parse_interface_profile(text, config().profile, 'test');
    expect({spindle: result.spindle, cnc: result.cnc, lathe: result.lathe}).toEqual({spindle: true, cnc, lathe});
  });
});

describe('configured probe inputs', () => {
  const cases: ['v1'|'v2',string,boolean][] = [
    ["v2", "[zprobe]\nenable=true\n[laser]\nenable=false\n[zprobe]\nprobe_pin=PB10", false],
    ["v2", "[ zprobe ]\nenable=true\nprobe_pin=PB10", false],
    ["v2", "[zprobe]\nenable=true;disabled\nprobe_pin=PB10", false],
    ["v2", "[zprobe]\nenable=true # note; note\nprobe_pin=PB10", true],
    ["v2", "[zprobe]\nenable = true\nprobe_pin = PB10", true],
    ["v2", "[zprobe]\nenable=t\nprobe_pin=PK_15!^", true],
    ["v1", "zprobe.enable true\nzprobe.probe_pin 1.28!", true],
    ["v1", "zprobe.enable yes\nzprobe.probe_pin nc", false],
    ["v2", "[zprobe]\nenable=true\n", false],
    ["v2", "[zprobe]\nenable=true\nprobe_pin=nc", false],
    ["v2", "[zprobe]\nenable=true\nprobe_pin=PB16", false],
    ["v2", "[zprobe]\nenable=true\nprobe_pin=PL0", false],
    ["v2", "[zprobe]\nenable=true\nprobe_pin=PB0bad", false],
    ["v2", "[zprobe]\nenable=true\nprobe_pin=PB10\nenable=false", false],
    ["v2", "[zprobe]\nenable=true\nprobe_pin=nc\nprobe_pin=PB10", false],
    ["v2", "[zprobe]\nenable=true\n#probe_pin=PB10", false],
    ["v2", "[zprobe]\nenable=true\nprobe_pin=PB10\nbroken", false],
    ["v2", "[probe]\nenable=true\nprobe_pin=PB10", false],
    ["v2", "[zprobe]\nenable=false\nprobe_pin=PB10", false],
    ["v2", "[zprobe]\nenable=yes\nprobe_pin=PB10", false],
    ["v2", "zprobe.enable true\nzprobe.probe_pin PB10", false],
  ];
  for (const [generation,text,expected] of cases) {
    it('should detect the probe for '+generation+' '+JSON.stringify(text), () => {
      expect(parse_interface_profile(text,config(generation).profile,'fixture').probe).toBe(expected);
    });
  }
});
