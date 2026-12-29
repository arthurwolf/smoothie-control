# Manual console — screen design history

**Source:** [console.yaml](console.yaml) · ID `universal-large-console` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ade56c77edc9038c54fd3d4ff68b0c640ee5e05ea59fe7ca0e2797bd75ac7f0e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Type a raw command and send it to the controller, for users who need something no screen offers.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `navigate` (20), `button` (18), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `code` (3), `console_command` (3), `icon` (3), `machine_request` (3), `set_state` (3), `text_input` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Manual console`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Console access unknown.`, `Controller command`, `Command to send`, `Send command`, `Reopen console`, `Check firmware in Connection`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `screen.console_text ?? ""`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [Manual console] Manual console

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `console.yaml`, `connection.yaml`, `diagnostics.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [console.md](console.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1007/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+60/−16).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1595/−316).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+37/−1272).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+114/−58).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+11/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+271/−52).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 294. The 800×480 Manual console correctly shows Console access not reported, a visible command field, muted Send and prominent Diagnostics. The field depends on a disappearing placeholder. The circle puts Diagnostics below the edge; the bar cuts through the field and 144p shows only rail facts. Those small examples warrant family-selection review. The source commits a draft into screen.console_text and sends that committed string; a later uncommitted edit could leave the previous line eligible. Exact review and controller context are critical here. Proposal 1: label · revise | console_text, review_line, n22 | Add permanent Command and Reviewed command captions, an admitted noninteractive edit mark and contrasting field. Keep max_length:127, exact draft_console_text commit and review_line block binding. Use neutral status such as Awaiting review unless effective keyboard capability warrants a shortcut. Require reliable dirty/editing invalidation before permitting Send of the previously committed line; treat missing runtime support as unresolved. | The registry label is passive and does not expose an input edit event. The shown text_input has only change handling; an actual dirty/editing signal is not evidenced. Press Enter is inappropriate for unsupported input schemes. Proposal 2: alert · revise | n22, n24, n25 | Keep explicit nonclosable context-changed feedback, verified clearing of both active and committed drafts, and guarded Reopen console via replace. Preserve capability/nonempty/context checks and verify host authorization and current controller identity at dispatch. Add pending suppression and separate delivery/result feedback only through a verified correlated host channel. | No console delivery key or session/epoch comparison is shown beyond context invalidation. Adding an alert cannot implement those guarantees. Proposal 3: scroll_area · accept | console_text, review_line, n24–n27 | Use one vertical task region ordered access, field, review, Send, then supporting routes; retain the code block's horizontal reading path. Put task content first on constrained variants, keep exits fixed and reduce dominance of Diagnostics without shrinking its target. | Keeps the command and review accessible with long content without a second modal editor. Checks/uncertainties: Exercise 127-character commands, symbols, whitespace, empty lines, editing, cancellation and recommit with touch/adaptive entry, real keyboard, encoder, joystick and buttons. Verify exact review text and the final character through the code block's horizontal reading path. | Confirm only an explicit eligible Send issues one console_command with exactly screen.console_text. No send from Enter review, scrolling, navigation, restoration or reconnect. Test denied and uncertain outcomes without replay. | Check controller change during edit and review, stale committed line, replacement history, Diagnostics Back and the non-Pi firmware link. Do not substitute console_log quick commands or the 16-character keyboard; neither supports this exact raw-entry task. | Audit Universal Large eligibility at 800×600, 1024×600 and above; check task-first ordering, stable rail, full focus reveal, footer and pinned Send size. | No enabled console, dirty-state contract, verified delivery/reply history or qualifying workspace render is supplied. The existing code block's non-touch horizontal reading remains unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/console.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/console.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/console.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/console.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-29
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-29). Historic evidence; reconcile actual current revision before acting.

Manual console: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #console-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#console-2-1). Historic evidence; reconcile actual current revision before acting.

Make the command field the visual anchor: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Console access is the first decision. Center its short status above a more prominent command field, then center Diagnostics to match Send. Give narrow portrait and round displays more useful input and action space without moving the fixed Back and Stop controls. Keep the shortest displays inline and preserve the landscape action rail. On Universal Large, center the machine state and arrange progress horizontally so the percentage sits beside its label. The unpictured short and large defaults need render checks, as do populated commands, unavailable states, alarms, round-edge clearance and focus reveal. Persistent input labeling, a pen icon, the missing portrait title symbol and access guidance require changes outside the permitted fields. Check rail continuity with companion destinations and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Manual console: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../docs/research/screen-reviews/universal-large/console.md). Historic evidence; reconcile actual current revision before acting.

# Universal Large console ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/console.md). SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. Alternate states and interactions need separate evidence. ## Browser initial 1280×720 desktop Both long command advisories lose their endings in the sidebar layout. The top stops after “automatic” and the bottom after “sending is not”. The empty field and disabled Send fit. Verify the shared console copy against the rebuilt wide layout. This is a historical browser frame. No action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `3cd69690639f93b32a9ca16d5120204bafda359d0ec7f27a4398a933c127c04d`. ## Rebuilt desktop reproduction The browser qualification bundle from remote receipt `c5c5fb18aa344e68bcd85477892558b6` reproduces both missing endings at the 1280×720 preset. Select Universal Large, open `console.yaml` through the harness, and wait for that runtime path and zero pending work. Use the disconnected fixture and leave Send untouched. PNG SHA-256 `26a722e5924c1a5c0b70e84dfbb126abc5964602926956a740b9ddd46687c6e6`. Both advisory nodes retain their complete text and declare word wrap in the authored definition. The final engine rectangles start at x=282 and measure 990×22.40625 each, the height of a single line. The sidebar reduces available width enough for the browser painter to wrap a second line, and the one-line rectangle clips it. Trace text measurement through the horizontal allocation for this layout before choosing where to fix it. Check an unrelated sidebar page with a similarly long advisory as a second consumer. The historical desktop [Z offset](z-offset.md) and [Machine configuration](machine-settings.md) frames show the same advisory clipping beside the sidebar. A source scan found 17 Universal Large authored routes with word-wrapped strings of at least 110 characters under a row ancestor. That scan identifies candidates for replay. It does not measure fit. The shared sizing path in `native/core/src/layout.cpp` initially measures the sidebar and main body at the row’s inherited width. Its early wrap-aware special case only handles text that is a direct row child. Final placement allocates the sidebar and main body narrower rectangles. Placement remeasures children marked for wrapping child flow, while the console body is a regular column containing word-wrapped text. The text therefore keeps its pre-allocation height. Verify the fix against both sibling width allocation and final scroll clipping so the corrected text height also updates scroll extent. The shared regression test in `packages/core/src/test/089-flex-wrap.test.ts` reproduces the failure deterministically. The 100 px row gives its body 56 px after the sidebar and gap, but the old engine allocates only 16 px of height to a string that needs 32 px. The layout source now requests a fresh subtree measurement when final placement narrows a body that contains wrapped text. The console, Z offset, and Machine configuration require matched replays against the rebuilt engine before the issue can be closed. The rebuilt WebAssembly module from remote receipt `0ad15ccd5c3144219d57596cfee089f5` matches the current engine source hash and the returned module digest. The complete flex-wrap suite passes all 15 cases, including the sidebar allocation and scroll regression. Matched pixels in the rebuilt browser remain pending. ## Verified desktop console repair The rebuilt browser bundle from remote receipt `4b865775f65043e894230cffd163163e` matches its archive digest. Replaying the same disconnected Universal Large console at 1280×720 gives both advisories 44.796875 px of height at their original 990 px width. The screenshot shows both second lines with no clipping. The empty field, disabled Send and fixed footer are visible. No console command was sent. The first grouped headless replay closed before capturing a settled frame. The isolated Snap Chromium replay completed. | State | PNG SHA-256 | | --- | --- | | Before | `26a722e5924c1a5c0b70e84dfbb126abc5964602926956a740b9ddd46687c6e6` | | After | `9b78ee53b25969045b6cce9e62cd5beb951ee09382df0209322d5a25c94dfa9b` | The research-led replay rendered 12 current Universal Large routes at 1280×720 in a disconnected Chromium fixture. It included Manual console, Z offset and Machine configuration plus all routes with an authored word-wrapped literal of at least 110 characters under a horizontal container. The nine additional routes were Fan, Discovery, Media setup, Laser material, Probe, Turning cycles, Heater presets, Spindle and Operation centre. No initially visible long word-wrapped text exceeded its allocated rectangle. The check leaves dynamically generated long text and text below the initial scroll boundary open. ### Historical Universal Large round initial viewport Browser replay JPEG SHA-256 `b61e7cf96f843f0b2485ad702b9093dfd1e8aec648bb58d07c5cd13d5af3d6f9` for universal-large. The title truncates to “Manual…”. The authorization advisory and command placeholder fit. The next control falls below the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
