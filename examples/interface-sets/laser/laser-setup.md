# Laser setup — screen design history

**Source:** [laser-setup.yaml](laser-setup.yaml) · ID `laser-laser-setup` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fc39ff06c139f46fff384aa6ed2e845476f14763c882057fea9250e7a2616526` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of laser setup tasks (focus, material, power override, origin, file).

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (39), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Laser setup`, `Enclosure status`, `Focus / Z`, `Work origin`, `Feed override`, `Select file`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Files] Files > [Review] Review job > [Focus / origin] Laser setup
- Laser workflow > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Laser controls] Laser setup

Outgoing authored navigation targets (sample): `laser-material.yaml`, `laser-focus.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `override-overview.yaml`, `shared/machine-v1/jobs/file-browser.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [job-review.md](job-review.md), [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1651/−237).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+61/−193).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+56/−55).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+18/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+21/−22).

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

Catalogue case 128. The 800×480 grid has a visibly shorter Enclosure status tile than Focus / Z in the first row; its content is also inset differently. The same mismatch appears in the first row of the 640×172 three-plus-two bar layout, where Enclosure status nearly reaches the edge. The 360 round column is already coherent and 256×144 fits five destinations in a compact 2+2+1 grid. These are all navigation controls, including Work origin and Feed override; the supplied file does not implement a laser-power command or material editor. Proposal 1: stack · accept | n6–n10 | Use stretch-aligned row stacks with equal grow and basis zero on 800×480 and 640×172. Give n6 the same measured height and icon-caption alignment as its peers. Retain the round column and compact grid; keep the folder symbol and file_mode=pick, override=feed and existing push targets. | Removes the uneven first row without obscuring the distinction between navigation and operation. Proposal 2: scroll_area · accept | Enclosure status through Select file | Place only the task rows in one labeled vertical fill viewport with an overflow affordance. Keep the shell outside, preserving the right rail on the bar; do not force scrolling when all rows fit. | Allows usable minimum heights on 144p rather than clipping labels or reducing all five targets. Proposal 3: heading · revise | Laser setup | Keep the current title unless measured clearance warrants a change. If trialing heading, use align:center and a fitting level on rectangular roots only, retain compact or rotated primitive text where necessary. Verify whether Focus / origin and Laser controls should share an arrival label before changing either caller; do not add another heading. | The existing centered Laser setup title is legible and has a distinctive symbol. heading h2 changes its text role and icon size without evidence of improvement, and a heading cannot preserve the rotated bar presentation. The two caller captions describe different entry intentions. Checks/uncertainties: Measure equal heights and aligned centers of n6/n7 at 800 and the first three choices at 640; compare long Enclosure status and Feed override, including theme padding, icon spacing, key badges and disabled/focused treatments. | Preserve each typed push: laser-material.yaml, laser-focus.yaml, shared work-offset.yaml, override-overview.yaml with override=feed, and file-browser.yaml with file_mode=pick. No selection, zeroing, override request or job start from this launcher. | Check both entry histories, especially returning to Review job after selection changes. Verify no loss of valid draft or focus during a detour. | Test every choice by touch, keyboard, rotary, joystick and two-button controls, scrolling only on actual overflow and keeping the shell fixed through resize. | The fulfilled task of each downstream route and the user impact of the two entry names require interactive evidence. No support is shown for adding a hold-to-fire action, an adjustment knob or a sequence of mandatory setup stages.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/laser-setup.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/laser-setup.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/laser-setup.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s11
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s11). Historic evidence; reconcile actual current revision before acting.

Laser setup: The bolt marks setup. Different symbols now distinguish the setup menu, focus, material and preparation views that used to share one flame.

### Existing Markdown review (recorded at earlier revision) — laser-setup.md
Source: [laser-setup.md](../../../docs/research/screen-reviews/laser/laser-setup.md). Historic evidence; reconcile actual current revision before acting.

# Laser setup Source is `examples/interface-sets/laser/laser-setup.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `1373398e9e399a2d38fe96b0c4ec285e8c8e23e7432895f3ec0105ef4e1a7950`). Material and enclosure, Focus / Z and Set origin fit. Lower links need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `bad65976c7da9204a9bd44e4d863ed55e3c774bbd68a73bc7e8bf7431719e288` for laser. The initial viewport is byte-identical to the frame documented in the [universal-large laser-setup review](../universal-large/laser-setup.md). Interaction is tracked separately. Historical desktop Laser browser replay JPEG SHA-256 `bf7ecea216bc3d8a0ee2b6be9cd32be10ea5f5574cce8e3bf2016a86c69f840c`. All five setup links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B6
Actual synthetic static review at 480×800: Portrait laser setup has clear large navigation targets, but the Enclosure status row offers no visible current condition. Observation; compare a concise labelled status when the state is genuinely known or unavailable; no physical safety claim. See docs/research/shift-notes.html#ref-R12-B6.
