// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

it.each([[256, 144], [320, 240], [800, 480], [172, 640], [640, 172]] as const)(
    "should select a Pi audio output by card ID at %i × %i", async (width, height) => {
        const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
            viewport: {...config().viewport, width, height, shape: "rect"}});
        try {
            const read = driver.send({kind: "start", interface_id: "printer",
                entry_screen: "shared/device-v1/responsive/display-settings.yaml"})
                .find(effect => effect.kind === "read_content");
            if (!read) throw new Error("Missing display settings");
            driver.send({kind: "content_loaded", key: read.key, path: read.path, bytes: await authored_screen_bytes(read)});
            /** Use the panel keyboard path for each action. */
            const activate = (node_id: string) => {
                driver.send({kind: "input", event: {kind: "focus", node_id, source: "keyboard", timestamp: driver.now + 1, repeat: false}});
                return driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
            };
            const page = activate("pi_audio_output").find(effect => effect.kind === "read_content");
            if (!page) throw new Error("Missing audio output page");
            expect(page.path).toBe("shared/device-v1/responsive/pi-audio.yaml");
            const initial = frame(driver.send({kind: "content_loaded", key: page.key, path: page.path, bytes: await authored_screen_bytes(page)}));
            expect(initial.nodes.find(n => n.id === "pi_audio_apply")?.interaction.enabled).toBe(false);
            expect(initial.nodes.some(n => n.id === "pi_audio_test_label")).toBe(false);
            expect(activate("pi_audio_test").find(e => e.kind === "sound_request")?.request)
                .toMatchObject({tone: {frequency_hz: 600, duration_ms: 70}});
            const busy = frame(driver.send({kind: "host_root_changed", root: "live",
                value: {pi_audio_testing: true, pi_audio_test: "Testing saved output…"}}));
            expect(busy.nodes.find(n => n.id === "pi_audio_test")?.interaction.enabled).toBe(false);
            expect(busy.nodes.find(n => n.id === "pi_audio_refresh")?.interaction.enabled).toBe(false);
            expect(busy.nodes.find(n => n.id === "pi_audio_test_status")?.text).toBe("Testing saved output…");
            expect(busy.nodes.some(n => n.text === "Saved output test")).toBe(true);
            driver.send({kind: "host_root_changed", root: "live", value: {pi_audio_testing: false}});
            expect(activate("pi_audio_refresh").find(e => e.kind === "setting_write"))
                .toMatchObject({key: "pi_audio.refresh", value: true});
            const choices = [{key: "default", text: "System default"}, {key: "USB:1", text: "USB · device 1"}];
            const listed = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_audio: {choices}}}));
            expect(listed.nodes.find(n => n.id === "pi_audio_devices")?.list_keys).toEqual(["default", "USB:1"]);
            expect(listed.nodes.some(n => n.text === "Output to save")).toBe(true);
            const selected = driver.send({kind: "input", event: {kind: "select_item", node_id: "pi_audio_devices",
                item_key: "USB:1", source: "touch", timestamp: driver.now + 1, repeat: false}});
            expect(selected.some(e => e.kind === "setting_write" || e.kind === "sound_request")).toBe(false);
            const test_saved = activate("pi_audio_test");
            expect(test_saved.filter(e => e.kind === "sound_request")).toHaveLength(1);
            expect(test_saved.some(e => e.kind === "setting_write")).toBe(false);
            expect(activate("pi_audio_apply").find(e => e.kind === "setting_write"))
                .toMatchObject({key: "pi_audio.apply", value: "USB:1"});
            const pending = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_audio: {pending: true}}}));
            expect(pending.nodes.find(n => n.id === "pi_audio_refresh")?.interaction.enabled).toBe(false);
            expect(pending.nodes.find(n => n.id === "pi_audio_apply")?.interaction.enabled).toBe(false);
            expect(pending.nodes.find(n => n.id === "pi_audio_test")?.interaction.enabled).toBe(false);
            expect(frame(activate("pi_audio_back")).nodes.some(n => n.id === "pi_audio_output")).toBe(true);
        } finally { driver.runtime.dispose(); }
    });
