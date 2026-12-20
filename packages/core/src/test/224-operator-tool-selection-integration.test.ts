// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type InputEvent, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, load_authored_screen, request_controller_screen, supported_size } from "./runtime_helpers";

const shared_tools = "shared/machine-v1/motion/tools.yaml";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
const layouts = [
 [256, 144, "rect", "button"],
 [640, 172, "rect", "keyboard"],
 [800, 480, "rect", "keyboard"],
 [360, 360, "round", "button"],
 [172, 640, "rect", "encoder"],
] as const;
const cases = families.flatMap(family => layouts.filter(([width, height]) => supported_size(family, width, height)).map(layout => [family, ...layout] as const));
const idle_snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
 capabilities: { tool: true }, axes: {}, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
 tool: { value: 0, unit: "index", observed_at: 1000, validity: "known" },
};

it.each(cases)("%s tool selection at %i × %i with %s display and %s input", async (family, width, height, shape, source) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: { ...config().viewport, width, height, shape, orientation: width < height ? "portrait" : "landscape" } });
 const snapshot = idle_snapshot;
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const prepare = frame(await deliver_authored(driver, request_controller_screen(driver, family, "prepare.yaml")));
  const tool_link = prepare.nodes.find(node => node.a11y.label === "Tool selection");
  if (!tool_link) throw new Error("Prepare must expose tool selection for controllers that support it");
  expect(frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: tool_link.id, source, timestamp: driver.now + 1, repeat: false,
  } })).focus_id).toBe(tool_link.id);
  const opening_tools = driver.send({ kind: "input", event: {
   kind: "activate", source, timestamp: driver.now + 1, repeat: false,
  } });
  expect(opening_tools.some(effect => effect.kind === "machine_request")).toBe(false);
  const content = opening_tools.find(effect => effect.kind === "read_content");
  if (!content) throw new Error("Missing tool selection screen request");
  expect(["tools.yaml", shared_tools]).toContain(content.path);
  const loaded = await load_authored_screen(driver, content, shared_tools);
  expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
  const initial = frame(loaded);
  expect(initial.nodes.some(node => node.text === "Controller reports T0")).toBe(true);
  expect(initial.nodes.find(node => node.a11y.label === "Select tool 0")?.interaction.enabled).toBe(false);
  const target = initial.nodes.find(node => node.a11y.label === "Select tool 1");
  if (!target) throw new Error("Missing tool selection control");
  expect(target.interaction.enabled).toBe(true);
  if (width === 640 && height === 172) {
   const choices = initial.nodes.filter(node => /^Select tool [0-3]$/u.test(node.a11y.label ?? ""));
   expect(choices).toHaveLength(4);
   for (const choice of choices) {
    expect(choice.clip.width).toBeCloseTo(choice.bounds.width, 1);
    expect(choice.clip.height).toBeCloseTo(choice.bounds.height, 1);
   }
  }
  const focus = driver.send({ kind: "input", event: {
   kind: "focus", node_id: target.id, source, timestamp: driver.now + 1, repeat: false,
  } });
  expect(focus.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(frame(focus).focus_id).toBe(target.id);
  const activation = driver.send({ kind: "input", event: {
   kind: "activate", source, timestamp: driver.now + 1, repeat: false,
  } });
  const requests = activation.filter(effect => effect.kind === "machine_request");
  expect(requests.map(effect => effect.intent)).toEqual([{ kind: "set_tool", tool: 1 }]);
  const request = requests[0];
  if (!request) throw new Error("Missing tool selection request");
  const pending = frame(activation);
  expect(pending.nodes.some(node => node.text === "Request pending.")).toBe(true);
  expect(pending.nodes.filter(node => /^Select tool [0-3]$/u.test(node.a11y.label ?? ""))
   .every(node => !node.interaction.enabled)).toBe(true);
  const acknowledged = frame(driver.send({
   kind: "machine_completed", key: request.key, delivery_state: "acknowledged",
   result: { ok: true, value: null },
  }));
  expect(acknowledged.nodes.some(node => node.text === "Request accepted")).toBe(true);
  expect(acknowledged.nodes.some(node => node.text === "Controller reports T0")).toBe(true);
  const observed = frame(driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: 1001, tool: { value: 1, unit: "index", observed_at: 1001, validity: "known" },
  } }));
  expect(observed.nodes.some(node => node.text === "Controller reports T1")).toBe(true);
  expect(observed.nodes.find(node => node.a11y.label === "Select tool 1")?.interaction.enabled).toBe(false);
  const detail_link = observed.nodes.find(node => node.a11y.label === "Tool 2 details");
  if (!detail_link) throw new Error("Missing tool detail link");
  let detail_focus = observed;
  for (let step = 0; step < observed.nodes.length && detail_focus.focus_id !== detail_link.id; step++) {
   const traversal = driver.send({ kind: "input", event: {
    kind: "focus_next", source, timestamp: driver.now + 1, repeat: false,
   } });
   expect(traversal.some(effect => effect.kind === "machine_request")).toBe(false);
   detail_focus = frame(traversal);
  }
  const revealed_link = detail_focus.nodes.find(node => node.id === detail_focus.focus_id);
  expect(revealed_link?.id).toBe(detail_link.id);
  if (!revealed_link) throw new Error("Missing the focused tool detail link");
  expect(revealed_link.clip.height).toBeCloseTo(revealed_link.bounds.height, 1);
  const opening_detail = driver.send({ kind: "input", event: {
   kind: "activate", source, timestamp: driver.now + 1, repeat: false,
  } });
  expect(opening_detail.some(effect => effect.kind === "machine_request")).toBe(false);
  const detail_content = opening_detail.find(effect => effect.kind === "read_content");
  if (!detail_content) throw new Error("Missing tool detail screen request");
  expect(["tool-detail.yaml", "shared/machine-v1/motion/tool-detail.yaml"]).toContain(detail_content.path);
  const detail_url = new URL(detail_content.path.startsWith("shared/") ? `../../../../examples/shared-screens/${detail_content.path.slice(7)}` : `../../../../examples/interface-sets/${family}/tool-detail.yaml`, import.meta.url);
  const detail_bytes = new Uint8Array(await Bun.file(detail_url).arrayBuffer());
  const detail = frame(driver.send({
   kind: "content_loaded", key: detail_content.key, path: detail_content.path, bytes: detail_bytes,
  }));
  expect(detail.nodes.some(node => node.text === "Reported tool")).toBe(true);
  const reported_tool = detail.nodes.find(node => node.text === "T1");
  if (!reported_tool) throw new Error("Missing controller-reported tool");
  const detail_target = detail.nodes.find(node => node.a11y.label === "Request tool 2");
  if (!detail_target) throw new Error("Missing request control for the reviewed tool");
  expect(detail_target.interaction.enabled).toBe(true);
  expect(reported_tool.bounds.y).toBeLessThan(detail_target.bounds.y);
  expect(frame(driver.send({ kind: "input", event: {
   kind: "focus", node_id: detail_target.id, source, timestamp: driver.now + 1, repeat: false,
  } })).focus_id).toBe(detail_target.id);
  const detail_activation = driver.send({ kind: "input", event: {
   kind: "activate", source, timestamp: driver.now + 1, repeat: false,
  } });
  const detail_requests = detail_activation.filter(effect => effect.kind === "machine_request");
  expect(detail_requests.map(effect => effect.intent)).toEqual([{ kind: "set_tool", tool: 2 }]);
  const detail_request = detail_requests[0];
  if (!detail_request) throw new Error("Missing request for the reviewed tool");
  const short_rectangle = (width === 256 && height === 144) || (width === 640 && height === 172);
  if (short_rectangle) {
   const stale_detail = frame(driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, timestamp: 1002, machine_state: "unknown",
    tool: { value: 1, unit: "index", observed_at: 1001, validity: "stale" },
   } }));
   const readback = stale_detail.nodes.find(node => node.text === "No reading");
   if (!readback) throw new Error("Missing stale tool readback");
   expect(readback.clip.height).toBeCloseTo(readback.bounds.height, 1);
   expect(stale_detail.nodes.find(node => node.a11y.label === "Request tool 2")?.interaction.enabled).toBe(false);
  }
  const uncertain = frame(driver.send({
   kind: "machine_completed", key: detail_request.key, delivery_state: "outcome_unknown",
   result: { ok: false, error: { code: "timeout", message: "Synthetic reply loss", retryable: false } },
  }));
  expect(uncertain.nodes.some(node => node.text === "Delivery not confirmed")).toBe(true);
  const expected_readback = short_rectangle ? "No reading" : "T1";
  expect(uncertain.nodes.some(node => node.text === expected_readback)).toBe(true);
  const back = driver.send({ kind: "input", event: {
   kind: "back", source, timestamp: driver.now + 1, repeat: false,
  } });
  expect(back.some(effect => effect.kind === "machine_request")).toBe(false);
  const returned = frame(back);
  expect(returned.focus_id).toBe(detail_link.id);
  expect(returned.nodes.some(node => node.text === "Delivery not confirmed")).toBe(true);
  // Stale data keeps the authored screen visible. Losing the connection replaces it.
  const stale_effects = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, timestamp: 1003, machine_state: "unknown",
   tool: { value: 1, unit: "index", observed_at: 1000, validity: "stale" },
  } });
  expect(stale_effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const stale = frame(stale_effects);
  expect(stale.nodes.some(node => node.text === "Current tool unavailable")).toBe(true);
  const stale_controls = stale.nodes.filter(node => /^Select tool [0-3]$/u.test(node.a11y.label ?? ""));
  expect(stale_controls).toHaveLength(4);
  expect(stale_controls.every(node => !node.interaction.enabled)).toBe(true);
  const offline = driver.send({ kind: "machine_snapshot", snapshot: {
   ...snapshot, session_id: 2, connection_state: "disconnected", machine_state: "unknown",
  } });
  expect(offline.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
  const disconnected = frame(offline);
  expect(disconnected.nodes.some(node => node.a11y.label === "Retry connection")).toBe(true);
  expect(disconnected.nodes.filter(node => /^Select tool [0-3]$/u.test(node.a11y.label ?? ""))).toHaveLength(0);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(families)("%s touch selects a visible tool on the wide panel", async family => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY,
  viewport: { ...config().viewport, width: 800, height: 480 } });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: idle_snapshot });
  const started = driver.send({ kind: "start", interface_id: family, entry_screen: shared_tools });
  const content = started.find(effect => effect.kind === "read_content");
  if (!content) throw new Error("Missing tool selection screen request");
  const loaded = frame(await load_authored_screen(driver, content, shared_tools));
  const tool = loaded.nodes.find(node => node.a11y.label === "Select tool 1");
  if (!tool) throw new Error("Missing tool selection control");
  expect(tool.clip.width).toBe(tool.bounds.width);
  expect(tool.clip.height).toBe(tool.bounds.height);
  const x = tool.bounds.x + tool.bounds.width / 2;
  const y = tool.bounds.y + tool.bounds.height / 2;
  const down: InputEvent = {
   kind: "pointer_down", source: "touch", id: 1, x, y, timestamp: driver.now + 1, repeat: false,
  };
  expect(driver.send({ kind: "input", event: down }).some(effect => effect.kind === "machine_request")).toBe(false);
  const up = driver.send({ kind: "input", event: { ...down, kind: "pointer_up", timestamp: driver.now + 1 } });
  expect(up.flatMap(effect => effect.kind === "machine_request" ? [effect.intent] : []))
   .toEqual([{ kind: "set_tool", tool: 1 }]);
  expect(frame(up).nodes.some(node => node.text === "Request pending.")).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});
