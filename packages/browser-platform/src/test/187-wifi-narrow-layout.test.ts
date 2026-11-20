import { expect, it } from 'bun:test';
import { DEFAULT_LIMITS, type ScreenDefinition } from '@smoothie-control/contracts';
import { decode_screen } from '@smoothie-control/core';
import { Driver, config, frame } from '../../../core/src/test/runtime_helpers';

// Exercise the generated shared screen through the same core layout used by hosts.
const authored = Bun.spawnSync(['python3', '-c', `import importlib.util,json,pathlib,yaml
p=pathlib.Path('examples/shared-screens/author.py')
s=importlib.util.spec_from_file_location('shared_author',p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
data=m.build_library(pathlib.Path.cwd())[m.PREFIX+'wifi.yaml'].decode()
print(json.dumps({'screen':yaml.safe_load(data),'yaml':data}))`]);
if (authored.exitCode !== 0) throw new Error(new TextDecoder().decode(authored.stderr));
const output = JSON.parse(new TextDecoder().decode(authored.stdout)) as {screen:ScreenDefinition;yaml:string};
const definition = output.screen;

it('fits the demo Wi-Fi screen reached from printer settings on the long-bar panel', async () => {
 const yaml = await Bun.file('demos/3d-printer/wifi.yaml').text();
 const decoded = decode_screen(new TextEncoder().encode(yaml), DEFAULT_LIMITS, 'wifi.yaml');
 expect(decoded.ok).toBe(true);
 if (!decoded.ok) throw new Error('Demo Wi-Fi screen did not decode');
 const parsed = Bun.spawnSync(['python3', '-c', 'import json,yaml; print(json.dumps(yaml.safe_load(open("demos/3d-printer/wifi.yaml"))))']);
 if (parsed.exitCode !== 0) throw new Error(new TextDecoder().decode(parsed.stderr));
 const demo = JSON.parse(new TextDecoder().decode(parsed.stdout)) as ScreenDefinition;
 const driver = new Driver({viewport:{...config().viewport,width:172,height:640,orientation:'portrait'}});
 let rendered = frame(driver.load(demo));
 const ids = ['wifi_ssid','wifi_password','wifi_enabled','wifi_scan','wifi_connect','wifi_disconnect','wifi_test','wifi_forget'];
 let bottom = 0;
 for (const id of ids) {
  const node = rendered.nodes.find(item => item.id === id);
  if (!node) throw new Error(`Missing control ${id}`);
  expect(node.bounds.width).toBeGreaterThanOrEqual(120);
  expect(node.bounds.x + node.bounds.width).toBeLessThanOrEqual(172);
  expect(node.bounds.y).toBeGreaterThanOrEqual(bottom);
  bottom = node.bounds.y + node.bounds.height;
 }
 const remaining = new Set([...ids, 'compact-17']);
 for (let step = 0; step < 40 && remaining.size; step++) {
  const focused = rendered.nodes.find(node => node.interaction.focused);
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
 const wider = new Driver({viewport:{...config().viewport,width:360,height:640,orientation:'portrait'}});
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
 expect(saved).toBe(output.yaml);
 expect(decode_screen(new TextEncoder().encode(saved), DEFAULT_LIMITS, 'shared/device-v1/responsive/wifi.yaml').ok).toBe(true);
});

it('gives the long-bar Wi-Fi controls readable width without overlapping', () => {
 const driver = new Driver({viewport:{...config().viewport,width:172,height:640,orientation:'portrait'}});
 const rendered = frame(driver.load(definition));
 const controls = ['wifi_ssid','wifi_password','wifi_enabled','wifi_scan','wifi_connect','wifi_disconnect','wifi_test','wifi_forget'].map(id => {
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
 const driver = new Driver({viewport:{...config().viewport,width:360,height:640,orientation:'portrait'}});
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
 const driver = new Driver({viewport:{...config().viewport,width:172,height:640,orientation:'portrait'}});
 let rendered = frame(driver.load(definition));
 const remaining = new Set(['wifi_ssid','wifi_password','wifi_enabled','wifi_scan','wifi_connect','wifi_disconnect','wifi_test','wifi_forget','shared_back']);
 for (let step = 0; step < 40 && remaining.size; step++) {
  const focused = rendered.nodes.find(node => node.interaction.focused);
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
