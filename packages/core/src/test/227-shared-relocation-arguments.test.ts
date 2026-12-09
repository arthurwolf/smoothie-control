import { expect, it } from "bun:test";
import { COMPONENT_REGISTRY, type CoreEffect, type MachineSnapshot } from "@smoothie-control/contracts";
import { authored_screen_bytes, Driver, frame, load_authored_screen } from "./runtime_helpers";

const idle: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 0,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
};

/** A shared screen links to a family path that is now a relocation redirect; the caller's argument must reach the destination. */
it("passes the caller's work-coordinate choice through the relocation redirect of the cnc set", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY });
 try {
  driver.send({ kind: "machine_snapshot", snapshot: idle });
  const start = driver.send({ kind: "start", entry_screen: "shared/machine-v1/motion/coordinate-systems.yaml", interface_id: "cnc" });
  const first = start.find(effect => effect.kind === "read_content");
  if (!first || first.kind !== "read_content") throw new Error("Missing coordinate systems request");
  const list = frame(driver.send({ kind: "content_loaded", key: first.key, path: first.path, bytes: await authored_screen_bytes(first) }));
  const choice = list.nodes.find(node => node.a11y.label.includes("G55") && node.interaction.enabled);
  if (!choice) throw new Error("Missing G55 entry");
  driver.send({ kind: "input", event: { kind: "focus", node_id: choice.id, source: "button", timestamp: driver.now + 1, repeat: false } });
  const opened: readonly CoreEffect[] = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  const request = opened.find(effect => effect.kind === "read_content");
  if (!request || request.kind !== "read_content") throw new Error("Missing coordinate system request");
  expect(request.path).toBe("coordinate-system.yaml");
  const shown = frame(await load_authored_screen(driver, request, "shared/machine-v1/motion/coordinate-system.yaml"));
  expect(shown.nodes.some(node => node.text === "G55")).toBe(true);
  expect(shown.nodes.some(node => node.text === "G54")).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});
