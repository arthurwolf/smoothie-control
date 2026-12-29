# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `smoothie-glcd-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1cc1f7927050a38da893cfa598cbc7f6bca3267480e80f8408293477f93e817c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (9), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Health`, `Machine health`, `Connection`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `All tasks`, `Detect machine`, `Interface preferences`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Watch > [Settings] Settings and information
- Watch > [Menu] Main menu > [Configure] Settings and information
- Watch > [Menu] Main menu > [More controls] More controls > [Settings] Settings and information

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/connection-alt.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `shared/machine-v1/common/workspace-guide.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/machine-settings.yaml`, `shared/machine-v1/connection/console.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [home.md](home.md), [main.md](main.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+978/−0).
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+159/−39).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+60/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+42/−42).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+126/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3229/−467).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+143/−383).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−27).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+131/−13).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+29/−53).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 281. The GLCD Settings hub has three entry histories: Watch, Configure and More controls. At 800×480 the two column titles already provide meaningful categorization, with unused height on the left. At 360 round the compact list reaches Detect machine. At 256×144 and 640×172 the partial Special presses row is an overflow cue, not automatically a broken button. The bar can likely expose more useful entries by pairing short neighboring destinations without disturbing the right rail. Proposal 1: scroll_area · accept | n5 | Use one labeled continuous vertical viewport for the body, retaining the fixed footer or right rail. Enable a visible overflow affordance when content exceeds bounds; avoid a fade over focused text. Preserve focus and offset by destination as Pi links appear or disappear. | Makes the hidden remainder clear without pagination, and keeps Back/Stop… reachable during physical traversal. Proposal 2: stack · revise | Display and sound / Input capabilities / Special presses / All tasks | Trial equal-width Display and sound/Input capabilities on the bar, then additional ordered pairs only if both complete labels and icons fit. Preserve full-width long entries, Pi filtering, and the exact logical order. Keep wide row baselines aligned; apply measured child growth only in fitting states. Recheck 11/14 pins and normal-state edge contrast. | Independent column growth could break existing alignment, and adjacent settings are not interchangeable simply because they fit. In a scrolling inner content wrapper, grow alone may have no spare height to distribute. Proposal 3: section · revise | panel_links.title / machine_links.title | Keep current titles unless a noncollapsible section with rule:false and gap:small gives a verified accessibility or spacing gain. Use no additional compact heading by default; compare any round boundary against full visible targets. Retain Health in its current location. | The wide grouping is already readable. A new heading on round could push Detect machine below the first view, and section defaults to a redundant rule. Checks/uncertainties: Check 13 standard destinations and two Pi-only links, including the GLCD connection-alt.yaml route, Interface versus Interface preferences, shared device settings, Special presses, All tasks, console and Diagnostics. | Retain fade:false on n5 unless the fixed 20 px gradient demonstrably does not obscure content. Verify actual continuous scrolling and cue placement; no nested vertical scroll or internal button bars. | Open the final Diagnostics link through touch, wheel, keyboard, encoder, joystick and two buttons. Return separately to Watch, Main menu or More controls with selection and offset restored; resize and remove a focused Pi-only link. | Measure fonts, translated labels, mirrored geometry, compact hit targets, chord and rail fit in both themes. Preserve shell exits without changing navigation to commands. | No Pi-specific or scrolled example and no physical accessibility evidence are shown. Historical settings accordion/form proposals do not supply a reason to hide or edit these navigation links.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/settings.yaml 15 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/smoothie-glcd/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings and machine health Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c98ccff0878155fe9aaac622ea487c209d8da7bea3eb8dd54670601cc44f5dc1`). The header truncates. Machine health, Wi-Fi setup and Choose interface fit. Additional settings are below the body clip. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact observation and editor review 256×144 engine viewport, retained browser preview, synthetic fixture. Machine health, Wi-Fi setup, Choose interface and Special presses fit. Additional rows continue below. No control was activated. JPEG SHA-256 `f9e8af012109556183f953b530b4854d865f7126dfbcca0b4cd0d1841ae4abac`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `0ab8d0329f03878d4d63caa96e7221401e313dcdc26ce6ca6fb9271f19b51ab0` for smoothie-glcd. The settings links through Machine configuration fit. Manual console begins at the lower scroll edge, with Back and Stop visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R15 R15-S13 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 1cc1f7927050a38da893cfa598cbc7f6bca3267480e80f8408293477f93e817c. R15-S13-F3: Settings shows Connection.. See docs/research/shift-notes.html#ref-R15-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S26 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 1cc1f7927050a38da893cfa598cbc7f6bca3267480e80f8408293477f93e817c. R15-S26-F3: Settings shows Connection.; R15-S26-F7: Back highlights Connection.. See docs/research/shift-notes.html#ref-R15-S26, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R21 astra-280-2: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. Wide roots deliberately unchanged as negative controls. No Pi-specific, locale or all-input tests. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline 1cc1f7927050a38da893cfa598cbc7f6bca3267480e80f8408293477f93e817c; draft deb355067b2a3f480689f258f33df38de1fb295c332a83cfe8696fab64dde85f. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r21-astra-280-2).
