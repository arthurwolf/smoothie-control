# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `prusa-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `876d33d04ab81aafc369ddc6d0a3e1d883ec7e2dd11c164b17639925f22d0d1e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Choose file] Files > [Manage file] Manage file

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

Catalogue case 260. At all four sizes Prusa Manage file shows Unknown with muted Move or rename and Delete. The 800×480 actions dominate the missing source, while 360 round has space below them. At 256×144 the short footer leaves little space for reviewing long names; the 640×172 side rail is appropriate. This direct fixture cannot establish that a file was selected through Choose file. A valid path, exact destination and stale context must be treated independently. Proposal 1: empty_state · revise | edit_source | Show a centered empty_state only for absent capture and empty file_delivery. Keep an expired or unselectable source in full with a specific reload/review reason. Offer an action using back only when history is verified to be the originating list; otherwise retain the shell exits. | A captured but unselectable path is useful evidence. Empty-state Back cannot promise Files on an arbitrary direct entry, and a completed or uncertain outcome is not just an in-progress request. Proposal 2: fieldset · revise | destination | Use variant:plain, gap:small with the literal legend where it fits, remove duplicate n8, retain the exact text_input and screen.draft_destination change handling, max_length:120 and source fallback. Use explicit committed-path validation, a measured passive edit icon and fresh source/target revalidation. Preserve current Cancel resetting edit_stage, not an unintended write. | The fieldset's bound error child can cost height even when blank, and it cannot by itself distinguish a reviewed path from an active input draft. Proposal 3: alert · revise | n17 | Use persistent status-specific alerts or compact text. Preserve pending, acknowledged, not-sent/refused where reported, and timeout/uncertain. Keep mutations unavailable for any nonempty delivery; retain the reviewed source and target identity until reconciliation. | Acknowledgment is not proven filesystem completion, and a generic capability denial is not host authorization feedback. Proposal 4: scroll_area · accept | review_move | Use one labeled vertical viewport for wrapped Source and Move to paths and stage content. Keep Cancel and existing exits outside when practical. Give Review/Confirm enough height and distinct themed borders, identify permanent deletion explicitly and avoid clipping filenames. | Allows complete source-versus-target comparison on all shapes without reducing hit targets. Checks/uncertainties: Test exact mono paths including a file named Unknown, spaces, separators, longest source, 120-character destination, unchanged/empty targets and differing final characters. | Recheck captured session:epoch, source selectability, Idle and complete or unknown with empty job path, separate move/delete capability and authority at confirmation. Verify exactly one original job_move or job_delete and no request from Review, Cancel or Back. | Test keyboard and adaptive entry, physical reading of passive wrapped text, touch/wheel scrolling, rotary, joystick and buttons, safe Cancel focus, resize, folder restoration and recovery without replay. | No populated workflow, reviewed identity capture, delivery contract or accessible full-path navigation is shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
