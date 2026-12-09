// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
const viewports = [
 { width: 800, height: 480, shape: "rect" },
 { width: 320, height: 240, shape: "rect" },
 { width: 172, height: 640, shape: "rect" },
 { width: 360, height: 360, shape: "round" },
] as const;
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Alarm", timestamp: 1000,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, job: { state: "idle" },
 alarms: [{ code: "first", message: "Probe failed to trigger" }, { code: "last", message: "Inspect the probe connection" }],
};

it("reads alarms while connected and closes the alarm dialog when recovery interrupts it", async () => {
 for (const family of families) {
  for (const viewport of viewports) {
   const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, ...viewport } });
   try {
    driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, alarms: [] } });
    const empty = frame(await load_controller_screen(driver, family, "shared/machine-v1/diagnostics/alarms.yaml", "shared/machine-v1/diagnostics/alarms.yaml"));
    expect(empty.nodes.some(node => node.id === "read-alarm-messages")).toBe(false);
    driver.send({ kind: "machine_snapshot", snapshot });
    const open = () => {
     driver.send({ kind: "input", event: { kind: "focus", node_id: "read-alarm-messages", timestamp: driver.now + 1, source: "button", repeat: false } });
     const opened = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
     const dialog = opened.find(effect => effect.kind === "platform_dialog");
     if (!dialog) throw new Error(`Expected Alarms dialog for ${family} at ${viewport.width} × ${viewport.height} while connected`);
     expect(dialog.dialog.text).toContain("Probe failed to trigger\n\nInspect the probe connection");
     expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
     return dialog;
    };
    const dialog = open();
    const returned = frame(driver.send({ kind: "dialog_result", key: dialog.key, dialog_id: dialog.dialog.id, result: "done" }));
    expect(returned.focus_id).toBe("read-alarm-messages");

    const interrupted_dialog = open();
    const interrupted = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, connection_state: "disconnected" } });
    expect(interrupted.some(effect => effect.kind === "cancel" && effect.key.request_id === interrupted_dialog.key.request_id)).toBe(true);
    expect(driver.runtime.get_snapshot().screen_id).toBe("system_connection_recovery");
    const recovered = frame(driver.send({ kind: "machine_snapshot", snapshot }));
    expect(recovered.focus_id).toBe("read-alarm-messages");
   } finally {
    driver.runtime.dispose();
   }
  }
 }
});
