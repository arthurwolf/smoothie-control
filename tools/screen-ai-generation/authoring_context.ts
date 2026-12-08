import registry from '../../contracts/components/registry.json';
import { COMPONENT_REGISTRY_SHA256 } from '../../packages/contracts/src/component_registry';
import type { ScreenAiPromptRequest, ScreenAuthoringContext } from './prompt';

const reference_limit_bytes = 96 * 1024;
const encoder = new TextEncoder();

const screen_reference = `A screen is a restricted YAML document. Keep schema_version, id and root. Each node has a unique id and a kind. Use layout for geometry, style for presentation, and a11y for accessible labels. Container nodes own children. Primitive kinds are container, text, image, icon, button, value, progress, toggle, number_input, text_input, list and canvas. Library components use the properties, slots and parts defined below.
Keep theme and frame references and all existing dependency paths. Keep finite string parameter declarations and navigation arguments. Access resolved values through parameters.NAME. For an all-versions edit use the declared parameter domain; the currently selected value is only an example. For a current-version edit the host stores an override for the exact tuple.
For this editor, change the screen title or inert text/value readouts. Existing nodes with actions, hooks, assets, custom drawing, secret content or stateful bindings must preserve their behavior and placement. New readouts may show parameters.axis and allowlisted machine.axes.<axis>.value lookups. Conditional position bindings can compare parameters.axis with a declared axis literal and select the corresponding lookup. Avoid adding device actions, writes, plugins, external navigation, dependencies, or new state.`;

const examples = [
    `Rename a heading by changing its text field. Keep the same node id and existing layout.
- id: heading
  kind: text
  text: Maximum speed`,
    `Add a Z-only readout in the upper right of the existing container when scope is current_version. Absolute placement keeps the readout out of the existing flex flow. Use the supplied viewport to size and position it. The following dimensions are for a rectangle. For a 360 × 360 round viewport with a full-screen container, use top: 36, right: 86, width: 96, height: 36 instead. On any round display, keep all four corners of the readout inside the visible circle. Choose a clear space without covering existing content. If none fits near the upper right, use the nearest clear space inside the circle.
- id: axis-position
  kind: value
  bindings:
    value: machine.axes.z.value
  layout: {position: absolute, top: 8, right: 8, width: 96, height: 36}`,
    `For a screen whose axis values are X, Y and Z, use one readout across all versions. Use the same viewport placement guidance as for the Z-only readout.
- id: axis-position
  kind: value
  bindings:
    value: "parameters.axis == 'X' ? machine.axes.x.value : parameters.axis == 'Y' ? machine.axes.y.value : machine.axes.z.value"
  layout: {position: absolute, top: 8, right: 8, width: 96, height: 36}`,
] as const;

/** Selects public component reference entries while retaining every registered kind mentioned in the request. */
export function screen_authoring_context(request: ScreenAiPromptRequest): ScreenAuthoringContext {
    if (registry.schema_version !== request.authoring_version || registry.sha256 !== COMPONENT_REGISTRY_SHA256)
        throw new Error('Screen authoring registry version mismatch');
    const words = new Set((request.source + '\n' + request.instruction).match(/[A-Za-z_][A-Za-z_0-9-]*/g));
    const reference = [screen_reference];
    let bytes = encoder.encode(screen_reference).length;
    for (const [name, definition] of Object.entries(registry.components)) {
        if (!words.has(name)) continue;
        // Expansion internals are engine implementation. The other fields describe the authored contract.
        const { expand: _expand, ...authored } = definition;
        const entry = JSON.stringify(authored);
        bytes += encoder.encode(entry).length + 1;
        if (bytes > reference_limit_bytes) throw new Error('Screen authoring reference exceeds the context limit');
        reference.push(entry);
    }
    return { version: request.authoring_version, registry_sha256: registry.sha256, reference: reference.join('\n'), examples };
}
