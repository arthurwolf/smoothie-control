import { expect, it } from 'bun:test';
import { effective_gesture_bindings, GESTURE_ACTION_CATALOGUE } from '../index.ts';

// Gesture help entries are produced by the engine runtime; 200-gesture-help-unit covers them through the public driver.
it('a single explicit no-action override preserves every other default binding',()=>{
 const configuration={version:1 as const,long_ms:650,gap_ms:300,bindings:{enter:{long:{kind:'none' as const}}}};
 const bindings=effective_gesture_bindings(configuration,false);
 expect(bindings.enter?.long).toEqual({kind:'none'});expect(bindings.enter?.double).toEqual({kind:'history_back'});
 expect(bindings.next?.long).toEqual({kind:'home'});
});
it('the action catalogue lists every action once',()=>{
 expect(new Set(GESTURE_ACTION_CATALOGUE.map(action=>action.id)).size).toBe(21);
});
