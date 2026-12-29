// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, frame } from "./runtime_helpers";

const sizes = [[480, 320], [800, 480], [480, 480], [300, 320], [480, 128], [400, 240], [640, 172]] as const;
const reading: MachineSnapshot = {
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

/** Require the indicated control to be present in the visible part of the authored screen. */
function painted(view: RenderFrame, id: string): RenderFrame["nodes"][number] {
    const node = view.nodes.find(item => item.id === id);
    if (!node || node.clip.width <= 0 || node.clip.height <= 0) {
        const visible = view.nodes.map(item => item.id + "=" + (item.text ?? "")).join(", ");
        throw new Error("Missing visible node " + id + " in " + visible);
    }
    return node;
}

// Each pair selects one authored body, including the exact 640 × 172 rail.
const tall_motion = [...sizes, [720, 400], [600, 450]] as const;
const round_extra = [...sizes, [240, 240]] as const;
const routes = [
    ["cnc", "motion.yaml", tall_motion],
    ["laser", "motion.yaml", tall_motion],
    ["printer", "motion.yaml", tall_motion],
    ["cnc", "stock.yaml", round_extra],
    ["cnc", "observation-center.yaml", round_extra],
    ["cnc", "peripherals.yaml", sizes],
    ["laser", "peripherals.yaml", sizes],
    ["printer", "peripherals.yaml", sizes],
    ["printer", "leveling.yaml", sizes]
] as const;

/** Match the stable probe navigation ID in each independently authored source. */
function entry_id(page: string, size: readonly [number, number]): string {
    const [width, height] = size;
    if (page === "motion.yaml") {
        if (width >= 720 || (width >= 560 && height >= 440)) return "n46";
        return width === 480 && height === 320 ? "n16" : "n17";
    }
    if (page === "peripherals.yaml") return height < 160 ? "n11" : "n12";
    if (page === "observation-center.yaml") return height < 160 ? "n9" : "n10";
    return height < 160 ? "n8" : "n9";
}

for (const [family, page, geometries] of routes) {
    for (const [width, height] of geometries) {
        it("should open the Pi probe input from " + family + "/" + page + " at " + width + " × " + height, async () => {
            const driver = new Driver({
                registry     : COMPONENT_REGISTRY,
                capabilities : {target_pi: true},
                viewport     : {...config().viewport, width, height, shape: width === height ? "round" : "rect",
                    orientation: width < height ? "portrait" : "landscape"}
            });
            try {
                const start = driver.send({kind: "start", interface_id: family, entry_screen: page});
                const request = start.find(effect => effect.kind === "read_content");
                if (!request) throw new Error("Missing probe entry request");
                driver.send({kind: "machine_snapshot", snapshot: {...reading, capabilities: {}}});
                const id = entry_id(page, [width, height]);
                const unavailable = frame(await deliver_authored(driver, request));
                expect(unavailable.nodes.some(node => node.id === id)).toBe(false);
                const ready = frame(driver.send({kind: "machine_snapshot", snapshot: {...reading, probe: "open", timestamp: 1100}}));
                expect(ready.nodes.find(node => node.id === id)?.interaction.enabled).toBe(true);
                driver.send({kind: "input", event: {
                    kind: "focus", node_id: id, source: "keyboard", timestamp: driver.now + 1, repeat: false
                }});
                const next = driver.send({kind: "input", event: {
                    kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false
                }});
                expect(next.some(effect => effect.kind === "machine_request")).toBe(false);
                const target = next.find(effect => effect.kind === "read_content");
                if (!target) throw new Error("Probe control did not open a screen");
                expect(target.path).toBe("shared/machine-v1/common/probe.yaml");
                const view = frame(await deliver_authored(driver, target));
                expect(painted(view, height < 160 ? "n5" : "n6").text).toBe("Probe open");
                expect(view.nodes.some(node => node.id === "probe_catalogue")).toBe(false);
                const back = height < 160 ? "n14" : "n15";
                driver.send({kind: "input", event: {
                    kind: "focus", node_id: back, source: "keyboard", timestamp: driver.now + 1, repeat: false
                }});
                const restored = frame(driver.send({kind: "input", event: {
                    kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false
                }}));
                expect(painted(restored, id).interaction.enabled).toBe(true);
            } finally {
                driver.runtime.dispose();
            }
        }, 30000);
    }
}

for (const family of ["cnc", "printer", "laser"]) {
    it.each(sizes)("should isolate read-only Pi probe contact and settings on " + family + " at %i × %i", async (width, height) => {
        const driver = new Driver({
            registry     : COMPONENT_REGISTRY,
            capabilities : {target_pi: true},
            viewport     : {...config().viewport, width, height, shape: width === height ? "round" : "rect",
                orientation: width < height ? "portrait" : "landscape"}
        });
        const signal = height < 160 ? "n5" : "n6";
        const controls = height < 160 ? ["n14", "n15"] : ["n15", "n16"];
        try {
            const start = driver.send({kind: "start", interface_id: family, entry_screen: "probe.yaml"});
            const request = start.find(effect => effect.kind === "read_content");
            if (!request) throw new Error("No authored probe entry");
            driver.send({kind: "machine_snapshot", snapshot: reading});
            driver.send({kind: "host_root_changed", root: "settings", value: {
                probe: {owner: "session:1", status: "Session only · probing unavailable"}
            }});
            const opened = await deliver_authored(driver, request);
            expect(opened.filter(effect => effect.kind === "diagnostic" || effect.kind === "machine_request")).toEqual([]);
            const first = frame(opened);
            expect(first.nodes.some(item => item.id === signal)).toBe(false);
            expect(painted(first, "pi_probe_storage").text).toBe("Settings · Session only · probing unavailable");
            for (const [probe, expected] of [
                ["triggered", "Probe triggered"], ["unknown", "Probe signal unavailable"], ["open", "Probe open"]
            ] as const) {
                const effects = driver.send({kind: "machine_snapshot", snapshot: {
                    ...reading, machine_state: "Run", probe, timestamp: driver.now + 2000
                }});
                expect(effects.filter(effect => effect.kind === "diagnostic" || effect.kind === "machine_request")).toEqual([]);
                const view = frame(effects);
                expect(painted(view, signal).text).toBe(expected);
                expect(view.nodes.some(item => item.id === "probe_catalogue")).toBe(false);
                for (const id of controls) expect(painted(view, id).interaction.enabled).toBe(true);
            }
            const revoked = frame(driver.send({kind: "machine_snapshot", snapshot: {
                ...reading, capabilities: {}, probe: "triggered", timestamp: driver.now + 2000
            }}));
            expect(revoked.nodes.some(item => item.id === signal || item.id === "probe_catalogue")).toBe(false);
            expect(painted(revoked, "capability_discovery").interaction.enabled).toBe(true);
            driver.send({kind: "machine_snapshot", snapshot: {...reading, timestamp: driver.now + 2000}});
            const changed = frame(driver.send({kind: "host_root_changed", root: "settings", value: {
                probe: {owner: "session:2", status: "Session only · controller unverified"}
            }}));
            expect(painted(changed, "pi_probe_storage").text).toBe("Settings · Session only · controller unverified");
        } finally {
            driver.runtime.dispose();
        }
    }, 30000);
}
