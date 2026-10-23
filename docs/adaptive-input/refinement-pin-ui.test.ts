import { expect, test } from 'bun:test';
import vm from 'node:vm';
import { readFileSync } from 'node:fs';
interface Signal { gpio: string; selectable: boolean; }
interface Connector { ref: string; signals: Signal[]; }
const context = { window: { AdvancedInput: { Demo: class { pin_editor() {} open_pin() {} board_map() {} }, element: ()=>({}) }, AdvancedPins: {
 parse:(value:string)=>{const match=/^P([A-K])(\d{1,2})([!o^v-]*)$/.exec(value);return value==='nc'?{ok:true,nc:true,flags:[]}:match?{ok:true,nc:false,port:match[1],number:Number(match[2]),flags:[...match[3]]}:{ok:false};},
 serialize:(pin:{nc:boolean;port:string;number:number;flags:string[]})=>pin.nc?'nc':'P'+pin.port+pin.number+pin.flags.join('')
 } } };
vm.runInNewContext(readFileSync(import.meta.dir+'/refinement-pin-data.js','utf8'),context);
vm.runInNewContext(readFileSync(import.meta.dir+'/refinement-pins.js','utf8'),context);
const window_value = context.window as typeof context.window & {RefinementPins: {resolve:(value:string)=>{ok:boolean},select:(demo:unknown,signal:Signal,connector:Connector)=>void,commit:(demo:unknown)=>void,cancel:(demo:unknown)=>void},RefinementPinData:{connectors:Connector[]}};
const api=window_value.RefinementPins;
function draft(value='nc') {
 const original=context.window.AdvancedPins.parse(value);
 return {state:{draft:value,screen:'pin-board',pin:{value:original,original:value,origin:'pin',done:null}},go(screen:string){this.state.screen=screen;},render(){}};
}
test('accepts only GPIO identities present in the board source and excludes reserved signals',()=>{
 expect(api.resolve('PD0').ok).toBe(true);expect(api.resolve('PK15').ok).toBe(false);expect(api.resolve('PA11').ok).toBe(false);expect(api.resolve('GND').ok).toBe(false);
});
test('a valid endstop leaf opens details and Use commits its GPIO locally',()=>{
 const demo=draft();const connector=window_value.RefinementPinData.connectors.find(c=>c.ref==='J24')!;
 api.select(demo,connector.signals[0],connector);expect(demo.state.screen).toBe('pin-info');
 api.commit(demo);expect(demo.state.draft).toBe('PD0');expect(demo.state.screen).toBe('pin-board');
});
test('cancel restores the original value after inspecting another GPIO',()=>{
 const demo=draft('PA0');const connector=window_value.RefinementPinData.connectors.find(c=>c.ref==='J24')!;
 api.select(demo,connector.signals[0],connector);api.cancel(demo);expect(demo.state.draft).toBe('PA0');
});
test('reserved informational leaf cannot become a local assignment',()=>{
 const demo=draft('PA0');const connector=window_value.RefinementPinData.connectors.find(c=>c.ref==='J1')!;
 api.select(demo,connector.signals[0],connector);api.commit(demo);expect(demo.state.draft).toBe('PA0');
});
