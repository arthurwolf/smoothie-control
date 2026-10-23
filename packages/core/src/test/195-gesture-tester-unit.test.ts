import {expect,it} from 'bun:test';
import {GestureTester} from '../input/gesture_tester';
import type {GestureConfiguration} from '@smoothie-control/contracts';
const configuration:GestureConfiguration={version:1,long_ms:650,gap_ms:300,bindings:{enter:{double:{kind:'run_macro',macro_id:'dangerous'},triple:{kind:'gesture_help'}}}};
it('previews the recognized binding as data without any executable callback',()=>{
 const tester=new GestureTester(configuration,true);
 for(const timestamp of [0,100,200]){tester.feed({button:'enter',pressed:true,timestamp});tester.feed({button:'enter',pressed:false,timestamp:timestamp+20});}
 const previews=tester.snapshot();expect(previews).toHaveLength(1);expect(previews[0]?.gesture).toBe('triple');expect(previews[0]?.action).toEqual({kind:'gesture_help'});
 expect(previews.some(entry=>entry.action.kind==='run_macro')).toBe(false);
 tester.tick(1000);expect(tester.snapshot()).toHaveLength(1);
});
it('applies timing changes safely, cancels incomplete input and bounds retained previews',()=>{
 const tester=new GestureTester(configuration,false);
 tester.feed({button:'next',pressed:true,timestamp:0});expect(tester.deadline()).toBe(650);tester.cancel();tester.tick(700);expect(tester.snapshot()).toHaveLength(0);
 expect(tester.configure({...configuration,long_ms:900})).toBe(true);expect(tester.configure({...configuration,long_ms:0})).toBe(false);
 for(let index=0;index<20;index++){const timestamp=1000+index*2000;tester.feed({button:'next',pressed:true,timestamp});tester.tick(timestamp+900);tester.feed({button:'next',pressed:false,timestamp:timestamp+1000});}
 expect(tester.snapshot()).toHaveLength(16);expect(tester.snapshot().every(entry=>entry.action.kind==='home')).toBe(true);
 const copy=tester.snapshot();(copy[0]!.action as {kind:string}).kind='none';expect(tester.snapshot()[0]?.action.kind).toBe('home');
 tester.clear();expect(tester.snapshot()).toHaveLength(0);
});
