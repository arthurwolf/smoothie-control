// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, path_matches, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "lathe", "plotter", "printer", "marlin", "prusa", "smoothie-glcd",
 "laser", "universal", "universal-small", "universal-large"];
const reading = {value: 87.125, unit: "percent", observed_at: 1000, validity: "known"} as const;

for (const family of families) {
 const large = family === "universal-large";
 const laser = family === "laser";
 const extruder = !["cnc", "lathe", "plotter", "laser"].includes(family);
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
  axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"}, capabilities: {},
  interface_profile: {
   status: "ready", source: "fixture", printer: extruder, cnc: family === "cnc", lathe: family === "lathe",
   laser, plotter: family === "plotter", extruder, heated_bed: false, fan: false, probe: false, spindle: false,
   hotend_output: "", bed_output: "", fan_output: "", spindle_output: "", hotend_unit: "", bed_unit: "",
   fan_unit: "", spindle_unit: "", tool_count: 1, unmapped_count: 0,
  },
  overrides: {feed: {...reading, value: 0}, flow: reading, speed: {...reading, value: 120}},
 };

 for (const [action, target] of [["adjust", large ? "n35" : "n19"], ["presets", large ? "n36" : "n20"]] as const) {
  it(`${family} keeps feed ${action} available independently of reported percentages`, async () => {
   const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
    viewport: {...config().viewport, width: large ? 800 : 320, height: large ? 480 : 240, shape: "rect"}});
   try {
    driver.send({kind: "machine_snapshot", snapshot});
    const opening = await deliver_authored(driver, request_controller_screen(driver, family, "tune.yaml"));
    expect(opening.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
    const initial = frame(opening);
    const feed = large ? "n33.value" : "n17.value";
    expect(initial.nodes.find(node => node.id === feed)?.text).toBe("0%");
    expect(initial.nodes.find(node => node.id === (large ? "n28.value" : "n12.value"))?.text)
     .toBe(extruder ? "87.125%" : undefined);
    expect(initial.nodes.find(node => node.id === (large ? "n23.value" : "n7.value"))?.text)
     .toBe(laser ? "120%" : undefined);
    const caption = initial.nodes.find(node => node.id === target)?.text;
    for (const [value, expected] of [
     [reading, "87.125%"], [{...reading, value: 150}, "150%"], [{...reading, validity: "stale"}, "Stale"],
     [{...reading, unit: "mm"}, "No reading"], [reading, "87.125%"],
     [{...reading, value: null}, "No reading"], [reading, "87.125%"],
     [{...reading, value: -1}, "No reading"], [reading, "87.125%"], [undefined, "No reading"],
    ] as const) {
     const effects = driver.send({kind: "machine_snapshot", snapshot: {
      ...snapshot, overrides: value ? {feed: value} : {},
     }});
     expect(effects.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
     const updated = frame(effects);
     expect(updated.nodes.find(node => node.id === feed)?.text).toBe(expected);
     expect(updated.nodes.find(node => node.id === target)?.text).toBe(caption);
    }
    const key = () => ({source: "button" as const, repeat: false, timestamp: driver.now + 1});
    const focused = frame(driver.send({kind: "input", event: {kind: "focus", node_id: target, ...key()}}));
    expect(focused.focus_id).toBe(target);
    const navigation = driver.send({kind: "input", event: {kind: "activate", ...key()}});
    expect(navigation.some(effect => effect.kind === "machine_request")).toBe(false);
    expect(navigation.some(effect => effect.kind === "read_content" &&
     path_matches(effect.path, "override-" + action + ".yaml"))).toBe(true);
   } finally {
    driver.runtime.dispose();
   }
  });
 }
}
