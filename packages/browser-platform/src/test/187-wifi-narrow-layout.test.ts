import { COMPONENT_REGISTRY } from '@smoothie-control/contracts';
import { expect, it } from 'bun:test';
import { DEFAULT_LIMITS, type ScreenDefinition } from '@smoothie-control/contracts';
import { decode_screen } from '@smoothie-control/core';
import { Driver, config, frame, screen } from '../../../core/src/test/runtime_helpers';

// Exercise the generated shared screen through the same core layout used by hosts.
const authored = Bun.spawnSync(['python3', '-c', `import importlib.util,json,pathlib,yaml
p=pathlib.Path('examples/shared-screens/author.py')
s=importlib.util.spec_from_file_location('shared_author',p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
data=m.build_library(pathlib.Path.cwd())[m.PREFIX+'wifi.yaml'].decode()
print(json.dumps({'screen':yaml.safe_load(data),'yaml':data}))`]);
if (authored.exitCode !== 0) throw new Error(new TextDecoder().decode(authored.stderr));
const output = JSON.parse(new TextDecoder().decode(authored.stdout)) as {screen:ScreenDefinition;yaml:string};
const definition = output.screen;

// Connect, Disconnect and Forget are available only with a saved, connected network; focus passes over them otherwise.
function with_saved_network(driver: Driver): ReturnType<typeof frame> {
 driver.send({kind:'host_root_changed',root:'settings',value:{wifi:{enabled:true,ssid:'Workshop'}}});
 return frame(driver.send({kind:'host_root_changed',root:'network',value:{state:'connected',ssid:'Workshop'}}));
}

it('fits the demo Wi-Fi screen reached from printer settings on the long-bar panel', async () => {
 const yaml = await Bun.file('demos/3d-printer/wifi.yaml').text();
 const decoded = decode_screen(new TextEncoder().encode(yaml), DEFAULT_LIMITS, 'wifi.yaml', {registry:COMPONENT_REGISTRY});
 expect(decoded.ok).toBe(true);
 if (!decoded.ok) throw new Error('Demo Wi-Fi screen did not decode');
 const parsed = Bun.spawnSync(['python3', '-c', 'import json,yaml; print(json.dumps(yaml.safe_load(open("demos/3d-printer/wifi.yaml"))))']);
 if (parsed.exitCode !== 0) throw new Error(new TextDecoder().decode(parsed.stderr));
 const demo = JSON.parse(new TextDecoder().decode(parsed.stdout)) as ScreenDefinition;
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:172,height:640,orientation:'portrait'}});
 driver.load(demo);
 let rendered = with_saved_network(driver);
 const ids = ['wifi_enabled','wifi_scan','wifi_ssid','wifi_password','wifi_connect','wifi_disconnect','wifi_test','wifi_forget'];
 let bottom = 0;
 for (const id of ids) {
  const node = rendered.nodes.find(item => item.id === id);
  if (!node) throw new Error(`Missing control ${id}`);
  expect(node.bounds.width).toBeGreaterThanOrEqual(120);
  expect(node.bounds.x + node.bounds.width).toBeLessThanOrEqual(172);
  expect(node.bounds.y).toBeGreaterThanOrEqual(bottom);
  bottom = node.bounds.y + node.bounds.height;
 }
 const footer_ids = ['Back', 'Home'].map(label => {
  const button = rendered.nodes.find(node => node.kind === 'button' && node.text === label);
  if (!button) throw new Error(`Missing Wi-Fi footer button ${label}`);
  return button.id;
 });
 const remaining = new Set([...ids, ...footer_ids]);
 for (let step = 0; step < 40 && remaining.size; step++) {
  const hit = rendered.nodes.find(node => node.interaction.focused);
  const focused = hit && { ...hit, id: hit.id.replace(/\.hit$/, '') };
  if (focused && remaining.has(focused.id)) {
   expect(focused.clip.width).toBeGreaterThan(0);
   expect(focused.clip.height).toBeGreaterThan(0);
   expect(focused.bounds.y).toBeGreaterThanOrEqual(focused.clip.y);
   expect(focused.bounds.y + focused.bounds.height).toBeLessThanOrEqual(focused.clip.y + focused.clip.height);
   remaining.delete(focused.id);
  }
  rendered = frame(driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+1,repeat:false}}));
 }
 expect([...remaining]).toEqual([]);
 driver.runtime.dispose();
 const wider = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:360,height:640,orientation:'portrait'}});
 const wideFrame = frame(wider.load(demo));
 const enabled = wideFrame.nodes.find(node => node.id === 'wifi_enabled');
 const scan = wideFrame.nodes.find(node => node.id === 'wifi_scan');
 if (!enabled || !scan) throw new Error('Missing Wi-Fi controls');
 expect(enabled.bounds.width).toBeGreaterThanOrEqual(120);
 expect(scan.bounds.width).toBeGreaterThanOrEqual(120);
 expect(scan.bounds.y).toBe(enabled.bounds.y);
 expect(scan.bounds.x).toBeGreaterThanOrEqual(enabled.bounds.x + enabled.bounds.width);
 wider.runtime.dispose();
});

it('ships the authored Wi-Fi screen and decodes it within production limits', async () => {
 const saved = await Bun.file('examples/shared-screens/device-v1/responsive/wifi.yaml').text();
 expect(saved.replace(/^# --- screen notes ---\n(?:# .*\n)*?# --- end screen notes ---\n/u,'')).toBe(output.yaml);
 expect(decode_screen(new TextEncoder().encode(saved), DEFAULT_LIMITS, 'shared/device-v1/responsive/wifi.yaml', {registry:COMPONENT_REGISTRY}).ok).toBe(true);
});

it('reveals shared Wi-Fi controls on the smallest round display', () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 160, height: 160, shape: 'round', orientation: 'portrait' } });
 let rendered = frame(driver.load(definition));
 const ids = ['wifi_enabled', 'wifi_scan', 'wifi_ssid', 'wifi_password', 'wifi_connect', 'wifi_disconnect', 'wifi_test', 'wifi_forget', 'shared_back'];
 const remaining = new Set(ids.filter(id => rendered.nodes.some(node => node.id === id && node.interaction.enabled)));
 expect(remaining.has('wifi_scan')).toBe(true);
 expect(remaining.has('shared_back')).toBe(true);
 for (let step = 0; step < 60 && remaining.size; step++) {
  const found = rendered.nodes.find(node => node.interaction.focused && remaining.has(node.id.replace(/\.hit$/, "")));
  const focused = found && { ...found, id: found.id.replace(/\.hit$/, "") };
  if (focused && focused.clip.width >= focused.bounds.width - 1 && focused.clip.height >= focused.bounds.height - 1) remaining.delete(focused.id);
  rendered = frame(driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+1,repeat:false}}));
 }
 driver.runtime.dispose();
 expect([...remaining]).toEqual([]);
});

it('reveals every shared display setting and Back across the small round boundary', async () => {
 const path = 'examples/shared-screens/device-v1/responsive/display-settings.yaml';
 const parsed = Bun.spawnSync(['python3', '-c', `import json,yaml; print(json.dumps(yaml.safe_load(open('${path}'))))`]);
 if (parsed.exitCode !== 0) throw new Error(new TextDecoder().decode(parsed.stderr));
 const display = JSON.parse(new TextDecoder().decode(parsed.stdout)) as ScreenDefinition;
 for (const size of [160, 200, 201, 240]) {
  const driver = new Driver({registry:COMPONENT_REGISTRY, viewport: { ...config().viewport, width: size, height: size, shape: 'round', orientation: 'portrait' } });
  try {
  let rendered = frame(driver.load(display));
  const remaining = new Set(['brightness', 'screen_timeout', 'sound_enabled', 'shared_back']);
  for (let step = 0; step < 40 && remaining.size; step++) {
   const found = rendered.nodes.find(node => node.interaction.focused && remaining.has(node.id.replace(/\.hit$/, "")));
  const focused = found && { ...found, id: found.id.replace(/\.hit$/, "") };
   if (focused && focused.clip.width >= focused.bounds.width - 1 && focused.clip.height >= focused.bounds.height - 1) remaining.delete(focused.id);
   rendered = frame(driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+1,repeat:false}}));
  }
  expect([...remaining]).toEqual([]);
  } finally {
   driver.runtime.dispose();
  }
 }
});

it('returns from shared Wi-Fi to its caller on the smallest round display', () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 160, height: 160, shape: 'round', orientation: 'portrait' } });
 driver.load(screen('caller', [{id:'caller_action',kind:'button',text:'Settings',a11y:{label:'Settings'}}]));
 const caller = frame(driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+1,repeat:false}}));
 expect(caller.nodes.some(node => node.id === 'caller_action' && node.interaction.focused)).toBe(true);
 let rendered = frame(driver.load(definition));
 for (let step = 0; step < 60 && !rendered.nodes.some(node => node.id === 'shared_back' && node.interaction.focused); step++) {
  rendered = frame(driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+1,repeat:false}}));
 }
 expect(rendered.nodes.some(node => node.id === 'shared_back' && node.interaction.focused)).toBe(true);
 const returned = frame(driver.send({kind:'input',event:{kind:'activate',source:'button',timestamp:driver.now+1,repeat:false}}));
 expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
 expect(returned.nodes.some(node => node.id === 'caller_action' && node.interaction.focused)).toBe(true);
 driver.runtime.dispose();
});

it('returns from shared Wi-Fi by touch on the smallest round display', () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 160, height: 160, shape: 'round', orientation: 'portrait' } });
 driver.load(screen('caller', [{id:'caller_action',kind:'button',text:'Settings',a11y:{label:'Settings'}}]));
 driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+1,repeat:false}});
 const rendered = frame(driver.load(definition));
 const back = rendered.nodes.find(node => node.id === 'shared_back');
 if (!back || back.clip.width <= 0 || back.clip.height <= 0) throw new Error('Wi-Fi Back is not visible');
 const x = back.clip.x + back.clip.width / 2, y = back.clip.y + back.clip.height / 2;
 driver.send({kind:'input',event:{kind:'pointer_down',source:'touch',timestamp:driver.now+1,repeat:false,id:1,x,y}});
 const returned = frame(driver.send({kind:'input',event:{kind:'pointer_up',source:'touch',timestamp:driver.now+1,repeat:false,id:1,x,y}}));
 expect(driver.runtime.get_snapshot().stack_depth).toBe(1);
 expect(returned.nodes.some(node => node.id === 'caller_action')).toBe(true);
 driver.runtime.dispose();
});

it('keeps Wi-Fi connection outcomes visible on the smallest round display', () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 160, height: 160, shape: 'round', orientation: 'portrait' } });
 driver.load(definition);
 for (const [state, expected] of [['connecting','Connecting...'], ['failed','Connection failed'], ['no_credentials','No network chosen'], ['disconnected','Disconnected'], ['connected','Connected']] as const) {
  const rendered = frame(driver.send({kind:'host_root_changed',root:'network',value:{state}}));
  const status = rendered.nodes.find(node => node.id === 'wifi_state_text');
  expect(status?.text).toBe(expected);
  expect(status?.clip.width).toBeGreaterThan(0);
  expect(status?.clip.height).toBeGreaterThan(0);
  if (!status) throw new Error('Wi-Fi status is missing');
  expect(status.clip.width).toBeGreaterThanOrEqual(status.bounds.width - 1);
  expect(status.clip.height).toBeGreaterThanOrEqual(status.bounds.height - 1);
 }
 driver.runtime.dispose();
});

it('gives the long-bar Wi-Fi controls readable width without overlapping', () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:172,height:640,orientation:'portrait'}});
 const rendered = frame(driver.load(definition));
 const controls = ['wifi_enabled','wifi_scan','wifi_ssid','wifi_password','wifi_connect','wifi_disconnect','wifi_test','wifi_forget'].map(id => {
  const node = rendered.nodes.find(item => item.id === id);
  if (!node) throw new Error(`Missing control ${id}`);
  expect(node.bounds.width).toBeGreaterThanOrEqual(120);
  expect(node.bounds.x).toBeGreaterThanOrEqual(0);
  expect(node.bounds.x + node.bounds.width).toBeLessThanOrEqual(172);
  return node.bounds;
 });
 for (let i = 1; i < controls.length; i++) {
  const previous = controls[i-1]!, current = controls[i]!;
  expect(current.y).toBeGreaterThanOrEqual(previous.y + previous.height);
 }
 driver.runtime.dispose();
});

it('keeps paired Wi-Fi controls side by side when there is sufficient width', () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:360,height:640,orientation:'portrait'}});
 const rendered = frame(driver.load(definition));
 const enabled = rendered.nodes.find(node => node.id === 'wifi_enabled');
 const scan = rendered.nodes.find(node => node.id === 'wifi_scan');
 if (!enabled || !scan) throw new Error('Missing Wi-Fi controls');
 expect(enabled.bounds.width).toBeGreaterThanOrEqual(120);
 expect(scan.bounds.width).toBeGreaterThanOrEqual(120);
 expect(scan.bounds.y).toBe(enabled.bounds.y);
 expect(scan.bounds.x).toBeGreaterThanOrEqual(enabled.bounds.x + enabled.bounds.width);
 driver.runtime.dispose();
});

it('reveals each Wi-Fi control and Back when focus moves through the narrow screen', () => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:172,height:640,orientation:'portrait'}});
 driver.load(definition);
 let rendered = with_saved_network(driver);
 const remaining = new Set(['wifi_ssid','wifi_password','wifi_enabled','wifi_scan','wifi_connect','wifi_disconnect','wifi_test','wifi_forget','shared_back']);
 for (let step = 0; step < 40 && remaining.size; step++) {
  const hit = rendered.nodes.find(node => node.interaction.focused);
  const focused = hit && { ...hit, id: hit.id.replace(/\.hit$/, '') };
  if (focused && remaining.has(focused.id)) {
   expect(focused.clip.width).toBeGreaterThan(0);
   expect(focused.clip.height).toBeGreaterThan(0);
   expect(focused.bounds.y).toBeGreaterThanOrEqual(focused.clip.y);
   expect(focused.bounds.y + focused.bounds.height).toBeLessThanOrEqual(focused.clip.y + focused.clip.height);
   remaining.delete(focused.id);
  }
  rendered = frame(driver.send({kind:'input',event:{kind:'focus_next',source:'button',timestamp:driver.now+1,repeat:false}}));
 }
 expect([...remaining]).toEqual([]);
 driver.runtime.dispose();
});

it('distinguishes radio telemetry from the requested Wi-Fi action', async () => {
 for (const path of ['demos/3d-printer/wifi.yaml', 'examples/shared-screens/device-v1/responsive/wifi.yaml']) {
  const yaml = await Bun.file(path).bytes();
  const driver = new Driver({registry:COMPONENT_REGISTRY});
  const caption = (effects: ReturnType<Driver['send']>, id: string) =>
   frame(effects).nodes.find(node => node.id === id)?.text;
  const switched = (effects: ReturnType<Driver['send']>) => {
   const nodes = frame(effects).nodes;
   const on = nodes.some(node => node.id === 'wifi_enabled.thumb_on');
   expect(nodes.some(node => node.id === 'wifi_enabled.thumb')).toBe(!on);
   return on;
  };
  try {
   const start = driver.send({kind:'start',entry_screen:'wifi.yaml',interface_id:'wifi-test'});
   const read = start.find(effect => effect.kind === 'read_content');
   if (!read) throw new Error('Wi-Fi content request missing');
   const initial = driver.send({kind:'content_loaded',key:read.key,path:read.path,bytes:yaml});
   expect(caption(initial, 'wifi_state_text')).toBe('Status unknown');
   expect(switched(initial)).toBe(true);
   const off = driver.send({kind:'host_root_changed',root:'network',value:{state:'off'}});
   expect(caption(off, 'wifi_state_text')).toBe('Radio off');
   expect(switched(off)).toBe(true);
   const disabled = driver.send({kind:'host_root_changed',root:'settings',value:{wifi:{enabled:false}}});
   expect(switched(disabled)).toBe(false);
   const connected = driver.send({kind:'host_root_changed',root:'network',value:{state:'connected'}});
   expect(caption(connected, 'wifi_state_text')).toBe('Connected');
   expect(switched(connected)).toBe(false);
  } finally {
   driver.runtime.dispose();
  }
 }
});
