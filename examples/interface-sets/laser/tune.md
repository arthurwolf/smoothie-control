# Tune job — screen design history

**Source:** [tune.yaml](tune.yaml) · ID `laser-tune` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8deaa3e1e0cc1387f9730dddbc87ecb64747550b483d83fd85232f2a13953dc8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Adjust a running job (feed, flow or laser overrides, temperatures, fan, live Z).

- Root kind: `container`.
- Component/node kinds in current source: `button` (90), `navigate` (81), `container` (72), `text` (27), `back` (9), `icon` (9).
- Current visible labels from authored roots (sample, not a render): `Tune job`, `Laser power`, `Adjust laser %`, `Presets`, `Feed`, `Adjust feed %`, `Temperatures`, `Fan`, `Fans`, `Switches`, `Back`, `Stop`, `Tune`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 8 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"max_width": 479, "priority": 41, "shape": "round", "min_height": 320, "max_height": 479}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job

Outgoing authored navigation targets (sample): `override-adjust.yaml`, `override-presets.yaml`, `shared/machine-v1/common/temperature.yaml`, `shared/machine-v1/outputs/fan.yaml`, `fans.yaml`, `switches.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+921/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3456/−420).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+111/−294).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+491/−415).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+107/−111).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+55/−55).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - Still to confirm: `laser/tune.yaml` → `switches.yaml` and the heaters link in `temperature-alt.yaml` have a `visible_when`.
- 2026-12-19 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - **Expected findings, not defects:** empty Fans, Heaters and Switches lists, and cnc temperature "outside interface", no Back or no Stop. Their entry buttons have `visible_when` on device counts, which I confirmed for `laser/tune.yaml` → switches (`len(machine.devices.switch) > 0`) and `temperature-alt.yaml` → heaters (more than one hotend or heater).

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 139. The 800×480 Laser power heading wraps into two lines in a narrow left column while its group's large empty area pushes device controls below the first view. The Feed group is much shorter. On round both groups and Temperatures/Fan fit, but the two inner actions have weak boundaries. At 256×144 only the beginning of Temperatures is visible; 640×172 reaches Temperatures but not Fan. These are two distinct override-navigation groups: speed represents laser scale, not instantaneous measured laser power. The compact IDs differ from the wide IDs. Proposal 1: card · revise | Laser power / Feed | Trial two equal cards side by side on 800 and measured 640, with literal Laser scale and Feed titles, padding:small, a single Reported pair and a custom stretch row of Edit/Presets in children. Give each action its own contrasting surface and specific accessible name. On round/micro retain compact stacked groups; omit redundant title/caption combinations if needed to preserve usable buttons. | A static card title plus another target-named key_value can duplicate context, and the default card action slot is a nonshrinking end-packed row. Two full cards can consume substantial height on micro. Proposal 2: key_value · accept | n9 / n19 | Move the dynamic reported percentage from the button label into an inline foreground pair bound to machine.overrides.speed or feed, verifying validity, non-null value and unit. Display Stale or No reading explicitly. Keep short stable Edit and Presets captions with target-specific accessible names and original arguments. | Makes known and unavailable readings equally discoverable without mistaking session drafts for actual percentages. Proposal 3: stack · accept | n9–n10 / n19–n20 | Use stretch rows with equal grow, basis zero, adequate minimum width and gap for each pair. On 640 try the two cards as peers before scrolling; keep device links packed by final visibility and preserve both fan count branches and the switches condition. | Makes the two Presets routes visually attributable and recovers bar height. Proposal 4: scroll_area · accept | Tune job task body | Use one labeled fill viewport for groups and device links, with the shell outside. Retain natural row heights, reveal the whole focused item and show an overflow cue rather than clipping the next label. | Keeps optional controls accessible across configurations without arbitrary pages. Checks/uncertainties: Check known, zero, missing, stale and incompatible units in machine.overrides.speed and feed, including a changed report with a retained local draft. Do not substitute machine.laser.power or a session target. | Resolve each variant by typed push and argument. Verify laser Edit/Presets carry override=speed, feed Edit/Presets carry override=feed, and all four actions navigate only. | Test absent heaters, one versus multiple fans, profile-only fan, switches present/absent and conflicting profile/array cases. Preserve the exact Temperatures, shared Fan, local Fans and Switches routes. | Compare full visible choices, card spacing and common button sizes at all four sizes, including translations and key gutters. Verify scroll, focus reveal, Back from each group, resize and downstream draft restoration. | No populated override reports or multi-device fixtures are supplied. The historical Tune slider, knob and bottom-sheet proposals would introduce a new editing model without verified bounds or a need to duplicate the existing exact editor and review.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/tune.yaml 5 33.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/tune.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/tune.yaml 7 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/tune.yaml 6 9.5 x 3.7

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../docs/research/screen-reviews/laser/tune.md). Historic evidence; reconcile actual current revision before acting.

# Tune Source is `examples/interface-sets/laser/tune.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `cc3b69d8169f1caf53a431bb74df5f91f5b230ab8ee06dbf394455f7f22b7f8d`). The historical title truncates. Laser power scale, Extrusion flow and Feed override are visible. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Laser browser replay JPEG SHA-256 `02ad746db058027a1008824daabba921f27dc476f87466b6437ea8d53f53fa35`. The historical menu repeats Feed override and Laser power scale. See the shared generator repair in the CNC Running adjustments note. Historical desktop Laser browser replay JPEG SHA-256 `b4096813b539649fe202c079e22ac9b421c6f100f6f1944765c3dc394dcc55e7`. The historical menu repeats three override labels. See the shared generator repair in the CNC Running adjustments review.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
