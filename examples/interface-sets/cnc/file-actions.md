# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `cnc-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `bd464d5a759fb1fb6e6fa230d135e55dc6728ed87e1dd6c6b5da64ea37c09c04` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Files] Files > [Manage file] Manage file

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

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

Catalogue case 63. The four simulated Manage file views show Unknown above disabled Move or rename and Delete with no useful reason. This may be direct entry without captured Files context; it does not prove a filename or permanent unavailability. At 800×480 and 360 there is room for explicit source and target identity. At 256×144 and 640×172 the reading area must retain the distinguishing path suffix and safe exits. The staged move and separate permanent-delete review are meaningful safeguards, not a wizard or a context menu. Proposal 1: empty_state · revise | edit_source | Gate an actionless small empty_state on a missing captured path before editing, leaving the existing Back/Home/Stop. For changed session/epoch or lost selectability preserve the captured source and show the specific blocker; do not erase a valid draft or an outstanding outcome. Add a Back-to-files action only where caller history is verified. | A missing selection, changed controller and removed listing are different. An extra Back to files action cannot safely assume the history of direct entry. Proposal 2: label · accept | edit_source | Add foreground Source and Move to labels above complete character-wrapped path nodes; retain the original values. Give destination a contrasting edit fill, persistent Path caption and trailing pen, keeping its 120-character draft binding. | Makes source and proposed target distinguishable even after typing. Proposal 3: fieldset · revise | destination | Use a plain fieldset with gap:small and a literal New path legend where it fits. Bind short errors only to established committed validation failures; avoid errors during active entry or use conditional text outside. Retain destination's change binding, enforce nonempty/different at review and confirmation, and keep Cancel outside any disabled group. Never submit from the field. | fieldset has a literal legend, medium internal padding and an error child whenever error_text is supplied. The committed destination is not necessarily the text currently being edited. Proposal 4: scroll_area · accept | Manage file | Put the current stage's full source and destination reading content in one vertical viewport, retaining Cancel and final actions outside when space permits. At 640×172 use available horizontal space for labeled paths rather than removing rail exits. | Ensures the distinguishing end of a long path can be inspected. Proposal 5: alert · accept | n17 | Use small nonclosable alerts for a lost listing/context, blocked job, missing operation support, refusal or uncertain/timeout result. Prioritize delivery over ordinary readiness. Keep pending and acknowledged separate; tell the operator to reload before retrying an unknown outcome. | Prevents a second destructive operation based on an ambiguous response. Proposal 6: slide_to_confirm · revise | confirm_delete | Retain the existing delete stage and separate Confirm delete/Cancel as the baseline. Trial a medium slide only in a proven fitting, supported variant with explicit context/stage invalidation, timeout, a safe cancel path and equivalent non-gesture route. Gate events.confirm and the request against the reviewed source, complete original guards and current authorization. Do not layer a second ambiguous Cancel over cancel_edit. | The slide hides its keys but retains armed state on disabled, and resetting bind alone does not reset its private position. Its 120 px minimum track, 56 px medium height and step-input requirement are problematic on micro and two-button panels. Replacing a working explicit confirmation requires proven disarming. Checks/uncertainties: Check valid listing, missing/removed paths, session and epoch changes, Idle and complete versus unknown-with-empty-job-path, move/delete capability independently and host denial. | Test Unicode and 120-character destinations, editing cancellation, long path reading, review and return. Confirm exactly one job_move with original and reviewed destination or job_delete with reviewed source only. | Verify pending, refusal, timeout, uncertain and acknowledgment semantics before saying Done. Preserve continuous physical reading access and fixed exits. | No valid selection, edit or confirmation view is supplied. The acknowledgment completion contract and reliable slide disarm on lifecycle interruption remain unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
