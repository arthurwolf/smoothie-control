# Printer dashboard — screen design history

**Source:** [home.yaml](home.yaml) · ID `printer-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f35fd0f5a8d0823792b00249414826674fc7c3048a161f300ee6dd63cd8d5989` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The start screen of this interface, showing machine state and the main tasks. Check that the most frequent actions are obvious.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (77), `container` (64), `button` (63), `text` (23), `line` (8), `icon` (7), `canvas` (2).
- Current visible labels from authored roots (sample, not a render): `Printer dashboard`, `Printer`, `MACHINE STATE`, `Waiting for status`, `Static printer illustration, not a live preview`, `Prepare`, `Files`, `Files on the controller`, `Job`, `Current job`, `Move`, `Move axes`, `Hotend`, `Build plate`, `Heater configuration unavailable`, `Settings`.
- Addressable binding references (sample): `machine.interface_profile.status == "ready" ? "No heaters configured" : "Heater configuration unavailable"`, `(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for status" : text(machine.machine_state)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Printer dashboard is the start screen of this interface.

Outgoing authored navigation targets (sample): `print-preflight.yaml`, `shared/machine-v1/jobs/file-browser.yaml`, `job.yaml`, `shared/machine-v1/common/motion-alt.yaml`, `shared/machine-v1/outputs/with-extruder/heater-presets.yaml`, `heaters.yaml`, `settings.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1314/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−7).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2801/−731).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+61/−167).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+33/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+7/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1385/−978).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-11 · Session input (authorship unverified), Claude 77cc14e8-bec4-4bc6-b71e-03c6505d04bc item e4667514-aab6-4dda-afeb-b8f0a80182c8: me file or live themes) before choosing. ## 5. Problem Solving / findings on the user's centering complaint - Investigation so far (evidence): In `docs/component-set-gaps-report/case2-before.svg` vs `case2-after.svg` (printer/home.yaml at round-360), tile rect positions are identical; only label text y changed (e.g. "Prepare" 117.1→137.6; "Setup" x 138.6→146.2, "Stop" 221.4→229.0). Cause is a **report-drawing artifact**: report.py's `draw()` draws text at the centre of the node's `label_box` (node[8]) when present, else the button box, and draws NO icons. The old engine had no l
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; python3 /media/arthur/tmp/smoothie-control-shift-fixes/t2.py root examples/interface-sets/printer/home.yaml | cut -c1-260 | head -14; rg -n "bed_frame|machine-drawing|illustration" examples/interface-sets/*.py | cut -c1-200 | head; rg -n "short_text" native/core/src/layout.cpp native/core/src/*.hpp native/core/src/content_decode.cpp | cut -c1-260 | head

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 244. At 800×480 the Printer title, left-aligned MACHINE STATE/Idle and decorative diagram consume a band above a useful Prepare/Files, Job/Move, Hotend/Bed grid. The 360 circle has notably small captions inside spacious upper tiles. At 256×144 all routes fit but are shallow. At 640×172 Settings is only partly visible at the body edge; this could be continuous overflow rather than inaccessible clipping. The idle fixture does not establish the active Job layout or configured machine identity. Proposal 1: heading · revise | n4 Printer | Verify the actual host identity channel first. Bind heading.text to that name with a truthful Printer fallback on fitting top-title roots, align:center and the admitted Home icon. Preserve the compact/rotated primitives. Audit the entry-only smoothie:requires-controller extension without adding descendant connection logic. | No configured-name binding is supplied; heading has no rotated-text or short_text prop, and its h1 icon consumes 28 px. Proposal 2: label · revise | n9/n10 MACHINE STATE and n6 compact | Retain or use centered primitive text for the actual state, normalize null/empty/unknown/Unknown consistently, and use foreground role appropriate to each root. Remove the redundant caption and diagram only where a measured task gain follows; keep urgent supplied state distinct from job state. | label expands to a growing text child without a text_align prop. Replacing the centered state with a full-width label does not ensure centered paint. Proposal 3: stack · accept | Prepare/Files/Job/Move/Hotend/Build plate/Settings | Use equal grow and zero basis on peer task cells with measured minima. Center icon and caption together, enlarge the tiny round contents under page-wide fitting, and on the short bar redistribute row heights so Settings is a complete target when possible. Keep exits fixed. Preserve conditional heater routing and label distinct stale, missing or invalid-unit readings. | Makes Settings discoverable and uses spare round tile space rather than shrinking touch targets. Proposal 4: scroll_area · revise | Settings | First reclaim decorative height and fit visible rows. If needed retain or replace the single body scroller with a labeled vertical fill area, fade:false, nonshrinking rows and existing runtime cue; retain external identity/state and exits. | The bar already shows an overflow cue. scroll_area does not itself provide a configurable scrollbar and its default fade can obscure Settings. Proposal 5: tag · additional | n16-active and compact Job alternatives | Only if the active caption cannot fit, use a short passive state tag beside the still-labeled Job button on roomy roots. Validate known non-null percent-unit values in 0–100 before displaying a percentage; otherwise retain the reported job state. | Avoids showing invalid progress as a trustworthy job percentage without removing the route. Checks/uncertainties: Check the seven active states and transitions, zero/100/missing/stale/out-of-range percent; only one Job alternative is visible and focus does not activate its replacement. | Check profile output IDs, Celsius zero, wrong unit, no heaters and multiple devices. Preserve direct preset versus heaters.yaml branching and both heater arguments. | Compare all four roots, long captions, physical hints, light/dark and mirrored layouts; reach Settings by touch, wheel, arrows, encoder, joystick and two buttons. Confirm all pushes including Stop remain navigation. | Verify system recovery blocks interaction and returns without replay. | Configured identity source, entry marker, actual scroll reach and active-job geometry are not established by these examples.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape printer/home.yaml 4 33.6 x 5.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/home.yaml 2 23.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch printer/home.yaml 2 52.4 x 6.1

### Historical comparison or proposal — astra-screen-design.html #home-1-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#home-1-3). Historic evidence; reconcile actual current revision before acting.

A readable machine at a glance: Prepare · 79 × 254 → 166 × 120 px Home should answer whether the machine is ready, what is happening and where to go next, with Stop always available. Center standalone states, turn the very tall narrow action grids into full-width rows, and pair Progress with its percentage. Give the round Prusa menu four equal, shorter rows so Tune and More clear the footer. Reclaim space for coordinates on Hybrid and compact Universal Large, and give the milling work-position line greater prominence where width permits. Preserve short-panel inline controls, scrolling, focus, bindings and exit rails. The narrower layouts trade some tile height for label width and readable values. Unpictured roots and larger displays were assessed from outlines only. Verify signed decimal readings, long filenames, populated devices, alarms, unsupported states and focus reveal after rendering. Request companion destination frames to check rail movement. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Flag Marlin’s redundant Info screen title, its missing portrait title symbol, ambiguous missing-reading dashes, observation refresh, device coverage and combined-axis capabilities for separate review. No behavior or wording changes are included.

### Historical comparison or proposal — shift-notes.html #iris-screen-517b32c38e2d756d3c979b40
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-517b32c38e2d756d3c979b40). Historic evidence; reconcile actual current revision before acting.

Hotend unit breaks across lines on the round panel: home.yaml → home.yaml · synthetic-connected-idle-v1 · material-dark Observed: 360 circle: Hotend 24 and °C wrap onto separate lines while Bed 22 °C fits. Bottom Back/Home/Stop occupy a narrow chord; Stop text is already cut to ellipsis. All four central destinations are visible. Recommendation: Keep heater label, value and unit as a compact paired reading; preserve explicit Stop entry and physical key hints. Compare 240/360/480 round panels, check real hit rectangles rather than screenshot-only claims. Component: temperature_view · candidate; verify compact renderer. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-b6cf68572e3c3c1283221f38
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-b6cf68572e3c3c1283221f38). Historic evidence; reconcile actual current revision before acting.

Tiny printer dashboard keeps both heater readings readable: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: At 256×144, all four destinations, heater values and Settings fit with short labels. Stop is ellipsized; the temperature rows are considerably clearer than the wrap seen on the larger round variant. Recommendation: Retain compact temperature pattern; test focus/physical keys and confirm stop label and targets in the round layout. Component: temperature_view. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/printer/home.md). Historic evidence; reconcile actual current revision before acting.

# Printer home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `710eb7e1dc7f33176fd3f01e750186be32eb6f25d7d98f6d5c90974198245400`. The title and four primary actions fit. The first temperature card starts near the bottom and its value is cut by the old scroll boundary. Check the present gutter and focus reveal on the card. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. ## Browser initial 256×144 The four primary and two footer actions fit. The round scene starts a row of cards at the scroll edge. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `045c19b535378b31a5ec16ade7c99b28903b6cfeb24f133ebd30bf2a267ba853`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay Four main actions and fixed footer labels fit. The first row of supplementary cards is only partially visible. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `7b13a72b8dcd5c7303a033f375fdaf0ec0683350fcacfb675dc90ff996addf04`. Synthetic fixture with no physical controller. Historical desktop Printer browser replay JPEG SHA-256 `35b1239af592381e09f244d447b9ab080eb82480c20950868fb950fbf92bb9f5`. Idle and four primary destinations fit. Missing temperatures retain their unit suffixes.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R25 R25-S1 actual operator navigation
Synthetic read-only browser preview printer, panel-landscape; staged YAML SHA-256 f35fd0f5a8d0823792b00249414826674fc7c3048a161f300ee6dd63cd8d5989. R25-S1-F1: Home shows cold 24°C hotend and 22°C bed.; R25-S1-F10: Home Prepare focus restored.. See docs/research/shift-notes.html#ref-R25-S1, exact trace and actual capture. No production change or physical qualification.


### X243H · Printer home: invalid progress units (2026-12-29)

On five initial screens, the candidate replaces “Job · 88%” with “Job running” for an invalid unit. The two valid-percentage screenshots match their originals exactly.

The smallest round screen still has an unwanted side effect: unrelated labels and icons resize in the initial view. Revealing Job with focus produces a clean comparison. Leave the maintained source unchanged.

- Original: `astra-243-5`; strict visual count 170/3017 unchanged.
- [Actual before/after report](../../../docs/research/shift-notes-iris-20261224/X243H-native-visual-20261229.html)
