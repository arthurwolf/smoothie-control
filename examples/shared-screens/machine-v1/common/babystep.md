# Live Z adjustment — screen design history

**Source:** [babystep.yaml](babystep.yaml) · ID `machine-v1-common-babystep` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e2e75910e287d21ccf1bb6d793df41ee517230ebc14e9109485f5191dde4e6d9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Nudge the Z height in 0.01 mm steps while a job runs, typically to fix a first layer. Check the delivery status and the reported Z.

- Root kind: `container`.
- Component/node kinds in current source: `text` (53), `container` (42), `button` (28), `machine_request` (14), `set_babystep` (14), `back` (7), `navigate` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Live Z adjustment`, `Reported Z`, `Unavailable`, `Steps may not show here`, `Total adjustment`, `Not reported`, `Ready`, `Z 0.01 mm`, `Live Z scope`, `Back`, `Stop`, `Reported Z unavailable`, `Total adjustment · not reported`.
- Addressable binding references (sample): `(at(machine.capabilities, "babystep.during_job") ?? false) ? "Available during a job" : "Available only when Idle"`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 179, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 28}`.

Authored navigation examples:
- Marlin: Info screen > [Tune] Tune job > [Live Z adjustment] Live Z adjustment
- Printer: Printer dashboard > [Move] Manual movement > [Z offset] Home Z offset > [Live Z adjustment] Live Z adjustment
- Prusa: Home > [Control] Control > [Calibration and tests] Bed and calibration > [Live Z adjustment] Live Z adjustment

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [leveling.md](leveling.md), [tune-alt.md](tune-alt.md), [z-offset-alt.md](z-offset-alt.md).

Shared body for 4 explicit aliases: [marlin/babystep.yaml](../../../interface-sets/marlin/babystep.md), [printer/babystep.yaml](../../../interface-sets/printer/babystep.md), [prusa/babystep.yaml](../../../interface-sets/prusa/babystep.md), [smoothie-glcd/babystep.yaml](../../../interface-sets/smoothie-glcd/babystep.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2110/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+100/−157).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+24/−17).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+35/−14).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+806/−118).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/babystep.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ['examples/interface-sets/universal-large/babystep.yaml', 'examples/interface-sets/universal-small/babystep.yaml', 'examples/interface-sets/prusa/babystep.yaml', 'examples/interface-sets/universal/babystep.yaml', 'examples/interface-sets/smoothie-glcd/babystep.yaml', 'examples/interface-sets/printer/babystep.yaml', 'examples/interface-sets/marlin/babystep.yaml', 'examples/shared-screens/machine-v1/common/babystep.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.safe_load(open('examples/shared-screens/machine-v1/common/babystep.yaml'))
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 03:25 examples/shared-screens/machine-v1/common/babystep.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 72 32 ['shared/machine-v1/common/babystep.yaml', 'shared/machine-v1/common/connection.yaml', 'shared/machine-v1/commo...

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 180. The current Live Z adjustment screen has two distinct facts: Reported Z 30 mm and Total adjustment Not reported. The latter is not a second sensor value or a sum of accepted nudges. At 800×480 it currently competes with measured Z in equally large type. The 360 circle has large, equal signed actions; 256×144 fits both signs, the caveat and total in a small space; the bar uses available height well with a fixed exit rail. Live Z unsupported is a simulated state, not evidence that babystepping is universally unavailable. z_control and axis_jog_steps would issue jog rather than set_babystep and must not replace these controls. Proposal 1: key_value · accept | total-adjustment-name / n12 | Use a foreground inline Total adjustment / Not reported pair on the wide panel; retain compact wording where width is limited. Give the reported value visual priority. Never sum requests locally. | Reduces the prominence of missing information without suggesting an actual offset. Proposal 2: stack · accept | reported-z-name / n7 / reported-z-step | Use a centered column with small gap for the measured Z and caveat above the step row; on 144p use a compact two-line group. Require a non-null known mm observation for the numeric display and caveat. | Prevents reading the position as accumulated adjustment; costs a line above the buttons. Proposal 3: label · revise | n8 | Keep the centered foreground readiness text, distinguish stale from absent or wrong-unit Z, and show pending instead of Ready. Preserve all existing capability, connected, timestamp, Idle/job and during-job branches. Confirm nonnull Z and a resolved stable Z mapping are guaranteed by the contract; otherwise fail closed in the actual action checks as well. Use separate measured disabled button borders. | The current ready expression omits the pending condition and, like the command predicates, does not explicitly exclude a known-but-null Z or a missing ID in a partial axis map. A label alone cannot repair a mismatch between readiness and eligibility. Proposal 4: alert · revise | n5 | Use mutually exclusive nonclosable warning/error alerts for uncertain and not_sent on roomy roots; use the existing wrapping status line with corresponding tone on compact roots when necessary. Keep pending and Request accepted distinct from the measured Z and total. Preserve the short existing caveat only with valid known mm data. | A 36 px minimum alert plus its padding could displace the two primary buttons on 144p. Acknowledgment must be concise state, not explanatory prose. Checks/uncertainties: Check Marlin, Printer, Prusa, Smoothie GLCD and direct shared entry, preserving each caller's Back, focus and shell behavior. | Use zero, negative, null, stale, non-mm and remapped Z. Exercise Idle with excluded job states, Run/Hold substates, paused Idle and both capability flags. Check denied and ambiguous delivery, rapid taps and new controller epoch. | In nonactuating traces verify only one mapped set_babystep delta −0.01/+0.01 per deliberate activation, never a jog or locally accumulated result. Test touch, encoder, joystick and buttons with the full signed accessible names. | No enabled, pending or stale render is supplied. There is no demonstrated total-adjustment telemetry or guarantee of non-null known readings.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/babystep.yaml: 3.49-inch bar, landscape marlin/babystep.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/babystep.yaml: 3.49-inch bar, landscape printer/babystep.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/babystep.yaml: 3.49-inch bar, landscape prusa/babystep.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/babystep.yaml: 3.49-inch bar, landscape smoothie-glcd/babystep.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/babystep.yaml: 2.41-inch marlin/babystep.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/babystep.yaml: 2.41-inch printer/babystep.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/babystep.yaml: 2.41-inch prusa/babystep.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/babystep.yaml: 2.41-inch smoothie-glcd/babystep.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/babystep.yaml: 1.85-inch round marlin/babystep.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/babystep.yaml: 1.85-inch round printer/babystep.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/babystep.yaml: 1.85-inch round prusa/babystep.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/babystep.yaml: 1.85-inch round smoothie-glcd/babystep.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/babystep.yaml: 3.49-inch bar, portrait marlin/babystep.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/babystep.yaml: 3.49-inch bar, portrait printer/babystep.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/babystep.yaml: 3.49-inch bar, portrait prusa/babystep.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/babystep.yaml: 3.49-inch bar, portrait smoothie-glcd/babystep.yaml 2 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-9
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-9). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/babystep.yaml: Live Z adjustment: Live Z resolves the configured vertical axis and can stay available during a reported hold when the profile permits adjustment. The reading is labeled as reported position. Session transcript line 23389. Live Z adjustment uses the configured Z axis and remains available during a controller-reported hold when the profile allows in-job adjustment. Before route examples/interface-sets/prusa/babystep.yaml · source SHA-256 7151798db528a4a63b059f20a51716e572690fcbf4d4d689de9001f652767354 After route examples/interface-sets/prusa/babystep.yaml · source SHA-256 11b63a0d424c5306f8a1719d6a9120033cf16a4036f59ce734e7420a2e7f9fb2

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../../docs/research/screen-reviews/marlin/babystep.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/babystep.yaml: # Live Z adjustment Historical round browser first frame at 360×360 with the synthetic profile (JPEG `dadbfac3db835efdaa3e161b8b68df0c3059e1643ea45fd450143994d0de2d85`). The historical title truncates, while the adjustment warning and both signed 0.01 mm labels fully fit. Both options were left untouched. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/babystep.md#browser-initial-256144-compact). SHA-256 `ee8f675415c2cc3c2e4617782a6ab1c1ac984140efd869eb5b014e705ac17eab`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/babystep.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `f451cfa098d901d5011600d468273a6c067c308908cad1879e394bd84fedecf8`.

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../../docs/research/screen-reviews/printer/babystep.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/babystep.yaml: # Printer babystep ## Browser initial 256×144 Both signed adjustments and the clearance warning fit. This is a visual check with no activation. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `eaa1d9ca0af0e0b1cc36be6d2e78f1e7d817d438a56402d6679d20940bc4bc37`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay Both signed controls fit with the clearance advisory and fixed footer. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `237aaff7a0a33b9ba2b5634d0f11e4c04413655faf5e1517efb979e10e5527c2`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 Both signed controls and the full clearance advice fit. The two movement controls stretch across the whole panel. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `c99e56d67e03411f426da5121c2a81d1f36f22ef61da439a7b8c6f016b5dfdfa`. Viewed in the desktop overview. No active controller.

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../../docs/research/screen-reviews/prusa/babystep.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/babystep.yaml: # Live Z adjustment Historical round browser first frame at 360×360 with the synthetic profile (JPEG `1a922fd3d920345707c029eb2b93b466e823cb01eea20a5258dca3e05e09ee93`). The historical title truncates, while the adjustment warning and both signed 0.01 mm labels fully fit. Both options were left untouched. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/babystep.md#browser-initial-256144-compact). SHA-256 `ee8f675415c2cc3c2e4617782a6ab1c1ac984140efd869eb5b014e705ac17eab`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/babystep.md#historical-desktop-motion-and-operation-review). No control was activated. JPEG SHA-256 `f451cfa098d901d5011600d468273a6c067c308908cad1879e394bd84fedecf8`.

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../../docs/research/screen-reviews/smoothie-glcd/babystep.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/babystep.yaml: # Live Z adjustment Historical round browser first frame at 360×360 with the synthetic profile (JPEG `1a922fd3d920345707c029eb2b93b466e823cb01eea20a5258dca3e05e09ee93`). The historical title truncates, while the adjustment warning and both signed 0.01 mm labels fully fit. Both options were left untouched. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 256×144 compact The sign and clearance warning wraps to two readable lines. Both signed step labels fit in their rows, with clear space above the fixed footer. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `ee8f675415c2cc3c2e4617782a6ab1c1ac984140efd869eb5b014e705ac17eab`. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. The signed Z increments and clearance warning fit. No control was activated. JPEG SHA-256 `f451cfa098d901d5011600d468273a6c067c308908cad1879e394bd84fedecf8`.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M154/M155/M156 cloud replay
Thirteen native runtime viewport/family cases show mapped Reported Z, the steps caveat and separate total adjustment (not reported). In two tiny 256 × 144 layouts capability scope is entirely clipped when Ready. Isolated proposal adds scope to the existing Ready line; both show it and preserve Idle-only blocking, all recorded controls and bounds. No motion activation or shared YAML edits. [Runtime replay and exact patch](../../../../docs/research/shift-notes-iris-20261224/M154-M156-LIVE-Z-CLOUD-20261229.json). M155 point-of-choice navigation and visual/hardware evidence remain pending.
