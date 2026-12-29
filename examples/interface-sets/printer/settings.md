# Settings and information — screen design history

**Source:** [settings.yaml](settings.yaml) · ID `printer-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `472a684e988520b8baf219d04f513622905fff23fa8e57c70e2cfca3f24a1c2e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Settings and information hub (machine health, connection, interface, network, display, input).

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `navigate` (112), `container` (51), `text` (9), `back` (7), `icon` (7), `scroll_area` (1).
- Current visible labels from authored roots (sample, not a render): `Settings and information`, `Health`, `Machine health`, `Connection`, `Interface`, `Choose interface`, `Wi-Fi`, `Wi-Fi setup`, `Display and sound`, `Input capabilities`, `Ethernet`, `Raspberry Pi Login`, `Special presses`, `All tasks`, `Detect machine`, `Interface preferences`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Printer dashboard > [Settings] Settings and information
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [Settings] Settings and information

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/health.yaml`, `shared/machine-v1/common/connection.yaml`, `shared/device-v1/responsive/interfaces.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`, `shared/gestures-v1/settings.yaml`, `shared/machine-v1/common/workspace-guide.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/preferences.yaml`, `shared/machine-v1/machine-settings.yaml`, `shared/machine-v1/connection/console.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+978/−0).
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+159/−39).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+60/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+42/−42).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+126/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3228/−467).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+144/−384).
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

Catalogue case 249. The 800×480 Settings and information layout already separates Panel and connection from Machine and tools. Health/Connection and Interface/Wi-Fi are paired; the left group has a spare band while Diagnostics reaches the bottom on the right. At 360 round the list reaches Detect machine; at 256×144 and 640×172 Special presses is partial at a visible scroll boundary. That is not evidence of inaccessible clipping. This is navigation, not a form or editable preferences list. Proposal 1: scroll_area · revise | n5 | Retain one labeled vertical fill viewport and the existing overflow cue, with fade:false and natural-height children. Keep the two wide columns in the same logical viewport where present, and title/exits outside. Verify focus restoration across layout changes rather than attaching unsupported scroll properties. | n5 already uses scroll_area with fade:false. The expansion has an unconditional 20 px bottom fade when enabled, not an overflow-dependent scrollbar. Proposal 2: section · revise | panel_links.title/machine_links.title | Keep the existing groups and order. Only use section with literal title, collapsible:false, rule:false and gap:small if expansion preserves alignment and improves accessibility. Retain the current heading nodes otherwise; avoid extra compact introductions. | The two headings are already accurate, and moving Health would change a familiar first destination. section defaults to a rule and a separate inner content container, which can cost height. Proposal 3: stack · accept | n7–n22 | Retain aligned growing 800×480 columns and the two compact paired rows. On 640×172 test matching equal-width pairs for short related settings such as Display and sound/Input capabilities, with independent surface gaps and full captions. Keep long entries full width where fitting requires it. Ref it pinned compact peers using the page-wide rule. | Reveals more complete routes without shrinking targets or disturbing the shell. Checks/uncertainties: Compare the complete 13 ordinary routes and two target_pi-only links by resolved IDs and typed actions, including printer common/connection.yaml, shared interfaces, gestures and machine settings. Distinguish Interface from Interface preferences. | Test Pi links appearing/disappearing, no orphan focus, longest translations and 11/14 px pins with page-wide fitting. Keep Health and Diagnostics separately recognizable and verify normal-state contrast. | Use touch, wheel, arrows, encoder, joystick and two buttons to expose and activate the final Diagnostics entry, return from both callers, resize and inspect the fixed rail/footer. Confirm Stop is navigation. | Check actual settings destinations before adopting historical accordion, radio, date, PIN or time controls; the hub supplies no setting values to edit. | Pi-specific views, scrolled content, physical target minimums, selected-root boundaries and restoration behavior are unseen.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

None None → None; viewport None×None None, fixture None, baseline source . observed: Long-bar settings list lower option partly hidden; footer right rail works but scroll cue is tiny. recommendation: Try compact grouping or a persistent more-items affordance and verify actual navigation.

### Historical comparison or proposal — component-adoption-gallery.html #settings-columns
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#settings-columns). Historic evidence; reconcile actual current revision before acting.

Find panel and machine settings side by side: At 800 × 480 all thirteen standard links fit. Diagnostics and Manual console are visible without scrolling. Settings test 250 checks physical focus reveal, resize and touch navigation in simulation across ten layouts. All action definitions and accessibility labels match the original.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/settings.yaml 13 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/settings.yaml 15 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/settings.yaml 15 15.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/settings.yaml 15 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #settings-1-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#settings-1-2). Historic evidence; reconcile actual current revision before acting.

Give narrow settings menus a single reading edge: Wi-Fi · 80 × 50 → 166 × 43 px On the 172-pixel portrait display, Health and Connection compete for space with their icons and the physical key hint. Give each destination a full-width row, using the available height to accommodate both pairs. Tighten the oversized gaps on standard and wide rectangular menus so related destinations stay together without shrinking touch targets. Remove the extra inset around Workspace guide across all layouts so its icon and label align with the surrounding service actions. In Universal Large, center the state and place the progress percentage beside its label, keeping the job filename on its own line. Preserve the circular margins, short-panel action rails, scrolling, Back and Stop. The portrait changes may require additional scrolling when conditional destinations appear. The unpictured short-height and Universal Large fallback roots require render verification, as do the largest displays and conditional network entries. Check Universal Large eligibility against the requested threshold above 800 × 600 rather than the current 600 × 400 generator minimum. Companion destination frames are needed to assess rail movement.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-c1d4d5c041a3e0bae0eb14a4
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r8-screen-c1d4d5c041a3e0bae0eb14a4). Historic evidence; reconcile actual current revision before acting.

printer/settings.yaml: settings.yaml · synthetic-connected-idle-v1 Observed: Long-bar settings list lower option partly hidden; footer right rail works but scroll cue is tiny. Recommendation: Try compact grouping or a persistent more-items affordance and verify actual navigation.

### Existing Markdown review (recorded at earlier revision) — settings.md
Source: [settings.md](../../../docs/research/screen-reviews/printer/settings.md). Historic evidence; reconcile actual current revision before acting.

# Settings Source is `examples/interface-sets/printer/settings.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `8162628014777d0831bd4fa162aa526e76e7fdcfbe784e8e9e418fe5e813eaa5`). Machine health, Wi-Fi setup and Choose interface fit. Further entries need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `e11b04e668c16387815f3877f35adf13c6c72eb95370f306ec44360d2f5f5be4`. Four settings destinations fit. Historical desktop Printer browser replay JPEG SHA-256 `a7989de1d602c1870dee7b1322e3b5549e4e3089f366370d6b98910eed70ae49`. Primary settings destinations fit; Manual console starts at the scroll edge.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R21 astra-248-3: paired settings links
Trial a transparent, equal-width row for Display and sound / Input capabilities on bar and applicable wide layouts. Actual read-only fixture: both routes open, Back restores origin focus, Home return verified. Wide roots deliberately unchanged as negative controls. No Pi-specific, locale or all-input tests. Other locales/input modes and the rest of the original proposal remain unqualified. Baseline 472a684e988520b8baf219d04f513622905fff23fa8e57c70e2cfca3f24a1c2e; draft 04ce5f3a75e44d5436a49a4b3bcd549e21cf563e0c47d040d6a3ba4331dcb177. [Paired actual evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r21-astra-248-3).
