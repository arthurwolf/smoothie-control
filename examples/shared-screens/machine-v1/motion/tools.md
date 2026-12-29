# Tool selection — screen design history

**Source:** [tools.yaml](tools.yaml) · ID `machine-v1-motion-tools` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `82b0f885e03d5f641b9af899780ea096a63902fd4119a8c486a5569f3669f3e5` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose the active tool (T0 to T3) and see which one is reported.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `container` (49), `navigate` (40), `text` (33), `back` (8), `machine_request` (8), `set_tool` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Tool selection`, `Current tool unavailable`, `Tool selection unavailable`, `Tool`, `Select tool $index`, `T0 details`, `Tool 0 details`, `T1 details`, `Tool 1 details`, `T2 details`, `Tool 2 details`, `T3 details`, `Tool 3 details`, `Back`, `Stop`, `Tools`.
- Addressable binding references (sample): `$item.label`, `session.tool_selection_delivery == "uncertain" ? "Not confirmed" : "Check the reported tool."`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Lathe: Lathe operating modes > [Prepare] Turning preparation > [Tool selection] Tool selection
- CNC: CNC operating modes > [Files] Files > [Review] Review job > [Tool selection] Tool selection
- CNC: CNC operating modes > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates > [Tool selection] Tool selection

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/tool-detail.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (17, not a reachability claim): [job-review.md](../../../interface-sets/cnc/job-review.md), [prepare.md](../../../interface-sets/cnc/prepare.md), [stock.md](../../../interface-sets/cnc/stock.md), [prepare.md](../../../interface-sets/laser/prepare.md), [prepare.md](../../../interface-sets/lathe/prepare.md), [turning-preflight.md](../../../interface-sets/lathe/turning-preflight.md), [turning.md](../../../interface-sets/lathe/turning.md), [pen.md](../../../interface-sets/plotter/pen.md), [prepare.md](../../../interface-sets/plotter/prepare.md), [job-review.md](../../../interface-sets/universal/job-review.md), [pen.md](../../../interface-sets/universal/pen.md), [prepare.md](../../../interface-sets/universal/prepare.md), [stock.md](../../../interface-sets/universal/stock.md), [turning-preflight.md](../../../interface-sets/universal/turning-preflight.md), [turning.md](../../../interface-sets/universal/turning.md), [prepare.md](../common/prepare.md), [machine-settings.md](../machine-settings.md).

Shared body for 9 explicit aliases: [cnc/tools.yaml](../../../interface-sets/cnc/tools.md), [laser/tools.yaml](../../../interface-sets/laser/tools.md), [lathe/tools.yaml](../../../interface-sets/lathe/tools.md), [marlin/tools.yaml](../../../interface-sets/marlin/tools.md), [plotter/tools.yaml](../../../interface-sets/plotter/tools.md), [printer/tools.yaml](../../../interface-sets/printer/tools.md), [prusa/tools.yaml](../../../interface-sets/prusa/tools.md), [smoothie-glcd/tools.yaml](../../../interface-sets/smoothie-glcd/tools.md), [universal/tools.yaml](../../../interface-sets/universal/tools.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4249/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+91/−414).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+210/−1196).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+33/−18).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1187/−1037).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-11 · Session input (authorship unverified), Claude c0017e38-2133-4f8c-ba7b-030baebd06db item 0c192da4-e417-450f-a0fd-75535f94a2e1: .ts:175, native/machine/src/protocol/gcode_serializer.cpp:164-165, content_decode.cpp:126, plus work-offset/coordinate-system generator pages; firmware/main/accounting.hpp:173, composition.cpp:192; tool buttons T0-T3 in examples/shared-screens/machine-v1/motion/tools.yaml (generated); demos/3d-printer/source/author.py:203 `hx_switch` is still a button in the repo. - Prototype for Task 9 (in scratch /media/arthur/tmp/smoothie-control-multihw/root, verified): replace hx_switch body with `return node('switch',id=id,label=label,size='small' if compact or tiny else 'medium',bindings={'value':'settings.%s ?? %s'%(key,
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: const shared_tools = "shared/machine-v1/motion/tools.yaml";
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: "tools.yaml": "shared/machine-v1/motion/tools.yaml",

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 105. All four simulated views show Current tool unavailable and Tool selection unavailable on this controller, top-aligned above large empty areas, particularly on 800×480 and round. They show neither the device repeat nor a verified controller rejection. The source supports up to 16 dynamic tools but creates four static detail links by length alone. Sparse tool numbers can therefore lead to the wrong detail. The immediate repeat request uses $number while suppression compares $item.value; their equivalence must be established. Proposal 1: empty_state · accept | n7; n8; select_tool | When no eligible configured tool entries exist, center one concise configuration-specific state in the remaining body. Distinguish loading/error, ready with no configured tools and verified unsupported selection. Keep any valid reported tool and unresolved prior request visible; do not hide useful detail routes solely because command capability is absent. | Explains the pictured empty body without manufacturing T0–T3 options. Proposal 2: alert · revise | n8; n5; tool_delivery_guidance | Keep one movement warning where selection is possible, a separate concise actual blocker, and wrapping request status. Reserve nonclosable warning/error alerts for uncertainty, failure or genuine denial where space permits. Retain a valid controller report independently; never infer the requested tool from focus. | Persistent pending is an outstanding request rather than an alarm, and simultaneous alerts could leave no usable list at 144px. The session result alone does not identify the requested tool. Proposal 3: stack · revise | select_tool; n12–n15 | Verify the repeat's numeric tool identity contract before pairing actions. Keep the original typed intent only if it matches the configured tool value. Use actual verified membership for T0–T3 links and exact string arguments. Retain other supported request rows without invented detail destinations. Disable ambiguous identities and expose the reason. | The intent and visibility repair is necessary, but membership tests and the relation of $number to actual tool identity are not supplied. Static detail routes cannot safely be extrapolated to T4–T15. Proposal 4: slide_to_confirm · revise | select_tool | Stage one verified tool identity locally, with its reported tool and movement consequence. Use the existing detail review where its mapping is valid or one explicit in-flow confirmation with Cancel. A slide is optional only on verified inputs with finite timeout and separate confirmation activation; invalidate arming on changes and preserve list context. Never dispatch from focus or staging. | One slide per repeat would add excessive focus stops and retain hidden armed state. An accessible confirmation cannot depend solely on an adjustment gesture. Proposal 5: scroll_area · accept | Tool selection populated body | Use a single vertical fill viewport with clear continuation affordance and identity-based focus restoration. Keep report, urgent feedback and Back/Home/Stop visible; let readable row minima determine overflow. | Keeps later devices reachable on 144-high and round panels without pages. Checks/uncertainties: Test all nine consumers, empty versus unsupported-with-tools, 1/4/16 devices, sparse, duplicate and reordered tool values, and removal during review. | Check positive timestamp, Idle, all job exclusions, capability/permission, reported-match suppression and pending. Confirm exactly one authorized typed set_tool for the reviewed tool, no request on Details or Cancel. | Traverse all rows and return from detail on each input and size; check preserved focus, scroll and recovery without replay. | No populated captures, repeat numeric contract or request correlation are supplied. Historical listbox has fixed decode-time items; it cannot directly bind the changing tool collection.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tools.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Tool selection unavailable and current tool unavailable are honest, but the large empty screen gives no route to learn why. recommendation: Show capability/connection context and a link to the relevant diagnostic screen; do not enable selection without capability.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tools.yaml: 3.49-inch bar, landscape cnc/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tools.yaml: 3.49-inch bar, landscape laser/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tools.yaml: 3.49-inch bar, landscape lathe/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tools.yaml: 3.49-inch bar, landscape marlin/tools.yaml 6 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tools.yaml: 3.49-inch bar, landscape plotter/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tools.yaml: 3.49-inch bar, landscape printer/tools.yaml 6 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tools.yaml: 3.49-inch bar, landscape prusa/tools.yaml 6 22.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tools.yaml: 3.49-inch bar, landscape smoothie-glcd/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tools.yaml: 3.49-inch bar, landscape universal/tools.yaml 8 16.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tools.yaml: 2.41-inch cnc/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tools.yaml: 2.41-inch laser/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tools.yaml: 2.41-inch lathe/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tools.yaml: 2.41-inch marlin/tools.yaml 8 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tools.yaml: 2.41-inch plotter/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tools.yaml: 2.41-inch printer/tools.yaml 8 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tools.yaml: 2.41-inch prusa/tools.yaml 8 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tools.yaml: 2.41-inch smoothie-glcd/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tools.yaml: 2.41-inch universal/tools.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tools.yaml: 1.85-inch round cnc/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tools.yaml: 1.85-inch round laser/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tools.yaml: 1.85-inch round lathe/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tools.yaml: 1.85-inch round marlin/tools.yaml 8 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tools.yaml: 1.85-inch round plotter/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tools.yaml: 1.85-inch round printer/tools.yaml 8 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tools.yaml: 1.85-inch round prusa/tools.yaml 8 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tools.yaml: 1.85-inch round smoothie-glcd/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tools.yaml: 1.85-inch round universal/tools.yaml 10 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tools.yaml: 3.49-inch bar, portrait cnc/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tools.yaml: 3.49-inch bar, portrait laser/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tools.yaml: 3.49-inch bar, portrait lathe/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tools.yaml: 3.49-inch bar, portrait marlin/tools.yaml 5 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tools.yaml: 3.49-inch bar, portrait plotter/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tools.yaml: 3.49-inch bar, portrait printer/tools.yaml 5 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tools.yaml: 3.49-inch bar, portrait prusa/tools.yaml 5 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tools.yaml: 3.49-inch bar, portrait smoothie-glcd/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tools.yaml: 3.49-inch bar, portrait universal/tools.yaml 6 10.7 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-38
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-38). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tools.yaml: Tool selection: The tool chooser reports the current tool and keeps request feedback when returning from tool detail. It allows selection to be reviewed before a machine request. Session transcript line 31789. Before route examples/interface-sets/universal/tools.yaml · source SHA-256 96fc41db005bb2aafac942abf62ba805a652c62c39cc25bd9712b79652ffc8d4 After route examples/interface-sets/universal/tools.yaml · source SHA-256 f2b40d7a91814859226dbcc3bbc8d62a979c607aa2cbfb0d5d66f586a99c4f36 Selected rendered-source diff

### Historical comparison or proposal — research-screen-comparisons.html #comparison-26
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-26). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tools.yaml: Tool selection: Small round Tool selection keeps the reported tool, request feedback, Back and Stop visible while the choices scroll. Session transcript line 122303. On small round panels, Tool selection keeps the controller-reported tool and request feedback visible while the tool list scrolls. Back and Stop stay visible when the encoder moves focus to a tool. Before route examples/interface-sets/cnc/tools.yaml · source SHA-256 0fb2cb3d4af47b3f6679d582a1d0c0cbdafeffcd0d081b275eee81d87d774c07 After route examples/interface-sets/cnc/tools.yaml · source SHA-256 f3d9646d12cd0580f9fad7da4dce17a05f379071e72696d235101b97c764919b Selected rendered-source diff

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tools.yaml: smoothie-glcd/tools.yaml blueprint-dark · 172 px 41.01 42.87 +1.857

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tools.yaml: smoothie-glcd/tools.yaml · blueprint-dark · 172 × 640 41.23 40.25 +2.4%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tools.yaml: smoothie-glcd/tools.yaml · blueprint-dark · 172 36.41 35.21 +3.3% 33

### Historical comparison or proposal — astra-screen-design.html #tools-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#tools-0-2). Historic evidence; reconcile actual current revision before acting.

Make the current tool the headline: T0 · 166 × 28 → 166 × 44 px Give the current tool stronger visual emphasis and center the unavailable explanation beneath it. Balance selection and detail controls so a disabled tool does not sit above an oversized details button. Use the extra vertical room on narrow portrait and small square displays for easier selection, while keeping the shortest landscape controls compact and preserving the right action rail. Keep details left-aligned for scanning configured tools. Preserve scrolling, Back and Stop. The compact round and intermediate landscape roots have no pictured presets, so their geometry remains unverified. The narrow portrait title lacks a symbol, which requires a structural edit. Request populated tool, active alarm and companion navigation frames to check device coverage, focus reveal and rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress formatting and observation refresh require separate binding or capability review.

### Historical comparison or proposal — astra-screen-design.html #tools-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#tools-0-0). Historic evidence; reconcile actual current revision before acting.

Make the current tool the headline: Layout changes · max height, text align, text role Give the current tool stronger visual emphasis and center the unavailable explanation beneath it. Balance selection and detail controls so a disabled tool does not sit above an oversized details button. Use the extra vertical room on narrow portrait and small square displays for easier selection, while keeping the shortest landscape controls compact and preserving the right action rail. Keep details left-aligned for scanning configured tools. Preserve scrolling, Back and Stop. The compact round and intermediate landscape roots have no pictured presets, so their geometry remains unverified. The narrow portrait title lacks a symbol, which requires a structural edit. Request populated tool, active alarm and companion navigation frames to check device coverage, focus reveal and rail movement. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Progress formatting and observation refresh require separate binding or capability review.

### Historical comparison or proposal — shift-notes.html #iris-r7-screen-6bf426d358b49342976342ae
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r7-screen-6bf426d358b49342976342ae). Historic evidence; reconcile actual current revision before acting.

cnc · tools.yaml: shared/machine-v1/motion/tools.yaml · synthetic-connected-idle-v1 Observed: Tool selection unavailable and current tool unavailable are honest, but the large empty screen gives no route to learn why. Recommendation: Show capability/connection context and a link to the relevant diagnostic screen; do not enable selection without capability.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/cnc/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tools.yaml: # CNC Tool selection Historical default-theme browser replay of `tools.yaml` with the synthetic profile. The [capture matrix](browser-capture-matrix-2.md) records the 256×144, 360×360 round and 1280×720 evidence. Compact shows four tool detail links and the current tool card starts at the old marker. Round truncates the title and the marker touches Tool 3 details. Landscape shows selection controls beneath the warning. Verify enabled and disabled states without activating machine requests. Additional themes, native rendering and physical input remain open. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/laser/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tools.yaml: # Tools Source is `examples/interface-sets/laser/tools.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `56b3090b7fb96b5f4212038d686e727d639b45cb9d40592170d56d13d966a5d1`). The first three tool detail links fit. The fourth needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Laser browser replay JPEG SHA-256 `16d66f8321e91f49ba5aa5766a7010e14a638393683fc48f192deed0a65d60a8`. All four tool detail destinations fit. Historical desktop Laser browser replay JPEG SHA-256 `b0458699100f1fb89a81a7329620aa1b292044d5008cb9cc54f28e481a271f07`. Four detail routes, current tool status, warning and four selection actions fit. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/lathe/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tools.yaml: # Tools Source is `examples/interface-sets/lathe/tools.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a0e3fb0e600864f381bbce724109c4d98ea54e15ee573b7625b843e10e17bcf1`). Three tool detail links fit. The fourth needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `60f0521e1a6e512a20c3a0e2d636f5c841d5f6a15e316b4c1b309eb9a18039c2`. All four tool detail destinations fit. Historical desktop Lathe browser replay JPEG SHA-256 `94f3a290b340ac274ef39f8ac1cfcc050ac78d4bc7da4653f28732029e3cb027`. Four detail routes and four tool actions fit above the footer. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/marlin/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tools.yaml: # Tool selection Historical round browser first frame at 360×360 with the synthetic profile (JPEG `60c913b1357d55e7e5657bdddbde6d8fc22b90eb87cf3a5303314713b9b5d4ca`). The complete heading and Tools 0–2 detail links fit. Tool 3 begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `15e99424b0f2aacdda0576fa5d35c889d666a86cb96c01e4fa087b8c8f2e35f1` for marlin. All four detail links, the missing current tool reading, warning and four selection rows fit. The scroll cue shows more content. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c0698df9aa3016043f3792696abd31f973d786052d89aa066c761d7b2d26ddaf` for marlin. All four tool detail destinations fit above the scroll cue. Back and Stop remain visible. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/plotter/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tools.yaml: # Tool selection Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3676568af986c6559bad3209b8f870ce7ae5cd02c1d28329547faab5b35b536a`). The complete heading and Tools 0–2 detail links fit. Tool 3 begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2190a32b7dfc00d7e15385ac88b7edb050ae1e9abc229651d81557ffe9ae56d5` for plotter. The tool details, tool-change warning and selection actions fit. Further content follows the initial scroll edge. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `aa3963b13ddb23ceae09f3b3c51146bfbd4ae9a7f5042a21fcbe8f324aba9732` for plotter. All four tool detail destinations fit above the scroll cue. Back and Stop remain visible. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/printer/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tools.yaml: # Tools Source is `examples/interface-sets/printer/tools.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `f97027eff58e8f6a85bac091447587617ba98b81d7be2be74145fbc33d0a751d`). The first three tool detail links fit. The fourth requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `677d73cc560dfdfec32339de9bc4673fac284fa831eb14ab3c0011dcb8138dda`. All four tool destinations fit. Historical desktop Printer browser replay JPEG SHA-256 `9980c643393e270b4dd5974a02eceb41356af383cf282514403b52d506ec36ec`. All four detail links and selection controls fit. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/prusa/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tools.yaml: # Tool selection Historical round browser first frame at 360×360 with the synthetic profile (JPEG `76f6919b9864c0a196d2bd8a51a30611cd220d231a50ef8b6bc010f4b2bcc4f4`). The complete heading and Tools 0–2 detail links fit. Tool 3 begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `21c542e85d13aafb12f8c0991ada86e823651c9be45534403d02054f986b8b40` for prusa. All four detail links, the missing current tool reading, warning and four selection rows fit. The scroll cue shows more content. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `2da3a578fe70cf9d336a970d255b56e7599e4e164c1dbfbf55dc74c032008806` for prusa. All four tool detail destinations fit above the scroll cue. Back and Stop remain visible. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/smoothie-glcd/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tools.yaml: # Tool selection Historical round browser first frame at 360×360 with the synthetic profile (JPEG `6349aad6e662f1f00a1279d213ea0c6bea67388c6f4d7e3287d10dd9dffb7424`). The complete heading and Tools 0–2 detail links fit. Tool 3 begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2190a32b7dfc00d7e15385ac88b7edb050ae1e9abc229651d81557ffe9ae56d5` for smoothie-glcd. The tool details, tool-change warning and selection actions fit. Further content follows the initial scroll edge. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `98b6dd0e7151e39b4d862c78536eb0a923c946b9062328aa5a929ffed9adb8dc` for smoothie-glcd. All four tool detail destinations fit above the scroll cue. Back and Stop remain visible. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tools.md
Source: [tools.md](../../../../docs/research/screen-reviews/universal/tools.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tools.yaml: # Tools Source is `examples/interface-sets/universal/tools.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `320a7ea3979c5df570868092976fc4a201675cc8260ca770ea26a2138a2da82d`). The first three tool detail links fit. The fourth requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `82457da11a55f5e260a0e5713438dad006d5d4948c894643f48466be1a2c91ee`. Four tool links fit; the next card begins just above the footer. Historical desktop Universal browser replay JPEG SHA-256 `896c9537d1561f3a2f14dd29d832d9f705c21d89e0b9783036c5a980fb8be66d`. Four detail links, current tool caveat and four selection buttons fit. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. On short rectangular displays, the current readback and readiness appear above all four choices. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S3 actual operator navigation
Read-only synthetic lathe, long-bar-landscape; staged YAML SHA-256 82b0f885e03d5f641b9af899780ea096a63902fd4119a8c486a5569f3669f3e5. R13-S3-F4: T0–T3 are disabled; details rows remain visible, and unavailable state is stated.. See docs/research/shift-notes.html#ref-R13-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S9 actual operator navigation
Read-only synthetic plotter, esp-round; staged YAML SHA-256 82b0f885e03d5f641b9af899780ea096a63902fd4119a8c486a5569f3669f3e5. R13-S9-F4: Current tool and selection are unavailable; T0–T3 are greyed, and a downward scroll indicator is visible.. See docs/research/shift-notes.html#ref-R13-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 82b0f885e03d5f641b9af899780ea096a63902fd4119a8c486a5569f3669f3e5. R19-S14-F3: Tool selection disabled, details buttons available.; R19-S14-F6: Tool catalogue.. See docs/research/shift-notes.html#ref-R19-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 82b0f885e03d5f641b9af899780ea096a63902fd4119a8c486a5569f3669f3e5. R19-S15-F4: Tool catalogue with direct select disabled.; R19-S15-F10: Tool catalogue.. See docs/research/shift-notes.html#ref-R19-S15, exact trace and actual capture. No production change or physical qualification.
