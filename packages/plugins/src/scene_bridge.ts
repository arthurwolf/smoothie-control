import { COMPONENT_REGISTRY, DEFAULT_LIMITS, type ComponentRegistry, type Result, type ScreenDefinition } from '@smoothie-control/contracts';
import { decode_screen_value, normalize_content_path } from '@smoothie-control/core';
import type { Json } from './abi/codec';
import type { Budgets } from './limits';
/**
 * Use the same semantic decoder as package screens (including library components from the registry), with tighter plugin budgets.
 * The decoder output is expanded and cannot be decoded again, while the core validates and expands plugin scenes itself, so the
 * checked authored value is what travels on.
 */
export function scene_preflight(value: Json, limits: Budgets, registry: ComponentRegistry = COMPONENT_REGISTRY): Result<ScreenDefinition> {
  const decoded = decode_screen_value(value, { ...DEFAULT_LIMITS, max_nodes: limits.scene_nodes,
    max_depth: limits.json_depth, max_document_bytes: limits.json_bytes,
    max_draw_primitives: limits.scene_nodes, max_dialogs: Math.min(8, limits.handles) }, '', { registry });
  return decoded.ok ? { ok: true, value: value as unknown as ScreenDefinition } : decoded;
}
/** Package-root paths share the core's UTF-8, separator and control-character rules. */
export function valid_asset_path(value: Json | undefined): value is string {
  return typeof value === 'string' && normalize_content_path(value).ok;
}
