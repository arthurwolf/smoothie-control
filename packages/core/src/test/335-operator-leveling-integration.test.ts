// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const profile = {
 status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0,
 printer: true, cnc: false, laser: false, plotter: false, lathe: false,
 extruder: false, heated_bed: false, spindle: false, probe: true, fan: false,
 hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
 hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
} as const;
const zero = { value: 0, unit: "mm", validity: "known", observed_at: 1000 } as const;
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
 capabilities: {}, outputs: {}, temperatures: {}, alarms: [], job: { state: "idle" },
 configured_axes: { Z: "lift" }, axes: { lift: zero, z: { ...zero, value: 99 } },
 homed: { lift: "known_unhomed", z: "known_homed" }, interface_profile: profile, probe: "open",
};

for (const [family, width, height, shape] of [
 ["printer", 360, 360, "round"], ["marlin", 800, 480, "rect"], ["smoothie-glcd", 256, 144, "rect"],
 ["prusa", 480, 320, "rect"], ["universal", 640, 172, "rect"], ["universal-small", 172, 640, "rect"],
 ["universal-large", 600, 400, "rect"], ["universal-large", 1024, 600, "rect"],
] as const) {
 it(`${family} keeps Z position, reference and probe independent at ${width} × ${height}`, async () => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width, height, shape } });
  const micro = height <= 159;
  const rail = family === "universal-large" && width >= 700;
  const position = micro ? "n9" : rail ? "n26.value_mono" : "n10.value_mono";
  const probe = micro ? "n7" : rail ? "n24" : "n8";
  const reference = micro ? "n5" : rail ? "n22" : "n6";
  const offset = micro ? "n11" : rail ? "n28" : "n12";
  let timestamp = snapshot.timestamp;
  /** Observations must never initiate probing, referencing or motion. */
  function report(changes: Partial<MachineSnapshot>): RenderFrame {
   const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, ...changes, timestamp: ++timestamp } });
   expect(effects.some(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toBe(false);
   return frame(effects);
  }
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const opened = await load_controller_screen(driver, family, "leveling.yaml", "shared/machine-v1/common/leveling.yaml");
   expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
   const initial = frame(opened).nodes;
   expect(initial.find(node => node.id === position)?.text).toBe(micro ? "Reported Z: 0 mm" : "0 mm");
   expect(initial.find(node => node.id === reference)?.text).toBe("Z not referenced");
   expect(initial.find(node => node.id === probe)?.text).toBe("Probe open");
   expect(initial.some(node => node.id === "level_probe_light.lamp")).toBe(!micro);
   const triggered = report({ axes: { lift: { ...zero, value: -1.2345, unit: "inch" } }, probe: "triggered",
    homed: { lift: "known_homed" } }).nodes;
   expect(triggered.find(node => node.id === position)?.text).toBe(micro ? "Reported Z: -1.2345 inch" : "-1.2345 inch");
   expect(triggered.find(node => node.id === reference)?.text).toBe("Z referenced");
   expect(triggered.find(node => node.id === probe)?.text).toBe("Probe triggered");
   if (!micro) expect(triggered.find(node => node.id === "level_probe_light.lamp")?.draw)
    .not.toEqual(initial.find(node => node.id === "level_probe_light.lamp")?.draw);
   const stale = report({ axes: { lift: { ...zero, validity: "stale" } }, probe: "unknown", homed: {} }).nodes;
   expect(stale.find(node => node.id === position)?.text).toBe(micro ? "Reported Z: Stale" : "Stale");
   expect(stale.find(node => node.id === reference)?.text).toBe("Z reference not reported");
   expect(stale.find(node => node.id === probe)?.text).toBe("Probe signal unavailable");
   expect(stale.some(node => node.id === "level_probe_light")).toBe(false);
   const unavailable: MachineSnapshot["axes"][] = [{ lift: { ...zero, value: null } }, { lift: { ...zero, unit: "" } }, { z: zero }];
   for (const axes of unavailable) {
    const absent = report({ axes, interface_profile: { ...profile, probe: false } }).nodes;
    expect(absent.find(node => node.id === position)?.text).toBe(micro ? "Reported Z: No reading" : "No reading");
    expect(absent.some(node => node.id === "level_probe" || node.id === probe || node.id === "level_probe_light")).toBe(false);
   }
   const focused = driver.send({ kind: "input", event: { kind: "focus", node_id: offset, source: "button", timestamp: driver.now + 1, repeat: false } });
   expect(frame(focused).focus_id).toBe(offset);
   const opening = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
   expect(opening.some(effect => effect.kind === "machine_request")).toBe(false);
   expect(opening.find(effect => effect.kind === "read_content")?.path)
    .toBe(family.startsWith("universal") ? "z-offset.yaml" : "shared/machine-v1/common/z-offset-alt.yaml");
  } finally { driver.runtime.dispose(); }
 });
}
