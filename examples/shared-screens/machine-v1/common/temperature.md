# Temperature controls — screen design history

**Source:** [temperature.yaml](temperature.yaml) · ID `machine-v1-common-temperature` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e6d04bf2ee5762f88cb12c8a8315b925dd1b6944e1e505a8c5b7ccbf2ae9ffa3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Temperature controls hub, leading to hotend and bed presets.

- Root kind: `container`.
- Component/node kinds in current source: `button` (35), `container` (32), `navigate` (28), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Temperature controls`, `Hotend`, `Heated bed`, `Heaters`, `Back`, `Stop`, `Temperature`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls
- Laser: Laser workflow > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls
- CNC: CNC operating modes > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Temperature controls] Temperature controls

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/without-extruder/heater-presets.yaml`, `heaters.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (6, not a reachability claim): [prepare.md](../../../interface-sets/cnc/prepare.md), [prepare.md](../../../interface-sets/laser/prepare.md), [tune.md](../../../interface-sets/laser/tune.md), [prepare.md](../../../interface-sets/lathe/prepare.md), [prepare.md](../../../interface-sets/plotter/prepare.md), [tune.md](tune.md).

Shared body for 4 explicit aliases: [cnc/temperature.yaml](../../../interface-sets/cnc/temperature.md), [laser/temperature.yaml](../../../interface-sets/laser/temperature.md), [lathe/temperature.yaml](../../../interface-sets/lathe/temperature.md), [plotter/temperature.yaml](../../../interface-sets/plotter/temperature.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1294/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+434/−131).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+47/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+445/−19).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/interface-sets/cnc/prepare.yaml:1557: target: "shared/machine-v1/common/temperature.yaml"
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 100: - "shared/machine-v1/common/temperature.yaml"
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control/examples/interface-sets; grep -n -A3 'target: "shared/machine-v1/common/temperature.yaml"' cnc/prepare.yaml | grep -A3 "n11" | head -3; awk '/id: "n11"/{f=1} f&&NR<400' cnc/prepare.yaml | sed -n 1,4p | cut -c1-200; for p in fans heaters switches; do echo "== $p"; grep -ln "target: \"$p.yaml\"" cnc/*.yaml | head -3; done; grep -n -B2 -A12 'target: "fans.yaml"' cnc/peripherals.yaml | grep -n "visible_when\|text:\|enabled_when" -A1 | head -12 | cut -c1-200; grep -n "empty\|No fans\|none" cnc/fans.yaml | head -5 | cut -c1-160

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

Catalogue case 103. Both simulated choices are already conspicuous: Hotend 24 → 0 °C and Heated bed 22 → 0 °C. The 800×480 and 360 round buttons are tall and centered; 256×144 fits two full-width rows; 640×172 sensibly places the choices side by side. The zero target is real fixture data, not an absent value. Dynamic captions currently lose a valid target when the measurement is unavailable and omit stale target status. The multi-heater branch requires a separate route audit. Proposal 1: temperature_view · revise | n6; n7 | Trial source:custom, unit:celsius, show_target:false, align:center with an accessible device-specific name and bindings.value from at(machine.temperatures, mapped_id).value only in a known valid Celsius branch. Put independently validated Target text beside it, including zero. Retain exact formatted text when precision or space requires it and keep the original named preset button as the only action. | temperature_view's target is rendered as an unlabeled slash suffix with the same precision as the actual. show_target is decode-time only; the component cannot explicitly distinguish stale targets or bind a custom target label. Maximum precision is two decimals. Proposal 2: label · accept | Hotend; Heated bed | Use short foreground/warning labels when measurement or target is unavailable or stale instead of dashes or silently dropping a reported target. Retain a valid target even if the measured value is missing, labeled Target with its unit. On 256 use compact direct labels with the existing full-width navigation if a separate view would reduce usable hits. | Avoids interpreting absent information as zero or treating stale temperature as fresh. Proposal 3: stack · revise | n6; n7; heaters_link | Use compact stretch groups without duplicating the current value in the button. Keep the bar split and micro full-width action when passive content would impair hits. Verify each host's local heaters.yaml handles the triggering collection and role before bypassing the single-link branch at its callers. Preserve the original stack on direct entry and any meaningful live observation view. | The current heaters_link is shown for multiple hotends OR multiple heaters. The supplied laser heaters.yaml repeats heated-bed devices only, so a blind shortcut can take a multi-hotend user to an empty or incorrect list. Proposal 4: empty_state · accept | Temperature controls | When none of the three final link conditions is true, center a small state explaining loading, unreadable configuration or no configured heater as supported. Keep the title and exits; do not infer absent hardware from a missing observation. | Prevents a blank page and distinguishes a missing mapping from unavailable telemetry. Checks/uncertainties: Test CNC, laser, lathe and plotter profiles with neither role, hotend only, bed only, both, multiple hotends and multiple beds. Check IDs against target and measurement keys independently. | Check known 0, negative/fractional and three-digit temperature, stale, missing and incompatible units; verify no implicit standard T/B fallback or invented target. | Exercise touch, encoder, keyboard, joystick and two-button selection, resize and Back. Verify heater=hotend or heater=bed and no heater request on navigation. | Only the two-device CNC fixture is rendered. No chart history, heater limits, observation cadence or complete downstream role mappings are available; historical gauges, range sliders, sparklines and temperature graphs would require additional verified data.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/cnc/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/temperature.yaml: # Temperature controls Historical initial browser replay of `temperature.yaml` through the synthetic CNC profile. The [capture matrix](browser-capture-matrix-2.md) identifies the original default-theme scenes at 256×144, 360×360 round and 1280×720. The two available setpoint links and footer are readable. Round truncates the title. Verify the no-heater case and each setpoint interaction separately. Other themes, native rendering and physical input remain open.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/laser/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/temperature.yaml: # Temperature The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `28b750e332d8ff7a1a0e6e581a04686c3e55ffbd00072b72daa50af9388c84f2` | [Reviewed frame](../marlin/temperature.md) | Historical 144p browser replay JPEG SHA-256 `1db7d03437a3877606ffaa77229b4254945a514459c9b54b0c0b490f644e6d79` for laser. The initial viewport is byte-identical to the frame documented in the [marlin temperature review](../marlin/temperature.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `8f17ffea65f5c44ca005d58831bb809ef83ca97dd99b8445647cb2b65a9884ab` for laser. The initial viewport is byte-identical to the frame documented in the [marlin temperature review](../marlin/temperature.md). Interaction is tracked separately.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/lathe/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/temperature.yaml: # Temperature The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `408493100a2c04e1df5b7e3c48fd98731ca8b48f67789284dcb426667fe2ce73` | [Reviewed frame](../universal-large/temperature.md) | Historical 144p browser replay JPEG SHA-256 `1db7d03437a3877606ffaa77229b4254945a514459c9b54b0c0b490f644e6d79` for lathe. The initial viewport is byte-identical to the frame documented in the [marlin temperature review](../marlin/temperature.md). Interaction is tracked separately. Historical desktop Lathe browser replay JPEG SHA-256 `89d8bbe6f8e5ee18ab4324929aa2a74d562b03e362c79db5d052ef614e80976f`. Both temperature destinations fit.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../../docs/research/screen-reviews/plotter/temperature.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/temperature.yaml: # Temperature Historical round browser first frame at 360×360 with the synthetic profile (JPEG `28b750e332d8ff7a1a0e6e581a04686c3e55ffbd00072b72daa50af9388c84f2`). The JPEG exactly matches the [Marlin review](../marlin/temperature.md). Both thermal entries are readable with the synthetic profile. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/temperature.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `1db7d03437a3877606ffaa77229b4254945a514459c9b54b0c0b490f644e6d79`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/temperature.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `8f17ffea65f5c44ca005d58831bb809ef83ca97dd99b8445647cb2b65a9884ab`.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
