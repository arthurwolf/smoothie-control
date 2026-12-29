// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

it("keeps the scrolled laser Y menu in place through three observation updates", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 800, height: 480 } });
 const axis = { value: 20, unit: "mm", observed_at: 1000, validity: "known" } as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  capabilities: { jog: true }, axes: { x: axis, y: axis, z: axis },
  outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const path = "shared/machine-v1/common/motion.yaml";
  const initial = frame(await load_controller_screen(driver, "laser", path, path));
  const menu = initial.nodes.find(node => node.a11y.label === "Jog Y");
  if (!menu) throw new Error("Missing Jog Y among " + initial.nodes.map(node => node.a11y.label).filter(Boolean).join(", "));
  const wheel = initial.nodes.find(node => node.a11y.label === "XY jog wheel");
  if (!wheel) throw new Error("Missing wheel on laser movement hub");
  const scrolled = driver.send({ kind: "input", event: {
   kind: "scroll", node_id: wheel.id, dx: 0, dy: 277, source: "touch", timestamp: driver.now + 1, repeat: false,
  } });
  expect(scrolled.some(effect => effect.kind === "machine_request")).toBe(false);
  const target = frame(scrolled).nodes.find(node => node.id === menu.id);
  if (!target || target.clip.height <= 0) throw new Error("Jog Y not visible after scrolling the movement hub");
  const x = 134, y = 152;
  expect(target.clip.x).toBeLessThan(x);
  expect(target.clip.x + target.clip.width).toBeGreaterThan(x);
  expect(target.clip.y).toBeLessThan(y);
  expect(target.clip.y + target.clip.height).toBeGreaterThan(y);
  for (const timestamp of [2000, 3000, 4000]) {
   const updated = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp,
    axes: { ...snapshot.axes, y: { ...axis, value: timestamp / 1000, observed_at: timestamp } },
   } }, 1000);
   expect(updated.some(effect => effect.kind === "machine_request")).toBe(false);
   const current = frame(updated).nodes.find(node => node.id === menu.id);
   expect(current?.clip).toEqual(target.clip);
   expect(current?.a11y.label).toBe("Jog Y");
  }
  const effects = (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
   kind: "input", event: { kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false },
  }));
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  expect(effects.find(effect => effect.kind === "read_content")?.path).toBe("shared/machine-v1/motion/jog-axis.yaml");
 } finally {
  driver.runtime.dispose();
 }
});
