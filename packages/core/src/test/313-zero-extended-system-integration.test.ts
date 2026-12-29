// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
    "smoothie-glcd", "universal", "universal-large", "universal-small"];
const sizes = [[320, 240], [480, 200], [800, 480], [360, 360], [172, 640], [256, 144], [640, 172]] as const;

it.each(families)("%s distinguishes the reported work system from the requested G59 origin", async family => {
    const layouts = family === "universal-large" ? [[600, 450], [800, 480]] as const : sizes;
    for (const [width, height] of layouts) for (const suffix of [1, 2, 3]) {
        const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport,
            width, height, shape: width === height ? "round" : "rect",
            orientation: width < height ? "portrait" : "landscape"}});
        const snapshot: MachineSnapshot = {
            session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
            capabilities: {work_offset: true}, job: {state: "idle"}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
        };
        const path = `zero-g59-${suffix}.yaml`;
        const id = family === "universal-large" && width >= 700 ? "n25" : height < 160 ? "n8" : "n9";
        const context = `${family}/${path} at ${width} × ${height}`;
        try {
            driver.send({kind: "machine_snapshot", snapshot});
            const opened = await deliver_authored(driver, request_controller_screen(driver, family, path));
            expect(opened.filter(e => e.kind === "machine_request" || e.kind === "diagnostic"), context).toEqual([]);
            const initial = frame(opened);
            expect(initial.nodes.find(n => n.id === id + ".label")?.text, context).toBe("Active system");
            expect(initial.nodes.find(n => n.id === id + ".value_mono")?.text, context).toBe("No reading");
            for (const [value, validity, expected] of [
                [suffix + 6, "stale", "Stale"], [null, "known", "No reading"], [7.5, "known", "No reading"],
                [10, "known", "No reading"], [6, "known", "G59"], [suffix + 6, "known", `G59.${suffix}`],
            ] as const) {
                const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp: 1000 + driver.now,
                    work_offset: {unit: "index", observed_at: 1000, value, validity}}});
                expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic"), context).toEqual([]);
                const view = frame(effects);
                const reading = view.nodes.find(n => n.id === id + ".value_mono");
                expect(reading?.text, context).toBe(expected);
                expect(reading?.bounds.width, context).toBeGreaterThan(0);
                expect(reading?.clip.width, context).toBe(reading?.bounds.width);
                expect(view.nodes.some(n => n.id === "work_offset_result"), context).toBe(false);
            }
        } finally { driver.runtime.dispose(); }
    }
}, 30000);
