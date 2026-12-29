// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { authored_screen_bytes, config, Driver, frame } from "./runtime_helpers";

for (const demo of [false, true]) {
    it.each([
        [256, 144, "rect"], [172, 640, "rect"], [360, 360, "round"], [800, 480, "rect"], [1280, 720, "rect"],
    ] as const)((demo ? "demo" : "shared") + " %d × %d %s should keep temporary display settings distinct from the sleep timeout", async (width, height, shape) => {
        const file = "display-settings.yaml";
        const path = demo ? file : "shared/device-v1/responsive/" + file;
        const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width, height, shape } });
        try {
            const open = driver.send({ kind: "start", interface_id: demo ? "printer" : "cnc", entry_screen: path });
            const read = open.find(effect => effect.kind === "read_content");
            if (!read) throw Error("Missing display settings request");
            const bytes = demo
                ? await Bun.file(new URL("../../../../demos/3d-printer/" + file, import.meta.url)).bytes()
                : await authored_screen_bytes(read);
            driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
            for (const available of [false, true]) {
                const effects = driver.send({ kind: "host_root_changed", root: "settings", value: { available, display: { timeout_s: 0 } } });
                const nodes = frame(effects).nodes;
                expect(nodes.find(node => node.id === "display_card_note.message")?.text).toBe(
                    available ? undefined : "Settings storage unavailable. Changes last until restart.",
                );
                expect(nodes.some(node => node.id === "display_card_note.close")).toBe(false);
                expect(nodes.find(node => node.id === "timeout_summary")?.text).toBe("Screen stays on");
                expect(nodes.find(node => node.id === "reduce_display_motion.hit")?.interaction.enabled).toBe(true);
                expect(effects.some(effect => effect.kind === "setting_write" || effect.kind === "machine_request")).toBe(false);
            }
        } finally {
            driver.runtime.dispose();
        }
    });
    for (const [width, height] of [[800, 480], [1024, 600], [1280, 720]] as const) {
        for (const mode of ["touch", "keyboard"] as const) {
            it.each([
                ["display-settings.yaml", "sound_enabled.hit", "sound.enabled", false],
                ["display-settings.yaml", "reduce_display_motion.hit", "display.reduced_motion", true],
                ["wifi.yaml", "wifi_test", "network.test", true],
            ] as const)((demo ? "demo" : "shared") + " " + width + " × " + height + " " + mode + " should change only %s %s", async (file, node_id, key, value) => {
                const path = demo ? file : "shared/device-v1/responsive/" + file;
                const viewport = { ...config().viewport, width, height };
                const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport });
                try {
                    const open = driver.send({ kind: "start", interface_id: demo ? "printer" : "cnc", entry_screen: path });
                    const read = open.find(effect => effect.kind === "read_content");
                    if (!read) throw Error("Missing device settings request");
                    const bytes = demo
                        ? await Bun.file(new URL("../../../../demos/3d-printer/" + file, import.meta.url)).bytes()
                        : await authored_screen_bytes(read);
                    const view = frame(driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes }));
                    const hit = view.nodes.find(node => node.id === node_id);
                    if (!hit?.interaction.enabled) throw Error(node_id);
                    expect(hit.clip).toEqual(hit.bounds);
                    expect(hit.bounds.height).toBeGreaterThanOrEqual(52);
                    const x = hit.bounds.x + hit.bounds.width / 2;
                    const y = hit.bounds.y + hit.bounds.height / 2;
                    const effects = mode === "touch"
                        ? (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
                            kind: "input", event: { kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false },
                        }))
                        : [
                            ...driver.send({ kind: "input", event: { kind: "focus", node_id, source: "keyboard", timestamp: driver.now + 1, repeat: false } }),
                            ...driver.send({ kind: "input", event: { kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false } }),
                        ];
                    expect(effects.filter(effect => effect.kind === "setting_write")).toEqual([{ kind: "setting_write", key, value }]);
                    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
                    if (node_id === "wifi_test") {
                        expect(view.nodes.find(node => node.id === "wifi_forget")?.interaction.enabled).toBe(false);
                        const busy = frame(driver.send({ kind: "host_root_changed", root: "live", value: { ip_test: "checking" } }));
                        const test = busy.nodes.find(node => node.id === node_id);
                        expect(test?.interaction.enabled).toBe(false);
                        expect(test?.text).toBe("Testing…");
                        const complete = frame(driver.send({ kind: "host_root_changed", root: "live", value: { ip_test: "idle" } }));
                        expect(complete.nodes.find(node => node.id === node_id)?.interaction.enabled).toBe(true);
                    }
                } finally {
                    driver.runtime.dispose();
                }
            });
        }
    }
}

for (const demo of [false, true]) {
    const path = demo ? "wifi.yaml" : "shared/device-v1/responsive/wifi.yaml";
    it.each([[256, 144, "rect"], [360, 360, "round"], [640, 172, "rect"], [800, 480, "rect"], [1280, 720, "rect"]] as const)(
        path + " should distinguish the selected network from the reported network at %i × %i %s",
        async (width, height, shape) => {
            const viewport = { ...config().viewport, width, height, shape };
            const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport });
            try {
                const start = driver.send({ kind: "start", interface_id: demo ? "printer" : "cnc", entry_screen: path });
                const read = start.find(effect => effect.kind === "read_content");
                if (!read) throw Error("Missing network settings request");
                const bytes = demo
                    ? await Bun.file(new URL("../../../../demos/3d-printer/wifi.yaml", import.meta.url)).bytes()
                    : await authored_screen_bytes(read);
                const view = frame(driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes }));
                const initial = view.nodes.find(node => node.id === "wifi_connect");
                expect(initial?.text).toBe("Connect");
                expect(initial?.interaction.enabled).toBe(false);
                driver.send({ kind: "host_root_changed", root: "settings", value: { wifi: { enabled: true, ssid: "Workshop" } }, rejected: [] });
                for (const [state, ssid, label, enabled] of [
                    ["connected", "Workshop", "Reconnect", true],
                    ["connected", "Guest", "Connect", true],
                    ["connected", "", "Connect", true],
                    ["connecting", "Workshop", "Connect", false],
                    ["failed", "Workshop", "Connect", true],
                ] as const) {
                    const effects = driver.send({ kind: "host_root_changed", root: "network", value: { state, ssid } });
                    expect(effects.filter(effect => effect.kind === "setting_write" || effect.kind === "machine_request")).toEqual([]);
                    const action = frame(effects).nodes.find(node => node.id === "wifi_connect");
                    expect(action?.text).toBe(label);
                    expect(action?.interaction.enabled).toBe(enabled);
                }
            } finally {
                driver.runtime.dispose();
            }
        },
    );
}
