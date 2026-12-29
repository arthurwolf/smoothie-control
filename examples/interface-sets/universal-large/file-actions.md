# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `universal-large-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0b69681b5eb9681052bdebd2e413b59f93acaa557f77b33438377af44811dea1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `text` (30), `button` (24), `container` (24), `set_state` (15), `navigate` (11), `menu_link` (8), `machine_request` (6), `divider` (4), `back` (3), `icon` (3), `job_delete` (3), `job_move` (3), `text_input` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Files] Files > [Manage file] Manage file

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [jobs.md](jobs.md).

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

Catalogue case 308. The supplied Manage file render is not a populated management session. At 800×480 and 360 the apparent filename Unknown sits above disabled Move or rename and Delete actions without the expected contextual reason. At 640×172 Move or rename crosses the viewport edge; the micro view shows only workspace facts. The consequential stages are distinct local transitions followed by explicit job_move or job_delete requests. The existing eligibility is unusually restrictive: Idle machine plus complete job or unknown job with empty path, not simply an idle playback state. Proposal 1: empty_state · revise | edit_source | Use a small no-source empty_state only when manage_path is genuinely empty and no delivery outcome is visible. Offer a literal Back action using history, labeled Back to files only on a verified file-list entry. Keep the full captured path and an expired-context or no-longer-listed reason for invalidated captures. | An absent capture and a previously valid source lost through relisting or controller change require different explanations. A generic Back action cannot guarantee a file-list destination on direct entry. Proposal 2: alert · accept | n33 | Use nonclosable local alerts for expired session/epoch, file no longer listed, machine busy, unsupported move/delete and delivery failures. Preserve pending and acknowledged text distinctly; unknown/timeout requires reload and review before retry. Give delivery priority over empty state. | Explains disabled actions and avoids treating an uncertain operation as failed or safe to repeat. Proposal 3: fieldset · revise | destination | Retain destination as the 120-character text_input and its exact draft change action in a small-gap fieldset with the fixed legend. Add a separate noninteractive trailing icon only if packaged and measured. Bind error_text for empty/unchanged targets. At confirmation recheck the reviewed target, source, listing, session/epoch, capability and original machine/job gate; retain the distinct Cancel stage reset. | fieldset has a literal legend and bindable error_text but no edit-glyph slot or built-in validation. Confirm move currently lacks the destination checks made at Review move. Proposal 4: slide_to_confirm · revise | confirm_delete | Keep the explicit delete review and guarded Confirm delete button as the baseline. Trial an additional slider only where all supported inputs can arm, cancel and confirm, with a captured immutable path/context, explicit disarming on invalidation and a separate stage Cancel. Dispatch job_delete solely from the final guarded confirmation. | slide_to_confirm hides its keys while disabled but retains its armed flag. Timeout does not emit cancel, and an accessible adjustment path for all physical devices is not established. A slider cannot replace those safeguards by itself. Proposal 5: scroll_area · accept | edit_move / cancel_edit | Use one vertical task viewport for paths, stages and alerts; keep Cancel and shell exits accessible outside where feasible. Show the source before rail metadata in retained compact roots. | Protects full-path review without shrinking controls. Checks/uncertainties: Enter via file_manage with real synthetic selectable paths; test missing source, removed listing, changed epoch, capability combinations and each exact job eligibility state. | Check 120-character paths differing only at the end, keyboard/adaptive editing, Cancel, confirmation, double activation, timeout, denial and acknowledgment. Inspect exact job_move path/target and job_delete path only after consent. | Ensure uncertain delivery requires reconciliation, never blind retry. Verify all-input reading through long paths, Back to original folder/focus and stable exits. | No stage beyond the invalid entry is pictured. The meaning of acknowledged as final filesystem completion and the intended exclusion of idle jobs need contract confirmation.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
