# Manage file — screen design history

**Source:** [file-actions.yaml](file-actions.yaml) · ID `lathe-file-actions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e3a576065e0ba402e95b563529a17edbfeaba4f3d1598ecdba2da8b13b87f9e3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Review a listed SD program before moving, renaming or permanently deleting it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (42), `set_state` (35), `container` (28), `machine_request` (14), `back` (7), `job_delete` (7), `job_move` (7), `navigate` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manage file`, `Source`, `session.manage_path`, `Move or rename`, `New path including filename`, `Review move`, `Move to`, `concat("Move to ", screen.destination)`, `Confirm move`, `Delete`, `Delete permanently?`, `Confirm delete`, `Cancel`, `File change`, `Back`, `Stop`.
- Addressable binding references (sample): `session.manage_path`, `screen.destination ?? session.manage_path`, `concat("Move to ", screen.destination)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Files] Files > [Manage file] Manage file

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

Catalogue case 152. The 800×480 and 360 views show Unknown with two disabled actions and no visible explanation; 256×144 and 640×172 present the same unresolved state in compact form. This looks like an entry lacking managed-file context, not proof that an actual SD file is named Unknown. The important task is comparing an exact source and destination or confirming permanent deletion. The stage transitions are local; only confirm_move and confirm_delete should mutate files. A short keyboard, autocomplete or a generic wizard would lose the existing path or review contract. Proposal 1: empty_state · revise | edit_source | Use a small centered empty_state for an absent captured source. For a known path retain character-wrapped mono identity with a precise listing/context reason. Say File no longer listed only with authoritative listing evidence. Use the existing Back once; label an extra action Back to files only where its caller is verified. | A missing selectable entry need not mean the file was removed; the listing may be partial, unavailable or from a different session. History Back also need not lead to Files on direct entry. Proposal 2: alert · accept | n17 | Provide an always-readable nonclosable problem alert for changed source context, active job, unavailable operation, refusal or unknown/timeout outcome. Preserve pending feedback separately and label acknowledgement according to actual controller semantics; direct the operator back to reload before retry. | Prevents a silent blocked state or duplicate change after uncertain delivery. Proposal 3: fieldset · revise | n8 / destination / review_move | Use a plain small-gap fieldset with the static legend and existing 120-character text_input in children; put a noninteractive verified edit icon beside the field using a row if it fits. Prefer a conditional wrapping error child for blank/unchanged committed paths. Preserve draft_destination change, explicit Review, and recheck the reviewed source, destination validity and complete original guard at confirmation. | fieldset has no edit-icon slot, and its bound error_text is emitted whenever supplied, even when empty. It cannot be assumed to collapse or change the outline. Proposal 4: scroll_area · accept | edit_source / n11 / n14 | Use a single vertical reading viewport with character-wrapped, labeled From and To paths on review. Keep Cancel, deliberate confirmation and shell navigation outside it when practical. On the bar use the full central width; avoid text ellipsis on differing filename suffixes. | Allows inspection of every character instead of relying on truncated names. Proposal 5: slide_to_confirm · revise | confirm_delete | Retain the existing labeled confirmation and separate Cancel as the baseline, with safe initial focus and separated hits. Only trial a slide on proven input variants with the full guard rechecked on confirm, context invalidation, explicit cancel_edit and demonstrated disarming. Never replace all physical paths with dragging. | The existing staged confirmation already provides an explicit decision. The slide retains arming when disabled, its timeout emits no cancel, and a two-button arming path is not established. Checks/uncertainties: Compare actual Files → Manage capture with direct entry, path literally named Unknown, removal, incomplete listing, session/epoch mismatch and long common-prefix paths. | Exercise complete versus unknown-with-empty-path job conditions, capability split, exact editing, Cancel, Back, pending, refusal, timeout and acknowledgment. Confirm one job_move(path,target) or job_delete(path) in a nonactuating trace only. | Read every path character by touch, wheel and physical controls; test resize, draft restoration, confirmation focus and Stop access. | The actual selected-file fixture, listing completeness, host path restrictions and meaning of acknowledged delivery are not shown.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
