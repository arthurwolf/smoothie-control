# Axis positions — screen design history

**Source:** [axis-info.yaml](axis-info.yaml) · ID `universal-axis-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `945ef5471d2c90f407eabcdbea26a94c7dfbc8d8ef94df4756c536a1c55ade2b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only overview of axis positions and homing state, with the current job and its progress.

- Root kind: `container`.
- Component/node kinds in current source: `text` (133), `container` (84), `button` (63), `navigate` (49), `back` (7), `banner` (7), `machine_request` (7), `refresh_status` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Axis positions`, `Position is stale`, `X machine`, `Reference not reported`, `Y machine`, `Z machine`, `A machine`, `B machine`, `C machine`, `Refresh`, `Back`, `Stop`, `Axis readings`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Axis positions] Axis positions
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Axis positions] Axis positions

Outgoing authored navigation targets (sample): `shared/machine-v1/information/observe-axis.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-center.md](coordinate-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1332/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3658/−773).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+87/−243).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2520/−379).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+204/−256).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4024/−6195).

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

Catalogue case 466. The supplied simulated data shows Position is stale alongside numeric X/Y/Z/A readings of 10/20/30 mm and 40 degree. That combination needs investigation, not an assumption that every number is fresh. At 800×480 reference text is visibly cut at the right edge of the cards; at 360 and 256×144 reference text runs out of its cell, independently of scrolling. The 640×172 bar leaves Refresh at the bottom edge. Historical diagnostics/axis-info definition_list and key_value proposals differ materially: definition_list needs a separately populated state array, whereas each current axis is independently mapped and conditionally visible. A table, gauge or history chart does not fix the missing validity and width checks. Proposal 1: banner · accept | position_stale | Maintain a small, nonclosable warning for stale visible machine-axis observations. Extend the predicate to eligible mapped A/B/C as well as X/Y/Z, respecting actual profile filtering. Use the safe round column and a short message such as Position stale. Do not clear the warning merely because Refresh was accepted. | Flags stale rotary data and avoids a warning triggered solely by a hidden axis; a global warning still needs local identification. Proposal 2: label · revise | n10 | Use existing primitive text where centering/wrapping is required. Require known, non-null observations and a verified unit before formatting; resolve controller_length explicitly or show Unit unavailable, never an unqualified stale value. Give each axis a local Stale/No reading alternative and use short complete homing distinctions with wrapping where needed. Keep full frame-specific accessible names. | The current controller_length fallback can bypass known validity. A library label expands to a growing text child without explicit text alignment or wrap controls, so it cannot guarantee centered signed values or complete reference messages. Proposal 3: heading · accept | X machine | Use one centered Machine heading for the observation group or include the frame in the existing title, then label each eligible axis X, Y, Z, A, B or C. Retain machine-frame identity in accessible names and preserve the compact rotated title where needed. | Recovers repeated caption width for signed values without confusing machine with work coordinates. Proposal 4: stack · accept | n33 | At 800 use equal-width, measured axis columns containing the related value, full reference state and corresponding observation push directly beneath. Reduce passive padding before reducing action gaps. On 640 use available width to align values and actions and release room for Refresh; grow only the visible columns and remeasure fixed icon sizes. | The detail action is visibly tied to its reading rather than a distant detached row; compact grouping increases usable reading space. Proposal 5: key_value · accept | n14 | On round and narrow roots trial a compact inline pair per configured axis with a foreground signed value and unit, plus a short reference label in the same measured row or immediately below it. Keep primary axes first, with no numeric fallback for missing observations. Do not reduce all rows to fit extra rotary axes. | Gives the number its own space instead of merging it with an abruptly clipped reference sentence. Proposal 6: scroll_area · revise | n39 | Retain or replace exactly one vertical owner for excess rows, with measured trailing clearance and a named region. Keep the original Refresh action and delivery captions outside where possible. Treat configurable observation starting near one second as a host requirement only after transport support, load and freshness behavior are verified; do not add speculative polling. | The existing overflow may already be continuous, and scroll_area's optional fade is a 20 px overlay rather than guaranteed focus clearance. An automatic data source is not demonstrated. Proposal 7: banner · additional | position_stale | Where the package supplies a verified information icon and explanatory destination, use the banner icon and a short Help action through events.action; retain warning tone and the complete visible-axis stale predicate. Otherwise keep the plain warning. | Makes a stale observation distinguishable and actionable without an invented route or a color-only indicator. Checks/uncertainties: Use zero through six axes, remapped IDs, X/Z-only lathe, hybrid, independently stale A/B/C and hidden axes. Compare machine_axes and homed against the literal observe-axis x–c pushes. | Check exact signed values, zero, rotary units, missing data, all reference states and first-view primary axes. Test Refresh pending, not_sent, uncertain and actual fresh snapshots, not acknowledgment alone. | Exercise touch, wheel, encoder, arrows, joystick and buttons through offscreen details and Refresh, return and resize. Keep this read-only and leave Live inputs untouched. | The stale banner/readings discrepancy cannot be resolved from the fixture. Job/progress content mentioned in notes, observation support, help assets and hardware font fit are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/axis-info.yaml 6 13.2 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/axis-info.yaml 8 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/axis-info.yaml 7 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #axis-info-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#axis-info-0-3). Historic evidence; reconcile actual current revision before acting.

Give each axis a readable lane: Layout changes · align, basis, direction, gap, grow, justify, min height, padding, text align, wrap The immediate decision is which machine position to inspect and whether its homing state is known. Back and Stop remain accessible. On round and narrow portrait displays, replace the clipped four-across readings and empty middle with full-width axis cards. Round cards use compact horizontal lines, while portrait cards retain three lines and gain larger values. On rectangular panels, center the axis controls beneath the readings and give Refresh less visual weight. On short landscape bars, reclaim vertical space for the clipped homing line. The 144p layout gains space inside each card without stacking its controls. Long signed values, six-axis configurations, stale data, round-edge clearance and the unpictured short-height roots still need rendered checks. The smallest displays may require scrolling. Verify why the lathe shows four readings but only two active axis controls, whether Refresh obtains fresh observations, and whether the portrait title can regain its missing symbol. Request companion frames for the large navigation rail and check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No data, bindings, routes or safety behavior change.

### Historical comparison or proposal — astra-screen-design.html #axis-info-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#axis-info-0-6). Historic evidence; reconcile actual current revision before acting.

Give each axis a readable lane: Now fully in view — Home unknown, Home unknown, Home unknown, Home unknown The immediate decision is which machine position to inspect and whether its homing state is known. Back and Stop remain accessible. On round and narrow portrait displays, replace the clipped four-across readings and empty middle with full-width axis cards. Round cards use compact horizontal lines, while portrait cards retain three lines and gain larger values. On rectangular panels, center the axis controls beneath the readings and give Refresh less visual weight. On short landscape bars, reclaim vertical space for the clipped homing line. The 144p layout gains space inside each card without stacking its controls. Long signed values, six-axis configurations, stale data, round-edge clearance and the unpictured short-height roots still need rendered checks. The smallest displays may require scrolling. Verify why the lathe shows four readings but only two active axis controls, whether Refresh obtains fresh observations, and whether the portrait title can regain its missing symbol. Request companion frames for the large navigation rail and check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No data, bindings, routes or safety behavior change.

### Historical comparison or proposal — astra-screen-design.html #axis-info-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#axis-info-0-4). Historic evidence; reconcile actual current revision before acting.

Give each axis a readable lane: Layout changes · direction, min height, padding, text align, text role, wrap The immediate decision is which machine position to inspect and whether its homing state is known. Back and Stop remain accessible. On round and narrow portrait displays, replace the clipped four-across readings and empty middle with full-width axis cards. Round cards use compact horizontal lines, while portrait cards retain three lines and gain larger values. On rectangular panels, center the axis controls beneath the readings and give Refresh less visual weight. On short landscape bars, reclaim vertical space for the clipped homing line. The 144p layout gains space inside each card without stacking its controls. Long signed values, six-axis configurations, stale data, round-edge clearance and the unpictured short-height roots still need rendered checks. The smallest displays may require scrolling. Verify why the lathe shows four readings but only two active axis controls, whether Refresh obtains fresh observations, and whether the portrait title can regain its missing symbol. Request companion frames for the large navigation rail and check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No data, bindings, routes or safety behavior change.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../docs/research/screen-reviews/universal/axis-info.md). Historic evidence; reconcile actual current revision before acting.

# Universal axis info ## Browser initial 256×144 Four axis links fit. Another item starts below the scroll edge. Validate selected-axis and capability variants separately. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `f8101ae2863c70bddef434d6b9b74284a2e9e208de6d5511da3201c7d93a3a73`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay X, Y and Z links fit. Further items require scrolling. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `64a5f9e72a4cb31cd6c6988acc0f277ac0456b9427d895b63e3fb8a50da106e6`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 Four axis links and most readouts fit. The marker indicates further readings. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `7ead78ca0a93983ec58997490e661e5cf9c6a0ff595ce4ffef6e751627880dbf`. Viewed in the desktop overview. No active controller. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R15 astra-465-3: isolated comparison
Name the frame in the rectangular heading and retain the existing circle and bar captions. 3/3 matching static pairs. Intentional unchanged circle. Stale indication and exact X/Y/Z/A readings remain. Machine positions fits, but preexisting axis-caption clipping and truncated degree values remain. Machine positions clarifies frame; current exact readings and actions remain. Removing redundant axis caption text needs a separate trial. No production change or workflow approval. Baseline `f55bcbadc5527718d3f325c3d466c78bb6b0260375a1a708ffd47673392b62b8`; draft `8b1c41a6eeb79c6a001a20685a24c91d2b8d8d9b8f6e3910944501b00ccf804f`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-465-3).

### 2026-12-25 R26 astra-465-2: isolated comparison
Only passive bound text wrapping, max-lines and measured text roles. Exact nodes, layouts, data bindings, guards, all navigation/typed events, and wording retained; no change to data validity or machine behavior. 3/3 matching static pairs. Pixel-identical round; negative X, Y No reading, rotary A and reference tags already fit. Configured-but-absent Z does not render. Bar values become smaller and left-aligned, with no necessary fit gain; original is clearer. Refresh remains partly below fold. Pixel-identical wide; original already displays X, Y No reading and A values with reference tags. No production change or workflow approval. Baseline `f55bcbadc5527718d3f325c3d466c78bb6b0260375a1a708ffd47673392b62b8`; draft `07b1530702a0505c5bdb32d62d6e37f4b446fccc61f38c4982219e74cf541a7e`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r26-astra-465-2).

### 2026-12-25 R28 astra-465-5: isolated comparison
Passive axis facts only: wrapped known/stale/missing readings, foreground measured text and reference tag to primitive text. Exact binding expressions, IDs, guards, typed actions and source wording retained. No coordinate resolver change, no machine actions. 3/3 matching static pairs. Pixel-identical; all four values already fit in existing compact rows. Full signed X and rotary A now fit, with missing/stale and reference texts retained. Refresh remains mostly below. Full long X and A unit text fit with smaller value role; preserve existing ordering and controls. No production change or workflow approval. Baseline `f55bcbadc5527718d3f325c3d466c78bb6b0260375a1a708ffd47673392b62b8`; draft `303c9d996434d5fd0db847b13ad52156a88e3c93e1105e47cccade197984c2ce`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r28-astra-465-5).
