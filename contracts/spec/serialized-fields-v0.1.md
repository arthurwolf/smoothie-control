# Serialized fields and defaults 0.1

The four JSON schemas define field spelling, wire types, required fields, enum values and kind-specific exclusions. They describe the default configuration; decoder limits supplied by the host remain authoritative. TypeScript records and the native header define the in-process event/effect boundary. This document defines omitted-field behavior and constraints that JSON Schema cannot express. Unknown ordinary fields fail with unknown_field, wrong types/ranges with invalid_content, and resource overages with limit_exceeded. Version mismatch is unsupported_schema_version. Required identifiers are nonempty scalar strings. Optional text may be empty where the schema permits it; null is never an omitted field.

All strings obey max_string_bytes in UTF-8; content paths additionally obey the fixed 1024-byte grammar. All arrays/maps obey max_sequence_items/max_mapping_properties unless a narrower bound is stated. Numbers are finite binary64; integer values must be exactly representable and no greater in magnitude than 9007199254740991. Geometry/property numbers default to the closed interval [-16777216,16777216]; sizes, lengths, padding, gap and nonnegative coefficients use [0,16777216]. Namespaced extensions are inert bounded JSON, never plugins or actions.

## Package and references

| Fields | Required/default and additional policy |
| --- | --- |
| schema_version, package_id, package_version, entry_screen | Required; version exact string 0.1. `package.yaml` is plain metadata read by `decode_package_metadata`; files are read by plain path. |
| files (legacy) | Removed (compiled-screens plan, 2026-11-20): no file inventory, lengths or hashes. A legacy `files` list is accepted and ignored with one warning. The `FileRecord` inventory record and manifest decoder/encoder were removed from the engine contract. |
| theme | Absent means host-selected base theme; if present, a normalized content path. Host composition applies the package theme as the base for that package. |
| required_capabilities | Defaults empty; unique nonempty strings. Enforcement belonged to the removed package coordinator. This is availability, not permission. |
| plugins | Defaults empty. IDs unique, module paths are normalized content paths. Declarations do not cause execution. |
| PluginDeclaration id, wasm_path, permissions | Required. Permissions are unique members of the documented capability registry. Empty permissions grant nothing. |
| PluginDeclaration limits | Omitted defaults empty, with host plugin limits in force. Only the ten canonical PluginLimits keys are allowed; positive safe integer values intersect host ceilings during load. |
| ActivationPlan (removed) | Removed with the package-activation coordinator (compiled-screens plan, 2026-11-20). |

Removed: classification of inventoried package YAML and byte/hash inspection belonged to the package-activation coordinator, which no longer exists. Unsupported arbitrary YAML configuration documents are still rejected rather than executed or silently ignored.

## Screens and nodes

| Fields | Required/default and additional policy |
| --- | --- |
| Screen schema_version, id, root | Required; each root is a bounded acyclic tree with unique IDs. max_nodes counts the default tree and all variants together. |
| title, theme, initial_focus | Absent means no title, base theme, no initial focus. Theme is a package path. Initial focus must name an interactive node in every possible root. |
| variants | Defaults empty. Each item requires a full root. No partial merge. priority defaults 0, signed 32-bit integer; inclusive min/max dimensions default unbounded, min <= max. shape optional rect/round, density optional exact nonnegative number. First declaration wins equal priorities. |
| state_defaults | Defaults empty; immutable initial data copied into each new screen instance. No automatic session/machine assignment. |
| on_enter, on_leave | Defaults empty; each bounded by max_actions_per_dispatch, with a shared per-dispatch chain ceiling. Lifecycle navigation recursion fails. |
| extensions | Defaults empty. Every key contains a colon and all values obey normal inert-data limits. |
| Node id, kind | Required. Kinds are container/text/image/icon/button/value/progress/toggle/number_input/text_input/list/canvas. |
| layout, style, a11y, bindings, events | Defaults empty dictionaries with the specific defaults below. Unknown properties or event names fail. |
| visible_when, enabled_when | Optional nonempty binding expressions; default true. Unknown visibility hides, unknown enablement disables with a reason. Parent disabled state propagates. |
| repeat | Optional, on a child node: `{items: "<path>", max: 1..32}`. At decode time the node is expanded into `max` copies. In copy `i`, `$item` reads as `<items>.<i>`, `$index` as `i`, a string that is exactly `$number` becomes the number `i`, and every `id` gains `_i`. A copy is visible only while `(<items>.<i>.id ?? "") != ""`. All copies count toward node budgets, so keep `max` small (shipped screens use 16). |
| children | Only container/list; defaults empty. Hidden children consume no layout/focus position. |
| text | Text/button/value/toggle only; optional scalar string, including empty text. A value node without explicit text formats its resolved scalar value; missing/null/structured values display Unknown. |
| asset | Image/icon/button only; optional pinned logical path. Missing image/icon reference or unavailable metrics uses a 32x32 fallback and diagnostic. Explicit axes can override intrinsic dimensions independently. |
| value | Optional. value nodes accept inert JSON. Toggle requires boolean; number_input requires number; text_input requires string. Missing editable values are unknown, never silently initialized from telemetry. Progress is number or null and obeys its range. |
| min, max, step | Progress/number_input use optional min/max. Progress defaults 0/1 and strictly increasing range. Numeric editing defaults -16777216/16777216 and step=1; supplied step must be >0. Commit obeys range and step relative to explicit min or zero, within relative 1e-9 tolerance; nonfinite step quotient fails. |
| max_length, placeholder | text_input only. max_length defaults max_string_bytes scalar characters and must be an integer 1..max_string_bytes. UTF-8 bytes remain separately bounded. Placeholder defaults absent. |
| secret, charset | text_input only. `secret` is a boolean (default false): hosts mask the draft and the rendered value; the draft stays bounded by max_length. `charset` is one of `text`, `ssid`, `password`, `hostname`, `number` (default absent, equivalent to `text`) and selects the key page of the host entry screen. Both are copied to RenderNode as `secret` (only when true) and `charset` (only when authored). Any other value, a non-boolean secret, or either field on another kind fails with invalid_content / unknown_field. |
| items, selected_key, window_start, window_size | list only. items defaults empty, records require unique key and text, optional inert value. selected_key defaults first available key. Window defaults 0/32; start is integer >=0, size integer >=1, both <=max_sequence_items. Runtime clamps and follows selection. |
| draw | canvas only; defaults empty, <=max_draw_primitives. Canvas itself supplies one explicit clipped interaction rectangle through its layout and stable node ID. |

Bindings may target text/value/visible/enabled/selected_key. All expressions are parsed at admission and statically subscribe to lookup paths. State roots are screen/session; machine/capabilities and the host-owned `settings`/`network`/`live` roots are read-only to bindings (`settings` is written only through the `set_setting` action or a `host_root_changed` event; `network` and `live` only by `host_root_changed`). No arbitrary property traversal, evaluation, derived assignment cycles or implicit action dispatch exists. A scoped plugin uses dedicated authorized state operations, rather than an authored state action on a guest-owned view.

## Layout and style

| Fields | Defaults/bounds |
| --- | --- |
| direction, align, justify, overflow | column, stretch, start, clip. Allowed enums are exactly those in the schema. |
| width, height, basis | auto. Fixed nonnegative logical pixels or one-field percent object in [0,100]. Root auto fills the safe bounds; child auto uses measurement/allocation. |
| grow, shrink | 0 and 1; nonnegative bounded coefficients. Shrink weight is shrink times hypothetical basis. |
| min_width, min_height; max_width, max_height | 0; omitted maxima use 16777216. Each minimum <= its maximum. |
| padding, gap | 0. Padding is one nonnegative number or all four top/right/bottom/left values. |
| wrap, outer_circle, focus_order | false, false, omitted/source order. focus_order is a bounded finite number. outer_circle opts decorative layout into the inset square outside the round safe square; interactive hit testing still requires safe bounds. |
| foreground, background, border_color | Optional nonempty color token or literal renderer color. Resolved against the final theme dictionary before frame delivery. Foreground/surface have required theme fallbacks; absent border_color remains absent. |
| border_width, radius, opacity, text_role | Optional nonnegative widths/radius; opacity defaults 1 in [0,1], disabled opacity comes from theme. text_role defaults body. |
| a11y label, description, disabled_reason | Optional nonempty strings. Label falls back to resolved text or ID; supplied disabled reason takes precedence over the generic condition reason. Interaction state separately carries unknown/error/busy/focus/press reasons. |

Draw records require kind and all geometry/color/asset/text fields shown as required in the draw schema. rect has no radius; rounded_rect requires radius; line/polyline require at least two x/y points and width; circle requires radius; arc additionally requires start_angle/end_angle in radians. Text requires text and optionally text_role (body fallback). Images require an asset path. Coordinates use logical node-local pixels; sizes/radii/widths are nonnegative. Drawing colors resolve theme tokens. There are no native pointers, scripts or implicit interaction regions in draw data.

## Actions and dialogs

| Action | Payload/default and policy |
| --- | --- |
| navigate | Required target, mode defaults push; replace allowed. Target load/validation/theme resolution precedes atomic visibility commit. |
| back | No payload. Modal/edit cancellation takes precedence; at-root fails without mutation. |
| set_state | Required scope screen/session, nonreserved key and inert value. Explicit null is valid. Revision increments only on structural change. |
| set_setting | Required `key` (dotted lowercase segments `[a-z][a-z0-9_]*`, at most 8 segments and 64 UTF-8 bytes) and exactly one of `value` (inert JSON, null valid, or `{expr}`) or `value_expr` (expression string); optional `if` guard. Normalized to `value: null` plus `value_expr` for expressions, like set_state. Writes the evaluated value at the dotted path of the host-owned `settings` root immediately (copy-on-write; a non-object intermediate is replaced by an object; whole root bounded by the shared limits), invalidates `settings` bindings and emits one `setting_write` host effect. Unknown expression skips the action with an `unknown_value` diagnostic. Never creates a machine request and needs no machine authorization. Denied (`permission_denied`) on plugin-owned views. |
| run_plugin | Required declared plugin_id and entry; payload optional inert data. Task 04 owns execution/ABI. |
| machine_request | Required typed MachineIntent only. No grant/origin field is accepted from content. Host authorization and Task 05 remain authoritative. |
| play_sound | Exactly one path asset or tone. Tone requires frequency_hz in [20,20000], duration_ms in [1,60000]. Sound assets retain package revision. |
| show_dialog | Required dialog. Optional `text_expr` evaluates in event scope when the dialog opens. A nonempty string within the configured text limit replaces the authored dialog text for this opening. The authored text is the fallback. The core assigns the owner and key, enforces unique live modal IDs and applies max_dialogs. |
| close_dialog | Required dialog_id, result optional. Missing/null means allowed cancellation; a value must match choices/input. Foreign/current-owner mismatch fails. |

Dialog id/text/choices are required; choices are nonempty bounded records with unique id and label. cancelable defaults false. Optional input requires kind text/number; text length defaults max_string_bytes and supplied integer max_length is 1..max_string_bytes. Numeric range defaults +/-16777216 with min <= max. Results are a declared choice string or {choice,value}; declared input requires a correctly typed bounded value. Cancellation, failure, timeout and owner retirement terminate the key. A result is not a permanent authorization grant.

The current screen's `job_start_delivery` and `job_cancel_delivery` state fields reflect correlated Start and Cancel request delivery. They can be absent, `pending`, `not_sent`, `acknowledged` or `uncertain`. Read the machine snapshot for the reported playback or cancellation state.

MachineIntent fields are exact kind-specific fields in the schema/canonical union: payloadless connect/disconnect/refresh_status/job_pause/job_resume/stop. job_start and job_cancel accept an optional reviewed path. job_list accepts an optional folder path and a case-sensitive filename prefix of up to 120 UTF-8 bytes. The service filters validated entries before retaining them and never sends the prefix to the controller. An absent prefix requests the entire listing. Completeness refers to the returned scope; query requires query_kind; home requires axes; jog requires axis/delta/positive feed_rate; set_output requires output_id/value/unit; job_select requires path; console_command requires text. Core validates shape/finite payload, while Task 05 validates profile units, board paths, ranges, permissions and actual transport operation support. Content cannot select a transport or smuggle host grants through an intent.

## Themes, input and host events

Themes require schema_version/id/colors/text/spacing/radii/borders/focus/states/sound; sizing/extends are optional. Colors are literal #RRGGBB or #RRGGBBAA and require background/surface/foreground/accent/error/disabled. Text requires body; every role supplies size [1,512], weight [100,900], line_height [0.5,4]. Numeric spacing/radii/borders/sizing tokens are [0,4096]. Focus supplies literal color and width [0,64]. States supplies disabled_opacity [0,1] and nonempty busy/error labels. Sound supplies enabled and volume [0,1]. Inheritance depth is max_theme_depth, cycles/missing parents fail; invalid user/package layers retain the lower valid layer with diagnostics. User overrides may partially merge token dictionaries, never permissions or actions.

InputEvent always supplies kind/source/timestamp/repeat; optional kind fields are canonical, with finite bounded coordinates/deltas, signed 32-bit pointer IDs, at most eight declared modifier strings, bounded Unicode text, and append/replace edit mode (append default). Direct focus and stable-key list selection require a visible enabled target. Scroll resolves nearest scrollable ancestor. Event timestamp must not exceed host now_ms. Repeated input is rate gated as documented in layout-and-input-v0.1.md. IME composition is separate from activation.

Core/Package event and effect unions are host-only, typed boundaries, never general guest JSON deserializers. Request keys are positive U32 pairs, clocks/generations/revisions are safe monotonic integers. Success payloads crossing into state/scene use inert-data validation. Services copy bytes/data needed beyond dispatch; native input event references remain valid during the synchronous call. Hosts supply bounded structured errors and nonthrowing native ports. Core read_content, frame assets, sound and plugin assets retain immutable package revision. Package inspection carries actual length/digest and YAML bytes; publication_result success means durable publication/readback, not an attempted write. Tick drives timeout and cancellation. Shutdown is idempotent; dispose is local ownership release after effects have drained.
