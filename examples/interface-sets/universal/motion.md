# Manual movement — screen design history

**Source:** [motion.yaml](motion.yaml) · ID `universal-motion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8ac9dcfa466885617b08587f401ca6b662818f8d33f9723ec0138ef08e04ddbb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Manual movement hub leading to jogging each axis, homing, work coordinates, Z offset and probe.

- Root kind: `container`.
- Component/node kinds in current source: `button` (156), `navigate` (147), `container` (90), `text` (63), `back` (9), `icon` (8), `axis_jog_steps` (3), `axis_pad` (3), `z_control` (3).
- Current visible labels from authored roots (sample, not a render): `Manual movement`, `Jog X`, `Jog Y`, `Jog Z`, `Jog A`, `Jog B`, `Jog C`, `Filament setup`, `Reference`, `Work system`, `Z offset`, `Probe`, `Exact preset`, `Fine · 0.01 mm`, `Coarse · 1 mm`, `Back`.
- Addressable binding references (sample): `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `(machine.configured_axes.X ?? "x")`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `(screen.motion_xy_wheel.axis_sel ?? 0) == 1 ? "Exact Y" : "Exact"`.
- Current variant roots: 8 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_width": 720, "min_height": 360, "shape": "rect", "priority": 30}`; `{"min_width": 560, "min_height": 440, "shape": "rect", "priority": 31}`; `{"min_width": 720, "min_height": 440, "shape": "rect", "priority": 35}`; `{"max_height": 240, "min_height": 160, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 37}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement
- Machine dashboard > [Tasks] Drawing preparation > [Media] Align media > [Motion] Manual movement
- Machine dashboard > [Tasks] Drawing preparation > [Pen] Pen and media > [Motion] Manual movement

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `filament.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `z-offset.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/preferences.yaml`, `motion-step-menu.yaml`, `shared/machine-v1/common/absolute-move.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (4, not a reachability claim): [home.md](home.md), [media-load.md](media-load.md), [pen.md](pen.md), [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+981/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−6).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4615/−530).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+216/−442).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−58).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+74/−67).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+165/−23).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+4042/−4941).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: command: cd ~/dev/smoothieware/smoothie-control/examples/interface-sets && sed -n 2430,2475p universal/motion.yaml; rg -n "^variants|^ - |when:|visible_when" universal/motion.yaml | sed -n 1,60p
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; grep -rn "min_font\|shrink_text\|fit_text\|text_fit\|autofit\|font_min\|smoothie:min-font" native/core/src contracts/types/*.yaml | head -12 | cut -c1-200; grep -n "def panel_footer\|def footer\|'XY map'\|\"XY map\"" examples/interface-sets/*.py examples/shared-screens/author.py | head; grep -rn "XY map" examples/interface-sets/universal/motion.yaml | head -3

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 489. The 800×480 root already has an XY pad, direct Z steps, current positions and Exact/XY map utilities. It simultaneously says Waiting for status, shows Z 30.00 mm and lists Z No reading; this is a serious trust inconsistency, not proof of actual travel. Jog X is partly visible at a scroll boundary. The 360, 256×144 and 640×172 roots instead use navigation-only lists. The historical joystick proposal would send independent jog requests on release, even after some cancellations, and cannot bind remapped axes; it is not equivalent to this guarded pad or the absolute map. Proposal 1: alert · revise | motion_xy_wheel / motion_x_steps / motion_z_control | Keep original per-group enabled_when guards and configured limits, require complete trusted mapped numeric mm observations before presenting active controls, and show a separate passive nonnumeric unavailable region instead of an untrusted Z component. Do not pass null as an override expecting suppression. Audit lathe X fallback when the map exists but X is missing. Use compact warning alerts only for actual blockers, with separate short text when height demands. Preserve existing feed rates, maximum steps, home suppression and verified confirmation policy. | The pad, lathe step rows and Z have different expanded checks. z_control falls back to machine.axes when a bound value is null and has no unknown-readout slot; its disabled prop is static. The pad also sends at 10 mm without arming when confirm_above is 10, contrary to one description. Proposal 2: key_value · accept | motion_position_x through motion_position_c | Use individual inline mono pairs with foreground values, driven by the existing validity, timestamp, value and unit checks. Show only configured eligible axes; name the verified coordinate frame above them. Put XY near the pad and Z near its control, with optional rotary pairs together. Reconcile the Z readout with the identical trusted source. | Gives the operator trustworthy coordinates at the point of movement rather than disconnected readings. Proposal 3: label · revise | n9 / n52 | Use a null-safe binding that mirrors the actual n52 argument and eligibility for the visible Exact caption, including fallback Z/A/B/C. Preserve entry:exact and the axis choice state, explicitly handle a missing selected Y and check both X/Y stale reasons. Require a fresh deliberate selection if a previously captured target disappears; verify runtime state access before relying on it. | The current Exact expression intentionally falls back to the first eligible axis when X is absent but treats selected Y differently. The supplied axis_pad exposes axis_sel as internal screen state, not a public change event. A new label cannot reliably detect all historical target changes by itself. Proposal 4: panel · accept | Manual movement | At 800×480 use a plain row panel with a measured direct-control region and a compact positions/routes column, or reclaim vertical space from the position rows until at least one full navigation row is visible. Keep the map and Exact utilities fixed. On compact roots retain navigation-only controls with equally growing visible axis peers. | Restores a discoverable route list without squeezing the pad into unusable segments or adding direct movement to small screens. Proposal 5: scroll_area · accept | Jog X through Coarse · 1 mm | Use a single vertical viewport for navigation rows with a visible trailing affordance, top-aligned overflow and full focus reveal. Preserve all route arguments, visibility and the fixed three-exit shell; do not let scrolling turn the focused pad. | Makes Reference and downstream routes accessible without accidental motion. Proposal 6: empty_state · accept | n35 | Use a small centered No axes reported state in the position area only when the final eligible mapping set is empty. Keep mapped-but-unread axes as individual missing readings and leave appropriate navigation available. | Separates an empty machine mapping from loss of a reading. Checks/uncertainties: In machine-disabled simulation compare XY press versus encoder adjust, bounds, per-axis feed caps, ±0.1/1/10, up to five detents, disabled axis selection, pure lathe X steps and Z lower-floor behavior. Check press is not confirmation of motion. | Test missing/non-null value inconsistencies, timestamp, Idle/Jog, every active-job exclusion, host denial, remapping and session/epoch loss; no blocked input or return may move a machine. | Exercise navigation scroll separately from pad adjustment on all inputs. Verify Exact, preset, Fine/Coarse, map, homing and probe routes, 360 chords and full focus reveal. | No enabled or lathe rendering, controlling frame contract, actual XY component size selection, dispatch receipts or proof of cancellation behavior is supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/motion.yaml 13 22.8 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/motion.yaml 24 3.0 x 3.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/motion.yaml 15 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/motion.yaml 24 5.0 x 5.0

### Historical comparison or proposal — astra-screen-design.html #motion-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#motion-0-0). Historic evidence; reconcile actual current revision before acting.

A compact jog grid with a readable setup list: Layout changes · gap, icon stack, text align, text role Manual movement starts with choosing an axis. Center the paired jog tiles and tighten their grid so setup actions appear sooner on square displays. Use smaller inline labels for the longer setup actions to avoid the awkward stacked Work coordinates icon and clipped positioning labels. On narrow portrait displays, let the action rows absorb unused space above Back, Map and Stop. On wide panels, reduce list gaps while retaining button height and left-aligned scanning. Keep round, micro landscape and dedicated action-rail layouts unchanged. The large sidebar gets a centered state and an inline progress reading. The supplied frames do not establish live axis values, conditional movement-pad visibility, focus reveal, alarm states or rail continuity between destinations. Check companion frames and populated fixtures, including additional configured axes. Verify unpictured roots and the Universal Large eligibility threshold above 800 × 600 separately from the generator minimum of 600 × 400. Related wide-screen columns would require structural changes beyond this patch.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../docs/research/screen-reviews/universal/motion.md). Historic evidence; reconcile actual current revision before acting.

# Motion Source is `examples/interface-sets/universal/motion.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `cdce3549bee8d0c0f400d77d801032cab4c1b49ffe6f1dc36b2bc8aa497f7c35`). Fine positioning, Travel positioning and Jog X fit. Lower navigation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `c5a517c273bcab5fc40275576352c78a0e12499b9af628e2287f777c13dbd083`. Four movement links fit. Jog Z starts at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `178f7ce88a04d69c1b900faae5d0169933a630315f355a7d8c360047af63bdee`. Movement destinations fit through Probe, with additional content below the scroll cue.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.
