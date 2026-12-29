// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame } from "./runtime_helpers";

const sizes = [[800, 480], [320, 240], [240, 320], [320, 140], [640, 172], [360, 360]] as const;
for (const family of ["cnc", "printer", "laser"]) {
    for (const [action, file] of [["Stop", "stop"], ["Cancel", "cancel-confirm"]] as const) {
        it.each(sizes)(family + " should retain uncertain " + action + " on return at %i × %i", async (width, height) => {
            const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
                viewport: {...config().viewport, width, height, shape: width === height ? "round" : "rect",
                    orientation: height > width ? "portrait" : "landscape"}});
            const warning = "Earlier " + action + " unconfirmed · check machine";
            try {
                driver.send({kind: "machine_snapshot", snapshot: {session_id: 1, connection_state: "connected",
                    machine_state: "Idle", timestamp: 1000, capabilities: {stop: true, "job.cancel": true},
                    axes: {}, outputs: {}, temperatures: {}, alarms: [], job: {state: "idle"}}});
                driver.send({kind: "host_root_changed", root: "live", value: {
                    machine_request_result: {delivery: "acknowledged"},
                    [action.toLowerCase() + "_request_result"]: {delivery: "outcome_unknown"},
                }});
                const read = driver.send({kind: "start", interface_id: family,
                    entry_screen: "shared/machine-v1/common/" + file + ".yaml"})
                    .find(effect => effect.kind === "read_content");
                if (!read) throw new Error("Missing operator page");
                const opened = await deliver_authored(driver, read);
                expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
                expect(frame(opened).nodes.some(node => node.text === warning)).toBe(true);
                const cleared = frame(driver.send({kind: "host_root_changed", root: "live", value: {}}));
                expect(cleared.nodes.some(node => node.text === warning)).toBe(false);
            } finally { driver.runtime.dispose(); }
        });
    }
}
