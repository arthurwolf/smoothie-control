// External
import { describe, expect, it } from "bun:test";
import type { CoreEffect, NodeDefinition } from "@smoothie-control/contracts";
// Ours
import { Driver, frame, screen } from "./runtime_helpers.ts";

const source = new URL("../../../../examples/shared-screens/machine-v1/probing/x_edge.yaml", import.meta.url);
const document = Bun.YAML.parse(await Bun.file(source).text()) as {root:NodeDefinition};

/** Find the read-only preview in the actual operator screen. */
function preview(node: NodeDefinition): NodeDefinition | undefined {
    if (node.id === "probe_preview") return node;
    for (const child of node.children ?? []) {
        const match = preview(child);
        if (match) return match;
    }
    return undefined;
}
const candidate = preview(document.root);
if (!candidate) throw new Error("Missing probe preview");
const canvas:NodeDefinition = candidate;

/** Exercise the generated node through the same engine as the real screens. */
function drawing(effects: readonly CoreEffect[]) {
    const node = frame(effects).nodes.find(n => n.id === canvas.id);
    expect(node).toBeDefined();
    expect(node?.interactive).toBeFalsy();
    return node?.draw ?? [];
}

describe("probe preview canvas", () => {
    it("should update the tip and resolved sphere on a new observation without a timer", () => {
        const driver = new Driver();
        const button = { id: "observe", kind: "button", text: "Observation", events: { activate: [
            { kind: "set_state", scope: "screen", key: "preview", value: { expr: "screen.next" } }
        ] } } as NodeDefinition;
        const initial = drawing(driver.load(screen("demo", [canvas, button], { initial_focus: "observe",
            state_defaults: { preview: { tip: [40, 50] }, next: { sphere: [60, 70, 18], tip: [60, 52] } } })));
        expect(initial.length).toBe(6);
        const updated = drawing(driver.send({ kind: "input", event: {
            kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } }));
        expect(updated.length).toBe(12);
        expect(updated.at(-1)).not.toEqual(initial.at(-1));
        expect(driver.send({ kind: "tick" }, 1000).some(e => e.kind === "render")).toBe(false);
    });

    it("should omit incomplete and oversized layers without erasing measured contacts", () => {
        const preview = { tip: [3], edges: Array(260).fill(0), contacts: [12, 14] };
        expect(drawing(new Driver().load(screen("demo", [canvas], { state_defaults: { preview } })))).toHaveLength(1);
    });

    it("should bound simultaneous layers even at maximum map and bolt counts", () => {
        const preview = {
            faces: Array(72).fill([10, 90, 20, 80, 40, 90]).flat(),
            hatch: Array(32).fill([30, 30, 40, 40]).flat(),
            edges: Array(64).fill([30, 50, 45, 75]).flat(),
            holes: Array(24).fill([30, 80, 4, 3]).flat(),
            sphere: [60, 64, 20], contacts: Array(96).fill([75, 64]).flat(),
            path: Array(12).fill([20, 20, 32, 28]).flat(), tip: [60, 44]
        };
        expect(drawing(new Driver().load(screen("demo", [canvas], { state_defaults: { preview } })))).toHaveLength(312);
    });
});
