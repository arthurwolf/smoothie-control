// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, encode, frame, screen } from "./runtime_helpers";

const cases = [
    ["printer", "0", 256, 144, "rect", "n3", "n8", "n9", "n10"],
    ["universal-small", "1", 640, 172, "rect", "n4", "n9", "n10", "n12"],
    ["lathe", "2", 360, 360, "round", "n4", "n7.value", "n10.message", "n13"],
    ["universal-large", "3", 1024, 600, "rect", "n4", "n23.value", "n26.message", "n30"],
] as const;

it.each(cases)("%s separates target T%s from the reported tool and request outcome",
    async (family, tool, width, height, shape, heading, reading, warning, action) => {
        const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
            viewport: {...config().viewport, width, height, shape}});
        const target = Number(tool);
        const previous = target === 0 ? 1 : 0;
        const snapshot: MachineSnapshot = {
            session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
            capabilities: {tool: true}, job: {state: "idle"}, axes: {}, outputs: {}, alarms: [], temperatures: {},
            tool: {unit: "index", value: previous, observed_at: 1000, validity: "known"},
        };
        let timestamp = snapshot.timestamp;
        /** Drive the simulator using only the stable identifier of the intended control. */
        function press(node_id: string): readonly CoreEffect[] {
            const focus = driver.send({kind: "input", event: {kind: "focus", source: "button", node_id, repeat: false, timestamp: driver.now + 1}});
            expect(focus.some(e => e.kind === "machine_request")).toBe(false);
            expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
            return driver.send({kind: "input", event: {kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}});
        }
        /** Changing the report must never trigger a request. */
        function report(changes: Partial<MachineSnapshot>): RenderFrame {
            const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, timestamp: ++timestamp, ...changes}});
            expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
            return frame(effects);
        }
        try {
            const entry = driver.send({kind: "start", interface_id: family, entry_screen: "caller.yaml"}).find(e => e.kind === "read_content");
            if (!entry) throw Error("Missing tool fixture entry");
            const caller = screen("caller", [{kind: "button", id: "open", text: "Details", events: {activate: [
                {kind: "navigate", mode: "push", target: "tool-detail.yaml", arguments: {tool}},
            ]}}]);
            driver.send({kind: "machine_snapshot", snapshot});
            driver.send({kind: "content_loaded", key: entry.key, path: entry.path, bytes: encode(JSON.stringify(caller))});
            const read = press("open").find(e => e.kind === "read_content");
            if (!read) throw Error("Missing tool detail route");
            const loaded = await deliver_authored(driver, read);
            expect(loaded.some(e => e.kind === "machine_request")).toBe(false);
            const initial = frame(loaded);
            expect(initial.nodes.find(n => n.id === heading)?.text).toBe("Target T" + tool);
            expect(initial.nodes.find(n => n.id === reading)?.text).toBe("T" + previous);
            expect(initial.nodes.find(n => n.id === warning)?.text).toBe("Selection may move the machine.");
            const stale = report({tool: {unit: "index", value: previous, observed_at: 1000, validity: "stale"}});
            expect(stale.nodes.find(n => n.id === reading)?.text).toBe(height <= 172 ? "No reading" : "Stale");
            if (height <= 172) expect(stale.nodes.find(n => n.id === (width === 256 ? "n7" : "n8"))?.text).toBe("Stale tool");
            expect(stale.nodes.find(n => n.id === action)?.interaction.enabled).toBe(true);
            for (const [changes, reason] of [
                [{capabilities: {tool: false}}, "Tool change not permitted"],
                [{machine_state: "Run"}, "Wait for Idle"],
                [{job: {state: "paused"}}, "Job paused"],
                [{job: {state: "suspended"}}, "Job suspended"],
                [{job: {state: "resume_requested"}}, "Job still active"],
            ] as const) {
                const blocked = report(changes);
                expect(blocked.nodes.find(n => n.id === "locked-tool")?.text).toBe(reason);
                expect(blocked.nodes.find(n => n.id === action)?.interaction.enabled).toBe(false);
            }
            expect(report({}).nodes.some(n => n.id === "locked-tool")).toBe(false);
            const sent = press(action);
            expect(sent.flatMap(e => e.kind === "machine_request" ? [e.intent] : [])).toEqual([{kind: "set_tool", tool: target}]);
            const request = sent.find(e => e.kind === "machine_request");
            if (!request) throw Error("Missing tool request");
            expect(frame(sent).nodes.find(n => n.id === action)?.interaction.enabled).toBe(false);
            const accepted = frame(driver.send({kind: "machine_completed", key: request.key,
                delivery_state: "acknowledged", result: {ok: true, value: null}}));
            expect(accepted.nodes.find(n => n.id === reading)?.text).toBe("T" + previous);
            const observed = report({tool: {unit: "index", value: target, observed_at: timestamp, validity: "known"}});
            expect(observed.nodes.find(n => n.id === reading)?.text).toBe("T" + tool);
            expect(observed.nodes.find(n => n.id === "locked-tool")?.text).toBe("Tool already selected");
            expect(observed.nodes.find(n => n.id === action)?.interaction.enabled).toBe(false);
        } finally { driver.runtime.dispose(); }
    },
);
