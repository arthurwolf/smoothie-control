# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `smoothie-glcd-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ca7ceb9418f115593d7d4bf7f4d10255945212fb74e0791c98d7eb94fb96d5f1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Choose file] Files > [Manage file] Manage file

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

Catalogue case 276. The GLCD Manage file simulation shows Unknown and disabled Move or rename/Delete rather than a populated review. At 800×480 the action strips dominate; on the 360 circle the short group is high in the body. The 256×144 and 640×172 roots need a reliable way to compare the full unbroken source and destination while preserving the footer or rail. This flow has a real two-stage decision and must not be replaced by a generic command menu. Proposal 1: empty_state · revise | edit_source | Use title-only No file selected when the captured path is absent and file_delivery is empty. Preserve Back and only offer an explicit Files-return action with verified history. Retain the complete captured path and a separate stale-listing/context warning when no longer selectable. | Return to Files is not guaranteed for direct entry, and instructional empty-state copy is unnecessary. Proposal 2: alert · revise | n17 | Use short persistent status-specific alerts for unavailable capability, listing/session mismatch, invalid job state and delivery. Render acknowledgment as acknowledged unless result semantics prove completion. Keep mutations hidden for nonempty file_delivery and require listing reconciliation before uncertain retry. | The existing acknowledged branch says Done without evidence of confirmed filesystem state. Proposal 3: fieldset · revise | destination | Use plain small-gap fieldset on fitting roots with n8 as a literal legend, retaining the 120-character text_input, exact screen.draft_destination change handling and source fallback. Use compact conditional validation for committed empty/identical paths. Recheck the exact reviewed target and captured source before confirm_move, without changing Cancel's stage reset. | A bound empty fieldset error can still occupy layout space and the legend is not a substitute for draft/review separation. Proposal 4: scroll_area · accept | edit_source / n11 / n14 | Provide one vertical reading region for full character-wrapped Source and Move to text or the permanent-delete consequence. Keep confirmation, Cancel and shell exits accessible outside it where practical; reserve a visible contrast gap and safe default focus on Cancel for destructive review. | Permits comparison of complete names on 144p and round displays without sideways path hunting. Checks/uncertainties: Check Files entry, genuine direct entry, literal Unknown filename, 120-character paths, spaces, punctuation, identical prefixes and final-character differences using usable mono character wrapping. Do not substitute a 16-character keyboard or horizontal-only code block. | Verify session:epoch, source selectability, Idle, complete or unknown with empty job path, individual capabilities and host authorization. Review, Cancel and navigation send nothing; only explicit confirmation requests job_move or job_delete once for the reviewed paths. | Exercise touch/keyboard/adaptive entry, encoder and button reading, joystick, wheel, safe cancellation, resizing, original folder restoration, context change, pending, refusal and uncertain recovery. | No valid source, actual editor, reviewed snapshot, delivery correlation or direct-entry history is shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
