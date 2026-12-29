# Manual console — screen design history

**Source:** [console.yaml](console.yaml) · ID `machine-v1-connection-console` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5ca2037dd88eb7289ea67c0daa32145ad13aee005203fde42227bdd275b481b0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Type a raw command and send it to the controller, for users who need something no screen offers.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (28), `navigate` (28), `text` (14), `back` (7), `code` (7), `console_command` (7), `machine_request` (7), `set_state` (7), `text_input` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Manual console`, `Console access unknown.`, `Controller command`, `Command to send`, `Send command`, `Reopen console`, `Check firmware in Connection`, `Diagnostics`, `Back`, `Stop`.
- Addressable binding references (sample): `screen.console_text ?? ""`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Manual console] Manual console

Outgoing authored navigation targets (sample): `shared/machine-v1/connection/console.yaml`, `connection.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (10, not a reachability claim): [settings.md](../../../interface-sets/cnc/settings.md), [settings.md](../../../interface-sets/laser/settings.md), [settings.md](../../../interface-sets/lathe/settings.md), [settings.md](../../../interface-sets/marlin/settings.md), [settings.md](../../../interface-sets/plotter/settings.md), [settings.md](../../../interface-sets/printer/settings.md), [settings.md](../../../interface-sets/prusa/settings.md), [settings.md](../../../interface-sets/smoothie-glcd/settings.md), [settings.md](../../../interface-sets/universal/settings.md), [console.md](console.md).

Shared body for 9 explicit aliases: [cnc/console.yaml](../../../interface-sets/cnc/console.md), [laser/console.yaml](../../../interface-sets/laser/console.md), [lathe/console.yaml](../../../interface-sets/lathe/console.md), [marlin/console.yaml](../../../interface-sets/marlin/console.md), [plotter/console.yaml](../../../interface-sets/plotter/console.md), [printer/console.yaml](../../../interface-sets/printer/console.md), [prusa/console.yaml](../../../interface-sets/prusa/console.md), [smoothie-glcd/console.yaml](../../../interface-sets/smoothie-glcd/console.md), [universal/console.yaml](../../../interface-sets/universal/console.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1697/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+38/−110).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+14/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+508/−106).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/connection/console.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 51. The 800×480 view has a large command field and disabled Send beneath Console access not reported. The circle and short rectangles retain Diagnostics and exits, but the 144p input is shallow and the placeholder is its only durable-looking identifier before editing. Review, permission loss and changed-controller states are unseen. Unlike console_log, this screen explicitly supports a reviewed raw line; replacing it with fixed quick commands or a 16-character keyboard would change both task and safety. Proposal 1: label · revise | console_text | Retain the 127-character text_input, its ID, exact change handler and review_line code block. Add a persistent Command label, measured field surface and decorative edit asset only if admitted. Use an input-neutral review state or capability-gated Enter wording. Require verified runtime support to block Send while editing or when the reviewed text differs from the current draft; do not assume a focus event. | The input's change handler copies the runtime draft to screen.console_text, but no editing-state event or exposed dirty flag is demonstrated. A label does not provide an internal trailing asset or activation-time draft consistency. Proposal 2: alert · revise | n6 | Use a small nonclosable warning for the existing context-changed condition and retain Reopen's guarded replace. Require the runtime to invalidate the active draft and reviewed line on session or epoch change. Preserve explicit console capability and nonempty reviewed-text checks plus host authorization, with pending/uncertain protections only through a confirmed request contract. Never infer success from activation. | Alert has no delivery or request-tracking behavior, and the supplied console source shows no correlated pending, denied or uncertain binding. Context-changed handling clears screen.console_text but does not demonstrate clearing an active editor buffer. Proposal 3: scroll_area · accept | review_line | On compact roots arrange editor, review block, Send and secondary links in a single labeled vertical viewport above or beside fixed Back/Home/Stop. Keep the code block's horizontal reading independent; if physical traversal cannot reveal the entire line add a wrapped full-text reading path before Send. | Keeps the full reviewed command and supporting actions reachable without cutting the last characters. Checks/uncertainties: Use machine-disabled fixtures for absent/false/true console capability, empty, edited, cancelled and reviewed lines, including 127 characters, spacing and final characters. | Confirm entry completion and reviewing send nothing. Only explicit Send may produce one exact console_command intent containing the reviewed line; rejected, stale or changed context produces none. | Check session/epoch changes during entry, denial/loss and reopening without replay. Exercise the horizontal code reading path independently of vertical body scrolling. | Check all nine families, Diagnostics and guarded firmware Connection pushes, Back/Stop and physical-only reading/access on all four geometries. | Editor dirty-state exposure, delivery correlation, authorization feedback and clearing of runtime draft buffers are not demonstrated. No console history is available for the historical log proposal.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/console.yaml: 3.49-inch bar, landscape cnc/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/console.yaml: 3.49-inch bar, landscape laser/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/console.yaml: 3.49-inch bar, landscape lathe/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/console.yaml: 3.49-inch bar, landscape marlin/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/console.yaml: 3.49-inch bar, landscape plotter/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/console.yaml: 3.49-inch bar, landscape printer/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/console.yaml: 3.49-inch bar, landscape prusa/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/console.yaml: 3.49-inch bar, landscape smoothie-glcd/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/console.yaml: 3.49-inch bar, landscape universal/console.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/console.yaml: 2.41-inch cnc/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/console.yaml: 2.41-inch laser/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/console.yaml: 2.41-inch lathe/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/console.yaml: 2.41-inch marlin/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/console.yaml: 2.41-inch plotter/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/console.yaml: 2.41-inch printer/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/console.yaml: 2.41-inch prusa/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/console.yaml: 2.41-inch smoothie-glcd/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/console.yaml: 2.41-inch universal/console.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/console.yaml: 1.85-inch round cnc/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/console.yaml: 1.85-inch round laser/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/console.yaml: 1.85-inch round lathe/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/console.yaml: 1.85-inch round marlin/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/console.yaml: 1.85-inch round plotter/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/console.yaml: 1.85-inch round printer/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/console.yaml: 1.85-inch round prusa/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/console.yaml: 1.85-inch round smoothie-glcd/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/console.yaml: 1.85-inch round universal/console.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/console.yaml: 3.49-inch bar, portrait cnc/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/console.yaml: 3.49-inch bar, portrait laser/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/console.yaml: 3.49-inch bar, portrait lathe/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/console.yaml: 3.49-inch bar, portrait marlin/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/console.yaml: 3.49-inch bar, portrait plotter/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/console.yaml: 3.49-inch bar, portrait printer/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/console.yaml: 3.49-inch bar, portrait prusa/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/console.yaml: 3.49-inch bar, portrait smoothie-glcd/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/console.yaml: 3.49-inch bar, portrait universal/console.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #console-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#console-0-2). Historic evidence; reconcile actual current revision before acting.

Make the command field the visual anchor: Send command · 226 × 46 → 226 × 64 px Console access is the first decision. Center its short status above a more prominent command field, then center Diagnostics to match Send. Give narrow portrait and round displays more useful input and action space without moving the fixed Back and Stop controls. Keep the shortest displays inline and preserve the landscape action rail. On Universal Large, center the machine state and arrange progress horizontally so the percentage sits beside its label. The unpictured short and large defaults need render checks, as do populated commands, unavailable states, alarms, round-edge clearance and focus reveal. Persistent input labeling, a pen icon, the missing portrait title symbol and access guidance require changes outside the permitted fields. Check rail continuity with companion destinations and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #console-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#console-0-3). Historic evidence; reconcile actual current revision before acting.

Make the command field the visual anchor: Send command · 166 × 60 → 166 × 104 px Console access is the first decision. Center its short status above a more prominent command field, then center Diagnostics to match Send. Give narrow portrait and round displays more useful input and action space without moving the fixed Back and Stop controls. Keep the shortest displays inline and preserve the landscape action rail. On Universal Large, center the machine state and arrange progress horizontally so the percentage sits beside its label. The unpictured short and large defaults need render checks, as do populated commands, unavailable states, alarms, round-edge clearance and focus reveal. Persistent input labeling, a pen icon, the missing portrait title symbol and access guidance require changes outside the permitted fields. Check rail continuity with companion destinations and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #console-0-4
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#console-0-4). Historic evidence; reconcile actual current revision before acting.

Make the command field the visual anchor: Layout changes · icon stack, text align Console access is the first decision. Center its short status above a more prominent command field, then center Diagnostics to match Send. Give narrow portrait and round displays more useful input and action space without moving the fixed Back and Stop controls. Keep the shortest displays inline and preserve the landscape action rail. On Universal Large, center the machine state and arrange progress horizontally so the percentage sits beside its label. The unpictured short and large defaults need render checks, as do populated commands, unavailable states, alarms, round-edge clearance and focus reveal. Persistent input labeling, a pen icon, the missing portrait title symbol and access guidance require changes outside the permitted fields. Check rail continuity with companion destinations and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved7
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved7). Historic evidence; reconcile actual current revision before acting.

Manual console: Access status blended with the editor. Group the field and actions around a stronger status line. The generic Unknown fallback still lacks a subject.

### Historical comparison or proposal — screen-layout-trials.html #saved7
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved7). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/console.yaml: Manual console: Access status blended with the editor. Group the field and actions around a stronger status line. The generic Unknown fallback still lacks a subject.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/cnc/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/console.yaml: # CNC Console Reviewed the default-theme browser start frame at 256×144, 360×360 round and 1280×720 from the synthetic controller fixture. The compact contact sheet scales the 384×216 harness JPEG to target dimensions. Round and landscape were checked in scaled previews. See the [capture matrix](browser-capture-matrix.md) for the scene hash and reproduction. The disabled command field and send button are visible between the authorization warning and status note. No commands were entered or sent. Round truncates the header and the marker touches the disabled send label. Landscape shows the warning, field, button and status note. Alternate theme, scrolled, focused and native states remain open where applicable. See the [shared cause ledger](../shared-causes.md) for the overflow marker.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/laser/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/console.yaml: # Laser console ## Browser initial 256×144 The caution, empty command field, disabled Send action and host guidance fit. No command was entered. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. ## Browser initial 360×360 round The caution and empty field fit, with the Send action below the scroll boundary. No command was entered. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `24961d5da4a156b045d0b323f188c54f4184fa3331a7c92b6f73ef49b9028756`. Historical 720p browser replay JPEG SHA-256 `088dc392a6e1774d3ff75bfe4ab3798b16c4b362ded89ebfff918aed25814bca` for laser. The initial viewport is byte-identical to the frame documented in the [marlin console review](../marlin/console.md). Interaction is tracked separately.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/lathe/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/console.yaml: # Lathe console ## Browser initial 256×144 The caution, empty command field, disabled Send action and host guidance fit. No command was entered. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. ## Browser initial 360×360 round The caution and empty field fit, with the Send action below the scroll boundary. No command was entered. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `c1db66c9ea7451a4b5d40f058c049aaf1d9ede25f5b08458b97dae84ce2cb21d`. Historical desktop Lathe browser replay JPEG SHA-256 `0d0670447161502531c00615abbc00be0566567cd713cc596a934b5e770d4abd`. The historical console shows its warning, empty field and subdued send action above the footer.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/marlin/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/console.yaml: # Marlin console ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/console.md). SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. Alternate states and interactions need separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/console.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `088dc392a6e1774d3ff75bfe4ab3798b16c4b362ded89ebfff918aed25814bca`. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The header truncates at “Manual…”. The complete authorization advisory and empty command field fit, while Send begins below the fold. See the [shared round title work](../host/round-header-fit.md). No control was activated. JPEG SHA-256 `d9a7b22a36cd7740bcf92509b6c413805887de24e5eb45e86acab002f3a1e5ea`.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/plotter/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/console.yaml: # Plotter console ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/console.md). SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. Alternate states and interactions need separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/console.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `088dc392a6e1774d3ff75bfe4ab3798b16c4b362ded89ebfff918aed25814bca`. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../marlin/console.md#historical-round-browser-overview). No control was activated. JPEG SHA-256 `d9a7b22a36cd7740bcf92509b6c413805887de24e5eb45e86acab002f3a1e5ea`.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/printer/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/console.yaml: # Printer console ## Browser initial 256×144 Warning, inactive send control and empty field fit. Focus cue is visible. No command was entered or sent. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `ae9376b35acb2fc862e5bdb3e6fa1839b17e370f599b7c3812f9eb5344c7b517`. ## Browser initial 1280×720 desktop The empty field, disabled Send action and guidance fit. No command was entered. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `b0277c1cb2d939c2da98915273f880b638a0c607c68b463d26c03609fae1ff0f`. ## Browser initial 360×360 round The two-line heading still ends with an ellipsis after “Manual command”. The warning and empty command field fit. Send is below the scroll boundary. No command was entered. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `30dd20b27ea0253aa22a47747ad13843c255a04773b6ef6e0fb5dd64f6c1b73b`.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/prusa/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/console.yaml: # Prusa console ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/console.md). SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. Alternate states and interactions need separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../smoothie-glcd/console.md#historical-desktop-browser-overview). No control was activated. JPEG SHA-256 `088dc392a6e1774d3ff75bfe4ab3798b16c4b362ded89ebfff918aed25814bca`. ### Historical Prusa round initial view 360×360 browser viewport. The title truncates. The command safety advisory and empty input fit. Further actions start below the scroll boundary. Exact JPEG SHA-256 `e537aa5b078115f1a740db8215b4f313a1198ae915f8aa3b5aad3b014cfd7954` for prusa. No control was activated.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/smoothie-glcd/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/console.yaml: # Smoothie Glcd console ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/console.md). SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. Alternate states and interactions need separate evidence. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic fixture. Both advisories are visible in this full-width variant. The command field is empty and Send is dim. No control was activated. JPEG SHA-256 `088dc392a6e1774d3ff75bfe4ab3798b16c4b362ded89ebfff918aed25814bca`. ### Historical Smoothieware GLCD round initial view 360×360 browser viewport. The historical title truncates. The safety advisory and command placeholder fit. Exact JPEG SHA-256 `c33e1d865c91b0d06ef1151bb68447452fdc0a419632b9267b72844730a11438` for smoothie-glcd. No control was activated.

### Existing Markdown review (recorded at earlier revision) — console.md
Source: [console.md](../../../../docs/research/screen-reviews/universal/console.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/console.yaml: # Universal console ## Browser initial 256×144 Warning, inactive send control and empty field fit. Focus cue is visible. No command was entered or sent. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `ae9376b35acb2fc862e5bdb3e6fa1839b17e370f599b7c3812f9eb5344c7b517`. ## Browser initial 1280×720 desktop The empty field, disabled Send action and guidance fit. No command was entered. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `b0277c1cb2d939c2da98915273f880b638a0c607c68b463d26c03609fae1ff0f`. ## Browser initial 360×360 round The two-line heading still ends with an ellipsis after “Manual command”. The warning and empty command field fit. Send is below the scroll boundary. No command was entered. [Browser capture context](../inventory/printer-universal-browser.md). JPEG SHA-256 `4760fa8027a75ca1bb6604d487b9b3ce8161c97a7a82f46148724aad46e1d549`.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-26 — R26-S8 actual longbar read-only observation

Actual disabled console view clearly states disabled, verified Send command disabled, Diagnostics and Back/Home visible. No input/sending/activation attempted. Local synthetic telemetry only, not physical qualification. See docs/research/shift-notes-iris-20261224/r26/stories-local-s8/verification.json.
