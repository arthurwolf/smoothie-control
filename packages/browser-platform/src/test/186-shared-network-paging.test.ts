import {expect,it} from 'bun:test';
import {decode_screen} from '@smoothie-control/core';
import {DEFAULT_LIMITS,type CoreEffect,type JsonValue,type RenderFrame,type ScreenDefinition} from '@smoothie-control/contracts';
import {Driver,screen,config} from '../../../core/src/test/runtime_helpers';

// Import authoring without running its writer; generated files/manifests remain parent-owned.
const authored=Bun.spawnSync(['python3','-c',`import importlib.util,json,pathlib,yaml
p=pathlib.Path('examples/shared-screens/author.py')
s=importlib.util.spec_from_file_location('shared_author',p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
data=m.build_library(pathlib.Path.cwd())[m.PREFIX+'wifi-networks.yaml'].decode()
print(json.dumps({'screen':yaml.safe_load(data),'yaml':data}))`]);
if(authored.exitCode!==0)throw new Error(new TextDecoder().decode(authored.stderr));
const authoring=JSON.parse(new TextDecoder().decode(authored.stdout)) as {screen:ScreenDefinition;yaml:string};
const definition=authoring.screen;
it('should decode the entire shared network authoring with existing schema and default limits',()=>{expect(decode_screen(new TextEncoder().encode(authoring.yaml),DEFAULT_LIMITS,'shared/device-v1/responsive/wifi-networks.yaml').ok).toBe(true);});
const roots=[definition.root,...(definition.variants??[]).map(variant=>variant.root)];
it('should match the native scan capacity without relaxing the document limit',async()=>{
 const native_source=await Bun.file('firmware/components/sc_platform/include/sc_platform/network.hpp').text();
 const capacity=Number(/max_scan_results\s*=\s*(\d+)/.exec(native_source)?.[1]);
 expect(Number.isSafeInteger(capacity)&&capacity>0).toBe(true);
 for(const root of roots)expect(JSON.stringify(root).match(/"id":"network_slot_\d+"/g)?.length).toBe(capacity);
 expect(new TextEncoder().encode(authoring.yaml).length).toBeLessThanOrEqual(DEFAULT_LIMITS.max_document_bytes);
});
/** Exercise each authored root directly, including variants whose normal viewport guards overlap. */
function harness(root:ScreenDefinition['root']){
 const driver=new Driver({viewport:{...config().viewport,width:1280,height:1000}});let frame:RenderFrame|undefined;let effects:readonly CoreEffect[]=[];
 const send=(next:readonly CoreEffect[])=>{effects=next;for(const item of next){expect(item.kind).not.toBe('machine_request');if(item.kind==='render')frame=item.frame;}};
 send(driver.load(screen('wifi',[]),'wifi.yaml'));
 send(driver.load({...definition,root,variants:[]},'networks.yaml'));
 const network=(networks:JsonValue|undefined,scanning=false,scan_error='')=>send(driver.send({kind:'host_root_changed',root:'network',value:{...(networks===undefined?{}:{networks}),scanning,scan_error}}));
 const settings=(ssid:string)=>send(driver.send({kind:'host_root_changed',root:'settings',value:{wifi:{ssid}}}));
 const labels=()=>frame!.nodes.filter(node=>node.id.startsWith('network_slot_')).map(node=>node.text!.split('  ')[0]!);
 const more=()=>frame!.nodes.some(node=>node.id==='networks_more');
 const activate=(id:string)=>{
  for(let step=0;step<30;step++){
   if(driver.runtime.get_snapshot().focus_id===id){send(driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+100,repeat:false}},100));return effects;}
   send(driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+100,repeat:false}},100));
  }
  throw new Error('Cannot focus '+id+' '+JSON.stringify({snapshot:driver.runtime.get_snapshot(),nodes:frame?.nodes.map(n=>({id:n.id,kind:n.kind,enabled:n.interaction.enabled,focused:n.interaction.focused}))}));
 };
 return {driver,network,settings,labels,more,activate,frame:()=>frame!};
}

for(const [variant,root] of roots.entries())for(let count=0;count<=16;count++)it(`should list ${count} scan results without pagination in shared root${variant}`,()=>{
 const h=harness(root);const entries=Array.from({length:count},(_,index)=>({ssid:`SSID${index}`,rssi:-40-index,secure:index%2===0}));h.network(entries);
 expect(h.labels()).toEqual(entries.map(entry=>entry.ssid));expect(h.more()).toBe(false);
 h.driver.runtime.dispose();
});

for(const [variant,root] of roots.entries())it(`should update missing and partial scan results and request a rescan in shared root${variant}`,()=>{
 const h=harness(root);h.network([{ssid:'Only',secure:false}]);expect(h.labels()).toEqual(['Only']);
 const entries=Array.from({length:16},(_,index):JsonValue=>index===8?{ssid:'Partial',rssi:-50}:index===15?{ssid:'Last',secure:true}:index%2===0?{}:null);
 h.network(entries,true);
 expect(h.labels()).toEqual([]);
 expect(h.frame().nodes.some(node=>node.id==='networks_header')).toBe(true);
 expect(h.frame().nodes.find(node=>node.id==='networks_rescan')?.interaction.enabled).toBe(false);
 h.network(entries);
 expect(h.labels()).toEqual(['Partial','Last']);
 expect(h.frame().nodes.some(node=>node.id==='networks_header')).toBe(false);
 h.network(undefined);expect(h.labels()).toEqual([]);expect(h.frame().nodes.some(node=>node.id==='networks_empty')).toBe(true);
 h.network([],false,'driver error');expect(h.frame().nodes.some(node=>node.id==='networks_error'&&node.text?.includes('driver error'))).toBe(true);expect(h.frame().nodes.some(node=>node.id==='networks_empty')).toBe(false);
 expect(h.activate('networks_rescan').some(effect=>effect.kind==='setting_write'&&effect.key==='network.scan'&&effect.value===true)).toBe(true);
 h.driver.runtime.dispose();
});

for(const [variant,root] of roots.entries())it(`should clear stale credentials when selecting another network and navigate Back in shared root${variant}`,()=>{
 for(const secure of [true,false])for(const index of [0,15]){
  const h=harness(root);h.network(Array.from({length:index+1},(_,position)=>position===index?{ssid:'Chosen',rssi:-48,secure}:null));
  const effects=h.activate(`network_slot_${index}`);
  const writes=effects.filter(effect=>effect.kind==='setting_write');
  expect(writes.some(effect=>effect.key==='wifi.ssid'&&effect.value==='Chosen')).toBe(true);
  expect(writes.some(effect=>effect.key==='wifi.password'&&effect.value==='')).toBe(true);
  expect(h.driver.runtime.get_snapshot().screen_path).toBe('wifi.yaml');
  expect(h.driver.runtime.get_snapshot().stack_depth).toBe(1);
  h.driver.runtime.dispose();
 }
 const h=harness(root);h.network([],true);
 expect(h.labels()).toEqual([]);expect(h.more()).toBe(false);
 expect(h.frame().nodes.some(node=>node.id==='networks_header')).toBe(true);
 expect(h.frame().nodes.some(node=>node.id==='networks_empty')).toBe(false);
 h.driver.runtime.dispose();
});

for(const [variant,root] of roots.entries())it(`should retain the saved password when reselecting its secured network in shared root${variant}`,()=>{
 const h=harness(root);h.settings('Chosen');h.network([{ssid:'Chosen',rssi:-48,secure:true}]);
 const effects=h.activate('network_slot_0');expect(effects.some(effect=>effect.kind==='setting_write'&&effect.key==='wifi.password')).toBe(false);
 h.driver.runtime.dispose();
});
