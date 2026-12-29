// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const controller = "shared/machine-v1/jobs/controller-files.yaml";
const routes = [
    ["printer", 480, 320, "rect", "n6", "n7", "n8", "shared/machine-v1/jobs/file-browser.yaml"],
    ["prusa", 360, 360, "round", "n6", "n7", "n8", controller],
    ["marlin", 320, 140, "rect", "n5", "n6", "n7", controller],
    ["smoothie-glcd", 640, 172, "rect", "n6", "n7", "n8", controller],
    ["universal", 800, 480, "rect", "n6", "n7", "n8", controller],
    ["universal-small", 240, 240, "round", "n6", "n7", "n8", "jobs.yaml"],
    ["universal-large", 1024, 600, "rect", "n22", "n23", "n24", "jobs.yaml"],
] as const;

it.each(routes)("%s separates print preparation from file selection and starting a job",
    async (family, width, height, shape, filament, temperatures, picker, path) => {
        const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
            viewport: {...config().viewport, width, height, shape}});
        const snapshot: MachineSnapshot = {
            session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1,
            capabilities: {}, axes: {}, outputs: {}, alarms: [], temperatures: {}, job: {state: "idle"},
        };
        let timestamp = snapshot.timestamp;
        /** Simulate a controller report independently of picker navigation or command delivery. */
        function report({status, job = snapshot.job, extruder = false, heated_bed = false}: {
            status: "loading" | "error" | "ready";
            job?: MachineSnapshot["job"];
            extruder?: boolean;
            heated_bed?: boolean;
        }): RenderFrame {
            const effects = driver.send({kind: "machine_snapshot", snapshot: {
                ...snapshot, timestamp: ++timestamp, job, interface_profile: {
                    status, source: "fixture", tool_count: 1, unmapped_count: 0,
                    printer: true, cnc: false, laser: false, plotter: false, lathe: false,
                    extruder, heated_bed, spindle: false, probe: false, fan: false,
                    hotend_output: "T", bed_output: "B", fan_output: "", spindle_output: "",
                    hotend_unit: "celsius", bed_unit: "celsius", fan_unit: "", spindle_unit: "",
                },
            }});
            expect(effects.filter(e => e.kind === "machine_request" || e.kind === "read_content" || e.kind === "diagnostic")).toEqual([]);
            return frame(effects);
        }
        try {
            driver.send({kind: "machine_snapshot", snapshot});
            const opened = await load_controller_screen(driver, family, "print-preflight.yaml", "shared/machine-v1/common/print-preflight.yaml");
            expect(opened.some(e => e.kind === "machine_request")).toBe(false);
            for (const [view, message] of [
                [frame(opened), "Machine type not detected"],
                [report({status: "loading"}), "Reading configuration…"],
                [report({status: "error"}), "Cannot read configuration"],
            ] as const) {
                expect(view.nodes.find(n => n.id === "prepare-machine-unknown.message")?.text).toBe(message);
                expect(view.nodes.some(n => n.id === "prepare-detect")).toBe(true);
            }
            const bed = report({status: "ready", heated_bed: true, job: {state: "selected"}});
            expect(bed.nodes.some(n => ["prepare-machine-unknown.message", "prepare-detect", filament].includes(n.id))).toBe(false);
            expect(bed.nodes.some(n => n.id === temperatures)).toBe(true);
            expect(bed.nodes.find(n => n.id === "print-selected-file")?.text).toBe("Selected file unknown");
            const file = "/sd/parts/mount.gcode";
            const selected = report({status: "ready", extruder: true, job: {state: "selected", path: file}});
            expect(selected.nodes.find(n => n.id === "print-selected-file")?.text).toBe("Selected: " + file);
            expect(selected.nodes.some(n => n.id === filament)).toBe(true);
            const idle = report({status: "ready", job: {state: "idle", path: file}});
            expect(idle.nodes.some(n => ["print-selected-file", filament, temperatures].includes(n.id))).toBe(false);
            driver.send({kind: "input", event: {kind: "focus", node_id: picker, source: "button", repeat: false, timestamp: driver.now + 1}});
            expect(driver.runtime.get_snapshot().focus_id).toBe(picker);
            const effects = driver.send({kind: "input", event: {kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}});
            expect(effects.some(e => e.kind === "machine_request")).toBe(false);
            expect(effects.find(e => e.kind === "read_content")).toMatchObject({path, screen_arguments: {file_mode: "pick"}});
        } finally { driver.runtime.dispose(); }
    },
);
