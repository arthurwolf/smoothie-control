import { describe, expect, it } from 'bun:test';
import type { ButtonTransition, RecognizedPress } from '@smoothie-control/contracts';
import { readFileSync } from 'node:fs';
import { PressRecognizer, default_gesture_bindings, validate_gesture_configuration } from '../input/press_recognizer';

describe('shared browser/native gesture corpus',()=>{
 const corpus=readFileSync(new URL('../../../../contracts/fixtures/button-gestures-v1.jsonl',import.meta.url),'utf8').trim().split('\n');
 for(const line of corpus){
  const fixture=JSON.parse(line) as {id:string;steps:(ButtonTransition|{tick:number}|{cancel:true})[];expected:RecognizedPress[]};
  it(fixture.id,()=>{
   const input=new PressRecognizer();const events:RecognizedPress[]=[];
   for(const step of fixture.steps){if('cancel' in step)input.cancel();else events.push(...('tick' in step?input.tick(step.tick):input.feed(step)));}
   expect(events).toEqual(fixture.expected);
  });
 }
});

describe('important-button press recognition', () => {
 it('defers a single click until the sequence window expires', () => {
  const input = new PressRecognizer();
  expect(input.feed({button:'enter',pressed:true,timestamp:0})).toEqual([]);
  expect(input.feed({button:'enter',pressed:false,timestamp:40})).toEqual([]);
  expect(input.tick(339)).toEqual([]);
  expect(input.tick(340)).toEqual([{button:'enter',gesture:'single',timestamp:340}]);
  expect(input.tick(1000)).toEqual([]);
 });
 it('produces only double for two clicks and only triple for three clicks', () => {
  for (const clicks of [2,3]) {
   const input = new PressRecognizer(); const events = [];
   for(let index=0;index<clicks;index++) {
    events.push(...input.feed({button:'enter',pressed:true,timestamp:index*100}));
    events.push(...input.feed({button:'enter',pressed:false,timestamp:index*100+40}));
   }
   events.push(...input.tick(1000));
   expect(events).toEqual([{button:'enter',gesture:clicks===2?'double':'triple',timestamp:clicks===2?440:240}]);
  }
 });
 it('emits long exactly at its threshold and never clicks on release', () => {
  const input=new PressRecognizer();
  input.feed({button:'next',pressed:true,timestamp:0});
  expect(input.tick(649)).toEqual([]);
  expect(input.tick(650)).toEqual([{button:'next',gesture:'long',timestamp:650}]);
  expect(input.tick(2000)).toEqual([]);
  expect(input.feed({button:'next',pressed:false,timestamp:2100})).toEqual([]);
  expect(input.tick(3000)).toEqual([]);
 });
 it('recognizes a held press even when the next event is its release', () => {
  const input=new PressRecognizer(); input.feed({button:'back',pressed:true,timestamp:10});
  expect(input.feed({button:'back',pressed:false,timestamp:800})).toEqual([{button:'back',gesture:'long',timestamp:660}]);
 });
 it('ignores duplicate downs, autorepeat and unmatched releases', () => {
  const input=new PressRecognizer();
  expect(input.feed({button:'enter',pressed:false,timestamp:0})).toEqual([]);
  input.feed({button:'enter',pressed:true,timestamp:10});
  input.feed({button:'enter',pressed:true,timestamp:20});
  input.feed({button:'enter',pressed:true,timestamp:30,repeat:true});
  input.feed({button:'enter',pressed:false,timestamp:50});
  input.feed({button:'enter',pressed:false,timestamp:60});
  expect(input.tick(1000)).toEqual([{button:'enter',gesture:'single',timestamp:350}]);
 });
 it('cancels pending clicks and held presses on context change', () => {
  const input=new PressRecognizer(); input.feed({button:'enter',pressed:true,timestamp:0});
  input.feed({button:'enter',pressed:false,timestamp:40});
  input.feed({button:'back',pressed:true,timestamp:50}); input.cancel();
  expect(input.tick(1000)).toEqual([]);
  expect(input.feed({button:'back',pressed:false,timestamp:1100})).toEqual([]);
 });
 it('keeps independent buttons separate and orders simultaneous expirations', () => {
  const input=new PressRecognizer();
  input.feed({button:'next',pressed:true,timestamp:0}); input.feed({button:'enter',pressed:true,timestamp:0});
  expect(input.tick(650)).toEqual([{button:'enter',gesture:'long',timestamp:650},{button:'next',gesture:'long',timestamp:650}]);
 });
 it('does not create an accidental fourth-click single after triple help', () => {
  const input=new PressRecognizer(); const events=[];
  for(let index=0;index<4;index++) {
   events.push(...input.feed({button:'enter',pressed:true,timestamp:index*100}));
   events.push(...input.feed({button:'enter',pressed:false,timestamp:index*100+40}));
  }
  events.push(...input.tick(1000));
  expect(events).toEqual([{button:'enter',gesture:'triple',timestamp:240}]);
 });
 it('rejects invalid or regressing timestamps without producing actions', () => {
  const input=new PressRecognizer(); input.tick(100);
  expect(input.feed({button:'enter',pressed:true,timestamp:50})).toEqual([]);
  expect(input.feed({button:'enter',pressed:true,timestamp:NaN})).toEqual([]);
  expect(input.tick(1000)).toEqual([]);
 });
 it('uses the configured thresholds and exposes the next wakeup', () => {
  const input=new PressRecognizer({long_ms:900,gap_ms:400});
  input.feed({button:'enter',pressed:true,timestamp:0}); expect(input.deadline()).toBe(900);
  input.feed({button:'enter',pressed:false,timestamp:40}); expect(input.deadline()).toBe(440);
  expect(input.tick(440)[0]?.gesture).toBe('single'); expect(input.deadline()).toBeUndefined();
 });
 it('accepts a new short click immediately after releasing a long press',()=>{
  const input=new PressRecognizer();input.feed({button:'enter',pressed:true,timestamp:0});input.tick(650);
  input.feed({button:'enter',pressed:false,timestamp:700});input.feed({button:'enter',pressed:true,timestamp:750});
  input.feed({button:'enter',pressed:false,timestamp:790});
  expect(input.tick(1090)).toEqual([{button:'enter',gesture:'single',timestamp:1090}]);
 });
});

describe('gesture configuration',()=>{
 const settings_corpus=readFileSync(new URL('../../../../contracts/fixtures/gesture-settings-v1.jsonl',import.meta.url),'utf8').trim().split('\n');
 for(const line of settings_corpus){const fixture=JSON.parse(line) as {id:string;value:unknown;valid:boolean};it(`shared settings: ${fixture.id}`,()=>expect(validate_gesture_configuration(fixture.value)).toBe(fixture.valid));}
 it('documents the same relative-path syntax in the shared settings schema',()=>{
  const schema=JSON.parse(readFileSync(new URL('../../../../contracts/schema/gesture-settings.schema.json',import.meta.url),'utf8')) as {$defs:{action:{oneOf:{properties:{path?:{pattern:string}}}[]}}};
  const expression=new RegExp(schema.$defs.action.oneOf.find(item=>item.properties.path)?.properties.path?.pattern??'INVALID');
  for(const path of ['screens/home.yaml','screens/é.yaml'])expect(expression.test(path)).toBe(true);
  for(const path of ['screens/','/home.yaml','screens//home.yaml','../home.yaml','screens/./home.yaml','screens/\u007f.yaml','screens/with space.yaml','https://screen'])expect(expression.test(path)).toBe(false);
 });
 it('provides the exact two-button defaults and dedicated-back defaults',()=>{
  const two=default_gesture_bindings(false); const back=default_gesture_bindings(true);
  expect(two.enter.long).toEqual({kind:'context_menu'}); expect(two.enter.double).toEqual({kind:'history_back'});
  expect(two.next?.long).toEqual({kind:'home'}); expect(two.next?.double).toEqual({kind:'parent',levels:1});
  expect(back.enter.double).toEqual({kind:'previous_screen'}); expect(back.back?.long).toEqual({kind:'home'});
  expect(back.back?.double).toEqual({kind:'parent',levels:1});
  for(const bindings of [two,back]) {expect(bindings.enter.triple).toEqual({kind:'gesture_help'}); expect((bindings.next??bindings.back)?.triple).toEqual({kind:'gesture_help'});}
 });
 it('validates timing, action parameters, roles, versions and preserves no-action',()=>{
  const base={version:1,long_ms:650,gap_ms:300,bindings:default_gesture_bindings(false)};
  expect(validate_gesture_configuration(base)).toBe(true);
  for(const patch of [{version:2},{long_ms:NaN},{gap_ms:0},{bindings:{enter:{long:{kind:'parent',levels:0}}}},{bindings:{bogus:{long:{kind:'home'}}}},{bindings:{enter:{long:{kind:'run_macro'}}}},{bindings:{enter:{long:{kind:'open_screen',path:'../escape.yaml'}}}}]) expect(validate_gesture_configuration({...base,...patch})).toBe(false);
  expect(validate_gesture_configuration({...base,bindings:{enter:{long:{kind:'none'}}}})).toBe(true);
 });
});
