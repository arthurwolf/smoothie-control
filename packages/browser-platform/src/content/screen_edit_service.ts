// External
import type { ComponentRegistry, Limits, Result, ScreenCustomization } from '@smoothie-control/contracts';
import { customize_screen_yaml, normalize_content_path } from '@smoothie-control/core';
// Ours
import { failure, success, boundary_error } from '../result';
import type { ContentFiles } from './content_files';
import { is_yaml_path } from './media_types';

interface EditConfiguration { readonly limits: Limits; readonly registry?: ComponentRegistry; }
/** The edited screen as stored: same interface folder, new bytes (`changed` false when the edit was a no-op). */
export interface SavedScreenEdit { readonly interface_id: string; readonly path: string; readonly bytes: Uint8Array; readonly changed: boolean; }

/**
 * Screen customization without revisions (plan Task 1.10, mirroring the firmware `ContentEditService`): the stored file
 * is both the base and the current document, and the edit rewrites that one `content_files` row in a single atomic
 * read-modify-write. Authored bytes outside the edited node (comments, formatting) are preserved by the core transform.
 */
export class ScreenEditService {
 constructor(private readonly content_files: ContentFiles, private readonly configuration: EditConfiguration) {}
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
