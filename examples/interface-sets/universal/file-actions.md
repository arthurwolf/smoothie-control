# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `universal-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5ec3f9fc890ac64e2cf3e190dd593c2700e5e407c90f8864427fc08ac8dc67ec` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Files] Files > [Manage file] Manage file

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

Catalogue case 475. Every screenshot shows a monospace Unknown in the source area and disabled Move or rename and Delete. That does not establish that a path literally equals Unknown or that the current listing is absent. At 800×480 and 360 there is room for a meaningful centered empty case; micro and bar need readable full paths once populated. The staged move and permanent delete are distinct guarded workflows. Historical job-browser autocomplete, combobox, context-menu and tree proposals cannot supply a verified destination list or replace exact path review. The code component's horizontal scroller is weaker than character wrapping here. Proposal 1: empty_state · revise | edit_source / edit_move / edit_delete | Use a title-only small empty_state when the actual source binding is null or empty in the initial stage; rely on the existing Back/history exit unless a valid return-to-list action is established. Keep nonempty blocked source paths visible, including a real file named Unknown. Show no fabricated listing entry. | A Back to files action is safe only with known originating history. Direct entry may lack that history, and a new duplicate Back button is unnecessary. Proposal 2: label · accept | edit_source / n8 / n11 / destination | Use persistent foreground Source and Destination labels, retain character-wrapped full path text, and give the existing adaptive input a contrasting fill, trailing edit symbol and cursor clearance. Preserve the 120-character draft binding and distinguish editing from the frozen review target. | Makes exact path comparison possible without a new keyboard or suggestion model. Proposal 3: fieldset · revise | destination / review_move | Use a compact literal legend with the existing destination input and Review move where space permits. Distinguish untouched fallback from a committed empty/unchanged target, showing a conditional wrapping validation reason if the bound error part leaves a gap. Keep Cancel independent. Revalidate the exact reviewed source and changed nonempty destination before Confirm move, retaining every existing job, listing, authority and epoch guard. | fieldset.error_text is a bound text part, not validation, and the template emits the part when a binding exists even for empty text. The existing entry can display the source fallback before a destination has been committed. Proposal 4: alert · revise | n17 / n14 | Use nonclosable local refusal/uncertainty and stale-context messages; distinguish timeout and not_sent where supported. Keep an explicit permanent-delete consequence with the full source, separated Confirm delete and safe Cancel, using verified initial-focus behavior. Say Request accepted unless completion is established. Keep all mutation controls hidden during nonempty delivery. | Acknowledged is currently rendered Done; the supplied contract does not establish whether that means completed mutation. Default focus cannot be assumed from alert layout. Proposal 5: scroll_area · accept | edit_source / n11 | Place long source and review text in one vertical continuous reading area with character wrapping and an accessible name. Keep Cancel and final controls outside where room permits, with Back/Home/Stop… fixed; avoid nested scrolling inside buttons. | Enables inspection of path suffixes on 144p and the circle while preserving command visibility. Checks/uncertainties: Exercise selected and direct entry, identical long basenames, 120-character adaptive edits, Cancel, review return and changes to listing, source, session, epoch or capability while editing. | Compare Idle with complete versus unknown/no-job-path and all blocked cases. Only explicit confirms may send job_move(path,target) or job_delete(path). Check pending, refusal, timeout and uncertain reconciliation without automatic retry. | Read final path characters through touch and physical scrolling on 144p/round, preserve suffixes, caret, focus and navigation on resize and recovery. | No populated source, edit, review, deletion, delivery or history fixture is shown. Host validation, source capture and completion semantics require verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
