# Move axis — screen design history

**Source:** [demo-move-axis.yaml](demo-move-axis.yaml) · ID `demo-move-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `03c0b57dc25f8fc921ea4d5756a7fe9f2dbf17b5744181d8f8847eaad93f58d7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer screen for moving one axis (given as a parameter) in exact steps. No machine commands are sent.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (288), `button` (261), `container` (89), `navigate` (82), `text` (46), `menu_link` (28), `number_input` (27), `icon` (24), `back` (9), `scroll_area` (9), `stack` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `axis x`, `axis y`, `arrows vertical`, `Move axis`, `DEMO · No machine commands`, `Axis movement`, `Precise move`, `Back to jog`, `Absolute move`, `Exact X`, `Exact Y`, `Exact Z`, `X position`, `0.1 mm`, `−0.1 mm`, `+0.1 mm`.
- Addressable binding references (sample): `(parameters.axis == "x") ? ("Move X") : (parameters.axis == "y") ? ("Move Y") : ("Move Z")`, `(session.x ?? 0)`, `(session.y ?? 0)`, `(session.z ?? 0)`.
- Current variant roots: 8 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Prepare] Prepare > [Move axes] Move axes > [Move X] Move axis

Outgoing authored navigation targets (sample): `absolute-move.yaml`, `demo-move-axis.yaml`, `move.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [demo-move-axis.md](demo-move-axis.md), [move.md](move.md).

Shared body for 3 explicit aliases: [demos/3d-printer/move-x.yaml](move-x.md), [demos/3d-printer/move-y.yaml](move-y.md), [demos/3d-printer/move-z.yaml](move-z.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+853/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2104/−302).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+282/−24).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+222/−35).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: M demos/3d-printer/demo-move-axis.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: demos/3d-printer/demo-move-axis.yaml
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 220741 demos/3d-printer/demo-move-axis.yaml
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 220909 demos/3d-printer/demo-move-axis.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 3. At 800×480 the two visible step pairs are large while 10 mm and simulated homing are below the viewport; the separate Precise move/Absolute move strip is itself visibly cut. The round view gets all three pairs into the body, but the last borders the scroll cue. At 256×144 and 640×172 the mode controls are barely visible. This is a local position editor, not an application of axis_jog_steps or z_control: those contain machine_request actions. Proposal 1: stat · revise | binding-b575f4cb13f8ef72 | Use three mutually exclusive, centered stats on roomy roots with literal X/Y/Z captions, unit mm, decimals 2 and bindings.value to the corresponding validated session key. Retain compact foreground text with explicit units on short roots. Confirm the demo's zero initialization before changing missing-value behavior. | Stat captions and units are decode-time literals, and a numeric stat cannot represent an unavailable position. Taller stats on short roots would further reduce access to steps. Proposal 2: panel · accept | standard-21 | Make each minus/plus pair equal growth with usable minimums and small gaps. At 800×480 reduce inner padding and place Simulate home and mode/navigation links in a neighboring column. At 640×172 use three distance columns with minus/plus rows; at 256×144 reserve a complete pair and a fixed mode/exit region. Keep existing sign extensions and distinguish Simulate home X from Home navigation. | Shows more complete steps without shrinking their hit regions. Proposal 3: scroll_area · accept | compact-17 | Use a single vertical jog viewport with small gap, full-height pairs and a visible overflow cue. Keep Back, Exact/Jog and Map reachable outside or in a measured side rail rather than a second clipped viewport. | Makes later distances and simulated homing discoverable on short panels. Proposal 4: segmented_control · revise | standard-17 | Keep the three original navigation buttons and their per-axis enabled_when conditions, aligned in a row with equal growth. Give the current axis a distinct non-color selected cue. Preserve exact-entry-only visibility, replace navigation, axis arguments and return_path=history. | Segmented_control has static item enabled flags, so it cannot directly reproduce the current dynamically disabled axis. Its selected highlight is separate from the route's actual state. Proposal 5: label · revise | standard-42 | Use persistent Target X/Y/Z (mm) labels and retain direct change semantics and all min/max clamps. Explain the simulated limit locally when reached. Only disable a no-op at an exact endpoint if that interaction change is separately approved; do not silently replace partial moves with refusal. | Disabling every partial step changes the authored clamped simulation behavior. The exact input already commits directly to session on change; it has no separate Apply phase. Checks/uncertainties: Check all twelve direct parameter combinations and six move-x/y/z aliases, including switching modes after steps entry. | Test ±0.1, ±1 and ±10 near zero and 220/250, and exact edit cancellation. Preserve signed accessible labels and step icons. | Check simulated homing changes only its axis, status and last_reference. Map pushes history; menu Back replaces move.yaml; no controller requests. | Traverse offscreen controls by touch, wheel, directional controls, encoder and two buttons without moving the shell. | Exact mode, alias resolution, initialization and preservation of in-progress edits across replacement navigation are not demonstrated.

### Historical comparison or proposal — component-adoption-gallery.html #printer-axis-modes
Source: [component-adoption-gallery.html](../../docs/component-adoption-gallery.html#printer-axis-modes). Historic evidence; reconcile actual current revision before acting.

Switch between jog and precise movement: Both movement buttons fit above the axis reading. The 10 mm steps are now visible without scrolling. Back and Home stay fixed. Both mode controls fit at 44 pixels. The later edit affects only the separate variant for panels up to 200 pixels high. See baseline-replay.jsonl and compact-axis.json.

### Historical comparison or proposal — component-adoption-gallery.html #printer-axis-compact
Source: [component-adoption-gallery.html](../../docs/component-adoption-gallery.html#printer-axis-compact). Historic evidence; reconcile actual current revision before acting.

Choose a jog increment on a short panel: The X reading shares a row with Exact and Map. Both 0.1 mm jog directions fit above the fixed exits. Simulated touch and button activation switched modes, returned and requested the absolute movement screen on all 12 routes at two short display sizes. See compact-axis.json.

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-31
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-31). Historic evidence; reconcile actual current revision before acting.

Caller demos/3d-printer/move-x.yaml: Move axis: The simulated X jog groups six immediate signed steps in two rows and keeps numeric entry or return to jogging in the footer. Session transcript line 5037. Compact printer-demo jog screens show the six steps in two rows, grouped by direction. Before route demos/3d-printer/move-x.yaml · source SHA-256 9f39a6fb4a3ae3e4bebac421451f263fdd58c858938005fd8f7eab61208e3fd5 After route demos/3d-printer/move-x.yaml · source SHA-256 4247844f3c0e94be34a3d0e9abd1c8c666f1504d99175c92c6e4af5bbce6037b Selected rendered-source diff

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-32
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-32). Historic evidence; reconcile actual current revision before acting.

Caller demos/3d-printer/move-x.yaml: Absolute move in the demo: The demo adds an XY work area and a numeric target editor reached on the first activation. The movement and reported position are simulated. Earlier workflow shown on Move axis . Session transcript line 5209. The printer demo's Absolute move screen opens numeric target entry on the first activation. Before route demos/3d-printer/move-x.yaml · source SHA-256 9f39a6fb4a3ae3e4bebac421451f263fdd58c858938005fd8f7eab61208e3fd5 After route demos/3d-printer/absolute-move.yaml · source SHA-256 f2072524b854d3657529b456245f71d95b6bb5531d70c9b85190ca4f02b9b76f

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-37
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-37). Historic evidence; reconcile actual current revision before acting.

Caller demos/3d-printer/move-x.yaml: Precise position in the demo: The demo has a compact exact-entry layout with a visible field. Axis selection leads back to the movement wheel. Earlier workflow shown on Move axis . Session transcript line 96332. The printer demonstration offers direct simulated exact-position entry from its movement wheel, with axis selection and return to the wheel; compact layouts keep the field visible and the wheel hint clear of movement labels. Before route demos/3d-printer/move-x.yaml · source SHA-256 9f39a6fb4a3ae3e4bebac421451f263fdd58c858938005fd8f7eab61208e3fd5 After route demos/3d-printer/demo-move-axis.yaml · source SHA-256 4247844f3c0e94be34a3d0e9abd1c8c666f1504d99175c92c6e4af5bbce6037b

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-37
Source: [operator-screen-comparisons.html](../../docs/demo/operator-screen-comparisons.html#comparison-37). Historic evidence; reconcile actual current revision before acting.

Precise position in the demo: The demo has a compact exact-entry layout with a visible field. Axis selection leads back to the movement wheel. Earlier workflow shown on Move axis . Session transcript line 96332. The printer demonstration offers direct simulated exact-position entry from its movement wheel, with axis selection and return to the wheel; compact layouts keep the field visible and the wheel hint clear of movement labels. Before route demos/3d-printer/move-x.yaml · source SHA-256 9f39a6fb4a3ae3e4bebac421451f263fdd58c858938005fd8f7eab61208e3fd5 After route demos/3d-printer/demo-move-axis.yaml · source SHA-256 4247844f3c0e94be34a3d0e9abd1c8c666f1504d99175c92c6e4af5bbce6037b

### Existing Markdown review (recorded at earlier revision) — demo-move-axis.md
Source: [demo-move-axis.md](../../docs/research/screen-reviews/demo/demo-move-axis.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Demo move axis Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/demo-move-axis.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `cf81fe826fa6e1f2a74846314084841f64ee6af222556db3ffeb253c3532e1ef`. The initial number touches the upper-left border of its field. Simulate home X and Other axes are fully visible. Check text baseline with a signed value and the editor open. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The editor fits, with the value against the top-left border. Its explanatory line is cut at the scroll boundary. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `a4fdd70c72e84076dafe8ef90ed285ce639ac9a770cd284c0f334a1334651ff8`. ## Current jog and precise entry The current demo source and the three Move X, Move Y and Move Z aliases passed nine route and argument cases. The shared engine passed 180 initial frames across twenty presets and 504 directional inputs across seven. Chromium checked all 45 initial renders across the five constrained presets with zero clipped action captions. The source digests match the current demo and aliases. Starting from Move axes, all sixty shared-engine journeys across X, Y and Z and twenty presets advanced the simulated position by 0.1 mm, switched to Precise move, committed 12.5 mm, cancelled a second draft, and showed the committed position back in Jog. Back restored the original menu control and exact focus. The fixture recorded no machine requests or engine diagnostics. Current native paint and physical input remain open.

### Existing Markdown review (recorded at earlier revision) — move-x.md
Source: [move-x.md](../../docs/research/screen-reviews/demo/move-x.md). Historic evidence; reconcile actual current revision before acting.

Caller demos/3d-printer/move-x.yaml: # Printer demo — Move x alias Reviewed the initial 172×640 rectangular frame by opening `demos/3d-printer/move-x.yaml` with the historical Linux headless renderer. `axis=x` selects `demo-move-axis.yaml`. The capture required two source reads with zero read or asset errors. [Capture provenance](compact-scroll-instruction.md). Scene PNG SHA-256: `cf81fe826fa6e1f2a74846314084841f64ee6af222556db3ffeb253c3532e1ef`. The heading and Simulate home action show axis X. The local zero appears against the upper-left field border. The text explicitly says the demo issues no motion or command. Current native build, alternate viewports, input interaction and physical panel evidence remain pending.

### Existing Markdown review (recorded at earlier revision) — move-y.md
Source: [move-y.md](../../docs/research/screen-reviews/demo/move-y.md). Historic evidence; reconcile actual current revision before acting.

Caller demos/3d-printer/move-y.yaml: # Printer demo — Move y alias Reviewed the initial 172×640 rectangular frame by opening `demos/3d-printer/move-y.yaml` with the historical Linux headless renderer. `axis=y` selects `demo-move-axis.yaml`. The capture required two source reads with zero read or asset errors. [Capture provenance](compact-scroll-instruction.md). Scene PNG SHA-256: `36cd5459e7a1102f9b5303d3db4eeb870373f4f5c6f37b9a3bbad6c78e954ba7`. The heading and Simulate home action show axis Y. The local zero appears against the upper-left field border. The text explicitly says the demo issues no motion or command. Current native build, alternate viewports, input interaction and physical panel evidence remain pending.

### Existing Markdown review (recorded at earlier revision) — move-z.md
Source: [move-z.md](../../docs/research/screen-reviews/demo/move-z.md). Historic evidence; reconcile actual current revision before acting.

Caller demos/3d-printer/move-z.yaml: # Printer demo — Move z alias Reviewed the initial 172×640 rectangular frame by opening `demos/3d-printer/move-z.yaml` with the historical Linux headless renderer. `axis=z` selects `demo-move-axis.yaml`. The capture required two source reads with zero read or asset errors. [Capture provenance](compact-scroll-instruction.md). Scene PNG SHA-256: `84c60fa0a0a55da2accee7f247bb9650fc60e049a0e964f433b58bcc053ae1d8`. The heading and Simulate home action show axis Z. The local zero appears against the upper-left field border. The text explicitly says the demo issues no motion or command. Current native build, alternate viewports, input interaction and physical panel evidence remain pending.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
