import type {GestureAction} from "./gestures.ts";
import type { JsonValue } from "./common.ts";
import type { MachineIntent } from "./machine.ts";
/** Human-readable SD installation metadata, independent of executable package admission. */
export interface InterfaceMetadata {readonly schema_version:"0.1";readonly id:string;readonly title:string;readonly description:string}
export type ContentPath = string;
export interface AssetReference { readonly interface_id: string; readonly path: ContentPath }
export interface PluginDeclaration { readonly id: string; readonly wasm_path: ContentPath; readonly permissions: readonly string[]; readonly limits: Readonly<Record<string,number>> }
/** package.yaml read as plain metadata (no file inventory or hashes); a legacy `files` list is ignored with one warning. */
export interface PackageMetadata { readonly schema_version: "0.1"; readonly package_id: string; readonly package_version: string; readonly entry_screen: ContentPath; readonly theme?: ContentPath; readonly required_capabilities: readonly string[]; readonly plugins: readonly PluginDeclaration[]; readonly warnings: readonly string[] }
export type Length = number | { readonly percent: number } | "auto";
export interface Insets { readonly top:number; readonly right:number; readonly bottom:number; readonly left:number }
export interface LayoutDefinition { readonly direction?:"row"|"column"; readonly width?:Length; readonly height?:Length; readonly basis?:Length; readonly grow?:number; readonly shrink?:number; readonly min_width?:Inset; readonly max_width?:Inset; readonly min_height?:Inset; readonly max_height?:Inset; readonly padding?:number|Insets;
 /** Wave 6 (components-v0.1 section 10): outer spacing around the node and a width / height ratio. */
 readonly margin?:number|Insets; readonly aspect_ratio?:number; readonly gap?:number; readonly align?:"start"|"center"|"end"|"stretch"; readonly justify?:"start"|"center"|"end"|"space_between"; /** Greedy child lines; distinct from node text wrap. See flex-wrap-v0.1.md. */readonly wrap?:boolean; readonly overflow?:"clip"|"scroll"; readonly outer_circle?:boolean; readonly focus_order?:number;
 /** components-v0.1 section 7: absolute positioning, paint order and overlays. */
 readonly position?:"relative"|"absolute"; readonly top?:Inset; readonly right?:Inset; readonly bottom?:Inset; readonly left?:Inset; readonly z?:number; readonly overlay?:boolean }
export type Inset = number | { readonly percent:number };
export interface NodeStyle { readonly foreground?:string; readonly background?:string; readonly border_color?:string; readonly border_width?:number; readonly radius?:number; readonly text_role?:string; readonly opacity?:number }
export interface A11y { readonly label?:string; readonly description?:string; readonly disabled_reason?:string; /** Accessibility role hint; written by component expansion from the registry (a11y.role). */readonly role?:string }
export type BindingExpression = { readonly kind:"literal"; readonly value:JsonValue } | { readonly kind:"lookup"; readonly path:readonly string[] } | { readonly kind:"unary"; readonly operator:"!"|"-"; readonly operand:BindingExpression } | { readonly kind:"ternary"; readonly condition:BindingExpression; readonly then:BindingExpression; readonly otherwise:BindingExpression } | { readonly kind:"call"; readonly name:string; readonly args:readonly BindingExpression[] } | { readonly kind:"ident"; readonly name:string } | { readonly kind:"member"; readonly object:BindingExpression; readonly name:string } | { readonly kind:"binary"; readonly operator:string; readonly left:BindingExpression; readonly right:BindingExpression } | { readonly kind:"format"; readonly formatter:"number"|"text"|"unit"; readonly value:BindingExpression; readonly precision?:number; readonly unit?:string; readonly locale?:string };
export interface DialogChoice { readonly id:string; readonly label:string }
export interface DialogDefinition { readonly id:string; readonly text:string; readonly choices:readonly DialogChoice[]; readonly cancelable:boolean; readonly input?:{readonly kind:"text"|"number";readonly max_length?:number;readonly min?:number;readonly max?:number} }
export interface Tone { readonly frequency_hz:number; readonly duration_ms:number }
/** Wave 6: every action may carry an event-time condition (`if`); a false or unknown condition skips the action without a diagnostic. `start_timer.then` lists the actions run when the timer fires. */
export type Action = ActionCondition & ActionBody;
export interface ActionCondition { readonly if?:string }
/** Entry-screen character set requested by a `text_input`. */
export type TextCharset = "text"|"ssid"|"password"|"hostname"|"number";
export type ActionBody = {readonly kind:"invoke_entry"} | {readonly kind:"gesture";readonly action:GestureAction} | {readonly kind:"start_timer";readonly key:string;readonly delay_ms:number;readonly repeat?:boolean;readonly then?:readonly Action[]} | {readonly kind:"cancel_timer";readonly key:string} | {readonly kind:"navigate";readonly target:ContentPath;readonly mode:"push"|"replace"} | {readonly kind:"back"} | {readonly kind:"set_state";readonly scope:"screen"|"session";readonly key:string;readonly value:JsonValue;readonly value_expr?:string} | {readonly kind:"set_setting";readonly key:string;readonly value:JsonValue;readonly value_expr?:string} | {readonly kind:"run_plugin";readonly plugin_id:string;readonly entry:string;readonly payload?:JsonValue} | {readonly kind:"machine_request";readonly intent:MachineIntent;readonly expressions?:Readonly<Record<string,string>>} | {readonly kind:"play_sound";readonly asset?:ContentPath;readonly tone?:Tone} | {readonly kind:"show_dialog";readonly dialog:DialogDefinition} | {readonly kind:"close_dialog";readonly dialog_id:string;readonly result?:JsonValue};
export type PrimitiveKind = "container"|"text"|"image"|"icon"|"button"|"value"|"progress"|"toggle"|"number_input"|"text_input"|"list"|"canvas"|"svg";
/** Flat, fully evaluated drawing output (what renderers receive). Angles are degrees, 0 = +x, clockwise. */
export type DrawPrimitive = {readonly kind:"rect"|"rounded_rect";readonly x:number;readonly y:number;readonly width:number;readonly height:number;readonly color:string;readonly radius?:number} | {readonly kind:"line"|"polyline";readonly points:readonly {readonly x:number;readonly y:number}[];readonly color:string;readonly width:number;readonly closed?:boolean} | {readonly kind:"circle"|"arc";readonly x:number;readonly y:number;readonly radius:number;readonly color:string;readonly start_angle?:number;readonly end_angle?:number} | {readonly kind:"ring";readonly x:number;readonly y:number;readonly radius:number;readonly thickness:number;readonly color:string;readonly start_angle?:number;readonly end_angle?:number} | {readonly kind:"ellipse";readonly x:number;readonly y:number;readonly rx:number;readonly ry:number;readonly color:string} | {readonly kind:"triangle";readonly points:readonly [{readonly x:number;readonly y:number},{readonly x:number;readonly y:number},{readonly x:number;readonly y:number}];readonly color:string} | {readonly kind:"gradient_rect";readonly x:number;readonly y:number;readonly width:number;readonly height:number;readonly from:string;readonly to:string;readonly direction:"horizontal"|"vertical"} | {readonly kind:"text";readonly x:number;readonly y:number;readonly text:string;readonly text_role?:string;readonly color:string;readonly anchor?:"start"|"middle"|"end";readonly baseline?:"top"|"middle"|"bottom"|"alphabetic"} | {readonly kind:"image";readonly x:number;readonly y:number;readonly width:number;readonly height:number;readonly asset:ContentPath};
/** Authored numeric/string draw field: a string beginning with "=" is an expression (components-v0.1 section 4). */
export type DrawNumber = number | string;
export interface DrawPoint { readonly x:DrawNumber; readonly y:DrawNumber }
export interface DrawCommon { readonly if?:boolean|number|string; readonly color?:string; readonly fill?:string; readonly stroke?:string; readonly stroke_width?:DrawNumber; readonly width?:DrawNumber; readonly opacity?:DrawNumber; readonly dash?:readonly [DrawNumber,DrawNumber]; readonly cap?:"butt"|"round"|"square"; readonly join?:"miter"|"round"|"bevel" }
export interface DrawTransform { readonly translate?:readonly [DrawNumber,DrawNumber]; readonly rotate?:DrawNumber; readonly scale?:DrawNumber|readonly [DrawNumber,DrawNumber] }
export interface DrawClip { readonly x:DrawNumber; readonly y:DrawNumber; readonly width:DrawNumber; readonly height:DrawNumber }
/** Authored draw item (what screens, templates and svg conversion produce). */
export type DrawItem = DrawCommon & (
 { readonly kind:"rect"|"rounded_rect"; readonly x:DrawNumber; readonly y:DrawNumber; readonly width:DrawNumber; readonly height:DrawNumber; readonly radius?:DrawNumber } |
 { readonly kind:"line"|"polyline"|"polygon"|"triangle"; readonly points:readonly DrawPoint[] } |
 { readonly kind:"circle"; readonly x:DrawNumber; readonly y:DrawNumber; readonly radius:DrawNumber } |
 { readonly kind:"ellipse"; readonly x:DrawNumber; readonly y:DrawNumber; readonly rx:DrawNumber; readonly ry:DrawNumber } |
 { readonly kind:"arc"; readonly x:DrawNumber; readonly y:DrawNumber; readonly radius:DrawNumber; readonly start_angle:DrawNumber; readonly end_angle:DrawNumber } |
 { readonly kind:"ring"; readonly x:DrawNumber; readonly y:DrawNumber; readonly radius:DrawNumber; readonly thickness:DrawNumber; readonly start_angle?:DrawNumber; readonly end_angle?:DrawNumber } |
 { readonly kind:"path"; readonly d:string } |
 { readonly kind:"text"; readonly x:DrawNumber; readonly y:DrawNumber; readonly text:string; readonly text_role?:string; readonly anchor?:"start"|"middle"|"end"; readonly baseline?:"top"|"middle"|"bottom"|"alphabetic" } |
 { readonly kind:"image"; readonly x:DrawNumber; readonly y:DrawNumber; readonly width:DrawNumber; readonly height:DrawNumber; readonly asset:ContentPath } |
 { readonly kind:"gradient_rect"; readonly x:DrawNumber; readonly y:DrawNumber; readonly width:DrawNumber; readonly height:DrawNumber; readonly from:string; readonly to:string; readonly direction?:"horizontal"|"vertical" } |
 { readonly kind:"group"; readonly transform?:DrawTransform; readonly clip?:DrawClip; readonly draw:readonly DrawItem[] } |
 { readonly kind:"repeat"; readonly var?:"i"|"j"|"k"; readonly count:DrawNumber; readonly items:readonly DrawItem[] }
);
/** `none` (default): current behavior, the measurement port decides; `word` and `char` break lines at word or character boundaries; `false` forces a single unbounded line. */
export type TextWrap = boolean|"none"|"word"|"char";
export interface AnimateDefinition { readonly fps:number }
export type FitMode = "meet"|"slice"|"stretch"|"none";
/** Host-derived origin of a node generated from a library component; authored content may not set it. */
export interface ComponentOrigin { readonly kind:string; readonly part:string; readonly variant?:string;
 /** Registry defaults of every part of this instance (variant already merged); shared by reference by all nodes of the instance. */
 readonly parts?:Readonly<Record<string,Omit<ThemePartStyle,"variants">>> }
export interface ListItem { readonly key:string;readonly text:string;readonly value?:JsonValue }
/** Bounded local-state reaction; commands and navigation are intentionally excluded. */
export interface ChangeTrigger {readonly id:string;readonly watch:string;readonly initial?:boolean;readonly then:readonly Action[]}
export interface NodeDefinition {
 readonly on_change?:readonly ChangeTrigger[];
 readonly id:string;readonly kind:PrimitiveKind;readonly layout?:LayoutDefinition;readonly style?:NodeStyle;readonly visible_when?:string;readonly enabled_when?:string;readonly a11y?:A11y;readonly bindings?:Readonly<Record<string,string>>;readonly events?:Readonly<Record<string,readonly Action[]>>;
 readonly children?:readonly NodeDefinition[];readonly text?:string;readonly asset?:ContentPath;readonly value?:JsonValue;readonly min?:number;readonly max?:number;readonly step?:number;readonly max_length?:number;readonly placeholder?:string;/** text_input only: mask the displayed draft. */readonly secret?:boolean;/** text_input only: key page selector for host entry screens. */readonly charset?:TextCharset;readonly items?:readonly ListItem[];readonly window_start?:number;readonly window_size?:number;readonly selected_key?:string;readonly draw?:readonly DrawItem[];readonly view_box?:readonly [number,number,number,number];readonly fit?:FitMode;readonly markup?:string;readonly label?:string;
 /** Wave 6 text layout (components-v0.1 section 10); `wrap` is distinct from `layout.wrap` (flex line wrapping). */
 readonly wrap?:TextWrap;readonly max_lines?:number;readonly overflow?:"clip"|"ellipsis";readonly text_align?:"start"|"center"|"end";
 /** Wave 6: animation frame rate request, applied to the node subtree of the screen it appears on. */
 readonly animate?:AnimateDefinition;readonly component?:ComponentOrigin;readonly extensions?:Readonly<Record<string,JsonValue>>;
}
/** A conditional root; unknown or non-boolean conditions do not match. */
export interface ScreenVariant {readonly when?:string;readonly priority?:number;readonly min_width?:number;readonly max_width?:number;readonly min_height?:number;readonly max_height?:number;readonly shape?:"rect"|"round";readonly density?:number;readonly root:NodeDefinition}
export interface ScreenDefinition {readonly on_change?:readonly ChangeTrigger[];readonly source_locations?:Readonly<Record<string,import("./common.ts").SourceLocation>>;readonly schema_version:"0.1";readonly id:string;readonly root:NodeDefinition;readonly title?:string;readonly theme?:ContentPath;readonly variants?:readonly ScreenVariant[];readonly initial_focus?:string;readonly state_defaults?:Readonly<Record<string,JsonValue>>;
 /** Wave 6: session-scope defaults, seeded only for keys the session does not hold yet. */
 readonly session_defaults?:Readonly<Record<string,JsonValue>>;readonly animate?:AnimateDefinition;readonly on_enter?:readonly Action[];readonly on_leave?:readonly Action[];readonly extensions?:Readonly<Record<string,JsonValue>>}
export interface ThemeTokens {readonly schema_version:"0.1";readonly id:string;readonly extends?:ContentPath;readonly colors:Readonly<Record<string,string>>;readonly text:Readonly<Record<string,{readonly size:number;readonly weight:number;readonly line_height:number}>>;readonly spacing:Readonly<Record<string,number>>;readonly radii:Readonly<Record<string,number>>;readonly borders:Readonly<Record<string,number>>;readonly focus:{readonly color:string;readonly width:number};readonly states:{readonly disabled_opacity:number;readonly busy_label:string;readonly error_label:string};readonly sound:{readonly enabled:boolean;readonly volume:number};readonly sizing?:Readonly<Record<string,number>>;readonly components?:Readonly<Record<string,Readonly<Record<string,ThemePartStyle>>>>;readonly ramps?:Readonly<Record<string,readonly string[]>>}
/** Theme/registry style of one component part. Colors are tokens or #rrggbb[aa]; border_width/radius are pixels or theme token names. */
export interface ThemePartStyle { readonly background?:string; readonly foreground?:string; readonly border_color?:string; readonly border_width?:number|string; readonly radius?:number|string; readonly text_role?:string; readonly opacity?:number; readonly variants?:Readonly<Record<string,Omit<ThemePartStyle,"variants">>> }
