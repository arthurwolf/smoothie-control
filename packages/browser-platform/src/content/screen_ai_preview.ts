// External
import type { Bytes, ComponentRegistry, MachineSnapshot, RenderFrame, Result, RuntimeConfig } from '@smoothie-control/contracts';
import { compile_screen_edit_preview, render_screen_edit_preview } from '@smoothie-control/core';
// Ours
import { failure, success } from '../result';
import type { ContentFileWrite } from './content_files';

export type RenderReviewVariant = (arguments_: Readonly<Record<string, string>>) =>
    Result<{ frame: RenderFrame; baseline_frame: RenderFrame }>;

interface PreviewEnvironment {
    readonly config: Pick<RuntimeConfig, 'viewport' | 'limits' | 'theme' | 'measurement_port' | 'controls'>;
    readonly registry: ComponentRegistry;
    readonly registry_sha256: Bytes;
    readonly machine?: MachineSnapshot;
    /** Reads only existing local data. The preview never populates the read-through file cache. */
    readonly read_local: (path: string) => Promise<Result<Bytes>>;
}

/** Compile one isolated preview and retain the exact dependency snapshots consumed by the compiler. */
export async function build_screen_ai_preview(request: {
    readonly path: string;
    readonly original: Bytes;
    readonly candidate: Bytes;
    readonly arguments: Readonly<Record<string, string>>;
    readonly render_baseline?: boolean;
    readonly preserve_visual_interaction?: boolean;
    readonly environment: PreviewEnvironment;
}): Promise<Result<{ frame: RenderFrame; baseline_frame?: RenderFrame; dependencies: readonly ContentFileWrite[]; render_variant?: RenderReviewVariant }>> {
    const { environment, path, original, candidate } = request;
    const { config, registry, registry_sha256, machine } = environment;
    const prefix = 'interface/';
    const source_path = path.startsWith('shared/') ? path : prefix + path;
    const snapshots = new Map<string, ContentFileWrite>();
    const files: Record<string, Bytes> = Object.create(null);
    let bytes_read = 0;

    /** Map compiler paths back to the interface root and retain the bytes used for admission. */
    async function capture(compiler_path: string): Promise<Result<void>> {
        if (snapshots.size >= config.limits.max_package_files)
            return failure('edit_dependency', 'The preview has too many dependencies.', false);
        if (!compiler_path.startsWith(prefix) && !compiler_path.startsWith('shared/'))
            return failure('edit_dependency', 'The preview dependency is outside the interface.', false);
        const local_path = compiler_path.startsWith(prefix) ? compiler_path.slice(prefix.length) : compiler_path;
        const read = await environment.read_local(local_path);
        if (!read.ok) return read;
        bytes_read += read.value.byteLength;
        if (bytes_read > config.limits.max_package_bytes || read.value.byteLength > config.limits.max_document_bytes)
            return failure('byte_limit', 'Preview dependencies exceed the content limits.', false);
        const bytes = read.value.slice();
        files[compiler_path] = bytes;
        snapshots.set(compiler_path, { path: local_path, bytes });
        return success(undefined);
    }

    if (source_path.startsWith(prefix)) {
        const metadata = await capture(prefix + 'package.yaml');
        if (!metadata.ok) return metadata;
    }

    let frame: RenderFrame | undefined;
    let candidate_pack: Bytes | undefined;
    const render = (pack: Bytes, arguments_: Readonly<Record<string, string>>) =>
        render_screen_edit_preview({
            pack, arguments: arguments_, config, ...(machine ? { machine } : {}),
            preserve_visual_interaction: request.preserve_visual_interaction,
        });
    for (let count = 0; count <= config.limits.max_package_files + 1; count++) {
        const compiled = compile_screen_edit_preview({
            path: source_path, original, candidate: frame ? original : candidate, dependencies: files, viewport: config.viewport,
            limits: config.limits, registry, registry_sha256,
        });
        if (compiled.ok) {
            const result = render(compiled.value, request.arguments);
            if (!result.ok) return result;
            if (frame && candidate_pack) {
                const preview_pack = candidate_pack;
                const baseline_pack = compiled.value;
                const render_variant: RenderReviewVariant = arguments_ => {
                    const preview = render(preview_pack, arguments_);
                    if (!preview.ok) return preview;
                    const baseline = render(baseline_pack, arguments_);
                    if (!baseline.ok) return baseline;
                    return success({ frame: preview.value, baseline_frame: baseline.value });
                };
                return success({ frame, baseline_frame: result.value, dependencies: [...snapshots.values()], render_variant });
            }
            if (!request.render_baseline) return success({ frame: result.value, dependencies: [...snapshots.values()] });
            frame = result.value;
            candidate_pack = compiled.value;
            continue;
        }
        const missing = compiled.error.path;
        if (compiled.error.code !== 'dependency_missing' || !missing || snapshots.has(missing)) return compiled;
        const dependency = await capture(missing);
        if (!dependency.ok) return dependency;
    }
    return failure('edit_dependency', 'The preview has too many dependencies.', false);
}
