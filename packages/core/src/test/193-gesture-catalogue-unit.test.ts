import { expect, it } from 'bun:test';
import { effective_gesture_bindings, gesture_help_entries, GESTURE_ACTION_CATALOGUE } from '../input/gesture_catalogue';

it('a single explicit no-action override preserves every other default binding',()=>{
 const configuration={version:1 as const,long_ms:650,gap_ms:300,bindings:{enter:{long:{kind:'none' as const}}}};
 const bindings=effective_gesture_bindings(configuration,false);
 expect(bindings.enter?.long).toEqual({kind:'none'});expect(bindings.enter?.double).toEqual({kind:'history_back'});
 expect(bindings.next?.long).toEqual({kind:'home'});
 const help=gesture_help_entries(configuration,false,{enter:'PWR',next:'BOOT'});
 expect(help).toHaveLength(6);expect(help[0]?.label).toBe('PWR long press');expect(help[0]?.action_label).toBe('No action');
 expect(help.some(entry=>entry.label==='BOOT triple click'&&entry.action.kind==='gesture_help')).toBe(true);
});
it('help includes extra bindings and parameters but has no executable preview',()=>{
 const help=gesture_help_entries({version:1,long_ms:650,gap_ms:300,bindings:{up:{double:{kind:'run_macro',macro_id:'warmup'}}}},true);
 expect(help).toHaveLength(7);expect(help.find(entry=>entry.id==='up-double')?.action_label).toBe('Run chosen macro: warmup');
 expect(help.every(entry=>Object.values(entry).every(value=>typeof value!=='function'))).toBe(true);
 expect(new Set(GESTURE_ACTION_CATALOGUE.map(action=>action.id)).size).toBe(21);
});
