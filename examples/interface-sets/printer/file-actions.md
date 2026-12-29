# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `printer-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `51857d5324a3ca3b5d64a14804610c7088ad0c53fe8276b486751f34c2b96b41` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Files] Files > [Manage file] Manage file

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

Catalogue case 242. All four simulated Manage file views show Unknown and disabled Move or rename/Delete, without a useful visible explanation. At 800×480 the two very tall disabled strips dominate; the circle leaves considerable unused central space. The 256×144 root has little room for an editor plus consequences, whereas 640×172 reserves a useful right exit rail. No valid file or review stage is pictured. The exact path and controller context matter more than a more elaborate confirmation component. Proposal 1: empty_state · revise | edit_source | Use a centered title-only empty_state for a genuinely absent session.manage_path with empty file_delivery. Keep a captured path visible on listing/context expiry with a reload warning. Offer a Files-return action only for a verified caller history; otherwise retain existing exits. | No captured source, an expired listing, and a temporarily blocked valid selection are different. Back is not guaranteed to lead to Files on direct entry. Proposal 2: fieldset · revise | destination | Use a plain small-gap fieldset where measured, retain n8 as the legend, destination text_input with max_length 120, existing draft_destination change handling, and Review move. Show validation only for committed empty/unchanged targets; retain primitive layout on micro if needed. Recheck unchanged source, captured context and reviewed nonempty different destination at confirmation. | fieldset.error_text adds a child whenever bound, even for an empty expression, and its template does not implement the documented error border. Editing requires an actual reviewed snapshot. Proposal 3: scroll_area · accept | edit_source/n11/n14 | Place character-wrapped source and target reading content in one vertical region, preserving complete text. Keep applicable Cancel and confirmation controls outside where feasible, with no scroll inside a button. | Supports accurate comparison on the micro and circle without horizontal path hunting. Proposal 4: alert · revise | n17 | Use persistent titleless alerts with static tones and bound text for pending, acknowledged, uncertain/timeout, refused and specific blockers. Keep all mutations hidden for nonempty delivery and require refreshed listing/review before uncertain retry. | Acknowledgment alone does not establish filesystem readback, and capability absence differs from denial. Proposal 5: stack · accept | edit_move/edit_delete | Center the initial compact action group with measured gaps on roomy panels, retain distinct destructive styling, and reclaim excess strip height for the actual path. Keep one-column micro and round layouts. | Balances source review against the actions rather than emphasizing inactive buttons. Proposal 6: stack · additional | confirm_delete/cancel_edit | Keep the permanent-delete consequence and full source adjacent to distinct buttons; put Cancel first in safe focus order, without changing its edit_stage reset or Back history. | Avoids accidental confirmation during physical traversal. Checks/uncertainties: Use selectable files including Unknown, long similar paths, whitespace and 120-character targets; inspect exact character-wrapped monospace source and destination by touch and physical scrolling. | Check complete or unknown-with-empty-path job, Idle, selectable source, session:epoch, individual capabilities and host authorization immediately before one job_move or job_delete. Review, Cancel and navigation send nothing. | Exercise offline recovery, pending, refusal, timeout, acknowledgement, invalidation during review, resize and return to the original folder. | No populated stage, delivery producer, reviewed-source snapshot or direct-entry history is evidenced.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
