import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

it.each([[256, 144, "rect"], [640, 172, "rect"], [800, 480, "rect"], [240, 240, "rect"], [240, 240, "round"], [480, 220, "rect"], [172, 640, "rect"]] as const)(
 "opens data storage and refreshes it on a %i × %i %s Pi panel", async (width, height, shape) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, controls: "two_button",
  viewport: {...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape"}});
 try {
  driver.send({kind: "host_root_changed", root: "settings", value: {interfaces: {count: 0, entries: {}}}});
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen: "shared/device-v1/responsive/interfaces.yaml"})
   .find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing interface chooser");
  const chooser = frame(driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request)}));
  expect(chooser.nodes.find(node => node.id === "shared_interface_storage")?.interaction.enabled).toBe(true);
  driver.send({kind: "input", event: {kind: "focus", node_id: "shared_interface_storage", source: "button", timestamp: driver.now + 1, repeat: false}});
  const open = driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
  const storage = open.find(effect => effect.kind === "read_content");
  if (!storage) throw new Error("Missing screen storage route");
  const screen = frame(driver.send({kind: "content_loaded", key: storage.key, path: storage.path, bytes: await authored_screen_bytes(storage)}));
  expect(screen.nodes.find(node => node.id === "pi_data_storage")?.interaction.enabled).toBe(true);
  driver.send({kind: "input", event: {kind: "focus", node_id: "pi_data_storage", source: "button", timestamp: driver.now + 1, repeat: false}});
  const selected = driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
  const data = selected.find(effect => effect.kind === "read_content");
  if (!data) throw new Error("Missing data storage route");
  expect(data.path).toBe("shared/device-v1/responsive/pi-data-storage.yaml");
  driver.send({kind: "content_loaded", key: data.key, path: data.path, bytes: await authored_screen_bytes(data)});
  const ready = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_storage: {type: "ready", space: "At last check: 3.0 GB available of 10.0 GB", message: "At last check, data storage was mounted read-write."}}}));
  expect(ready.nodes.find(node => node.id === "pi_storage_space")?.text).toBe("At last check: 3.0 GB available of 10.0 GB");
  driver.send({kind: "input", event: {kind: "focus", node_id: "pi_storage_refresh", source: "button", timestamp: driver.now + 1, repeat: false}});
  const refresh = driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
  expect(refresh.some(effect => effect.kind === "setting_write" && effect.key === "pi_storage.refresh" && effect.value === true)).toBe(true);
  const pending = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_storage: {type: "pending", message: "Checking data storage…"}}}));
  expect(pending.nodes.find(node => node.id === "pi_storage_refresh")?.interaction.enabled).toBe(false);
  expect(pending.nodes.filter(node => node.text === "Checking data storage…")).toHaveLength(1);
  expect(pending.nodes.some(node => node.id === "pi_storage_message")).toBe(false);
  const checking = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_storage: {type: "pending", message: ""}}}));
  expect(checking.nodes.filter(node => node.text === "Checking data storage…")).toHaveLength(1);
  const blank = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_storage: {type: "error", space: "", message: ""}}}));
  expect(blank.nodes.find(node => node.id === "pi_storage_error.message")?.text).toBe("Data storage check failed.");
  expect(blank.nodes.find(node => node.id === "pi_storage_space")?.text).toBe("No reading");
  expect(blank.nodes.some(node => node.id === "pi_storage_error.close")).toBe(false);
  const failed = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_storage: {type: "error", message: "Data storage is unavailable or could not be checked."}}}));
  expect(failed.nodes.find(node => node.id === "pi_storage_space")?.text).toBe("No reading");
  expect(failed.nodes.find(node => node.id === "pi_storage_refresh")?.interaction.enabled).toBe(true);
  const error = failed.nodes.find(node => node.id === "pi_storage_error.message");
  expect(error?.text).toBe("Data storage is unavailable or could not be checked.");
  expect(pending.nodes.some(node => node.id === "pi_storage_error.message")).toBe(false);
  if (height <= 220) {
   for (const state of [ready, pending, failed]) {
    for (const id of ["pi_storage_refresh", "pi_storage_back"]) {
     const button = state.nodes.find(node => node.id === id);
     expect(button?.clip.height).toBe(button?.bounds.height);
     expect(button?.clip.height).toBeGreaterThanOrEqual(46);
     expect(button?.clip.width).toBe(button?.bounds.width);
    }
   }
  }
  const recovered = frame(driver.send({kind: "host_root_changed", root: "live", value: {
   pi_storage: {type: "ready", message: "At last check, data storage was read-only."}
  }}));
  expect(recovered.nodes.some(node => node.id === "pi_storage_error.message")).toBe(false);
  expect(recovered.nodes.find(node => node.id === "pi_storage_message")?.text).toBe("At last check, data storage was read-only.");
 } finally { driver.runtime.dispose(); }
});

it("keeps Raspberry Pi data storage out of other hosts", async () => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: false}});
 try {
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen: "shared/device-v1/responsive/storage.yaml"})
   .find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing screen storage route");
  const screen = frame(driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request)}));
  expect(screen.nodes.some(node => node.id === "pi_data_storage")).toBe(false);
 } finally { driver.runtime.dispose(); }
});

it.each([[800, 480, "rect"], [256, 144, "rect"], [172, 640, "rect"], [360, 360, "round"]] as const)(
 "opens data storage from disconnected Pi setup and returns at %i × %i %s", async (width, height, shape) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, controls: "two_button",
  viewport: {...config().viewport, width, height, shape}});
 try {
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen: "shared/device-v1/responsive/pi-recovery-setup.yaml"})
   .find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing device setup route");
  const setup = frame(driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request)}));
  expect(setup.nodes.find(node => node.id === "pi_recovery_setup_notice.message")?.text)
   .toBe("Machine state may be unknown. Check the controller before returning.");
  expect(setup.nodes.some(node => node.id === "pi_recovery_setup_notice.close")).toBe(false);
  const focused = frame(driver.send({kind: "input", event: {kind: "focus", node_id: "pi_setup_data_storage", source: "button", timestamp: driver.now + 1, repeat: false}}));
  expect(focused.nodes.find(node => node.id === "pi_setup_exit")?.bounds).toEqual(setup.nodes.find(node => node.id === "pi_setup_exit")?.bounds);
  expect(focused.nodes.find(node => node.id === "pi_setup_data_storage")?.clip.height).toBeGreaterThan(0);
  const opened = driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
  const data = opened.find(effect => effect.kind === "read_content");
  if (!data) throw new Error("Missing data storage route");
  driver.send({kind: "content_loaded", key: data.key, path: data.path, bytes: await authored_screen_bytes(data)});
  const returned = frame(driver.send({kind: "input", event: {kind: "back", source: "button", timestamp: driver.now + 1, repeat: false}}));
  expect(returned.nodes.some(node => node.id === "pi_setup_data_storage")).toBe(true);
  expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
 } finally { driver.runtime.dispose(); }
});
