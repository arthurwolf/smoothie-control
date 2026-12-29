# Preparation library — screen design history

**Source:** [preflight-center.yaml](preflight-center.yaml) · ID `universal-small-preflight-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fc0791c96205350e0a60808ff5347ea6dea2d79b4401537aac0ae37eee6b9fd4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of the preparation screens for each machine type.

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `navigate` (63), `container` (36), `text` (18), `back` (9), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Preparation library`, `Waiting for the machine profile.`, `Available tools`, `Print preparation`, `Milling preparation`, `Laser preparation`, `Drawing preparation`, `Turning preparation`, `Back`, `Stop`, `Prepare`, `Prep library`, `Print setup`, `Milling setup`, `Laser setup`, `Drawing setup`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 8 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_width": 479, "max_height": 479, "priority": 41}`; `{"shape": "round", "min_height": 160, "max_width": 240, "max_height": 240, "priority": 42}`; `{"shape": "round", "min_height": 480, "priority": 42}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44}`.

Authored navigation examples:
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Preparation library
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Preparation] Preparation library

Outgoing authored navigation targets (sample): `extensions.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+681/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2917/−158).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+68/−565).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+51/−40).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+64/−28).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 436. The preparation library presents five same-weight destinations, all using a clipboard. At 800×480 the centered five-row arrangement is readable; at 360 the short Prep library title and five approximately 40 px rows fit well. At 256×144 five very shallow rows fit visually but require a physical target check. The 640×172 broad, shallow rows are the strongest grid candidate. This is a profile-filtered reference launcher, not a series of preparation steps. A wizard, progress_steps or tab strip would imply sequencing or retained selection; static control items cannot replace the existing ready-plus-role visibility predicates. Proposal 1: panel · revise | n8–n12 preparation links | Retain the existing successful 800 and 360 arrangements initially. For 640 try three measured columns with a balanced final pair; for 256 try two measured columns only if captions and touch targets improve. Prefer short unambiguous preparation names with full accessible destination labels. Use admitted role-specific symbols and equal growth with usable minima. Route a single safe preflight directly at activation of either originating entry only when the profile is ready, exactly one final role is eligible, and the preflight retains its own original entry behavior. Do not redirect a currently open menu after asynchronous profile changes. | A wrapping panel has no explicit column-count prop, and potentially five role choices leave an odd last row. Short setup labels may collide with separate destinations such as Laser setup. Route bypass must not transfer a visit token to an unrelated or changing profile. Proposal 2: empty_state · accept | n6/n7 profile fallback | Use mutually exclusive centered empty states under the persistent Preparation title. Bind waiting and failure explanations without a phantom option; ready with no operations gets Available tools wired to the existing extensions.yaml push. Use small short text on micro and round; preserve the same fallback in variants whose merged facts show only the button. | Explains why no preparation is offered without mistaking an unread profile for an unsupported machine. Checks/uncertainties: Check all five individual roles and combinations, missing or loading profile, error and ready-zero. The fallback must use a short bound title, no phantom actions for waiting/error, and Available tools→extensions.yaml only for ready with no roles. Measure the small empty_state's wide padding and 44 px action. | Verify exact print-, milling-, laser-, drawing- and turning-preflight pushes. Check All tasks and Prepare machine entry chains, direct entry, navigation cycles, one Back after any validated bypass and preservation of focus/offset. | Compare long translated names, both themes and hardware key hints. Test touch drag, wheel, keyboard, encoder, joystick and two buttons on small and wide panels, retaining one continuous vertical viewport if physical minima require it. | Only all-five simulated roles are rendered. The compact variants' actual parent conditions and waiting/error copy, package symbols, caller routing and effective singleton entry behavior remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/preflight-center.yaml 5 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/preflight-center.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/preflight-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/preflight-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/preflight-center.yaml 2 53.6 x 3.8

### Historical comparison or proposal — screen-layout-trials.html #saved21
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved21). Historic evidence; reconcile actual current revision before acting.

Preparation library: Five nearly identical entries share an icon. Increase the type so the machine names carry the distinction.

### Existing Markdown review (recorded at earlier revision) — preflight-center.md
Source: [preflight-center.md](../../../docs/research/screen-reviews/universal-small/preflight-center.md). Historic evidence; reconcile actual current revision before acting.

# Preparation library Historical round browser first frame at 360×360 with the synthetic profile (JPEG `203bdb534a680437cd7d573de55241f77a21c7b988d42500ab7039081c9ca30b`). The full header and all five preparation destinations fit. Back and Stop are separately visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `fc8f7cef44093f2bbde776574ce9148fda90a01b2225c540c1345f42ebba4d93` for universal-small. All five preparation destinations fit. The body uses the full width. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `8b23c9e8d93d8e327071f6f2c2616fd118aea4b0a0c91dcbd9acd436ce33481c` for universal-small. All five preparation links fit above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
