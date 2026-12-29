// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const sizes = [[320, 240], [360, 360], [172, 640], [256, 144], [480, 200], [640, 172], [800, 480]] as const;
const snapshot: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
    capabilities: {"job.pause": true}, configured_axes: {X: "table", A: "rotary"},
    axes: {
        table: {value: 0, unit: "mm", validity: "known", observed_at: 1000},
        rotary: {value: -12.5, unit: "degree", validity: "known", observed_at: 1000},
    },
    outputs: {}, temperatures: {}, alarms: [], job: {state: "running"},
    interface_profile: {
        status: "ready", source: "fixture", tool_count: 0, unmapped_count: 0, laser: true,
        printer: false, cnc: false, plotter: false, lathe: false, extruder: false,
        heated_bed: false, spindle: false, probe: false, fan: false,
        hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
        hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "",
    },
};

it.each(["laser", "universal", "universal-small", "universal-large"])(
    "%s gates laser progress graphics and readings together with and without a file path", async family => {
        const layouts = family === "universal-large" ? [[600, 450], [800, 480]] as const : sizes;
        for (const [width, height] of layouts) {
            const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport,
                width, height, shape: width === height ? "round" : "rect",
                orientation: height > width ? "portrait" : "landscape"}});
            const shift = family === "universal-large" && width >= 700 ? 16 : height < 160 ? -1 : 0;
            try {
                driver.send({kind: "machine_snapshot", snapshot});
                const loaded = await load_controller_screen(driver, family, "run-laser.yaml", "run-laser.yaml");
                expect(loaded.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
                for (const named of [false, true]) {
                    const id = "n" + ((named ? 63 : 40) + shift);
                    for (const [value, validity, unit, expected, valid] of [
                        [0, "known", "percent", "0 %", true],
                        [32.5, "known", "percent", "32.5 %", true],
                        [100, "known", "percent", "100 %", true],
                        [33, "stale", "percent", "Stale", false],
                        [null, "known", "percent", "No reading", false],
                        [34, "known", "bytes", "No reading", false],
                        [-1, "known", "percent", "No reading", false],
                        [101, "known", "percent", "No reading", false],
                    ] as const) {
                        const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot,
                            timestamp: 1000 + driver.now, job: {state: "running", ...(named ? {path: "/sd/laser.gcode"} : {}),
                                percent: {value, validity, unit, observed_at: 1000}}}});
                        expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
                        const nodes = frame(effects).nodes;
                        const context = `${family} ${width} × ${height} ${id} ${value} ${validity} ${unit}`;
                        expect(nodes.find(n => n.id === id)?.text, context).toBe(expected);
                        expect(nodes.some(n => n.id === id + "-progress"), context).toBe(valid);
                        if (shift === 16) expect(nodes.some(n => n.id === "n16-progress"), context).toBe(valid);
                    }
                }
                const report = (door: "open" | "closed" | "unknown") => frame(driver.send({
                    kind: "machine_snapshot", snapshot: {...snapshot, door, timestamp: 1000 + driver.now,
                        job: {state: "running", path: "/sd/laser.gcode"},
                        axes: {...snapshot.axes, table: {value: 44, unit: "mm", validity: "stale", observed_at: 1000}}},
                }));
                for (const door of ["open", "closed", "unknown"] as const) {
                    const {nodes} = report(door);
                    const door_id = "n" + (69 + shift);
                    expect(nodes.find(n => n.id === door_id)?.text).toBe(door === "unknown" ? "Not reported" : door);
                    expect(nodes.some(n => n.id === door_id + "_door_light")).toBe(door !== "unknown");
                    expect(nodes.find(n => n.id === "n" + (75 + shift) + ".value")?.text).toBe("Stale");
                    expect(nodes.find(n => n.id === "n" + (81 + shift) + ".value")?.text).toBe("-12.5 °");
                }
            } finally { driver.runtime.dispose(); }
        }
    }, 30000,
);
