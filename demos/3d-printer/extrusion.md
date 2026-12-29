# Extrusion settings — screen design history

**Source:** [extrusion.yaml](extrusion.yaml) · ID `extrusion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6c47d60a72384044dd4021491da3b33deb67838e45c8021da14cd9a40b9dde93` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo printer settings for filament load and unload length and speed.

- Root kind: `container`.
- Component/node kinds in current source: `container` (76), `navigate` (68), `text` (57), `button` (40), `menu_link` (28), `number_input` (20), `back` (10), `icon` (9), `divider` (4).
- Current visible labels from authored roots (sample, not a render): `droplet`, `Extrusion settings`, `DEMO · No machine commands`, `Local extrusion length (mm)`, `Extrusion length mm`, `Local feedrate (mm/s)`, `Extrusion feedrate mm per second`, `Load filament`, `Unload filament`, `Material delivery`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 9 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 12, "min_width": 1800, "min_height": 420}`; `{"priority": 15, "min_width": 1800, "min_height": 900}`; `{"priority": 17, "min_width": 3000, "min_height": 1200}`; `{"priority": 20, "max_width": 799}`; `{"priority": 25, "max_width": 319}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 299}`.

Authored navigation examples:
- Printer status > [Settings] Printer settings > [Extrusion settings] Extrusion settings
- Printer status > [Paused] Print paused > [Change filament] Filament > [Extrusion settings] Extrusion settings

Outgoing authored navigation targets (sample): `filament-guide.yaml`, `filament.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (2, not a reachability claim): [filament.md](filament.md), [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+538/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+16/−16).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+323/−123).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+143/−14).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+76/−26).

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

Catalogue case 5. The 800×480 screen spends its initial body on two full-width fields and hides the guide links; Material delivery is unnecessary. The circle shows both fields and Load, with Unload at the scroll boundary. At 256×144 only length 10 is visible, and at 640×172 feedrate's label appears without its value. The inputs have literal defaults but no shown binding or change action. Neither guide receives these values. Proposal 1: fieldset · revise | input-59853c4612d12cd1 | Use a plain small-gap fieldset on roomy roots only, with Local demo values as its literal legend. Preserve both number_input IDs and give each a separate screen-local value initialized once to 10 or 2; change copies its own runtime draft into that value. Keep 0–100 by 1 and 0.1–10 by 0.1. Use existing validation feedback or a bound error only if an invalid state is actually exposed. On compact roots use closely paired labels and inputs without the extra legend. | A fieldset adds a legend and medium padding even in plain mode. Its error_text is only rendered text, and the primitive's working draft should not be confused with another writable draft key. Proposal 2: panel · accept | standard-20 | At 800×480 place the two labeled fields side by side with equal growth and the two guide links in an equal row below; remove Material delivery filler. At 640×172 use two field columns with guides beside or below them and a narrow exit rail. At 256×144 try compact paired labels above two fields; retain stacked editors if measured minimums fail. | Makes both setup quantities visible before choosing a guide. Proposal 3: scroll_area · accept | compact-18 | On round and micro roots keep a single scrollable content area with a trailing affordance, fixed exits and full focus reveal for Unload. Do not shrink or page the guide rows. | Makes the currently clipped second operation accessible. Proposal 4: label · revise | standard-17 | Use foreground Length (mm) and Feedrate (mm/s) labels. Compose a noninteractive trailing edit asset in the field wrapper only if available, reserving cursor and input-hint space. Keep distinct Load guide and Unload guide navigation captions and existing typed push actions. | Label supports a leading icon, not an inline trailing edit affordance inside number_input. A new glyph must be available in the demo package. Checks/uncertainties: Check 0, 1, 100 mm and 0.1, 2.0, 10.0 mm/s, off-step entry, keyboard and adaptive input, cancellation and resize. | From Settings and paused Filament enter both guides with operation=load/unload and return_path=history, then restore values, focus and scroll. | Confirm menu Back replaces filament.yaml, history Back pops and Home replaces home.yaml. No machine requests, persistent settings or invented filament changes. | Check the final link is fully revealed by swipe, wheel, encoder, joystick and buttons on round and micro panels. | The runtime's implicit retention of unbound numeric fields and any downstream consumption of edited values are not established.

### Existing Markdown review (recorded at earlier revision) — extrusion.md
Source: [extrusion.md](../../docs/research/screen-reviews/demo/extrusion.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Extrusion Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/extrusion.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `7ff0141d6701e8230cf9818f29aff74ba725d3bf88abab3e334278b4c71947b5`. Both editable values sit against the upper-left borders. The unit labels have room to wrap and the two filament actions remain readable. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The first field fits while the feedrate caption is clipped. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `0d0ac17b08f81692aaba3789f05b7a9532d835dbed44d117f27d80d7ae734b1d`. ## Current compact and round frames The earlier candidate source SHA-256 is `b331216c640e4da77d3df5a5e2fe0e7af115f4affc1b1493663c070083296699`. Both menu and history initial frames were recaptured at 256 × 144 and 360 × 360; their pixels match the previous captures. At 240 × 240, the shortened labels and widened fields show both values and units, and Chromium reports no numeric input overflow. The local-only demo warning remains visible. Editing, focus through the full list and physical input remain open. | Geometry | PNG SHA-256 | | --- | --- | | 256 × 144 | `0729cb5654b626c62f27c579b511dda290a50784dd23a9108da9a06d00ba878f` | | 240 × 240 round | `7883462a989d0bddd0a407c81e4e0e817d2efc369b1e640ae17f12c416b008cf` | | 360 × 360 round | `5aed19ebe312e4c9877e140f44c48b1f1abf2e4554aedcfc0f358f56311b88db` | The current narrowed-row source SHA-256 is `5ee922de0527431e10117579e4e324f89fd5d8270a6a3a03f9b39be9a11534f9`. A new 240 × 240 Chromium frame shows both values and units (PNG SHA-256 `01155be0789e9a59a3e16eb5556139686852c8bf7c4bf794abc9bf006f3b13b7`); both inputs have 92 px client and scroll widths. Full editing, physical input and other themes remain open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.


### 2026-12-24 R11 · astra-4-4

Partial improvement. Length and Feedrate labels retain units and gain visible contrast. Initial tiny view still shows length only, and round Unload is partly hidden below scroll boundary in both. No trailing decorative edit asset added; actual load/unload arguments and navigation not exercised.

[Exact paired visual evidence](../../docs/research/astra-visual-pilot-2026-12-24.html#astra-4-4). Current authored YAML unchanged. See pair ledger for exact source hashes, context and render receipt.
