# Component library gaps: Wave 6 disposition

Source reports: the six gap files written while authoring the 140 library components (input, layout-display, navdata, machine-a,
machine-b, machine-c batches). Each gap is **FIXED** (with the place where it is specified and tested) or **DEFERRED** (with the
reason). "Section 10.x" refers to `contracts/spec/components-v0.1.md`. Tests are in `packages/core/src/test/` (076 to 079),
`packages/machine/src/test/060-wave6-unit.test.ts` and `packages/plugins/src/test/036-wave6-intents-unit.test.ts`. Component YAML was
not edited in Wave 6; "can drop workaround" means the component may be simplified later.

Status words: FIXED = the language/runtime now supports it; PARTLY = main case fixed, remainder deferred; DEFERRED = not done.

## Input batch (gaps-input.md)

| # | Gap | Status | Where / reason |
| --- | --- | --- | --- |
| 1 | Registry YAML linter rejected `: !(` inside a double-quoted expression | FIXED | `contracts/components/lib/yaml_io.ts` `lint_restricted_yaml` ignores quoted scalars; test in 076 |
| 2 | `density` reserved, no documented enum | DEFERRED | Needs a registry vocabulary decision (common prop with value table); `spacing` workaround is fine |
| 3 | String props become JSON literals inside expressions (`'{{label}}'` fails) | DEFERRED | By design (typed substitution); documented in `contracts/components/README.md` ("Pitfalls kept") |
| 4 | No row-reverse direction | DEFERRED | Layout feature (`row_reverse`) not requested for Wave 6; use `if:` duplicated children |
| 5 | Every canvas is focusable/hit-testable even without events | DEFERRED | Changes focus order for existing screens; needs an `interactive: false` decision. Workaround `enabled_when: "false"` stays |
| 6 | Selected state cannot restyle a part at runtime | DEFERRED | Parts resolve at decode time by design; layered `visible` containers remain the pattern |
| 7 | No conditional actions / conditional `{emit}` | FIXED | Action `if` (10.5) and `{emit: name, if: ...}` (10.9) |
| 8 | No timer, clock or hold duration | FIXED | `time.ms`, `start_timer`/`cancel_timer`, `animate` (10.1). Hold = store `time.ms` at press, compare at release or `start_timer` + `cancel_timer` |
| 9 | Tap runs press, release and activate; one `activate` cannot tell mouse from encoder | DEFERRED | Input-routing semantics; unchanged |
| 10 | `text_input` has no mask mode | DEFERRED | New node field, renderer work (browser, firmware); not language-only |
| 11 | `{{id}}` inside an expression is a string literal, cannot build a state key | DEFERRED | Same as 3; `state key: draft_{{id}}.entry` stays the pattern |
| 12 | Text input drafts reach state only on Enter | DEFERRED | `text_input` runtime semantics |
| 13 | No multiline or wrapping text | FIXED | `wrap`, `max_lines`, `overflow`, `\n`, `text_align` (10.2); `textarea` can wrap |
| 14 | Overlays cannot anchor to the trigger's box | DEFERRED | Layout feature (anchor positioning) |
| 15 | No per-item actions in `for:` lists | PARTLY | Conditional actions plus `per_item` state plus `{{x.index}}` flags (10.8, 10.9) allow per-item branching; the shared event name remains |
| 16 | No substring, search or split function | FIXED | `substr`, `split`, `contains`, `join`, `lower`, `upper` (10.4) |
| 17 | `at()` out of range makes the expression unknown (keyboard backspace limit) | FIXED | Lazy `??` (`at(...) ?? ''`) and `substr` (10.4) remove the length limit |
| 18 | No readonly state for canvas widgets | DEFERRED | Node-level feature; `enabled_when` dimming remains |
| 19 | No multi-select for listbox | PARTLY | `per_item` state (10.8) allows one flag per row; component redesign needed, not a language change |
| 20 | Keyboard expands to about 51 nodes; budget pressure | PARTLY | Count loops and `{{= }}` shrink templates; per-screen budget report names the contributors (10.10). The 512-node limit is unchanged |
| 21 | No plus or magnifier icon | DEFERRED | Asset set, not language |
| 22 | Color functions only in draw scope | FIXED | `color alpha mix_color ramp token` in every scope (10.4) |
| 23 | `a ?? b ?? c` does not skip unknown lookups | FIXED | Lazy right-associative `??` (10.4); fixtures `binding-w6-coalesce-*` |
| 24 | Registry limits 8 states / 24 parts | FIXED | 16 states / 48 parts (10.10) |
| 25 | A disabled flag turning true does not reset component state | FIXED | Explicit state-only `on_change` can clear confirmation state when prerequisites disappear; no implicit reset. See `change-triggers-v0.1.md`, disarming example and shared trigger/component/lifecycle traces (tests 087–091). |

## Layout and display batch (gaps-layout-display.md)

| # | Gap | Status | Where / reason |
| --- | --- | --- | --- |
| 1 | No timer or auto-dismiss | FIXED | `start_timer` with `then: [set_state ...]` (10.1); toast/snackbar |
| 2 | No clock in expressions (skeleton shimmer, LED blink) | FIXED | `time.ms/.s/.frame` and `animate: {fps}` (10.1) |
| 3 | `screen.schema.json` stale (position/z/overlay) | FIXED | Wave 4 added layout position/z/overlay; Wave 6 added margin, aspect_ratio, percent min/max, bindings, wrap fields, animate, `if`, timers, new intents, `session_defaults` |
| 4 | `max_width`/`max_height` reject `{percent}` | FIXED | Percent min/max (10.3) |
| 5 | Layout sizes not bindable (splitter) | FIXED | `bindings.grow|shrink|basis|width|height|min_*|max_*|gap` (10.5); test 079 |
| 6 | Author-supplied `state_key` suppresses the state default | FIXED | Registry default seeds even a named key (10.8); test 076 |
| 7 | Selected-item highlight needs runtime nodes | PARTLY | `per_item` state (10.8) removes the per-item key workaround; parts still resolve at decode time |
| 8 | `a11y.label_from` cannot name a bindable prop | DEFERRED | Registry vocabulary; `label_required: true` remains |
| 9 | `build.ts --check` does not run examples through decoder/renderer | DEFERRED | Tooling beyond Wave 6 scope; test 080 covers it |
| 10 | Theme token `scrim` is opaque in the light theme | DEFERRED | Theme data owned by the themes agent |
| 11 | No text wrapping or ellipsis | FIXED | 10.2 (renderers must implement; see 10.13) |
| 12 | A button cannot have children, containers are not tappable | DEFERRED | Node model change (hit-testable container); pill = container + transparent button remains |
| 13 | Unset template item fields render `null` | PARTLY | `({{x}}) ?? default` is reliable now (lazy `??`, 10.4); decoder still emits null for unset item fields |
| 14 | `basis: 0` with `grow: 0` collapses to height 0 | FIXED | Treated as `basis: auto` (10.3); test 079 |
| 15 | Scroll container squeezes children | FIXED | Scroll default `shrink` 0 on the scroll axis (10.3); test 079 |
| 16 | Session values not seeded by `state_defaults` | FIXED | `session_defaults` (10.6); library `scope: session` defaults flow into it |
| 17 | No arithmetic in template placeholders | FIXED | `{{= expr}}` (10.7) |
| 18 | `dash` expands to many line primitives | DEFERRED | Draw vocabulary/renderer cost; not language |
| 19 | YAML scalars like `1.1.5` fail in the restricted reader | DEFERRED | Intentional strictness of the restricted reader (`packages/core/src/content/yaml_reader.ts`); authors quote them |
| 20 | Test harness text measurement is crude | PARTLY | Test 079 supplies a wrapping measurement port; the shared `Driver` port in `runtime_helpers.ts` is unchanged to keep older tests stable |

## Navigation and data batch (gaps-navdata.md)

| # | Gap | Status | Where / reason |
| --- | --- | --- | --- |
| 1 | Named state key suppresses the registry default | FIXED | 10.8; test 076 |
| 2 | No list length or "last item" flag in `for` | FIXED | `{{x.index}} {{x.first}} {{x.last}} {{x.count}}` (10.9) |
| 3 | Draw has no `for`, no sum/reduce (pie/donut) | PARTLY | `sum min_of max_of avg` (10.4) and counted loops for nodes; draw items still have only `repeat` with `i j k` |
| 4 | `part:<name>` inside expression strings not counted as used | DEFERRED | Registry validator rule; workaround stays |
| 5 | `repeat` variables restricted to i/j/k; `part_duplicate` across loops | DEFERRED | Draw/validator rule |
| 6 | Draw text `anchor` and `baseline` static; text node has no alignment | PARTLY | Node-level `text_align` (10.2); canvas text anchor unchanged |
| 7 | Enum value-table fields cannot be objects | DEFERRED | Registry schema design |
| 8 | `slots` reserved; `list<any>` invalid | DEFERRED | By design |
| 9 | No per-item state (tree_view/accordion bitmask) | FIXED | `state.<name>.per_item` (10.8) |
| 10 | Quoted placeholders in expressions; computed state keys in `set_state` | DEFERRED | Same as input 3 and 11 |
| 11 | Layout heights not computable in templates | PARTLY | `{{= }}` arithmetic (10.7), `aspect_ratio` and percent bounds (10.3); content-height from row counts still needs a size table |
| 12 | Selected state cannot restyle a part at runtime | DEFERRED | Same as input 6 |
| 13 | Decorative or multi-hit canvas cannot carry per-region events | PARTLY | Canvas pointer events with node-local coordinates exist since Wave 4 (spec section 4); per-region focus stops still need the invisible-button pattern |
| 14 | Plain YAML scalar containing `: ` hides the kind in check output | DEFERRED | Tooling diagnostics |
| 15 | Restricted reader rejects `1h 20m`, `10:02` plain scalars | DEFERRED | Same as layout 19 |

## Machine batch A (gaps-machine-a.md)

| # | Gap | Status | Where / reason |
| --- | --- | --- | --- |
| G1 | Test harness never dispatches `machine_snapshot` | DEFERRED | Shared helper `components_helpers.ts` belongs to the component tests; the runtime itself supports it |
| G2 | No heat/ramp color tokens | DEFERRED | Theme tokens (themes agent). `mix_color` now works in data scope too (10.4) |
| G3 | String props cannot form lookup paths | DEFERRED | A dynamic `lookup(path)` would defeat static subscription analysis; members by index/name work (`machine.fans.0.percent`) |
| G4 | No intents for overrides, babystep, Z offset; `console_command.text` literal | FIXED | `set_override`, `set_babystep`, `set_z_offset`, `set_tool`, `set_work_offset` (10.5, 10.11; Smoothie encodings in `docs/implementation/05-machine-services.md`); `{expr}` on `console_command.text` |
| G5 | Machine requests cannot be conditional; `home.axes` literal | FIXED | Action `if`; `home.axes` accepts `{expr}` (10.5) |
| G6 | Skip idiom `sqrt(-1)` emits a diagnostic | FIXED | Use `if:` on the action (10.5); no diagnostic when the condition is false |
| G7 | Snapshot lacks targets, overrides, mesh, history | PARTLY | `machine.targets.*`, `machine.overrides.*` added (10.11). Mesh and temperature history stay in component state/host data |
| G8 | Canvas tap also fires `activate` | DEFERRED | Input routing semantics; unchanged |
| G9 | No list aggregates | FIXED | `sum min_of max_of avg` (10.4) |
| G10 | Explicit state keys do not register defaults | FIXED | 10.8 |
| G11 | List prop length unavailable at decode | PARTLY | `{{= len(items)}}` (10.7) in templates and `len()` at runtime; `if: "{{steps}} != unset"` still works |
| G12 | `fmt(x)` of a null measurement prints `null` | DEFERRED | Behavior unchanged; `fmt(v, n) ?? '--'` remains the idiom (lazy `??` makes chains reliable) |
| G13 | Validity (stale/unknown) not reflected | DEFERRED | Open design question (dimming rule); `machine.<path>.validity` is readable |
| G14 | Authoring pitfalls (documentation) | FIXED | `contracts/components/README.md` "Wave 6 template additions"; scroll shrink (heading collapse) fixed by 10.3 |
| G15 | `gauge.yaml` documents a nonexistent path | DEFERRED | Component YAML (not edited in Wave 6) |
| G16 | Safety Net hook false positive | DEFERRED | Environment, not product code |

## Machine batch B (gaps-machine-b.md)

| # | Gap | Status | Where / reason |
| --- | --- | --- | --- |
| 1 | `console_command.text` literal (console, filament, tool selector) | FIXED | `{expr}` accepted in `console_command.text`, `job_select.path`, `query.query_kind` (10.5) |
| 2 | Snapshot lacks job total/estimate/layer/elapsed/remaining, probe, door, SD, power, wifi, clock | FIXED | `machine.job.*`, `probe`, `door`, `sd_present`, `power`, `network`, `coolant`, `light`, `fans`, `tool`, `work_offset`, `spindle`, `laser` (10.11); Smoothie `progress` query via `job_time`; the rest by `host_observation`. Clock: `time.*` (10.1). Wire-less facts need the platform to report them |
| 3 | No member access on list elements | FIXED | `machine.alarms.0.message`, `(expr).0.code` (10.4); test 077 |
| 4 | Parts limit forces extra parts | FIXED | 48 parts, 16 states (10.10) |
| 5 | Canvas tap runs press, release and activate | DEFERRED | Same as A G8 |
| 6 | `??` eager and left-associative; no conditional actions; limited string functions | FIXED | Lazy right-associative `??`, action `if`, `upper lower split substr join contains` (10.4, 10.5) |
| 7 | No multi-line or ellipsis text | FIXED | `\n`, `wrap`, `max_lines`, `overflow: ellipsis` (10.2) |
| 8 | No margin; `wrap` does nothing; layout sizes not expressions; reserved prop names | PARTLY | `margin`, bindable sizes (10.3, 10.5) fixed; flex `wrap` fixed in both engines (flex-wrap-v0.1.md, shared layout-wrap fixtures); `style`/`state` reserved names unchanged |
| 9 | Scroll container squeezes children; session not seeded | FIXED | 10.3 and 10.6 |
| 10 | Safety Net hook blocked commands | DEFERRED | Environment; alarm_banner/macro_grid were later delivered by batch C |

## Machine batch C (gaps-machine-c.md)

| # | Gap | Status | Where / reason |
| --- | --- | --- | --- |
| 1 | Canvases focusable without events | DEFERRED | Same as input 5 |
| 2 | Column width cannot be computed from a count | FIXED | `{{= 100 / columns}}` in templates (10.7); percent text through `bindings.width` (10.5) |
| 3 | No list-length placeholder (pager) | FIXED | `{{= len(items)}}` (10.7), `{{x.last}}` / `{{x.count}}` (10.9) |
| 4 | Per-item action choice between machine_request, run_plugin, event | FIXED | Per-item `if:` on actions plus `{expr}` console text (10.5); `{{x.index}}` flags in `if` |
| 5 | No timer or hold gesture; armed state never expires | FIXED | `start_timer`/`cancel_timer` (10.1): an armed state can disarm after N ms |
| 6 | Alarm entries unreachable beyond their count | FIXED | `machine.alarms.0.code/message` (10.4) |
| 7 | Cannot latch on a snapshot change | FIXED | Explicit bounded `on_change` subscriptions in both cores; alarm-latching example, shared literal traces and public runtime qualification (tests 087–091). Bindings remain read-only. |
| 8 | Canvas text neither wrapped nor shortened | DEFERRED | Canvas `text` unchanged (10.2); node text wraps |
| 9 | YAML detail (keywords max 12, enum members) | DEFERRED | Registry rules, documented |

## Additional deferred items (found while implementing)

- Marlin (`M220/M221/M290`) and GRBL (real-time override bytes) adapters for the new intents; only Smoothieware is mapped.
- C++ machine service, C++ core and renderer mirrors of everything in section 10 (the TypeScript core is the reference).
- Browser and firmware renderers must implement text wrapping, ellipsis, alignment and `\n` (10.13).
- The stale seed-registry assertion in `contracts/components/tests/validation.test.ts` (expects the six original kinds) predates Wave 6.

## Vuetify/PrimeVue names without their own kind (2026-10-16)

- `autocomplete` (v-autocomplete, AutoComplete): now a kind of its own, `autocomplete`, that behaves exactly like `combobox` (same props, events, parts and theme styling) so an author searching for the common name finds it. The limit stays: a text entry commits its text only on Enter, so the list does not narrow while the operator types.
- `context_menu` (ContextMenu): now a kind of its own, `context_menu`, that behaves exactly like `menu` (a command list opened from a tap on a trigger). A panel has no right-click or anchored popup, so the list is centered or pinned to an edge.
