// External
import type { RenderNode } from "@smoothie-control/contracts";

/**
 * Kinds that take pointer, focus and key input; SVG and reading containers use the engine’s interactive flag.
 * A browser-side reader of engine output for the DOM adapters (accessibility, pointer, keyboard, scroll); the engine
 * applies the same rule (native/core/src/input.cpp `interactive`) when it hit-tests.
 */
const INTERACTIVE_KINDS: ReadonlySet<string> = new Set(["button", "toggle", "number_input", "text_input", "list", "canvas"]);

export function is_interactive(node: RenderNode): boolean {
    return INTERACTIVE_KINDS.has(node.kind) || ((node.kind === "svg" || node.kind === "container") && node.interactive === true);
}
