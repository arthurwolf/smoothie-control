# Laser setup — screen design history

**Source:** [laser-setup.yaml](laser-setup.yaml) · ID `universal-small-laser-setup` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `57982de0014b38797eff933caf20ef35c61feb193f9a5e86fd4ef0c25fea33ee` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of laser setup tasks (focus, material, power override, origin, file).

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (36), `container` (32), `back` (6), `text` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Laser setup`, `Enclosure status`, `Focus / Z`, `Work origin`, `Feed override`, `Select file`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Files] Files > [Review] Review job > [Focus / origin] Laser setup
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Laser controls] Laser setup

Outgoing authored navigation targets (sample): `laser-material.yaml`, `laser-focus.yaml`, `work-offset.yaml`, `override-overview.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [job-review.md](job-review.md), [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1161/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2764/−323).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+330/−2280).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+24/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+2/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+10/−11).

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

Catalogue case 412. This five-destination launcher offers enclosure diagnostics, focus/Z, work origin, feed and file selection, not the descriptive note's power override. On 800×480 all five strips are already complete and legible; a grid is a comparison candidate, not a demonstrated repair. The 360 single column fits comfortably, as does the 256×144 paired layout with full-width Select file. The 640×172 three-plus-two arrangement has ample button interiors but very small left-aligned content. The first two links are conditional and the other three remain useful independently. Static menu items, tabs and a navigation rail would obscure or falsely persist task selection. Proposal 1: stack · accept | Enclosure status / Focus / Z / Work origin / Feed override / Select file | At 800×480 trial two equal rows of paired choices followed by full-width Select file; at 640×172 retain the three-plus-two ordering but center each icon and caption as one unit and refit typography against the longest peer. Preserve the effective single-column 360 layout and paired 144p layout. Use equal growth, usable minimum widths and visible gaps; recompute only from visible children when laser links are filtered. | Uses large empty button interiors for recognizability rather than adding a second menu; compact roots retain their complete-target count. Proposal 2: key_value · revise | Work origin | On 800 trial a separate passive inline key_value labeled Active frame next to or immediately above the Work origin link. Bind value only to known integral machine.work_offset.value 1–6 as G54–G59 and 7–9 as G59.1–G59.3. Render Stale or No reading otherwise, not G54 by default. Keep the navigation button's own hit bounds and omit the extra reading on compact roots if it costs a destination. | The proposed frame summary is supported by nearby screens, but key_value has a fixed 40-character caption and a nonwrapping head; placing it inside the Work origin button would create an unsupported slot and risk suggesting a mutation. Proposal 3: label · accept | Laser setup | When laser-specific links are filtered, add a concise foreground explanation distinguishing an unavailable profile from a ready non-laser machine. Keep the three existing generic routes and avoid inventing Power override or material controls from descriptive notes. Use consistent enclosure and focus symbols across entry and arrival. | Explains the changed menu without falsely portraying generic feed control as laser power or presenting a blank fallback. Checks/uncertainties: Compare a five-link laser configuration with nonlaser and hybrid cases, including removal of the focused enclosure or focus option. Reflow remaining rows without empty reserves; measure the 144p Enclosure status and 640 captions with key gutters. | Verify five original pushes by stable action: laser-material.yaml, laser-focus.yaml, work-offset.yaml, override-overview.yaml with override feed, and jobs.yaml with file_mode pick. No output, offset or file-start request belongs here. | Test touch and physical traversal in both directions, translations, mirrored and light/dark layouts, Back through Job review and peripherals, selection restoration and active-frame refresh after a detour. | The visible fixture contains all five choices but no frame telemetry. The controller frame freshness, profile readiness in filtered states and exact grid behavior are unverified. A new symbol should use an admitted package asset, not an assumed path.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/laser-setup.yaml 7 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/laser-setup.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/laser-setup.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/laser-setup.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — laser-setup.md
Source: [laser-setup.md](../../../docs/research/screen-reviews/universal-small/laser-setup.md). Historic evidence; reconcile actual current revision before acting.

# Laser setup Source is `examples/interface-sets/universal-small/laser-setup.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `f3eacd2d73bd34da343ef72a6363be21d0aec8098f1cb9f7185ae4bd4777c41b`). All five laser setup links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact controls batch 6 256×144 engine viewport, 384×216 retained image, synthetic fixture. Byte-identical to the [inspected initial frame](../universal-large/laser-setup.md#historical-compact-controls-batch-6). No control was activated. JPEG SHA-256 `bad65976c7da9204a9bd44e4d863ed55e3c774bbd68a73bc7e8bf7431719e288`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `554bc7cb55d7bfd553b6def7f3da17be6504882199021cc27b2bdfdee2841e9f` for universal-small. All five setup links and both fixed footer actions fit. The body takes the full width. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
