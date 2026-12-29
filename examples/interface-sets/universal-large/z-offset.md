# Home Z offset — screen design history

**Source:** [z-offset.yaml](z-offset.yaml) · ID `universal-large-z-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9bfe77f75a2353c47e14caa1f7a84bb3e86857cf430e560a138dd0615320dd38` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the home Z offset, applied at the next homing.

- Root kind: `container`.
- Component/node kinds in current source: `container` (14), `text` (14), `button` (10), `navigate` (10), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `machine_request` (2), `number_input` (2), `set_state` (2), `set_z_offset` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Home Z offset`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Home Z offset unavailable`, `Home Z offset in millimetres`, `Apply home Z offset`, `Temporary · not saved`, `Set a work origin`, `Live Z adjustment`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `session.z_offset ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Z offset] Home Z offset
- Universal workspace > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Home Z offset] Home Z offset
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration > [Home Z offset] Home Z offset

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `work-offset.yaml`, `babystep.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-center.md](coordinate-center.md), [leveling.md](leveling.md), [motion.md](motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+967/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+28/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2692/−236).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+50/−2671).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+16/−24).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+45/−20).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+68/−37).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-11 · Session input (authorship unverified), Claude 77cc14e8-bec4-4bc6-b71e-03c6505d04bc item 1317aadc-2dec-4f03-9d44-62a06cc292e0: - Screen comparison (default padding on vs off, current examples, 39864 cases each, 0 trace failures): no control more clipped, none gone, no new overlap; heights unchanged; widths shrink 2–16 px where neighbours grew (9696), none newly under 24 px; "label <10 px" 3237 of which 3230 pre-existing, 7 new (13 px-wide number_input in universal-large/z-offset.yaml narrow-319x320, itself pre-existing tiny control — list as exception).

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 370. The 800×480 Home Z offset preview shows an unqualified centered 0 in a white field, a disabled Apply home Z offset, Temporary · not saved, and two large related links. The 360 circle shows the field and Apply but starts cutting the next link at the scroll boundary. The 640×172 bar shows a small 0 without Apply; 256×144 starts with generic shell facts. The displayed zero is a default, not evidence of a controller-reported offset or even a committed draft. Proposal 1: fieldset · revise | z_offset | Keep number_input z_offset with −50 to 50, step 0.1, and change copying screen.draft_z_offset to session.z_offset. Group using a plain small-gap fieldset only where the legend earns its space. Put the temporary/next-homing consequence and conditional wrapped prerequisite text before Apply as children. Retain all n25 guards and verify a real non-null mm Z observation and validated committed draft at dispatch. | fieldset.error_text is emitted whenever supplied, including an empty bound value, and is placed after all children. Its expansion does not implement the documented changing error border. Disabling the whole fieldset could unnecessarily prevent editing or correction. Proposal 2: label · revise | n23 | Use one persistent Draft home Z offset identifier, a contrasting centered number_input in a row with a separate mm label and verified noninteractive edit icon. Show No draft or equivalent while session.z_offset is null, preserving a deliberately entered zero as a valid draft. Do not overwrite a draft when readiness changes. | Adding both a fieldset legend and a second Draft heading duplicates context. label has no trailing-symbol slot and does not center its expanded child automatically. Proposal 3: alert · accept | n5 | Use non-dismissable local delivery text with neutral pending, explicit not-sent and warning uncertain variants. Keep acknowledgment worded as accepted, not homed or saved; retain the separate readiness reason and disallow duplicate pending application. | Makes the asynchronous request distinguishable from effective machine state. Proposal 4: scroll_area · accept | n27 | Prioritize the field and Apply over workspace facts on constrained layouts. Place secondary origin and printer-only Live Z links in the same continuous overflow region after the edit group, keeping fixed exits. On the bar use the available width for field and labeled Apply side by side where they fit. | Exposes the primary action rather than only a number, while preserving related destinations. Checks/uncertainties: Test null versus committed 0, signed limits, decimal precision, invalid edits, keyboard and rotary entry, cancellation and the existing null-reset lifecycle. Confirm only Apply requests set_z_offset with the reviewed session value; no homing, save or live adjustment follows. | Exercise positive/missing timestamp, wrong Z units, all excluded job states, permission denial, pending, uncertain and accepted before homing. Require renewed review after controller context changes. | Check side-by-side bar layout, round full-field fit, physical focus reveal to work-offset.yaml and printer-only babystep.yaml, Back/resize restoration and actual Universal Large eligibility. | The reset action's trigger, live offset readback and supported precision are not supplied. Neither stepper_input nor slider or z_control preserves the exact separate home-offset draft and Apply semantics.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/z-offset.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/z-offset.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/z-offset.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/z-offset.yaml 10 0.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/z-offset.yaml 7 52.9 x 5.4

### Historical comparison or proposal — panel-random-check.html #s27
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s27). Historic evidence; reconcile actual current revision before acting.

Home Z offset: Detail · 155 pixels changed (0.04%) Only the progress caption in the sidebar gains a percent unit. The offset controls match. Baseline uses recovered icons. Missing paths were resolved from the shared folder.

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../docs/research/screen-reviews/universal-large/z-offset.md). Historic evidence; reconcile actual current revision before acting.

# Z offset Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8cb9227586f0fc8f7dc7dcbfffea679db34861e1da97d900a479519fdb4b0e5c`). The whole warning and zero draft are readable. The lower scroll marker indicates that Apply sits farther down. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The historical sidebar layout clips the advisory immediately after “Commit the field and”. No control was activated. [Related current console reproduction](console.md#rebuilt-desktop-reproduction). JPEG SHA-256 `e63127faa165b7546f497d19417b41b9ec038bbafa605c65c7637d895ec50dd7`. ## Matched rebuilt desktop replay The same disconnected 1280×720 browser replay grows the 990 px advisory from 22.40625 to 44.796875 px. Its complete second line is visible. The footer and sidebar remain in place. No control was activated. [Shared repair and build provenance](console.md#verified-desktop-console-repair). Before PNG SHA-256 `2ead084f7e4f6b966ff4556ad43497768a13fc7a1d2bbae765c83fc0764236be`. After PNG SHA-256 `0e6b7f23cd0eacb057ac849318a315a33e29838c1a541d490cbeab172f93d921`. ## Disabled accent comparison The rebuilt disconnected browser frame reports Apply committed Z offset as disabled with the host-authorization reason. It retains the Material Dark accent fill (`#becaff`) and on-accent foreground (`#172450`) at disabled opacity 0.55. The button still dominates the page visually. This is the same engine styling path observed on [Machine SD jobs](../universal-small/jobs.md#rebuilt-empty-and-disconnected-state). The screenshot is the same after PNG recorded above. Apply was left untouched. The matched disconnected replay from browser bundle receipt `16505e96514e4a00891b05b030a7357c` renders Apply with the Material Dark raised fill (`#282d37`) and regular foreground (`#eef0f6`). Opacity stays at 0.55 and the host-authorization reason remains present. Pixel differences are confined to the Apply button bounds in the 1174×660 CSS-pixel canvas capture. Apply was left untouched. Before PNG SHA-256 `0e6b7f23cd0eacb057ac849318a315a33e29838c1a541d490cbeab172f93d921`. After PNG SHA-256 `9686dda5937a7bca9036aafa2d7984bdca7682b358430eaacaa0a3cc93eb73d2`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `0a70db73d0184d2f3c10fccda548317421b79c8bd61576a624970311b3bdc3db` for universal-large. The homing and persistence warning, zero draft and Apply action fit above the footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M152 home Z subset / M153 cloud replay
Twenty native engine cases (keyboard Enter and synthetic host touch Done, ten layouts) distinguish text entry from the staged 0.2 mm draft, preserve the draft on Back/reopen and clear it on controller replacement. Apply remains disabled until commit and was never activated. The Draft and homing labels are inside clip bounds. No source change needed for the tested case, no real machine effect or pixel verification. [Exact runtime evidence](../../../docs/research/shift-notes-iris-20261224/M152-M153-HOME-Z-DRAFT-CLOUD-20261229.json). Heater/fan comparison remains open.
