# Tool — screen design history

**Source:** [tool-detail.yaml](tool-detail.yaml) · ID `machine-v1-motion-tool-detail` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `98987f346c72cd05587f14ed5b8f31c0b35eaa1d209bd7fe46e9a8b400f14b86` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Request a tool change to the chosen tool (parameter) and see which tool is reported.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `text` (44), `container` (41), `machine_request` (32), `set_tool` (32), `navigate` (16), `back` (8), `icon` (8), `alert` (3).
- Current visible labels from authored roots (sample, not a render): `Tool`, `Reported tool`, `No reading`, `Selection may move the machine.`, `Tool change not permitted`, `Request tool 0`, `Request tool 1`, `Request tool 2`, `Request tool 3`, `Work coordinate systems`, `Back`, `Stop`, `Reported: no data`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Lathe: Lathe operating modes > [Prepare] Turning preparation > [Tool selection] Tool selection > [T0 details] Tool

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/coordinate-systems.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tools.md](tools.md).

Shared body for 9 explicit aliases: [cnc/tool-detail.yaml](../../../interface-sets/cnc/tool-detail.md), [laser/tool-detail.yaml](../../../interface-sets/laser/tool-detail.md), [lathe/tool-detail.yaml](../../../interface-sets/lathe/tool-detail.md), [marlin/tool-detail.yaml](../../../interface-sets/marlin/tool-detail.md), [plotter/tool-detail.yaml](../../../interface-sets/plotter/tool-detail.md), [printer/tool-detail.yaml](../../../interface-sets/printer/tool-detail.md), [prusa/tool-detail.yaml](../../../interface-sets/prusa/tool-detail.md), [smoothie-glcd/tool-detail.yaml](../../../interface-sets/smoothie-glcd/tool-detail.md), [universal/tool-detail.yaml](../../../interface-sets/universal/tool-detail.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3427/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+30/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+4/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+300/−364).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-11 · Session input (authorship unverified), Claude c0017e38-2133-4f8c-ba7b-030baebd06db item 945d6216-de18-438a-9294-8371e4e088e6: - 224-operator-tool-selection-integration.test.ts: tool-detail path accepts shared/machine-v1/motion/tool-detail.yaml (loads from shared-screens) — target unchanged from before my work.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 104. The displayed Tool 0 is a requested target, not the reported tool. All four fixtures show No reading and a disabled Request tool 0, but no immediate explanation for that disabled state. At 800×480 the motion warning is much smaller than the request and Work coordinate systems buttons. Round retains a visible warning box; 256×144 and 640×172 use quiet plain text, with particularly small commands on the bar. The title's catch-all Tool 3 is unsafe for malformed direct entry. Proposal 1: alert · revise | n10; locked-tool; n5 | Use a medium nonclosable warning where space allows, compact wrapping foreground text otherwise. Present the actual gate failure separately: missing timestamp, non-Idle, excluded job state, capability unavailable, pending, already reported target or verified denial. Attribute session delivery only to a verified matching request; acceptance is not observed selection. | The existing alert's small message uses caption type; there is no arbitrary body-role prop. Missing current-tool telemetry is not itself a disabling condition in the supplied request predicate. Proposal 2: key_value · accept | n8; n9; n3/n4 title | Use a foreground inline Reported tool pair bound to the valid observed T-number or explicit Stale/No reading. Validate the route parameter against 0–3 and applicable configured tool identity; for unsupported input title the task Tool unavailable rather than falling through to Tool 3. Keep the requested tool in the title and command. | Separates target from observation and avoids false tool identification on malformed entry. Proposal 3: slide_to_confirm · revise | n11–n14 | Keep the named guarded Request tool n as the accessible deliberate final action unless a comparative safety review supports an additional stage. If a slide is trialed, use separate literal target-specific labels, finite timeout, a visible Cancel, equivalent button review for incapable inputs and explicit disarm on detour, invalidation or recovery. Recheck every original predicate and captured controller/tool identity before one typed set_tool request. | The page already displays an explicit target and consequence. A slide would impose an extra input mode, does not guarantee two-button adjustment, retains arming on disable and has no timeout callback. Proposal 4: stack · accept | Request tool 0; Work coordinate systems | Place target, warning and request in a compact stretch column with a gap before the secondary navigation. Use available 800 and bar height to increase warning and command text; preserve the coordinate-system push and fixed exits. | Keeps the actual command distinct from a navigation detour. Checks/uncertainties: Across all nine callers exercise tool strings 0–3, absent/invalid parameters, missing configured targets, remapped tools, known T0, stale, negative or unavailable reports. | Check Idle with positive timestamp and each excluded job state, capability loss, host denial, pending, acknowledged mismatch and uncertain delivery. No request on focus or coordinate-system navigation. | Compare all four sizes, full warning visibility, focus and touch bounds, Back from coordinate systems, resize and changed session/epoch with no automatic replay. | The selected-tool delivery key has no demonstrated target correlation. The historical listbox and textarea proposals do not fit a parameter-specific confirmation: there is no editable tool note or independent list choice here.

### Historical comparison or proposal — component-adoption-gallery.html #view7
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#view7). Historic evidence; reconcile actual current revision before acting.

Select a tool: The movement warning stays above the request. The simulated controller has not granted tool selection.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tool-detail.yaml: 3.49-inch bar, landscape cnc/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tool-detail.yaml: 3.49-inch bar, landscape laser/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tool-detail.yaml: 3.49-inch bar, landscape lathe/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tool-detail.yaml: 3.49-inch bar, landscape marlin/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tool-detail.yaml: 3.49-inch bar, landscape plotter/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tool-detail.yaml: 3.49-inch bar, landscape printer/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tool-detail.yaml: 3.49-inch bar, landscape prusa/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tool-detail.yaml: 3.49-inch bar, landscape smoothie-glcd/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tool-detail.yaml: 3.49-inch bar, landscape universal/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tool-detail.yaml: 2.41-inch cnc/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tool-detail.yaml: 2.41-inch laser/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tool-detail.yaml: 2.41-inch lathe/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tool-detail.yaml: 2.41-inch marlin/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tool-detail.yaml: 2.41-inch plotter/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tool-detail.yaml: 2.41-inch printer/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tool-detail.yaml: 2.41-inch prusa/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tool-detail.yaml: 2.41-inch smoothie-glcd/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tool-detail.yaml: 2.41-inch universal/tool-detail.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tool-detail.yaml: 1.85-inch round cnc/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tool-detail.yaml: 1.85-inch round laser/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tool-detail.yaml: 1.85-inch round lathe/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tool-detail.yaml: 1.85-inch round marlin/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tool-detail.yaml: 1.85-inch round plotter/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tool-detail.yaml: 1.85-inch round printer/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tool-detail.yaml: 1.85-inch round prusa/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tool-detail.yaml: 1.85-inch round smoothie-glcd/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tool-detail.yaml: 1.85-inch round universal/tool-detail.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tool-detail.yaml: 3.49-inch bar, portrait cnc/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tool-detail.yaml: 3.49-inch bar, portrait laser/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tool-detail.yaml: 3.49-inch bar, portrait lathe/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tool-detail.yaml: 3.49-inch bar, portrait marlin/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tool-detail.yaml: 3.49-inch bar, portrait plotter/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tool-detail.yaml: 3.49-inch bar, portrait printer/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tool-detail.yaml: 3.49-inch bar, portrait prusa/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tool-detail.yaml: 3.49-inch bar, portrait smoothie-glcd/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tool-detail.yaml: 3.49-inch bar, portrait universal/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #tool-detail-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#tool-detail-0-2). Historic evidence; reconcile actual current revision before acting.

Pair the reported tool with the request: Work coordinate systems · 166 × 60 → 166 × 144 px Center the reported tool and movement warning above the request on spacious layouts, making the distinction between the requested tool and the unavailable live reading easier to scan. Center navigation icon-label pairs on broad tiles. Give the narrow portrait layout taller, equally sized actions to reclaim its conspicuous empty lower half. On Universal Small round, distribute spare height among actions while retaining the footer clearance. Keep the shortest layouts and unpictured compact variants unchanged because their scrolling and edge clearance are unverified. Preserve disabled requests and both exits. Verify populated tool readings, additional requests, observation refresh, focus reveal and rail continuity with companion frames. Check Universal Large eligibility above 800 × 600 separately from the generator’s 600 × 400 minimum. The largest resolutions remain unpictured and need visual verification.

### Historical comparison or proposal — astra-screen-design.html #tool-detail-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#tool-detail-0-0). Historic evidence; reconcile actual current revision before acting.

Pair the reported tool with the request: Layout changes · justify, text align Center the reported tool and movement warning above the request on spacious layouts, making the distinction between the requested tool and the unavailable live reading easier to scan. Center navigation icon-label pairs on broad tiles. Give the narrow portrait layout taller, equally sized actions to reclaim its conspicuous empty lower half. On Universal Small round, distribute spare height among actions while retaining the footer clearance. Keep the shortest layouts and unpictured compact variants unchanged because their scrolling and edge clearance are unverified. Preserve disabled requests and both exits. Verify populated tool readings, additional requests, observation refresh, focus reveal and rail continuity with companion frames. Check Universal Large eligibility above 800 × 600 separately from the generator’s 600 × 400 minimum. The largest resolutions remain unpictured and need visual verification.

### Historical comparison or proposal — astra-screen-design.html #tool-detail-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#tool-detail-0-1). Historic evidence; reconcile actual current revision before acting.

Pair the reported tool with the request: Layout changes · justify, text align Center the reported tool and movement warning above the request on spacious layouts, making the distinction between the requested tool and the unavailable live reading easier to scan. Center navigation icon-label pairs on broad tiles. Give the narrow portrait layout taller, equally sized actions to reclaim its conspicuous empty lower half. On Universal Small round, distribute spare height among actions while retaining the footer clearance. Keep the shortest layouts and unpictured compact variants unchanged because their scrolling and edge clearance are unverified. Preserve disabled requests and both exits. Verify populated tool readings, additional requests, observation refresh, focus reveal and rail continuity with companion frames. Check Universal Large eligibility above 800 × 600 separately from the generator’s 600 × 400 minimum. The largest resolutions remain unpictured and need visual verification.

### Historical comparison or proposal — screen-layout-trials.html #saved20
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved20). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tool-detail.yaml: Tool selection: The motion consequence was easy to miss. Stronger text keeps it visible beside the reported tool and request.

### Historical comparison or proposal — screen-layout-trials.html #saved20
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved20). Historic evidence; reconcile actual current revision before acting.

Tool selection: The motion consequence was easy to miss. Stronger text keeps it visible beside the reported tool and request.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/cnc/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/tool-detail.yaml: # CNC Tool detail Historical default-theme browser replay of `tool-detail.yaml` with the synthetic profile. The [capture matrix](browser-capture-matrix-2.md) records the 256×144, 360×360 round and 1280×720 evidence. The historical direct canonical visit retained the Tool 3 arguments, so it shows the same warning and disabled request as Tool 3. Verify a fresh entry and a caller with explicitly supplied parameters. Additional themes, native rendering and physical input remain open. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/laser/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/tool-detail.yaml: # Tool detail Source is `examples/interface-sets/laser/tool-detail.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `ea8a433273d5030274167f30f37b3a450cc976c40b9a5da823182ff288242899`). Both precautions, disabled tool 3 request and missing reported tool fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `ad18d892ad0160b94aa60d08cd06954e5e54a371e8bd8476d320fe88f795817e` for laser. The initial viewport is byte-identical to the frame documented in the [marlin tool-3 review](../marlin/tool-3.md). Interaction is tracked separately. Historical compact Laser browser replay JPEG SHA-256 `9fd4143b266d134ce05821fd5e4cf91b5752df0e3a3015034b217792bbb9c013`. Both tool-change warnings and the subdued request fit. The reported tool card begins above the scroll cue. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/lathe/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/tool-detail.yaml: # Tool detail Source is `examples/interface-sets/lathe/tool-detail.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `ef090541e4d744528ea58c14f8dec94c0c336f3876b1e7533e6fa680d651f976`). Both tool-change precautions, the disabled tool 3 request and the missing reported tool fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `aec1568c02493c1e9d52556566b89897c97cd992b10e2ddf54cbecf1ed38dba8`. Both tool warnings and the subdued request fit. Reported tool begins at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `d97fbf9b02938233da1db2f501fcefcf67f934f758218e2013cb73b83a167f8b`. Both tool warnings, the subdued request, reported tool and review destinations fit. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/marlin/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tool-detail.yaml: # Tool detail Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b64a87bb8fa5d42fdacde6fe9ffcc0a277091ff76cb59906b72b5ba6d15a81de`). Parameter 3, both warnings, and the disabled action fit. Lower navigation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/tool-3.md#browser-initial-1280720-desktop). SHA-256 `ad18d892ad0160b94aa60d08cd06954e5e54a371e8bd8476d320fe88f795817e`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `da10f090d6c1b9c8702fc083fa5e6db1ef16067f66ba951bd6df420539e179d2` for marlin. Both tool-change warnings fit above the subdued request. The reported tool card starts above the fixed footer. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/plotter/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/tool-detail.yaml: # Tool detail Historical round browser first frame at 360×360 with the synthetic profile (JPEG `12a1947d2ae50976859b88188528ecceeaace0e9f63715147e8afce125149373`). Parameter 3, both warnings, and the disabled action fit. Lower navigation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/tool-3.md#browser-initial-1280720-desktop). SHA-256 `ad18d892ad0160b94aa60d08cd06954e5e54a371e8bd8476d320fe88f795817e`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `b7edc4d0a62f0ebd9493e7ad873f4a2edfdbb3782fdd1c03588636a846fa4ef6` for plotter. Tool 3 is named in both header and request. The full warnings fit above the request, with further observations below the scroll edge. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/printer/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tool-detail.yaml: # Tool detail Source is `examples/interface-sets/printer/tool-detail.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `0047054c630eaa3b51e35cf20a866aadd000c0a8d4071f97acab929dad34ad22`). Both tool-change warnings, the disabled tool 3 request and the missing reported tool all fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `8a26240cf51558b1860edee825f7a70d6ec2d3a7b24d71f15779fa975ecb5ab2`. Both warnings and the subdued tool request fit. The reported tool card starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `a45891c79df7e7888579caaff381a89f9c055798bc6d85423fb54bb21d621dad`. Both tool warnings, the subdued request and navigation links fit. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/prusa/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tool-detail.yaml: # Tool detail Historical round browser first frame at 360×360 with the synthetic profile (JPEG `25e1b79758440c116ef9a54004701efaf872820f70989e7afcee2df2351a8fd6`). Parameter 3, both warnings, and the disabled action fit. Lower navigation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/tool-3.md#browser-initial-1280720-desktop). SHA-256 `ad18d892ad0160b94aa60d08cd06954e5e54a371e8bd8476d320fe88f795817e`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `98f25e3c73c6454f820c40667cddbd0e3e0a874583573bcc7ec2aba3c228cfed` for prusa. Tool 3 is named in both header and request. The warnings fit above the request and Reported tool begins above the scroll edge. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/smoothie-glcd/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tool-detail.yaml: # Tool detail Historical round browser first frame at 360×360 with the synthetic profile (JPEG `12a1947d2ae50976859b88188528ecceeaace0e9f63715147e8afce125149373`). Parameter 3, both warnings, and the disabled action fit. Lower navigation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/tool-3.md#browser-initial-1280720-desktop). SHA-256 `ad18d892ad0160b94aa60d08cd06954e5e54a371e8bd8476d320fe88f795817e`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `b7edc4d0a62f0ebd9493e7ad873f4a2edfdbb3782fdd1c03588636a846fa4ef6` for smoothie-glcd. Tool 3 is named in both header and request. The full warnings fit above the request, with further observations below the scroll edge. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../../docs/research/screen-reviews/universal/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/tool-detail.yaml: # Tool detail Source is `examples/interface-sets/universal/tool-detail.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `331c842bf9b1d8eeb2a3524a1a45ce8d29a3cfe5398065e4452d7ea0ad0abadc`). Both precautions, the disabled tool 3 request and the missing reported tool fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `83587a9a00a4ef6034a0fe757c5e0590b4d3931f01257c2e8bf2f13cb293e4d0`. Bound Tool 3 matches its direct route in title and request. Historical desktop Universal browser replay JPEG SHA-256 `a45891c79df7e7888579caaff381a89f9c055798bc6d85423fb54bb21d621dad`. Tool warning, reported value placeholder and both related destinations fit. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 98987f346c72cd05587f14ed5b8f31c0b35eaa1d209bd7fe46e9a8b400f14b86. R19-S14-F4: Tool 2 detail, warning, Request disabled.; R19-S14-F5: Read-only inspection verified.. See docs/research/shift-notes.html#ref-R19-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 98987f346c72cd05587f14ed5b8f31c0b35eaa1d209bd7fe46e9a8b400f14b86. R19-S15-F5: Tool 0 detail and disabled request.; R19-S15-F6: Read-only detail verified.; R19-S15-F9: Tool detail.. See docs/research/shift-notes.html#ref-R19-S15, exact trace and actual capture. No production change or physical qualification.
