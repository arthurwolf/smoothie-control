# Axis positions — screen design history

**Source:** [axis-info.yaml](axis-info.yaml) · ID `lathe-axis-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5607b53a82930267ed544fcd0efb5e11a9cdc945362e5987acc9bbde78212334` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only overview of axis positions and homing state, with the current job and its progress.

- Root kind: `container`.
- Component/node kinds in current source: `text` (133), `container` (84), `button` (56), `navigate` (42), `back` (7), `banner` (7), `machine_request` (7), `refresh_status` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Axis positions`, `Position is stale`, `X machine`, `Reference not reported`, `Y machine`, `Z machine`, `A machine`, `B machine`, `C machine`, `Refresh`, `Back`, `Stop`, `Axis readings`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions
- Lathe operating modes > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Axis positions] Axis positions
- Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Axis positions] Axis positions

Outgoing authored navigation targets (sample): `observe-axis.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-center.md](coordinate-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1332/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3429/−774).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+52/−194).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2461/−320).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+202/−254).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3865/−5937).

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

Catalogue case 144. This is a machine-frame inspection task, not a jog task. At 800×480 four readings occupy the width but every reference caption loses its ending; the X and Z detail buttons do not line up with their readings. At 360 the inline reference strings run into the right edge; at 256×144 they lose the distinction between unknown and negative. At 640×172 Refresh is below the scroll boundary. The warning alongside apparently current X/Y/Z/A numbers requires investigation, not removal. The supplied predicate covers XYZ only, and the controller_length fallback can bypass validity. Neither a static definition_list nor a table with decode-time rows solves independently filtered live axes. Proposal 1: banner · accept | position_stale | Drive the warning from stale validity of every actually displayed mapped machine-frame axis, not from hidden/unconfigured slots. Keep the warning nonclosable and provide per-axis attribution in the readings. Ensure the controller_length fallback never paints a stale number as current. | Resolves the strong warning versus plausible-looking values contradiction and catches rotary-only staleness. Proposal 2: label · revise | n10–n31 | Retain centered primitive text for the measured cells and wrapping reference rows. Resolve machine.machine_axes and machine.homed through the same configured ID, using lowercase only for an absent map. Check stale before any value branch; require known, nonnull data and an understood unit. Qualify controller_length explicitly rather than inventing mm. Keep three distinct reference strings and allocate their measured height. | label expands to a growing text child without authored wrapping, line-limit or centering props. The proposed two-line reference treatment cannot be guaranteed by replacing these nodes with labels. Proposal 3: heading · revise | Axis positions / X machine | Use the existing title position for Machine positions where consistent with the entry, or retain Axis positions and a single short Machine frame label over the group. Use heading only on roomy roots with align center and a measured level. Keep the bar's rotated primitive and meaningful axis/frame accessible names. | Another heading would consume scarce vertical space, and heading cannot reproduce the rotated title. Proposal 4: stack · accept | n9–n38 | Place configured primary X and Z together in equal-growth columns with their corresponding existing observation buttons directly beneath. Use a compact auxiliary row only for verified supported mappings. Reconcile the rendered Y with n34's unconditional suppression and verify A detail support before adding or removing routes. Reduce passive padding before shrinking type. | Makes primary lathe readings easier to compare and exposes the relationship between an observation and its detail action. Proposal 5: scroll_area · accept | Axis observations / n39 Refresh | Reserve title, warning and fixed navigation first; keep primary readings initially visible and use one continuous labeled overflow region for remaining observations and actions. Preserve Refresh as an explicit refresh_status fallback, disable duplicate pending requests and keep outcome text visible. Request supported configurable observation updates separately rather than assuming them. | Makes Refresh and later axes reachable on the micro and bar without compressing the overview. Checks/uncertainties: Compare pure X/Z, absent versus partial maps, mixed-profile Y, A/B/C and no eligible axes. Trace B/C through observe-axis.yaml before treating their detail links as correct. | Exercise stale-to-known changes independently per displayed frame, zero, negative, unknown unit and null values. Check banner attribution, reference wrapping and numeric precision in both themes. | At all four sizes verify continuous touch/wheel reading, encoder and two-button reveal including Refresh, one refresh_status per activation, pending, not sent, uncertainty and restoration on Back. Detail and Stop pushes must not actuate. | Container visibility, actual selected roots, automatic observation support and the source of the pictured warning/value disagreement are not established by these excerpts.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/axis-info.yaml 3 34.2 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/axis-info.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/axis-info.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s6
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s6). Historic evidence; reconcile actual current revision before acting.

Axis positions: A measuring rule marks a readout. The four axis readings remain together above the movement links, distinct from the arrows used to jog.

### Historical comparison or proposal — astra-screen-design.html #axis-info-2-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#axis-info-2-3). Historic evidence; reconcile actual current revision before acting.

Give each axis a readable lane: Layout changes · align, basis, direction, gap, grow, justify, min height, padding, text align, wrap The immediate decision is which machine position to inspect and whether its homing state is known. Back and Stop remain accessible. On round and narrow portrait displays, replace the clipped four-across readings and empty middle with full-width axis cards. Round cards use compact horizontal lines, while portrait cards retain three lines and gain larger values. On rectangular panels, center the axis controls beneath the readings and give Refresh less visual weight. On short landscape bars, reclaim vertical space for the clipped homing line. The 144p layout gains space inside each card without stacking its controls. Long signed values, six-axis configurations, stale data, round-edge clearance and the unpictured short-height roots still need rendered checks. The smallest displays may require scrolling. Verify why the lathe shows four readings but only two active axis controls, whether Refresh obtains fresh observations, and whether the portrait title can regain its missing symbol. Request companion frames for the large navigation rail and check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No data, bindings, routes or safety behavior change.

### Historical comparison or proposal — astra-screen-design.html #axis-info-2-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#axis-info-2-4). Historic evidence; reconcile actual current revision before acting.

Give each axis a readable lane: Layout changes · direction, min height, padding, text align, text role, wrap The immediate decision is which machine position to inspect and whether its homing state is known. Back and Stop remain accessible. On round and narrow portrait displays, replace the clipped four-across readings and empty middle with full-width axis cards. Round cards use compact horizontal lines, while portrait cards retain three lines and gain larger values. On rectangular panels, center the axis controls beneath the readings and give Refresh less visual weight. On short landscape bars, reclaim vertical space for the clipped homing line. The 144p layout gains space inside each card without stacking its controls. Long signed values, six-axis configurations, stale data, round-edge clearance and the unpictured short-height roots still need rendered checks. The smallest displays may require scrolling. Verify why the lathe shows four readings but only two active axis controls, whether Refresh obtains fresh observations, and whether the portrait title can regain its missing symbol. Request companion frames for the large navigation rail and check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No data, bindings, routes or safety behavior change.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../docs/research/screen-reviews/lathe/axis-info.md). Historic evidence; reconcile actual current revision before acting.

# Lathe axis info ## Browser initial 256×144 The synthetic profile exposes Z in the navigation list. An X machine readout with no value follows. Verify expected readouts using a lathe-specific axis fixture. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `ef488c4712d699eb4c5fa5860c6d7fe7c28fbd0c578ae3a89f1189099d06d13f`. No controller action was exercised. ## Browser initial 360×360 round The heading renders as “Axis…”. The frame predates the [shared two-line title repair](../shared-causes.md). Both X and Z choices fit. The first X machine readout is farther down. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `a577c5287c1b947801a4c40a676a51a2641390f98bad48f71248ccf9d96c0440`. ## Browser initial 1280×720 desktop The full title, X and Z choices, readouts and Refresh axes fit in the initial viewport. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `5c6079314b130fe36a2ef83e92a03cad6ec96f169beaace38da3f7850198e2ce`. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R14 astra-143-3: isolated comparison
Name the machine-coordinate frame on rectangular headers; leave bar and round labels intact. 3/3 matching static pairs. Intentionally unchanged circle: Axis readings, stale banner, all four sample readings and X/Z controls remain. Machine positions fits, but axis captions already clip in both versions; the heading is not a fix for the micro layout. Machine positions clearly names the frame; stale banner, exact values and navigation retain position. Candidate for rectangular title only. No production change or workflow approval. Baseline `a119c7047366337832d734d8d1920eed7a4309367deb2ac72f0f70d28ed620bf`; draft `d10c6bd7d22df2ca8115fa0de93eed0754e67b64bf0ab2cd31a0bc00ff225159`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r14-astra-143-3).

### 2026-12-25 R26 astra-143-2: isolated comparison
Only passive bound text wrapping, max-lines and measured text roles. Exact nodes, layouts, data bindings, guards, all navigation/typed events, and wording retained; no change to data validity or machine behavior. 3/3 matching static pairs. Pixel-identical round; negative signed X reading already fits. The absent Z axis is not rendered by this fixture, so two-axis readability is not proven. Bar candidate reduces value size and loses centered alignment; no new fit benefit. Reject bar typography, preserve original. Refresh remains partly below fold. Pixel-identical wide; negative X already fits. Missing configured Z does not render, so not qualified. No production change or workflow approval. Baseline `a119c7047366337832d734d8d1920eed7a4309367deb2ac72f0f70d28ed620bf`; draft `ca81405b3851aab3277282b3bff43b9d1d6f1fcbdf933232c9b7bc20df580bae`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r26-astra-143-2).

### 2026-12-25 · R22 R22-S16 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 5607b53a82930267ed544fcd0efb5e11a9cdc945362e5987acc9bbde78212334. R22-S16-F5: Axis positions X/Z, stale warning.; R22-S16-F8: Axis list.. See docs/research/shift-notes.html#ref-R22-S16, exact trace and actual capture. No production change or physical qualification.
