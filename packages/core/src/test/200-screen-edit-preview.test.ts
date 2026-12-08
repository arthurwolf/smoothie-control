import { expect, test } from "bun:test";
import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type MachineSnapshot, type Viewport } from "@smoothie-control/contracts";
import { compile_screen_edit_preview, decode_theme, identify_screen_parameters, render_screen_edit_preview } from "../index.ts";

const encoder = new TextEncoder();
const viewport: Viewport = {
    width: 240, height: 240, scale: 1, density: 1, shape: "round", orientation: "portrait",
    safe_insets: { top: 0, right: 0, bottom: 0, left: 0 },
};
const original = `schema_version: "0.1"
id: axis
parameters:
  axis:
    values: [X, Y, Z]
    default: Z
state_defaults:
  lifecycle_marker: 0
on_enter:
  - {kind: set_state, scope: screen, key: lifecycle_marker, value: 9}
root:
  id: root
  kind: container
  children:
    - id: back
      kind: button
      events:
        activate:
          - kind: back
    - id: lifecycle
      kind: value
      bindings:
        value: screen.lifecycle_marker
`;
const candidate = original + `    - id: readout
      kind: text
      bindings:
        text: parameters.axis
    - id: position
      kind: value
      bindings:
        value: "parameters.axis == 'X' ? machine.axes.x.value : parameters.axis == 'Y' ? machine.axes.y.value : machine.axes.z.value"
    - id: position-units
      kind: text
      text: mm
`;

test("the browser engine compiles a readout and rejects a changed action", () => {
    const request = {
        path: "fixture/axis.yaml", original: encoder.encode(original), dependencies: {},
        viewport, limits: DEFAULT_LIMITS, registry: COMPONENT_REGISTRY,
        // The in-memory fixture has no persisted pack identity.
        registry_sha256: new Uint8Array(32),
    };
    const result = compile_screen_edit_preview({ ...request, candidate: encoder.encode(candidate) });
    expect(result.ok).toBe(true);
    if (result.ok) expect(new TextDecoder().decode(result.value.subarray(0, 4))).toBe("SCPK");

    const changed = candidate.replace("- kind: back", '- {kind: back, if: "false"}');
    const rejected = compile_screen_edit_preview({ ...request, candidate: encoder.encode(changed) });
    expect(rejected.ok).toBe(false);
    if (!rejected.ok) expect(rejected.error.code).toBe("screen_edit_policy");
});

test("the preview compiler requires the local screen linked by existing navigation", () => {
    const source = original.replace("- kind: back", "- {kind: navigate, target: speeds.yaml}");
    const request = {
        path: "fixture/axis.yaml", original: encoder.encode(source), candidate: encoder.encode(source),
        viewport, limits: DEFAULT_LIMITS, registry: COMPONENT_REGISTRY, registry_sha256: new Uint8Array(32),
    };
    expect(compile_screen_edit_preview({ ...request, dependencies: {} })).toMatchObject({
        ok: false, error: { code: "dependency_missing", path: "fixture/speeds.yaml" },
    });
    expect(compile_screen_edit_preview({ ...request, dependencies: {
        "fixture/speeds.yaml": encoder.encode("not-a-screen: true\n"),
    } })).toMatchObject({ ok: false, error: { code: "edit_link_invalid" } });
    expect(compile_screen_edit_preview({ ...request, dependencies: {
        "fixture/speeds.yaml": encoder.encode('schema_version: "0.1"\nid: speeds\nroot: {id: root, kind: container}\n'),
    } }).ok).toBe(true);
});

test("the compiled preview displays the selected axis with no active controls", async () => {
    const result = compile_screen_edit_preview({
        path: "fixture/axis.yaml", original: encoder.encode(original), candidate: encoder.encode(candidate),
        dependencies: {}, viewport, limits: DEFAULT_LIMITS, registry: COMPONENT_REGISTRY,
        registry_sha256: new Uint8Array(32),
    });
    if (!result.ok) throw new Error(result.error.message);
    const theme = decode_theme(new Uint8Array(await Bun.file("themes/light.yaml").arrayBuffer()), DEFAULT_LIMITS);
    if (!theme.ok) throw new Error(theme.error.message);
    const measurement = (value: number) => ({ value, unit: "mm", validity: "known" as const, observed_at: 1 });
    const machine: MachineSnapshot = {
        session_id: 1, timestamp: 1, connection_state: "connected", machine_state: "idle",
        capabilities: {}, axes: { x: measurement(11), y: measurement(22), z: measurement(33) },
        outputs: {}, temperatures: {}, job: { state: "idle" }, alarms: [],
    };
    const config = {
        viewport, limits: DEFAULT_LIMITS, theme: theme.value,
        measurement_port: {
            measure_text: (request: {text: string}) => ({ ok: true as const, value: { width: request.text.length * 8, height: 16, baseline: 12 } }),
            measure_asset: () => ({ ok: true as const, value: { width: 16, height: 16 } }),
        },
    };
    for (const [axis, position] of [["X", 11], ["Y", 22], ["Z", 33]] as const) {
        const frame = render_screen_edit_preview({
            pack: result.value,
            arguments: { axis },
            machine,
            config,
        });
        if (!frame.ok) throw new Error(frame.error.message);
        expect(frame.value.nodes.find(node => node.id === "readout")?.text).toBe(axis);
        expect(frame.value.nodes.find(node => node.id === "position")?.value).toBe(position);
        expect(frame.value.nodes.find(node => node.id === "position-units")?.text).toBe(machine.axes.z?.unit);
        expect(frame.value.nodes.find(node => node.id === "back")?.interaction.enabled).toBe(false);
        expect(frame.value.nodes.find(node => node.id === "lifecycle")?.value).toBe(0);
    }
    for (const wrong_viewport of [
        { ...viewport, shape: "rect" as const },
        { ...viewport, height: viewport.height + 1 },
        { ...viewport, width: viewport.width + 1, height: viewport.height + 1 },
    ]) {
        expect(render_screen_edit_preview({
            pack: result.value, arguments: { axis: "Z" }, machine,
            config: { ...config, viewport: wrong_viewport },
        })).toMatchObject({ ok: false, error: { code: "pack_target" } });
    }
});

test("the compiler refuses an axis selector that maps an unreviewed value to another axis", () => {
    const incomplete = candidate.replace("parameters.axis == 'Y' ? machine.axes.y.value : ", "");
    const result = compile_screen_edit_preview({
        path: "fixture/axis.yaml", original: encoder.encode(original), candidate: encoder.encode(incomplete),
        dependencies: {}, viewport, limits: DEFAULT_LIMITS, registry: COMPONENT_REGISTRY,
        registry_sha256: new Uint8Array(32),
    });
    expect(result.ok).toBe(false);
    if (!result.ok) expect(result.error.code).toBe("screen_edit_policy");
});

test("the browser derives override keys from validated arguments and schema", () => {
    const base = { source: encoder.encode(original), path: "fixture/axis.yaml", limits: DEFAULT_LIMITS };
    const omitted = identify_screen_parameters({ ...base, arguments: {} });
    const explicit = identify_screen_parameters({ ...base, arguments: { axis: "Z" } });
    const other = identify_screen_parameters({ ...base, arguments: { axis: "X" } });
    const revised = identify_screen_parameters({
        ...base, source: encoder.encode(original.replace("[X, Y, Z]", "[X, Z]")), arguments: { axis: "Z" },
    });
    if (!omitted.ok || !explicit.ok || !other.ok || !revised.ok) throw new Error("Valid fixture arguments failed");
    expect(omitted.value).toEqual(explicit.value);
    expect(omitted.value.canonical_tuple).toBe("screen-arguments-v1:4:axis6:string1:Z");
    expect(other.value.tuple_sha256).not.toBe(omitted.value.tuple_sha256);
    expect(revised.value.tuple_sha256).toBe(omitted.value.tuple_sha256);
    expect(revised.value.schema_sha256).not.toBe(omitted.value.schema_sha256);
    expect(identify_screen_parameters({ ...base, arguments: { axis: "../Z" } }).ok).toBe(false);
});
