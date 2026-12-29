// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const sizes = [[360, 400], [800, 480], [480, 480], [300, 320], [480, 128], [400, 240], [640, 172]] as const;
const small_round = [...sizes, [240, 240]] as const;
const sources = [
    ["live-inputs.yaml", "information/live-inputs.yaml", "n10", "n9", small_round],
    ["alarms.yaml", "diagnostics/alarms.yaml", "n14", "n13", sizes],
    ["diagnostics.yaml", "diagnostics/overview.yaml", "n22.value", "n21.value", small_round]
] as const;
const snapshot: MachineSnapshot = {
    session_id       : 1,
    connection_state : "connected",
    machine_state    : "Idle",
    timestamp        : 1000,
    capabilities     : {"query.endstops": true},
    axes             : {},
    outputs          : {},
    temperatures     : {},
    job              : {state: "idle"},
    alarms           : []
};

for (const family of ["cnc", "printer", "laser"]) {
    for (const [page, route, regular, tiny, layouts] of sources) {
        for (const [width, height] of layouts) {
            it("should update Pi probe feedback in " + family + "/" + page + " at " + width + " × " + height, async () => {
                const driver = new Driver({
                    registry     : COMPONENT_REGISTRY,
                    capabilities : {target_pi: true},
                    viewport     : {...config().viewport, width, height, shape: width === height ? "round" : "rect",
                        orientation: width < height ? "portrait" : "landscape"}
                });
                const id = height < 160 ? tiny : regular;
                let timestamp = snapshot.timestamp;
                /** Every contact update must remain observational, including loss of capability. */
                function report(changes: Partial<MachineSnapshot>): RenderFrame {
                    const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, ...changes, timestamp: ++timestamp}});
                    expect(effects.filter(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toEqual([]);
                    return frame(effects);
                }
                try {
                    driver.send({kind: "machine_snapshot", snapshot});
                    const loaded = await load_controller_screen(driver, family, page, "shared/machine-v1/" + route);
                    expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
                    expect(frame(loaded).nodes.some(node => node.id === id)).toBe(false);
                    for (const probe of ["triggered", "unknown", "open"] as const) {
                        const view = report({probe});
                        expect(view.nodes.find(node => node.id === id)?.text).toBe(probe);
                    }
                    const revoked = report({capabilities: {}, probe: "triggered"});
                    expect(revoked.nodes.some(node => node.id === id)).toBe(false);
                } finally {
                    driver.runtime.dispose();
                }
            }, 30000);
        }
    }
}
