# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `plotter-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ef464e7ac99d5087d26ef17f3a7e3d8645bdc31df68a0eed2a822e82cbc35293` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Files] Files > [Manage file] Manage file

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

Catalogue case 220. All four captures show Unknown and disabled Move or rename/Delete, with no explanatory reason visible. At 800×480 those disabled actions occupy two large strips; at 360 they sit above an empty band, while the bar and 144p fit only brief content. The real safety-critical views are the listed source, 120-character destination editor and separate move/delete confirmations. Missing session context must not be confused with an actual file named Unknown. Proposal 1: empty_state · revise | edit_source / edit_move / edit_delete | Use a small No file selected empty_state only for a verified absent/empty session.manage_path, retaining the existing shell Back. Add Back to files only when the actual caller history guarantees it. Preserve and display any supplied path on invalidation with a reselection reason. Hide unavailable initial edit actions rather than substituting another target. | Back is history-based and direct entry may not have a Files caller. A missing source, an invalidated listing and a legitimate Unknown filename are distinct cases. Proposal 2: fieldset · accept | n8 / destination / review_move | Group the existing adaptive text_input under New path including filename with a contrasting field and edit marker. Keep max_length 120 and its draft-to-screen.destination binding. Bind error_text for empty or unchanged committed targets; retain Review move and validate controller path restrictions where available. | Makes draft and review distinct without replacing exact entry with a shorter keyboard. Proposal 3: scroll_area · accept | edit_source / n11 / n14 | Provide a single vertical reading region for character-wrapped source and proposed target, visibly labeled Source and Destination. Keep Cancel and confirmation reachable outside when practical and preserve the permanent-delete question. Revalidate source and reviewed target before dispatch. | Makes differing path suffixes reviewable rather than relying on ellipses. Proposal 4: alert · revise | n17 | Show persistent pending, request accepted, not sent/refused as established, timeout and uncertain states. Use nonclosable warning/error alerts for invalid context and unresolved outcomes, retaining exact source and reviewed target. Give move and delete their own unsupported reasons. Preserve nonempty file_delivery suppression and require a refreshed listing and renewed review before retry. | n17 currently says Done on acknowledged; an acknowledgement is not independently verified listing completion. The existing invalid-context expression also needs explicit null behavior and separate capability reasons. Checks/uncertainties: Test listed source, actual Unknown filename, empty source, common-prefix paths, punctuation, 120-character input and unchanged/empty destinations. Confirm change copies screen.draft_destination without dispatch. | Recheck source selectability, captured session_id/connection_epoch, Idle, job complete or unknown-with-empty-path and independent job.move/job.delete capabilities at final commitment. Revalidate nonempty changed target for move. | Simulate exactly one job_move(path,target) or job_delete(path) only after its own confirmation; Cancel clears edit_stage without deleting or moving. Test repeated activation, context replacement and no replay. | Check touch, real keyboard, rotary and two-button editing and physical reading of the complete monospace paths on each size; preserve safe Cancel and Back. | The fixture does not establish whether Unknown is literal data or a missing-binding rendering. Controller path rules, listing refresh and acknowledgment semantics are not supplied. The 16-character keyboard, suggestion-based combobox and single-line textarea are not safe replacements for the adaptive editor; code would introduce horizontal scrolling.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
