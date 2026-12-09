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
