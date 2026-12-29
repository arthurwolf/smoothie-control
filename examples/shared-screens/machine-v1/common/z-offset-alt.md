# Home Z offset — screen design history

**Source:** [z-offset-alt.yaml](z-offset-alt.yaml) · ID `machine-v1-common-z-offset-alt` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `08cdc350aece726fce842b76a236c5cb7052c8b82146795f585e846f9a7f0dbe` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Root kind: `container`.
- Component/node kinds in current source: `container` (41), `button` (40), `text` (34), `navigate` (24), `back` (8), `machine_request` (8), `number_input` (8), `set_state` (8), `set_z_offset` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Home Z offset`, `Home Z offset unavailable`, `Home Z offset in millimetres`, `Apply home Z offset`, `Temporary · not saved`, `Set a work origin`, `Live Z adjustment`, `Back`, `Stop`, `0 mm`, `concat(text(session.z_offset ?? 0), " mm")`, `Draft home Z offset`, `Home Z`.
- Addressable binding references (sample): `session.z_offset ?? 0`, `concat(text(session.z_offset ?? 0), " mm")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 179, "priority": 20}`; `{"shape": "rect", "min_width": 540, "min_height": 160, "max_height": 220, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Printer: Printer dashboard > [Move] Manual movement > [Z offset] Home Z offset
- Prusa: Home > [Control] Control > [Calibration and tests] Bed and calibration > [Home Z offset] Home Z offset
- Marlin: Info screen > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Home Z offset] Home Z offset

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/babystep.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-center.md](../../../interface-sets/smoothie-glcd/coordinate-center.md), [leveling.md](leveling.md), [motion-alt.md](motion-alt.md).

Shared body for 4 explicit aliases: [marlin/z-offset.yaml](../../../interface-sets/marlin/z-offset.md), [printer/z-offset.yaml](../../../interface-sets/printer/z-offset.md), [prusa/z-offset.yaml](../../../interface-sets/prusa/z-offset.md), [smoothie-glcd/z-offset.yaml](../../../interface-sets/smoothie-glcd/z-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2605/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+62/−101).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+37/−31).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+138/−126).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/shared-screens/machine-v1/common/z-offset-alt.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "warning", "path": "examples/shared-screens/machine-v1/common/z-offset-alt.yaml", "message": "no description in descriptions.yaml"}

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 211. Home Z offset is unavailable in all four samples, yet a field displays 0 and the bar separately displays 0 mm. Those are draft fallbacks, not a reported offset. At 800×480 Live Z adjustment crosses the viewport boundary; at 360 both auxiliary routes fit; at 256×144 the final route is offscreen. The 640×172 split is useful but duplicates the number. The operator needs an exact temporary home-offset draft, a consequence and a guarded Apply, distinct from work origin and babystepping. Proposal 1: fieldset · revise | z_offset / n7 / n9 / n10 | Use a plain small-gap fieldset only where measured; otherwise use a compact stretch group with a persistent Draft offset label, contrasting centered number_input and adjacent mm. Place an admitted decorative edit symbol in the surrounding row without stealing focus. Preserve -50…50, 0.1 step and screen.draft_z_offset → session.z_offset. Show No draft for null, retain Temporary · not saved and Applies after homing before commitment, and keep auxiliary routes outside. | fieldset's legend is static, its padding is medium and its error row exists whenever a binding is supplied. It has no internal edit-icon slot. Replacing Temporary · not saved with timing alone loses persistence information. Proposal 2: alert · revise | n5 / n7 | Separate readiness from session.home_z_delivery. Use a short nonclosable warning for the actual capability, timestamp, Idle/job or Z blocker, with compact wrapping text where needed. Retain every original exclusion and pending lock; require valid non-null mm evidence and an in-range committed draft when revalidating Apply. Keep accepted distinct from confirmed effect and unresolved delivery visible. | The original gate checks known mm status but not a non-null Z value; the displayed generic prerequisite does not identify stale readings. Alert padding can overwhelm the micro body. Proposal 3: stack · accept | n11 / n12 / n9 (0 mm) | Use a single measured draft-and-unit row on the bar rather than two unlabeled zeros. Keep the existing right column for context and links. On 800×480 place Set a work origin and Live Z adjustment in equal growing side-by-side buttons below the offset form; keep round and micro as sequential labeled links. | Reclaims the clipped Live Z route and makes the distinction between calibration and navigation more obvious. Proposal 4: scroll_area · accept | Live Z adjustment | Provide a continuous vertical overflow body on short roots with fixed exits and complete focus reveal. Keep the draft, consequence and Apply together in reading order, without scrolling the number inside its own button. | Allows auxiliary links and expanded reasons to remain accessible without shrinking the signed field. Checks/uncertainties: Inspect the null-reset action's trigger before changing entry, Back or detour behavior. Test unset, deliberately entered zero, signed tenths, both extremes, invalid entry and cancellation. | Verify every excluded job state, zero timestamp, stale/null Z, missing capability, permission denial, pending and uncertain requests, changed controller context and no resend. | Simulate one set_z_offset with the exact session value only on explicit Apply. No homing, jog or command from editing or either navigation link. | Check all four hosts and sizes, long labels, field and unit fit, touch/physical scrolling and return. | No reported saved home offset, valid editing fixture, scoped delivery identity or reset lifecycle is established. z_control would issue jog requests and is categorically inappropriate here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/z-offset.yaml: 2.41-inch marlin/z-offset.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/z-offset.yaml: 2.41-inch printer/z-offset.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/z-offset.yaml: 2.41-inch prusa/z-offset.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/z-offset.yaml: 2.41-inch smoothie-glcd/z-offset.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/z-offset.yaml: 1.85-inch round marlin/z-offset.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/z-offset.yaml: 1.85-inch round printer/z-offset.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/z-offset.yaml: 1.85-inch round prusa/z-offset.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/z-offset.yaml: 1.85-inch round smoothie-glcd/z-offset.yaml 6 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/z-offset.yaml: 3.49-inch bar, portrait marlin/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/z-offset.yaml: 3.49-inch bar, portrait printer/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/z-offset.yaml: 3.49-inch bar, portrait prusa/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/z-offset.yaml: 3.49-inch bar, portrait smoothie-glcd/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-10
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-10). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/z-offset.yaml: Home Z offset: Home Z offset follows the configured axis identifier so a renamed vertical axis can still use the correct mounted-machine position and edit action. Session transcript line 23771. Live Z adjustment and Home Z offset use the configured Z axis. Live Z remains available during a controller-reported hold when the profile allows in-job adjustment. Before route examples/interface-sets/printer/z-offset.yaml · source SHA-256 3bc406377046fc12b4de215b928ae2438d9cf5b7d089d4c4dfb2349b973192bf After route examples/interface-sets/printer/z-offset.yaml · source SHA-256 9cd29cbb8d15077d270ed255f4ca3583b3e98630aaf8748c23c63e34c018f168

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../../docs/research/screen-reviews/marlin/z-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/z-offset.yaml: # Z offset Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ab2cc2ccb5b25009da15d5d8fd605f6a316fa64e2a744403f0bf431df78b75f4`). The whole warning and zero draft are readable. The lower scroll marker indicates that Apply sits farther down. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/z-offset.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `9253054afdc93e1291e3cdca6c81759258127e57265aac4d204fcfea9ad1e9ad`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `cabc664cf086ab4a98cb3d6da66abe5cd14b3bbf6d92641be9bb05528b02b848` for marlin. The historical M206 guidance, zero value and Apply action fit. Apply uses a visually prominent accent treatment. No control was activated.

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../../docs/research/screen-reviews/printer/z-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/z-offset.yaml: # Z offset Source is `examples/interface-sets/printer/z-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `cc8f41a7122cd195d1ae1d31f4af88f414813b33e6d7c13e8246267a1ac79279`). The home offset warning and draft value fit. Apply and related controls require scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `7f23177154faf34b5b32008427b1e9159fdca3c2d7c33b6c2f093e954323d043`. The homing and persistence warning, zero draft and Apply action fit. Historical desktop Printer browser replay JPEG SHA-256 `db14baf086618d4c74c6b1a9f15b4f6141bae1ab8b1cfe53b85377a4ba238fac`. The warning, draft and Apply fit.

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../../docs/research/screen-reviews/prusa/z-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/z-offset.yaml: # Z offset Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8067827a3c8d8b991a7561ef0e1c0e09d4e3a6415c113ad2ebfbe1d5a33b0fa5`). The whole warning and zero draft are readable. The lower scroll marker indicates that Apply sits farther down. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/z-offset.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `9253054afdc93e1291e3cdca6c81759258127e57265aac4d204fcfea9ad1e9ad`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `cabc664cf086ab4a98cb3d6da66abe5cd14b3bbf6d92641be9bb05528b02b848` for prusa. The historical M206 guidance, zero value and Apply action fit. Apply uses a visually prominent accent treatment. No control was activated.

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../../docs/research/screen-reviews/smoothie-glcd/z-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/z-offset.yaml: # Z offset Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b9df737c0acf6e629a868eb6e5c54b2ff78e7429741687dc8eeb85d355e2eca1`). The whole warning and zero draft are readable. The lower scroll marker indicates that Apply sits farther down. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The advisory and empty-state value are readable. The baseline Apply row is visually prominent. See the [current disabled styling comparison](../universal-large/z-offset.md#disabled-accent-comparison). No control was activated. JPEG SHA-256 `9253054afdc93e1291e3cdca6c81759258127e57265aac4d204fcfea9ad1e9ad`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `cabc664cf086ab4a98cb3d6da66abe5cd14b3bbf6d92641be9bb05528b02b848` for smoothie-glcd. The historical M206 guidance, zero value and Apply action fit. Apply uses a visually prominent accent treatment. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
