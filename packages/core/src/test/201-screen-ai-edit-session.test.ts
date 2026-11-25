import { expect, test } from "bun:test";
import { ScreenAiEditSession, type ScreenAiEditTarget } from "../index.ts";

const bytes = (value: string): Uint8Array => new TextEncoder().encode(value);
const target: ScreenAiEditTarget = {
    kind: "open_screen_ai_editor", session_id: 1, screen_instance_id: 2,
    path: "axis.yaml", interface_id: "fixture", parameters: { axis: "Z" },
    content_sha256: new Bun.CryptoHasher("sha256").update("original").digest("hex"),
};

test("a cancelled generation cannot replace the last validated preview", () => {
    const opened = ScreenAiEditSession.open(target, bytes("original"));
    if (!opened.ok) throw new Error(opened.error.message);
    const session = opened.value;
    try {
        const first = session.generate("Show the axis\nwith its units.");
        if (!first.ok) throw new Error(first.error.message);
        expect(first.value.scope).toBe("current_version");
        expect(first.value.input).toEqual(bytes("original"));
        expect(session.accept_preview(first.value.sequence, bytes("preview"))).toEqual({ ok: true, value: true });

        const refine = session.generate("Align the readout to the right.");
        if (!refine.ok) throw new Error(refine.error.message);
        expect(refine.value.input).toEqual(bytes("preview"));
        session.cancel_generation();
        const retry = session.retry();
        if (!retry.ok) throw new Error(retry.error.message);
        expect(retry.value.input).toEqual(refine.value.input);
        expect(retry.value.instruction).toBe(refine.value.instruction);
        expect(session.accept_preview(refine.value.sequence, bytes("stale"))).toEqual({ ok: true, value: false });
        expect(session.generation_failed(retry.value.sequence)).toEqual({ ok: true, value: true });

        const next = session.generate("Keep the first preview.");
        expect(next.ok && next.value.input).toEqual(bytes("preview"));
    } finally {
        session.close();
    }
});

test("the editor rejects a source changed since opening the menu", () => {
    const opened = ScreenAiEditSession.open(target, bytes("changed"));
    expect(opened.ok).toBe(false);
    if (!opened.ok) expect(opened.error.code).toBe("edit_conflict");
});
