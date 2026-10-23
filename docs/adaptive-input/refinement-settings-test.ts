import {test,expect} from 'bun:test';
(globalThis as any).window=globalThis;
await import('./revision-data.js');
await import('./refinement-settings-data.js');
const api=(globalThis as any).RefinementSettingsData;
const records=(globalThis as any).revision_settings;
const item=(key:string)=>records.find((x:any)=>x.section+'.'+x.name===key);
test('UART data-bit options are the source-documented integers five through nine',()=>{
 const meta=api.constraints(item('uart console.bits'));
 expect(meta.options).toEqual([5,6,7,8,9]);
 for(const value of [0,1,10,100,5.5])expect(api.validate(value,meta)).not.toBe('');
 for(const value of [5,6,7,8,9])expect(api.validate(value,meta)).toBe('');
});
test('stop bits and powers-of-two microsteps retain their own discrete domains',()=>{
 expect(api.constraints(item('uart console.stop_bits')).options).toEqual([1,2]);
 expect(api.constraints(item('actuator.alpha.microsteps')).options).toEqual([1,2,4,8,16,32,64,128,256]);
 expect(api.validate(3,api.constraints(item('actuator.alpha.microsteps')))).not.toBe('');
});
test('board-dependent channel range is qualified and bounded without asserting physical availability',()=>{
 const meta=api.constraints(item('uart console.channel'));
 expect(meta.options).toEqual([0,1,2,3,4,5,6,7]);expect(meta.note).toContain('board dependent');
 expect(api.validate(8,meta)).not.toBe('');
});
test('typical current range is guidance rather than an invented hard limit',()=>{
 const meta=api.constraints(item('current control.alpha.current'));
 expect(api.validate(3,meta)).toBe('');expect(api.validate(0,meta)).not.toBe('');
 expect(meta.options).toEqual([]);
});
test('ordinary numeric settings offer source/current values, not canned presets',()=>{
 const setting=item('motion control.default_feed_rate');
 const meta=api.constraints(setting);
 expect(api.presets(setting,4200,meta).map((x:any)=>x.value)).toEqual([4200,4000]);
 expect(api.presets(setting,4200,meta).some((x:any)=>x.value===100)).toBe(false);
});
test('source metadata lookup preserves configured values and normalizes firmware default separately',()=>{
 const setting=api.enrich(item('uart console.channel'));
 expect(setting.default).toBe(1);expect(setting.source_default).toBe(0);
 expect(api.enrich(item('uart console.baudrate')).units).toContain('baud');
});
test('source-backed enum values strip quotes without turning prose into options',()=>{
 expect(api.choices(item('uart console.parity')).map((x:any)=>x.value)).toEqual(['none','odd','even']);
 expect(api.choices(item('uart console.baudrate'))).toEqual([]);
});
test('every existing numeric setting has a finite current-value preset and rejects non-numbers',()=>{
 for(const setting of records.filter((x:any)=>/^(number|integer|float|decimal)$/.test(x.type))){
 const meta=api.constraints(setting);expect(api.validate(NaN,meta)).not.toBe('');
 if(typeof setting.default==='number'&&!api.validate(setting.default,meta))expect(api.presets(setting,setting.default,meta).some((x:any)=>x.value===setting.default)).toBe(true);
 }
});
await import('./advanced.js');
await import('./refinement-settings.js');
const Demo=(globalThis as any).AdvancedInput.Demo;
function editor(refined=true){
 const demo=Object.create(Demo.prototype);demo.kind='config';demo.root={dataset:{refinement:String(refined)}};
 demo.state={screen:'config-section',config:{},draft:'',notice:''};demo.title={textContent:''};demo.output={textContent:''};demo.help={textContent:''};
 demo.body={classList:{add(){}}};demo.actions={};demo.buttons=[];
 demo.button=function(label:string,action:()=>void){const button={label,action,title:''};this.buttons.push(button);return button;};
 demo.go=function(screen:string){this.state.screen=screen;};demo.render=function(){this.rendered=true;};
 return demo;
}
test('refinement UART editor directly commits a valid choice and rejects an impossible injected value',()=>{
 const demo=editor();demo.edit_setting(item('uart console.bits'));expect(demo.state.screen).toBe('presets');demo.presets();
 expect(demo.buttons.map((x:any)=>x.label)).toEqual(['5','6','7','8 · current','9','Cancel']);
 (globalThis as any).RefinementSettings.commit(demo,100);expect(demo.state.config['uart console.bits']).toBeUndefined();
 expect(demo.state.notice).toContain('documented value');
 demo.buttons[0].action();expect(demo.state.config['uart console.bits']).toBe(5);expect(demo.state.screen).toBe('config-section');
 expect(demo.state.refinement_setting).toBeNull();
});
test('custom numeric editor enforces YAML positive-number constraints and returns to origin without review',()=>{
 const demo=editor();demo.edit_setting(item('current control.alpha.current'));demo.state.draft='0';demo.keypad();
 demo.buttons.find((x:any)=>x.label==='Apply value').action();expect(demo.state.config['current control.alpha.current']).toBeUndefined();
 demo.state.draft='3';demo.buttons.find((x:any)=>x.label==='Apply value').action();expect(demo.state.config['current control.alpha.current']).toBe(3);expect(demo.state.screen).toBe('config-section');
});
test('cancel keeps the existing value and dynamic switch instance metadata still binds the concrete key',()=>{
 const demo=editor();demo.state.config['switch.new_aux.subcode']=2;
 const source=(globalThis as any).revision_switch_fields.find((x:any)=>x.name==='subcode');
 demo.edit_setting({...source,name:'new_aux.subcode',section:'switch'});
 expect(demo.state.refinement_setting.meta.integer).toBe(true);
 expect(demo.state.refinement_setting.key).toBe('switch.new_aux.subcode');
 demo.cancel();expect(demo.state.config['switch.new_aux.subcode']).toBe(2);expect(demo.state.refinement_setting).toBeNull();
});
test('historical demos retain their original numeric behavior',()=>{
 const demo=editor(false);demo.edit_setting(item('uart console.bits'));demo.presets();
 expect(demo.buttons.map((x:any)=>x.label)).toEqual(['1','5','10','100','Custom','Cancel']);
});
