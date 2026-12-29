# Motion settings — screen design history

**Source:** [motion.yaml](motion.yaml) · ID `motion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4200aab230d0a3a7db07213932a0f882f6c3d1229bea6a8e7c61ba6699377e8d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer settings for maximum feedrate and acceleration.

- Root kind: `container`.
- Component/node kinds in current source: `container` (75), `navigate` (58), `text` (51), `button` (30), `menu_link` (28), `number_input` (20), `back` (10), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `route`, `Motion settings`, `DEMO · No machine commands`, `Maximum feedrate (mm/s)`, `Maximum feedrate mm per second`, `Acceleration (mm/s²)`, `Acceleration mm per second squared`, `Move axes`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`, `Printing`, `Print`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Settings] Printer settings > [Motion settings] Motion settings

Outgoing authored navigation targets (sample): `move.yaml`, `settings.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+525/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+229/−116).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+148/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+64/−25).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 17. The two numeric controls are already legible and contrasting at 800×480, but Move axes is mostly below the first viewport. Both fields and the link fit well on the circle. The 256×144 view exposes only maximum feedrate; the bar exposes only the acceleration caption below it. These fields have literal initial values without shown write actions, so they are not controller configuration. Proposal 1: fieldset · revise | input-619d07add033d0e2 | On roomy roots only, use a plain fieldset with a literal Local demo values legend and small gap if it improves grouping. Preserve the original number_input IDs, 150 and 1000 initial values, ranges and increments. Use separate local committed screen values updated from each runtime input draft on change when needed for restoration. Expose error_text only for an available validation signal. No session, device or machine writes. | The fieldset has nontrivial padding, no validation logic, and a bound empty error string can still occupy layout space. A second draft mechanism must not override the numeric editor's own active draft. Proposal 2: panel · accept | standard-20 | Use equal-growth field columns at 800 and 640 with a clearly separated Move axes link. At 640 consider a right-hand action/exit column if needed for complete fields. Preserve the working 360 stack. At 256 use measured short labels and adjacent columns only if digits and units fit. | Displays the two independent quantities together without shrinking navigation. Proposal 3: label · revise | standard-18 | Use persistent foreground Max feedrate (mm/s) and Acceleration (mm/s²) labels, shortened on micro roots without losing units. Retain Motion in n2 with a separate simulation qualifier. Compose a decorative trailing edit asset only if admitted and measured with the input; preserve editable text and hint clearance. | The label template supports a leading icon, not an edit symbol inside the input. The alternative short root's Demo-only title also needs actual task identification. Proposal 4: scroll_area · accept | compact-17 | Put any overflowing editors and Move axes link in one continuous vertical viewport with fixed exits and complete focus reveal. Preserve field drafts independently on detour. | Recover access to the initially hidden acceleration value and link. Checks/uncertainties: Test feedrate 1/150/300 by 1 and acceleration 100/1000/5000 by 100, decimal/off-step input rejection and cancellation. | Check both fields on 640×172, full-width compact fallback, two-digit and four-digit alignment, superscript glyphs, round chords and translated captions. | Exercise touch, keyboard, rotary, joystick and buttons through Move axes, its history push, resize and return with both valid local edits intact. | Confirm menu Back replaces settings.yaml, history Back pops, Home replaces home.yaml and Move axes does not apply these values. | The implicit local state behavior of unbound number_input nodes and any editing error signal are not supplied. The existing round layout should be retained unless a comparison improves it.

### Historical comparison or proposal — architecture-rework.html #fix31
Source: [architecture-rework.html](../../docs/architecture-rework.html#fix31). Historic evidence; reconcile actual current revision before acting.

Keep movement controls visible: The 160 pixel round demo now puts its simulation notice in the heading. The acceleration field keeps its full height and the empty scroll container is gone. The focus check compares both dimensions with the visible rectangle.

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../docs/research/screen-reviews/demo/motion.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Motion Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/motion.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `c3bef6832cdfd5bba305d4690d2fd188001305a822bc443159d41ddff278f252`. Both editable numeric values touch the upper-left borders. The captions, units and Move axes action are readable. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The first numeric field is partly visible below the labels. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `b102feb1d335bb2615f821064a45999368a735618fcad349bc6ac76baebb3d6a`. ## Small-round numeric clipping found At 240 × 240 round, Chromium shows the 1000 mm/s² acceleration value as “100”. The number input has 68 px of client width while its scroll width is 78 px; the 150 mm/s field also overflows by 1 px in this font and theme. The source at this finding is SHA-256 `11376befdb161ee98832d69a3f9aa607eea028a5efa40e3e30589f4d31da05d4`. The focused geometry regression reproduced the 70 px field. An initial 86 px candidate still clipped the value because the browser reserved additional input space; The revised 94 px fields now show all four digits at 240 × 240: the browser reports 92 px client width and 92 px scroll width, and the painted frame reads 1000. At 160 × 160 both inputs also have no browser text overflow, although the second starts below the scroll edge. A button-focus Chromium replay at 160 × 160 scrolled the acceleration field into view and painted all four digits (PNG SHA-256 `9e0b2206a006905dea7cc0ff087a278bc690d795a8f6a438c3e6fd414adca00c`); both input scroll widths equal their 92 px client widths. The subsequent engine regression found 1.25 px of the focused control clipped at the 160-pixel round edge, despite the digits being visible; the row is being narrowed and must be retested. Other themes and physical acceptance remain open. The 240-pixel corrected PNG SHA-256 is `e69e29c46eb500aca64caf4dd24627940a8035abf047b2a04d739f9c68df1a9d`. The earlier candidate source SHA-256 is `48b315c81eafe03ebf34489c0b2c07e3c0d1cfb31e44dd96227ed4b61f97d91c`. Fresh Chromium captures at 256 × 144 and 360 × 360 match the prior pixels for both menu and history return variants. The 240-pixel corrected frame and the 160-pixel initial frame have SHA-256 `e69e29c46eb500aca64caf4dd24627940a8035abf047b2a04d739f9c68df1a9d` and `5024d28b3586762d8d60ab1a5d83e6a2ee89199a36fd429de67df773a9a950a9`, respectively. The subsequent narrowed row fixes the focused-edge clipping: the current source SHA-256 is `cae39499f0776e83ff0663a3cb955c67c3703c6be8476a456784b8ad915ede3f`. The 160 × 160 Chromium focus frame shows the full acceleration value and unit (PNG SHA-256 `c6b5504d3aacfbeb1b3de6464e7f8b5445e70281f1b622894d85fa41092a2802`). The focused geometry regression passed with 49 cases and 861 assertions; other themes and physical input remain unverified. After that check, the source changed again: the compact acceleration field now uses the shorter accessible label “Accel mm/s²” with its expanded description. The earlier capture and test result remain evidence for the earlier source only. The geometry tests now accept the updated label and must pass against the current source before this check can be considered current.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.


### 2026-12-24 R11 · astra-16-3

Partial improvement. Motion title and Max feedrate/Acceleration units are shorter and more legible; original values and round Move axes remain. Standard/tiny scroll limits remain. No trailing edit asset added; localized text, extra roots, interactions remain untested.

[Exact paired visual evidence](../../docs/research/astra-visual-pilot-2026-12-24.html#astra-16-3). Current authored YAML unchanged. See pair ledger for exact source hashes, context and render receipt.

## 2026-12-27 · [Round Motion comparisons](../../docs/architecture-rework.html#fix41)

160–299 px round variant · Motion demo · 42 px unit labels · 84 × 36 px inputs · unchanged Back and Home actions
