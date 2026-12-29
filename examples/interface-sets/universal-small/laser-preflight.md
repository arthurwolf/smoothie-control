# Laser preparation — screen design history

**Source:** [laser-preflight.yaml](laser-preflight.yaml) · ID `universal-small-laser-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1095d9da6f5690af18da2b85a0b83295014005cbbe31e5015bcbd48622a8dc7b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a laser job, covering material, focus, origin and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (35), `container` (32), `text` (14), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Laser preparation`, `Machine type not detected`, `Detect machine`, `Enclosure status`, `Focus`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Laser prep`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Laser preparation
- Machine dashboard > [Tasks] Choose operation > [Laser] Laser preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Laser preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `laser-material.yaml`, `laser-focus.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1536/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2575/−662).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+206/−2162).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+20/−17).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+25/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+310/−39).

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

Catalogue case 411. The 800×480 three-row menu already provides strong centered targets. At 360 the Focus row has different visual weight from Enclosure status and Choose file, although the three surfaces are equally usable. At 256×144 all three fit inline; the 640×172 grid puts two small, left-biased captions over a full-width file choice. These are independent preparation destinations, not confirmed prerequisites. The session last_preparation token records a visit, not an inspection, permission or job readiness. Keeping the file picker distinct is more useful than adding a stepper, checklist or a laser activation control. Proposal 1: stack · accept | Enclosure status / Focus / Choose file | Use three equally growing action rows with actual button growth and consistent centered icon/caption groups on 800 and 360. Keep inline layout where 144p needs height, and two equal peers plus a full-width file row on 640. Refit all visible and conditional peers together, replacing inconsistent Focus sizing or weight where the authored override causes it. Maintain visible themed gaps and edge insets. | Makes Focus as recognizable and accessible as the other preparation routes without adding unnecessary controls. Proposal 2: alert · revise | prepare-machine-unknown / prepare-detect | Use a small nonclosable alert with concise bindings.text under the exact nonready condition, distinguishing error, reported loading and undetected status. Use action_text Detect machine and events.action pushing discovery.yaml only where the expanded action measures adequately; otherwise retain the separately sized prepare-detect button immediately adjacent. Keep original independent laser and file gates. Use a single continuous body scroll if necessary. | The alert expansion always places the action underneath its message, even at size small; the action uses caption typography with no explicit minimum hit height. Residual laser flags may coexist with a nonready profile. Proposal 3: empty_state · revise | Laser preparation | For a genuinely ready profile without laser routes use a small centered empty_state titled Laser setup unavailable and retain Choose file with its pick push, either separately or via events.action if geometry and focus are equivalent. Keep the existing viewed-only token behavior. Do not auto-follow a lone file link when the missing-task explanation and entry state matter. | A ready false or missing laser flag establishes that this profile does not offer the laser routes, not necessarily that hardware is absent. The pictured three-link layout proves nothing about that branch. Checks/uncertainties: Compare 800, 360, 256 and 640 with ready laser, mixed profile, ready nonlaser, waiting and error; maintain visible title, body gaps, focus cues and rail geometry. | Check Enclosure status→laser-material.yaml, Focus→laser-focus.yaml, Choose file→jobs.yaml with file_mode pick and Detect machine→discovery.yaml. No link starts a job or energizes a laser. | Exercise touch, wheel, keyboard, encoder, joystick and two-button access, offscreen reveal, Back from every caller, profile changes and resize. Verify laser:session_id:connection_epoch is never treated as completion. | Only the populated simulated menu is shown. Actual status vocabulary beyond the supplied branches, placement of the entry write and available per-task assets require inspection.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/laser-preflight.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/laser-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/laser-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/laser-preflight.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — laser-preflight.md
Source: [laser-preflight.md](../../../docs/research/screen-reviews/universal-small/laser-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Laser preflight Source is `examples/interface-sets/universal-small/laser-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `a326aabe3b53367f167c6580a3ebb8c431562793d6bca8bf859d7c6ed0172bb9`). Preparation, Material and Enclosure fit. Focus reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e2245479f40db9c89d47ef09ddaa0682b3978e169a4d2ca16d78c1819a63872f` for universal-small. The historical title appears twice. All three preparation checks and four route links fit above the fixed footer. The body takes the full width. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `9f5a4ecbe2f4965f17b7258474fe6e4e57016c400b2cb37c75ff2163919620ad` for universal-small. The historical guide repeats its title. The introduction and first inspection card fit. The next card starts at the scroll edge above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
