# Manual console — screen design history

**Source:** [console.yaml](console.yaml) · ID `universal-small-console` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5d40ad1b9b23fc9d7cced66fcd737c83c8e54c9b78fe483aa7ce04fbdfc89c66` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Type a raw command and send it to the controller, for users who need something no screen offers.

- Root kind: `container`.
- Component/node kinds in current source: `button` (36), `container` (24), `navigate` (24), `text` (12), `back` (6), `code` (6), `console_command` (6), `machine_request` (6), `set_state` (6), `text_input` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Manual console`, `Console access unknown.`, `Controller command`, `Command to send`, `Send command`, `Reopen console`, `Check firmware in Connection`, `Diagnostics`, `Back`, `Stop`.
- Addressable binding references (sample): `screen.console_text ?? ""`.
- Current variant roots: 5 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [Manual console] Manual console

Outgoing authored navigation targets (sample): `console.yaml`, `connection.yaml`, `diagnostics.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [console.md](console.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+573/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+45/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1251/−158).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+26/−323).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−26).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+10/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+443/−95).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 383. The Manual console captures show Console access not reported, a white Controller command field, disabled Send command and Diagnostics. The 800×480 view gives the helper link almost the same emphasis as Send; the 360 circle leaves spare lower space, while micro and bar are already tight before any review text appears. This is exact raw command entry with a separate review and explicit send. It is not a read-only terminal or a preset command palette. Proposal 1: label · accept | console_text and n6 | Add a persistent leading Command label and noninteractive trailing edit symbol to the contrasting existing text_input. Keep max_length 127 and its draft-to-committed binding. Use Review command or a capability-specific instruction rather than unconditional Press Enter. Distinguish access unknown, disabled and ready for review. | The field remains identifiable after entry without compromising exact input. Proposal 2: alert · accept | n6 and n9 | For context change or explicit denial use a persistent small local warning. Preserve draft clearing, hide Send and preview on changed context, and retain the guarded replace-mode Reopen console button. Show uncertain/not-sent delivery only from an established host outcome binding. | Makes it difficult to mistake a discarded command or denial for execution. Proposal 3: stack · revise | console_text, review_line, n8/n7 | Use a small-gap stretched stack of console_text, review_line and the actual Send button. Preserve max_length 127 and the explicit screen.console_text commit boundary. Require an established edit-revision/dirty-state mechanism to invalidate prior review during editing, and a correlated pending gate before claiming duplicate suppression. Keep the original capability and context guards, host authorization and any required confirmation. Neither Enter nor field change may dispatch. | The existing change event commits screen.draft_console_text, but the shown source has no live dirty, request-pending or reviewed-revision binding. A new layout alone cannot ensure the outgoing command matches an uncommitted edit. Proposal 4: scroll_area · accept | review_line and n10–n11 | Provide one vertical body viewport between the title and fixed exits on overflowing variants. Retain the block's horizontal reading path, with full wrapped reading alternative if physical traversal fails; never put scrollbars inside Send. | Allows full review and access to secondary diagnostics on short panels. Checks/uncertainties: Use non-actuating intercepted requests to compare visible reviewed text and payload byte-for-byte for punctuation, spaces, long tokens, 127-character limits, cancellation and editing after review. Confirm only intentional Send activates console_command. | Check console capability unknown, false and true, revocation while editing, denial, interrupted delivery, cleared draft on changed session/epoch and guarded replace-mode Reopen console. Preserve a valid draft on unrelated detours. | Verify the conditional non-Pi firmware route, Diagnostics, Back and Stop. Exercise keyboard text input, adaptive entry, physical focus and complete horizontal or wrapped review on circle, micro, bar and landscape. | Check effective input capabilities before mentioning Enter and remeasure fixed micro font overrides. | There is no supplied console history or request outcome contract. console_log cannot provide editable raw command review and its shortcut buttons send immediately; keyboard is limited to 16 characters. Neither historical console/diagnostics proposal solves the exact 127-character task.

### Historical comparison or proposal — component-adoption-gallery.html #review-command
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#review-command). Historic evidence; reconcile actual current revision before acting.

Read the whole command before Send: Earlier version. The screen source has changed since this capture. The round editor clips the last words. The preview wraps the committed text above Send, keeping the end of the line visible. Test 249 checks all 11 interfaces. The 127-character input, preview and outgoing simulated command matched exactly. A controller change cleared the preview.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/console.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/console.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../docs/research/screen-reviews/universal-small/console.md). Historic evidence; reconcile actual current revision before acting.

# Universal Small console ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/console.md). SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. Alternate states and interactions need separate evidence. ## Browser initial 1280×720 desktop Both long advisories fit at the smaller text size and full body width. The command field remains empty and Send is visibly disabled. This is a historical browser frame. No action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `3af026bf157a995e3aa22b33ac9549792b2895f785eb85cdb4d190b62194fe45`. ### Historical Universal Small round operation review 360×360 browser viewport, synthetic fixture. The historical title truncates. Both command advisories, the blank field and subdued send action fit. Exact JPEG SHA-256 `a3e4a899fb952ea5a89cc551ce47299cd2d74e96930b80702f2fbbd062d75b86` for universal-small. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
