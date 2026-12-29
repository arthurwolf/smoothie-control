# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `laser-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0b2240f8921fabab0a2828a9d2fe61883ccee475a916f6390ba652eddb41a5c1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Files] Files > [Manage file] Manage file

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

Catalogue case 120. All simulated views show Unknown and disabled Move or rename and Delete, with no useful visible explanation. At 800×480 these disabled strips dominate; round and micro retain full captions, and the bar preserves navigation on the right. The file task actually owns several stages and strict connection/listing/job guards, so it cannot be treated as a redundant launcher. The source binding can replace the literal Source label, and n17 currently describes acknowledgment as Done without demonstrated listing reconciliation. Proposal 1: empty_state · revise | edit_source / edit_move / edit_delete | For absent captured selection and no delivery, show a small centered No file selected with existing Back to the verified caller, or keep the shell Back alone. Distinguish changed listing/session from temporarily unavailable listing; retain the source and valid draft for blocked states. Never match the rendered word Unknown. | A direct entry may lack history and a temporarily missing listing is not proof that the source was removed. An empty-state action must not add a second misleading Back route. Proposal 2: fieldset · accept | n8 / destination / review_move | Use a plain small-gap fieldset in the move stage with legend New path including filename, persistent contrasting text_input and bound error_text for empty or unchanged committed path. Preserve 120-character capability, screen.draft_destination→screen.destination commit and existing Review transition. Keep Cancel outside the disabled group. | Distinguishes a draft from the exact source and the later confirmed destination without replacing the adaptive editor. Proposal 3: stack · accept | edit_source / n11 | Label the source and target separately and retain character wrapping, exact spelling and full extensions. Stack on micro and round; use aligned equally growing comparison regions on wide only when both paths remain readable. Keep Move and Delete visually separated and give Delete distinct destructive treatment. | Reduces source/target confusion and accidental selection of Delete. Proposal 4: alert · revise | n14 / n17 | Separate current listing/job/capability blockers from persistent mutation delivery. Use a nonclosable deletion warning, keep exact source visible and distinguish pending, accepted awaiting listing verification, not sent, actual refusal, and timeout/uncertain requiring reload. Use compact wrapping text on short roots. | The current compound status masks some missing capabilities and equates acknowledged with completed. Host rejection and not-sent are not interchangeable. Proposal 5: slide_to_confirm · revise | confirm_delete | Retain the explicit Confirm delete/Cancel path on constrained hosts. Trial the slide only with verified adjustment support and finite timeout; clear arming on Cancel, stage exit, listing or controller change. Recheck the exact captured source, selectability, context, job, capability, authority and empty delivery on final confirmation. Only confirm dispatches job_delete. | The existing delete stage is already explicit confirmation. slide_to_confirm does not clear arming on disable, its timeout emits no cancel, and slide cancellation is not guaranteed on every input. Proposal 6: scroll_area · accept | edit_source–n17 | Use a single vertical body viewport for wrapped paths and stage content, keeping Cancel and navigation reachable outside when possible. Preserve the automatic editor's own input behavior and reveal focused review actions. | Supports complete reading without path truncation or arbitrary pages. Checks/uncertainties: Test both valid and absent paths, a real Unknown filename, 120-character punctuation-rich destinations and nearly identical source/target names. Preserve mono character wrapping and full extensions; keyboard is limited to 16 characters and cannot replace text_input. | Verify complete or unknown-with-empty-job-path eligibility, Idle, matching manage_connection, separate job.move/job.delete capabilities, and nonempty changed destination rechecked at final move. | Test adaptive entry, Review, Cancel, Back, all physical inputs, scroll/resize, pending duplication and recovery. Confirm only job_move(path,target) or job_delete(path) is sent on the matching final action. | No populated editor or confirmation is rendered. Listing refresh, source capture and acknowledgment semantics require host evidence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
