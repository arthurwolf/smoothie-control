// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const paused: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Hold:0", timestamp: 1000,
    capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
    job: {state: "paused", path: "/sd/fixtures/long-name-for-job-recovery-and-return.nc"},
};

for (const [family, width, height, shape] of [
    ["cnc", 800, 480, "rect"], ["printer", 360, 360, "round"], ["laser", 240, 240, "round"],
    ["plotter", 640, 172, "rect"], ["universal-small", 256, 144, "rect"],
    ["universal-large", 600, 400, "rect"], ["universal-large", 1024, 600, "rect"],
] as const) {
    it(`should keep the reported job visible through a failed refresh on ${family} at ${width} × ${height}`, async () => {
        const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
            viewport: {...config().viewport, width, height, shape}});
        try {
            driver.send({kind: "machine_snapshot", snapshot: paused});
            const opened = await load_controller_screen(driver, family, "job-recovery.yaml",
                "shared/machine-v1/jobs/recovery.yaml");
            expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
            const view = frame(opened);
            const short = view.nodes.some(node => node.id === "n5" && node.kind === "text");
            const refresh = view.nodes.find(n => n.id === (short ? "n9" : "n10") && n.kind === "button");
            if (!refresh) throw new Error("Missing recovery refresh action");
            expect(refresh.a11y.label).toBe("Refresh status");
            const status = refresh.id === "n9" ? "n5" : "n6";
            const path = refresh.id === "n9" ? "n6" : "n7";
            const reported = view.nodes.find(n => n.id === status)?.text;
            expect(reported).toContain("paused");
            for (const [delivery_state, message] of [
                ["not_sent", "Refresh not sent"], ["outcome_unknown", "Refresh unconfirmed"],
            ] as const) {
                driver.send({kind: "input", event: {kind: "focus", node_id: refresh.id,
                    source: "button", repeat: false, timestamp: driver.now + 1}});
                const effects = driver.send({kind: "input", event: {kind: "activate",
                    source: "button", repeat: false, timestamp: driver.now + 1}});
                const requests = effects.filter(e => e.kind === "machine_request");
                expect(requests.map(e => e.intent.kind)).toEqual(["refresh_status"]);
                const busy = frame(effects);
                expect(busy.nodes.find(n => n.id === status)?.text).toBe(reported);
                expect(busy.nodes.find(n => n.id === refresh.id)?.interaction.enabled).toBe(false);
                expect(busy.nodes.find(n => n.id === "recovery_refresh_pending.text")?.text).toBe("Checking job…");
                const settled = driver.send({kind: "machine_completed", key: requests[0]!.key, delivery_state,
                    result: {ok: false, error: {code: delivery_state === "not_sent" ? "permission_denied" : "timeout",
                        message: "Simulated refresh failure", retryable: false}}});
                expect(settled.some(e => e.kind === "machine_request")).toBe(false);
                const current = frame(settled);
                expect(current.nodes.find(n => n.id === status)?.text).toBe(reported);
                expect(current.nodes.find(n => n.id === path)?.text).toContain(paused.job.path!);
                expect(current.nodes.find(n => n.id === "recovery_refresh_issue.message")?.text).toBe(message);
                expect(current.nodes.find(n => n.id === refresh.id)?.interaction.enabled).toBe(true);
            }
        } finally {
            driver.runtime.dispose();
        }
    });
}
