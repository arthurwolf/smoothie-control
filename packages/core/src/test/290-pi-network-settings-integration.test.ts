import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type JsonValue, type RenderFrame } from "@smoothie-control/contracts";
import { authored_screen_bytes, config, Driver, frame, screen } from "./runtime_helpers";

it("keeps controller status time separate from later telemetry in the browser engine", () => {
 const driver = new Driver();
 try {
  driver.load(screen("status-time", [{id: "status-time-value", kind: "text", text: "Waiting",
   bindings: {text: 'concat("Status ", machine.status_observed_at ?? -1)'}}]));
  const updated = frame(driver.send({kind: "machine_snapshot", snapshot: {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 30,
   status_observed_at: 20, capabilities: {}, axes: {}, outputs: {}, temperatures: {},
   job: {state: "idle"}, alarms: [],
  }}));
  expect(updated.nodes.find(node => node.id === "status-time-value")?.text).toBe("Status 20");
 } finally { driver.runtime.dispose(); }
});

/** Load the packaged screen through the public runtime and authored source path. */
async function open_screen(driver: Driver, name: string): Promise<RenderFrame> {
 const path = `shared/device-v1/responsive/${name}.yaml`;
 const request = driver.send({kind: "start", interface_id: "printer", entry_screen: path})
  .find(effect => effect.kind === "read_content");
 if (!request) throw new Error(`Missing ${name} screen request`);
 return frame(driver.send({kind: "content_loaded", key: request.key, path, bytes: await authored_screen_bytes(request)}));
}

/** Load one printer-demo screen directly from its authored YAML source. */
async function open_demo_screen(driver: Driver, name: string): Promise<RenderFrame> {
 const path = `${name}.yaml`;
 const request = driver.send({kind: "start", interface_id: "printer", entry_screen: path})
  .find(effect => effect.kind === "read_content");
 if (!request) throw new Error(`Missing demo ${name} screen request`);
 const bytes = await Bun.file(new URL(`../../../../demos/3d-printer/${path}`, import.meta.url)).bytes();
 const effects = driver.send({kind: "content_loaded", key: request.key, path, bytes});
 const diagnostics = effects.filter(effect => effect.kind === "diagnostic");
 if (diagnostics.length) throw new Error(`Could not load demo ${name}: ${diagnostics.map(effect => effect.kind === "diagnostic" ? effect.error.message : "").join("; ")}`);
 return frame(effects);
}

/** Load a machine-family shared screen from the authored source tree. */
async function open_shared_screen(driver: Driver, name: string): Promise<RenderFrame> {
 const cycle = name.replace(/_(extra|geometry)$/, "");
 driver.send({kind: "machine_snapshot", snapshot: {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  axes: {}, outputs: {}, temperatures: {}, job: {state: "idle"}, alarms: [],
  capabilities: {probe_cycle: true, probe_qualified_only: true, probe_search: true,
   "probe_search.X": true, "probe_search.Y": true, "probe_search.Z": true, "probe_sample.Z": true,
   [`probe_supported.${cycle}`]: true},
  interface_profile: {status: "ready", source: "fixture", printer: false, cnc: true, laser: false,
   plotter: false, lathe: false, extruder: false, heated_bed: false, spindle: false, probe: true,
   fan: false, hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
   hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "", tool_count: 0, unmapped_count: 0},
 }});
 const path = `shared/machine-v1/probing/${name}.yaml`;
 const request = driver.send({kind: "start", interface_id: "printer", entry_screen: path})
  .find(effect => effect.kind === "read_content");
 if (!request || request.kind !== "read_content") throw new Error(`Missing shared ${name} screen request`);
 const effects = driver.send({kind: "content_loaded", key: request.key, path, bytes: await authored_screen_bytes(request)});
 const diagnostics = effects.filter(effect => effect.kind === "diagnostic");
 if (diagnostics.length) throw new Error(`Could not load shared ${name}: ${diagnostics.map(effect => effect.kind === "diagnostic" ? effect.error.message : "").join("; ")}`);
 return frame(effects);
}

/** Publish a simulated host observation without invoking operating-system network changes. */
function network(driver: Driver, value: JsonValue): RenderFrame {
 return frame(driver.send({kind: "host_root_changed", root: "network", value}));
}

it("offers a corrective empty state instead of guessed file details at every authored size", async () => {
 const viewports = [
  {width: 800, height: 600, shape: "rect"},
  {width: 1100, height: 420, shape: "rect"},
  {width: 1800, height: 600, shape: "rect"},
  {width: 1800, height: 900, shape: "rect"},
  {width: 3000, height: 1200, shape: "rect"},
  {width: 640, height: 480, shape: "rect"},
  {width: 300, height: 240, shape: "rect"},
  {width: 360, height: 360, shape: "round"},
  {width: 600, height: 200, shape: "rect"},
  {width: 240, height: 240, shape: "round"},
 ] as const;
 for (let index = 0; index < viewports.length; index++) {
  const viewport = viewports[index]!;
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
  try {
   const current = await open_demo_screen(driver, "file-details");
   const missing_nodes = current.nodes.filter(node => node.id.includes("sample_missing"));
   if (!missing_nodes.some(node => node.text === "No sample selected")) {
    throw new Error(`Missing empty-state title; rendered nodes: ${JSON.stringify(current.nodes.map(node => ({id: node.id, text: node.text})).slice(0, 30))}`);
   }
   expect(current.nodes.some(node => node.id === "sample_missing.action")).toBe(true);
   expect(current.nodes.some(node => node.text?.startsWith("Start print"))).toBe(false);
   expect(current.nodes.some(node => ["archive_file", "restore_file", "remove_sample", "confirm_remove"].includes(node.id))).toBe(false);
   if (index === 0) {
    const action = current.nodes.find(node => node.id === "sample_missing.action");
    if (!action) throw new Error("Missing Choose file action");
    const {x, y, width, height} = action.bounds;
    const down = driver.send({kind: "input", event: {kind: "pointer_down", timestamp: driver.now + 1,
     source: "pointer", repeat: false, id: 1, x: x + width / 2, y: y + height / 2}});
    const up = driver.send({kind: "input", event: {kind: "pointer_up", timestamp: driver.now + 1,
     source: "pointer", repeat: false, id: 1, x: x + width / 2, y: y + height / 2}});
    const effects = [...down, ...up];
    const request = effects.find(effect => effect.kind === "read_content");
    expect(request?.kind === "read_content" ? request.path : undefined).toBe("files.yaml");
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   }
  } finally { driver.runtime.dispose(); }
 }
});

it("keeps demo sample emptiness explicit across every file-list size", async () => {
 const viewports = [
  {width: 800, height: 600, shape: "rect"},
  {width: 1100, height: 420, shape: "rect"},
  {width: 1800, height: 600, shape: "rect"},
  {width: 1800, height: 900, shape: "rect"},
  {width: 3000, height: 1200, shape: "rect"},
  {width: 640, height: 480, shape: "rect"},
  {width: 300, height: 240, shape: "rect"},
  {width: 360, height: 360, shape: "round"},
  {width: 600, height: 200, shape: "rect"},
  {width: 240, height: 240, shape: "round"},
 ] as const;
 for (let index = 0; index < viewports.length; index++) {
  const viewport = viewports[index]!;
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
  try {
   driver.load(screen("all-samples-deleted", [], {session_defaults: {
    sample_cube: "deleted", sample_boat: "deleted", sample_bracket: "deleted",
   }}));
   const request = driver.send({kind: "navigate", target: "files.yaml", mode: "push"})
    .find(effect => effect.kind === "read_content");
   if (!request || request.kind !== "read_content") throw new Error("Missing demo file-list request");
   const bytes = await Bun.file(new URL("../../../../demos/3d-printer/files.yaml", import.meta.url)).bytes();
   const loaded = driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes});
   expect(loaded.filter(effect => effect.kind === "diagnostic")).toEqual([]);
   const current = frame(loaded);
   expect(current.nodes.some(node => node.text === "No demo files here")).toBe(true);
   const other_folder = current.nodes.find(node => node.id === "sample_files_empty.action");
   expect(other_folder).toBeDefined();
   if (index === 0 && other_folder) {
    const {x, y, width, height} = other_folder.bounds;
    const down = driver.send({kind: "input", event: {kind: "pointer_down", timestamp: driver.now + 1,
     source: "pointer", repeat: false, id: 1, x: x + width / 2, y: y + height / 2}});
    const up = driver.send({kind: "input", event: {kind: "pointer_up", timestamp: driver.now + 1,
     source: "pointer", repeat: false, id: 1, x: x + width / 2, y: y + height / 2}});
    expect([...down, ...up].some(effect => effect.kind === "machine_request")).toBe(false);
   }
  } finally { driver.runtime.dispose(); }
 }
});

it("shows the demo bed mesh as both exact readings and a heatmap only on roomy layouts", async () => {
 const viewports = [
  {width: 800, height: 600, shape: "rect"},
  {width: 1100, height: 420, shape: "rect"},
  {width: 1800, height: 600, shape: "rect"},
  {width: 1800, height: 900, shape: "rect"},
  {width: 3000, height: 1200, shape: "rect"},
  {width: 640, height: 480, shape: "rect"},
  {width: 300, height: 240, shape: "rect"},
  {width: 360, height: 360, shape: "round"},
  {width: 600, height: 200, shape: "rect"},
  {width: 240, height: 240, shape: "round"},
 ] as const;
 for (let index = 0; index < viewports.length; index++) {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewports[index]!}});
  try {
   const current = await open_demo_screen(driver, "mesh");
   const heatmap = current.nodes.find(node => node.id === "demo_bed_heatmap");
   expect(Boolean(heatmap)).toBe(index < 5);
   if (index < 5) {
    expect(heatmap?.bounds.width).toBeGreaterThan(0);
    expect(heatmap?.bounds.height).toBeGreaterThan(0);
    const readings = current.nodes.find(node => node.id === "demo_bed_mesh");
    if (!readings || !heatmap) throw new Error("Missing mesh readings or heatmap");
    expect(readings.bounds.width).toBeGreaterThan(0);
    expect(readings.bounds.x + readings.bounds.width).toBeLessThanOrEqual(heatmap.bounds.x);
    const cells = current.nodes.filter(node => /^demo_bed_mesh[._]/.test(node.id) && node.text);
    expect(cells.map(node => node.text)).toEqual([
     "mm", "Left", "Mid", "Right", "Rear", "+0.02", "+0.01", "+0.03",
     "Mid", "0.00", "−0.01", "+0.01", "Front", "−0.02", "0.00", "+0.02",
    ]);
    if (index === 0 && heatmap) {
     const x = heatmap.bounds.x + heatmap.bounds.width / 2;
     const y = heatmap.bounds.y + heatmap.bounds.height / 2;
     const down = driver.send({kind: "input", event: {kind: "pointer_down", timestamp: driver.now + 1,
      source: "pointer", repeat: false, id: 1, x, y}});
     const up = driver.send({kind: "input", event: {kind: "pointer_up", timestamp: driver.now + 1,
      source: "pointer", repeat: false, id: 1, x, y}});
     expect([...down, ...up].some(effect => effect.kind === "machine_request")).toBe(false);
    }
   }
  } finally { driver.runtime.dispose(); }
 }
});

it("keeps exact-entry fields and adds bounded tap nudges without issuing machine requests", async () => {
 const cases = [
  {demo: true, name: "z-offset", id: "local_z_offset_nudge", initial: 0, step: 0.01, max: 2},
  {name: "angled_corner_extra", id: "p_angled_corner_reads_nudge", initial: 1, step: 1, max: 5},
  {name: "angled_slot_extra", id: "p_angled_slot_reads_nudge", initial: 1, step: 1, max: 5},
  {name: "bolt_circle_extra", id: "p_bolt_circle_reads_nudge", initial: 1, step: 1, max: 5},
  {name: "bolt_circle_geometry", id: "p_bolt_circle_bolts_nudge", initial: 6, step: 1, max: 24},
  {name: "box_centre", id: "p_box_centre_spacing_nudge", initial: 10, step: 1, max: 12},
  {name: "box_centre_extra", id: "p_box_centre_reads_nudge", initial: 1, step: 1, max: 5},
  {name: "effective_radius_extra", id: "p_effective_radius_reads_nudge", initial: 1, step: 1, max: 5},
  {name: "feature_distance_extra", id: "p_feature_distance_reads_nudge", initial: 1, step: 1, max: 5},
  {name: "hole_centre_extra", id: "p_hole_centre_reads_nudge", initial: 1, step: 1, max: 5},
  {name: "inside_corner_extra", id: "p_inside_corner_reads_nudge", initial: 1, step: 1, max: 5},
 ] as const;
 const viewports = [
  {width: 800, height: 600, shape: "rect"},
  {width: 1100, height: 420, shape: "rect"},
  {width: 1800, height: 600, shape: "rect"},
  {width: 1800, height: 900, shape: "rect"},
  {width: 3000, height: 1200, shape: "rect"},
  {width: 640, height: 480, shape: "rect"},
  {width: 300, height: 240, shape: "rect"},
  {width: 360, height: 360, shape: "round"},
  {width: 600, height: 200, shape: "rect"},
  {width: 240, height: 240, shape: "round"},
 ] as const;
 for (const spec of cases) for (const viewport of viewports) {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
  try {
   const current = "demo" in spec
    ? await open_demo_screen(driver, spec.name)
    : await open_shared_screen(driver, spec.name);
   const plus = current.nodes.find(node => node.id === `${spec.id}.plus`);
   const minus = current.nodes.find(node => node.id === `${spec.id}.minus`);
   const value = current.nodes.find(node => node.id === `${spec.id}.value_text`);
   expect(plus?.bounds.width).toBeGreaterThan(0);
   expect(minus?.bounds.width).toBeGreaterThan(0);
   expect(value?.text).toBeDefined();
   if (viewport.width === 800 && viewport.height === 600 && plus && value?.text) {
    const x = plus.bounds.x + plus.bounds.width / 2;
    const y = plus.bounds.y + plus.bounds.height / 2;
    const down = driver.send({kind: "input", event: {kind: "pointer_down", timestamp: driver.now + 1,
     source: "pointer", repeat: false, id: 1, x, y}});
    const up = driver.send({kind: "input", event: {kind: "pointer_up", timestamp: driver.now + 1,
     source: "pointer", repeat: false, id: 1, x, y}});
    const effects = [...down, ...up];
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    const updated = frame(up).nodes.find(node => node.id === `${spec.id}.value_text`)?.text;
    expect(Number.parseFloat(String(updated))).toBeCloseTo(Math.min(spec.max, spec.initial + spec.step), 5);
   }
  } finally { driver.runtime.dispose(); }
 }
});

it("keeps Main and Archive selection visible and synchronized on every file-list layout", async () => {
 const viewports = [
  {width: 800, height: 600, shape: "rect"},
  {width: 1100, height: 420, shape: "rect"},
  {width: 1800, height: 600, shape: "rect"},
  {width: 1800, height: 900, shape: "rect"},
  {width: 3000, height: 1200, shape: "rect"},
  {width: 640, height: 480, shape: "rect"},
  {width: 300, height: 240, shape: "rect"},
  {width: 360, height: 360, shape: "round"},
  {width: 600, height: 200, shape: "rect"},
  {width: 240, height: 240, shape: "round"},
 ] as const;
 for (const viewport of viewports) {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
  try {
   let current = await open_demo_screen(driver, "files");
   expect(current.nodes.some(node => node.id === "sample_folder_tabs.tab_active.0")).toBe(true);
   expect(current.nodes.some(node => node.id === "sample_folder_tabs.tab.1")).toBe(true);
   const tap = (id: string) => {
    const node = current.nodes.find(candidate => candidate.id === id);
    if (!node) throw new Error(`Missing file-folder control ${id}`);
    const x = node.bounds.x + node.bounds.width / 2;
    const y = node.bounds.y + node.bounds.height / 2;
    if (x < node.clip.x || x >= node.clip.x + node.clip.width ||
        y < node.clip.y || y >= node.clip.y + node.clip.height) {
     throw new Error(`${viewport.width}×${viewport.height}: ${id} center clipped, ${JSON.stringify({bounds: node.bounds, clip: node.clip})}`);
    }
    const down = driver.send({kind: "input", event: {kind: "pointer_down", timestamp: driver.now + 1,
     source: "pointer", repeat: false, id: 1, x, y}});
    const up = driver.send({kind: "input", event: {kind: "pointer_up", timestamp: driver.now + 1,
     source: "pointer", repeat: false, id: 1, x, y}});
    expect([...down, ...up].some(effect => effect.kind === "machine_request")).toBe(false);
    current = frame(up);
   };
   tap("sample_folder_tabs.tab.1");
   expect(current.nodes.some(node => node.id === "sample_folder_tabs.tab_active.1")).toBe(true);
   expect(current.nodes.some(node => node.text === "No demo files here")).toBe(true);
   if (viewport.width === 800 && viewport.height === 600) {
    tap("sample_files_empty.action");
    expect(current.nodes.some(node => node.id === "sample_folder_tabs.tab_active.0")).toBe(true);
    expect(current.nodes.some(node => node.text === "No demo files here")).toBe(false);
    expect(current.nodes.some(node => node.id === "standard-17" && node.interaction.enabled)).toBe(true);
   }
  } finally { driver.runtime.dispose(); }
 }
});

it("keeps grouped demo inputs labeled and present across every screen size", async () => {
 const layouts = [
  {name: "absolute-move", legend: "Absolute XY (mm)", fields: ["absolute_target_x", "absolute_target_y"],
   viewports: [
    {width: 800, height: 600, shape: "rect"}, {width: 1100, height: 420, shape: "rect"},
    {width: 640, height: 480, shape: "rect"}, {width: 360, height: 360, shape: "round"},
    {width: 600, height: 200, shape: "rect"}, {width: 240, height: 240, shape: "round"},
   ]},
  {name: "extrusion", legend: "Extrusion settings", fields: ["input-59853c4612d12cd1", "input-2fb594b626de1216"],
   viewports: [
    {width: 800, height: 600, shape: "rect"}, {width: 1100, height: 420, shape: "rect"},
    {width: 1800, height: 600, shape: "rect"}, {width: 1800, height: 900, shape: "rect"},
    {width: 3000, height: 1200, shape: "rect"}, {width: 640, height: 480, shape: "rect"},
    {width: 300, height: 240, shape: "rect"}, {width: 360, height: 360, shape: "round"},
    {width: 600, height: 200, shape: "rect"}, {width: 240, height: 240, shape: "round"},
   ]},
  {name: "motion", legend: "Motion settings", fields: ["input-619d07add033d0e2", "input-128a8c868debbde5"],
   viewports: [
    {width: 800, height: 600, shape: "rect"}, {width: 1100, height: 420, shape: "rect"},
    {width: 1800, height: 600, shape: "rect"}, {width: 1800, height: 900, shape: "rect"},
    {width: 3000, height: 1200, shape: "rect"}, {width: 640, height: 480, shape: "rect"},
    {width: 300, height: 240, shape: "rect"}, {width: 360, height: 360, shape: "round"},
    {width: 600, height: 200, shape: "rect"}, {width: 240, height: 240, shape: "round"},
   ]},
 ] as const;
 for (const layout of layouts) {
  for (const viewport of layout.viewports) {
   const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
   try {
    let current = await open_demo_screen(driver, layout.name);
    if (layout.name === "absolute-move") {
     const edit = current.nodes.find(node => node.a11y?.label === "Edit target coordinates");
     if (!edit) throw new Error(`Missing coordinate editor at ${viewport.width}x${viewport.height}`);
     const {x, y, width, height} = edit.bounds;
     const down = driver.send({kind: "input", event: {kind: "pointer_down", timestamp: driver.now + 1,
      source: "pointer", repeat: false, id: 1, x: x + width / 2, y: y + height / 2}});
     const up = driver.send({kind: "input", event: {kind: "pointer_up", timestamp: driver.now + 1,
      source: "pointer", repeat: false, id: 1, x: x + width / 2, y: y + height / 2}});
     expect([...down, ...up].some(effect => effect.kind === "machine_request")).toBe(false);
     current = frame(up);
    }
    if (!current.nodes.some(node => node.a11y?.role === "group" && node.a11y.label === layout.legend)) {
     throw new Error(`${layout.name} ${viewport.width}x${viewport.height}: ${JSON.stringify(current.nodes.filter(node => ["standard-14", "wide-25", "compact-14", "n4"].includes(node.id)).map(node => ({id: node.id, a11y: node.a11y, text: node.text})))}`);
    }
    for (const id of layout.fields) expect(current.nodes.some(node => node.id === id)).toBe(true);
   } finally { driver.runtime.dispose(); }
  }
 }
});

it("labels persistent printer-demo Wi-Fi errors with the alert component at every authored size", async () => {
 const viewports = [
  {width: 800, height: 600, shape: "rect"},
  {width: 1200, height: 600, shape: "rect"},
  {width: 640, height: 480, shape: "rect"},
  {width: 360, height: 360, shape: "round"},
  {width: 800, height: 172, shape: "rect"},
  {width: 240, height: 240, shape: "round"},
 ] as const;
 for (const viewport of viewports) {
  const scan_driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
  try {
   await open_demo_screen(scan_driver, "wifi-networks");
   const failed_scan = network(scan_driver, {scanning: false, scan_error: "No Wi-Fi adapter", networks: []});
   expect(failed_scan.nodes.find(node => node.id === "networks_error.message")?.text)
    .toBe("Scan failed: No Wi-Fi adapter.");
   expect(failed_scan.nodes.some(node => node.id.startsWith("networks_empty"))).toBe(false);
  } finally { scan_driver.runtime.dispose(); }
  const wifi_driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
  try {
   const initial_wifi = await open_demo_screen(wifi_driver, "wifi");
   expect(initial_wifi.nodes.some(node => node.id === "wifi_error_text.message")).toBe(false);
   expect(initial_wifi.nodes.find(node => node.id === "wifi_ssid_caption.text")?.text).toBe("Network name");
   expect(initial_wifi.nodes.find(node => node.id === "wifi_password_caption.text")?.text).toBe("Password");
   const connection_error = `Authentication failed: ${"reason ".repeat(32)}`;
   const persistence_error = `Unable to save Wi-Fi settings: ${"storage detail ".repeat(20)}`;
   network(wifi_driver, {state: "failed", error: connection_error});
   const settings_effects = wifi_driver.send({kind: "host_root_changed", root: "settings",
    value: {wifi_persistence_error: persistence_error}});
   const both_errors = frame(settings_effects);
   expect(both_errors.nodes.find(node => node.id === "wifi_error_text.message")?.text)
    .toBe(connection_error);
   expect(both_errors.nodes.find(node => node.id === "wifi_persistence_error.message")?.text)
    .toBe(persistence_error);
   expect(both_errors.nodes.find(node => node.id === "wifi_error_text.title")?.text).toBe("Connection failed");
   expect(both_errors.nodes.find(node => node.id === "wifi_persistence_error.title")?.text).toBe("Settings not saved");
   expect(both_errors.nodes.some(node => node.id === "wifi_error_text.close" || node.id === "wifi_persistence_error.close")).toBe(false);
   expect(settings_effects.some(effect => effect.kind === "machine_request")).toBe(false);
  } finally { wifi_driver.runtime.dispose(); }
 }
});

for (const shared of [false, true]) {
 it.each([359,360,480])("keeps scan origin and network selection distinct at %i px round on " + (shared ? "device settings" : "printer demo"), async width => {
  const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height:width,shape:"round"}});
  try {
   driver.load(screen("origin"));
   const path = shared ? "shared/device-v1/responsive/wifi-networks.yaml" : "wifi-networks.yaml";
   const read = driver.send({kind:"navigate",target:path,mode:"push"}).find(effect=>effect.kind==="read_content");
   if (!read) throw Error("Missing network list");
   const bytes = shared ? await authored_screen_bytes(read) :
    await Bun.file(new URL("../../../../demos/3d-printer/wifi-networks.yaml",import.meta.url)).bytes();
   driver.send({kind:"content_loaded",path,key:read.key,bytes});
   const networks = Array.from({length:16}, (_,index)=>({
    ssid:["Workshop WiFi","Guest"][index] ?? "Fixture "+index, secure:index!==1, rssi:-48-index,
   }));
   const title = shared ? "shared_title" : "n3";
   const preview = network(driver,{networks,simulated_scan:true});
   expect(preview.nodes.find(n=>n.id===title)?.text).toBe("Demo networks");
   for (const id of ["networks_rescan","network_slot_0","network_slot_1"]) {
    const node=preview.nodes.find(n=>n.id===id);
    expect(node?.interaction.enabled).toBe(true);
    expect(node?.clip.height).toBeGreaterThan(0);
    expect(node?.clip).toEqual(node?.bounds);
   }
   expect(preview.nodes.find(n=>n.id==="network_slot_0")?.text).toContain("secured");
   expect(preview.nodes.find(n=>n.id==="network_slot_1")?.text).toContain("Guest");
   const scanning=network(driver,{scanning:true,networks,simulated_scan:true});
   expect(scanning.nodes.some(n=>n.id.startsWith("network_slot_"))).toBe(false);
   expect(scanning.nodes.find(n=>n.id==="networks_rescan")?.interaction.enabled).toBe(false);
   const observed=network(driver,{networks});
   const label=observed.nodes.find(n=>n.id===title)?.text;
   expect(label).toBeTruthy();
   expect(label).not.toBe("Demo networks");
   const last=frame(driver.send({kind:"input",event:{kind:"focus",node_id:"network_slot_15",source:"encoder",timestamp:driver.now+1,repeat:false}}));
   expect(last.focus_id).toBe("network_slot_15");
   const row=last.nodes.find(n=>n.id===last.focus_id);
   expect(row?.clip).toEqual(row?.bounds);
   const selected=driver.send({kind:"input",event:{kind:"activate",source:"encoder",timestamp:driver.now+1,repeat:false}});
   expect(selected.find(e=>e.kind==="setting_write"&&e.key==="wifi.ssid")).toMatchObject({value:"Fixture 15"});
   expect(selected.some(e=>e.kind==="machine_request")).toBe(false);
   expect(driver.runtime.get_snapshot().screen_id).toBe("origin");
  } finally {driver.runtime.dispose();}
 });
}

it.each([
 {width: 800, height: 600, shape: "rect"},
 {width: 1200, height: 600, shape: "rect"},
 {width: 320, height: 240, shape: "rect"},
 {width: 172, height: 640, shape: "rect"},
 {width: 400, height: 180, shape: "rect"},
 {width: 640, height: 172, shape: "rect"},
 {width: 360, height: 360, shape: "round"},
 {width: 240, height: 240, shape: "round"},
 {width: 180, height: 180, shape: "round"},
] as const)("shows the Pi backlight observation at $width × $height ($shape)", async viewport => {
 for (const target_pi of [true, false]) {
  const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi}, viewport: {...config().viewport, ...viewport}});
  try {
   const initial = await open_screen(driver, "display-settings");
   const notice = initial.nodes.find(node => node.id === "pi_brightness_notice");
   const volume = initial.nodes.find(node => node.id === "pi_sound_volume");
   expect(initial.nodes.some(node => node.id === "pi_audio_output")).toBe(target_pi);
   expect(initial.nodes.some(node => node.id === "pi_display_orientation")).toBe(target_pi);
   if (target_pi) {
    expect(notice?.text).toBe("Display brightness unavailable");
    const observed = frame(driver.send({kind: "host_root_changed", root: "live",
     value: {pi_brightness: "Last reported brightness: 43%"}}));
    expect(observed.nodes.find(node => node.id === "pi_brightness_notice")?.text)
     .toBe("Last reported brightness: 43%");
    expect(volume?.kind).toBe("number_input");
    const timeout = frame(driver.send({kind: "host_root_changed", root: "settings", value: {display: {timeout_s: 30}}}));
    expect(timeout.nodes.find(node => node.id === "timeout_summary")?.text).toBe("Blank after 30 s");
    const inhibited = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_timeout_inhibited: true}}));
    expect(inhibited.nodes.find(node => node.id === "timeout_summary")?.text).toBe("Timeout paused");
   } else {
    expect(notice).toBeUndefined();
    expect(volume).toBeUndefined();
   }
  } finally { driver.runtime.dispose(); }
 }
});

it.each([
 {width: 800, height: 600, shape: "rect"},
 {width: 1200, height: 600, shape: "rect"},
 {width: 320, height: 240, shape: "rect"},
 {width: 172, height: 640, shape: "rect"},
 {width: 400, height: 180, shape: "rect"},
 {width: 640, height: 172, shape: "rect"},
 {width: 360, height: 360, shape: "round"},
 {width: 240, height: 240, shape: "round"},
 {width: 180, height: 180, shape: "round"},
] as const)("labels credential clearing at $width × $height ($shape)", async viewport => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, ...viewport}});
 try {
  const initial = await open_screen(driver, "wifi");
  expect(initial.nodes.find(node => node.id === "wifi_forget")?.text).toBe("Clear details");
  expect(initial.nodes.find(node => node.id === "wifi_password")?.max_length).toBe(64);
 } finally { driver.runtime.dispose(); }
});

it.each([
 {width: 800, height: 600, shape: "rect"},
 {width: 360, height: 360, shape: "round"},
 {width: 256, height: 144, shape: "rect"},
] as const)("confirms Wi-Fi credential removal against the unchanged saved name at $width × $height ($shape)", async viewport => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, ...viewport}});
 try {
  await open_demo_screen(driver, "wifi");
  driver.send({kind: "host_root_changed", root: "settings", value: {wifi: {ssid: "Workshop"}}});
  driver.send({kind: "input", event: {kind: "focus", node_id: "wifi_forget", source: "encoder", timestamp: driver.now + 1, repeat: false}});
  const opened = driver.send({kind: "input", event: {kind: "activate", source: "encoder", timestamp: driver.now + 1, repeat: false}});
  expect(opened.filter(effect => effect.kind === "setting_write")).toEqual([]);
  expect(opened.filter(effect => effect.kind === "machine_request")).toEqual([]);
  const confirmation = frame(opened);
  expect(confirmation.nodes.some(node => node.id === "wifi_forget_confirmation")).toBe(true);
  expect(confirmation.nodes.some(node => node.id === "wifi_forget" || node.id === "wifi_connect")).toBe(false);
  expect(confirmation.nodes.find(node => node.id === "wifi_forget_summary")?.text)
   .toBe("Saved name and password for Workshop will be cleared.");

  const changed_effects = driver.send({kind: "host_root_changed", root: "settings", value: {wifi: {ssid: "Changed network"}}});
  const changed = frame(changed_effects);
  expect(changed.nodes.find(node => node.id === "wifi_forget_changed.message")?.text)
   .toBe("The saved network changed. Cancel and reopen to review it.");
  expect(changed.nodes.find(node => node.id === "wifi_forget_confirm")?.interaction.enabled).toBe(false);

  const cancel_focus = frame(driver.send({kind: "input", event: {kind: "focus", node_id: "wifi_forget_cancel", source: "encoder", timestamp: driver.now + 1, repeat: false}}));
  expect(cancel_focus.focus_id).toBe("wifi_forget_cancel");
  const cancelled = driver.send({kind: "input", event: {kind: "activate", source: "encoder", timestamp: driver.now + 1, repeat: false}});
  expect(cancelled.filter(effect => effect.kind === "setting_write")).toEqual([]);
  expect(cancelled.filter(effect => effect.kind === "diagnostic")).toEqual([]);
  expect(frame(cancelled).nodes.filter(node => node.id.startsWith("wifi_forget_")).map(node => [node.id, node.text])).toEqual([]);
  expect(frame(cancelled).nodes.find(node => node.id === "wifi_forget")?.interaction.enabled).toBe(true);

  driver.send({kind: "input", event: {kind: "focus", node_id: "wifi_forget", source: "encoder", timestamp: driver.now + 1, repeat: false}});
  driver.send({kind: "input", event: {kind: "activate", source: "encoder", timestamp: driver.now + 1, repeat: false}});
  const confirm_focus = frame(driver.send({kind: "input", event: {kind: "focus", node_id: "wifi_forget_confirm", source: "encoder", timestamp: driver.now + 1, repeat: false}}));
  expect(confirm_focus.focus_id).toBe("wifi_forget_confirm");
  const forgotten = driver.send({kind: "input", event: {kind: "activate", source: "encoder", timestamp: driver.now + 1, repeat: false}});
  expect(forgotten.filter(effect => effect.kind === "setting_write").map(effect => effect.kind === "setting_write" ? effect.key : ""))
   .toEqual(["wifi.password", "wifi.ssid"]);
  expect(forgotten.filter(effect => effect.kind === "machine_request")).toEqual([]);
 } finally { driver.runtime.dispose(); }
});

it.each([
 {width: 800, height: 600, shape: "rect"},
 {width: 1200, height: 600, shape: "rect"},
 {width: 320, height: 240, shape: "rect"},
 {width: 172, height: 640, shape: "rect"},
 {width: 400, height: 180, shape: "rect"},
 {width: 640, height: 172, shape: "rect"},
 {width: 360, height: 360, shape: "round"},
 {width: 240, height: 240, shape: "round"},
 {width: 180, height: 180, shape: "round"},
] as const)("shows Wi-Fi removal confirmation at $width × $height ($shape)", async viewport => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, ...viewport}});
 try {
  const initial = await open_screen(driver, "wifi");
  expect(initial.nodes.find(node => node.id === "wifi_forget_saved")).toBeUndefined();
  driver.send({kind: "host_root_changed", root: "settings", value: {wifi: {ssid: "Workshop"}}});
  const available = network(driver, {can_forget_wifi: true});
  expect(available.nodes.find(node => node.id === "wifi_forget_saved")?.text).toBe("Forget saved Wi-Fi");
  const confirmed = network(driver, {can_forget_wifi: true, confirm_forget_wifi: true});
  expect(confirmed.nodes.find(node => node.id === "wifi_forget_saved")?.text).toBe("Confirm forget");
  expect(confirmed.nodes.find(node => node.id === "wifi_forget_status")?.text).toBe("Forget saved connection for Workshop? Wi-Fi may disconnect.");
  const applying = network(driver, {can_forget_wifi: true, forget_applying: true});
  expect(applying.nodes.find(node => node.id === "wifi_forget_saved")?.interaction.enabled).toBe(false);
 } finally { driver.runtime.dispose(); }
});

it("writes the Pi sound volume from the authored control", async () => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, width: 800, height: 600}});
 try {
  await open_screen(driver, "display-settings");
  driver.send({kind: "host_root_changed", root: "settings", value: {sound: {volume_percent: 50}}});
  driver.send({kind: "input", event: {kind: "focus", node_id: "pi_sound_volume", source: "encoder", timestamp: driver.now + 1, repeat: false}});
  driver.send({kind: "input", event: {kind: "adjust", source: "encoder", delta: 1, timestamp: driver.now + 1, repeat: false}});
  const effects = driver.send({kind: "input", event: {kind: "activate", source: "encoder", timestamp: driver.now + 1, repeat: false}});
  expect(effects.find(effect => effect.kind === "setting_write" && effect.key === "sound.volume_percent"))
   .toMatchObject({value: 55});
 } finally { driver.runtime.dispose(); }
});

it("reveals and commits the Pi sound volume from the keyboard on a small panel", async () => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, width: 320, height: 240}});
 try {
  await open_screen(driver, "display-settings");
  const input = () => ({source: "keyboard" as const, timestamp: driver.now + 1, repeat: false});
  const focused = frame(driver.send({kind: "input", event: {kind: "focus", node_id: "pi_sound_volume", ...input()}}));
  const field = focused.nodes.find(node => node.id === "pi_sound_volume");
  expect(field?.clip.height).toBeGreaterThan(0);
  driver.send({kind: "input", event: {kind: "text", text: "35", edit_mode: "replace", ...input()}});
  const effects = driver.send({kind: "input", event: {kind: "key", key: "Enter", modifiers: [], pressed: true, ...input()}});
  expect(effects.find(effect => effect.kind === "setting_write" && effect.key === "sound.volume_percent"))
   .toMatchObject({value: 35});
 } finally { driver.runtime.dispose(); }
});

it("commits a 64-digit Wi-Fi key through the authored input", async () => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, width: 800, height: 600}});
 try {
  await open_screen(driver, "wifi");
  const input = () => ({source: "keyboard" as const, timestamp: driver.now + 1, repeat: false});
  driver.send({kind: "input", event: {kind: "focus", node_id: "wifi_password", ...input()}});
  const key = "ab09".repeat(16);
  driver.send({kind: "input", event: {kind: "text", text: key, edit_mode: "replace", ...input()}});
  const committed = driver.send({kind: "input", event: {kind: "key", key: "Enter", modifiers: [], pressed: true, ...input()}});
  expect(committed.find(effect => effect.kind === "setting_write" && effect.key === "wifi.password"))
   .toMatchObject({value: key});
 } finally { driver.runtime.dispose(); }
});

it.each([[320, 240], [800, 600]] as const)("shows Wi-Fi progress at %i × %i", async (width, height) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, width, height}});
 try {
  const initial = await open_screen(driver, "wifi");
  expect(initial.nodes.find(node => node.id === "wifi_forget")?.text).toBe("Clear details");
  const pending = network(driver, {state: "connected", radio_applying: true});
  expect(pending.nodes.find(node => node.id === "wifi_state_text")?.text).toBe("Updating Wi-Fi…");
  expect(pending.nodes.find(node => node.id === "wifi_enabled")?.interaction.enabled).toBe(false);
  const finished = network(driver, {state: "off", radio_applying: false});
  expect(finished.nodes.find(node => node.id === "wifi_state_text")?.text).toBe("Radio off");
  expect(finished.nodes.find(node => node.id === "wifi_enabled")?.interaction.enabled).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it("emits the Wi-Fi setting when the toggle is activated", async () => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, width: 800, height: 600}});
 try {
  await open_screen(driver, "wifi");
  driver.send({kind: "input", event: {kind: "focus", node_id: "wifi_enabled.hit", source: "button", timestamp: driver.now + 1, repeat: false}});
  const effects = driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
  expect(effects.find(effect => effect.kind === "setting_write" && effect.key === "wifi.enabled"))
   .toMatchObject({value: false});
 } finally { driver.runtime.dispose(); }
});

it("enables password submission after editing the Pi login field", async () => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, width: 800, height: 480}});
 try {
  await open_screen(driver, "raspberry-login");
  const input = () => ({source: "keyboard" as const, timestamp: driver.now + 1, repeat: false});
  driver.send({kind: "input", event: {kind: "focus", node_id: "login_password", ...input()}});
  driver.send({kind: "input", event: {kind: "text", text: "testpass12", edit_mode: "replace", ...input()}});
  const entered = frame(driver.send({kind: "input", event: {kind: "key", key: "Enter", modifiers: [], pressed: true, ...input()}}));
  expect(entered.nodes.find(node => node.id === "save_login_password")?.interaction.enabled).toBe(true);
  driver.send({kind: "input", event: {kind: "focus", node_id: "save_login_password", ...input()}});
  const effects = driver.send({kind: "input", event: {kind: "activate", ...input()}});
  expect(effects.find(effect => effect.kind === "setting_write" && effect.key === "pi_login.password"))
   .toMatchObject({value: "testpass12"});
 } finally { driver.runtime.dispose(); }
});

it.each([[320, 240], [800, 600]] as const)("does not assume a stale login or Ethernet mode at %i × %i", async (width, height) => {
 const options = {registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, viewport: {...config().viewport, width, height}};
 const login = new Driver(options);
 try {
  await open_screen(login, "raspberry-login");
  const unknown = network(login, {login: {enabled: false, observation_stale: true}});
  expect(unknown.nodes.find(node => node.id === "login_status")?.text).toBe("Login status unknown");
  const missing = network(login, {login: {observation_stale: false}});
  expect(missing.nodes.find(node => node.id === "login_status")?.text).toBe("Login status unknown");
  expect(missing.nodes.find(node => node.id === "disable_login")?.interaction.enabled).toBe(false);
  const disabled = network(login, {login: {enabled: false, observation_stale: false}});
  expect(disabled.nodes.find(node => node.id === "login_status")?.text).toBe("Password login disabled for smoothie");
  const enabled = network(login, {login: {enabled: true, ssh_state: "failed", observation_stale: false, ssh_observation_stale: false}});
  expect(enabled.nodes.find(node => node.id === "login_status")?.text).toBe("Password login enabled for smoothie");
  expect(enabled.nodes.find(node => node.id === "login_ssh_status")?.text).toBe("SSH service failed");
  const partial = network(login, {login: {ssh_state: "active", observation_stale: true, ssh_observation_stale: false}});
  expect(partial.nodes.find(node => node.id === "login_status")?.text).toBe("Login status unknown");
  expect(partial.nodes.find(node => node.id === "login_ssh_status")?.text).toBe("SSH service running");
  const failed = network(login, {login: {enabled: true, observation_stale: false, error: "SSH service unavailable"}});
  expect(failed.nodes.find(node => node.id === "login_status")?.text).toBe("Password login enabled for smoothie");
  expect(failed.nodes.find(node => node.id === "login_error.message")?.text).toBe("SSH service unavailable");
  expect(failed.nodes.some(node => node.id === "login_error_detail" || node.id === "login_error.close")).toBe(false);
  const detail = "The panel could not check the login service. Check the service status before trying again.";
  const long_error = network(login, {login: {error: detail, observation_stale: true}});
  expect(long_error.nodes.find(node => node.id === "login_error_detail")?.text).toBe(detail);
  expect(long_error.nodes.find(node => node.id === "login_error.message")?.text).toBe("Login settings error");
 } finally { login.runtime.dispose(); }
 const ethernet = new Driver(options);
 try {
  await open_screen(ethernet, "ethernet");
  const stale = network(ethernet, {ethernet: {state: "unknown", observation_stale: true}});
  expect(stale.nodes.find(node => node.id === "ethernet_mode")?.interaction.enabled).toBe(false);
  expect(stale.nodes.find(node => node.id === "ethernet_configured.value")?.text).toBe("Not verified");
  expect(stale.nodes.find(node => node.id === "ethernet_applied.value")?.text).toBe("Not verified");
  const fresh = network(ethernet, {ethernet: {state: "disconnected", mode: "unknown", observation_stale: false}});
  expect(fresh.nodes.find(node => node.id === "ethernet_status.text")?.text).toBe("Carrier unknown");
  expect(fresh.nodes.some(node => node.id.startsWith("ethernet_choice.dot."))).toBe(false);
  expect(fresh.nodes.find(node => node.id === "ethernet_mode")?.interaction.enabled).toBe(false);
  const configured = network(ethernet, {ethernet: {state: "connected", mode: "router", applied_mode: "client", observation_stale: false}});
  expect(configured.nodes.find(node => node.id === "ethernet_configured.value")?.text).toBe("Router");
  expect(configured.nodes.find(node => node.id === "ethernet_mode_help")?.text).toBe("Router shares the Pi's Wi-Fi connection over Ethernet.");
  expect(configured.nodes.find(node => node.id === "ethernet_applied.value")?.text).toBe("Client");
  expect(configured.nodes.some(node => node.id === "ethernet_choice.dot.1")).toBe(true);
  expect(configured.nodes.find(node => node.id === "ethernet_mode")?.interaction.enabled).toBe(false);
 } finally { ethernet.runtime.dispose(); }
});

for (const [width, height] of [[320, 240], [640, 172], [800, 480], [1024, 600]] as const) {
 it(`keeps rotation reversible and separate from machine commands at ${width} × ${height}`, async () => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities:{target_pi:true},
   viewport:{...config().viewport, width, height}});
  try {
   const display = await open_screen(driver, "display-settings");
   driver.send({kind:"input", event:{kind:"focus", node_id:"pi_display_orientation",
    source:"button", timestamp:driver.now+1, repeat:false}});
   const entry = driver.send({kind:"input", event:{kind:"activate", source:"button", timestamp:driver.now+1, repeat:false}});
   const read = entry.find(e => e.kind === "read_content");
   if (!read) throw Error("No orientation page");
   expect(read.path).toBe("shared/device-v1/responsive/pi-orientation.yaml");
   const initial = frame(driver.send({kind:"content_loaded", path:read.path, key:read.key, bytes:await authored_screen_bytes(read)}));
   expect(initial.nodes.find(n => n.id === "pi_orientation_title.text")?.text).toBe("Display and touch");
   expect(initial.nodes.find(n => n.id === "pi_orientation_preview")?.interaction.enabled).toBe(false);
   const unavailable = frame(driver.send({kind:"host_root_changed",root:"live",value:{
    pi_orientation:{rotated:false,valid:false,message:"Save unconfirmed. Check orientation after restart."},
   }}));
   expect(unavailable.nodes.find(n => n.id === "pi_orientation_unavailable.message")?.text)
    .toBe("Save unconfirmed. Check orientation after restart.");
   const pending = frame(driver.send({kind:"host_root_changed",root:"live",value:{
    pi_orientation:{valid:true,pending:true,message:""},
   }}));
   expect(pending.nodes.find(n => n.id === "pi_orientation_status")?.text).toBe("Saving orientation…");
   expect(pending.nodes.find(n => n.id === "pi_orientation_preview")?.interaction.enabled).toBe(false);
   expect(pending.nodes.some(n => n.id === "pi_orientation_unavailable")).toBe(false);
   for (const action of ["preview","cancel","preview","keep"] as const) {
    const review = action !== "preview";
    const view = frame(driver.send({kind:"host_root_changed", root:"live", value:{
     pi_orientation:{rotated:review, review, pending:false, valid:true, message:review ? "Keep within 15 seconds or the display will revert." : ""},
    }}));
    const control = view.nodes.find(n => n.id === "pi_orientation_" + action);
    if (!control) throw Error("Missing orientation control " + action);
    expect(control.clip).toEqual(control.bounds);
    expect(view.nodes.some(n => n.id === "pi_orientation_back")).toBe(!review);
    const x = control.bounds.x + control.bounds.width / 2;
    const y = control.bounds.y + control.bounds.height / 2;
    const events = (["pointer_down","pointer_up"] as const).flatMap(kind => driver.send({
     kind:"input", event:{kind, id:1, x, y, source:"touch", timestamp:driver.now+1, repeat:false},
    }));
    expect(events.filter(e => e.kind === "machine_request" || e.kind === "setting_write"))
     .toEqual([{kind:"setting_write",key:"pi_orientation." + action,value:true}]);
   }
   const saved = frame(driver.send({kind:"host_root_changed",root:"live",value:{
    pi_orientation:{rotated:true,review:false,pending:false,valid:true,message:"Orientation saved."},
   }}));
   expect(saved.nodes.find(n => n.id === "pi_orientation_title.text")?.text).toBe("Display and touch · 180°");
   expect(frame(driver.send({kind:"input", event:{kind:"back",source:"button",timestamp:driver.now+1,repeat:false}}))
    .screen_instance_id).toBe(display.screen_instance_id);
  } finally { driver.runtime.dispose(); }
 });
}
