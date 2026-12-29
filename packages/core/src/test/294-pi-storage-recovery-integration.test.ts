// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, config, frame } from "./runtime_helpers";

const source = new URL("../../../../distribution/pi-image/overlay/usr/share/smoothie-control/storage-unavailable.yaml", import.meta.url);

it.each([[320, 240], [800, 480], [1024, 600], [640, 172]] as const)(
    "should show storage failure without a machine or settings action at %i × %i", async (width, height) => {
        const driver = new Driver({
            registry: COMPONENT_REGISTRY,
            capabilities: { target_pi: false },
            viewport: { ...config().viewport, width, height }
        });
        try {
            const read = driver.send({ kind: "start", interface_id: "linux-host", entry_screen: "storage-unavailable.yaml" })
                .find(effect => effect.kind === "read_content");
            if (!read) throw new Error("Missing storage fault screen request");
            const effects = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes: await Bun.file(source).bytes() });
            const rendered = frame(effects);
            for (const id of ["storage_fault_title", "storage_fault_machine", "storage_fault_action"]) {
                const node = rendered.nodes.find(item => item.id === id);
                expect(node?.clip.height).toBeGreaterThan(0);
                expect(node?.clip).toEqual(node?.bounds);
            }
            expect(rendered.nodes.find(node => node.id === "storage_fault_machine")?.text).toBe("Machine state unknown");
            expect(effects.some(effect => effect.kind === "setting_write" || effect.kind === "machine_request" || effect.kind === "read_content")).toBe(false);
        } finally {
            driver.runtime.dispose();
        }
    }
);
