# Wi-Fi networks — screen design history

**Source:** [wifi-networks.yaml](wifi-networks.yaml) · ID `shared-wifi-networks` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Scan for Wi-Fi networks and pick one to join.

- Root kind: `container`.
- Component/node kinds in current source: `set_setting` (231), `button` (133), `back` (119), `set_state` (112), `container` (22), `text` (21), `empty_state` (7), `navigate` (7).
- Current visible labels from authored roots (sample, not a render): `Networks`, `Panel settings · Wi-Fi networks`, `Rescan`, `Scanning for networks…`, `concat("Scan failed: ", network.scan_error ?? "", ".")`, `No networks found`, `Network`, `Use this network`, `Back`, `Stop`.
- Addressable binding references (sample): `concat("Scan failed: ", network.scan_error ?? "", ".")`.
- Current variant roots: 6 selector records, including: `{"priority": 10, "min_width": 1100, "min_height": 420}`; `{"priority": 20, "max_width": 799}`; `{"priority": 30, "shape": "round"}`; `{"priority": 40, "max_height": 200}`; `{"priority": 45, "shape": "round", "max_height": 359}`; `{"priority": 47, "shape": "rect", "min_width": 480, "max_height": 200}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Wi-Fi] Wi-Fi > [Scan] Wi-Fi networks

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [wifi.md](wifi.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-19 · `5528d2f5` · Add shared SD device-screen library and fix ESP32 startup, storage and debug issues (+3045/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+1219/−791).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1207/−272).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+14/−2).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2083/−397).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-10-19 · Agent report (not independent verification), Codex 01a13e21-90a8-7f21-a6cb-269707901510 item msg_0ee4c4488f2faf4a016ad5ebba58b08191a0ebb3078c368e91: shared/device-v1/responsive/wifi-networks.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type":"error","source":"shared/device-v1/responsive/wifi-networks.yaml","target":"adaptive","path":"shared/device-v1/responsive/wifi-networks.yaml","line":123,"column":11,"code":"unknown_field","message":"Unknown field value_expr"}
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: const networks='shared/device-v1/responsive/wifi-networks.yaml';
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: shared/device-v1/responsive/wifi-networks.yaml 234954 [(10, ['shared_title', 'n4', 'shared_footer']), (20, ['shared_title', 'n4', 'shared_footer']), (30, ['shared_title', 'n4', 'shared_footer']), (40, ['shared_title', 'n4', 'shared_footer']), (45, ['shared_title', 'n4', 'shared_footer']), (47, ['shared_main', 'shared_footer'])]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 03:33 examples/shared-screens/device-v1/responsive/wifi-networks.yaml
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/device-v1/responsive/wifi-networks.yaml would exceed the 262144 byte screen source limit
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: synced examples/shared-screens/device-v1/responsive/wifi-networks.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 526. At 800×480 and 360 round Networks and Rescan are clear, but the centered empty description gives unnecessary advice. The 256×144 empty title is cut by the scroll boundary, while 640×172 fits Try Rescan beneath the message. Only an empty simulated scan is visible. The source supports 16 sparse slots, with a condition and a four-operation selection sequence per slot. Missing RSSI currently becomes 0 dBm and absent security becomes open. wifi_status is not a safe scan-row substitute: it derives a percentage, falls back to machine network data and carries no selection action. Proposal 1: empty_state · revise | networks_empty | Use title-only No scan results for the ambiguous unscanned/empty condition, keeping the complete 16-slot check and excluding scanning/error. Use No networks found only with confirmed completion. Remove advice, reduce micro insets and reserve the named retry action. | There is no demonstrated completed-scan signal; no active scan and empty slots can also mean no result yet. Both historical hints duplicate the explicit Rescan button. Proposal 2: alert · accept | networks_error | Replace the unstyled error line with a small, nonclosable error alert bound to the existing error condition and message; retain Rescan as the single retry. Keep full long error details in readable wrapping content if the alert's text limit is exceeded. | Makes a failed scan distinct from an empty scan without a modal interruption. Proposal 3: label · accept | networks_header | Use a themed foreground label for the scanning state in the result area. Preserve networks_rescan's existing guard and network.scan=true action; on short roots align the named Rescan control with the title where measured fit permits. | Returns height to the first result and distinguishes a running request from a completed scan. Proposal 4: scroll_area · revise | network_slot_0 | Retain the 16 bound primitive buttons in one labeled vertical fill viewport with fixed Rescan and exits. Display missing RSSI and security explicitly and block selection of unresolved security rather than clearing credentials on a default. For verified rows preserve conditional password clear, SSID set, return_focus and Back in order. Wrap complete SSIDs and use a verified reading surface if three lines are insufficient, not an invented destination. | Requiring verified security is appropriate, but it changes the current absent-security fallback and needs a reliable nullable source. A separate full-name route is not supplied. Checks/uncertainties: Check 0, 1, sparse and 16 entries, repeated/Unicode SSIDs, differing security, disappearing records, missing RSSI and rescans during selection. | Confirm network.scan=true once per eligible retry; hide old results during scanning/error. Check unchanged secured credentials preserved, changed or confirmed open cleared, secure focus wifi_password and open focus wifi_connect. Selection must not join. | Traverse slot 15 by swipe, wheel, keyboard, rotary, joystick and buttons. Test resize, focus restoration, full long errors and return across eleven hosts. | Measure compact title/Rescan fit including pins, round chords and bar rail. No pagination or scrollbars inside result buttons. | Scan completion, security nullability, reliable per-access-point identity and network write transaction behavior are not documented in the supplied evidence.

### Historical comparison or proposal — component-adoption-gallery.html #view3
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#view3). Historic evidence; reconcile actual current revision before acting.

Wi-Fi scan · shared settings: An empty scan suggests a retry. A failed scan keeps its own error message.

### Existing Markdown review (recorded at earlier revision) — wifi-networks.md
Source: [wifi-networks.md](../../../../docs/research/screen-reviews/shared/wifi-networks.md). Historic evidence; reconcile actual current revision before acting.

# Shared Wi-Fi networks ## Focus and scan states on short displays The shared and demo lists both used 112 px result rows in their short layout. At 256×144, the last focused row exposed 52 px in the shared list and 54 px in the demo. At 640×172 it exposed 80 px and 82 px. The shared authoring path now sets 48 px rows in the short layout so focus can reveal a complete result. The taller layouts retain their own sizing. The engine replay passed all ten list and geometry combinations across both routes at 256×144, 640×172, 360×360 round, 172×640 and 800×480. It checked the disabled Rescan control while scanning, suppression of stale rows on scan failure, the empty-result message, focus and full reveal of result 16, selection of the exact network, and Back to the launcher. No machine request was issued. A Chromium fixture used the revised production row geometry and Wi-Fi icon with a 32-byte caption, signal strength and security marker. All text remained visible in both lists at 256×144 and 800×480. The remote compiler passed five command-line tests and generated all ten replacement packs for both lists across Adaptive and the four board targets. The ni-build receipt `632f5ceb22974ce6b4c2f9bf0bd79d6e` records exit zero, and the dispatcher reported verified cleanup. Historical initial browser replay of `shared/device-v1/responsive/wifi-networks.yaml` through the CNC mount in the default theme. The [capture matrix](../cnc/browser-capture-matrix-2.md) records the original scene hashes at 256×144, 360×360 round and 1280×720. The seeded network names and strengths are readable where visible. Compact exposes Rescan and the first list card starts below it. At 1280×720 the legacy indicator overlays the next network near the footer. Check empty and scan-error states and keyboard navigation. Additional themes, native captures and physical input remain open. ### Historical Marlin round mount 360×360 engine viewport. Rescan, the first synthetic secured network and its signal rating fit. More rows are below the scroll edge. Exact JPEG SHA-256 `df8007cfa5567ed5c91a8848bac9a22175f3d94d0bda870842a92580f25fdd86` for marlin. No control was activated. ### Historical Plotter round mount 360×360 browser viewport. Rescan and the first secured synthetic network fit. Back remains visible. Exact JPEG SHA-256 `0b3fb815b6d80206e35bbe1e3071e0aa26ad2e65096d9691ea377be3cd301685` for plotter. No control was activated. ### Historical Prusa round initial viewport follow-up 360×360 browser viewport. Rescan, the first secured test network with its signal rating, and Back fit. Exact JPEG SHA-256 `966a62f6e01d385139a19a14624d5cdea25daf89488d1a2fe88b28ac05255282` for prusa. No control was activated. ### Historical Smoothieware GLCD round follow-up 360×360 browser viewport. The secured test network, signal rating, Rescan and Back fit. More network rows continue below the scroll edge. Exact JPEG SHA-256 `16247be17f84232b80e467353f92ef1fee98aac9c851f024e081083706bb8c04` for smoothie-glcd. No control was activated. ### Historical Universal Small round initial viewport Browser replay JPEG SHA-256 `05a9e1f558fa3354b9980b32e3bbf494936699d23e432d741724d4eb274158a7` for universal-small. Rescan, the synthetic secured Workshop WiFi at −48 dBm and Back fit. The scroll cue indicates more rows. No control was activated. ### Historical Universal Large round initial viewport Browser replay JPEG SHA-256 `85f6ed87002d68b23e15c14e78468124d0d3c0ad2f9dfff27dcf9670e611e2f8` for universal-large. Rescan and the secured synthetic Workshop WiFi result fit. Additional results are below the scroll edge. No control was activated. ### Historical compact device viewport Browser replay JPEG SHA-256 `ba3c0792a9c9eec4c04e83439857231b8fc2e9fd269cc13ed73b1ebbe581f42c` for universal-large. The secured-network legend and Rescan fit above the scroll cue. Network results start below the initial viewport. Back stays visible. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `159dfbb9533430731a72ccfb9e504f1f288180d55a48b49d345650bbfe3e5355` for marlin. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `c6249bbf2ac147ad3233e6b6e460d83d8bce2efa886a3aafb0e3da93eed9ee3e` for plotter. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `bbca0dfd18d76dfb1b1151424cf7829a48f081873ccb8a04cdfa1576cd15e531` for prusa. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `23a5a84e0cbc024c9f7e0e22659b67ed445b5909ddce0b7b72cb9d8b7480a699` for smoothie-glcd. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `a6b89f2a5602280ba9fc66738f290055f825054c917

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R18 R18-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S1-F4: Actual scanning state and disabled Rescan.; R18-S1-F5: Completed scan renders Workshop, Guest and Garage; exact six-entry list in readback.; R18-S1-F6: Actual second scanning state.; R18-S1-F7: Second result matches all six.. See docs/research/shift-notes.html#ref-R18-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S2-F4: Scanning busy indicator.; R18-S2-F5: Synthetic names, signal strengths and open/secured flags.. See docs/research/shift-notes.html#ref-R18-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S3 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S3-F4: Scan in progress.; R18-S3-F5: Synthetic list with first secured and open Guest rows.. See docs/research/shift-notes.html#ref-R18-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S6 actual operator navigation
Synthetic read-only browser preview lathe, wide; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S6-F4: Scanning indicator and disabled Rescan.; R18-S6-F5: Invented names, signal values, open or secured labels; six entries in exact readback.. See docs/research/shift-notes.html#ref-R18-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S7 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S7-F4: Scanning indicator and disabled Rescan.; R18-S7-F5: Invented names, signal values, open or secured labels; six entries in exact readback.; R18-S7-F6: Actual viewport scrolled: Cafe Free.. See docs/research/shift-notes.html#ref-R18-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S8 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-portrait; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S8-F4: Scanning indicator and disabled Rescan.; R18-S8-F5: Invented names, signal values, open or secured labels; six entries in exact readback.; R18-S8-F7: Scanning indicator and disabled Rescan.; R18-S8-F8: Invented names, signal values, open or secured labels; six entries in exact readback.; R18-S8-F9: Actual viewport scrolled: Cafe Free.. See docs/research/shift-notes.html#ref-R18-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S9 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S9-F4: Scanning indicator and disabled Rescan.; R18-S9-F5: Invented names, signal values, open or secured labels; six entries in exact readback.. See docs/research/shift-notes.html#ref-R18-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S11 actual operator navigation
Synthetic read-only browser preview plotter, panel-portrait; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S11-F5: Cached invented list appears even though source model remains off and not scanning.. See docs/research/shift-notes.html#ref-R18-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S12 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S12-F4: Scanning indicator and disabled Rescan.; R18-S12-F5: Invented names, signal values, open or secured labels; six entries in exact readback.. See docs/research/shift-notes.html#ref-R18-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S14 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S14-F4: Scanning.; R18-S14-F5: First synthetic network rows.; R18-S14-F6: Scroll exposes next group.; R18-S14-F7: Cafe Free row visible.. See docs/research/shift-notes.html#ref-R18-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S15 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-portrait; staged YAML SHA-256 9c06d7f825948bcc2c75aed6f022a96237115cab57f0a0a1b4159a29079b48ad. R18-S15-F4: First scan.; R18-S15-F5: First list.; R18-S15-F7: Second scan.; R18-S15-F8: Second list.; R18-S15-F9: Scroll to Cafe Free.. See docs/research/shift-notes.html#ref-R18-S15, exact trace and actual capture. No production change or physical qualification.
