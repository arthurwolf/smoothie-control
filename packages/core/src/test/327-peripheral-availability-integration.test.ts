// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
    "smoothie-glcd", "universal", "universal-large", "universal-small"];
const status_id = "peripheral-output-status.title";

it.each(families)("%s offers setpoints only when an output editor is available", async family => {
    const wide = family === "universal-large";
    const round = family === "prusa";
    const viewport = {...config().viewport, width: wide ? 1024 : round ? 360 : 320,
        height: wide ? 600 : round ? 360 : 240, shape: round ? "round" as const : "rect" as const};
    const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport});
    const setpoints = wide ? "n22" : "n6";
    const probe = wide ? "n28" : "n12";
    const spindle = wide ? "n26" : "n10";
    const snapshot: MachineSnapshot = {
        session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1,
        capabilities: {set_output: true}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"},
    };
    let timestamp = snapshot.timestamp;
    /** Simulate a fresh profile even for legacy controllers with no device records. */
    function report(fields: Partial<NonNullable<MachineSnapshot["interface_profile"]>>): RenderFrame {
        const effects = driver.send({kind: "machine_snapshot", snapshot: {
            ...snapshot, timestamp: ++timestamp, interface_profile: {
                status: "ready", source: "fixture", printer: false, cnc: false, laser: false, lathe: false,
                plotter: false, extruder: false, heated_bed: false, fan: false, spindle: false, probe: false,
                fan_output: "", bed_output: "", hotend_output: "", spindle_output: "",
                fan_unit: "", bed_unit: "", hotend_unit: "", spindle_unit: "",
                tool_count: 0, unmapped_count: 0, devices: [], ...fields,
            },
        }});
        expect(effects.filter(e => e.kind === "machine_request" || e.kind === "read_content" || e.kind === "diagnostic")).toEqual([]);
        return frame(effects);
    }
    try {
        driver.send({kind: "machine_snapshot", snapshot});
        const opened = await load_controller_screen(driver, family, "peripherals.yaml", "shared/machine-v1/common/peripherals.yaml");
        expect(opened.some(e => e.kind === "machine_request")).toBe(false);
        for (const [view, message] of [
            [frame(opened), "Machine type not detected"],
            [report({status: "loading"}), "Reading configuration…"],
            [report({status: "error"}), "Cannot read configuration"],
            [report({}), "No output setpoints"],
        ] as const) {
            expect(view.nodes.find(n => n.id === status_id)?.text).toBe(message);
            expect(view.nodes.some(n => [setpoints, "prow1", "controls_row_1"].includes(n.id))).toBe(false);
        }
        const independent = report({probe: true, spindle: true, spindle_output: "s0", spindle_unit: "unsupported"});
        expect(independent.nodes.some(n => n.id === probe)).toBe(true);
        expect(independent.nodes.some(n => n.id === spindle)).toBe(true);
        expect(independent.nodes.some(n => n.id === setpoints)).toBe(false);
        const unmapped = report({spindle: true, spindle_unit: "rpm"});
        expect(unmapped.nodes.some(n => n.id === setpoints)).toBe(false);
        for (const fields of [
            {extruder: true, hotend_output: "T", hotend_unit: "celsius"},
            {heated_bed: true, bed_output: "B", bed_unit: "celsius"},
            {fan: true, fan_output: "F", fan_unit: "pwm"},
            {spindle: true, spindle_output: "s0", spindle_unit: "rpm"},
            {spindle: true, spindle_output: "s0", spindle_unit: "normalized"},
        ]) {
            const available = report(fields);
            expect(available.nodes.some(n => n.id === status_id)).toBe(false);
            expect(available.nodes.find(n => n.id === setpoints)?.interaction.enabled).toBe(true);
        }
        driver.send({kind: "input", event: {kind: "focus", node_id: setpoints, source: "button", repeat: false, timestamp: driver.now + 1}});
        expect(driver.runtime.get_snapshot().focus_id).toBe(setpoints);
        const effects = driver.send({kind: "input", event: {kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}});
        expect(effects.some(e => e.kind === "machine_request")).toBe(false);
        expect(effects.find(e => e.kind === "read_content")?.path).toBe(wide || family === "universal-small"
            ? "output-editors.yaml" : "shared/machine-v1/outputs/output-editors.yaml");
    } finally { driver.runtime.dispose(); }
});
