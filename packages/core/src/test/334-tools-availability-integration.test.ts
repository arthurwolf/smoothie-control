// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const cases = [
    ["printer", 800, 480, "rect", "n7", "n8.message", "n12", "n15"],
    ["lathe", 360, 360, "round", "n7", "n8.message", "n12", "n15"],
    ["cnc", 256, 144, "rect", "n6", "n7", "n11", "n14"],
    ["universal-small", 640, 172, "rect", "n7", "n8", "n12", "n15"],
    ["universal-large", 1024, 600, "rect", "n23", "n24.message", "n28", "n31"],
] as const;

it.each(cases)("%s distinguishes an empty printer inventory from an unread or locked tool list",
    async (family, width, height, shape, reading, notice, first_detail, fourth_detail) => {
        const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
            viewport: {...config().viewport, width, height, shape}});
        const snapshot: MachineSnapshot = {
            session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
            capabilities: {tool: true}, job: {state: "idle"}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
            tool: {unit: "index", value: 0, observed_at: 1000, validity: "known"},
        };
        let timestamp = snapshot.timestamp;
        /** The controller provides the tool count separately from its active tool report. */
        function report({count, status = "ready", capable = true, state = "idle", stale = false}: {
            count: number;
            status?: "ready" | "loading" | "error";
            capable?: boolean;
            state?: string;
            stale?: boolean;
        }): RenderFrame {
            const effects = driver.send({kind: "machine_snapshot", snapshot: {
                ...snapshot, timestamp: ++timestamp, capabilities: {tool: capable}, job: {state},
                tool: {unit: "index", value: 0, observed_at: 1000, validity: stale ? "stale" : "known"},
                interface_profile: {
                    status, source: "fixture", printer: true, cnc: false, laser: false, plotter: false, lathe: false,
                    extruder: count > 0, heated_bed: false, fan: false, spindle: false, probe: false,
                    hotend_output: "", bed_output: "", fan_output: "", spindle_output: "",
                    hotend_unit: "", bed_unit: "", fan_unit: "", spindle_unit: "", tool_count: count, unmapped_count: 0,
                },
            }});
            expect(effects.filter(e => e.kind === "machine_request" || e.kind === "read_content" || e.kind === "diagnostic")).toEqual([]);
            return frame(effects);
        }
        try {
            driver.send({kind: "machine_snapshot", snapshot});
            const initial = await load_controller_screen(driver, family, "tools.yaml", "shared/machine-v1/motion/tools.yaml");
            expect(frame(initial).nodes.filter(n => n.id.startsWith("select_tool_"))).toHaveLength(4);
            for (const [status, message] of [["loading", "Reading configuration…"], ["error", "Cannot read configuration"]] as const) {
                const unread = report({count: 0, status, capable: false});
                expect(unread.nodes.find(n => n.id === notice)?.text).toBe(message);
                expect(unread.nodes.some(n => n.id === fourth_detail)).toBe(true);
                expect(unread.nodes.find(n => n.id === "select_tool_1")?.interaction.enabled).toBe(false);
            }
            const empty = report({count: 0});
            expect(empty.nodes.find(n => n.id === "tool_empty.title")?.text).toBe("No tools configured");
            expect(empty.nodes.find(n => n.id === reading)?.text).toBe("Controller reports T0");
            expect(empty.nodes.some(n => ["tool_buttons", notice, first_detail].includes(n.id))).toBe(false);
            const single = report({count: 1});
            expect(single.nodes.find(n => n.id === notice)?.text).toBe("Tool already selected");
            expect(single.nodes.some(n => n.id === first_detail)).toBe(true);
            expect(single.nodes.some(n => n.id === fourth_detail || n.id === "tool_empty.title")).toBe(false);
            const stale = report({count: 2, stale: true, state: "paused"});
            expect(stale.nodes.find(n => n.id === reading)?.text).toBe("Current tool unavailable");
            expect(stale.nodes.find(n => n.id === "tool_stale")?.text).toBe("Stale tool report");
            expect(stale.nodes.find(n => n.id === notice)?.text).toBe("Job paused");
            expect(stale.nodes.find(n => n.id === "select_tool_1")?.interaction.enabled).toBe(false);
            const full = report({count: 16});
            expect(full.nodes.find(n => n.id === notice)?.text).toBe("Selection may move the machine");
            expect(full.nodes.filter(n => n.id.startsWith("select_tool_"))).toHaveLength(16);
            expect(full.nodes.find(n => n.id === "select_tool_15")?.text).toBe("T15");
            driver.send({kind: "input", event: {kind: "focus", node_id: "select_tool_15", source: "button", repeat: false, timestamp: driver.now + 1}});
            expect(driver.runtime.get_snapshot().focus_id).toBe("select_tool_15");
            const sent = driver.send({kind: "input", event: {kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}});
            expect(sent.flatMap(e => e.kind === "machine_request" ? [e.intent] : [])).toEqual([{kind: "set_tool", tool: 15}]);
            const changed = report({count: 0});
            expect(changed.nodes.some(n => n.text === "Request pending.")).toBe(true);
            expect(changed.nodes.find(n => n.id === "tool_empty.title")?.text).toBe("No tools configured");
        } finally { driver.runtime.dispose(); }
    },
);
