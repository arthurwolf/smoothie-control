# Override controls — screen design history

**Source:** [override-overview.yaml](override-overview.yaml) · ID `laser-override-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a98fc89e409beee201f3ac1dc77fbfd2891b2b024c9bf3f5d0ed93fd5a04c896` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See one override's current value and open its adjustment.

- Root kind: `container`.
- Component/node kinds in current source: `button` (147), `machine_request` (98), `set_override` (98), `container` (65), `text` (49), `navigate` (35), `icon` (32), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override controls`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Reported override unavailable`, `50%`, `75%`, `100%`, `110%`, `125%`, `25%`, `Precision adjustment`, `Tools`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser power scale")`, `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser scale")`.
- Current variant roots: 13 selector records, including: `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`; `{"when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")) ?? false)"}`; `{"shape": "round", "max_width": 479, "min_height": 320, "max_height": 479, "priority": 37, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "shape": "round", "min_height": 160, "max_height": 319}`; `{"max_width": 479, "priority": 41, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")", "shape": "round", "min_height": 320, "max_height": 479}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || (parameters.override == \"speed\")"}`.

Authored navigation examples:
- Laser workflow > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Feed override] Override controls

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `override-adjust.yaml`.

Direct incoming source references (1, not a reachability claim): [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2449/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3827/−2436).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+230/−274).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+116/−92).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+18/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+258/−170).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 131. The visible Feed overview is not just a readout: its five percentage buttons issue immediate set_override requests, unlike the similarly styled draft presets. At 800×480 their tall disabled cells dominate the reported-unavailable line, and Precision adjustment is another large strip. The round 3+2 bank leaves a generous empty band. Micro fits all five compact labels; 640×172 has especially small pinned preset text. The reason the presets are pale is not established by missing telemetry alone. Proposal 1: stat · accept | n9 | Show a centered Reported stat with unit % only for a validated non-null current target observation; preserve controller precision. Use medium on 800 and round, small where it fits on the bar. Keep an inline text alternative at 144p or for precision exceeding the stat contract. | Makes the actual setting more prominent than the available requests without implying a dial range. Proposal 2: label · revise | Reported override unavailable / n11–n24 | Use a concise Request % group label where space permits, with target-specific accessible names such as Request feed 75%. Keep Reported status visibly separate, including Stale or No reading. Present the feed/speed editor link as Edit draft with its current argument and no dispatch. Preserve the absence of that link on flow. | Set now can imply successful immediate application rather than a request, and adding a separate heading above every bank costs valuable micro space. Proposal 3: stack · accept | 50% through 125% | Keep separate guarded buttons in balanced stretch rows, equal grow/basis zero and visible gaps. Center the 3+2 round bank vertically with measured minimums; distribute spare 800px height toward the report and spacing. Refit the tiny bar captions page-wide. Preserve the four speed choices 25/50/75/100 and the five feed/flow choices. | Improves legibility and hit separation without imposing selected-state semantics. Proposal 4: alert · accept | override-blocked / n7 | Use a small nonclosable inline alert for conflicting flow/speed support, denial, not sent or uncertain delivery. Retain pending suppression, distinct accepted status and independent live report. Display a verified reason for any additional runtime lock rather than inferring it from color. | Reduces blind retries and clarifies why pale preset buttons cannot be used. Proposal 5: empty_state · accept | unavailable-reason | For the profile fallback only, center the reason and one action to configuration on error or Available tools otherwise. Keep parameter title and fixed exits; do not bypass this state. | Provides recovery without presenting inactive command choices as actionable. Checks/uncertainties: Test feed and flow 50/75/100/110/125 and speed 25/50/75/100. Require the actual target-specific supported range and percent-unit contract; do not infer a 0–100 maximum for feed from the laser choices. | Check known zero, fractional readings up to and beyond stat's three-decimal limit, stale/invalid values, matching-report suppression and report changes while focused. Retain exact formatted text when necessary. | In isolated request traces check each button's general and specific capability, flow/speed mutual exclusion, pending lock and authorization; verify one correct set_override only on activation. Preserve uncertain versus acknowledged outcomes and no replay after reconnect. | Check Precision adjustment→override-adjust.yaml for feed/speed, profile fallback discovery/extensions, long translated captions, keyboard, joystick, encoder, two-button and touch access at all four sizes. | The simulated Feed view does not show the lock reason, reported values or speed/flow profiles. A button_group cannot preserve individually changing enabled flags through literal items. The historical slider proposal here and on Tune would change immediate preset semantics and duplicate the guarded editor.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #override-overview-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#override-overview-3-1). Historic evidence; reconcile actual current revision before acting.

Turn the narrow preset strip into a vertical percentage ladder: 75% · 30 × 279 → 166 × 90 px The immediate decision is whether to keep the reported override, choose a preset or adjust precisely. On the 172 × 640 portrait display, give each preset a full-width row with room for its physical key hint. Allocate most available height to the ladder and keep precision adjustment compact. On round displays, center the wrapped presets and give five-choice groups a balanced three-plus-two arrangement at the pictured size. Keep four-choice groups compact. On rectangular panels, let the preset row take more of the available space than precision adjustment and remove the Universal height caps that strand space above Back and Stop. Preserve the short landscape action rail and inline controls. Center unavailable explanations without centering scrolling containers. The supplied images show reported feed at 100% only. Flow, speed, unavailable states, smaller round roots, unpictured panel sizes, hint clearance, focus reveal and observation refresh remain unverified. Check valid preset limits and device coverage separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Companion destination frames are needed to judge rail movement. No behavior, wording or routing changes are included.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../docs/research/screen-reviews/laser/override-overview.md). Historic evidence; reconcile actual current revision before acting.

# Override overview Source is `examples/interface-sets/laser/override-overview.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `bc7502a5ed4ca1be73d3c306c92640e095188b0304992ebd975066004f1f01ab`). Precision adjustment, unknown reported percent and the 50% button fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `4c108eeb86f669ee01ef3854cdf01303d127d439d6e164a319c1b9bb1df7c183` for laser. The initial viewport is byte-identical to the frame documented in the [prusa feed review](../prusa/feed.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `c9d2dcb3c0659dd5f7b913778067d9695b204f61a7f400bedf33a0d3d14fe5ca` for laser. The initial viewport is byte-identical to the frame documented in the [marlin override-overview review](../marlin/override-overview.md). Interaction is tracked separately.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
