# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `universal-small-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7f32b877847211881d77040799bd2caf062e92c8435b47e4d6de9eb093c037ed` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `text` (36), `set_state` (30), `container` (24), `machine_request` (12), `back` (6), `job_delete` (6), `job_move` (6), `navigate` (6), `text_input` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Files] Files > [Manage file] Manage file

Outgoing authored navigation targets (sample): `stop.yaml`.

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

Catalogue case 397. Manage file displays Unknown and disabled Move or rename/Delete on all four simulated previews. The wide layout leaves substantial space below the actions; the circle and short bar have room for a clear missing-source reason. This appears consistent with opening without a populated Files selection, not proof that file mutation is unavailable in normal use. The actual task has separate move-entry, move-review and permanent-delete stages with a captured session/epoch and listing guard. Proposal 1: empty_state · revise | edit_source | Use a small centered No file selected state only for genuinely missing captured path and no outstanding delivery. On invalidated capture retain the exact source and an explicit reload/review reason. Use Back to files only when the verified caller is Files, otherwise retain the ordinary existing exit. Never use the displayed Unknown string as a predicate. | An absent source, removed listing entry, changed controller and job-state block are different conditions. The Back action does not necessarily return to Files on direct entry. Proposal 2: label · accept | edit_source / n11 | Add foreground Source and Destination labels above character-wrapped paths, retaining the original unmodified strings. On 800×480 compare them side by side if both remain readable; stack on smaller roots. | Makes direction and filename differences explicit without imposing a short value-field limit. Proposal 3: fieldset · revise | destination | Keep destination text_input, max_length 120 and screen.draft_destination commit. Use a literal legend and independent conditional wrapped error node before Review; keep Cancel outside. Recheck committed destination nonempty and unequal to source, unchanged reviewed text, captured controller, selectable listing, exact Idle/job condition, job.move capability and authority on final confirmation. Preserve the distinct delete branch. | fieldset.error_text is created at decode time and has no conditional runtime border behavior. Blank initial committed state falls back to the original path. Confirm move currently lacks the Review button's explicit nonempty/different-target condition. Proposal 4: alert · accept | n17 | Use a nonclosable small warning/error alert for invalidated selection, refusal, timeout and uncertain outcome. Separate pending and acknowledged text from these warnings. Do not report completion from acknowledgment unless the host contract establishes it; direct uncertain cases back to reload and review. | Prevents an ambiguous result being mistaken for permission to repeat a destructive operation. Proposal 5: scroll_area · accept | review_move / confirm_move / confirm_delete | Keep the review paths and immediate consequence in a single vertical reading viewport when needed; leave Cancel and confirmation reachable outside it where practical, separate from navigation. | Retains complete path inspection on 144p rather than ellipsizing the distinguishing suffix. Proposal 6: alert · additional | n14 permanent deletion consequence | Use a short nonclosable warning immediately above confirm_delete with the full character-wrapped captured source adjacent. Keep the safe Cancel action separately focusable and do not dispatch from the warning. | Makes permanent deletion unmistakable without losing the file's exact identity. Checks/uncertainties: Test Files entry and direct entry, 120-character names differing at the last character, spaces, blank/unchanged drafts, edit cancellation, resize, removed files and listing refresh. | Simulate only one job_move with original path and reviewed target or job_delete with captured path. Exercise exact complete/unknown-no-path job eligibility, pending, denial, uncertain/timeout and acknowledged delivery with no automatic retry. | Verify touch and physical full-text reading, Cancel versus Back behavior, return focus and scroll, and fixed exits on micro, circle and bar. | No selected-file, editing or delivery capture is provided. Host completion guarantees, path validation and dirty-editor state require verification. Static file menus and short keyboard/combobox proposals cannot replace exact 120-character entry.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
