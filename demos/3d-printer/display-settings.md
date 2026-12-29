# Display — screen design history

**Source:** [display-settings.yaml](display-settings.yaml) · ID `display-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9fde9c0142d5d3348496b2d1d11ca4451c4f63812bc7355f1f8b2aa265a1a3ed` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Device settings for brightness, screen timeout and sound.

- Root kind: `container`.
- Component/node kinds in current source: `container` (55), `text` (41), `set_setting` (24), `navigate` (19), `button` (12), `set_state` (12), `switch` (12), `menu_link` (7), `back` (6), `number_input` (6), `slider` (6), `icon` (5), `divider` (1).
- Current visible labels from authored roots (sample, not a render): `sun`, `Display`, `Device settings`, `Settings storage unavailable. Changes last until restart.`, `Brightness`, `Screen timeout (seconds, 0 = never)`, `Screen timeout seconds, zero means never`, `Screen stays on`, `Reduced motion`, `Sound`, `Printer controls`, `Back`, `Home`, `Demo printer`, `Single extruder`, `Status`.
- Addressable binding references (sample): `range_brightness`, `(screen.preview_brightness ?? false) ? screen.range_brightness : (settings.display.brightness ?? 80)`, `unit(((screen.preview_brightness ?? false) ? screen.range_brightness : (settings.display.brightness ?? 80)),"%",0)`, `settings.display.timeout_s ?? 0`, `settings.display.reduced_motion ?? false`, `settings.sound.enabled ?? true`.
- Current variant roots: 5 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 20, "max_width": 799}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 359}`.

Authored navigation examples:
- Printer status > [Settings] Printer settings > [Display] Display

Outgoing authored navigation targets (sample): `settings.yaml`, `home.yaml`, `paused.yaml`, `printing.yaml`, `files.yaml`, `prepare.yaml`, `tune.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+483/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+174/−55).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+6/−51).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+37/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+159/−74).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: M demos/3d-printer/display-settings.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.safe_load(open('demos/3d-printer/display-settings.yaml'))
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; sed -i "112s/.*/ heading = 'Networks' if title == 'Wi-Fi networks' else heading if compact or brief_title else 'Panel · ' + title/" examples/shared-screens/author.py; grep -n "Reduced" -B3 -A12 demos/3d-printer/display-settings.yaml | head -24; cd /media/arthur/tmp/smoothie-control-shift-fixes; for i in $(seq 15); do grep -q exit walk43.state && break; sleep 10; done; ls v43/*.json | wc -l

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

Catalogue case 4. These are real device preferences inside the printer demo. The 800×480 view already has a good contrasting 80% readout but hides both switches behind scroll while reserving a Printer controls strip. On the round panel Sound is partially visible at the scroll edge. At 256×144 the brightness track is much shorter than the slider's 120 px minimum; at 640×172 the timeout summary sits under the brightness side rather than its field. Proposal 1: banner · accept | display_card_note | Replace the note with a nonclosable warning banner, visible only when settings.available is explicitly false: Changes last until restart. Use small size without icon on short panels; keep it inside the round safe region and retain editing. | Makes loss of persistence visible without falsely disabling temporary settings. Proposal 2: panel · accept | brightness | At 800×480 put brightness and timeout in one plain column and the two switches in another; remove the orphan Printer controls strip. At 640×172 group brightness/readout and timeout/summary across the width with switches below. Reserve about one quarter of each brightness row for its centered readout and retain at least 120 px of slider space; stack when that fails at 256. | Shows more preferences together and protects useful drag resolution. Proposal 3: scroll_area · accept | sound_enabled | Use one labeled continuous preferences viewport on constrained roots, with Back/Home outside and complete row reveal. Keep Sound and Reduced motion labels and tracks on their respective shared hit rows. | Avoids a switch stranded under the footer. Proposal 4: label · accept | timeout_summary | Pair the number input with a foreground Timeout (s) · 0 = never label and an adjacent applied summary. Format nonzero durations with zero-padded subordinate seconds; keep the 0–3600, step-15 editor and separate applied setting from any uncommitted draft. | Prevents confusing an always-on display with an immediate shutoff. Checks/uncertainties: Size the brightness row using the slider's actual 40/56 px height and 120 px horizontal minimum, plus readout, gap and padding. Stack the timeout group at 256×144 rather than squeezing it. | Retain bind range_brightness, controlled preview expression, change setting preview_brightness true, and commit writing display.brightness before clearing preview. Check 5–100 in steps of 5, release, each detent, cancellation, delayed acknowledgement and denied writes. | Keep screen_timeout exact entry at 0–3600 seconds by 15. Check 0, 15, 60, 75 and 3600, subordinate second padding, invalid edits and the distinction between applied summary and draft. | Exercise both original switch rows through label and thumb, encoder, keyboard, joystick and buttons. Confirm reduced motion and sound affect only their own settings. | For settings.available false retain temporary editing; for missing availability do not report a successful save. Verify the banner's three-line limit and short-panel wrapping. | Check both Back paths, Home, retained focus and scroll after resize, theme contrast, and no machine request or controller recovery marker. | The warning, lower controls and setting rejection states are not shown. The supplied slider template has no cancel event, so cancelled-preview reconciliation depends on runtime support. The 80% fallback is authored, not evidence of a stored value.

### Historical comparison or proposal — research-screen-comparisons.html #comparison-35
Source: [research-screen-comparisons.html](../../docs/demo/research-screen-comparisons.html#comparison-35). Historic evidence; reconcile actual current revision before acting.

Display: The shared Display route has a short-round layout that reserves more room for scrolling settings and keeps the timeout field compact. Earlier workflow shown on Display . Session transcript line 169666. Shared display settings reserve more room for their scrollable controls on small round panels. Before route demos/3d-printer/display-settings.yaml · source SHA-256 0fe9d5b48c2026a42f3ecf27b4a9c5fcb388ece6fdb528ab5bf084afd3f4182b After route examples/shared-screens/device-v1/responsive/display-settings.yaml · source SHA-256 5b17e3de21aa3d76fb1b130ff0d5b01e3d624f2b13027859a8a910e9a1c81a5f

### Historical comparison or proposal — panel-changes.html #ranked-11
Source: [panel-changes.html](../../docs/panel-changes.html#ranked-11). Historic evidence; reconcile actual current revision before acting.

Display: Preview brightness on the track. Release to save.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Printer demo · Display: Preview brightness on the track. Release to save.

### Existing Markdown review (recorded at earlier revision) — display-settings.md
Source: [display-settings.md](../../docs/research/screen-reviews/demo/display-settings.md). Historic evidence; reconcile actual current revision before acting.

# Printer demo — Display settings Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/display-settings.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `61bfdc2a387b6450ba0d2bebec8db3d7bf8ac342a6ac7b396bde2af4132c0d26`. The Timeout label is clipped in the side-by-side layout. Both displayed numbers sit at the upper-left edge of their fields. Verify long labels and alignment in other two-column editor rows. This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending. ## Initial 256×144 native software frame The Timeout caption still truncates, and the two fields barely fit side by side. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `69ac10f60acea46e09c027b82c8cb3d1422b08bc00e870cf858e87d3b7a877fa`. The [small-panel text repair](small-panel-text-fit.md) records the current native captures and outstanding checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
