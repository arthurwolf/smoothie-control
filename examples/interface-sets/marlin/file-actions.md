# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `marlin-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ffff1abe40a77b581f3058a861d5d742a10ee539d9593f2cc4cae9c6010d8658` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Choose file] Files > [Manage file] Manage file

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

Catalogue case 187. The Marlin Manage file views all show Unknown with disabled Move or rename and Delete. At 800×480 and 360 this leaves substantial blank space; at 256×144 and 640×172 there is space for a concise reason but not a redundant form. Source identity and destructive confirmation matter more than a new widget. The currently supplied stage machine already separates editing, review and mutation. Preserve the 120-character text_input and its adaptive input behavior; the registry keyboard's 16-character limit and code's horizontally scrolling wrapper are poor substitutes for exact entry and complete path review. Proposal 1: empty_state · revise | edit_source / edit_move / edit_delete | Show a small centered no-source state only when the capture is absent; retain any known source and identify invalid context or incomplete listing separately. Use the existing Back, naming it Back to files only for verified return paths. Keep temporarily blocked actions for a valid source. | A missing selectable record alone cannot establish removal, and direct entry may not have a Files history entry. Proposal 2: label · accept | edit_source | Add a persistent Source label in foreground and keep the actual path in the existing character-wrapping text without ellipsis. Make read-only path styling distinct from destination's contrasting editable fill and trailing edit symbol. | Separates displayed identity from a link or a writable draft. Proposal 3: fieldset · accept | n8 / destination / review_move | Use a plain small-gap fieldset with legend New path including filename, existing text_input and validation error for blank or unchanged committed destinations. Keep max_length 120 and the current draft/change contract. Require the same validation again at confirm_move. | Makes the requirement persistent while typing and explains disabled Review without replacing adaptive entry. Proposal 4: divider · accept | n11 | Use a thin unlabeled divider between the full Source and Move to blocks only in confirmation. | Makes a changed directory or suffix easier to compare without a table. Proposal 5: scroll_area · revise | edit_source / n11 | Use one labeled vertical reading viewport with character-wrapped mono paths, fade:false or measured trailing clearance, and no two-line truncation. Preserve confirmation evidence and exits. | The fixed fade can hide the filename suffix being reviewed. Proposal 6: footer · revise | cancel_edit | Use a measured task footer only on sufficiently large rectangular roots, with Cancel and the one visible stage action. Keep existing accessible stage buttons on short roots and distinguish local Cancel from history Back. | footer.actions is a nonshrinking group capped at three children. A compact footer has a 36 px minimum plus action padding, which can crowd a micro screen already carrying the shell. Proposal 7: slide_to_confirm · revise | confirm_delete | Keep the explicit permanent-delete review and ordinary confirmation with separate Cancel. Trial a deliberate slide only on proven input variants, with complete context checks at confirm, explicit disarm on invalidation and no request on arm or timeout. | A slide cannot guarantee two-button completion, and disabled or timed-out arming does not automatically clear edit_stage. A gesture-only redesign is not justified. Proposal 8: alert · revise | n17 | Use nonclosable failure/uncertain alerts or compact wrapping equivalents. Separate operation-specific capability, context, pending, not-sent, refusal and unknown branches. Say Request accepted until authoritative completion is established. | The catch-all n17 failure currently conflates refusal with other outcomes and acknowledgment says Done without supplied completion semantics. Checks/uncertainties: Test literal Unknown, missing/changed source, both exact job eligibility branches, source and committed destination identity at confirmation, capability changes and epoch replacement. | Exercise editing, Cancel, resize, keyboard, rotary and touch full-path reading. Verify only the corresponding job_move or job_delete from final confirmation, with no retry after uncertainty. | No valid-file, confirmation, delivery or hardware-input view is supplied.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
