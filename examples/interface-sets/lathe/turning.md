# Turning setup — screen design history

**Source:** [turning.yaml](turning.yaml) · ID `lathe-turning` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `754b1b63247e38467f623d41624e64f9d1fccc00b5f5aff669303d795168ead9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of lathe setup tasks (jog, spindle, tool, offsets, cycles).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (44), `back` (8), `text` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Turning setup`, `X · Radial`, `Z · Longitudinal`, `Workpiece origin`, `Tool selection`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 420, "min_height": 241, "priority": 26}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Turning setup] Turning setup
- Lathe operating modes > [Files] Files > [Review] Review job > [Turning setup] Turning setup
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Turning setup] Turning setup

Outgoing authored navigation targets (sample): `jog-axis.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/spindle.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-review.md](job-review.md), [peripherals.md](peripherals.md), [turning-preflight.md](turning-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+735/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1931/−259).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+78/−228).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+56/−56).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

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

Catalogue case 172. The wide X · Radial and Z · Longitudinal pair is a strong lathe-specific choice; the remaining three full-width strips consume much more width than needed. The 360 list and 256×144 compact grid are complete. On the 640×172 bar Workpiece origin nearly touches both edges of its third-width cell; the next row has more space. The main functional concern is that Spindle pushes the common screen without a device argument even if several devices exist elsewhere in this family. No cycles destination is present despite the historical note. Do not add a control from that note. Proposal 1: stack · accept | n6–n10 | Keep X · Radial and Z · Longitudinal as separate equal-grow peers using the existing mapped-presence guards. On 800 also pair Workpiece origin and Tool selection; keep the optional spindle route centered and proportionate. On 640 use X/Z in the first row and fit the remaining choices in a second row only if all labels have required edge clearance, otherwise two equal pairs and a third row. Maintain the compact grid and round list where they fit. | Gives the long origin caption room and retains the two distinct physical axis roles without changing jog semantics. Proposal 2: badge · revise | n10 Spindle | First reconcile the direct common spindle consumer with Peripherals and spindles.yaml. If verified, retain the original spindle profile gate and use mutually exclusive ordinary pushes for the authorized singular case and count>1 chooser. Keep zero/unknown handling tied to the actual mapping contract. Prefer a single bound Spindles (count) button caption; use a separate small outlined badge only where its hit separation and accessibility are demonstrated. Never fabricate an index or bypass the chooser for multiple devices. | The plural chooser is a plausible correction, but badge is a passive count display, not a routing mechanism. A profile flag and array length do not establish a safe default device or how the direct spindle screen handles multiple targets. Proposal 3: scroll_area · accept | Turning setup menu | Use one labeled vertical viewport for overflow, with fixed Back/Home/Stop shell and chord-safe round margins. Keep full labels and reveal the focused row when conditional axis links disappear. | Supports localization and alternative hardware without sacrificing usable hit size or introducing pages. Checks/uncertainties: Check both axes, X-only, Z-only and neither, legacy versus explicit maps, spindle hidden and long translations. On 640 compare a two-plus-three layout with two equal pairs and a third row; reject edge contact or loss of distinguishing words. | Measure all visible hits and icon-caption balance at 800, round, micro and bar. Preserve the compact list where paired labels would truncate. Use continuous scrolling only if the content actually exceeds the body. | Verify original x/z arguments to jog-axis.yaml and the exact origin/tool targets. Touch, encoder, buttons, arrows and joystick must only navigate. Check Back to preparation, peripherals and Review job without changing a captured program or issuing motion. | Exercise 0/1/2/16 spindles and reorder during chooser return; reject a changed device identity before any downstream intervention. | The common spindle default-target policy, actual spindle inventory and multiple-device rendering are not supplied. No evidence supports introducing cycle controls.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/turning.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/turning.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/turning.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/turning.yaml 2 52.9 x 5.4

### Historical comparison or proposal — panel-design-study.html #s17
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s17). Historic evidence; reconcile actual current revision before acting.

Turning setup: A cylinder identifies turning. Shorter X and Z labels keep radial and longitudinal movement aligned without splitting one caption below its icon.

### Historical comparison or proposal — screen-layout-trials.html #saved49
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved49). Historic evidence; reconcile actual current revision before acting.

Turning setup: Strengthen the radial and longitudinal labels together and match the remaining links beneath them.

### Existing Markdown review (recorded at earlier revision) — turning.md
Source: [turning.md](../../../docs/research/screen-reviews/lathe/turning.md). Historic evidence; reconcile actual current revision before acting.

# Turning Source is `examples/interface-sets/lathe/turning.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `34e2748929cc6f535d61af038fa47e161b46057958a30b42f120c72565094dcf`). The historical title truncates. X and Z movement and Workpiece origin fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `f8b306b03e76fd6802a31bfa4d783adbb48b3412339b6300e0d7d6f95d1eb71a`. Four destinations fit. Spindle starts at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `64cfc0f76ffbce51fbcf3b1222905c551da8823d24cf463e8c4cee707e94ac66`. All six setup destinations fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S3 actual operator navigation
Read-only synthetic lathe, long-bar-landscape; staged YAML SHA-256 754b1b63247e38467f623d41624e64f9d1fccc00b5f5aff669303d795168ead9. R13-S3-F3: Turning setup fits radial, longitudinal, workpiece origin, tool selection and spindle entries.; R13-S3-F5: Back restores Tool selection on the turning setup.. See docs/research/shift-notes.html#ref-R13-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S4 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 754b1b63247e38467f623d41624e64f9d1fccc00b5f5aff669303d795168ead9. R21-S4-F3: Turning setup: radial, longitudinal and spindle.; R21-S4-F4: Verified setup labels.. See docs/research/shift-notes.html#ref-R21-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S11 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 754b1b63247e38467f623d41624e64f9d1fccc00b5f5aff669303d795168ead9. R21-S11-F3: Turning setup radial, longitudinal, workpiece and spindle links.; R21-S11-F4: Confirmed setup labels.; R21-S11-F7: Back to turning setup.. See docs/research/shift-notes.html#ref-R21-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 754b1b63247e38467f623d41624e64f9d1fccc00b5f5aff669303d795168ead9. R21-S14-F5: Turning setup labels and workpiece origin.; R21-S14-F6: Read-only task choices verified.. See docs/research/shift-notes.html#ref-R21-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · A14 radial / longitudinal vocabulary
Actual Turning setup full words 9/9, first Move menu only 3/9; six compact show X/Z. Isolated V3 adds X Radial and Z Long. (full Z Longitudinal on 640 bar), using existing lathe profile guard and removing generic icon for width. 36/36 focus-visible, roomy and Turning records unchanged. [Evidence and proposal](../../../docs/research/shift-notes-iris-20261224/A14-LATHE-AXIS-VOCABULARY-CLOUD-20261229.json). No movement activated; owner/pixels/accessibility elaboration open.
