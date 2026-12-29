import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

it.each([[800, 480, "rect"], [320, 240, "rect"], [240, 240, "round"], [480, 220, "rect"], [172, 640, "rect"]] as const)(
 "shows the saved and active Pi hostname at %i × %i %s", async (width, height, shape) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
  viewport: {...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape"}});
 try {
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen: "shared/device-v1/responsive/pi-hostname.yaml"})
   .find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing hostname screen");
  driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request)});
  const unknown = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_hostname: {observation_stale: true}}}));
  expect(unknown.nodes.find(node => node.id === "pi_hostname_active")?.text).toBe("Active hostname not checked");
  const missing = frame(driver.send({kind: "host_root_changed", root: "live", value: {
   pi_hostname: {observation_stale: false, active: "", saved: ""}
  }}));
  expect(missing.nodes.find(node => node.id === "pi_hostname_active")?.text).toBe("At last check, active: unknown");
  expect(missing.nodes.find(node => node.id === "pi_hostname_saved")?.text).toBe("At last check, no hostname was saved by the panel");
  const observed = frame(driver.send({kind: "host_root_changed", root: "live", value: {
   pi_hostname: {observation_stale: false, active: "current-panel", saved: "requested-panel"}
  }}));
  expect(observed.nodes.find(node => node.id === "pi_hostname_active")?.text).toBe("At last check, active: current-panel");
  expect(observed.nodes.find(node => node.id === "pi_hostname_saved")?.text).toBe("At last check, saved: requested-panel");
  const input = () => ({source: "keyboard" as const, timestamp: driver.now + 1, repeat: false});
  driver.send({kind: "input", event: {kind: "focus", node_id: "pi_hostname_name", ...input()}});
  driver.send({kind: "input", event: {kind: "text", text: "workshop-pi", edit_mode: "replace", ...input()}});
  const entered = frame(driver.send({kind: "input", event: {kind: "key", key: "Enter", modifiers: [], pressed: true, ...input()}}));
  expect(entered.nodes.find(node => node.id === "pi_hostname_apply")?.interaction.enabled).toBe(true);
  driver.send({kind: "input", event: {kind: "focus", node_id: "pi_hostname_apply", ...input()}});
  const effects = driver.send({kind: "input", event: {kind: "activate", ...input()}});
  expect(effects.find(effect => effect.kind === "setting_write" && effect.key === "pi_hostname.apply"))
   .toMatchObject({value: "workshop-pi"});
  const pending = frame(driver.send({kind: "host_root_changed", root: "live", value: {
   pi_hostname: {pending: true, applying: true, error: "Previous attempt failed"}
  }}));
  expect(pending.nodes.find(node => node.id === "pi_hostname_status")?.text).toBe("Updating hostname…");
  expect(pending.nodes.some(node => node.id === "pi_hostname_error.message")).toBe(false);
  expect(pending.nodes.find(node => node.id === "pi_hostname_apply")?.interaction.enabled).toBe(false);
  expect(pending.nodes.find(node => node.id === "pi_hostname_check")?.interaction.enabled).toBe(false);
  const uncertain = frame(driver.send({kind: "host_root_changed", root: "live", value: {
   pi_hostname: {observation_stale: true, error: "Hostname outcome is uncertain; check again."}
  }}));
  expect(uncertain.nodes.some(node => node.id === "pi_hostname_status")).toBe(false);
  const status = uncertain.nodes.find(node => node.id === "pi_hostname_error.message");
  expect(status?.text).toBe("Hostname outcome is uncertain; check again.");
  expect(status && status.bounds.y < status.clip.y + status.clip.height &&
   status.clip.y < status.bounds.y + status.bounds.height).toBe(true);
  driver.send({kind: "input", event: {kind: "focus", node_id: "pi_hostname_check", ...input()}});
  const check = driver.send({kind: "input", event: {kind: "activate", ...input()}});
  expect(check.find(effect => effect.kind === "setting_write" && effect.key === "pi_hostname.check"))
   .toMatchObject({value: true});
 } finally { driver.runtime.dispose(); }
});

it.each(["shared/device-v1/responsive/ethernet.yaml", "shared/device-v1/responsive/pi-recovery-setup.yaml"])(
 "opens Pi hostname from %s", async entry_screen => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true}, controls: "two_button",
  viewport: {...config().viewport, width: 320, height: 240}});
 try {
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen})
   .find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing setup screen");
  driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request)});
  const node_id = entry_screen.endsWith("ethernet.yaml") ? "ethernet_pi_hostname" : "pi_setup_hostname";
  const input = () => ({source: "button" as const, timestamp: driver.now + 1, repeat: false});
  driver.send({kind: "input", event: {kind: "focus", node_id, ...input()}});
  const opened = driver.send({kind: "input", event: {kind: "activate", ...input()}});
  expect(opened.find(effect => effect.kind === "read_content")).toMatchObject({path: "shared/device-v1/responsive/pi-hostname.yaml"});
  expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
 } finally { driver.runtime.dispose(); }
});

it("keeps Pi hostname controls out of Ethernet settings on other hosts", async () => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: false}});
 try {
  const request = driver.send({kind: "start", interface_id: "printer", entry_screen: "shared/device-v1/responsive/ethernet.yaml"})
   .find(effect => effect.kind === "read_content");
  if (!request) throw new Error("Missing Ethernet screen");
  const screen = frame(driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request)}));
  expect(screen.nodes.some(node => node.id === "ethernet_pi_hostname")).toBe(false);
 } finally { driver.runtime.dispose(); }
});
