// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type CoreEffect, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, encode, frame, load_controller_screen, screen } from "./runtime_helpers";

const no_axes: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1,
    job: {state: "idle"}, capabilities: {home: true}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
};
const reading = {value: 0, unit: "mm", validity: "known", observed_at: 2} as const;

/** Reading the reference state must never send a motion request. */
function passive_frame(effects: readonly CoreEffect[]): RenderFrame {
    expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
    return frame(effects);
}

it.each(["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa", "smoothie-glcd",
    "universal", "universal-small", "universal-large"])(
    "%s distinguishes missing axes from job locks while the machine reports Idle", async family => {
        const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width: 800, height: 480}});
        const action = family === "universal-large" ? "n31" : family === "universal-small" ? "n14" : "n15";
        try {
            driver.send({kind: "machine_snapshot", snapshot: no_axes});
            const empty = passive_frame(await load_controller_screen(driver, family, "homing.yaml", "shared/machine-v1/common/homing.yaml"));
            expect(empty.nodes.find(n => n.id === "homing_empty.title")?.text).toBe("No axes available");
            expect(empty.nodes.some(n => n.id === action)).toBe(false);
            for (const [timestamp, state, reason] of [
                [2, "paused", "Job paused"], [3, "suspended", "Job suspended"],
                [4, "running", "Job still active"], [5, "idle", undefined],
            ] as const) {
                const view = passive_frame(driver.send({kind: "machine_snapshot", snapshot: {
                    ...no_axes, timestamp, job: {state}, configured_axes: {Z: "lift"}, axes: {lift: reading},
                }}));
                expect(view.nodes.some(n => n.id === "homing_empty.title")).toBe(false);
                expect(view.nodes.find(n => n.id === "homing_clearance")?.text).toBe(reason);
                expect(view.nodes.find(n => n.id === action)?.interaction.enabled).toBe(state === "idle");
            }
        } finally { driver.runtime.dispose(); }
    },
);

it("keeps a missing Z explicit on a round display when only X reports", async () => {
    const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width: 360, height: 360, shape: "round"}});
    const snapshot: MachineSnapshot = {...no_axes, timestamp: 2, configured_axes: {X: "linear", Z: "lift"}, axes: {linear: reading}};
    try {
        driver.send({kind: "machine_snapshot", snapshot});
        const entry = driver.send({kind: "start", interface_id: "printer", entry_screen: "caller.yaml"}).find(e => e.kind === "read_content");
        if (!entry) throw Error("Missing homing fixture entry");
        const caller = screen("caller", [{kind: "button", id: "open", text: "Z", events: {activate: [
            {kind: "navigate", mode: "push", target: "homing.yaml", arguments: {axis: "z"}},
        ]}}]);
        driver.send({kind: "content_loaded", key: entry.key, path: entry.path, bytes: encode(JSON.stringify(caller))});
        driver.send({kind: "input", event: {kind: "focus", node_id: "open", source: "button", repeat: false, timestamp: driver.now + 1}});
        const read = driver.send({kind: "input", event: {kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}})
            .find(e => e.kind === "read_content");
        if (!read) throw Error("Missing scoped homing route");
        const missing = passive_frame(await deliver_authored(driver, read));
        expect(missing.nodes.find(n => n.id === "homing_empty.title")?.text).toBe("Axis unavailable");
        expect(missing.nodes.some(n => n.id === "n8" || n.id === "n14")).toBe(false);
        const restored = passive_frame(driver.send({kind: "machine_snapshot", snapshot: {
            ...snapshot, timestamp: 3, axes: {linear: reading, lift: reading}, homed: {lift: "known_homed"},
        }}));
        expect(restored.nodes.some(n => n.id === "homing_empty.title" || n.id === "n8")).toBe(false);
        expect(restored.nodes.find(n => n.id === "n13")?.text).toBe("Z referenced");
        expect(restored.nodes.find(n => n.id === "n14")?.interaction.enabled).toBe(true);
    } finally { driver.runtime.dispose(); }
});
