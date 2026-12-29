// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, request_controller_screen } from "./runtime_helpers";

const chooser_sizes = [
  { width: 480, height: 300, shape: "rect" as const },
  { width: 300, height: 320, shape: "rect" as const },
  { width: 320, height: 140, shape: "rect" as const },
  { width: 320, height: 240, shape: "rect" as const },
  { width: 360, height: 360, shape: "round" as const },
  { width: 640, height: 172, shape: "rect" as const },
  { width: 800, height: 480, shape: "rect" as const },
 ];
for (const family of ["cnc", "prusa"]) for (const size of chooser_sizes) {
 it(`keeps the interface chooser distinct from interface preferences on ${family} ${size.width} × ${size.height} ${size.shape}`, async () => {
  for (const [id, caption, expected_path] of [
   [size.height < 160 ? "n9" : "n10", "Choose interface", "shared/device-v1/responsive/interfaces.yaml"],
   [size.height < 160 ? "n18" : "n19", "Interface preferences", "shared/machine-v1/preferences.yaml"],
  ] as const) {
   const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,...size},controls:"two_button"});
   try {
    driver.send({kind:"machine_snapshot",snapshot:{
     session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1000,job:{state:"unknown"},
     capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],
    }});
    const request=request_controller_screen(driver,family,"settings.yaml");
    const opened=frame(await deliver_authored(driver,request));
    const choice=opened.nodes.find(node => node.kind === "button" && node.id === id);
    if (!choice) throw new Error(`Missing ${caption} for ${family} on ${size.width} × ${size.height} ${size.shape}`);
    expect(choice.text).toBe(caption);
    const focused=frame(driver.send({kind:"input",event:{kind:"focus",node_id:choice.id,timestamp:driver.now+1,source:"button",repeat:false}}));
    expect(focused.focus_id).toBe(choice.id);
    const activated=driver.send({kind:"input",event:{kind:"activate",timestamp:driver.now+1,source:"button",repeat:false}});
    const destination=activated.find(effect => effect.kind === "read_content");
    if (destination?.kind !== "read_content") throw new Error(`Missing destination for ${caption}`);
    expect(destination.path).toBe(expected_path);
    expect(activated.some(effect => effect.kind === "setting_write")).toBe(false);
   } finally { driver.runtime.dispose(); }
  }
 });
}

it("opens Screen storage from the chooser only when its host advertises recheck support", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button" });
 const chooser = new Uint8Array(await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/interfaces.yaml", import.meta.url)).arrayBuffer());
 const storage = new Uint8Array(await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/storage.yaml", import.meta.url)).arrayBuffer());
 const settings = { interfaces: { count: 0, entries: {} } };
 driver.send({ kind: "host_root_changed", root: "settings", value: settings, rejected: [] });
 const chooser_read = driver.send({ kind: "start", interface_id: "fixture", entry_screen: "interfaces.yaml" })
  .find(effect => effect.kind === "read_content");
 if (!chooser_read) throw new Error("Expected the interface chooser read");
 const initial = frame(driver.send({ kind: "content_loaded", key: chooser_read.key, path: chooser_read.path, bytes: chooser }));
 expect(initial.nodes.some(node => node.id === "shared_interface_storage")).toBe(false);
 expect(initial.nodes.map(node => node.text)).toContain("No installed interfaces");
 expect(initial.nodes.some(node => node.text?.startsWith("Switch failed"))).toBe(false);
 const failed = frame(driver.send({ kind: "host_root_changed", root: "settings",
  value: { interfaces: { ...settings.interfaces, error: "Missing file" } }, rejected: [] }));
 expect(failed.nodes.map(node => node.text)).toContain("Switch failed: Missing file");
 const pending = frame(driver.send({ kind: "host_root_changed", root: "settings",
  value: { interfaces: { ...settings.interfaces, loading: "demo" } }, rejected: [] }));
 expect(pending.nodes.map(node => node.text)).not.toContain("No installed interfaces");
 expect(pending.nodes.some(node => node.text?.startsWith("Switch failed"))).toBe(false);

 const supported = frame(driver.send({
  kind: "host_root_changed", root: "settings", value: { ...settings, storage_recheck_available: true }, rejected: [],
 }));
 expect(supported.nodes.find(node => node.id === "shared_interface_storage")?.interaction.enabled).toBe(true);
 driver.send({ kind: "input", event: { kind: "focus", node_id: "shared_interface_storage", timestamp: driver.now + 1, source: "button", repeat: false } });
 const opened = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
 const storage_read = opened.find(effect => effect.kind === "read_content");
 if (!storage_read) throw new Error("Expected the Screen storage read");
 expect(storage_read.path).toBe("shared/device-v1/responsive/storage.yaml");
 expect(opened.some(effect => effect.kind === "setting_write")).toBe(false);
 const ready = frame(driver.send({ kind: "content_loaded", key: storage_read.key, path: storage_read.path, bytes: storage }));
 expect(ready.nodes.find(node => node.id === "shared_storage_recheck")?.interaction.enabled).toBe(true);
 expect(ready.nodes.some(node => node.id.startsWith("shared_storage_unavailable"))).toBe(false);
 driver.send({ kind: "input", event: { kind: "focus", node_id: "shared_storage_recheck", timestamp: driver.now + 1, source: "button", repeat: false } });
 const rechecked = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
 expect(rechecked.filter(effect => effect.kind === "setting_write"))
  .toEqual([{ kind: "setting_write", key: "storage.recheck", value: true }]);

 const unavailable = frame(driver.send({ kind: "host_root_changed", root: "settings", value: settings, rejected: [] }));
 expect(unavailable.nodes.find(node => node.id === "shared_storage_recheck")?.interaction.enabled).toBe(false);
 expect(unavailable.nodes.map(node => node.text)).toContain("Screen recheck is unavailable on this device.");
 const refused = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
 expect(refused.some(effect => effect.kind === "setting_write")).toBe(false);
 driver.send({ kind: "input", event: { kind: "back", timestamp: driver.now + 1, source: "button", repeat: false } });
 expect(driver.runtime.get_snapshot().screen_instance_id).toBe(initial.screen_instance_id);
 driver.runtime.dispose();
});

it("reaches and selects an initially offscreen SD interface with physical focus", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button" });
 const entries: Record<string, { id: string; title: string; description: string }> = {};
 for (let index = 0; index < 8; index++) entries[String(index)] = { id: `revision-${index}`, title: `Interface ${index}`, description: `Description ${index}` };
 driver.send({ kind: "host_root_changed", root: "settings", value: { interfaces: { count: 8, entries } }, rejected: [] });
 const read = driver.send({ kind: "start", interface_id: "fixture", entry_screen: "interfaces.yaml" }).find(effect => effect.kind === "read_content");
 if (!read || read.kind !== "read_content") throw new Error("Expected interface selector read");
 const bytes = new Uint8Array(await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/interfaces.yaml", import.meta.url)).arrayBuffer());
 const initial = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
 expect(frame(initial).nodes.some(node => node.id === "shared_interface_0")).toBe(true);
 driver.send({ kind: "input", event: { kind: "focus", node_id: "shared_interface_0", timestamp: driver.now + 1, source: "button", repeat: false } });
 let effects = initial;
 for (let index = 0; index < 3; index++) effects = driver.send({ kind: "input", event: { kind: "focus_next", timestamp: driver.now + 1, source: "button", repeat: false } });
 expect(frame(effects).focus_id).toBe("shared_interface_3");
 const selected = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
 expect(selected.find(effect => effect.kind === "setting_write")).toMatchObject({ kind: "setting_write", key: "interface.select", value: "revision-3" });
});

it("reaches the last interface in a full SD catalogue without pagination", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", limits: { ...DEFAULT_LIMITS, max_draw_primitives: 256 } });
 const entries: Record<string, { id: string; title: string; description: string }> = {};
 for (let index = 0; index < 64; index++) entries[String(index)] = { id: `revision-${index}`, title: `Interface ${index}`, description: `Description ${index}` };
 driver.send({ kind: "host_root_changed", root: "settings", value: { interfaces: { count: 64, entries } }, rejected: [] });
 const read = driver.send({ kind: "start", interface_id: "fixture", entry_screen: "interfaces.yaml" }).find(effect => effect.kind === "read_content");
 if (!read || read.kind !== "read_content") throw new Error("Expected interface selector read");
 const bytes = new Uint8Array(await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/interfaces.yaml", import.meta.url)).arrayBuffer());
 driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
 driver.send({ kind: "input", event: { kind: "focus", node_id: "shared_interface_0", timestamp: driver.now + 1, source: "button", repeat: false } });
 let effects: ReturnType<typeof driver.send> = [];
 for (let index = 0; index < 63; index++) effects = driver.send({ kind: "input", event: { kind: "focus_next", timestamp: driver.now + 1, source: "button", repeat: false } });
 const current = frame(effects);
 expect(current.focus_id).toBe("shared_interface_63");
 const last = current.nodes.find(node => node.id === "shared_interface_63");
 expect(last && last.clip.height >= last.bounds.height && last.bounds.height > 0).toBe(true);
 const selected = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
 expect(selected.find(effect => effect.kind === "setting_write")).toMatchObject({ kind: "setting_write", key: "interface.select", value: "revision-63" });
});

it("scrolls the actual SD interface list with pointer input", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY });
 const entries: Record<string, { id: string; title: string; description: string }> = {};
 for (let index = 0; index < 8; index++) entries[String(index)] = { id: `revision-${index}`, title: `Interface ${index}`, description: `Description ${index}` };
 driver.send({ kind: "host_root_changed", root: "settings", value: { interfaces: { count: 8, entries } }, rejected: [] });
 const read = driver.send({ kind: "start", interface_id: "fixture", entry_screen: "interfaces.yaml" }).find(effect => effect.kind === "read_content");
 if (!read || read.kind !== "read_content") throw new Error("Expected interface selector read");
 const bytes = new Uint8Array(await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/interfaces.yaml", import.meta.url)).arrayBuffer());
 const initial = frame(driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes }));
 const first = initial.nodes.find(node => node.id === "shared_interface_0");
 if (!first) throw new Error("Expected first interface");
 const scrolled = frame(driver.send({ kind: "input", event: { kind: "scroll", node_id: "shared_interfaces", dx: 0, dy: 180, timestamp: driver.now + 1, source: "pointer", repeat: false } }));
 const moved = scrolled.nodes.find(node => node.id === "shared_interface_0");
 expect(moved && moved.bounds.y < first.bounds.y).toBe(true);
});

it("distinguishes installed revisions with identical interface metadata", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button" });
 const first = "sc-0000000000000000000000000000000000000000";
 const second = "sc-0000000000000000000000000000000000000000-0000";
 const entries = {
  "0": { id: first, title: "Printer", description: "Printer interface" },
  "1": { id: second, title: "Printer", description: "Printer interface" },
 };
 driver.send({ kind: "host_root_changed", root: "settings", value: { interfaces: { count: 2, entries } }, rejected: [] });
 const read = driver.send({ kind: "start", interface_id: "fixture", entry_screen: "interfaces.yaml" }).find(effect => effect.kind === "read_content");
 if (!read || read.kind !== "read_content") throw new Error("Expected interface selector read");
 const bytes = new Uint8Array(await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/interfaces.yaml", import.meta.url)).arrayBuffer());
 const rendered = frame(driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes }));
 const text = rendered.nodes.map(node => node.text);
 expect(text).toContain(first);
 expect(text).toContain(second);
});
