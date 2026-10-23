import { expect, it } from 'bun:test';
import type { GestureAction, InputEvent, RecognizedPress } from '@smoothie-control/contracts';
import { ControlsInput } from '../input/control_scheme';

function fixture(){
 let time=0;const events:InputEvent[]=[],gestures:{press:RecognizedPress;action?:GestureAction}[]=[];
 const input=new ControlsInput({now_ms:()=>time,emit:event=>events.push(event),on_gesture:(press,action)=>gestures.push({press,action})});
 input.set_scheme('two_button');input.configure_gestures({version:1,long_ms:650,gap_ms:300,bindings:{}});
 return {input,events,gestures,at:(value:number)=>{time=value;}};
}
it('defers ordinary activation and reports triple without firing single or double',()=>{
 const f=fixture();for(let i=0;i<3;i++){f.at(i*100);f.input.press('click','key','keyboard');f.at(i*100+40);f.input.release('click','key');}
 expect(f.events).toEqual([]);expect(f.gestures).toEqual([{press:{button:'enter',gesture:'triple',timestamp:240},action:{kind:'gesture_help'}}]);
 f.input.tick(1000);expect(f.events).toEqual([]);
});
it('preserves single, long and custom no-action with deterministic wakeups',()=>{
 const f=fixture();f.input.press('click','key','keyboard');f.at(40);f.input.release('click','key');expect(f.input.deadline()).toBe(340);
 f.input.tick(340);expect(f.events.map(e=>e.kind)).toEqual(['activate']);
 f.at(500);f.input.press('next','pointer','pointer');f.input.tick(1150);
 expect(f.gestures.at(-1)?.action).toEqual({kind:'home'});f.at(1200);f.input.release('next','pointer');
 f.input.configure_gestures({version:1,long_ms:650,gap_ms:300,bindings:{enter:{long:{kind:'none'}}}});
 f.at(1300);f.input.press('click','key','keyboard');f.input.tick(1950);expect(f.gestures.at(-1)?.action).toEqual({kind:'none'});
});
it('retains the existing Back chord and cancels ambiguous sequences on blur or scheme change',()=>{
 const f=fixture();f.input.press('click','key','keyboard');f.at(40);f.input.press('next','arrow','keyboard');
 expect(f.events.map(e=>e.kind)).toEqual(['back']);f.at(80);f.input.release('click','key');f.input.release('next','arrow');f.input.tick(1000);expect(f.gestures).toEqual([]);
 f.at(1100);f.input.press('click','key','keyboard');f.at(1150);f.input.release('click','key');f.input.release_all();f.input.tick(2000);expect(f.events).toHaveLength(1);
});
