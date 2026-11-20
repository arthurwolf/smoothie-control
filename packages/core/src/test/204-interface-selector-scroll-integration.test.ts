// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { Driver, frame } from "./runtime_helpers";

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
