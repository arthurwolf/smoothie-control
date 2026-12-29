// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

for (const family of ["cnc", "printer", "laser", "demo"]) {
    it.each([[320, 240], [800, 480], [1024, 600]] as const)(
        `should save ${family} on first boot at %i × %i`, async (width, height) => {
            const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
                viewport: {...config().viewport, width, height, shape: "rect"}});
            try {
                const read = driver.send({kind: "start", interface_id: "sd:demo",
                    entry_screen: "shared/device-v1/responsive/pi-first-boot.yaml"})
                    .find(effect => effect.kind === "read_content");
                if (!read) throw new Error("Missing first boot page");
                const loaded = driver.send({kind: "content_loaded", key: read.key, path: read.path,
                    bytes: await authored_screen_bytes(read)});
                if (!loaded.some(effect => effect.kind === "render")) throw new Error(JSON.stringify(loaded));
                const button = frame(loaded).nodes.find(node => node.id === "pi_first_" + family);
                if (!button) throw new Error("Missing first boot choice " + family);
                expect(button.clip.height).toBe(button.bounds.height);
                expect(button.clip.width).toBe(button.bounds.width);
                expect(button.clip.height).toBeGreaterThanOrEqual(40);
                const down = {kind: "pointer_down", source: "touch", id: 1, repeat: false,
                    x: button.bounds.x + button.bounds.width / 2, y: button.bounds.y + button.bounds.height / 2,
                    timestamp: driver.now + 1} as const;
                const press = driver.send({kind: "input", event: down});
                const release = driver.send({kind: "input", event: {...down, kind: "pointer_up", timestamp: driver.now + 1}});
                const effects = [...loaded, ...press, ...release];
                expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
                expect(effects.filter(effect => effect.kind === "setting_write")).toHaveLength(1);
                expect(release.find(effect => effect.kind === "setting_write"))
                    .toMatchObject({key: "interface.select", value: "sd:" + family});
            } finally { driver.runtime.dispose(); }
        });
}

it("should allow a correction from unconfigured setup and return without saving", async () => {
    const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
        viewport: {...config().viewport, width: 800, height: 480, shape: "rect"}});
    try {
        const first = driver.send({kind: "start", interface_id: "sd:cnc",
            entry_screen: "shared/device-v1/responsive/pi-recovery-setup.yaml"})
            .find(effect => effect.kind === "read_content");
        if (!first) throw new Error("Missing Device setup");
        const initial = frame(driver.send({kind: "content_loaded", key: first.key, path: first.path,
            bytes: await authored_screen_bytes(first)}));
        expect(initial.nodes.some(node => node.id === "pi_setup_interface")).toBe(false);
        driver.send({kind: "host_root_changed", root: "live", value: {pi_interface_change_available: true}});
        /** Exercise keyboard activation in the shared runtime. */
        const activate = (node_id: string): ReturnType<Driver["send"]> => {
            driver.send({kind: "input", event: {kind: "focus", node_id, source: "keyboard", timestamp: driver.now + 1, repeat: false}});
            return driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
        };
        const target = activate("pi_setup_interface").find(effect => effect.kind === "read_content");
        if (!target) throw new Error("Missing interface picker");
        expect(target.path).toBe("shared/device-v1/responsive/pi-first-boot.yaml");
        const picker = frame(driver.send({kind: "content_loaded", key: target.key, path: target.path,
            bytes: await authored_screen_bytes(target)}));
        expect(picker.nodes.some(node => node.id === "pi_first_back")).toBe(true);
        const back = activate("pi_first_back");
        expect(back.some(effect => effect.kind === "setting_write")).toBe(false);
        expect(frame(back).nodes.some(node => node.id === "pi_setup_interface")).toBe(true);
    } finally { driver.runtime.dispose(); }
});

it.each([[320, 240], [800, 480], [1024, 600]] as const)(
    "should offer additional installed interfaces only after discovery at %i × %i", async (width, height) => {
        const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
            viewport: {...config().viewport, width, height, shape: "rect"}});
        try {
            const read = driver.send({kind: "start", interface_id: "sd:demo",
                entry_screen: "shared/device-v1/responsive/pi-first-boot.yaml"})
                .find(effect => effect.kind === "read_content");
            if (!read) throw new Error("Missing first boot page");
            const initial = frame(driver.send({kind: "content_loaded", key: read.key, path: read.path,
                bytes: await authored_screen_bytes(read)}));
            expect(initial.nodes.some(node => node.id === "pi_first_more")).toBe(false);
            driver.send({kind: "host_root_changed", root: "settings", rejected: [],
                value: {interfaces: {active: "sd:demo", count: 2, additional: true, entries: {
                    "0": {id: "sd:demo", title: "Demo"}, "1": {id: "sd:workshop", title: "Workshop"},
                }}}});
            const focused = frame(driver.send({kind: "input", event: {kind: "focus", node_id: "pi_first_more",
                source: "keyboard", timestamp: driver.now + 1, repeat: false}}));
            expect(focused.nodes.find(node => node.id === "pi_first_more")?.clip.height).toBeGreaterThan(0);
            const open = driver.send({kind: "input", event: {kind: "activate", source: "keyboard",
                timestamp: driver.now + 1, repeat: false}});
            expect(open.some(effect => effect.kind === "setting_write" || effect.kind === "machine_request")).toBe(false);
            const next = open.find(effect => effect.kind === "read_content");
            if (!next) throw new Error("Missing installed interface chooser");
            expect(next.path).toBe("shared/device-v1/responsive/interfaces.yaml");
            const list = frame(driver.send({kind: "content_loaded", key: next.key, path: next.path,
                bytes: await authored_screen_bytes(next)}));
            expect(list.nodes.find(node => node.id === "shared_interface_1")?.text).toBe("Workshop");
            driver.send({kind: "input", event: {kind: "focus", node_id: "shared_interface_1",
                source: "keyboard", timestamp: driver.now + 1, repeat: false}});
            const selected = driver.send({kind: "input", event: {kind: "activate", source: "keyboard",
                timestamp: driver.now + 1, repeat: false}});
            expect(selected.find(effect => effect.kind === "setting_write"))
                .toMatchObject({key: "interface.select", value: "sd:workshop"});
        } finally { driver.runtime.dispose(); }
    });
