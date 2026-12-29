// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, load_authored_screen, request_controller_screen, supported_size } from "./runtime_helpers";

const displays = [
    [256, 144, "rect"], [240, 240, "round"], [360, 360, "round"], [480, 320, "rect"],
    [480, 240, "rect"], [640, 172, "rect"], [600, 400, "rect"], [800, 480, "rect"],
] as const;
const zero = {value: 0, unit: "mm", observed_at: 1000, validity: "known"} as const;
const system = {...zero, unit: "index", value: 7};
const snapshot: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
    capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"},
    configured_axes: {X: "carriage", Y: "feed"}, work_offset: system,
    work_axes: {carriage: zero, feed: {...zero, value: -17.5}, x: {...zero, value: 99}},
};

/** Match the authored IDs even when the small layout uses a different header. */
function work_system(view: RenderFrame): string | undefined {
    return view.nodes.find(node => /^(n6|n7|n23)\.value$/.test(node.id))?.text;
}

for (const family of ["plotter", "universal", "universal-small", "universal-large"]) {
    for (const screen of ["pen.yaml", "media-load.yaml"]) {
        for (const [width, height, shape] of displays) {
            if (!supported_size(family, width, height)) continue;
            if (family === "universal-small" && shape === "rect" && width >= 600 && height >= 400) continue;
            it(`should keep mapped drawing coordinates separate on ${family}/${screen} at ${width} × ${height}`, async () => {
                const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
                    viewport: {...config().viewport, width, height, shape}});
                try {
                    driver.send({kind: "machine_snapshot", snapshot});
                    const loaded = await load_authored_screen(driver, request_controller_screen(driver, family, screen), screen);
                    expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
                    const initial = frame(loaded);
                    expect(work_system(initial)).toBe("G59.1");
                    expect(initial.nodes.find(n => n.id === "drawing_x.value_mono")?.text).toBe("0 mm");
                    expect(initial.nodes.find(n => n.id === "drawing_y.value_mono")?.text).toBe("-17.5 mm");

                    /** Check passive updates without allowing any outgoing operation. */
                    const update = (patch: Partial<MachineSnapshot>): RenderFrame => {
                        const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, ...patch}});
                        expect(effects.some(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toBe(false);
                        return frame(effects);
                    };
                    const partial = update({work_axes: {carriage: {...zero, validity: "stale"}, feed: zero}});
                    expect(partial.nodes.find(n => n.id === "drawing_x.value_mono")?.text).toBe("Stale");
                    expect(partial.nodes.find(n => n.id === "drawing_y.value_mono")?.text).toBe("0 mm");
                    const unmapped = update({configured_axes: {Y: "feed"}});
                    expect(unmapped.nodes.find(n => n.id === "drawing_x.value_mono")?.text).toBe("Not mapped");
                    const absent = update({work_axes: {feed: {...zero, value: null}}});
                    for (const axis of ["x", "y"]) {
                        expect(absent.nodes.find(n => n.id === `drawing_${axis}.value_mono`)?.text).toBe("No reading");
                    }
                    for (const [work_offset, expected] of [
                        [{...system, validity: "stale"}, "Stale"], [{...system, value: 1.5}, "No reading"],
                    ] as const) {
                        const invalid = update({work_offset});
                        expect(work_system(invalid)).toBe(expected);
                        expect(invalid.nodes.some(n => n.id === "drawing_axes")).toBe(false);
                    }
                    expect(work_system(update({work_offset: {...system, value: 1}}))).toBe("G54");
                } finally {
                    driver.runtime.dispose();
                }
            });
        }
    }
}
