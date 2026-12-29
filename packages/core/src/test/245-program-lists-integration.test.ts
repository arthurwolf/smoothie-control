// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type JsonValue, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame } from "./runtime_helpers";

/** Load the actual Pi list screen without a media device or controller. */
async function open_programs(driver: Driver, path: string): Promise<RenderFrame> {
 const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/" + path, import.meta.url)).bytes();
 const read = driver.send({ kind: "start", interface_id: "fixture", entry_screen: path }).find(e => e.kind === "read_content");
 if (!read) throw Error("No program list request");
 return frame(driver.send({ kind: "content_loaded", path, key: read.key, bytes }));
}

it.each([[800,480],[320,240],[172,640],[640,172],[256,144],[1024,600]])("distinguishes local and mounted program states at %i × %i", async (width,height) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, capabilities: { target_pi: true }, controls: "two_button",
  viewport: { ...config().viewport, width, height, orientation: width < height ? "portrait" : "landscape" } });
 /** Update only host observations, without writing a preference or sending a command. */
 function observe(value: JsonValue): RenderFrame {
  const effects = driver.send({ kind: "host_root_changed", root: "live", value, rejected: [] });
  expect(effects.some(e => e.kind === "setting_write" || e.kind === "machine_request")).toBe(false);
  return frame(effects);
 }
 /** Select an action by its physical focus identity. */
 function activate(node_id: string) {
  driver.send({ kind: "input", event: { kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
  return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
 }
 /** Select an explicit ordering without requesting a scan, review or import. */
 function sortPrograms(source: "local" | "mounted", index: 0 | 1 | 2): RenderFrame {
  const id = source + "_programs_sort";
  const opened = activate(id + ".trigger");
  const chosen = activate(id + ".hit." + index);
  expect([...opened, ...chosen].filter(e => e.kind === "machine_request" || e.kind === "setting_write" || e.kind === "diagnostic")).toEqual([]);
  return frame(chosen);
 }
 try {
  const initial = await open_programs(driver,"local-programs.yaml");
  for (const id of ["local_programs_media", "local_programs_back", "local_programs_stop"]) {
   const button = initial.nodes.find(n => n.id === id);
   if (!button) throw Error("Missing " + id);
   expect(button.clip.height).toBeGreaterThanOrEqual(button.bounds.height - 1);
   expect(button.clip.width).toBeGreaterThanOrEqual(button.bounds.width - 1);
  }
  expect(initial.nodes.map(n => n.text)).toContain("Library unavailable");
  const limited = observe({program_library: {available: true, entries: [], truncated: true}});
  expect(limited.nodes.map(n => n.text)).toContain("Try Refresh");
  expect(limited.nodes.map(n => n.text)).not.toContain("Open Media to import a program");
  const empty = observe({ program_library: { available: true, entries: [] } });
  expect(empty.nodes.map(n => n.text)).toContain("No programs imported");
  const entries = [{ key: "part.nc", text: "part.nc", value: { bytes: 42 } }];
  const listed = observe({ program_library: { available: true, entries, bytes_by_name: { "part.nc": 42 } } });
  expect(listed.nodes.map(n => n.text)).not.toContain("No programs imported");
  expect(listed.nodes.find(n => n.id === "local_programs_entries")?.bounds.height).toBe(56);
  expect(listed.nodes.find(n => n.id === "local_programs_sort.trigger")?.interaction.enabled).toBe(false);
  driver.send({kind: "input", event: {kind: "select_item", node_id: "local_programs_entries",
   item_key: "part.nc", source: "touch", timestamp: driver.now + 1, repeat: false}});
  const library = {available: true, entries, bytes_by_name: {"part.nc": 42}};
  const bounds = {type: "result", filename: "part.nc", programmed_endpoint_bounds_mm: {X: [-2.5, 0], Z: [0, 15]}};
  const reviewed = observe({program_library: library, program_review: bounds});
  expect(reviewed.nodes.find(n => n.id === "local_programs_selected_size.value")?.text).toBe("42B");
  expect(reviewed.nodes.find(n => n.id === "programmed_endpoints_x.value")?.text).toBe("-2.5 to 0");
  expect(reviewed.nodes.find(n => n.id === "programmed_endpoints_z.value")?.text).toBe("0 to 15");
  expect(reviewed.nodes.some(n => n.id === "programmed_endpoints_y")).toBe(false);
  for (const patch of [{first_unsupported_line: 8}, {filename: "other.nc"}, {type: "error", message: "Invalid file"}] as const) {
   const invalid = observe({program_library: library, program_review: {...bounds, ...patch}});
   expect(invalid.nodes.some(n => n.id === "local_programs_review_bounds")).toBe(false);
  }
  const sending = observe({program_library: library, program_transfer: {type: "pending", message: "Sending"}});
  for (const id of ["local_programs_refresh", "local_programs_review"]) {
   expect(sending.nodes.find(n => n.id === id)?.interaction.enabled).toBe(false);
  }
  expect(sending.nodes.find(n => n.id === "local_programs_back")?.interaction.enabled).toBe(true);
  expect(sending.nodes.some(n => n.id === "local_programs_cancel_upload")).toBe(false);
  const upload = observe({program_library: library, program_transfer: {type: "pending", upload: true, message: "Sending · 38%"}});
  expect(upload.nodes.find(n => n.id === "local_programs_transfer_status")?.text).toBe("Sending · 38%");
  const cancel = activate("local_programs_cancel_upload");
  expect(cancel.filter(e => e.kind === "setting_write")).toEqual([
   {kind: "setting_write", key: "program_library.cancel_upload", value: true}]);
  expect(cancel.some(e => e.kind === "machine_request")).toBe(false);
  const interrupted = observe({program_library: library, program_transfer: {type: "uncertain", message: "Check storage"}});
  expect(interrupted.nodes.find(n => n.id === "local_programs_transfer_status")?.text).toBe("Check storage");
  expect(interrupted.nodes.find(n => n.id === "local_programs_review")?.interaction.enabled).toBe(true);
  const review = {filename: "part.nc", type: "result", program_bytes: 42, has_mounted_source: true};
  const recovery = {blocked: true, can_check: true, message: "Unconfirmed selection"};
  const prior = observe({program_library: library, program_review: review, program_recovery: recovery,
   program_transfer: {type: "verified"}, controller_identity: {device_binding: "installation_marker"}});
  expect(prior.nodes.find(n => n.id === "local_programs_unconfirmed")?.text).toBe(recovery.message);
  expect(prior.nodes.some(n => n.id === "local_programs_transfer" || n.id === "local_programs_select")).toBe(false);
  const inspection = activate("local_programs_inspected");
  expect(inspection.some(e => e.kind === "machine_request")).toBe(false);
  expect(inspection.filter(e => e.kind === "setting_write")).toEqual([
   {kind: "setting_write", key: "program_library.inspected", value: true}]);
  const damaged = observe({program_library: library, program_review: review, program_recovery: {blocked: true},
   controller_identity: {device_binding: "usb_serial"}});
  expect(damaged.nodes.some(n => n.id === "local_programs_inspected" || n.id === "local_programs_select")).toBe(false);
  const opened = observe({program_library: library, program_review: {filename: "part.nc", type: "result"},
   program_transfer: {type: "selected", message: "Reviewed program selected on controller."}});
  expect(opened.nodes.find(n => n.id === "local_programs_transfer_status")?.text)
   .toBe("Reviewed program selected on controller. part.nc · No start command sent.");
  const sizes = [0, 999, 1000, 14000, 14250, 999950, 1000000000];
  const sample = sizes.map(bytes => ({ key: String(bytes), text: "part.nc", value: { bytes } }));
  const rows = observe({program_library:{available:true,entries:sample}}).nodes.find(n=>n.id==="local_programs_entries");
  expect(rows?.style.text_role).toBe("file_name");
  expect(rows?.list_items?.map(item=>item.text.split(" ").at(-1))).toEqual(["0B","999B","1kB","14kB","14.3kB","1MB","1GB"]);
  const bigger = {key:"a.nc",text:"a.nc",value:{bytes:2300}};
  observe({program_library:{available:true,entries:[...entries,bigger]}});
  const named = sortPrograms("local", 1).nodes.find(n => n.id === "local_programs_entries");
  expect(named?.list_keys).toEqual(["a.nc","part.nc"]);
  expect(named?.list_items?.[0]?.text).toContain("2.3kB");
  expect(sortPrograms("local", 2).nodes.find(n => n.id === "local_programs_entries")?.list_keys).toEqual(["a.nc","part.nc"]);
  expect(sortPrograms("local", 0).nodes.find(n => n.id === "local_programs_entries")?.list_keys).toEqual(["part.nc","a.nc"]);
  const media = activate("local_programs_media");
  expect(media.filter(e => e.kind === "setting_write")).toEqual([{ kind: "setting_write", key: "program_library.scan_media", value: true }]);
  const read = media.find(e => e.kind === "read_content");
  if (!read) throw Error("No mounted program list request");
  expect(read.path).toBe("shared/device-v1/responsive/mounted-programs.yaml");
  const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/mounted-programs.yaml", import.meta.url)).bytes();
  const unscanned = frame(driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes }));
  expect(unscanned.nodes.map(n => n.text)).toContain("Media not scanned");
  const pending = observe({ program_media: { type: "pending" } });
  expect(pending.nodes.map(n => n.text)).toContain("Scanning mounted media…");
  expect(pending.nodes.find(n => n.id === "mounted_programs_refresh")?.interaction.enabled).toBe(false);
  const failed = observe({ program_media: { type: "error", message: "Media removed" } });
  expect(failed.nodes.map(n => n.text)).toContain("Media removed");
  const result = observe({ program_media: { type: "result", entries: [] } });
  expect(result.nodes.map(n => n.text)).toContain("No programs found");
  expect(result.nodes.find(n => n.id === "mounted_programs_import")?.interaction.enabled).toBe(false);
  expect(activate("mounted_programs_refresh").filter(e => e.kind === "setting_write"))
   .toEqual([{ kind: "setting_write", key: "program_library.scan_media", value: true }]);
  const files = observe({ program_media: { type: "result", entries, listed_keys: { "part.nc": true } } });
  const list = files.nodes.find(n => n.id === "mounted_programs_entries");
  if (!list) throw Error("Missing mounted list");
  // The Pi renderer resolves a released list row to its key in display/editor.cpp.
  const key = list.list_keys?.[0];
  if (!key || key !== "part.nc") throw Error("Unexpected media row");
  const selected = driver.send({ kind: "input", event: { kind: "select_item", node_id: list.id,
   item_key: key, source: "touch", timestamp: driver.now + 1, repeat: false } });
  expect(selected.some(e => e.kind === "setting_write" || e.kind === "machine_request")).toBe(false);
  expect(frame(selected).nodes.find(n => n.id === "mounted_programs_import")?.interaction.enabled).toBe(true);
  expect(activate("mounted_programs_import").filter(e => e.kind === "setting_write"))
   .toEqual([{ kind: "setting_write", key: "program_library.import_media", value: "part.nc" }]);
  const copies = [
   {key: "usb-a/part.nc", text: "Drive A/part.nc", value: {bytes: 10}},
   {key: "usb-b/part.nc", text: "Drive B/part.nc", value: {bytes: 20}},
  ];
  const scanned = {type: "result", entries: copies, listed_keys: {"usb-a/part.nc": true, "usb-b/part.nc": true},
   display_paths: {"usb-a/part.nc": "Drive A/part.nc", "usb-b/part.nc": "Drive B/part.nc"}};
  observe({program_media: scanned});
  driver.send({kind: "input", event: {kind: "select_item", node_id: list.id, item_key: "usb-a/part.nc",
   source: "touch", timestamp: driver.now + 1, repeat: false}});
  const reordered = sortPrograms("mounted", 2);
  expect(reordered.nodes.find(n => n.id === list.id)?.list_keys).toEqual(["usb-b/part.nc", "usb-a/part.nc"]);
  expect(reordered.nodes.find(n => n.id === "mounted_programs_path")?.text).toBe("Drive A/part.nc");
  expect(activate("mounted_programs_import").filter(e => e.kind === "setting_write"))
   .toEqual([{kind: "setting_write", key: "program_library.import_media", value: "usb-a/part.nc"}]);
  const removed = observe({program_media: {...scanned, entries: copies.slice(1), listed_keys: {"usb-b/part.nc": true}},
   program_media_import: {type: "error", message: "Media removed"}});
  expect(removed.nodes.find(n => n.id === "mounted_programs_import")?.interaction.enabled).toBe(false);
  expect(removed.nodes.find(n => n.id === "mounted_programs_selection_status.message")?.text).toBe("Previous selection is gone.");
  expect(removed.nodes.find(n => n.id === "mounted_programs_import_status")?.text).toBe("Media removed");
 } finally {
  driver.runtime.dispose();
 }
});
