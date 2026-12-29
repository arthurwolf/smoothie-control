// External
import { expect, it } from "bun:test";

// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { Driver, authored_screen_bytes, config, frame } from "./runtime_helpers";

it.each([[800, 480, "rect"], [320, 240, "rect"], [240, 240, "round"], [172, 640, "rect"], [640, 172, "rect"], [256, 144, "rect"]] as const)(
    "should review configured X and A limits before saving at %i × %i %s", async (width, height, shape) => {
        const driver = new Driver({
            registry: COMPONENT_REGISTRY,
            capabilities: {target_pi: true},
            viewport: {...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape"}
        });
        try {
            const request = driver.send({kind: "start", interface_id: "cnc", entry_screen: "shared/device-v1/responsive/pi-travel.yaml"})
                .find(effect => effect.kind === "read_content");
            if (!request) throw new Error("Missing travel screen");
            driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: await authored_screen_bytes(request)});
            const travel = {revision: "12", writable: true, x: true, a: true, pending: false,
                saved: {x_min: "-25", x_max: "0", x_feed: "400", a_min: "-45", a_max: "45", a_feed: "60"}};
            driver.send({kind: "host_root_changed", root: "live", value: {pi_travel: travel}});
            /** Physical keyboard event with a monotonic timestamp. */
            const input = () => ({source: "keyboard" as const, timestamp: driver.now + 1, repeat: false});
            /** Reveal the requested control before submitting it. */
            const activate = (node_id: string) => {
                driver.send({kind: "input", event: {kind: "focus", node_id, ...input()}});
                const effects = driver.send({kind: "input", event: {kind: "activate", ...input()}});
                expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
                return effects;
            };
            const edit = frame(activate("pi_travel_edit"));
            expect(edit.nodes.filter(node => node.text === "X · mm · mm/min")).toHaveLength(1);
            expect(edit.nodes.filter(node => node.text === "A · ° · °/min")).toHaveLength(1);
            expect(edit.nodes.some(node => node.text === "Y · mm · mm/min")).toBe(false);
            expect(edit.nodes.some(node => node.id === "y_min")).toBe(false);
            expect(edit.nodes.some(node => node.id === "y_min_label")).toBe(false);
            for (const [id, value] of Object.entries(travel.saved)) {
                expect(edit.nodes.find(node => node.id === id)?.value).toBe(value);
                const label = edit.nodes.find(node => node.id === id + "_label");
                expect(label?.text).toContain(id.startsWith("x") ? "mm" : "°");
                if (id.endsWith("_feed")) expect(label?.text).toContain("/min");
            }
            expect(edit.nodes.some(node => node.id === "pi_travel_save")).toBe(false);
            for (const [node_id, text] of Object.entries({
                x_min: "-50", x_feed: "600", a_min: "-90", a_max: "90"
            })) {
                driver.send({kind: "input", event: {kind: "focus", node_id, ...input()}});
                driver.send({kind: "input", event: {kind: "text", text, edit_mode: "replace", ...input()}});
                driver.send({kind: "input", event: {kind: "key", key: "Enter", modifiers: [], pressed: true, ...input()}});
            }
            const review = activate("pi_travel_review").filter(effect => effect.kind === "setting_write");
            expect(review).toHaveLength(1);
            expect(review[0]).toMatchObject({key: "pi_travel.review",
                value: ["12", "-50", "0", "600", "", "", "", "", "", "", "-90", "90", "60", "", "", "", "", "", "", ""].join("\n")});
            driver.send({kind: "host_root_changed", root: "live", value: {pi_travel: {...travel, reviewing: true, preview: "X and A"}}});
            expect(activate("pi_travel_save").find(effect => effect.kind === "setting_write"))
                .toMatchObject({key: "pi_travel.save", value: "12"});
            const stale = frame(driver.send({kind: "host_root_changed", root: "live", value: {
                pi_travel: {...travel, revision: "13", reviewing: true, preview: "X and A"}
            }}));
            expect(stale.nodes.find(node => node.id === "pi_travel_save")?.interaction.enabled).toBe(false);
            expect(stale.nodes.find(node => node.id === "pi_travel_changed.message")?.text)
                .toBe("Reopen Machine travel to edit the latest settings.");
            expect(stale.nodes.some(node => node.id === "pi_travel_changed.close")).toBe(false);
            const changed = frame(driver.send({kind: "host_root_changed", root: "live", value: {pi_travel: {...travel, revision: "13"}}}));
            expect(changed.nodes.some(node => node.id === "pi_travel_review")).toBe(false);
            expect(changed.nodes.some(node => node.id === "pi_travel_changed.message")).toBe(true);
        } finally {
            driver.runtime.dispose();
        }
    });
