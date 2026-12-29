# Wi-Fi networks — screen design history

**Source:** [wifi-networks.yaml](wifi-networks.yaml) · ID `wifi-networks` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a1d8d8053ca7489b2e8cc08bbc80539a320a98572649c5ee64ce1ff6c5507a25` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Scan for Wi-Fi networks and pick one to join.

- Root kind: `container`.
- Component/node kinds in current source: `set_setting` (198), `button` (114), `back` (102), `set_state` (96), `container` (32), `text` (29), `navigate` (13), `menu_link` (7), `empty_state` (6), `icon` (5), `divider` (1).
- Current visible labels from authored roots (sample, not a render): `scan`, `Wi-Fi networks`, `Device settings`, `Rescan`, `Scanning for networks…`, `concat("Scan failed: ", network.scan_error ?? "", ".")`, `No networks found`, `Network`, `Use this network`, `Printer controls`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`, `Paused`.
- Addressable binding references (sample): `concat("Scan failed: ", network.scan_error ?? "", ".")`.
- Current variant roots: 5 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 20, "max_width": 799}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 359}`.

Authored navigation examples:
- Printer status > [Settings] Printer settings > [Wi-Fi] Wi-Fi > [Scan] Wi-Fi networks

Outgoing authored navigation targets (sample): `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`, `settings.yaml`.

Direct incoming source references (1, not a reachability claim): [wifi.md](wifi.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+466/−0).
- 2026-11-20 · `78510d38` · TypeScript core, browser platform, web and desktop updates (+1785/−122).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+935/−257).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+89/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+425/−328).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 29. The 800×480 and round views clearly expose Rescan and an empty state, though the wide Printer controls strip is irrelevant. At 256×144 No networks found is cut, and at 640×172 the retry hint collides with the scroll cue. This is actual device setup, not a simulated list. Sixteen independently bound, potentially sparse SSID slots require dynamic visibility and credential-specific actions; a static listbox or twelve-row data_table cannot preserve them. Proposal 1: empty_state · revise | networks_empty | Retain the final sixteen-slot predicate and distinguish not-yet-observed from successful-empty only with a verified host completion signal. Otherwise use neutral No networks listed while idle and empty. Omit procedural descriptions and duplicate compact subtitles, remove Printer controls and keep the existing single Rescan. Use a small empty_state without icon or description, reducing layout padding on measured micro roots. | The supplied availability predicate distinguishes scanning, errors and sixteen empty SSIDs, but has no explicit successful-scan completion flag. Treating initial absence as a completed scan is unsupported. Proposal 2: alert · accept | networks_error | Use a nonclosable error alert bound to the scan failure under the current no-scanning/error condition. Use small title-less text on compact layouts, wrap the reason and keep Rescan separate. Provide full readable overflow for errors beyond the alert's supported length rather than silently truncating them. | Distinguishes a failed scan from an actual empty scan, with retry remaining discoverable. Proposal 3: label · revise | networks_header / network_slot_0 through network_slot_15 | Keep the original result buttons and their IDs. Format supplied RSSI only; show Signal unknown when absent. Distinguish explicit secure true/false from unknown if the host exposes that distinction. Disable unresolved-security selection and revalidate the current slot before any credential write. Use a separate scanning label and preserve the exact valid-row action ordering. | The security and RSSI default expressions erase missingness. The supplied source does not establish whether these fields can be absent or arrive asynchronously, and label is not an actionable result row. Proposal 4: scroll_area · accept | network_slot_0 through network_slot_15 | Keep Rescan and exits accessible outside one vertical fill results viewport; on short rectangles put Rescan next to the short title where measured width permits. Reflow only visible rows, allow complete multiline SSID and security labels with sufficient row height, and expose full text when three lines cannot distinguish names. No internal button scrolling. | Preserves all 16 choices and their typed actions, unlike the shorter data_table or generic static picker. Checks/uncertainties: Check no results, one, sparse 12 and full 16, duplicate and maximum-length Unicode SSIDs, reorder/shrink during rescan, active scanning and long failure reasons. Ensure no stale slot can be chosen. | Rescan writes network.scan=true once and remains disabled while scanning. No automatic scan from layout or status changes. | For known security, preserve the password only for the same secured network; clear it for a changed or open one, then set wifi.ssid, set session.return_focus to wifi_password or wifi_connect and pop once. Never connect here. | Exercise offscreen selection by touch and every effective physical scheme; confirm Back pops and Home replaces home.yaml. Inspect bound button captions and scroll affordance separately. | Scan-completion semantics, field-presence guarantees, response identity and credential-write failures are unavailable. Only empty fixtures are rendered.

### Historical comparison or proposal — component-adoption-gallery.html #view4
Source: [component-adoption-gallery.html](../../docs/component-adoption-gallery.html#view4). Historic evidence; reconcile actual current revision before acting.

Wi-Fi scan · printer demo: The demo and shared settings use the same scan result conditions.

### Existing Markdown review (recorded at earlier revision) — wifi-networks.md
Source: [wifi-networks.md](../../docs/research/screen-reviews/demo/wifi-networks.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Wifi networks Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/wifi-networks.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `51832c6712dbaca7e58c013b1d1b7d8fd9cbb44b0a176d017d9afe0a19b8bc63`. The empty result and Rescan are readable in the initial frame. A populated scan and long network names need separate capture. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The empty message and Rescan fit in the initial frame. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `fdb853b5f6e367764fc2ec3c819c5279459d8a5fcaec7c10e45663f8d064c849`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
