/** Numeric ranges are validated at every untrusted boundary. */
export type U32 = number;
export type I32 = number;
export type Bytes = Uint8Array;
export type JsonValue = null | boolean | number | string | readonly JsonValue[] | { readonly [key: string]: JsonValue };
export interface ScError { readonly code: string; readonly message: string; readonly retryable: boolean; readonly path?: string; readonly source_line?: number; readonly source_column?: number; readonly details?: Readonly<Record<string, JsonValue>> }
export type Result<T> = { readonly ok: true; readonly value: T } | { readonly ok: false; readonly error: ScError };
export interface RequestKey { readonly session_id: U32; readonly request_id: U32 }
export interface Timed { readonly now_ms: number }
export type DeliveryState = "not_sent" | "partially_sent" | "sent_unacknowledged" | "acknowledged" | "outcome_unknown";
export interface Origin { readonly service: "core" | "plugin" | "platform"; readonly session_id: U32; readonly screen_instance_id?: U32; readonly node_id?: string; readonly plugin_id?: string }
export interface HostGrantRef { readonly session_id: U32; readonly token: string }
export interface Limits {
 readonly max_document_bytes: number; readonly max_depth: number; readonly max_nodes: number; readonly max_mapping_properties: number; readonly max_sequence_items: number; readonly max_string_bytes: number;
 readonly max_binding_depth: number; readonly max_binding_operations: number; readonly max_navigation_depth: number; readonly max_theme_depth: number; readonly max_pending_effects: number;
 readonly max_package_files: number; readonly max_package_bytes: number; readonly max_asset_bytes: number; readonly max_actions_per_dispatch: number; readonly max_dialogs: number; readonly max_draw_primitives: number; readonly max_dirty_regions: number; readonly request_timeout_ms: number;
 /** Component-library budgets (components-v0.1): see contracts/spec/components-v0.1.md. */
 readonly max_path_segments: number; readonly max_repeat_count: number; readonly max_group_depth: number; readonly max_expanded_nodes: number; readonly max_expansion_depth: number; readonly max_svg_bytes: number; readonly max_draw_operations: number; readonly max_flattened_points: number;
 /** Wave 6 (components-v0.1 section 10): animation rate cap in frames per second, timer table size per screen instance, and the largest accepted `max_lines`. */
 readonly max_animation_fps: number; readonly max_timers: number; readonly max_text_lines: number;
}
export const DEFAULT_LIMITS: Limits = Object.freeze({max_document_bytes:262144,max_depth:32,max_nodes:1024,max_mapping_properties:256,max_sequence_items:4096,max_string_bytes:16384,max_binding_depth:32,max_binding_operations:2048,max_navigation_depth:32,max_theme_depth:32,max_pending_effects:256,max_package_files:1048576,max_package_bytes:67108864,max_asset_bytes:8388608,max_actions_per_dispatch:64,max_dialogs:8,max_draw_primitives:4096,max_dirty_regions:64,request_timeout_ms:30000,max_path_segments:512,max_repeat_count:512,max_group_depth:8,max_expanded_nodes:512,max_expansion_depth:4,max_svg_bytes:16384,max_draw_operations:262144,max_flattened_points:2048,max_animation_fps:10,max_timers:8,max_text_lines:16});
/** Construct a successful operation without throwing. */
export function success<T>(value: T): Result<T> { return {ok:true,value}; }
/** Construct a stable non-secret error. */
export function failure<T = never>(code: string, message: string, extra: Partial<ScError> = {}): Result<T> { return {ok:false,error:{code,message,retryable:false,...extra}}; }
/** Compare correlation keys by value. */
export function same_key(a: RequestKey,b: RequestKey): boolean { return a.session_id===b.session_id && a.request_id===b.request_id; }

/** Diagnostic-only location in the original UTF-8 document; offsets are zero-based. */
export interface SourceLocation {readonly path:string;readonly byte_offset:number;readonly source_line:number;readonly source_column:number;readonly end_byte_offset?:number;readonly end_line?:number;readonly end_column?:number}
