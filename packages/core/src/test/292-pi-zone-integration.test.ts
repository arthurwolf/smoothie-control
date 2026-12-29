// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

it.each(["cnc", "printer", "laser"])("should save and check a Pi time zone from %s device setup", async interface_id => {
    const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
        viewport: {...config().viewport, width: 320, height: 240, shape: "rect"}});
    try {
        const entry = driver.send({kind: "start", interface_id, entry_screen: "shared/device-v1/responsive/pi-recovery-setup.yaml"})
            .find(effect => effect.kind === "read_content");
        if (!entry) throw new Error("Missing device setup");
        driver.send({kind: "content_loaded", key: entry.key, path: entry.path, bytes: await authored_screen_bytes(entry)});
        /** Reproduce a keyboard action in the shared runtime. */
        const input = () => ({source: "keyboard" as const, repeat: false, timestamp: driver.now + 1});
        /** Focus the control by authored identifier. */
        const focus = (node_id: string) => driver.send({kind: "input", event: {kind: "focus", node_id, ...input()}});
        /** Activate the focused control. */
        const activate = () => driver.send({kind: "input", event: {kind: "activate", ...input()}});
        focus("pi_setup_zone");
        const request = activate().find(effect => effect.kind === "read_content");
        if (!request) throw new Error("Missing time zone navigation");
        expect(request.path).toBe("shared/device-v1/responsive/pi-zone.yaml");
        driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request)});
        focus("pi_zone_name");
        driver.send({kind: "input", event: {kind: "text", text: "Europe/Paris", edit_mode: "replace", ...input()}});
        driver.send({kind: "input", event: {kind: "key", key: "Enter", modifiers: [], pressed: true, ...input()}});
        focus("pi_zone_apply");
        expect(activate().find(effect => effect.kind === "setting_write")).toMatchObject({key: "pi_zone.apply", value: "Europe/Paris"});
        /** Update observations without initiating a command or writing settings. */
        const report = (pi_zone: Record<string, string | boolean>) => {
            const effects = driver.send({kind: "host_root_changed", root: "live", value: {pi_zone}});
            expect(effects.filter(effect => effect.kind === "machine_request" || effect.kind === "setting_write" || effect.kind === "diagnostic")).toEqual([]);
            return frame(effects);
        };
        const pending = report({pending: true, applying: true, error: "Previous check failed"});
        expect(pending.nodes.find(node => node.id === "pi_zone_status")?.text).toBe("Updating time zone…");
        expect(pending.nodes.some(node => node.id === "pi_zone_error")).toBe(false);
        expect(pending.nodes.find(node => node.id === "pi_zone_check")?.interaction.enabled).toBe(false);
        expect(pending.nodes.find(node => node.id === "pi_zone_apply")?.interaction.enabled).toBe(false);
        const stale = report({observation_stale: true, saved: "UTC", active: "Old time", synchronized: true, error: "Check failed"});
        expect(stale.nodes.find(node => node.id === "pi_zone_status")?.text).toBe("Local time not checked");
        expect(stale.nodes.find(node => node.id === "pi_zone_error.message")?.text).toBe("Check failed");
        expect(stale.nodes.some(node => ["pi_zone_saved", "pi_zone_observation", "pi_clock_sync"].includes(node.id))).toBe(false);
        const missing = report({observation_stale: false, saved: "", error: "Check again"});
        expect(missing.nodes.find(node => node.id === "pi_zone_saved.value")?.text).toBe("No reading");
        expect(missing.nodes.find(node => node.id === "pi_zone_observation.value")?.text).toBe("No reading");
        expect(missing.nodes.find(node => node.id === "pi_zone_error.message")?.text).toBe("Check again");
        const detail = "Long error detail ".repeat(12) + "End";
        const long = report({observation_stale: false, saved: "x".repeat(81), active: "y".repeat(81), error: detail});
        expect(long.nodes.find(node => node.id === "pi_zone_saved_detail")?.text).toBe("Saved: " + "x".repeat(81));
        expect(long.nodes.find(node => node.id === "pi_zone_observation_detail")?.text).toBe("At last check: " + "y".repeat(81));
        expect(long.nodes.find(node => node.id === "pi_zone_error_detail")?.text).toBe(detail);
        const observed = report({observation_stale: false, saved: "Europe/Paris", active: "2026-12-26 10:00:00 +0100", error: ""});
        expect(observed.nodes.some(node => node.id === "pi_zone_error" || node.id === "pi_zone_error_detail")).toBe(false);
        expect(observed.nodes.find(node => node.id === "pi_zone_saved.value")?.text).toBe("Europe/Paris");
        expect(observed.nodes.find(node => node.id === "pi_zone_observation.value")?.text).toBe("2026-12-26 10:00:00 +0100");
        expect(pending.nodes.some(node => node.id === "pi_clock_sync")).toBe(false);
        expect(observed.nodes.find(node => node.id === "pi_clock_sync")?.text).toBe("Clock sync unknown");
        for (const synchronized of [true, false]) {
            const checked = frame(driver.send({kind: "host_root_changed", root: "live", value: {
                pi_zone: {observation_stale: false, saved: "Europe/Paris", active: "2026-12-26 10:00:00 +0100", synchronized}
            }}));
            expect(checked.nodes.find(node => node.id === "pi_clock_sync")?.text).toBe(
                synchronized ? "Clock synchronized at last check" : "Clock unsynchronized at last check");
        }
        focus("pi_zone_check");
        expect(activate().find(effect => effect.kind === "setting_write")).toMatchObject({key: "pi_zone.check", value: true});
        focus("pi_zone_back");
        expect(frame(activate()).nodes.some(node => node.id === "pi_setup_zone")).toBe(true);
    } finally { driver.runtime.dispose(); }
});
