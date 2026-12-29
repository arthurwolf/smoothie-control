// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

const displays = [[480, 320], [800, 480], [240, 320], [256, 144], [320, 240], [360, 360], [640, 172]] as const;

/** Drive the saved layout with the keyboard, including offscreen controls. */
function activate(driver: Driver, node_id: string): ReturnType<Driver["send"]> {
    driver.send({kind: "input", event: {kind: "focus", node_id, source: "keyboard", timestamp: driver.now + 1, repeat: false}});
    return driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
}

/** Exercise each Settings selector with a Pi host. */
function panel(width: number, height: number): Driver {
    return new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
        viewport: {...config().viewport, width, height, shape: width === height ? "round" : "rect",
            orientation: width < height ? "portrait" : "landscape"}});
}

for (const family of ["cnc", "printer", "laser"]) {
    it.each(displays)(family + " should open the Favorites editor from Pi settings at %i × %i", async (width, height) => {
        const driver = panel(width, height);
        try {
            driver.send({kind: "host_root_changed", root: "settings", value: {favorites: {available: true}}, rejected: []});
            let effects = driver.send({kind: "start", interface_id: family, entry_screen: "settings.yaml"});
            for (const [path, control] of [
                ["settings.yaml", "pi_favorites"],
                ["shared/gestures-v1/favorites.yaml", "favorites_edit"],
                ["shared/gestures-v1/favorite-settings.yaml", "favorite_settings_add"],
            ] as const) {
                const read = effects.find(effect => effect.kind === "read_content");
                if (!read) throw new Error("Missing request for " + path);
                expect(read.path).toBe(path);
                const page = frame(driver.send({kind: "content_loaded", key: read.key, path, bytes: await authored_screen_bytes(read)}));
                expect(page.nodes.filter(node => node.id === control && node.interaction.enabled)).toHaveLength(1);
                effects = activate(driver, control);
            }
            expect(effects.find(effect => effect.kind === "setting_write")).toMatchObject({key: "favorites.add", value: true});
        } finally { driver.runtime.dispose(); }
    });
}

it.each(displays)("should disable Pi screen rechecks while busy at %i × %i", async (width, height) => {
    const driver = panel(width, height);
    try {
        const read = driver.send({kind: "start", interface_id: "printer", entry_screen: "shared/device-v1/responsive/storage.yaml"})
            .find(effect => effect.kind === "read_content");
        if (!read) throw new Error("Missing storage page");
        driver.send({kind: "content_loaded", key: read.key, path: read.path, bytes: await authored_screen_bytes(read)});
        expect(activate(driver, "shared_storage_recheck").find(effect => effect.kind === "setting_write"))
            .toMatchObject({key: "storage.recheck", value: true});
        const checking = frame(driver.send({kind: "host_root_changed", root: "live",
            value: {screen_check_busy: true, screen_check_status: ""}}));
        expect(checking.nodes.find(node => node.id === "shared_title.text")?.text).toBe("Screen files");
        expect(checking.nodes.find(node => node.id === "pi_screen_check_pending.text")?.text)
            .toBe("Checking screen files…");
        expect(checking.nodes.find(node => node.id === "shared_storage_recheck")?.interaction.enabled).toBe(false);
        for (const busy of [true, false]) {
            const message = busy ? "Checking" : "1 missing";
            const page = frame(driver.send({kind: "host_root_changed", root: "live",
                value: {screen_check_busy: busy, screen_check_status: message}}));
            expect(page.nodes.find(node => node.id === "shared_storage_recheck")?.interaction.enabled).toBe(!busy);
            expect(page.nodes.some(node => node.text === message)).toBe(true);
            expect(page.nodes.some(node => node.id === "pi_screen_check_pending")).toBe(false);
        }
    } finally { driver.runtime.dispose(); }
});

it.each(displays)("should require a reviewed Pi interface before installing at %i × %i", async (width, height) => {
    const driver = panel(width, height);
    try {
        const read = driver.send({kind: "start", interface_id: "cnc", entry_screen: "shared/device-v1/responsive/storage.yaml"})
            .find(effect => effect.kind === "read_content");
        if (!read) throw new Error("Missing screen storage page");
        const initial = frame(driver.send({kind: "content_loaded", key: read.key, path: read.path,
            bytes: await authored_screen_bytes(read)}));
        expect(initial.nodes.some(node => node.id === "pi_pack_install")).toBe(false);
        expect(activate(driver, "pi_pack_review").find(effect => effect.kind === "setting_write"))
            .toMatchObject({key: "pi_pack.review", value: true});
        const busy = frame(driver.send({kind: "host_root_changed", root: "live",
            value: {pi_pack: {busy: true, ready: false, message: "Checking"}}}));
        for (const id of ["pi_pack_review", "shared_storage_recheck"]) {
            expect(busy.nodes.find(node => node.id === id)?.interaction.enabled).toBe(false);
        }
        const offer = {busy: false, ready: true, message: "", id: "workshop",
            version: "1.0.0", files: 3, bytes: 210, digest: "123456abcdef"};
        for (const missing of [{id: ""}, {version: ""}, {files: 0}, {bytes: 0}, {digest: ""}]) {
            const incomplete = frame(driver.send({kind: "host_root_changed", root: "live",
                value: {pi_pack: {...offer, ...missing, message: "Review"}}}));
            expect(incomplete.nodes.some(node => node.id === "pi_pack_install")).toBe(false);
            expect(incomplete.nodes.some(node => node.id === "pi_pack_status")).toBe(false);
            expect(incomplete.nodes.find(node => node.id === "pi_pack_incomplete.message")?.text)
                .toBe("Incomplete interface details. Cancel and review again.");
            expect(incomplete.nodes.find(node => node.id === "pi_pack_cancel")?.interaction.enabled).toBe(true);
        }
        for (const action of ["cancel", "install"]) {
            const review = frame(driver.send({kind: "host_root_changed", root: "live",
                value: {pi_pack: {...offer, message: action === "cancel" ? "Review" : ""}}}));
            expect(review.nodes.some(node => node.id === "pi_pack_incomplete.message")).toBe(false);
            expect(review.nodes.find(node => node.id === "pi_pack_status")?.text)
                .toBe("workshop 1.0.0 · 3 files · 210 bytes · SHA-256 123456abcdef");
            expect(review.nodes.some(node => node.text?.includes("workshop") &&
                node.text.includes("123456abcdef"))).toBe(true);
            expect(review.nodes.some(node => node.id === "pi_pack_review")).toBe(false);
            const effects = activate(driver, "pi_pack_" + action);
            expect(effects.filter(effect => effect.kind === "setting_write")).toHaveLength(1);
            expect(effects.find(effect => effect.kind === "setting_write"))
                .toMatchObject({key: "pi_pack." + action, value: true});
            const cleared = frame(driver.send({kind: "host_root_changed", root: "live",
                value: {pi_pack: {busy: false, ready: false, message: ""}}}));
            expect(cleared.nodes.some(node => node.id === "pi_pack_install")).toBe(false);
        }
    } finally { driver.runtime.dispose(); }
});

it("should hide Pi pack management on other targets", async () => {
    const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: false}});
    try {
        const read = driver.send({kind: "start", interface_id: "laser", entry_screen: "shared/device-v1/responsive/storage.yaml"})
            .find(effect => effect.kind === "read_content");
        if (!read) throw new Error("Missing screen storage page");
        const initial = frame(driver.send({kind: "content_loaded", key: read.key, path: read.path,
            bytes: await authored_screen_bytes(read)}));
        expect(initial.nodes.some(node => node.id.startsWith("pi_pack_"))).toBe(false);
    } finally { driver.runtime.dispose(); }
});
