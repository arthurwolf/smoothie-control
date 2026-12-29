# Custom menu — screen design history

**Source:** [custom.yaml](custom.yaml) · ID `smoothie-glcd-custom` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3ded903fe60bc58d5582c2dc509b112f4e1cf6c151eb7436f271a2c7ad2a44db` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The Smoothieware-style custom menu for user-defined macros; it is empty until commands are configured.

- Root kind: `container`.
- Component/node kinds in current source: `container` (28), `button` (14), `text` (14), `back` (7), `navigate` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Custom menu`, `No commands defined in this panel package.`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Custom · empty] Custom menu

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [main.md](main.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+453/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+805/−75).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+25/−238).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+13/−4).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+9/−14).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 274. This GLCD package presents Custom · empty in the Main menu and a static No commands defined in this panel package sentence on the destination. At 800×480 it is centered; at 360 round it wraps near the upper chord, and at 256×144 and 640×172 it sits near the top. There are no custom entries, actions or data bindings in the supplied content beyond Back and Stop navigation. Improving the display of an otherwise prose-only detour would not improve the operator workflow. Checks/uncertainties: Inspect package-specific callers and direct references before removing the empty destination and its Main menu link. Preserve the remaining GLCD menu order, caller focus, Back/Home/Stop and any necessary handling of existing bookmarks. | Check whether an actual supported package can contain authored custom commands, and distinguish that case from this static template. If a real populated workflow exists, retain its existing guards and use an empty_state only as its genuine zero-result branch. | Do not repurpose configurable_entry_list without a verified bounded array of stable gesture descriptors: it invokes entries on activate/change and is not a passive macro placeholder. Do not seed example commands, a console or a fake editor. | Compare the resulting Main menu at 800×480, 360 round, 256×144 and 640×172 with profile filtering; verify touch, wheel, rotary, joystick and two-button navigation, stable exits and no implicit command activation. | The excerpt does not establish whether external packages override this page, whether saved navigation references require compatibility handling, or whether a live command provider exists. No nonempty rendering is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/custom.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/custom.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/custom.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #custom-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#custom-0-5). Historic evidence; reconcile actual current revision before acting.

Give the empty menu a clear focal point: Layout changes · gap, text align, text role Center the empty-state message horizontally on compact displays and the unpictured short-panel variant. On the round display, add breathing room below the title and use the wider part of the circle for the message. Give the shortest display a clearer separation between title and status. Retain the landscape action rail and the already balanced square and large-panel layouts. Keep scrolling start-aligned where populated command lists could overflow. The narrow portrait title lacks an icon, which requires a structural change outside this patch. Populated commands, focus reveal, the unpictured short panel and individual large resolutions remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #custom-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#custom-0-3). Historic evidence; reconcile actual current revision before acting.

Give the empty menu a clear focal point: Layout changes · gap, text align Center the empty-state message horizontally on compact displays and the unpictured short-panel variant. On the round display, add breathing room below the title and use the wider part of the circle for the message. Give the shortest display a clearer separation between title and status. Retain the landscape action rail and the already balanced square and large-panel layouts. Keep scrolling start-aligned where populated command lists could overflow. The narrow portrait title lacks an icon, which requires a structural change outside this patch. Populated commands, focus reveal, the unpictured short panel and individual large resolutions remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #custom-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#custom-0-6). Historic evidence; reconcile actual current revision before acting.

Give the empty menu a clear focal point: Layout changes · text align Center the empty-state message horizontally on compact displays and the unpictured short-panel variant. On the round display, add breathing room below the title and use the wider part of the circle for the message. Give the shortest display a clearer separation between title and status. Retain the landscape action rail and the already balanced square and large-panel layouts. Keep scrolling start-aligned where populated command lists could overflow. The narrow portrait title lacks an icon, which requires a structural change outside this patch. Populated commands, focus reveal, the unpictured short panel and individual large resolutions remain visually unverified.

### Historical comparison or proposal — astra-screen-design.html #custom-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#custom-0-4). Historic evidence; reconcile actual current revision before acting.

Give the empty menu a clear focal point: Layout changes · text align Center the empty-state message horizontally on compact displays and the unpictured short-panel variant. On the round display, add breathing room below the title and use the wider part of the circle for the message. Give the shortest display a clearer separation between title and status. Retain the landscape action rail and the already balanced square and large-panel layouts. Keep scrolling start-aligned where populated command lists could overflow. The narrow portrait title lacks an icon, which requires a structural change outside this patch. Populated commands, focus reveal, the unpictured short panel and individual large resolutions remain visually unverified.

### Historical comparison or proposal — screen-layout-trials.html #saved3
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved3). Historic evidence; reconcile actual current revision before acting.

Custom menu: A single message in the corner looked like missing content. Center the empty state while retaining Back and Stop.

### Existing Markdown review (recorded at earlier revision) — custom.md
Source: [custom.md](../../../docs/research/screen-reviews/smoothie-glcd/custom.md). Historic evidence; reconcile actual current revision before acting.

# Custom commands Historical round browser first frame at 360×360 with the synthetic profile (JPEG `4886d9dac7ad11e8f062ff9ffd961fa5bccc95041c7bbf09a61b1c2eee84f197`). The historical title is truncated. The disabled macro control and all five lines of explanatory copy fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `4ac1836933d558202e6e9c2bea00d28c626034e0e1603036bbd4b37387e5cd16` for smoothie-glcd. The muted macro entry and the reviewed typed-action guidance fit. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `10b640256bec7d95b69925d2f88840e2129b6b786666fd97951db9cb004d3c0b` for smoothie-glcd. The muted macro row and typed-action guidance fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B16
Actual synthetic static review at 360×360: Round GLCD Custom menu clearly states no commands defined in this panel package. Footer stays inside the circle; the empty region correctly represents no available commands. Positive empty state. Test nonempty menu and focus separately; no invented shortcut. See docs/research/shift-notes.html#ref-R12-B16.

### 2026-12-25 · R13 R13-S10 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 3ded903fe60bc58d5582c2dc509b112f4e1cf6c151eb7436f271a2c7ad2a44db. R13-S10-F4: Custom menu explicitly explains that no commands are defined; Back/Home remain visible.. See docs/research/shift-notes.html#ref-R13-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S11 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 3ded903fe60bc58d5582c2dc509b112f4e1cf6c151eb7436f271a2c7ad2a44db. R13-S11-F4: Custom menu explains no commands are defined; footer remains visible.. See docs/research/shift-notes.html#ref-R13-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S4 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 3ded903fe60bc58d5582c2dc509b112f4e1cf6c151eb7436f271a2c7ad2a44db. R25-S4-F3: Custom menu explicitly says no commands defined.; R25-S4-F4: Verified empty page.. See docs/research/shift-notes.html#ref-R25-S4, exact trace and actual capture. No production change or physical qualification.
