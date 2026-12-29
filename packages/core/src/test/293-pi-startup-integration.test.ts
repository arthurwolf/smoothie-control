// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

it.each([
    ["pi-recovery-setup", "pi_setup_startup", 800, 480],
    ["pi-data-storage", "pi_storage_startup", 320, 240],
    ["pi-data-storage", "pi_storage_startup", 256, 144],
    ["pi-data-storage", "pi_storage_startup", 172, 640],
    ["pi-data-storage", "pi_storage_startup", 640, 172]
] as const)("should separate startup preference and desktop exit from %s via %s at %i × %i", async (page, button, width, height) => {
    const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
        viewport: {...config().viewport, width, height, shape: "rect"}});
    try {
        const first = driver.send({kind: "start", interface_id: "printer", entry_screen: "shared/device-v1/responsive/" + page + ".yaml"})
            .find(effect => effect.kind === "read_content");
        if (!first) throw new Error("Missing startup entry screen");
        driver.send({kind: "content_loaded", key: first.key, path: first.path, bytes: await authored_screen_bytes(first)});
        /** Activate an authored control with keyboard input. */
        const activate = (node_id: string) => {
            driver.send({kind: "input", event: {kind: "focus", node_id, source: "keyboard", timestamp: driver.now + 1, repeat: false}});
            return driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
        };
        const target = activate(button).find(effect => effect.kind === "read_content");
        if (!target) throw new Error("Missing startup screen");
        expect(target.path).toBe("shared/device-v1/responsive/pi-startup.yaml");
        driver.send({kind: "content_loaded", key: target.key, path: target.path, bytes: await authored_screen_bytes(target)});
        /** Supply the saved choice separately from the transient host confirmation. */
        const observe = (desktop: boolean, reviewing = false) => frame(driver.send({
            kind: "host_root_changed", root: "live", value: {pi_startup: {mode: "smoothie-control", desktop}, pi_desktop_review: reviewing}
        }));
        for (const [pending, unsaved_present, message] of [
            [true, false, "Probe settings pending. Wait before leaving."],
            [true, true, "Probe settings pending. Wait before leaving."],
            [false, true, "Unsaved probe edits. Review them before leaving."]
        ] as const) {
            observe(true);
            const blocked = frame(driver.send({
                kind: "host_root_changed", root: "settings", value: {probe: {pending, unsaved_present}}
            }));
            const warning = blocked.nodes.find(node => node.id === "pi_startup_probe_warning");
            expect(warning?.text).toBe(message);
            expect(warning?.clip.height).toBeGreaterThan(0);
            expect(warning?.clip).toEqual(warning?.bounds);
            for (const id of ["pi_startup_review", "pi_startup_power_review"]) {
                expect(blocked.nodes.find(node => node.id === id)?.interaction.enabled).toBe(false);
            }
            for (const id of ["pi_startup_back", "pi_startup_check"]) {
                expect(blocked.nodes.find(node => node.id === id)?.interaction.enabled).toBe(true);
            }
            for (const review of ["pi_power_review", "pi_desktop_review"]) {
                const stale = frame(driver.send({
                    kind : "host_root_changed",
                    root : "live",
                    value: {pi_startup: {mode: "smoothie-control", desktop: true}, [review]: true}
                }));
                expect(stale.nodes.find(node => node.id === "pi_startup_probe_warning")?.text).toBe(message);
                expect(stale.nodes.some(node => node.id === "pi_startup_poweroff" || node.id === "pi_startup_exit")).toBe(false);
                expect(stale.nodes.find(node => node.id === "pi_startup_back")?.clip.height).toBeGreaterThan(0);
            }
            observe(true);
            const cleared = frame(driver.send({
                kind: "host_root_changed", root: "settings", value: {probe: {pending: false, unsaved_present: false}}
            }));
            expect(cleared.nodes.some(node => node.id === "pi_startup_probe_warning")).toBe(false);
            for (const id of ["pi_startup_review", "pi_startup_power_review"]) {
                expect(cleared.nodes.find(node => node.id === id)?.interaction.enabled).toBe(true);
            }
        }
        for (const [mode, expected] of [["desktop", "Desktop"], ["smoothie-control", "Smoothie Control"]] as const) {
            const current = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_startup: {mode, desktop: true}}}));
            if (height <= 200) {
                expect(current.nodes.find(node => node.id === "pi_startup_status")?.text).toBe("Next startup: " + expected);
            } else {
                expect(current.nodes.find(node => node.id === "pi_startup_mode.label")?.text).toBe("Next startup");
                expect(current.nodes.find(node => node.id === "pi_startup_mode.value")?.text).toBe(expected);
                expect(current.nodes.some(node => node.id === "pi_startup_status")).toBe(false);
            }
            const busy = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_startup: {mode, desktop: true, pending: true}}}));
            expect(busy.nodes.some(node => node.id === "pi_startup_mode.value")).toBe(false);
            expect(busy.nodes.find(node => node.id === "pi_startup_status")?.text).toBe("Checking startup settings…");
            for (const id of ["pi_startup_review", "pi_startup_check", "pi_startup_power_review",
                mode === "desktop" ? "pi_startup_panel" : "pi_startup_desktop"]) {
                expect(busy.nodes.find(node => node.id === id)?.interaction.enabled).toBe(false);
            }
        }
        const lite = observe(false);
        const check = lite.nodes.find(node => node.id === "pi_startup_check");
        expect(check?.clip.height).toBeGreaterThan(0);
        expect(check?.clip).toEqual(check?.bounds);
        expect(lite.nodes.some(node => node.id === "pi_startup_lite")).toBe(true);
        expect(lite.nodes.some(node => node.id === "pi_startup_review" || node.id === "pi_startup_desktop")).toBe(false);
        expect(lite.nodes.some(node => node.id === "pi_startup_poweroff")).toBe(false);
        expect(activate("pi_startup_power_review").find(effect => effect.kind === "setting_write"))
            .toMatchObject({key: "pi_startup.power_review", value: true});
        const shutdown = frame(driver.send({
            kind: "host_root_changed", root: "live", value: {pi_power_review: true}
        }));
        for (const id of ["pi_startup_power_warning.message", "pi_startup_poweroff", "pi_startup_back"]) {
            const node = shutdown.nodes.find(item => item.id === id);
            expect(node?.clip.height).toBeGreaterThan(0);
            expect(node?.clip).toEqual(node?.bounds);
        }
        expect(shutdown.nodes.some(node => node.id === "pi_startup_exit")).toBe(false);
        expect(activate("pi_startup_poweroff").find(effect => effect.kind === "setting_write"))
            .toMatchObject({key: "pi_startup.poweroff", value: true});
        const installed = observe(true);
        const desktop = installed.nodes.find(node => node.id === "pi_startup_desktop");
        expect(desktop?.clip.height).toBeGreaterThan(0);
        expect(desktop?.clip).toEqual(desktop?.bounds);
        expect(installed.nodes.some(node => node.id === "pi_startup_exit")).toBe(false);
        expect(installed.nodes.some(node => node.id === "pi_startup_warning.message")).toBe(false);
        expect(activate("pi_startup_desktop").find(effect => effect.kind === "setting_write"))
            .toMatchObject({key: "pi_startup.desktop", value: true});
        expect(activate("pi_startup_review").find(effect => effect.kind === "setting_write"))
            .toMatchObject({key: "pi_startup.review", value: true});
        const review = observe(true, true);
        expect(review.nodes.some(node => node.id === "pi_startup_poweroff")).toBe(false);
        expect(review.nodes.some(node => node.id === "pi_startup_warning")).toBe(true);
        expect(review.nodes.find(node => node.id === "pi_startup_warning.message")?.text)
            .toBe("Leaving closes the panel. It does not stop the machine.");
        expect(review.nodes.some(node => node.id === "pi_startup_warning.close")).toBe(false);
        for (const id of ["pi_startup_warning.message", "pi_startup_exit", "pi_startup_back"]) {
            const node = review.nodes.find(item => item.id === id);
            expect(node?.clip.height).toBeGreaterThan(0);
            expect(node?.clip).toEqual(node?.bounds);
        }
        expect(review.nodes.some(node => node.id === "pi_startup_check")).toBe(false);
        expect(review.nodes.some(node => node.id === "pi_startup_desktop" || node.id === "pi_startup_panel")).toBe(false);
        expect(activate("pi_startup_exit").find(effect => effect.kind === "setting_write"))
            .toMatchObject({key: "pi_startup.exit", value: true});
        const restored = observe(true);
        expect(restored.nodes.some(node => node.id === "pi_startup_exit" || node.id === "pi_startup_warning.message")).toBe(false);
        expect(frame(activate("pi_startup_back")).nodes.some(node => node.id === button)).toBe(true);
    } finally { driver.runtime.dispose(); }
});
