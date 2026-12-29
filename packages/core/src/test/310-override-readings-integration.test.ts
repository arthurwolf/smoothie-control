// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, deliver_authored, Driver, encode, frame, screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
    "smoothie-glcd", "universal", "universal-small", "universal-large"];

/** Enter through the family route with a machine reading independent of the draft. */
async function open_override(family: string, page: "overview" | "presets" | "adjust") {
    const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width: 800, height: 480}});
    const snapshot: MachineSnapshot = {
        session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000, job: {state: "idle"},
        capabilities: {override: true, "override.feed": true}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
        overrides: {feed: {value: 0, unit: "percent", validity: "known", observed_at: 1000}},
    };
    const activate = (node_id: string) => {
        driver.send({kind: "input", event: {kind: "focus", source: "button", node_id, repeat: false, timestamp: driver.now + 1}});
        return driver.send({kind: "input", event: {kind: "activate", source: "button", repeat: false, timestamp: driver.now + 1}});
    };
    try {
        const request = driver.send({kind: "start", interface_id: family, entry_screen: "caller.yaml"}).find(e => e.kind === "read_content");
        if (!request) throw Error("Missing caller");
        const caller = screen("caller", [{kind: "button", id: "open", text: "Open", events: {activate: [
            {kind: "navigate", mode: "push", target: "override-" + page + ".yaml", arguments: {override: "feed"}},
        ]}}], {session_defaults: {operator_feed_percent: 97.25}});
        driver.send({kind: "machine_snapshot", snapshot});
        driver.send({kind: "content_loaded", key: request.key, path: request.path, bytes: encode(JSON.stringify(caller))});
        const read = activate("open").find(e => e.kind === "read_content");
        if (!read) throw Error("Missing override navigation");
        const effects = await deliver_authored(driver, read);
        expect(effects.filter(e => e.kind === "diagnostic" || e.kind === "machine_request")).toEqual([]);
        return {driver, snapshot, activate, view: frame(effects)};
    } catch (error) {
        driver.runtime.dispose();
        throw error;
    }
}

it.each(families)("%s keeps the exact override draft independent of fresh, missing and stale readings", async family => {
    const {driver, snapshot, view} = await open_override(family, "adjust");
    try {
        expect(view.nodes.find(n => n.id === "override-now-next.value")?.text).toBe("0%");
        expect(view.nodes.find(n => n.id === "override-draft-label.text")?.text).toBe("Draft %");
        for (const [validity, expected] of [["known", "87.125%"], ["stale", "Stale"], ["unknown", "No reading"]] as const) {
            const effects = driver.send({kind: "machine_snapshot", snapshot: {
                ...snapshot, timestamp: 1000 + driver.now,
                overrides: {feed: {value: 87.125, unit: "percent", validity, observed_at: 1000}},
            }});
            const current = frame(effects);
            expect(current.nodes.find(n => n.id === "override-now-next.value")?.text).toBe(expected);
            expect(current.nodes.find(n => n.id === "operator_feed_percent")?.value).toBe(97.25);
            expect(effects.some(e => e.kind === "machine_request" || e.kind === "setting_write")).toBe(false);
        }
    } finally { driver.runtime.dispose(); }
});

it.each(families)("%s separates reported percentages from requests and draft changes", async family => {
    const large = family === "universal-large";
    const overview = await open_override(family, "overview");
    try {
        const {driver, snapshot, activate, view} = overview;
        const value = large ? "n25.value" : "n9.value";
        expect(view.nodes.find(n => n.id === value)?.text).toBe("0%");
        expect(view.nodes.find(n => n.id === "override-immediate.text")?.text).toBe("Set now");
        for (const [validity, expected] of [["stale", "Stale"], ["unknown", "No reading"], ["known", "87.125%"]] as const) {
            const changed = frame(driver.send({kind: "machine_snapshot", snapshot: {
                ...snapshot, timestamp: 1000 + driver.now,
                overrides: {feed: {value: 87.125, unit: "percent", validity, observed_at: 1000}},
            }}));
            expect(changed.nodes.find(n => n.id === value)?.text).toBe(expected);
        }
        const request = activate(large ? "n27" : "n11").filter(e => e.kind === "machine_request");
        expect(request.map(e => e.intent)).toEqual([{kind: "set_override", target: "feed", percent: 50}]);
    } finally { overview.driver.runtime.dispose(); }

    const presets = await open_override(family, "presets");
    try {
        const value = large ? "n53.value" : "n37.value";
        expect(presets.view.nodes.find(n => n.id === value)?.text).toBe("97.25%");
        const effects = presets.activate(large ? "n25" : "n9");
        expect(effects.filter(e => e.kind === "machine_request" || e.kind === "read_content")).toEqual([]);
        expect(frame(effects).nodes.find(n => n.id === value)?.text).toBe("50%");
    } finally { presets.driver.runtime.dispose(); }
});
