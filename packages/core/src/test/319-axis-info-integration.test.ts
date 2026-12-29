// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, request_controller_screen } from "./runtime_helpers";

const sizes = [[320, 240], [480, 200], [800, 480], [360, 360], [172, 640], [256, 144], [640, 172]] as const;
const linear = {value: 0, unit: "mm", validity: "known", observed_at: 1000} as const;
const rotary = {...linear, unit: "degree"};
const snapshot: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
    job: {state: "idle"}, capabilities: {}, outputs: {}, temperatures: {}, alarms: [],
    configured_axes: {X: "slide", Z: "lift", A: "rotary"},
    axes: {slide: linear, lift: linear, rotary},
    work_axes: {slide: {...linear, value: 42}, lift: linear, rotary},
    machine_axes: {slide: {...linear, value: -12}, lift: linear, rotary: {...rotary, value: 90}},
};

it.each(["lathe", "universal", "universal-small", "universal-large", "cnc"])(
    "%s identifies the machine frame in the heading and in each accessible axis name", async family => {
        const layouts = family === "universal-large" ? [[1024, 600]] as const : sizes;
        for (const [width, height] of layouts) {
            const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport: {
                ...config().viewport, width, height, shape: width === height ? "round" : "rect",
                orientation: width < height ? "portrait" : "landscape",
            }});
            const context = `${family}/axis-info.yaml at ${width} × ${height}`;
            const compact = height < 160;
            const shift = family === "universal-large" ? 16 : compact ? -1 : 0;
            try {
                driver.send({kind: "machine_snapshot", snapshot});
                const request = request_controller_screen(driver, family, "axis-info.yaml");
                const effects = await deliver_authored(driver, request);
                expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic"), context).toEqual([]);
                const view = frame(effects);
                const title = view.nodes.find(n => n.id === (compact ? "n3" : "n4"));
                expect(title?.text, context).toBe("Machine axes");
                expect(title?.a11y.label, context).toBe(title?.text);
                for (const [index, letter, expected] of [[9, "X", "-12 mm"], [17, "Z", "0 mm"], [21, "A", "90 °"]] as const) {
                    const label = view.nodes.find(n => n.id === "n" + (index + shift));
                    const value = view.nodes.find(n => n.id === "n" + (index + shift + 1));
                    expect(label?.text, context).toBe(letter);
                    expect(label?.a11y.label, context).toBe(letter + " machine");
                    expect(value?.text, context).toBe(expected);
                    expect(value?.text_align, context).toBe("center");
                }
                for (const index of [13, 25, 29]) {
                    expect(view.nodes.some(n => n.id === "n" + (index + shift)), context).toBe(false);
                }
            } finally { driver.runtime.dispose(); }
        }
    }, 30000);
