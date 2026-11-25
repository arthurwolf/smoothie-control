import type { Bytes, RenderFrame, Result } from '@smoothie-control/contracts';
import { ScreenAiEditSession, type ScreenAiEditAttempt, type ScreenAiEditScope, type ScreenAiEditTarget } from '@smoothie-control/core';
import { boundary_error, failure, success } from '../result';
import type { ContentFileWrite } from './content_files';
import type { CapturedAiScreenEdit } from './screen_edit_service';
import type { RenderReviewVariant } from './screen_ai_preview';

interface AdmittedPreview {
    readonly frame: RenderFrame;
    readonly baseline_frame?: RenderFrame;
    readonly render_variant?: RenderReviewVariant;
    readonly dependencies: readonly ContentFileWrite[];
}

export interface ApprovedScreenEdit {
    readonly original: Bytes;
    readonly candidate: Bytes;
    readonly scope: ScreenAiEditScope;
    readonly dependencies: readonly ContentFileWrite[];
}

interface ScreenAiEditPorts {
    readonly is_current: (target: ScreenAiEditTarget) => boolean;
    readonly generate: (target: ScreenAiEditTarget, attempt: ScreenAiEditAttempt, signal: AbortSignal) => Promise<Result<Bytes>>;
    readonly preview: (original: Bytes, candidate: Bytes, scope: ScreenAiEditScope) => Promise<Result<AdmittedPreview>>;
    readonly publish: (target: ScreenAiEditTarget, edit: ApprovedScreenEdit) => Promise<Result<string>>;
    readonly saved?: (target: ScreenAiEditTarget) => void;
}

/** Coordinates one editor without routing generated content through the live runtime. */
export class ScreenAiEditController {
    private active?: AbortController;
    private approved?: ApprovedScreenEdit;
    private baseline_frame?: RenderFrame;
    private render_variant?: RenderReviewVariant;
    private committing = false;
    private closed = false;
    private started = false;
    private constructor(
        private readonly target: ScreenAiEditTarget,
        private readonly displayed: Bytes,
        private original: Bytes,
        private session: ScreenAiEditSession,
        private readonly ports: ScreenAiEditPorts,
        private readonly base?: { readonly bytes: Bytes; readonly sha256: string },
    ) {}

    /** Creates an editor for the captured source revision. */
    static open(target: ScreenAiEditTarget, original: Bytes, ports: ScreenAiEditPorts): Result<ScreenAiEditController> {
        if (!ports.is_current(target)) return failure('edit_stale', 'The original screen is no longer active.');
        const session = ScreenAiEditSession.open(target, original);
        const source = original.slice();
        return session.ok ? success(new ScreenAiEditController(target, source, source, session.value, ports)) : session;
    }

    /** Bind the same editor to a persistent destination and both scope baselines. */
    static open_captured(target: ScreenAiEditTarget, captured: CapturedAiScreenEdit,
                         ports: Omit<ScreenAiEditPorts, 'publish'>): Result<ScreenAiEditController> {
        if (!ports.is_current(target)) return failure('edit_stale', 'The original screen is no longer active.');
        const source = captured.effective.slice();
        const session = ScreenAiEditSession.open(target, source);
        return session.ok ? success(new ScreenAiEditController(target, source, source, session.value,
            { ...ports, publish: (_target, edit) => captured.publish(edit) },
            { bytes: captured.base.slice(), sha256: captured.base_sha256 })) : session;
    }

    /** Selects the destination scope before submitting the first request. */
    select_scope(scope: ScreenAiEditScope): Result<null> {
        if (this.closed || !this.ports.is_current(this.target)) return failure('edit_stale', 'The original screen is no longer active.');
        if (this.started || !this.base) return this.session.select_scope(scope);
        const use_base = scope === 'all_versions';
        const original = use_base ? this.base.bytes : this.displayed;
        const revision = use_base ? this.base.sha256 : this.target.content_sha256;
        if (original === this.original) return this.session.select_scope(scope);
        const replacement = ScreenAiEditSession.open({ ...this.target, content_sha256: revision }, original);
        if (!replacement.ok) return replacement;
        const selected = replacement.value.select_scope(scope);
        if (!selected.ok) {
            replacement.value.close();
            return selected;
        }
        this.session.close();
        this.original = original;
        this.session = replacement.value;
        return selected;
    }

    /** Asks for a preview from the current validated candidate or the original source. */
    generate(instruction: string): Promise<Result<RenderFrame>> {
        return this.run(() => this.session.generate(instruction));
    }

    /** Resends the preceding request from the same input source. */
    retry(): Promise<Result<RenderFrame>> { return this.run(() => this.session.retry()); }

    /** Return detached source snapshots for a read-only review. */
    review_sources(): { original: Bytes; candidate: Bytes } | undefined {
        return this.approved && { original: this.approved.original.slice(), candidate: this.approved.candidate.slice() };
    }

    /** A preview can be valid even when it contains the original source. */
    has_changes(): boolean {
        if (!this.approved) return false;
        const { original, candidate } = this.approved;
        return original.length !== candidate.length || candidate.some((byte, index) => byte !== original[index]);
    }

    /** Returns an isolated baseline when the selected scope differs from the live view. */
    review_baseline(): RenderFrame | undefined { return this.baseline_frame; }

    /** Compare another parameter tuple without changing the captured publication target. */
    review_variant(arguments_: Readonly<Record<string, string>>): ReturnType<RenderReviewVariant> {
        if (this.closed || !this.ports.is_current(this.target))
            return failure('edit_stale', 'The original screen is no longer active.');
        return this.approved?.scope === 'all_versions' && this.render_variant
            ? this.render_variant(arguments_)
            : failure('edit_scope', 'Other versions are available only for a shared edit.');
    }

    /** Publish exactly the approved bytes and dependency snapshots. A conflict keeps the preview available. */
    async apply(): Promise<Result<string>> {
        if (this.closed || !this.ports.is_current(this.target)) return failure('edit_stale', 'The original screen is no longer active.');
        if (this.committing || this.active) return failure('edit_busy', 'Wait for the current edit operation to finish.');
        const approved = this.approved;
        if (!approved) return failure('edit_preview_required', 'Generate a valid preview before applying changes.');
        if (!this.has_changes()) return failure('edit_unchanged', 'The preview contains no changes to save.');
        this.committing = true;
        try {
            const saved = await this.ports.publish(this.target, {
                ...approved, original: approved.original.slice(), candidate: approved.candidate.slice(),
                dependencies: approved.dependencies.map(file => ({ path: file.path, bytes: file.bytes.slice() })),
            });
            if (saved.ok) {
                this.close();
                this.ports.saved?.(this.target);
            }
            return saved;
        } catch (error) {
            return { ok: false, error: boundary_error(error, 'Apply screen edit') };
        } finally {
            this.committing = false;
        }
    }

    /** Cancels the transport and invalidates its result in the shared session. */
    cancel(): void {
        this.active?.abort();
        this.active = undefined;
        if (!this.closed) this.session.cancel_generation();
    }

    /** Discards all in-memory edit state. */
    close(): void {
        if (this.closed) return;
        this.cancel();
        this.closed = true;
        this.approved = undefined;
        this.baseline_frame = undefined;
        this.session.close();
    }

    /** Validates and renders generation output before advancing the current candidate. */
    private async run(begin: () => Result<ScreenAiEditAttempt>): Promise<Result<RenderFrame>> {
        if (this.closed || !this.ports.is_current(this.target)) return failure('edit_stale', 'The original screen is no longer active.');
        if (this.committing) return failure('edit_busy', 'Wait for the current save to finish.');
        const attempt = begin();
        if (!attempt.ok) return attempt;
        this.started = true;
        const controller = new AbortController();
        this.active = controller;
        const still_current = () => !controller.signal.aborted && this.ports.is_current(this.target);
        try {
            const candidate = await this.ports.generate(this.target, attempt.value, controller.signal);
            if (!still_current()) return failure('edit_stale', 'The generation attempt was retired.');
            if (!candidate.ok) return candidate;
            const bytes = candidate.value.slice();
            const preview = await this.ports.preview(this.original.slice(), bytes.slice(), attempt.value.scope);
            if (!still_current()) return failure('edit_stale', 'The preview attempt was retired.');
            if (!preview.ok) return preview;
            const accepted = this.session.accept_preview(attempt.value.sequence, bytes);
            if (!accepted.ok || !accepted.value) return failure('edit_stale', 'The preview attempt was retired.');
            this.approved = {
                original: this.original, candidate: bytes, scope: attempt.value.scope,
                dependencies: preview.value.dependencies.map(file => ({ path: file.path, bytes: file.bytes.slice() })),
            };
            this.baseline_frame = preview.value.baseline_frame;
            this.render_variant = preview.value.render_variant;
            return success(preview.value.frame);
        } catch (error) {
            return { ok: false, error: boundary_error(error, 'Generate screen preview') };
        } finally {
            if (this.active === controller) {
                this.active = undefined;
                this.session.generation_failed(attempt.value.sequence);
            }
        }
    }
}
