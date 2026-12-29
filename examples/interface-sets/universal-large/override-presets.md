# Override presets — screen design history

**Source:** [override-presets.yaml](override-presets.yaml) · ID `universal-large-override-presets` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a025f49a1919137a86e0ca6b7feb6d59ef6ef033712403e8b570cc4d2d9c2e0c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One-tap preset percentages for one override (chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (70), `set_state` (28), `container` (22), `text` (16), `navigate` (15), `icon` (9), `menu_link` (4), `back` (3), `divider` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Override presets`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `50%`, `50 %`, `50 %, current`, `75%`, `75 %`, `75 %, current`, `100%`, `100 %`, `100 %, current`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed presets") : (parameters.override == "flow") ? ("Flow presets") : ("Laser presets")`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.overrid`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "priority": 1}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Tune] Tune job > [Presets] Override presets
- Universal workspace > [Job] Job > [Tune] Tune job > [Adjust laser %] Override adjustment > [Presets] Override presets

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `override-adjust.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [override-adjust.md](override-adjust.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3159/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5321/−1131).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+427/−5955).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+113/−87).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+952/−132).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 342. This screen edits a numeric session draft only. The 800×480 and 640×172 examples expose five feed percentages in one row; 360 visibly cuts the percentage signs on the longest choices. At 256×144 the initial viewport is general metadata. The authored pairs alternate between an actionable button and a no-op representation of the selected draft. This is the strongest candidate here for a controlled choice group, unlike the direct-command overview. Unset, custom and selected drafts must remain different states. Proposal 1: button_group · revise | 50% / 75% / 100% / 110% / 125% | Use separate guarded selectable button_groups with literal string keys for each target and unique bind keys. Bind value to the matching draft's string key only for a preset match and explicitly to '' otherwise. In events.select map the stored key to the exact numeric session value, with no request or navigation. On narrow roots use two equally measured groups with the same external highlight source; retain original buttons if selected/focused contrast or accessibility fails. | button_group supports up to six literal items and controlled highlighting, but its select event exposes the stored string key, not a numeric payload. A controlled null falls back to internal last state. Its tint-only highlight does not ensure a sufficiently distinct selected state. Proposal 2: key_value · accept | n38 / n39 | Use inline Draft with the existing parameter-specific fallback expression on wide roots; stack where narrow. Put it next to or immediately below choices before Review draft. Do not label it applied. | Makes the consequence of selection clearer than the small two-line white tile. Proposal 3: alert · revise | override-blocked | Use a nonclosable warning for the actual application restriction, distinguishing unknown support, missing overall or target capability and conflicting flow/speed capability. Keep draft selection local and retain Review draft's existing profile conditions and downstream safeguards. | A general unsupported message omits the flow/speed conflict at Apply and could imply that local drafting itself sends a request. Proposal 4: empty_state · accept | unavailable-reason | Center short profile-specific titles with the existing Available tools or Machine configuration action and push destination. Keep title and exits outside. | Clearly distinguishes missing profile data from no preset selected. Proposal 5: scroll_area · accept | Review draft | Place task content first in one labeled vertical viewport on constrained fallback layouts, keeping exits outside and full focus reveal. Audit Universal Large eligibility rather than shipping the 256×144 workspace arrangement. | Exposes the first choice without shrinking targets or paging. Checks/uncertainties: Check unset, sentinel −1, true zero, decimal/nonpreset values, every target-specific percentage and repeated activation. No choice may select the first segment by default or overwrite a custom draft on render. | Inspect the numeric session keys independently. Review draft pushes override-adjust.yaml with the same override; neither selection nor review sends set_override. Check flow requires extruder and speed requires laser for that link. | Test percentage fit, translated group labels, non-color selection indication, touch/wheel, keyboard, encoder, joystick and button access through Review draft; retain focus and valid drafts on resize and return. | Check profile fallback routes and supported large-family selection. | No selected draft or speed variant is pictured. The no-op button styling and actual available selection accessibility are unseen. A segmented_control would default to the first item on an empty value and is a weaker match.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/override-presets.yaml 8 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/override-presets.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/override-presets.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/override-presets.yaml 12 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/override-presets.yaml 11 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-49
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-49). Historic evidence; reconcile actual current revision before acting.

Override presets: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Override presets: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — override-presets.md
Source: [override-presets.md](../../../docs/research/screen-reviews/universal-large/override-presets.md). Historic evidence; reconcile actual current revision before acting.

# Feed % presets Historical round browser first frame at 360×360 with the synthetic profile (JPEG `a55983bfc07303953af4c96f88c4df022ac39dba972de179de9b9ed03587dd04`). The historical five-button row breaks every percent sign onto another line and the first hint competes with its text. Review and apply is a separate destination. Recheck the [shared numeric preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact observation and editor review 256×144 engine viewport, retained browser preview, synthetic fixture. The historical preset buttons split digits and clip some values. See the [shared preset repair](../shared-causes.md). No control was activated. JPEG SHA-256 `165bc26848f858497c283f279e8c0388662f15b1c93f150add4971e306352a41`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d60d278183e7bef9cdfe9ef328056cc24ffb8bffc8df65010c12807fff6e8a75` for universal-large. All five feed presets fit as controls, with percent signs wrapped onto a second line. Review and apply and the unset request fit beside the sidebar. No control was activated. The desktop wrap is the same historical caption problem documented in the [shared numeric preset repair](../host/numeric-preset-fit.md). The current universal-large template has 60 numeric button definitions across its layouts and override branches. Each has a numeric-only visible caption, a percent-bearing accessible label and a minimum width of at least 44 px. This source readback supplements the matched browser evidence linked above.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
