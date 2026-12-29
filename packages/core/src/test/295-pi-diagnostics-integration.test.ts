// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

it.each([[256, 144], [320, 240], [800, 480], [172, 640], [640, 172]] as const)(
    "should show Pi diagnostics and return to storage at %i × %i", async (width, height) => {
        const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
            viewport: {...config().viewport, width, height}});
        try {
            const read = driver.send({kind: "start", interface_id: "printer", entry_screen: "shared/device-v1/responsive/pi-data-storage.yaml"})
                .find(effect => effect.kind === "read_content");
            if (!read) throw new Error("Missing storage page");
            driver.send({kind: "content_loaded", key: read.key, path: read.path, bytes: await authored_screen_bytes(read)});
            /** Activate a specific authored control. */
            const activate = (node_id: string) => {
                driver.send({kind: "input", event: {kind: "focus", node_id, source: "keyboard", timestamp: driver.now + 1, repeat: false}});
                return driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
            };
            const page = activate("pi_storage_diagnostics").find(effect => effect.kind === "read_content");
            if (!page) throw new Error("Missing diagnostics page");
            expect(page.path).toBe("shared/device-v1/responsive/pi-diagnostics.yaml");
            const initial = frame(driver.send({kind: "content_loaded", key: page.key, path: page.path, bytes: await authored_screen_bytes(page)}));
            expect(initial.nodes.find(n => n.id === "pi_diagnostics_status")?.text).toBe("No report yet");
            expect(initial.nodes.find(n => n.id === "pi_diagnostics_body")?.a11y?.role).toBe("region");
            expect(initial.nodes.find(n => n.id === "pi_diagnostics_title")?.a11y?.role).toBe("heading");
            expect(initial.nodes.some(n => n.id.endsWith("_heading"))).toBe(false);
            expect(activate("pi_diagnostics_refresh").find(e => e.kind === "setting_write"))
                .toMatchObject({key: "pi_diagnostics.refresh", value: true});
            const busy = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_diagnostics: {pending: true, status: "Checking panel…"}}}));
            expect(busy.nodes.find(n => n.id === "pi_diagnostics_refresh")?.interaction.enabled).toBe(false);
            const report = {status: "Panel differs from image", services: "Panel: active\nNetwork: failed",
                devices: "USB serial: detected", errors: "Recent controller errors\nController link busy"};
            const checked = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_diagnostics: report}}));
            for (const [field, text] of Object.entries(report))
                expect(checked.nodes.find(n => n.id === "pi_diagnostics_" + field)?.text).toBe(text);
            for (const section of ["history", "services", "devices"])
                expect(checked.nodes.find(n => n.id === "pi_diagnostics_" + section + "_heading")?.a11y?.role).toBe("heading");
            for (const id of ["pi_diagnostics_back", "pi_diagnostics_refresh"]) {
                const node = checked.nodes.find(n => n.id === id);
                expect(node?.clip.height).toBeGreaterThan(0);
                expect(node?.clip).toEqual(node?.bounds);
            }
            for (const errors of ["No recognized errors in recent panel messages", "Controller history unavailable", ""]) {
                const effects = driver.send({kind: "host_root_changed", root: "live", value: {pi_diagnostics: {
                    status: "Panel matches image", errors, services: "", devices: "",
                }}});
                expect(effects.filter(e => e.kind === "machine_request" || e.kind === "setting_write" || e.kind === "diagnostic")).toEqual([]);
                const nodes = frame(effects).nodes;
                expect(nodes.some(n => n.a11y?.role === "alert")).toBe(false);
                expect(nodes.find(n => n.id === "pi_diagnostics_errors")?.text).toBe(errors || undefined);
                expect(nodes.filter(n => n.id.endsWith("_heading")).map(n => n.id))
                    .toEqual(errors ? ["pi_diagnostics_history_heading"] : []);
            }
            expect(frame(activate("pi_diagnostics_back")).nodes.some(n => n.id === "pi_storage_diagnostics")).toBe(true);
        } finally { driver.runtime.dispose(); }
    }
);
