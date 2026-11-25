// External
import type { ComponentRegistry, Limits, Result, ScreenCustomization } from '@smoothie-control/contracts';
import { customize_screen_yaml, identify_screen_parameters, normalize_content_path, type ScreenAiEditScope, type ScreenAiEditTarget } from '@smoothie-control/core';
// Ours
import { failure, success, boundary_error } from '../result';
import type { ContentFiles } from './content_files';
import type { ApprovedScreenEdit } from './screen_ai_edit_controller';
import { is_yaml_path } from './media_types';

interface EditConfiguration { readonly limits: Limits; readonly registry?: ComponentRegistry; }
/** The edited screen as stored: same interface folder, new bytes (`changed` false when the edit was a no-op). */
export interface SavedScreenEdit { readonly interface_id: string; readonly path: string; readonly bytes: Uint8Array; readonly changed: boolean; }

/** An optimistic edit destination bound to the originating screen and its stored source. */
export interface CapturedAiScreenEdit {
 readonly base: Uint8Array;
 readonly base_sha256: string;
 readonly effective: Uint8Array;
 readonly stale_override: boolean;
 readonly saved_override_count: number;
 publish(edit: ApprovedScreenEdit): Promise<Result<string>>;
 undo(scope: ScreenAiEditScope, edit_id: string): Promise<Result<void>>;
}

/**
 * Screen customization without revisions (plan Task 1.10, mirroring the firmware `ContentEditService`): the stored file
 * is both the base and the current document, and the edit rewrites that one `content_files` row in a single atomic
 * read-modify-write. Authored bytes outside the edited node (comments, formatting) are preserved by the core transform.
 */
export class ScreenEditService {
 constructor(private readonly content_files: ContentFiles, private readonly configuration: EditConfiguration) {}
 /** Capture a persistent edit destination without triggering a network read-through write. */
 async capture_ai_edit(target: ScreenAiEditTarget): Promise<Result<CapturedAiScreenEdit>> {
  const storage = this.content_files;
  if (storage.storage_mode !== 'persistent') return failure('edit_not_durable', 'AI screen editing requires persistent content storage.', false);
  const { interface_id } = target;
  const normalized = normalize_content_path(target.path); if (!normalized.ok) return normalized;
  const path = normalized.value;
  if (!is_yaml_path(path) || path === 'package.yaml' || path === 'interface.yaml')
   return failure('edit_unavailable', 'The selected screen has no editable YAML source.', false);
  try {
   const stored = await storage.database.content_files.get([interface_id, path]);
   if (!stored || stored.bytes.byteLength > this.configuration.limits.max_document_bytes)
    return failure('edit_unavailable', 'The selected screen source is unavailable or too large.', false);
   const source = { path, bytes: stored.bytes.slice() };
   const arguments_: Record<string,string> = Object.create(null);
   for (const [name, value] of Object.entries(target.parameters)) {
    if (typeof value !== 'string') return failure('edit_scope', 'The screen has an unsupported argument type.', false);
    arguments_[name] = value;
   }
   const identity = Object.keys(arguments_).length ? identify_screen_parameters({
    source: source.bytes, path, arguments: arguments_, limits: this.configuration.limits,
    ...(this.configuration.registry ? { registry: this.configuration.registry } : {}),
   }) : undefined;
   if (identity && !identity.ok) return identity;
   const tuple = identity?.value;
   const override = tuple ? await storage.resolve_screen_override({ interface_id, source, identity: tuple }) : undefined;
   if (override && !override.ok) return override;
   const current = override?.value;
   const effective = current?.state === 'active' ? current.bytes : source.bytes;
   const sha256 = await source_digest(effective);
   if (sha256 !== target.content_sha256) return failure('edit_conflict', 'The displayed screen changed before the editor opened.');
   const saved_override_count = tuple
    ? await storage.database.screen_overrides.where('[interface_id+path]').equals([interface_id, path]).count()
    : 0;
   return success<CapturedAiScreenEdit>({
    base: source.bytes.slice(),
    base_sha256: current?.state === 'active' ? await source_digest(source.bytes) : sha256,
    effective: effective.slice(),
    stale_override: current?.state === 'stale', saved_override_count,
    async publish(edit) {
     const scoped = edit.scope === 'current_version';
     if (scoped && !tuple) return failure('edit_scope', 'The screen has no parameter versions.', false);
     const original = scoped ? effective : source.bytes;
     if (edit.original.length !== original.length || !edit.original.every((byte, index) => original[index] === byte))
      return failure('edit_conflict', 'The reviewed source does not match the requested edit scope.');
     return storage.publish_screen_edit({
      interface_id, source, candidate: edit.candidate, dependencies: edit.dependencies,
      ...(scoped && tuple ? { override: { identity: tuple, ...(current && current.state !== 'absent' ? { expected_edit_id: current.edit_id } : {}) } } : {}),
     });
    },
    async undo(scope, edit_id) {
     if (scope === 'all_versions') return storage.undo_screen_edit({ interface_id, path, edit_id });
     if (!tuple) return failure('edit_scope', 'The screen has no parameter versions.', false);
     return storage.undo_screen_override({ interface_id, path, edit_id, identity: tuple });
    },
   });
  } catch (error) { return { ok: false, error: boundary_error(error, 'Capture screen edit destination') }; }
 }
 /** Load effective screen bytes for ordinary navigation, reporting a stale override separately. */
 async read_screen(request: { interface_id: string; path: string; max_bytes: number; arguments: Readonly<Record<string,string>>; signal: AbortSignal }): Promise<Result<{ bytes: Uint8Array; stale_override: boolean }>> {
  const { interface_id, path, signal } = request;
  const base = await this.content_files.read(interface_id, path, request.max_bytes, signal);
  if (!base.ok) return base;
  const base_source = success({ bytes: base.value, stale_override: false });
  if (this.content_files.storage_mode !== 'persistent') return base_source;
  try {
   const count = await this.content_files.database.screen_overrides.where('[interface_id+path]').equals([interface_id, path]).count();
   if (signal.aborted) return failure('cancelled', 'Screen read cancelled.');
   if (count === 0) return base_source;
   const identity = identify_screen_parameters({
    source: base.value, path, arguments: request.arguments, limits: this.configuration.limits,
    ...(this.configuration.registry ? { registry: this.configuration.registry } : {}),
   });
   if (!identity.ok) return identity;
   const override = await this.content_files.resolve_screen_override({ interface_id, source: { path, bytes: base.value }, identity: identity.value });
   if (signal.aborted) return failure('cancelled', 'Screen read cancelled.');
   if (!override.ok) return override;
   if (override.value.state === 'active') {
    if (override.value.bytes.byteLength > request.max_bytes) return failure('byte_limit', 'Saved screen override exceeds the current read limit.', false);
    return success({ bytes: override.value.bytes, stale_override: false });
   }
   return success({ bytes: base.value, stale_override: override.value.state === 'stale' });
  } catch (error) { return { ok: false, error: boundary_error(error, 'Load effective screen content') }; }
 }
 async apply(request: { interface_id: string; path: string; customization: ScreenCustomization }): Promise<Result<SavedScreenEdit>> {
  if (this.content_files.storage_mode !== 'persistent') return failure('edit_not_durable', 'Screen customization requires persistent content storage.', false);
  const path = normalize_content_path(request.path); if (!path.ok) return path;
  if (path.value === 'package.yaml' || path.value === 'interface.yaml') return failure('edit_invalid', 'Customize a screen rather than the interface metadata.', false);
  if (!is_yaml_path(path.value)) return failure('edit_unavailable', 'The selected screen is not an editable YAML file.', false);
  try {
   const updated = await this.content_files.update(request.interface_id, path.value, current => {
    const transformed = customize_screen_yaml({ base: current, current, customization: request.customization, limits: this.configuration.limits, ...(this.configuration.registry ? { registry: this.configuration.registry } : {}) });
    if (!transformed.ok) return transformed;
    return success(transformed.value.changed ? transformed.value.bytes : undefined);
   });
   if (!updated.ok) return updated;
   return success({ interface_id: request.interface_id, path: path.value, bytes: updated.value.bytes, changed: updated.value.changed });
  } catch (error) { return { ok: false, error: boundary_error(error, 'Customize stored screen content') }; }
 }
}

/** Hash the stored plaintext bytes with the same digest as the shared engine. */
async function source_digest(bytes: Uint8Array): Promise<string> {
 const digest = await crypto.subtle.digest('SHA-256', Uint8Array.from(bytes));
 return Array.from(new Uint8Array(digest), byte => byte.toString(16).padStart(2, '0')).join('');
}
