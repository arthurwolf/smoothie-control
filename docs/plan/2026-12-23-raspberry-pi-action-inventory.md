# Raspberry Pi machine-action inventory

## 2026-12-28 · Axis observation and background requests

- [x] Inventory · 24 tests · recorded action conditions and timer ownership. Of 3,536 machine request occurrences, 3,496 have a candidate delivery binding. The remaining 37 firmware checks are hidden on Pi (10 mill, 17 printer, 10 laser) and three are one-second status timers (one per family). Static candidates still require runtime verification.
- [x] Browser fixture · B previously showed X and the wrong positions. Verified X, Y, Z, A, B and C with distinct mapped keys, displayed position, machine position, work position, reference and endstop at 800 × 480, 320 × 240, 240 and 360 round and 640 × 144. Suite 226 passed 9 tests with 367 assertions, including missing and stale data.
- [ ] Verify actual configured axis IDs and live status updates on packaged and physical panels.

## 2026-12-28 · Clock and connection checks

- [x] Local Linux host · clock reader and worker · failed, malformed and timed-out synchronization queries leave the zone readable. The three interfaces passed 30 assertions for setting and reading the zone, synchronization feedback and return.
- [x] Rotation guard · a temporary link error, automatic retry, a reported paused job or a selected program prevents a trial. An explicit disconnect with no reported job allows a trial.
- [ ] Repeat packaged tests on a snapshot including the clock evidence file and disconnect guard. Desktop attempt `1af99820587449efb91ce72fc142cddc` exceeded the three-hour admission limit before compilation.

## 2026-12-28 · Display and touch

- [x] Linux host · 196 display and input checks · settings trial, explicit revert, early and expired confirmation, save and reload · local single core
- [x] Existing browser engine · 256 tests across suites 096, 243, 247, 257 and 290 · 5,788 assertions · type check passed · numeric audit passed across 148 sources
- [x] Inventory · 23 tests including physical activation policy and panel consumers for Preview, Revert and Keep
- [ ] Rebuilt browser engine, packaged 180° preview and mirrored Revert on both images, physical panel rotation and touch alignment
- [ ] Lite build `32c546b6d48241f4ac23f12d58e9896a` failed in simulated transfer after marker removal. Repeat packaged test with fresh handshake and binary-safe diagnostics.

## 2026-12-28 · Mill preparation routes

- [x] Stock and workholding and Feed override · focus, touch, destination and Back at eight geometries · 88 assertions · no machine request on entry, navigation or return. Feed unavailable without controller support.
- [x] Repeated inventory · 23 tests · no untraced non-alias destinations · Home reaches 200 mill, 202 printer and 201 laser bodies. Mill navigation with static text now covers 83 layouts including all eight stock layouts.
- [x] Request occurrences across authored layouts · mill 1,165, printer 1,214, laser 1,157 · 3,496 of 3,536 with a delivery text candidate. The feed overview adds 98 conditional request occurrences. Counts include mutually exclusive layouts.
- [ ] Repeat against the rebuilt engine, packaged guest and physical panels. Verify individual override outcomes only after profile and permission qualification.

## 2026-12-28 · Interface activation

- [x] [Native chooser](../proof-matrix/receipts/pi-first-choice-native-20261228.json) · all four choices · rejected automatic activation. [Host policy](../proof-matrix/receipts/pi-first-choice-control-20261228.json) · duplicate, stale and indirect selections rejected. Initial mixed build failed in FavoriteEntry destruction. Rebuilding the Linux and storage objects after the settings header changed passed, executable SHA256 `65e148a7c47d1bedb6122e7926594cb11086f20611af5c3757871a9c5260c720`.
- [ ] Packaged host · navigate to a child screen with an automatic interface write. Verify the previous interface remains selected. Then test deliberate selection and restart.

- [x] Linux engine · `pi_favorites_test` · 320 × 240 with fixture metrics · all three shipped home files reached their family dashboard with a simulated connected session and `system_connection_recovery` offline · malformed, missing-theme and unavailable trials rejected
- [x] Local one-core test executable SHA256 `ff1fa68a1264ca29ac29527fb948e56ee8b994e2de3a0f278c32e3c5877117d8` · remote load 130.8 on 46 processors, second host unavailable, third below storage reserve
- [ ] Linux application · confirm the saved selection survives malformed, unavailable, missing-theme, missing-image and invalid-image destinations and restart
- [ ] Packaged Arm guest · repeat against installed screens and renderer, then check on physical displays

## 2026-12-28 · Control labels, fields and disabled items

- [x] Local one-core · 22 inventory tests · all 3,438 Home machine requests retain an authored label, a label expression or accessibility information · labels never used as action selectors
- [x] Per family · 27 controls without a direct handler matched to separate writes in the same layout by exact draft key · 18 travel fields, six controller fields and one each for hostname, time zone and login · no other unmatched buttons, sliders, toggles, switches or text and number inputs under this static check
- [x] Per family · 27 literal disabled nodes on Home routes · Wi-Fi signal graphics · conditional gates and accessibility reasons counted separately
- [x] Static reading and navigation · 23 inventory tests · 2,208 mill, 2,216 printer and 2,280 laser text candidates include headings and labels. Among static Home layouts with text, 75 mill, 75 printer and 89 laser variants link beyond Back and Stop. Each family has two remaining reading layouts, the non-Pi Ethernet and login fallbacks. The eight stock layouts gained a route in the mill preparation change above.
- [ ] Resolve runtime guards, embedded guidance, hidden actions, untraced entries and dynamic bindings separately. Static links cannot establish availability.

## 2026-12-28 · Linux host operations

- [x] `tools/pi_action_inventory.py` · 16 host rows with source files, lines and digests · 17 inventory tests passed
- [x] Connect and disconnect · firmware and installation identity · status, playback and installation preflight
- [x] Poll order · status, position, temperature, endstops, homing, byte progress, named job time · position query disabled in Pi profile · V2 alarm suppresses homing and byte progress
- [x] Transfer and Select · one setting action each per family · separate host paths for publication and reviewed selection
- [x] Literal Home routes · 3,438 request occurrences · 650 without a mapped delivery text on the same layout (280 jog, 252 work coordinate, 64 query, 24 output, 24 probe cycle, 6 probe Stop)
- [x] Initial telemetry scan · 525 with related text, 125 without · 18 inventory tests · the scan excludes visibility guards and data in non-text widgets
- [x] Extended work offsets · 18 pages, 126 authored layouts · 36 clipped origin messages in the first focused-button run · feedback moved outside scrolling content · 257 tests, 4,624 assertions
- [x] Extended offset retest · 126 touch releases, 126 button activations · 383 tests with 6,514 assertions · `pi-offset-delivery-20261228`
- [x] After offset changes · 3,040 same-layout delivery candidates · 354 related readings only · 44 without either · these counts predate probe Stop feedback
- [x] Probe Stop · 29 shared-engine tests, 126,617 assertions · 800 × 480 · simulated unsent and uncertain results · no Pi machine authority inferred
- [x] After configuration feedback · 3,438 requests · 3,070 delivery text candidates · 330 related readings only · 38 without either
- [x] Static gaps · mill 111, printer 146, laser 111 · 37 firmware identity queries explicitly hidden on Pi (30 Connection, 7 Filament) · automatic identity handled by the Linux worker
- [x] Three axis readbacks · `observe-axis.yaml` on_enter timer every 1,000 ms · Linux request feedback test preserves unsent operator result during automatic status query and refresh, accepts direct manual refresh · local one-core
- [x] Local one-core · 84 native runtime cases · 12 rectangular sizes on probe fitting and plate review · pending, not sent, uncertain and accepted · lost Stop reply leaves Stop enabled with a separate warning · `pi-probe-cycle-review-20261228`
- [x] Static inventory · 20 tests · 17 host operations including conditional firmware preflight · 3,094 of 3,438 requests with delivery text candidates · 344 unmatched including 37 hidden identity queries and 3 status timers
- [x] Local strict C++17 runtime build · warnings as errors, no exceptions, no run-time type information
- [x] Native renderer with fixture metrics · fan 2 result clipped to 82 × 0 on the 320 × 240 mill interface · after grouping stale and delivery messages beside Off, both focused rows retained at least 80 × 16 on 320 × 240, 800 × 480 and round 480 · six lists, 87 runtime cases · `pi-request-results-outputs-20261228`
- [ ] Rebuild the shared WebAssembly engine · submitted with screen compiler · run probe integration and verify packaged display geometry and input
- [x] Static text mapping · 20 inventory tests · 3,398 of 3,438 request occurrences with delivery bindings · mill 1,056 of 1,067, printer 1,196 of 1,214, laser 1,146 of 1,157 · 37 hidden identity queries and 3 status timers remain outside operator feedback
- [x] Local one-core shared engine · 87 native cases · 180 Move Axis, 72 Jog Axis and 28 Filament bindings · repeat input preserved · signed distance −1.25, refusal and out-of-order replies tested with simulated observations
- [x] Six authored fan and switch lists · 24 bindings · two Off requests on separate devices accepted for dispatch, rows reordered, one lost reply and one acknowledgement tracked by device ID
- [ ] Verify on-device visibility, touch targets, grant checks and live outcomes for each profile before enabling the corresponding actions
- [ ] Verify remaining runtime feedback and availability with controller observations · authored bindings alone do not establish delivery
- [x] Image collector · 32 tests plus 8 peer tests · all seven transcripts required · injected Start rejected on each · `pi-collect-transcripts-20261228`
- [x] Historical runs · permissions `040eaeb8c2c14db089cb0e7723189c32` · Stop metadata `bb489c1fd0204ba6b5c988feb69a1dfe` · interruption `6c7caf7a7b68455ca545a8ebc7786119` · 32 serial, 297 network, 118 pseudo-terminal checks

## 2026-12-28 · Machine requests on literal routes from Home

| Interface | Firmware | Request occurrences including size variants | Missing Pi adapter, permission or profile support | Missing portable operation | Unsupported probe channel | Awaiting verification |
|---|---|---:|---:|---:|---:|---:|
| Mill | V1 | 1,067 | 831 | 14 | 8 | 214 |
| Mill | V2 | 1,067 | 911 | 0 | 0 | 156 |
| Printer | V1 | 1,214 | 971 | 14 | 8 | 221 |
| Printer | V2 | 1,214 | 1,051 | 0 | 0 | 163 |
| Laser | V1 | 1,157 | 921 | 14 | 8 | 214 |
| Laser | V2 | 1,157 | 1,001 | 0 | 0 | 156 |

- [x] `python3 -B tools/test_pi_action_inventory.py` · 16 tests
- [x] `python3 -B tools/pi_action_inventory.py` · per-request `profiles` classifications reconciled with all six totals · static candidates only
- [x] V1 file move/delete · 7 occurrences each per interface · V2 probe channel outside wire catalog · `native/machine/src/probe_channel.cpp`
- [x] Mill · no literal Home route to `override-overview.yaml` or its shared destination · 98 occurrences excluded (35 feed, 35 flow, 28 speed)
- [x] Mill · Home → Job → Machining monitor → feed adjustment (7 links) · Job → Tune → feed adjustment or presets (9 links each) · no spindle speed or flow argument from either route
- [ ] Runtime · verify profile guards and permissions at the adjustment, including preset return · custom favorite and gesture entry points
- [ ] Profile-specific visibility, host-generated requests, physical inputs and observed outcomes

## 2026-12-28 · Settings and operator inputs

- [x] Static inventory · 20 unit tests · 80 keys per family · 56 Linux handlers, 12 preference editor fields, 7 input capability overrides, 4 direct setting reads and 1 reduced-motion consumer in the gesture preview. Each setting occurrence includes its permission route and classification. Hardware effects remain unverified.
- [x] Keyboard storage · 32 checks · stale edit, removal, replacement, invalid and nonregular records · SHA256 `355a8a78160d7fe67b93723e69951aafd294e01bf23fedf53bc3c6c00b22dbad`
- [x] Touchscreen storage · 38 sanitizer checks · stale repair and matching replacement refused, supported damaged record repair accepted, newer version preserved · SHA256 `4e1579607ff534d0c4a6fe8ce9c8ca66727ac27a22a0b01dfbe686a9fcf515b5`
- [x] Local one-core fallback · Linux application syntax passed · remote loads 198.19 and 175.78 on 46 processors, secondary hosts unreachable or below disk reserve
- [ ] Packaged keyboard Back · push and replace history, misleading button with a brightness action · no unintended write
- [ ] Packaged and physical input changes · verify saved selections, storage replacement between inspection and save, live device choice and restart

## 2026-12-28 · Controller setup → Scan serial ports

- [x] Local one-core static inventory · all 80 setting keys per family with source references · 13 inventory tests · no runtime inference
- [x] Native policy and syntax · explicit activation, alias deduplication, console exclusion, malformed serial, empty scan, eight-result cap
- [x] `243-controller-choices` · 28 tests, 566 assertions · 8 scan viewports · profile values unchanged by discovery · five connection error labels · `pi-serial-network-errors-20261228`
- [x] One-core Linux worker replay · 138 checks · reserved terminal and missing path reported separately through controller identity
- [x] Controller replacement · USB serial, generation and transport edits clear Pause, Cancel and software Stop · native profile storage test passed
- [x] Local one-core controller form · 29 tests, 764 assertions across eight sizes · detected by-id path and board42 saved only on request · manual /dev/ttyUSB5 and original serial restored after scan retirement · grants off for both writes · `pi-usb-draft-choice-20261228`
- [ ] Packaged Lite and desktop · verify detected choice before Save in `profile-usb-draft.png` · confirm a wrong USB serial prevents connection
- [x] Image collector · 31 tests including refusal of missing scan and missing or unrelated V2 discovery
- [x] Local one-core panel syntax · scan retirement during navigation · 55 emulator metadata checks · shell and Python syntax
- [x] Linux one-core fallback · 72 serial transport checks · address and undefined behavior sanitizers · `pi-serial-feedback-20261228` · kernel console device numbers, manual paths, USB serial length and embedded separators
- [x] Pseudo-terminal · inotify · no open on missing USB identity, open observed on positive control
- [ ] Physical USB · observe DTR during mismatch, replacement between inspection and open, unplug and reconnect
- [ ] Packaged Arm recovery · `pi_recovery_setup_replay.py` · enabled scan button, scripted activation denied, no result and visible refusal
- [ ] Lite serial and printer replay submitted before connection error labels · `operator-pause-wrong-usb` · `profile-usb-candidates.png`, `profile-scan-retired.png` after Back and re-entry, zero-command transcript
- [ ] Current Lite and desktop images · unavailable device, busy port, reserved console and restored connection in setup
- [ ] Physical Pi · serial0 header, USB device paths, hotplug, console exclusion and board reset observation
- Discovery scope · /dev/serial0 and ttyACM, ttyUSB, ttyAMA, ttyS indices 0–63 · first 8 distinct devices · printable USB identifiers up to 128 characters · manual entry or one unambiguous USB result · by-id alias requires matching device number and serial

## 2026-12-28 · Operator storage replacement

- [x] Historical dispatcher `c1a3204bc2b7416d9e41e444c60b874c` · nine passing suites · 17 artifact checksums matched · current test headers differ
- [x] Local one-core · stale edit reproduced with identical bytes in a different directory · settings, favorite removal and gesture timing refused after replacement · edits accepted on original storage · `pi-record-identity-directory-replacement-20261228`
- [x] Local program record · replacement during selection · original pending request preserved · `pi-directory-program-20261228`
- [x] Disposable V2 · storage replaced after pending upload recorded · upload refused before staging · recovery marked invalid
- [x] Controller profile · missing and byte-identical replacements refused · local `pi_profile_store_test`
- [x] Travel · replacement before first save refused · original X and A limits saved and checked · `pi-directory-travel-20261228`
- [ ] Interface selection · Linux syntax passed · simulate storage replacement during an open menu
- [ ] Packaged travel revision · desktop storage build predates travel directory identity changes
- [x] Image collector · 31 tests · each of 11 guest results individually required
- [ ] Both images · execute settings and program records on Arm in the disposable guest · verify matching test binaries
- [ ] Physical Pi · operator storage unavailable during save, selection and upload

## 2026-12-28 · Screen storage and special presses · Local one-core fallback

- [x] Static setting references · 79 / 79 keys per family · 12 inventory tests
- [x] Keyboard and display · 153 checks · F2 and F3 availability, second keyboard, device loss
- [x] Shared engine · 37 tests, 295 assertions · `202-device-gesture-settings-unit` and `299-pi-screen-preferences-integration`
- [x] Linux host · `pi_favorites_test` · long press at 500 ms, inert test, screen change, keyboard loss, defaults
- [ ] Packaged image · Special presses → F2 long → Favorites · restart, test, unplug, reconnect
- [ ] Physical panel · single keyboard with F2 and F3 · repeat timing, hotplug and focus

## 2026-12-28 · Static inventory · Typed gesture routes

| Dispatcher receipt | Matching source digests | Inventory tests passed | Settings → Favorites |
| --- | ---: | ---: | ---: |
| `9913c04c99714b95a2ef12a8c73e52bc` | 2,792 / 2,792 | 11 / 11 | 21 / 21 layouts |

| Home routes | Screen bodies | Machine requests | Setting writes | Gesture actions | Disabled reasons |
| --- | ---: | ---: | ---: | ---: | ---: |
| Mill | 198 | 1,067 | 673 | 11 | 1,204 |
| Printer | 202 | 1,214 | 673 | 11 | 1,351 |
| Laser | 201 | 1,157 | 673 | 11 | 1,294 |

- [x] `home.yaml` → `settings.yaml` → `shared/gestures-v1/favorites.yaml` · 7 layouts per family
- [x] `favorites.*` · 5 panel handlers + 4 shared editor fields
- [x] Keyboard → Add · 21 layouts · `storage.recheck` → busy → result · 7 viewports · local single-core fallback · `pi-screens-menu-20261228`
- [x] Linux host · missing, changed and symlinked screen files · stale Favorites save · `c4454432555546f099bb6e0d27f6f09d`
- [x] Image collector · missing Favorites result and duplicate Arm binary checksum · local single-core fallback · `pi-installation-collect-20261228`
- [ ] Lite image · travel editor timeout during `machine_profile_stop` · `f34da377677f414db1c86629a5b301fd` · repeat with phase diagnostics
- [ ] Packaged image · Favorites → Edit favorites → save → restart → reopen · all three families
- [ ] Physical panel · touch, keyboard, Back, disconnect, interrupted save

## 2026-12-27 · Static inventory · Snapshot only

| Dispatcher receipt | Synthetic tests passed | Recovery screens per family | Blocked setup links per family |
| --- | ---: | ---: | ---: |
| `a51c7db0ea604c269cbfadd963d49db3` | 6 | 2 | 1 |

| Home routes | Screen bodies | Machine requests | Setting writes | Disabled reasons |
| --- | ---: | ---: | ---: | ---: |
| Mill | 196 | 1,067 | 666 | 1,204 |
| Printer | 200 | 1,214 | 666 | 1,351 |
| Laser | 199 | 1,157 | 666 | 1,294 |

- [x] Recheck changed inputs including all three families’ job and run pages, `local-programs.yaml`, the shared connection console, `frame_dump.cpp` and the packaging tools. SHA-256 matches for all 2,782 dispatcher inputs.

### Delivery feedback · static candidates · `f6f4105aa8f840c4998ac87c745d7893`

| Home routes | Request occurrences | Same-layout delivery binding | No matching binding |
| --- | ---: | ---: | ---: |
| Mill | 1,067 | 862 | 205 |
| Printer | 1,214 | 974 | 240 |
| Laser | 1,157 | 952 | 205 |

- [x] Inventory tests · 9 passed · text, labels and empty-state titles scoped to the authored variant
- [x] Historical 650 missing bindings reconciled above · 252 work coordinate, 6 probe Stop and 24 configuration bindings added · 368 remaining before target filtering
- [ ] Check actual visibility and controller outcomes for the 2,788 candidates.
- [x] Trace 11 remaining `gestures.*` keys · `pi_gestures.cpp` and `gesture_editor.cpp`

## Packaged routes on 2026-12-26

Run `python3 -B tools/pi_action_inventory.py` from the project root. Each JSON line identifies a screen, action occurrence or family summary. Follow the `home` and `recovery` paths to the file, then the action’s `location` through the selected variant and event. The scanner follows literal navigation through the same shared library and alias rules used in packaging. It retains the guards for later runtime checks. A path proves a link exists. It does not show that the conditions can all be satisfied together.

| Interface | Screen bodies linked from Home | Machine requests on those bodies | Setting writes on those bodies | Alias files |
| --- | ---: | ---: | ---: | ---: |
| Mill | 195 | 1,067 | 662 | 48 |
| Printer | 199 | 1,214 | 662 | 55 |
| Laser | 198 | 1,157 | 662 | 44 |

These are occurrences per package across all authored layouts. Shared pages count once for each package using them. The disconnected setup entry adds one body and one setting write per package outside Home. None of the three package manifests declares plugins.

The scan took place during edits. The subsequent hash comparison found two changed bodies, `shared/device-v1/responsive/local-programs.yaml` and `shared/machine-v1/probing/review.yaml`. Recheck those guards before relying on the scan for a release. The common request counts below include layouts under conditional guards. See [operation coverage](2026-12-23-raspberry-pi-operation-coverage.md) for controller requirements and host permissions.

| Request from a linked body | Mill | Printer | Laser |
| --- | ---: | ---: | ---: |
| query | 27 | 34 | 27 |
| refresh_status | 129 | 129 | 129 |
| job_list | 29 | 29 | 29 |
| job_select | 14 | 14 | 14 |
| job_start | 8 | 8 | 8 |
| job_pause | 21 | 21 | 21 |
| job_resume | 14 | 14 | 14 |
| job_cancel | 8 | 8 | 8 |
| job_move | 7 | 7 | 7 |
| job_delete | 7 | 7 | 7 |
| stop | 10 | 10 | 10 |
| home | 48 | 48 | 48 |
| jog | 84 | 112 | 84 |
| move_absolute_xy | 8 | 8 | 8 |
| set_work_offset | 321 | 321 | 321 |
| set_tool | 40 | 40 | 40 |
| set_z_offset | 8 | 8 | 0 |
| set_babystep | 0 | 14 | 0 |
| set_output | 248 | 248 | 248 |
| set_override | 21 | 119 | 119 |
| probe_cycle | 8 | 8 | 8 |
| console_command | 7 | 7 | 7 |

All nine shared gesture pages outside these two graphs are defined in `native/core/src/utility_routes.hpp`. They include two brightness setting writes. Verify physical gesture availability separately. The mill adds two more bodies outside both graphs. The Stock and workholding menu collects links to existing tasks. All 98 untraced machine requests come from the mill override overview and request `set_override`. The shared Tune page links directly to adjustment and presets. Keep the unlinked overview out of coverage counts. The Pi still needs an authorized override path and measured feedback.

- [x] Three synthetic tests verified alias replacement, a navigation cycle, missing destinations, inherited conditions, repeated controls, family-specific pause candidates and recursive YAML rejection.
- [ ] Resolve actual profile and viewport conditions for each path. Verify button availability, direct input, the host response and observed controller feedback. Check authored guidance without a disabled reason and runtime-generated controls separately.

## Previous source scans

This is an initial source inventory, not a reachability or support claim. On 2026-12-23 a YAML parser examined all definitions under the three named interface folders, the shared machine screens and the shared responsive device screens. Every file parsed. Counts include repeated responsive variants, so they are not counts of unique controls or operator workflows.

The [per-file candidate list](2026-12-23-raspberry-pi-action-candidates.md) records the 87 request-bearing files in the refreshed scan.

A fresh static trace groups 2,182 authored occurrences into 571 control, event and request-shape rows: [mill, printer and laser interfaces](2026-12-23-pi-actions-interfaces.md), [shared general screens](2026-12-23-pi-actions-shared-general.md), and [shared motion, outputs and tuning screens](2026-12-23-pi-actions-shared-machine.md). It records parameter names and the number of distinct request and guard variants, with links and hashes for exact values in each source. These remain candidates: reachability, actual guard outcomes, host support, feedback and controller compatibility have not been established.
The three literal screen-entry requests in this scan are observations: a status query and two controller-file listings. This does not exclude dynamic, plugin or host-originated actions. The scan was reconciled against all 86 source hashes immediately after recording the tables.

A later comparison of the 87 candidate-file hashes found one changed source: `examples/shared-screens/machine-v1/probing/review.yaml`. A fresh source scan found the same six action rows, requests and literal guards as the prior scan (receipt `ba433de3f5aa48588d4dafff9a5fc488`); its recorded hash has been refreshed. This comparison checks the recorded files only; it does not detect newly added request-bearing files, runtime reachability or authorization.

On 2026-12-24, a hash comparison found four of the original 86 files had changed: `shared/machine-v1/common/absolute-move.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/jog-axis.yaml`, and `shared/machine-v1/probing/review.yaml`. None was missing. Their rows have since been regenerated in the linked tables.

A repeat of the original literal request-and-guard walk on those four files found unchanged occurrence counts: 8, 56, 24 and 6 respectively. Homing's grouped request and guard rows were unchanged; absolute move had three changed rows, jog had six and probe review had one. Equal counts do not establish equal guards or supported behavior.

A subsequent full walk of the same five source folders parsed 414 YAML files and found 87 files with literal machine requests, 598 distinct request/control/guard rows and 2,182 authored occurrences. The additional request-bearing file is `shared/machine-v1/probing/fit_probe.yaml`, with three probe-cycle and one stop occurrences. The previous request snapshot had 86 files, 594 distinct rows and 2,178 occurrences; its source-set table totaled 413 YAML files. The refreshed tables still need reachability, guard, plugin and authorization analysis.

The shared probing menu links to the fitting and history screens. Eleven interface manifests that already require that menu now also declare both screens as required content. The literal-link audit found the missing history declaration in all eleven packs (receipt `90e25b3750794c0191f087f84b326dfa`). The corrected audit passed for 12 families and 1,123 unique YAML files with zero errors; all 1,634 recorded inputs match the checkout (receipt `41198c70d4294d90bc10b07ff8d6d4dc`). It checks literal references, not dynamic navigation, reachability or rendering. These manifest changes do not authorize probing on Pi.

The fitting screen requires both a probe-enabled interface profile and the `probe_fit` capability. Its Check, Close and Start controls issue probe-cycle requests; its Stop control issues software stop. The current Pi operator policy grants neither probe-cycle requests nor that screen's `probe_stop` node. Qualify those controls and their actual feedback before advertising this workflow; the shared Stop button's separate grant does not imply this one works.

| Source set | YAML files | Files containing machine requests | Authored request kinds |
| --- | ---: | ---: | --- |
| CNC interface | 73 | 12 | Delete, move, pause, resume and start job; refresh status; set output; set work offset |
| Printer interface | 75 | 12 | Delete, move, pause, resume and start job; refresh status; set output; set work offset |
| Laser interface | 74 | 14 | The printer set plus set override |
| Shared machine screens | 180 | 49 | Console command, home, job cancel/list/pause/resume/select/start, jog, absolute XY move, probe cycle, query, refresh status, babystep, output, override, tool, work offset, Z offset and stop |
| Shared responsive device screens | 12 | 0 | No direct machine requests in this source set |

The scan traversed YAML mappings and sequences and counted entries with `kind: machine_request`; it did not resolve navigation, aliases, template expansion, visibility, enablement, dynamic actions or plugin effects. The source set can include unreachable or unpackaged screens and can change as other work proceeds. Do not mark the daily-operation inventory complete from these counts.

A separate literal navigation walk from each interface's `home.yaml` found 203 potentially reachable screen files for CNC, 212 for printer and 205 for laser. It found no missing literal YAML targets within those walks. Their machine-request occurrences were respectively 1,062, 1,209 and 1,152, including repeated responsive variants and shared screens. This over-approximates normal navigation because it ignores conditions and package installation, and it misses nonliteral targets, aliases, host-injected recovery screens and plugin effects. It is a lead for the control-by-control inventory, not evidence that these screens or actions are available in the packaged Pi app.

## Portable service and Pi authorization boundary

The [operation coverage comparison](2026-12-23-raspberry-pi-operation-coverage.md) maps the portable catalog to current Pi grants and outstanding qualification.

The generated portable-service operation catalog in `native/machine/src/protocol/supported_operations.cpp` lists firmware and machine-state queries, homing, jog, coordinated XY movement, output control, controller files and playback, software stop, overrides, offsets, tool selection, unlock and console commands. A catalog entry establishes a serializer and documented controller response, not Pi authorization or machine readiness. The service explicitly distinguishes acceptance from observed movement, output state or physical completion.

The current Pi operator policy accepts only the shipped parameterless Pause and in-progress V1 USB Stop controls, after separate host checks; reviewed file selection follows its own grant and path. Observation and connection requests use a separate restricted grant. The reviewed transfer and selection host gate checks a physical input edge, the active screen and approved content digest, and whether the corresponding control is visible and enabled. Previously `SettingWrite` carried no origin node or direct-activation field, so the gate could not independently establish which control emitted the write. The shared runtime now attaches internal screen, control and direct-activation provenance to authored settings writes; the Pi host checks it for reviewed selection and transfer. A packaged emulator replay exercised review, transfer and selection against disposable V2 firmware (receipt `da490d870bfb46129dda6c77eeefa06a`); a separate replay verified connection retirement and observed no selection or playback command after interruption (receipt `9c7ca610206545c3bb89fff143793213`). These results cover those fixtures and snapshots, not physical input, current-image qualification or playback authorization. Homing, jogging, output changes, start, resume, cancel, offsets, tools and console requests therefore remain unavailable as operator mutations until their own trusted-input, profile, state and authorization paths are implemented and verified. Do not infer support from a visible button or the portable catalog.

Runtime-generated actions also need inventory. Controller recovery emits Connect or the Pi setup setting; the alarm overlay can emit Unlock, Home-after-Unlock and a subsequent status refresh; the home overlay emits axis-specific Home. Gesture macros decode actions from the active screen at runtime, and brightness gestures emit a setting write. These paths are absent from the literal YAML request count. The current Pi host separately routes recovery retry, permits observations, and denies generated Home and Unlock as operator mutations under its present policy. Verify their actual rendered feedback and retirement on reconnect, screen change and lost acknowledgements. Inventory installed plugin effects and dynamically supplied packs separately.

The current CNC, printer and laser package manifests declare empty plugin lists, and a literal `plugin` or `.wasm` search across those interface folders and shared-screen YAML found no other matches. This does not cover installed packs, dynamic content or a plugin host. The Pi host currently completes every `CorePluginRequest` with `plugin_unavailable` and shows an unavailable dialog, so plugin parity remains open even though the three scanned manifests have no declared plugins.

#### Raspberry Pi probe settings · 2026-12-29

On the standalone Pi, a `T0` report cannot identify the fitted tool. Probe edits remain in the session. The Linux host now checks for an independent tool reading and a verified controller, then requires confirmation before it saves settings or resolves a conflict. Pending and unsaved edits block switching to the desktop and shutting down the Pi from the panel.

| Acceptance check | Observed result | Evidence |
| --- | --- | --- |
| Controller change during a save, dispatcher | Failed after release · 1 active write, 1 queued | [Dispatcher result](../proof-matrix/receipts/pi-probe-identity-6d484069a338.json) |
| Controller change during a save, local Linux | 3 ordered writes in memory and on disk · 295 checks across the full service suite | [Storage and identity](../proof-matrix/receipts/pi-probe-identity-local-a1db2936530c.json) |
| Review edits for 41 routines, same suite | Applied only the angle settings · discarded the plate edits | [Conflict review](../proof-matrix/receipts/pi-probe-review-local-a1db2936530c.json) |
| Startup and desktop, local WebAssembly | 5 layouts · pending, unsaved, stale confirmations, Back and clearance | [Screen replay](../proof-matrix/receipts/pi-probe-startup-probe-warning-523a6ab9c56f.json) |
| Exit guard, local Linux | 36 checks · failed save after disconnect, owner isolation, discard and durable save | [Native service](../proof-matrix/receipts/pi-probe-exit-local-f1aa5702d47b.json) |
| Exit guard, dispatcher | Failed · 8725 ms file sync exceeded 5000 ms · directory sync outcome unknown | [Disk timings](../proof-matrix/receipts/pi-probe-exit-df707db5cfb1.json) |
| Direct confirmation, dispatcher | 37 checks · keyboard, touch, source identity and expiry | [Input replay](../proof-matrix/receipts/pi-probe-prompt-df707db5cfb1.json) |
| Synthetic serial endpoint, dispatcher | **Session only** before and after forged writes · 8 observation requests | [Panel replay](../proof-matrix/receipts/pi-probe-unverified-df707db5cfb1.json) |
| Probe and reference, dispatcher | Failed · Back unavailable on first 480 × 320 mill replay | [Layout attempt](../proof-matrix/receipts/pi-probe-layouts-df707db5cfb1.json) |
| Probe and reference, local WebAssembly | 71 navigation cases and 21 contact cases · Back, active Stop and read-only input | [Probe routes](../proof-matrix/receipts/pi-probe-routes-local-fa44211611e9.json) |
| Probe diagnostics, local WebAssembly | 23 layouts per family · 69 cases across live inputs, alarms and diagnostics | [Diagnostic bindings](../proof-matrix/receipts/pi-probe-diagnostics-local-a3444f8eea8c.json) |
| Packaged Pi, direct input and restart | Open · `probe.save`, controller replacement, interrupted writes, review and restart | `native/host-linux/src/frame_dump.cpp` |
| Physical Pi, mounted tool and automatic probing | Blocked · independent tool and clearance feedback required | [Firmware observations](../proof-matrix/receipts/pi-probe-tool-feedback-blocked-20261229.json) |

<details>
<summary>Probe storage development history through 2026-12-28</summary>

The shared probing runtime emits `probe.save` when probe preferences are edited only if a preference owner is published. The browser host has a dedicated validated preference store, but the Linux host publishes no owner and has no corresponding handler, so its probing preferences remain session-only. The generic settings registry does not implement that key. Implement the same ownership, validation, persistence and recovery semantics on Pi and verify preference changes across screens and restart. This is separate from authorizing probe motion.

A Linux preference-file adapter and bounded background queue are being developed with the shared probe codec, checksummed records, bounded no-follow reads, atomic publication, readback and a compare-before-save check. They are not yet connected to the host or qualified. The proposed owner requires a freshly verified pinned USB identity or installation marker together with the configured controller and known tool; a firmware match at an endpoint alone cannot distinguish a replacement controller. Retire the owner on disconnect or identity change, and test pending writes across controller and tool changes before publishing it to the runtime. The worker now retains its own state and does not hold application destruction on a stalled filesystem operation, but a pending save can outlive the view and its outcome may be uncertain. Test stalled reads and delayed writes against a later session, and ensure the shutdown path reports pending saves. Conflict recovery must preserve unsaved edits before presenting this as a completed operator workflow.

An earlier worker snapshot passed 49 sanitizer-enabled storage, identity and queued-owner checks (receipt `6c6c71b1cde04def89a428ff3c46e63f`). Four source and test inputs changed afterward for the checksummed record, write verification and additional boundary cases; a new run is required. Neither run authorizes or exercises probe motion.

The checksummed worker snapshot passed 55 sanitizer-enabled checks (receipt `33492605cc564380b869ec5752b9d2bb`). Two inputs changed afterward to require a current tool observation and the verified controller-reported firmware version; the later run below covers those changes. The adapter is not yet linked into the Pi application.

The preceding preference identity, checksummed storage and queue snapshot passed 61 checks under address and undefined-behavior sanitizers (receipt `b55e93e16ef84650be89792969eb6a1b`); all 112 recorded inputs matched at verification. These isolated tests do not cover the host event path, physical devices, stalled filesystem shutdown or the unresolved conflict-recovery interaction.

The detached-worker snapshot passed 71 sanitizer-enabled checks, including a stalled read and a delayed write rejected after a newer session saved (receipt `cbe735ad8b0b4b3a9c723ff64120d61e`). A subsequent snapshot with explicit worker-exit, exception and pending-operation checks passed 76 checks (receipt `ef31ea06d08542fdb493724e736255b6`); three of 112 recorded inputs have since changed for conflict review. A detached worker can remain alive while the filesystem is stalled, and orderly shutdown still needs to surface pending or uncertain saves.

The unconnected worker now retains per-owner unsaved routine edits in memory when ownership changes. After reloading the same owner, it exposes the saved and unsaved values and requires an explicit apply or discard decision; a further compare-before-save rejects intervening changes by cooperating writers. The first conflict-review run failed its delayed-write test because the simulated newer write used unchanged bytes (receipt `3c58085fa5ec44b9a6412137756eb684`). With that fixture corrected, 103 sanitizer-enabled checks passed (receipt `4329c8a7fcb64b4a8b017b6e5bfdd7fe`); all 112 recorded source inputs matched. Retention does not survive process or power loss. The panel still needs to present both versions, bind the decision to a trusted current input and owner, and report pending saves during shutdown before this can be enabled.

After that pass, inspection found that the telemetry store can retain host-origin tool observations across forced disconnect. The owner gate now additionally requires proof that the tool was observed from the current controller generation. That snapshot passed 105 sanitizer-enabled checks (receipt `9f5c47beddf54c24a5d8ad17d8989f82`); three of 112 inputs changed afterward for the review token and load validation. The Pi host must actually establish that evidence before providing a persistent owner.

Do not treat the V2 modal `T0` field as that evidence: `native/machine/src/probe_write.cpp` records that V2 prints literal `T0` even with a tool fitted. Identify and qualify a controller-specific tool observation or keep persistent probe preferences unavailable for that configuration.

The unconnected conflict-review API also now issues a token for the current loaded owner and revision and refuses a decision captured before an owner switch or reload. That snapshot passed 108 sanitizer-enabled checks (receipt `2d48e76e746543d7b0020bf49bcc966d`); two of 112 inputs changed afterward for load validation. The host must still bind the displayed review and decision to the active screen and direct physical input.

The worker now validates a record again before applying an adapter result, so an invalid adapter response fails loading instead of dereferencing an absent decoded value. A run including the injected-invalid-record case failed while switching owners (receipt `9e5974376a1744a1afc2f29aa4f20a9d`); it did not retain the worker state at failure. A retry with state diagnostics passed 113 sanitizer-enabled checks (receipt `810a7da9d3e643139a555e9ae13414fe`), and a fixed 20-run repeat passed all 113 checks each time (receipt `b58c401c5b494eff8a30c462c2bb1e89`); all 112 recorded inputs matched. The first failure's cause remains unknown, so the repeat is evidence of non-recurrence in these runs, not a diagnosed fix.

The worker also exposes a separate unsaved-edits indicator across owner changes, since an empty I/O queue alone does not mean every edit was saved. The 113-check worker test covers the indicator; its shutdown consumer remains unimplemented.

2026-12-28 · Probe preferences · 123 local sanitizer checks passed, including replacement storage with identical bytes or no record, malformed USB identity and invalid network marker. One core at build-host load 72.18 on 46 processors, secondary hosts unreachable or below disk reserve. Test SHA256 `71f64160136e6797765f1a2e46e1b010d7390a2b3e137cb24c6045938db63f00`. Host integration, trusted tool observations, conflict review and shutdown remain open.

</details>

- [x] 2026-12-28 · Linux policy · Pause, software Stop and Cancel job · typed action and stable control ID, visible caption and accessibility label from the digest-verified source · translated Pause accepted only under matching definition · wrong action, caption, hidden or duplicate controls refused · disconnected alarm uses the visible overlay and enabled Setup and Home slots
- [x] Native decoder · 79 authored control occurrences across eight files plus separate checks of engine-derived short layouts · `pi_favorites_test` SHA256 `941492f486472fdb8621cdba430b74b14701a1e0077be7b0885bb4727952ec9a` · access test SHA256 `c68213e6c05c40d9df12be92dcd23fd40b6da772b2eb0cf9c1e5ee7f5bafec3d` · local one-core fallback at loads 112.79 and 117.29 on 46 processors, secondary hosts unreachable or below disk reserve
- [ ] Packaged physical-input simulation · verify the loaded source digest and runtime labels, reject mismatched source and confirm exact wire requests · repeat on physical controllers

The panel-authored controller profile currently enables identity, status, temperature and playback observations, plus V1 file listing. Configured axes can enable homing/endstop observations; V1 serial profiles with a pinned USB identity can opt into Pause and Stop. It does not configure the motion limits, output mappings, machine-specific safety conditions or other capability declarations required for full mill, printer or laser operation. The V2 verified transfer path is separate from these profile capabilities and does not imply permission to start playback.

With `jog.machine_limits` enabled, both portable serializers check linear jogs and coordinated XY against machine positions. Without it, linear and XY checks retain the legacy work frame. Rotary checks use machine positions. Probe search uses the same profile limit map with fresh referenced machine positions. Do not label the linear bounds as physical travel limits without resolving this coordinate-frame mismatch and the homing requirements. Define the coordinate frame of each configured limit, migrate or reject ambiguous existing profiles, and reconcile the native and TypeScript serializers, capability calculations, authored screens and generated component consumers. Test nonzero work offsets, stale and unhomed positions, encoded rounding at both bounds, and cross-runtime parity before exposing motion grants.

An emulator replay of an older packaged image (image SHA-256 `dc8ab2effc386049280daff17407ae05f21979059e3a047bcb97d58dd06e96be`, dispatcher receipt `8fdd50da44c34140a7262c713e1aca25`) observed one V2 USB identity request and 24 status requests without a reported deadline expiry. The test did not pass: it sought a Setup button while the displayed home screen labelled it Settings, so it never verified the profile screen or sustained state. The corrected navigation retry timed out before the panel booted and observed no controller identity request (`18eef84e33e44addac7e8ad2bfeacb30`). A further retry with a 600-second boot allowance could not start because its previously verified image was removed from temporary storage while queued (dispatcher receipt `d9bc70114f1a4aea80c99597d3cc7622`). Rebuild a current image before repeating the controller replay. This evidence does not cover the current source or physical hardware.

For every reachable control, record its screen and responsive variant, label, request parameters or host setting, capability and permission gates, feedback, supported controller/profile and verification evidence. Include guidance-only and disabled controls, plugin actions, connection recovery and job transfer paths. Reconcile navigation and package membership for all three interfaces, then map each row to the Linux host and portable service or an explicit compatibility limit.
