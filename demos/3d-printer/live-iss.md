# Live: ISS — screen design history

**Source:** [live-iss.yaml](live-iss.yaml) · ID `live-iss` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a4dce82b082ae52e597b126a089c67043d640e2fa0050a0451763914e7fa41de` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Demo of live internet data (position of the International Space Station) on a panel screen; needs Wi-Fi.

- Root kind: `container`.
- Component/node kinds in current source: `text` (67), `rect` (54), `container` (50), `ellipse` (36), `navigate` (31), `button` (24), `canvas` (12), `circle` (12), `icon` (10), `menu_link` (7), `back` (6), `set_setting` (6), `switch` (6), `divider` (1).
- Current visible labels from authored roots (sample, not a render): `satellite`, `Live: ISS`, `Live data`, `wifi`, `Needs internet`, `Needs Wi-Fi.`, `Wi-Fi settings`, `Loading ISS data...`, `Latitude: —`, `Longitude: —`, `People in space: —`, `Position time: —`, `Seconds since the last update`, `Check Wi-Fi`, `Simplified map, not to scale. Data: open-notify.org`, `Printer controls`.
- Addressable binding references (sample): `settings.live.enabled ?? true`, `concat("Latitude: ", (live.iss_lat ?? "missing") == "missing" ? "—" : concat(fmt(live.iss_lat, 2), "°"))`, `concat("Longitude: ", (live.iss_lon ?? "missing") == "missing" ? "—" : concat(fmt(live.iss_lon, 2), "°"))`, `concat("People in space: ", (live.people_in_space ?? "missing") == "missing" ? "—" : fmt(live.people_in_space, 0))`.
- Current variant roots: 5 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 20, "max_width": 799}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 359}`.

Authored navigation examples:
- Printer status > [Settings] Printer settings > [Live data] Live: ISS

Outgoing authored navigation targets (sample): `wifi.yaml`, `settings.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+689/−0).
- 2026-11-20 · `78510d38` · TypeScript core, browser platform, web and desktop updates (+146/−20).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+734/−147).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+6/−59).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+73/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+26/−22).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 15. This demo can display real internet observations, unlike the simulated printer controls. At 800×480 the Wi-Fi settings action is cut at the bottom of an oversized unavailable block; the circle exposes it clearly. At 256×144 the switch and a fragment of Needs internet consume the body. At 640×172 the correction is available but visually merges with its background. No successful ISS data or map is shown. Proposal 1: empty_state · accept | iss_empty_title | For enabled and confirmed internet-unavailable state, replace the repeated title/hint block with a small Needs internet empty_state and Wi-Fi settings action using the existing push to wifi.yaml with return_path=history. Keep the switch available. Distinguish unknown internet state from known absence and switch-off. | Restores a discoverable correction without falsely blaming Wi-Fi. Proposal 2: alert · accept | iss_status_text | For enabled, online and live.status=error, show a nonclosable small alert Could not load ISS data with the existing Check Wi-Fi route as an optional diagnostic action. Keep loading and off states mutually exclusive and never show success readings as current after failure. | Separates service failure from unavailable internet while keeping the operator in control. Proposal 3: key_value · accept | iss_latitude | Present four directly bound pairs for latitude/longitude in degrees with two decimals, people in space as an integer and zero-padded UTC position time. Use inline on wide and short rows, stacked only when needed. Replace missing dashes with No reading. Keep the existing one-second age canvas, show Age unknown for missing/invalid timestamps and distinguish age from observation time. | Makes partial readings and freshness understandable without a duplicate live-value list. Proposal 4: tag · accept | iss_map_caption | Show a small Preview mock tag whenever live.source equals preview-mock, independent of map validity. Retain the simplified/not-to-scale caption and accurate attribution; do not call unknown provenance live. | Prevents fixture coordinates from being mistaken for a live observation. Proposal 5: panel · accept | live_enabled | At 800 use the available area for the switch and corrective action or a facts/map split; remove Printer controls filler. At 640 place the switch alongside the result where measured, with a distinct bordered correction button. At 256 use a compact title and prioritize switch plus correction; keep round content chord-safe. | Makes the recovery choice visible without adding an unnecessary signal widget. Proposal 6: scroll_area · accept | iss_map | Give success facts, age, map and attribution a single vertical reading viewport when they overflow, with fixed exits and no nested gesture area. Keep map hidden unless both coordinates are present and valid. | Preserves detailed data access on small displays without a page switch. Checks/uncertainties: Keep the switch bound to settings.live.enabled and its original live.enabled setting inversion. Do not turn the Wi-Fi correction into a connection attempt or controller recovery screen. | Make off, unknown/checking internet, confirmed offline, online loading, service error and success mutually exclusive. Use the small empty_state's 44 px action and wide default padding only where measured; ensure the error alert's action is readable beneath its message. | Bind independent pairs to live.iss_lat, live.iss_lon, live.people_in_space and live.iss_time. Check negatives, valid zero, ±90/±180, missing fields, midnight UTC and invalid values; keep the map and caption hidden for incomplete coordinates. | Keep observation time independent of the 1 fps age calculation from time.ms and live.updated_ms. Check missing/future timestamps and any verified stale threshold without claiming that repainting fetches data. | Display preview-mock provenance even without a map; attribute a real provider only when its identity is established. Verify the map's simplified/not-to-scale disclosure remains legible. | Exercise continuous physical reading through the last map caption, switch and correction focus, Wi-Fi push/history, Settings menu Back versus history Back and Home on all four geometries. | The actual internet-state vocabulary, source identifiers beyond preview-mock, freshness contract, host availability and visual behavior of successful/error states are not evidenced. A switch shown on does not prove network access.

### Existing Markdown review (recorded at earlier revision) — live-iss.md
Source: [live-iss.md](../../docs/research/screen-reviews/demo/live-iss.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Live iss ## Live data states The current engine reproduced 20 failures across five effective layouts. An older successful update took precedence after Live data was switched off, the map stayed visible when the network went offline, and absent values appeared as zero coordinates and a zero crew count. The demo generator now gives the off setting priority, requires connectivity before showing data, and shows a dash for missing readings. A plotted position requires both coordinates. Valid zero coordinates and a zero crew count still display as zero. The regenerated screen passed 35 synthetic host-state cases at 256×144, 360×360 round, 172×640, 800×480 and 1280×720. The seven cases covered off while online, off while offline, offline with stale data, loading, failure, a partial response and valid zero values. No live service was contacted. The production Chromium host loaded the revised YAML in an isolated local package at 256×144, 360×360 round and 800×480. Clicking Live data showed the off state and hid the connection prompt. Clicking again restored the prompt at every size. External requests were disabled for this replay. Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/live-iss.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `6432a501bf49b62ca11d729b31be23887834cb698ac2b259c1bc50e5260a172b`. Needs internet is legible at rest. The two action rows share a single rounded background and have little visual separation; verify their bounds before changing the shared unavailable treatment. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The data state and both top actions fit partially. The final action is below the boundary. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `cd2c4813ab994acef38881c01d9c2b2e6f3e917ce2344a59d64bb611dadecc98`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
