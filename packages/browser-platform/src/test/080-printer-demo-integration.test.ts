import { it, expect } from 'bun:test';
import { decode_package_metadata, decode_screen } from '@smoothie-control/core';
import { folder_inventory } from './support/folder_inventory';
import { shared_package_path } from '../content/interface_ids';
import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type NodeDefinition } from '@smoothie-control/contracts';
const root = new URL('../../../../demos/3d-printer/', import.meta.url);
const shared = new URL('../../../../examples/shared-screens/', import.meta.url);
const alias_key = 'smoothie-control:route-alias';
// These routes configure or observe the host, so their headings describe real
// device settings rather than claiming that the page is a machine simulation.
const host_pages = new Set(['display-settings.yaml', 'wifi.yaml', 'wifi-networks.yaml', 'live-iss.yaml']);
const legacy_routes = {
 'move-x.yaml': {kind:'navigate', target:'demo-move-axis.yaml', arguments:{axis:'x',return_path:'history'}},
 'move-y.yaml': {kind:'navigate', target:'demo-move-axis.yaml', arguments:{axis:'y',return_path:'history'}},
 'move-z.yaml': {kind:'navigate', target:'demo-move-axis.yaml', arguments:{axis:'z',return_path:'history'}},
 'load.yaml': {kind:'navigate', target:'filament-guide.yaml', arguments:{operation:'load',return_path:'history'}},
 // The shared settings pages open stop.yaml in every interface.
 'stop.yaml': {kind:'navigate', target:'stop-confirm.yaml', arguments:{job_screen:'history'}},
 'unload.yaml': {kind:'navigate', target:'filament-guide.yaml', arguments:{operation:'unload',return_path:'history'}},
} as const;

it('should validate all printer screens and reachable routes without machine actions', async () => {
 const files = await folder_inventory(root, shared);
 const manifest = decode_package_metadata(files.get('package.yaml')!, DEFAULT_LIMITS);
 if (!manifest.ok) throw new Error(JSON.stringify(manifest.error));
 const authored_screens=[...files.keys()].filter(path=>path.endsWith('.yaml')&&path!=='interface.yaml'&&path!=='package.yaml'&&!path.startsWith('shared/')).map(path=>({path}));
 expect(authored_screens).toContainEqual({path:"absolute-move.yaml"});
 expect(authored_screens.length).toBe(37);
 const graph = new Map<string, string[]>();
 const required = new Set(manifest.value.required_content);
 for (const [path, bytes] of files) {
  if (!shared_package_path(path, required)) continue;
  const record = { path };
  if(!record.path.endsWith('.yaml')||record.path==='interface.yaml'||record.path==='package.yaml')continue;
  // Shared gesture screens use host-only actions; they are reachable leaves for this demo's route check.
  if(record.path.startsWith('shared/gestures-v1/')){graph.set(record.path,[]);continue;}
  const screen = decode_screen(bytes, DEFAULT_LIMITS, record.path, {registry:COMPONENT_REGISTRY});
  if (!screen.ok) throw new Error(JSON.stringify(screen.error));
  if (Object.hasOwn(legacy_routes, path)) {
   const route = legacy_routes[path as keyof typeof legacy_routes];
   expect(screen.value.extensions?.[alias_key]).toEqual(route);
   const target = decode_screen(files.get(route.target)!, DEFAULT_LIMITS, route.target, {registry:COMPONENT_REGISTRY});
   if (!target.ok) throw new Error(JSON.stringify(target.error));
   for (const [name, value] of Object.entries(route.arguments)) {
    expect(target.value.parameters?.[name]?.values).toContain(value);
   }
   graph.set(path, [route.target]);
   continue;
  }
  expect(screen.value.extensions?.[alias_key]).toBeUndefined();
  const demo_screen=!record.path.startsWith('shared/');
  const targets: string[] = []; let warning = false; let buttons = 0;
  let has_demo_badge = false;
  let has_demo_notice = false;
  function visit(node: NodeDefinition): void {
   if (node.id === 'demo_mode.label') has_demo_badge = node.text === 'DEMO';
   if (node.id === 'demo_notice') has_demo_notice = node.text === 'No machine commands';
   if (demo_screen && (node.text === 'DEMO · No machine commands' || node.text === 'Simulated work coordinates (mm)' ||
    (record.path === 'settings.yaml' && node.text === 'Demo + device settings'))) warning = true;
   if (demo_screen&&node.kind === 'button') buttons++;
   for (const actions of Object.values(node.events ?? {})) for (const action of actions) {
    if (path === 'shared/device-v1/responsive/pi-audio.yaml' && node.id === 'pi_audio_test' && action.kind === 'play_sound') {
     expect(action.tone).toEqual({frequency_hz:600,duration_ms:70});
     expect(action.asset).toBeUndefined();
     continue;
    }
    expect(['navigate', 'back', 'set_state', 'set_setting'], path).toContain(action.kind);
    if (action.kind === 'navigate') { expect(['replace','push']).toContain(action.mode); targets.push(action.target); }
   }
   for (const child of node.children ?? []) visit(child);
  }
  visit(screen.value.root);
  if (demo_screen) {
   if (!host_pages.has(record.path)) expect(warning || (has_demo_badge && has_demo_notice), record.path).toBe(true);
   expect(buttons, record.path).toBeGreaterThanOrEqual(2);
  }
  graph.set(record.path, targets);
 }
 const reached = new Set<string>(); const queue = [manifest.value.entry_screen];
 while (queue.length) {
  const path = queue.shift()!; if (reached.has(path)) continue;
  expect(graph.has(path) ? path : `missing ${path}`).toBe(path); reached.add(path); queue.push(...graph.get(path)!);
 }
 for(const screen of authored_screens) {
  if (!Object.hasOwn(legacy_routes, screen.path)) expect(reached.has(screen.path)).toBe(true);
 }
});

it('should define adaptive roots for every demo page and preserve each action in portable content', async () => {
 const inventory=await folder_inventory(root);
 const files=[...inventory.keys()].map(path=>({path,media_type:path.endsWith('.png')?'image/png':'application/yaml'}));
 for(const file of files.filter(file=>file.path.endsWith('.yaml')&&file.path!=='interface.yaml'&&file.path!=='package.yaml')){
  const result=decode_screen(new Uint8Array(await Bun.file(new URL(file.path,root)).arrayBuffer()),DEFAULT_LIMITS,file.path,{registry:COMPONENT_REGISTRY});
  if(!result.ok)throw new Error(JSON.stringify(result.error));
  if (Object.hasOwn(legacy_routes, file.path)) {
   expect(result.value.extensions?.[alias_key]).toEqual(legacy_routes[file.path as keyof typeof legacy_routes]);
   continue;
  }
  const variants=result.value.variants??[];
  expect(variants.some(variant=>variant.shape==='round')).toBe(true);
  expect(variants.some(variant=>variant.max_height===200)).toBe(true);
  // The four host-root screens (Wi-Fi, networks, display, live data) ship five variants to fit the firmware application slot.
  if(variants.length>5)expect(variants.some(variant=>variant.min_width===1800)).toBe(true);
  for(const variant of variants){
   const actions:string[]=[];const ids=new Set<string>();const titles:NodeDefinition[]=[];let icons=0;
   function visit(node:NodeDefinition,siblings:readonly NodeDefinition[]=[]):void{
    if(node.id==='n2')titles.push(node);
    if (node.id === 'demo_mode.label') expect(node.text).toBe('DEMO');
    if (node.id === 'demo_notice') expect(['No commands', 'No machine commands']).toContain(node.text ?? '');
    expect(ids.has(node.id)).toBe(false);ids.add(node.id);if(node.kind==='icon')icons++;if(node.asset)expect(files.some(file=>file.path===node.asset&&file.media_type==='image/png')).toBe(true);if(node.kind==='button'){
     // Expanded menu links and switches paint the text beside the transparent hit target.
     const caption=siblings.some(item=>item.kind==='text'&&item.text&&item.text===node.a11y?.label);
     expect(Boolean(node.asset || node.text || caption), file.path+" "+node.id).toBe(true);
     // A bound button caption supplies the accessible name when the action
     // changes to its confirmation, so the two names stay in sync.
     expect(Boolean(node.a11y?.label || (node.text && node.bindings?.text))).toBe(true);
    }
    for(const list of Object.values(node.events??{}))for(const action of list){expect(['navigate','back','set_state','set_setting']).toContain(action.kind);if(action.kind==='navigate'){expect(['replace','push']).toContain(action.mode);actions.push(action.target);}}
    for(const child of node.children??[])visit(child,node.children);
   }
   visit(variant.root);
   expect(ids.has('demo_mode.label'), file.path).toBe(ids.has('demo_notice'));
   // The smallest round variants intentionally use a text heading without icons.
   if (icons === 0) { expect(variant.shape).toBe('round'); expect(variant.max_height ?? Infinity).toBeLessThanOrEqual(359); }
   else expect(icons).toBeGreaterThanOrEqual(1);
   expect(ids.has('n2')).toBe(true);
   if(file.path==='prepare.yaml' && variant.shape==='round' && (variant.max_height ?? Infinity)<=299){
    expect(titles[0]?.text).toContain('Demo');
    expect(titles[0]?.a11y?.label).toContain('No machine commands');
   }
   if(file.path==='speed-flow.yaml' && variant.max_height===200)expect(titles[0]?.text).toBe('Demo · Speed and flow');
   else if(file.path==='motion.yaml' && variant.shape==='round' && variant.max_height===299){
    expect(titles[0]?.text).toBe('Motion demo');
    expect(titles[0]?.a11y?.label).toBe('Demo motion settings. No machine commands.');
   }
   else if(file.path!=='demo-move-axis.yaml'||variant.shape!=='round')expect(ids.has('n3')).toBe(true);
   if(file.path==='absolute-move.yaml'&&variant.max_height===200){
    // The short layout places the map and its controls side by side.
    for(const id of ['map_and_position','map_tools','map_modes','absolute_arm_map','absolute_work_area','absolute_target_x','absolute_target_y'])
     expect(ids.has(id),file.path+' '+id).toBe(true);
   }else expect(ids.has('n4'),file.path).toBe(true);
   if(file.path==='absolute-move.yaml')expect(actions).toContain('move.yaml');else if(file.path!=='home.yaml')expect(actions).toContain('home.yaml');
  }
 }
});
