// External
import type { ButtonTransition, GestureAction, GestureConfiguration, RecognizedPress } from "@smoothie-control/contracts";
// Ours
import { PressRecognizer, effective_gesture_bindings, gesture_action_label, validate_gesture_configuration } from "./engine/host_operations.ts";

export interface GesturePreview extends RecognizedPress {
    readonly action: GestureAction;
    readonly action_label: string;
}

/** Previews kept for the settings screen; older ones are dropped. */
const MAX_PREVIEWS = 16;

/**
 * A diagnostic sandbox for the gesture settings screen: it recognizes presses with the engine's recognizer and only
 * describes the bound action. It owns no runtime, machine or action executor.
 */
export class GestureTester {
    #recognizer: PressRecognizer;
    #configuration: GestureConfiguration;
    #previews: GesturePreview[] = [];

    constructor(configuration: GestureConfiguration, private readonly has_back: boolean) {
        if (!validate_gesture_configuration(configuration)) throw new Error("Invalid gesture tester configuration");
        this.#configuration = structuredClone(configuration);
        this.#recognizer = new PressRecognizer(configuration);
    }

    configure(configuration: GestureConfiguration): boolean {
        if (!validate_gesture_configuration(configuration)) return false;
        this.#recognizer.dispose();
        this.#configuration = structuredClone(configuration);
        this.#recognizer = new PressRecognizer(configuration);
        return true;
    }

    feed(transition: ButtonTransition): void {
        this.#record(this.#recognizer.feed(transition));
    }

    tick(timestamp: number): void {
        this.#record(this.#recognizer.tick(timestamp));
    }

    deadline(): number | undefined {
        return this.#recognizer.deadline();
    }

    cancel(): void {
        this.#recognizer.cancel();
    }

    clear(): void {
        this.cancel();
        this.#previews = [];
    }

    snapshot(): readonly GesturePreview[] {
        return structuredClone(this.#previews);
    }

    #record(presses: readonly RecognizedPress[]): void {
        if (presses.length === 0) return;
        const bindings = effective_gesture_bindings(this.#configuration, this.has_back);
        for (const press of presses) {
            // Singles describe their ordinary behavior and are never dispatched by the tester.
            const action: GestureAction = press.gesture === "single" ? { kind: "none" } : bindings[press.button]?.[press.gesture] ?? { kind: "none" };
            this.#previews.push({ ...press, action: structuredClone(action), action_label: press.gesture === "single" ? "Ordinary single press" : gesture_action_label(action) });
        }
        if (this.#previews.length > MAX_PREVIEWS) this.#previews.splice(0, this.#previews.length - MAX_PREVIEWS);
    }
}
