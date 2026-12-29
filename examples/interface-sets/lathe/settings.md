# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `lathe-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (9), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Health`, `Machine health`, `Connection`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `All tasks`, `Detect machine`, `Interface preferences`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Lathe operating modes > [Settings] Settings and information
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Settings] Settings and information

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/connection-alt.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `workspace-guide.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/machine-settings.yaml`, `shared/machine-v1/connection/console.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+978/−0).
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+159/−39).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+60/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+42/−42).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+126/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3228/−467).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+137/−377).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−27).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+131/−13).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+30/−54).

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

Catalogue case 167. The 800×480 view already presents two useful groups and all 13 non-Pi destinations, with spare space under the five-row left group. The circle shows compact paired Health/Connection and Interface/Wi-Fi followed by single rows through Detect machine. At 256×144 and 640×172 Special presses is partly visible at the scroll boundary; that is acceptable only with full reveal. The historical settings accordion and panel candidates do not warrant hiding direct links. A fieldset, radio group, date/time or PIN input would make a route index look like a settings form. The existing scroll_area is a good starting point. Proposal 1: scroll_area · revise | n5 | Preserve one labeled vertical fill viewport where needed, retaining fade:false and the existing runtime overflow affordance if functional. If a cue is missing, require runtime support or reserve safe clearance for a tested fade. Keep the wide columns inside the same logical scrolling content, with fixed navigation and stable focus anchors. | scroll_area supports fade but has no scrollbar prop. Its optional 20 px gradient is unconditional when emitted and could obscure the last focused control even at the end. n5 already explicitly disables it. Proposal 2: section · revise | panel_links.title, machine_links.title | Retain or use noncollapsible section with rule:false and gap:small on 800 only if it preserves all 13 visible non-Pi links. On compact roots use a short transition heading only where it aids scanning. Clarify Interface selection versus Interface preferences after confirming arrival titles. Apply measured themed borders to low-contrast controls without altering the shell. | The existing wide headings are already effective. section adds a rule by default and another content wrapper; it does not have a plain variant. A new compact introductory heading would cost useful rows. Proposal 3: stack · accept | n12 Display and sound, n13 Input capabilities, n14 Special presses, n16–n22 | Use equal-grow, zero-basis paired link rows with a measured minimum width on 640 where captions fit, retaining the right rail. Pair Pi-only links together when present. Use one column for long labels on round/micro and the existing competing wide groups on 800. Give every button a visible gap and fit all page peers including offscreen entries. | Uses short-panel width to expose more destinations without imposing a small universal font. Checks/uncertainties: Count 13 or 15 visible destinations depending on target_pi, including Ethernet and Raspberry Pi Login only on Pi. Ensure hidden rows leave no layout or focus holes. | At 640×172 compare paired full-caption rows, key gutters and rail stability against the current first fold; retain single-width long links at 256/360. Check mirrored and translated variants and group accessibility. | Traverse from both callers to Diagnostics, Manual console and Special presses using touch, wheel, arrows, encoder, joystick and two buttons. Preserve each shared/local push, caller history and scroll after resize or recovery; opening Interface must not itself activate a package. | The Pi layout, actual scroll cue implementation and small-root grouping wrappers are unseen. No evidence establishes that collapsible sections would improve this menu.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/settings.yaml 15 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/lathe/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings Source is `examples/interface-sets/lathe/settings.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `e3a27c2e17af41b6dcc5a29a9b8c46ffe5a4917d609b330db52b099912a91523`). The historical title truncates. Machine health, Wi-Fi setup and Choose interface fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `3a1d1d7cee98d629575365d1bd006ccbe9347f9f577f82206449dc4b7af13090`. Four destinations fit above the scroll cue and fixed footer. Historical desktop Lathe browser replay JPEG SHA-256 `28703b325bfcb0ee8a9c22aaf2b9bdd648f745e60f259a746d730911a7abea65`. Settings destinations fit through Machine configuration. The next begins at the scroll edge.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S4 actual operator navigation
Read-only synthetic lathe, panel-portrait; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R13-S4-F2: Settings and information fits all visible entries including Diagnostics.; R13-S4-F4: Back restores the Health selection.. See docs/research/shift-notes.html#ref-R13-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S4 actual operator navigation
Read-only synthetic lathe, esp-square; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R14-S4-F2: Settings starts with upper controls and a downward scroll indication.; R14-S4-F3: First wheel input reveals more of the lower list.; R14-S4-F4: Second wheel input exposes Diagnostics.; R14-S4-F8: Back restores lower Settings scroll position and Diagnostics focus.. See docs/research/shift-notes.html#ref-R14-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S6 actual operator navigation
Read-only synthetic lathe, 144p; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R14-S6-F2: Input capabilities is visible near the bottom of Settings.; R14-S6-F4: Back restores Input capabilities focus.. See docs/research/shift-notes.html#ref-R14-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S3 actual operator navigation
Read-only synthetic lathe, panel-landscape; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R15-S3-F2: Settings is grouped into two columns.. See docs/research/shift-notes.html#ref-R15-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S4 actual operator navigation
Read-only synthetic lathe, long-bar-portrait; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R15-S4-F2: Settings list fits without scrolling.. See docs/research/shift-notes.html#ref-R15-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S16 actual operator navigation
Read-only synthetic lathe, panel-landscape; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R15-S16-F2: Settings groups options.; R15-S16-F8: Back highlights Health.. See docs/research/shift-notes.html#ref-R15-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S17 actual operator navigation
Read-only synthetic lathe, long-bar-portrait; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R15-S17-F2: Tall Settings list fits.; R15-S17-F8: Back highlights Connection.. See docs/research/shift-notes.html#ref-R15-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S7 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R17-S7-F2: Settings presents Panel and connection navigation.; R17-S7-F5: Actual Back returns to Settings or Home.; R17-S7-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S17 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R17-S17-F2: Settings shows local panel preferences.; R17-S17-F5: Settings shows local panel preferences.; R17-S17-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R18-S2-F2: Settings.; R18-S2-F8: Settings restored.. See docs/research/shift-notes.html#ref-R18-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S6 actual operator navigation
Synthetic read-only browser preview lathe, wide; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R18-S6-F2: Settings with local Wi-Fi.; R18-S6-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S12 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R18-S12-F2: Settings with local Wi-Fi.; R18-S12-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R21 astra-166-3: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. Wide roots deliberately unchanged as negative controls. No Pi-specific, locale or all-input tests. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082; draft 2e1e0ba564c1c8444c3ff6b0ec16b1a0edebd9bb1c3345037c7c895de74e5683. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r21-astra-166-3).

### 2026-12-25 · R21 R21-S5 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R21-S5-F2: Settings.; R21-S5-F5: Back to Settings.. See docs/research/shift-notes.html#ref-R21-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R21-S14-F2: Settings.; R21-S14-F9: Settings.. See docs/research/shift-notes.html#ref-R21-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S16 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R22-S16-F2: Settings.; R22-S16-F11: Settings.. See docs/research/shift-notes.html#ref-R22-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S10 actual operator navigation
Synthetic read-only browser preview lathe, wide; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R24-S10-F2: Settings Health link is reachable.; R24-S10-F9: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S14 actual operator navigation
Synthetic read-only browser preview lathe, long-bar-portrait; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R24-S14-F2: Settings Health link is reachable.; R24-S14-F9: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S11 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 7437c248c98009a20c4d31d2f714b9b419ff11723156fcab113fae5bf58df082. R25-S11-F2: Settings Interface available.; R25-S11-F5: Back restores Interface focus.. See docs/research/shift-notes.html#ref-R25-S11, exact trace and actual capture. No production change or physical qualification.
