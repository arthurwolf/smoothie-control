// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type JsonValue, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, deliver_authored, frame } from "./runtime_helpers";

/** Open a saved panel settings screen without changing any selection. */
async function open_panel(driver: Driver, name: string): Promise<RenderFrame> {
    const entry_screen = "shared/device-v1/responsive/" + name + ".yaml";
    const read = driver.send({kind: "start", interface_id: "printer", entry_screen})
        .find(effect => effect.kind === "read_content");
    if (!read) throw new Error("Missing panel screen " + name);
    const loaded = await deliver_authored(driver, read);
    expect(loaded.filter(e => e.kind === "diagnostic" || e.kind === "setting_write" || e.kind === "machine_request")).toEqual([]);
    return frame(loaded);
}

it("distinguishes missing, empty and unusable inventories and preserves the selected installation", async () => {
    const driver = new Driver({registry: COMPONENT_REGISTRY});
    try {
        const page = await open_panel(driver, "interfaces");
        const empty = (view: RenderFrame) => view.nodes.find(n => n.id === "shared_interface_empty.title")?.text;
        const show = (interfaces: JsonValue) => {
            const effects = driver.send({kind: "host_root_changed", root: "settings", value: {interfaces}});
            expect(effects.filter(e => e.kind === "diagnostic" || e.kind === "setting_write" || e.kind === "machine_request")).toEqual([]);
            return frame(effects);
        };
        expect(empty(page)).toBe("Interface list unavailable");
        expect(empty(show({count: 0, entries: {}}))).toBe("No installed interfaces");
        expect(empty(show({count: 1, entries: {"0": {id: ""}, "1": {id: "outside"}}}))).toBe("No usable interfaces");
        expect(empty(show({count: 0, error: "Missing file"}))).toBeUndefined();
        const entries = {
            "0": {id: "sd:first", title: "Mill"},
            "1": {id: "sd:middle", title: "Laser"},
            "63": {id: "sd:last", title: "Mill"},
        };
        const inventory = {entries, count: 64, active: "sd:first"};
        const pending = show({...inventory, loading: "sd:last"});
        expect(pending.nodes.find(n => n.id === "shared_interface_loading")?.text).toBe("Loading sd:last");
        expect(pending.nodes.find(n => n.id === "shared_interface_63")?.interaction.enabled).toBe(false);
        const available = show(inventory);
        expect(empty(available)).toBeUndefined();
        expect(available.nodes.find(n => n.id === "shared_interface_installation_0")?.text).toBe("sd:first");
        expect(available.nodes.find(n => n.id === "shared_interface_installation_63")?.text).toBe("sd:last");
        driver.send({kind: "input", event: {kind: "focus", source: "button", node_id: "shared_interface_63",
            timestamp: driver.now + 1, repeat: false}});
        const selected = driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
        expect(selected.filter(e => e.kind === "setting_write")).toMatchObject([{key: "interface.select", value: "sd:last"}]);
    } finally { driver.runtime.dispose(); }
});

it("keeps the last Pi touchscreen candidate and touch policy reachable in one list", async () => {
    const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
        viewport: {...config().viewport, width: 320, height: 240, shape: "rect"}});
    try {
        await open_panel(driver, "input-capabilities");
        const candidates = Array.from({length: 32}, (_, i) => ({id: String(i), label: "Panel " + i, available: true}));
        const update = driver.send({kind: "host_root_changed", root: "live", value: {pi_touch: {candidates}}});
        expect(update.filter(e => e.kind === "diagnostic" || e.kind === "setting_write" || e.kind === "machine_request")).toEqual([]);
        const focus = (node_id: string) => frame(driver.send({kind: "input", event: {
            kind: "focus", node_id, source: "keyboard", timestamp: driver.now + 1, repeat: false,
        }}));
        const choice = focus("pi_touch_select_31").nodes.find(n => n.id === "pi_touch_select_31");
        expect(choice?.clip.height).toBe(80);
        const selected = driver.send({kind: "input", event: {kind: "activate", source: "keyboard", timestamp: driver.now + 1, repeat: false}});
        expect(selected.filter(e => e.kind === "setting_write")).toMatchObject([{key: "pi_touch.select", value: 31}]);
        const policy = focus("input_touch_available");
        for (const id of ["input_touch_status", "input_touch_available"]) {
            const item = policy.nodes.find(n => n.id === id);
            expect(item?.clip.height).toBeGreaterThan(0);
            expect(item?.clip).toEqual(item?.bounds);
        }
    } finally { driver.runtime.dispose(); }
});
