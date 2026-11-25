import type { Bytes, CoreEffect, Result } from "@smoothie-control/contracts";
import { invoke_engine } from "./engine_module.ts";

export type ScreenAiEditTarget = Extract<CoreEffect, { kind: "open_screen_ai_editor" }>;
export type ScreenAiEditScope = "all_versions" | "current_version";

export interface ScreenAiEditAttempt {
    readonly sequence: number;
    readonly scope: ScreenAiEditScope;
    readonly instruction: string;
    readonly input: Bytes;
}

/** Owns the engine state for one screen edit. The host closes it when the editor is retired. */
export class ScreenAiEditSession {
    private constructor(private readonly handle: number) {}

    /** Binds an edit to the exact source bytes captured at entry. */
    static open(target: ScreenAiEditTarget, source: Bytes): Result<ScreenAiEditSession> {
        const result = invoke_engine<Result<number>>("open_screen_ai_edit_session", { target, source });
        return result.ok ? { ok: true, value: new ScreenAiEditSession(result.value) } : result;
    }

    /** Changes scope before the first generation attempt. */
    select_scope(scope: ScreenAiEditScope): Result<null> { return this.call("scope", { scope }); }

    /** Generates or refines from the most recent locally validated preview. */
    generate(instruction: string): Result<ScreenAiEditAttempt> { return this.call("generate", { instruction }); }

    /** Replays the same instruction and input as the previous attempt. */
    retry(): Result<ScreenAiEditAttempt> { return this.call("retry"); }

    /** Settles a validated preview and ignores an obsolete attempt. */
    accept_preview(sequence: number, candidate: Bytes): Result<boolean> { return this.call("preview", { sequence, candidate }); }

    /** Finishes a failed attempt while retaining the prior preview. */
    generation_failed(sequence: number): Result<boolean> { return this.call("failed", { sequence }); }

    /** Invalidates the outstanding attempt even if transport cancellation races its completion. */
    cancel_generation(): Result<null> { return this.call("cancel"); }

    /** Releases the engine session. */
    close(): Result<null> { return this.call("close"); }

    /** Sends a typed operation to this session. */
    private call<T>(operation: string, args: object = {}): Result<T> {
        return invoke_engine("screen_ai_edit_session", { handle: this.handle, operation, ...args });
    }
}
