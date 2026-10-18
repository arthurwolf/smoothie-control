import type { AssetReference, DrawPrimitive, Insets, ListItem, NodeStyle, PrimitiveKind, TextCharset, ThemeTokens } from "./content.ts";
import type { JsonValue } from "./common.ts";
export interface Rect {readonly x:number;readonly y:number;readonly width:number;readonly height:number}
/** How content is placed on round displays: the inscribed safe square, float-style fractal corner exclusions (depth 1-4), or exact circle chords. Round viewports that omit it use `chord`. */
export type RoundLayout = {readonly kind:"safe_square"} | {readonly kind:"fractal";readonly depth:1|2|3|4} | {readonly kind:"chord"};
export interface Viewport {readonly round_layout?:RoundLayout;readonly width:number;readonly height:number;readonly scale:number;readonly shape:"rect"|"round";readonly safe_insets:Insets;readonly density:number;readonly orientation:"portrait"|"landscape"}
export interface RenderNode {readonly id:string;readonly kind:PrimitiveKind;readonly bounds:Rect;readonly clip:Rect;readonly style:NodeStyle;readonly text?:string;readonly value?:JsonValue;readonly asset?:AssetReference;readonly draw?:readonly DrawPrimitive[];readonly interaction:{readonly enabled:boolean;readonly focused:boolean;readonly pressed:boolean;readonly busy:boolean;readonly unknown:boolean;readonly disabled_reason?:string;readonly error_reason?:string};readonly a11y:{readonly label:string;readonly description?:string;readonly role?:string};readonly list_keys?:readonly string[];readonly list_items?:readonly ListItem[];readonly selected_key?:string;readonly min?:number;readonly max?:number;readonly step?:number;readonly max_length?:number;readonly placeholder?:string;readonly secret?:boolean;readonly charset?:TextCharset;
 /** controls-and-indicators-v0.1 section 1: engine-generated key hint / scroll indicator canvas (id starts with `~`); never focusable, skipped by screen readers. */
 readonly decoration?:true;
 /** controls-and-indicators-v0.1 section 2.1: px kept free at the right of a focusable button/toggle while a control scheme is active, so a key hint never covers the label; hosts paint text and icon inside the remaining width. Absent = 0. */
 readonly content_inset_right?:number;
 /** components-v0.1: true for svg nodes that declare events (canvas and the control kinds are always interactive). */
 readonly interactive?:boolean;
 /** Wave 6 text presentation for renderers; absent fields mean the legacy defaults. */
 readonly text_wrap?:"none"|"word"|"char";readonly text_max_lines?:number;readonly text_overflow?:"clip"|"ellipsis";readonly text_align?:"start"|"center"|"end"}
export interface RenderFrame {readonly revision:number;readonly viewport:Viewport;readonly nodes:readonly RenderNode[];readonly dirty_regions:readonly Rect[];readonly focus_id?:string;readonly screen_instance_id?:number;readonly plugin_session_id?:number;readonly scene_revision?:number;readonly theme_tokens?:ThemeTokens}
/** Wave 6: `wrap` is absent for the legacy behavior; `max_lines` asks the port to stop after that many lines; `\n` in `text` is a hard line break. */
export interface TextMeasureRequest {readonly text:string;readonly text_role:string;readonly max_width:number;readonly theme_id:string;readonly generation:number;readonly wrap?:"none"|"word"|"char";readonly max_lines?:number}
export interface TextMetrics {readonly width:number;readonly height:number;readonly baseline:number;/** Optional: lines laid out and one line height, used by the core to enforce `max_lines` on ports that ignore the request field. */readonly lines?:number;readonly line_height?:number}
export interface AssetMetrics {readonly width:number;readonly height:number}
