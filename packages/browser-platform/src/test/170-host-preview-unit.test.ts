import { it, expect } from 'bun:test';
import { COMPONENT_REGISTRY, type CoreEffect, type JsonValue } from '@smoothie-control/contracts';
import { HostPreview, STORAGE_KEY, PREVIEW_NETWORKS, type HostPreviewPorts, type SettingRejection } from '../composition/host_preview';
import { Driver } from '../../../core/src/test/runtime_helpers';

type JsonObject = {readonly [key: string]: JsonValue};
interface Emission {readonly root: string; readonly value: JsonObject; readonly rejected?: readonly SettingRejection[]}

/** Deterministic timers: nothing fires until `advance` moves the fake clock past its deadline. */
function harness(options: {storage?: Map<string, string> | 'blocked'; fetch?: HostPreviewPorts['fetch']} = {}) {
 let now = 0;let next_handle = 1;
 const timers = new Map<number, {at: number; callback: () => void}>();
 const emitted: Emission[] = [];
 const store = options.storage instanceof Map ? options.storage : new Map<string, string>();
 const storage: HostPreviewPorts['storage'] = options.storage === 'blocked' ? {getItem() {throw new Error('blocked');}, setItem() {throw new Error('blocked');}, removeItem() {throw new Error('blocked');}}
  : {getItem: key => store.get(key) ?? null, setItem: (key, value) => {store.set(key, value);}, removeItem: key => {store.delete(key);}};
 const preview = new HostPreview({
  storage, now_ms: () => now, epoch_ms: () => 1_700_000_000_000 + now,
  emit: (root, value, rejected) => {emitted.push({root, value, ...(rejected ? {rejected} : {})});},
  ...(options.fetch ? {fetch: options.fetch} : {}),
  set_timeout: (callback, delay) => {const handle = next_handle++;timers.set(handle, {at: now + delay, callback});return handle;},
  clear_timeout: handle => {timers.delete(handle as number);},
 });
 /** Run due timers in order, advancing the clock to each deadline. */
 async function advance(ms: number): Promise<void> {
  const end = now + ms;
  for (;;) {
   const due = [...timers.entries()].filter(([, timer]) => timer.at <= end).sort((a, b) => a[1].at - b[1].at)[0];
   if (!due) break;
   timers.delete(due[0]);now = Math.max(now, due[1].at);due[1].callback();
   for (let turn = 0; turn < 10; turn++) await Promise.resolve();
  }
  now = end;
  for (let turn = 0; turn < 10; turn++) await Promise.resolve();
 }
 const last = (root: string) => [...emitted].reverse().find(item => item.root === root);
 return {preview, advance, emitted, store, last};
}
const online_fixture = async (h: ReturnType<typeof harness>, password = 'workshop-pass') => {
 h.preview.start();
 h.preview.write_setting('wifi.ssid', 'Workshop WiFi');
 h.preview.write_setting('wifi.password', password);
 await h.advance(800 + 1500 + 1200 + 10);
};

it('should emit defaults, validate against the registry and reject bad writes without persisting them', () => {
 const h = harness();
 h.preview.start();
 expect(h.last('settings')?.value).toMatchObject({display: {brightness: 80, timeout_s: 0}, sound: {enabled: true}, wifi: {enabled: true, ssid: '', password: ''}, available: true});
 h.preview.write_setting('display.brightness', 40);
 expect(h.last('settings')?.value).toMatchObject({display: {brightness: 40}});
 expect(JSON.parse(h.store.get(STORAGE_KEY)!)['display.brightness']).toBe(40);
 for (const [key, value, text] of [['display.brightness', 3, 'between 5 and 100'], ['display.brightness', 'high', 'must be a number'], ['sound.enabled', 1, 'true or false'], ['wifi.ssid', 'x'.repeat(33), '0 to 32'], ['wifi.password', 'x'.repeat(64), '0 to 63'], ['network.hostname', 'bad name!', 'not allowed'], ['unknown.key', 1, 'unknown setting']] as const) {
  h.preview.write_setting(key, value);
  const reply = h.last('settings')!;
  expect(reply.rejected?.[0]?.key).toBe(key);
  expect(reply.rejected?.[0]?.message).toContain(text);
 }
 expect((h.last('settings')!.value as JsonObject).display).toMatchObject({brightness: 40});
 expect(JSON.parse(h.store.get(STORAGE_KEY)!)['display.brightness']).toBe(40);
});

it('should restore persisted values, ignore invalid stored entries and survive blocked storage', () => {
 const stored = new Map([[STORAGE_KEY, JSON.stringify({'display.brightness': 55, 'wifi.ssid': 'Garage', 'sound.enabled': 'loud', 'bogus.key': 1})]]);
 const restored = harness({storage: stored});
 restored.preview.start();
 expect(restored.last('settings')?.value).toMatchObject({display: {brightness: 55}, wifi: {ssid: 'Garage'}, sound: {enabled: true}});
 const blocked = harness({storage: 'blocked'});
 blocked.preview.start();
 expect(blocked.last('settings')?.value).toMatchObject({available: false, display: {brightness: 80}});
 blocked.preview.write_setting('display.brightness', 30);
 expect(blocked.last('settings')?.value).toMatchObject({available: false, display: {brightness: 30}});
 const corrupt = harness({storage: new Map([[STORAGE_KEY, '{not json']])});
 corrupt.preview.start();
 expect(corrupt.last('settings')?.value).toMatchObject({display: {brightness: 80}});
});

it('should publish and persist input declarations without accepting invalid modes', () => {
 const h = harness();
 h.preview.start();
 expect(h.last('settings')?.value).toMatchObject({inputs: {keyboard: 'auto', touch: 'auto'}});
 h.preview.write_setting('inputs.keyboard', 'available');
 h.preview.write_setting('inputs.touch', 'unavailable');
 h.preview.write_setting('inputs.keyboard', true);
 expect(h.last('settings')?.rejected?.[0]?.key).toBe('inputs.keyboard');
 expect(h.last('settings')?.value).toMatchObject({inputs: {keyboard: 'available', touch: 'unavailable'}});
 const reopened = harness({storage: h.store});
 reopened.preview.start();
 expect(reopened.last('settings')?.value).toMatchObject({inputs: {keyboard: 'available', touch: 'unavailable'}});
});

it('should cycle off, no credentials, connecting, connected and online with a strongest-first network list', async () => {
 const h = harness();
 h.preview.write_setting('wifi.enabled', false);
 h.preview.start();
 expect(h.last('network')?.value).toMatchObject({state: 'off', internet: 'unknown', scanning: false});
 h.preview.write_setting('wifi.enabled', true);
 await h.advance(800 + 5);
 expect(h.last('network')?.value).toMatchObject({state: 'no_credentials'});
 h.preview.write_setting('wifi.ssid', 'Workshop WiFi');
 h.preview.write_setting('wifi.password', 'workshop-pass');
 await h.advance(805);
 expect(h.last('network')?.value).toMatchObject({state: 'connecting', ssid: 'Workshop WiFi'});
 await h.advance(1500);
 expect(h.last('network')?.value).toMatchObject({state: 'connected', ssid: 'Workshop WiFi', rssi: -48, internet: 'checking'});
 await h.advance(1200);
 const network = h.last('network')!.value;
 expect(network).toMatchObject({state: 'connected', internet: 'online'});
 expect(String(network.ip)).toMatch(/^192\.0\.2\.\d+$/);
 const list = network.networks as readonly {ssid: string; rssi: number}[];
 expect(list.length).toBe(PREVIEW_NETWORKS.length);
 expect(list.map(item => item.rssi)).toEqual([...list.map(item => item.rssi)].sort((a, b) => b - a));
 expect(list.length).toBeLessThanOrEqual(16);
});

it('should debounce typing, fail on a short password for a secure network or an unknown network name, and honour overrides', async () => {
 const h = harness();
 h.preview.start();
 h.preview.write_setting('wifi.ssid', 'Workshop WiFi');
 h.preview.write_setting('wifi.password', 'short');
 const before = h.emitted.filter(item => item.root === 'network').length;
 await h.advance(805 + 1505);
 expect(h.emitted.filter(item => item.root === 'network').length - before).toBe(2);
 expect(h.last('network')?.value).toMatchObject({state: 'failed', error: 'Wrong password (simulated)'});
 expect(h.last('network')?.value).not.toHaveProperty('rssi');
 h.preview.write_setting('wifi.ssid', 'Open Guest Nowhere');
 await h.advance(805 + 1505);
 expect(h.last('network')?.value).toMatchObject({state: 'failed', error: 'Network not found (simulated)'});
 h.preview.write_setting('wifi.ssid', 'Guest');
 await h.advance(805 + 1505 + 1205);
 expect(h.last('network')?.value).toMatchObject({state: 'connected', internet: 'online', ssid: 'Guest'});
 h.preview.set_network_override('offline');
 await h.advance(1505 + 1205);
 expect(h.last('network')?.value).toMatchObject({state: 'connected', internet: 'offline'});
 h.preview.set_network_override('failed');
 await h.advance(1505);
 expect(h.last('network')?.value).toMatchObject({state: 'failed', error: 'Simulated connection failure'});
 h.preview.set_network_override('auto');
 await h.advance(1505 + 1205);
 expect(h.last('network')?.value).toMatchObject({state: 'connected', internet: 'online'});
});

it('should disconnect and reconnect the simulated network and forget its saved name', async () => {
 const h = harness();
 await online_fixture(h);
 const credentials = h.store.get(STORAGE_KEY);
 h.preview.write_setting('network.disconnect', true);
 await h.advance(3500);
 expect(h.last('network')?.value).toMatchObject({state: 'disconnected', ssid: 'Workshop WiFi', internet: 'unknown'});
 expect(h.store.get(STORAGE_KEY)).toBe(credentials);
 h.preview.write_setting('network.connect', true);
 await h.advance(2700);
 expect(h.last('network')?.value).toMatchObject({state: 'connected', internet: 'online'});
 h.preview.write_setting('wifi.password', '');
 h.preview.write_setting('wifi.ssid', '');
 await h.advance(800);
 expect(h.last('network')?.value).toMatchObject({state: 'no_credentials'});
 expect(JSON.parse(h.store.get(STORAGE_KEY)!)['wifi.ssid']).toBe('');
 h.preview.dispose();
});

it('should report the synthetic internet test and invalidate it on disconnect', async () => {
 const h = harness({fetch: () => Promise.reject(new Error('blocked'))});
 await online_fixture(h);
 h.preview.write_setting('network.test', true);
 expect(h.last('live')?.value).toMatchObject({ip_test: 'checking', source: 'preview-mock'});
 await h.advance(1200);
 expect(h.last('live')?.value).toMatchObject({ip_test: 'success', public_ip: '198.51.100.10', source: 'preview-mock'});
 h.preview.write_setting('network.test', true);
 h.preview.write_setting('network.disconnect', true);
 await h.advance(1200);
 expect(h.last('live')?.value).not.toHaveProperty('ip_test');
 expect(h.last('live')?.value).not.toHaveProperty('public_ip');
 h.preview.write_setting('network.test', true);
 await h.advance(1200);
 expect(h.last('live')?.value).toMatchObject({ip_test: 'failure', ip_test_error: 'Simulated network is offline'});
 expect(h.last('live')?.value).not.toHaveProperty('public_ip');
 h.preview.dispose();
});

it('should use the labelled mock orbit when the fetch is blocked and poll again every ten seconds', async () => {
 const h = harness({fetch: () => Promise.reject(new Error('mixed content'))});
 await online_fixture(h);
 const first = h.last('live')!.value;
 expect(first).toMatchObject({status: 'ok', source: 'preview-mock', people_in_space: 7});
 expect(Math.abs(Number(first.iss_lat))).toBeLessThanOrEqual(51.6);
 expect(Math.abs(Number(first.iss_lon))).toBeLessThanOrEqual(180);
 expect(h.preview.state().live_source).toBe('preview-mock');
 const count = h.emitted.filter(item => item.root === 'live').length;
 await h.advance(10_010);
 expect(h.emitted.filter(item => item.root === 'live').length).toBeGreaterThan(count);
});

it('should report real open-notify data when the fetch works and stop live polling when disabled or offline', async () => {
 const fetched: string[] = [];
 const h = harness({fetch: async url => {fetched.push(url);return {ok: true, json: async () => url.includes('iss-now') ? {iss_position: {latitude: '12.5', longitude: '-45.25'}, timestamp: 1_700_000_123, message: 'success'} : {number: 9, people: []}};}});
 await online_fixture(h);
 expect(h.last('live')?.value).toMatchObject({status: 'ok', source: 'open-notify', iss_lat: 12.5, iss_lon: -45.25, iss_time: 1_700_000_123, people_in_space: 9});
 expect(fetched).toEqual(['http://api.open-notify.org/iss-now.json', 'http://api.open-notify.org/astros.json']);
 h.preview.write_setting('live.enabled', false);
 expect(h.last('live')?.value).toEqual({status: 'idle'});
 const polled = fetched.length;
 await h.advance(30_000);
 expect(fetched.length).toBe(polled);
 h.preview.write_setting('live.enabled', true);
 await h.advance(10);
 expect(h.last('live')?.value).toMatchObject({status: 'ok'});
 h.preview.set_network_override('offline');
 await h.advance(1505 + 1205);
 expect(h.last('live')?.value).toEqual({status: 'idle'});
});

it('should reset to defaults and remove the stored copy', async () => {
 const h = harness();
 h.preview.start();
 h.preview.write_setting('display.brightness', 20);
 h.preview.set_network_override('failed');
 h.preview.reset_settings();
 expect(h.last('settings')?.value).toMatchObject({display: {brightness: 80}});
 expect(h.preview.state().network_override).toBe('auto');
 expect(h.store.has(STORAGE_KEY)).toBe(false);
 h.preview.dispose();
 const count = h.emitted.length;
 h.preview.write_setting('display.brightness', 10);
 await h.advance(20_000);
 expect(h.emitted.length).toBe(count);
});

// The real demo screens, driven through the shared core with this preview as the host.
const root = new URL('../../../../demos/3d-printer/', import.meta.url);
async function demo_driver(path: string, h: ReturnType<typeof harness>) {
 const driver = new Driver({registry:COMPONENT_REGISTRY});
 const bytes = new Uint8Array(await Bun.file(new URL(path, root)).arrayBuffer());
 const effects: CoreEffect[] = [...driver.send({kind: 'start', interface_id: 'demo', entry_screen: path})];
 const read = effects.find(effect => effect.kind === 'read_content');
 if (!read || read.kind !== 'read_content') throw new Error('Expected content read');
 for (const item of h.emitted) driver.send({kind: 'host_root_changed', root: item.root as 'settings', value: item.value});
 const loaded = driver.send({kind: 'content_loaded', key: read.key, path: read.path, bytes});
 return {driver, loaded};
}
const texts = (effects: readonly CoreEffect[]): Record<string, string | undefined> => {
 const render = [...effects].reverse().find(effect => effect.kind === 'render');
 if (!render || render.kind !== 'render') throw new Error('Expected a frame');
 return Object.fromEntries(render.frame.nodes.map(node => [node.id, node.text]));
};
/** Move focus with the same next-control input a panel button sends, then activate the focused control. */
const activate = (driver: Driver, node_id: string): readonly CoreEffect[] => {
 for (let step = 0; step < 60; step++) {
  const effects = driver.send({kind: 'input', event: {kind: 'focus_next', source: 'button', timestamp: driver.now + 1, repeat: false}});
  const render = [...effects].reverse().find(effect => effect.kind === 'render');
  if (render?.kind === 'render' && render.frame.nodes.some(node => node.id === node_id && node.interaction.focused))
   return driver.send({kind: 'input', event: {kind: 'activate', source: 'button', timestamp: driver.now + 1, repeat: false}});
 }
 throw new Error(`Could not focus ${node_id}`);
};

it('should run a simulated scan for the network.scan command key without storing it', async () => {
 const h = harness();
 await online_fixture(h);
 h.preview.write_setting('network.scan', true);
 expect(h.last('network')?.value).toMatchObject({scanning: true});
 expect(h.last('settings')?.rejected).toBeUndefined();
 expect(JSON.stringify(h.last('settings')?.value)).not.toContain('scan');
 await h.advance(1300);
 expect(h.last('network')?.value).toMatchObject({scanning: false, state: 'connected'});
 expect((h.last('network')?.value as {networks: unknown[]}).networks.length).toBe(PREVIEW_NETWORKS.length);
});

it('should render the Wi-Fi demo screen from the simulated roots and write wifi.enabled through set_setting', async () => {
 const h = harness();
 await online_fixture(h);
 const {driver, loaded} = await demo_driver('wifi.yaml', h);
 const shown = texts(loaded);
 expect(shown['wifi_ssid_text']).toContain('Workshop WiFi');
 expect(JSON.stringify(shown)).toContain('Wi-Fi');
 const effects = activate(driver, 'wifi_enabled.hit');
 const write = effects.find(effect => effect.kind === 'setting_write');
 expect(write).toMatchObject({kind: 'setting_write', key: 'wifi.enabled', value: false});
 if (write?.kind === 'setting_write') h.preview.write_setting(write.key, write.value);
 expect(h.last('settings')?.value).toMatchObject({wifi: {enabled: false}});
 await h.advance(805);
 expect(h.last('network')?.value).toMatchObject({state: 'off'});
});

it('should ask the host to scan from the Scan button before opening the list', async () => {
 const h = harness();
 await online_fixture(h);
 const {driver} = await demo_driver('wifi.yaml', h);
 const effects = activate(driver, 'wifi_scan');
 expect(effects.find(effect => effect.kind === 'setting_write')).toMatchObject({key: 'network.scan', value: true});
});

it('should write the chosen network name from the scan list screen, one row per network', async () => {
 const h = harness();
 await online_fixture(h);
 /** The scan list returns through history, so enter it using the authored Wi-Fi action. */
 const open_scan = async () => {
  const {driver} = await demo_driver('wifi.yaml', h);
  const read = activate(driver, 'wifi_scan').find(effect => effect.kind === 'read_content');
  if (!read || read.path !== 'wifi-networks.yaml') throw new Error('Expected the Wi-Fi network list');
  const bytes = new Uint8Array(await Bun.file(new URL(read.path, root)).arrayBuffer());
  const loaded = driver.send({kind: 'content_loaded', key: read.key, path: read.path, bytes});
  return {driver, loaded};
 };
 const {driver} = await open_scan();
 // An open network also clears the stored password.
 const second = activate(driver, 'network_slot_1');
 // The two writes are independent settings; their order is not part of the contract.
 expect([...second.filter(effect => effect.kind === 'setting_write')].sort((a, b) => String((a as {key: string}).key).localeCompare(String((b as {key: string}).key)))).toMatchObject([{key: 'wifi.password', value: ''}, {key: 'wifi.ssid', value: PREVIEW_NETWORKS[1]!.ssid}]);
 expect(driver.runtime.get_snapshot().screen_id).toBe('wifi');
 // The list scrolls continuously (one row per network, no page buttons): the third network has its own row.
 const scrolled = await open_scan();
 expect(texts(scrolled.loaded)['network_slot_2']).toContain(PREVIEW_NETWORKS[2]!.ssid);
 const third = activate(scrolled.driver, 'network_slot_2');
 expect(third.find(effect => effect.kind === 'setting_write' && effect.key === 'wifi.ssid')).toMatchObject({value: PREVIEW_NETWORKS[2]!.ssid});
});

it('should show a needs-internet state and then live data on the ISS screen', async () => {
 const h = harness({fetch: () => Promise.reject(new Error('blocked'))});
 h.preview.start();
 const offline = await demo_driver('live-iss.yaml', h);
 expect(Object.values(texts(offline.loaded)).join('|')).toContain('internet');
 const online = harness({fetch: () => Promise.reject(new Error('blocked'))});
 await online_fixture(online);
 const {loaded} = await demo_driver('live-iss.yaml', online);
 const shown = texts(loaded);
 expect(shown['iss_latitude']).toBeDefined();
 expect(shown['iss_latitude']).not.toBe('');
});

it('should restore authoritative settings for rejected interface commands without persisting them',()=>{
 const h=harness();h.preview.start();h.preview.write_setting('display.brightness',55);
 const stored=h.store.get(STORAGE_KEY);
 for(const value of ['',true,{},'unknown-family'] as JsonValue[]){
  h.preview.write_setting('interface.select',value);
  expect(h.last('settings')?.rejected?.[0]?.key).toBe('interface.select');
  expect(h.last('settings')?.value.interface).toBeUndefined();
  expect(h.store.get(STORAGE_KEY)).toBe(stored);
 }
 h.preview.dispose();
});

it('keeps secure network selection distinct from a failed password attempt', async () => {
 const h=harness();
 h.preview.start();
 h.preview.write_setting('wifi.ssid','Workshop WiFi');
 await h.advance(805+1505);
 expect(h.last('network')?.value).toMatchObject({state:'no_credentials',ssid:'Workshop WiFi'});
});
it('accepts the same reduced motion preference as the physical panel', () => {
 const h=harness();
 h.preview.start();
 h.preview.write_setting('display.reduced_motion',true);
 expect(h.last('settings')?.value).toMatchObject({display:{reduced_motion:true}});
});
