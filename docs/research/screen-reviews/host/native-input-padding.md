# Shared native input padding

The native software renderer reproduced text against the upper-left field border in the demo's numeric controls and in the unrelated shared device Wi-Fi screen. The browser paints inputs through its own host and supplies horizontal padding. The native renderer was passing the complete field bounds to the label painter.

The native painter in `firmware/components/sc_platform/display/render.cpp` now insets both horizontal edges and asks the existing text painter to center short content vertically. Narrow fields receive a smaller inset. The field's outside bounds, fill, border, pointer and focus handling, editor dispatch and secret mask selection stay in their existing code paths.

The baseline 600×450 shared Wi-Fi first placeholder had bright text 1 px from the left and 2 px from the top of its field. The check requires at least 6 px on both sides of that test. The historical renderer also captured a disposable demo copy with a synthetic password bound in each variant, for mask comparison. Initial browser and historical native build evidence are distinct.

The original native build failed because its dated LVGL cache was missing. The host build script accepts the directory of a pinned LVGL source tree for the rerun. The source archive is LVGL 9.2.2, upstream commit `7f07a129e8d77f4984fff8e623fd5be18ff42e74`, SHA-256 `8a5e30223fd5b08cdeccb060f45b37a29868d6b1fdfc5bdbdf0dd89aaefb5a0e`. The bounded rebuild returned the renderer. Build, live smoke, demo and fixture runs all exited 0 (receipt `af6a7c7ba242492d860bc6c174609f25`). At 600×450, bright glyph pixels in both Wi-Fi input fields moved from (2,2) to (10,12) px from the field origin using an RGB minimum threshold of 110. The baseline PNG SHA-256 is `22f9f705a8e2ceb6b8901d109a3eccba53caf2a41b90083d269098818c4615d7`; the rebuilt PNG is `c44118e7bdca17314b974ba1e488e6670f3ccf254608cc5a8e323bb1196a3744`. Run `frame_dump --run examples/shared-screens device-v1/responsive/wifi.yaml OUT 600 450 --theme themes/material-dark.yaml`. Both runs used the standalone shared source and lacked the package icon assets. Physical and full editor interaction checks remain open.

## Demo consumer comparisons

The rebuilt renderer captured ten initial frames for five demo routes in long-bar and rectangular geometries, plus the rectangular synthetic password fixture. All eleven recorded zero failed asset reads and zero missing assets. Visual crops confirmed that Motion settings keeps its value and shows the new inset, and that the eight-character synthetic password still paints as eight asterisks. The table indexes available pairs. All ten demo pairs were inspected. Pixel differences were confined to the input caption regions. The long-bar Timeout label and simulated-heaters button remain clipped in both frames and are separate findings.

Run `frame_dump --run demos/3d-printer ROUTE.yaml OUT WIDTH HEIGHT --theme themes/material-dark.yaml`. For the mask case, use a disposable demo copy and replace only the five Wi-Fi password field value bindings with a quoted synthetic eight-character string.

| Route | Width × height | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- | --- |
| wifi | 172x640 | `daebfab29f4bbc34a899de87c86772f1e3c136c097af5d030271f0c4530bf012` | `8046051308f272ef0479d8b8230d0288cdee13f65a9ff4ff8e69932767000f25` |
| wifi | 600x450 | `6efe67eaec75f3b330590d000ab5045df057a6a1081d3c2a68856ab534abde5c` | `2ba7c15c5912ffe623c9a90beb6e161757f5c327d6c2662fae43b3232ba67c1e` |
| motion | 172x640 | `c3bef6832cdfd5bba305d4690d2fd188001305a822bc443159d41ddff278f252` | `0e7e8d31cc804b0a15435c73e6b7004559364c00660203af60048d8d21908769` |
| motion | 600x450 | `b7896caf0c84ea0459317e7d37a8b68c68141d45d273821489df503fe708aeb2` | `b2a8e4ef4bbfea4e2d8400489b87e56d97a29d45c123efa800c973104b9a9bda` |
| temperature | 172x640 | `0ae56443fe819d589620bf4d355023fc9d490bae589b09d72fbf4c20adafc56e` | `82b6e1ac575c347dad74c18b8ed110b8e145f29fd8efd737670b84bded375530` |
| temperature | 600x450 | `e9b6a11c7befd245a48b3b17831bad42be3e5a140b78e29d13adfb484933f1ac` | `862d98825e5d22a26f3778997023b94338b4cabd225be166699272f301042780` |
| speed-flow | 172x640 | `debf3d33f18cd998f857b1d2660c970b2fbcc70092d8c165b511d0266f0cfe01` | `3dfea9d585c639bb588ff3e69dcb802f1946ec4ed0d560b4b0e23077e65b175a` |
| speed-flow | 600x450 | `867f00a8e8ccfda5da5419b35ef0ff1734eb24c6ef8a075be43c90d634c71229` | `66a18ca269a36e629a9cc87246bdc07c833071de6a0223ffddf0a4a9dfd3e2f7` |
| display-settings | 172x640 | `61bfdc2a387b6450ba0d2bebec8db3d7bf8ac342a6ac7b396bde2af4132c0d26` | `542ddb03faf0f659fa4818780bf35208dad5e5af5a49251acc888fd88b43ca33` |
| display-settings | 600x450 | `a84c57d32cd2ded83fa1b57513e26ba6e13e5628c6a3aca7bc489999be9e9545` | `fe2a8cfb761f1e04e0439fd419d6986907d4c320a0ecbbd229bed7d343b5b387` |
| secret | 600x450 | `0e8f40ce17d8d73d0691bc6eff12192faf7d55cde17f260bdf7253390ee64afa` | `a9e2bfe90ad4a01503f26b8ca9c1c879ebe586326df588b05b7425c909824c66` |

### Password editor interaction

On the rebuilt renderer at 600×450, tap the Wi-Fi password field at (440,100), enter the synthetic string `Verify42`, tap Esc at (37,285), then reopen the field at (440,100). The draft frame showed the existing masked display with the final character temporarily revealed. Reopening restored the exact initial editor pixels, confirming the draft was discarded. The headless tool did not emit a frame at the moment the editor closed, so the reopening cursor and pixels are the cancellation evidence. Physical input remains open.

For the corresponding commit check, tap Done at (545,285) instead of Esc. The Wi-Fi form reopened with the focused input showing eight asterisks (PNG SHA-256 `fec68e1cbd5f4fb0e18fc01ca2d53b6f4d08dec36b7437c72c5862c5ba170563`). Tapping the password field again reopened the editor with eight bullets and a caret (PNG SHA-256 `96a60a49f2993ee695ed5b1cc594d618358a64f14e0abb0304b4dd857ad01546`). This confirms masked readback in the same native demo session. No Connect action or real credentials were used.

### Numeric editor interaction

In the rebuilt demo Motion settings renderer at 600×450, tap maximum feedrate at (150,119), Del at (235,236), 5 at (535,95), and Done at (466,236). The focused form showed the committed value 155 (PNG SHA-256 `7d43f3677f3c03396a9d50705f05f5046bc5471f2c9a338f7861a9c94ade994f`). Reopening the field at (150,119) displayed 155 with the caret (PNG SHA-256 `cef3a99603ea55038b1c0a3fae5bc2f818f69eb8a1ac7d3bdf030a72be9dde99`). This was a local demo setting and did not contact a machine.

### Rejected numeric entry baseline

The native Linux renderer reproduced overlapping value and error text in the printer demo Motion settings at 600×450 in Material Dark. Open Maximum feedrate at (120,116), erase the three digits, enter `999`, and tap Done at (460,237). The field showed the rejected draft and the validation message in the same space. Reopening the editor showed the saved value `150`. The fixture used local demo settings and sent no machine commands. Qualification of the updated native paint is tracked separately from this reproduction.

### Rejected numeric entry qualification

The rebuilt Linux native renderer passed compilation through ni-build (receipt `93f54ab5ee5a4ad58797b730ba646c7a`). The returned renderer's source hashes match the current painter, dialog, renderer header and frame driver. In the printer demo, the rejected `999` and the full validation message were both readable at 600×450 in Material Dark (PNG SHA-256 `2a720a1a797279b77312ae29cdbf736f2d642bfc0bb11a6f33aa65ef1be333d5`). At 172×640 in Light the value and `Check value` fit side by side (PNG SHA-256 `6d970a61dd7c880c67bb799c52262f07a9c04b7176dc0a905a76400632f47ef9`). On both panels, reopening showed the committed `150`. Editing to `125`, tapping Esc and reopening reproduced the original editor frame byte for byte. All captured frames reported zero failed reads and missing assets. These two replays cover native paint and cancellation via software input. Physical panels and further geometries remain open.

Reopening after rejection previously started with the committed value, even while the field displayed the rejected draft. The native editor now uses the shared layout's draft text when validation has failed. The rebuilt Linux renderer passed ni-build compilation (receipt `d568dbda3fab46a69a379b8e3b394d5f`) with current source hashes. At 600×450 in Material Dark, reopening after rejecting `999` showed `999` (PNG SHA-256 `54d595b5798da09db1aa599b8903c6d86d8587c3e11be8b760adebe2a2d55d1a`). Replacing it with `125`, accepting and reopening showed `125` (PNG SHA-256 `e656d36176d04b8a2d5eacc851dad0bda759d54899b3f43e35647426ed4aac58`). Further cancellation and input-scheme checks remain open for this revision.

At 172×640 in Light, reopen the rejected `999`, change the final digit, cancel with Esc and reopen. The editor frame after cancellation matched the original rejected-draft frame byte for byte (SHA-256 `07317ddf313e61170d0300059eff90c63081f595c83a411c0a2cd11f40705602`). This checks that cancelling the correction preserves the rejected draft. The replay used simulated touch and keyboard input, with zero failed reads or missing assets.

The Linux frame replay can inject keyboard and mouse-wheel events but does not configure the native encoder or two-button control scheme. At 600×450, Tab focused Maximum feedrate and Enter opened the editor. The replay emitted no frame immediately on Enter, so this was established by entering `999` with the keyboard, tapping Done and observing the validation error, then reopening and observing the retained `999`. The native interaction suite separately configured encoder and two-button modes and verified that both reopen the rejected `999`, emit it on acceptance, and emit nothing on cancellation. The sanitizer-enabled suite passed 302 checks through ni-build (receipt `fd9b944f41ad4783a99334f0a12bd488`), with current editor and test source hashes. Physical input remains unverified.

## Authored consumers

Aliased routes enter these same authored definitions with their recorded arguments. A definition can contain multiple fields and variants. Programmatically generated controls require separate verification.

| Source file | Input kinds |
| --- | --- |
| `demos/3d-printer/demo-move-axis.yaml` | `number_input` |
| `demos/3d-printer/display-settings.yaml` | `number_input` |
| `demos/3d-printer/extrusion.yaml` | `number_input` |
| `demos/3d-printer/fan.yaml` | `number_input` |
| `demos/3d-printer/motion.yaml` | `number_input` |
| `demos/3d-printer/speed-flow.yaml` | `number_input` |
| `demos/3d-printer/temperature.yaml` | `number_input` |
| `demos/3d-printer/wifi.yaml` | `text_input` |
| `demos/3d-printer/z-offset.yaml` | `number_input` |
| `examples/interface-sets/cnc/console.yaml` | `text_input` |
| `examples/interface-sets/cnc/jobs.yaml` | `text_input` |
| `examples/interface-sets/cnc/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/cnc/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/cnc/z-offset.yaml` | `number_input` |
| `examples/interface-sets/laser/console.yaml` | `text_input` |
| `examples/interface-sets/laser/jobs.yaml` | `text_input` |
| `examples/interface-sets/laser/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/laser/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/laser/z-offset.yaml` | `number_input` |
| `examples/interface-sets/lathe/console.yaml` | `text_input` |
| `examples/interface-sets/lathe/jobs.yaml` | `text_input` |
| `examples/interface-sets/lathe/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/lathe/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/lathe/z-offset.yaml` | `number_input` |
| `examples/interface-sets/marlin/console.yaml` | `text_input` |
| `examples/interface-sets/marlin/jobs.yaml` | `text_input` |
| `examples/interface-sets/marlin/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/marlin/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/marlin/z-offset.yaml` | `number_input` |
| `examples/interface-sets/plotter/console.yaml` | `text_input` |
| `examples/interface-sets/plotter/jobs.yaml` | `text_input` |
| `examples/interface-sets/plotter/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/plotter/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/plotter/z-offset.yaml` | `number_input` |
| `examples/interface-sets/printer/console.yaml` | `text_input` |
| `examples/interface-sets/printer/jobs.yaml` | `text_input` |
| `examples/interface-sets/printer/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/printer/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/printer/z-offset.yaml` | `number_input` |
| `examples/interface-sets/prusa/console.yaml` | `text_input` |
| `examples/interface-sets/prusa/jobs.yaml` | `text_input` |
| `examples/interface-sets/prusa/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/prusa/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/prusa/z-offset.yaml` | `number_input` |
| `examples/interface-sets/smoothie-glcd/console.yaml` | `text_input` |
| `examples/interface-sets/smoothie-glcd/jobs.yaml` | `text_input` |
| `examples/interface-sets/smoothie-glcd/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/smoothie-glcd/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/smoothie-glcd/z-offset.yaml` | `number_input` |
| `examples/interface-sets/universal/console.yaml` | `text_input` |
| `examples/interface-sets/universal/jobs.yaml` | `text_input` |
| `examples/interface-sets/universal/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/universal/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/universal/z-offset.yaml` | `number_input` |
| `examples/interface-sets/universal-large/console.yaml` | `text_input` |
| `examples/interface-sets/universal-large/jobs.yaml` | `text_input` |
| `examples/interface-sets/universal-large/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/universal-large/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/universal-large/z-offset.yaml` | `number_input` |
| `examples/interface-sets/universal-small/console.yaml` | `text_input` |
| `examples/interface-sets/universal-small/jobs.yaml` | `text_input` |
| `examples/interface-sets/universal-small/output-setpoint.yaml` | `number_input` |
| `examples/interface-sets/universal-small/override-adjust.yaml` | `number_input` |
| `examples/interface-sets/universal-small/z-offset.yaml` | `number_input` |
| `examples/shared-screens/device-v1/responsive/controller-profile.yaml` | `text_input` |
| `examples/shared-screens/device-v1/responsive/raspberry-login.yaml` | `text_input` |
| `examples/shared-screens/device-v1/responsive/wifi.yaml` | `text_input` |
| `examples/shared-screens/gestures-v1/brightness.yaml` | `number_input` |
| `examples/shared-screens/gestures-v1/favorite-settings.yaml` | `text_input` |
| `examples/shared-screens/gestures-v1/settings.yaml` | `number_input`, `text_input` |

A current-source follow-up at 172×640 revisited the two historical demo clipping findings using the Linux renderer from receipt `d568dbda3fab46a69a379b8e3b394d5f` and Material Dark. The Display screen now shows the complete timeout label, and Temperature shows the complete “Sim. heaters off” action; both initial frames reported zero failed reads and missing assets. Source SHA-256 values were `893c913387eaae3fa9cb6cb2b9d26410d09f544eb571f4854025fa39a95c9280` and `e4f8648b9bd20bbfe27562a67ac34b224be233203c7158c44b524bf6c46aa14f` respectively. This supersedes those two initial-view findings for this geometry only. The Temperature capture exposed a separate clipped “DEMO · No commands” status caption. Its shared authoring source is `demos/3d-printer/source/author.py`; repair and all affected consumers remain open.

The shared demo authoring source and 32 generated consumers now use “Demo: no commands” in the compact caption. In the 172×640 native Material Dark replay all 32 initial screens rendered without missing assets or failed reads. Their caption-region pixels formed two groups (31 screens and Absolute move); both group representatives were visually inspected and show the full status. The generator already differed from seven checked-in demo YAML files before this edit, so the caption was propagated as a targeted substitution preserving those existing differences. Screen-pack compilation and other hosts, geometries and states remain separate verification.

The subsequent ni-build screen compiler job returned 290 packs for the demo and shared screens across five targets (receipt `73b1440051424b938ddef7a4e85f95d2`, exit 0 and remote cleanup verified). All 32 changed demo YAML digests matched the checkout. This establishes compilation and does not add visual coverage for other sizes or hosts.

A native follow-up rendered Temperature and Absolute move at 172×640, 640×172, 256×144, 360×360 round and 800×480 in all four bundled themes: 40 initial frames, zero missing assets and failed reads. The inspected 360×360 Temperature frame shows the full compact status inside the round panel; 172×640 Material Dark was inspected for both distinct caption groups above. This matrix is not a full visual or interaction review of all 40 frames.

A separate 160×160 round Temperature replay exposed a broader unresolved layout defect: the title, demo-status caption and footer labels are clipped. The selected short-height root is shared with rectangular displays, while only Prepare has a dedicated priority-45 short-round variant. Source SHA-256 `b1e77ba434a3229b24b3ea2a8a99018a56e860f082df80103e8519a43ba3d5d3`; screenshot SHA-256 `072dd7aa22bd568a9bd35cd5d077e43d06d19b77dbfbbcfb42d3574a860d3249`. Add and qualify an appropriate short-round layout at the shared authoring source, preserving each route's action and return semantics, and verify all affected consumers and input methods before closing this finding.

The Temperature screen now has a dedicated round variant through 299 px: “Demo heat” and “No commands” are centered at the top, and text-only Back and Home actions fit the lower chord. Native Material Dark frames at 160, 200 and 299 px show the heading and actions; the existing layout is used at 300 px and its inspected frame also fits. A simulated tap on Back at 160 px returned to Prepare; Home returned to Home, where a separate clipped-title and action-label finding remains. The Temperature generator was reconciled with its checked-in presets return behavior before adding the variant, preserving existing route semantics. The new source still needs the current pack build, physical-input and browser interaction checks. Other demo screens have not received this variant.

The Temperature boundary build returned 185 demo packs (ni-build receipt `6d950629d31c41f692cf23e64067c350`, exit 0, remote cleanup verified); its Temperature source digest matched the checkout. This verifies compilation, not browser or physical-input behavior.

Home now uses a continuously scrolling text-only action list on round displays through 299 px. The 160 px native pilot showed a legible demo heading and initial actions; Tab traversal revealed Settings and Enter opened it. The Settings destination itself still clips at 160 px. At 299 px all four Home actions fit; at 300 px the prior layout retains simulated temperature readings. The compact Home variant does not show those readings, and its behavior, breakpoint and context require further review across inputs and hosts. A first pack build was started before extending the Home boundary and therefore cannot qualify the final source; recompile the final source after it completes.

The first Home pack job passed (receipt `036269c5423c41f2a0a48063975775cb`), but its Home digest predates the 299 px breakpoint and does not qualify the current source. The compact round Home source now retains the existing demo status binding and the two illustrative 22 °C readings after the actions in the same continuous scroll region. At 299 px a native Material Dark frame showed all four actions, Ready to print and both readings. At 160 px a simulated mouse-wheel scroll exposed the readings; the Ready to print line was partly visible at that scroll offset. Physical controls, touch scrolling, status changes, and current-source pack compilation remain open.

The current Home source compiled into the demo's 185 packs through ni-build (receipt `063ebe688bbb49fd87c3bec92ffc22f6`, exit 0, matching source digest and remote cleanup verified). A native keyboard replay at 160 px reached all four actions but Tab wrapped from Settings back to Print; two Arrow Down presses then moved focus through actions, rather than exposing the passive status and readings. The wheel replay alone does not establish physical-control access to those readings. Add an appropriate accessible reading path and verify it before closing this screen.

A staged, uninstalled follow-up wraps the Home status and temperatures in an explicitly labeled reading region. At 160 px native keyboard Tab reached that region after Settings and Arrow Down scrolled to the Bed reading. The first 110 px region clipped text at the round edge; an 80 px trial with the micro text role showed Bed, but needs full text-exposure, reverse traversal, touch, theme and larger-size review. It also introduces a nested scrolling region, so its effect on the 299 px layout must be assessed before adoption. The checked-in source is unchanged by this pilot.

The Home authoring source and generated screen now add a labeled reading region through 289 px round, while retaining the unsegmented readings at 290–299 px. In a 160 px native keyboard replay, Tab entered the region after Settings; successive Down presses exposed the wrapped “Ready to print”, nozzle and bed readings, and Up returned focus to Settings. Captures had zero failed reads or missing assets. At 290 px the inspected prior-layout frame showed all three readings; at 280 px the bed reading was clipped, motivating the 289 px split. Touch, changed status values, additional round modes, other themes and the current pack build remain separate checks.

The current Home source compiled into 185 demo packs through ni-build (receipt `96ce9711fb134d568f708d3f58bb5197`, exit 0, matching source digest and remote cleanup verified). Compilation and the native keyboard pilot do not establish browser, touch or physical-panel acceptance.

A native keyboard boundary replay covered 160, 200, 249, 289 and 290 px round in all four bundled themes: 20 sessions and 15 emitted frames per session, zero failed reads or missing assets. An inspected montage of the ninth frame showed the focused Bed reading and its focus outline in all four themes through 289 px. At 290 px the region is absent and the readings fit in the initial body; the same key sequence focused Settings. This is native software evidence with the replay's default chord layout. It does not establish touch swipes, alternate round modes, dynamic status exposure or physical controls. The first attempt was interrupted before the runner started; the independent retry produced the stated results.

At 160 px round, native simulated touch taps on Home's Print and Prepare actions opened the demo Files and Prepare screens respectively, with zero failed asset reads. Prepare's inspected destination was legible. The Files destination still clips its heading, demo status and footer labels; repair and return-path verification remain open. These taps do not test swipes or a physical touch panel.

The demo Files author and generated route now include a dedicated round layout through 299 px. The 160 px native pilot showed the title, demo status, focused full Calibration cube label and Back/Home controls; Tab also revealed the full Bracket label. Enter on Calibration cube opened File details, which still clips at 160 px and remains a separate finding. A simulated Back tap returned to Home. The 299 px current frame showed all three example files and both exits; the 300 px existing layout also showed the full initial labels. All these frames had zero failed reads or missing assets. The Pi-only Programs action, touch scrolling, return from File details, alternate modes and browser/physical inputs remain to be verified. Screen-pack compilation is in progress.

At 160 px round, selecting Calibration cube and tapping File details' Back returned to Files, but recreated its initial view. Escape reported “No previous screen” because file selection uses replace navigation; the prior list focus and scroll are not restored. The explicit Back route therefore works but the history and context-restoration requirement remains open. Fix and verify the whole file-selection/review journey with direct and saved entry before closing this finding.

The current Files source compiled into 185 demo packs through ni-build (receipt `a0f66dc8cee344c8923ad4e8c8c3d6ce`, exit 0, matching source digest and remote cleanup verified). Compilation does not establish the outstanding interaction and host coverage.

The Files author and generated File details now use history for selection while retaining a direct-entry fallback. At 160 px round, native simulated keyboard selection of Bracket followed by Escape, and a separate simulated touch on Back, restored the Bracket focus and scroll position; direct File details entry and Back returned to Files. These checks had no failed reads or missing assets. The Print confirmation detour, saved entry, other hosts and round modes, touch scrolling, and physical input remain open. The updated screen-pack build is running.

The Files-to-File details history change compiled into 185 demo packs on all five targets through ni-build (receipt `64f6d3dca8d74d118467ac0760031672`, exit 0, current Files and File details source digests matched, remote cleanup verified). A separate staged 160 px File details layout revealed a further problem: a focusable nested information region exposes its text but the tested Tab sequence does not reach Start print. This pilot is not installed; the compact layout and the complete confirmation journey remain open.

A further uninstalled prototype puts the File details action before a focusable information region; the 160 px native keyboard pilot reached Start print and then scrolled the file name, duration and material information. A staged push-and-return path from Files through File details and Print confirmation restored Bracket focus after two Escape presses. Print confirmation itself still clips badly at 160 px, and the staged action/return changes need touch, direct-entry, completion-origin, variant and pack checks before installation.

The File details and Print confirmation author and generated screens now include the staged round layouts and confirmation history path. Native 160 px keyboard pilots reached Start demo and Cancel, exposed file information by scrolling its focusable region, and restored Bracket focus after Cancel then Escape. A direct confirmation Cancel returned to Files; a 300 px completion-origin Cancel returned to Print complete. The 299 px confirmation frame showed the title, demo warning, job, both actions and exits. Current-source packs, touch return, 300 px boundary, alternate round modes, other themes/hosts and physical input remain open.

Current-source native simulated taps at 160 px opened Print confirmation and returned to File details using Back. Current 299 and 300 px File details frames showed readable headings and exits; at 299 px the constrained variant exposes the name and duration in its scrollable information region, while 300 px uses the fuller existing layout. Prior-layout 240 and 280 px frames clipped the demo warning and action, supporting the dedicated variant. Touch scrolling, additional geometry modes and physical operation remain unverified.

The current File details and Print confirmation sources compiled into 185 demo packs on all five targets through ni-build (receipt `866f6d021ae748e0908205e27c67c7e9`, exit 0, both source digests matched, remote cleanup verified). Starting the simulated print at 160 px revealed that the destination Printing screen still clips its status and exits; review and repair remain open.

A staged Printing layout at 160 px exposes Pause, simulated progress, Finish, Tune and Stop through continuous keyboard focus traversal. A pinned heading reported simulated progress at 0% and 50% while the action list scrolled. This remains a prototype pending current-source installation, simulated touch, larger-size and screen-pack checks; its Pause and Stop destinations have not yet been reviewed.

The Printing author and generated route now include the compact round layout tested above; its current-source pack build is in progress. Entering Paused at 160 px exposes another clipped heading and navigation. A staged replacement provides continuous access to Resume, Change filament and Stop; its first progress heading clipped the percent sign and is being adjusted before adoption.

A staged Stop confirmation presents both Stop demo and Return to job on a 160 px round display. A native keyboard replay entered it from Paused and returned to Paused. The first staged Paused heading clipped at a synthetic 100% reading; it is being shortened before installation. The confirmation's active-print origin, touch and alternate layouts still need checks.

The current Printing screen compiled into 185 demo packs on all five targets through ni-build (receipt `ff5c6b60476141669663726534d77ec5`, exit 0, source digest matched, remote cleanup verified). Its alternate round modes, touch scrolling, other hosts and physical controls remain unverified.

The Paused and Stop confirmation author and generated routes now include the staged round layouts. A synthetic 100% Paused heading at 160 px was legible after shortening the visible title and demo label; the synthetic value was used only in the scratch pilot and was not installed. Resume and paused-origin Return to job were exercised with native keyboard input, and the 160 px Stop confirmation displayed both actions. Current-source packs are building; active-print stop return, touch, alternate layouts, other hosts and physical controls remain open.

At 160 px native keyboard input, Stop confirmation entered from Printing returned to Printing, with no asset read failures. The completion destination also clips its heading and footer in the existing layout. A staged compact completion layout exposes both follow-up actions; its completion information and cooldown note require a physical-control reading path before installation.

The current Paused and Stop confirmation sources compiled into 185 demo packs on all five targets through ni-build (receipt `0747267a8e6a4b88b7c38f8a26868eeb`, exit 0, both source digests matched, remote cleanup verified). The completion author and route now include the staged round layout. At 160 px native keyboard input, all three follow-up actions were focusable, the file/progress and entire cooldown note could be scrolled in the labeled information region, and Print again then Cancel returned to completion. The current completion source still needs pack, touch, alternate-layout, host and physical checks.

A synthetic 100% Printing heading at 160 px clipped the percent sign despite the 0% and 50% checks. A shorter heading is staged for review; the synthetic binding exists only in the scratch pilot. The installed Printing layout remains open until the corrected current source is rendered and rebuilt.

A current-source 160 px simulated touch on the initial Printing frame did not activate Pause: the action lies below the visible summary and progress indicator. A revised staged layout moves the action before the scrollable job-information region while keeping progress pinned in the heading. Verify the tap and access to the full job information before adopting it.

The Printing author and generated route now use the revised compact layout: at 160 px the Pause action was visible immediately and a simulated tap opened Paused; keyboard traversal reached the job-information region and scrolled the full job/progress text. A synthetic 100% heading in the staged renderer fit after shortening. Rebuild and check the final source; touch scrolling, alternate round modes, other hosts and physical controls remain open.

The current Completion route compiled into 185 demo packs on all five targets through ni-build (receipt `0d80541e642f462bac1b8b9472961307`, exit 0, source digest matched, remote cleanup verified). At 160 px native keyboard input, Change filament from Paused opened a Filament screen whose heading, status and footer clip; that destination remains open for repair.

The Filament author and generated route now include the staged round layout. At 160 px native keyboard input, all four actions were reached with readable labels, followed by a focusable information region. Entering Filament from Paused and tapping Back restored focus to Change filament. Pack compilation, touch scrolling, destinations, additional round modes, other hosts and physical controls remain open.

At 160 px, the Filament Load action opened the shared parameterized filament guide, whose existing heading, demo status, action and footer clip. Both load and unload branches, full instructions, simulation feedback and return-to-caller behavior must be retained when adapting this guide; it remains open.

The shared Filament guide author and generated route now include a compact round variant. At 160 px native keyboard input, both load and unload branches displayed their summary, simulation action and completion feedback; Return restored the corresponding menu focus. The detailed guidance was reachable through a labeled scrollable region. This is simulated software evidence; current packs, full instruction traversal in each branch, touch scrolling, alternate round modes, other hosts and physical controls remain open.

The revised Printing route compiled into 185 demo packs on all five targets through ni-build (receipt `6d7999cbed184e5cadd7cd0823d4dde8`, exit 0, source digest matched, remote cleanup verified). This covers the action-first layout but not remaining input and host acceptance.

At 160 px native keyboard input, Preheat first opened a Preheat screen whose heading, status and footer clip. It edits simulated nozzle and bed targets, so both current targets, preset outcomes and the return to Filament or other caller must remain understandable in any compact repair. A layout pilot is in progress.

The current Filament menu and shared guide compiled into 185 demo packs on all five targets through ni-build (receipt `ff54869770c9404b9d8e30bcd9b209f7`, exit 0, both source digests matched, remote cleanup verified). A staged 160 px Preheat pilot updated the pinned targets after PLA and PETG selections, but its fuller nozzle/bed label clipped the unit; an adjusted label is under review.

The Preheat author and generated route now include the compact round layout. At 160 px native keyboard input, both clearly labeled targets remained visible and updated to the selected PLA and PETG values; focus reached Custom targets, and Escape returned to the same focused action. Entering from Filament and tapping Back restored Preheat first. Existing generated behavior outside the new variant was compared structurally and matches after reconciling the author with its prior custom/preset return conditions. Current packs, remaining actions, direct and saved entry, touch scrolling, alternate round modes, other hosts and physical controls remain open.

At 160 px native keyboard input, Extrusion settings opened with clipped headings and footer. A staged compact layout made the heading readable and both numeric fields focusable, but scrolling the focused field into view hid its label and units, so the operator could not tell length from feedrate. This prototype is not installed; a labeled editing layout and draft/return checks remain necessary.

At 160 px native keyboard input, choosing PLA then Cool down changed the displayed demo nozzle and bed targets to 0 °C. A separate Paused → Filament → Load → simulated completion → Return → Escape replay restored Paused with Change filament focused; all captures had zero failed reads or missing assets. This visual route does not establish physical machine behavior or independently prove the underlying session status.

The Preheat route compiled into 185 demo packs on all five targets through ni-build (receipt `3d3e127cdc094a848601bbfebc20a5d7`, exit 0, source digest matched, remote cleanup verified). The Extrusion author and generated route now include the revised compact layout: at 160 px native keyboard focus, Length mm and Feed mm/s stayed visible next to their respective numeric fields, and a focusable information region exposed the no-command note. Regenerated behavior outside the new variant structurally matched the prior route. Numeric changes and draft retention, touch, alternate round modes, other hosts, current packs and physical controls remain open.

A native extrusion editing probe appended text to the focused length value and then opened the host numeric editor; it did not establish a committed value or draft restoration. The editor interaction remains unverified and is not counted as a pass.

At 299 px round, the native Extrusion frame showed both labeled editors, both filament actions, the no-command note and exits. At 160 px, a native text-entry probe displayed a valid 15 mm draft, but the subsequent host dialog and cancellation did not prove commit or detour restoration; those checks remain open.

The current Extrusion route compiled into 185 demo packs on all five targets through ni-build (receipt `950db7e1e9ed42249fcb36e795bbec7b`, exit 0, source digest matched, remote cleanup verified). Compilation does not establish the outstanding editing, touch, alternate-layout, host or physical checks.

At 160 px native keyboard input, the existing Settings menu clipped its heading and footer. The author and generated route now include the staged round layout. The default-host keyboard traversal reached all ten visible menu actions and both exits with readable focused labels; entering Motion settings and using Escape restored Motion settings focus. Existing behavior outside the new variant structurally matched the prior route. Pi-only entries, other destinations, reset behavior, touch scrolling, alternate round modes, other hosts, current packs and physical controls remain open.

At 160 px native keyboard input, Motion settings opened with clipped headings and footer. The author and generated route now include the staged round layout. Both focused numeric editors retained visible labels and units, and Move axes was reachable. Existing Motion behavior outside the new variant and the affected shared Extrusion output matched structurally. Numeric editing and restoration, Move axes return, touch scrolling, alternate round modes, other hosts, current packs and physical controls remain open.

At 160 px native keyboard input, Move axes from Motion settings opened the demo Move screen with its status and four footer actions clipped. This route remains open; its axis navigation, homing controls, absolute move, caller return and the small-round geometry must be reviewed together.

The current Settings and Motion routes each compiled into 185 demo packs on all five targets through ni-build (receipts `60872d1e4f7f4e3da8bf4eed5ad6fb5a` and `db65993f4cd74095ad2e202fe31cadbe`, both exit 0 with matching source digests and verified remote cleanup). The staged Move layout exposes X, Y, Z, Home axes, Filament setup, Map, Back and Home on a 160 px round display. Direct Back returns to Prepare; Map and Escape return to Move; the Map destination itself clips and remains open. Motion → Move → Back restored Motion focus after a staged history fix. The Move author was reconciled with all pre-existing generated variants before this pilot; installation and broader verification remain open.

The Move author and generated route now include the staged round layout, and Motion settings opens it as a history detour. The prior Move variants were structurally identical after reconciling its author with shipped history, homing and filament behavior. At 160 px native keyboard/touch simulation, X and Map returned to Move, direct Back returned to Prepare, and Motion → Move → Back restored the focused Motion action. Home axes initially failed in the scratch pilot because its scratch source was stale; using the current installed homing route opened Home axes and Escape restored its Move focus. Home axes and the X and Map destinations still clip at 160 px; broader inputs, variants, current packs and physical acceptance remain open. No machine commands were issued.

The Absolute move author and generated route now include the staged round layout. At 160 px native software rendering, the heading and navigation fit; selecting XY hid the map and exposed separate X and Y target rows and Move through keyboard traversal, with units beside each field. Existing variants matched structurally. A 12 mm text draft appeared, but the host numeric dialog interrupted the attempted toggle, so commit, cancellation and draft restoration are not yet established. Map interaction, touch editing, alternate round modes, other hosts, current packs and physical acceptance remain open. No machine commands were issued.

The current Move and Motion sources compiled into 185 demo packs on all five targets through ni-build (receipt `83ed9bee5a384a168eb13e38b88dd5fa`, exit 0, both source digests matched, remote cleanup verified). Compilation does not close the recorded destination, touch, alternate-layout, host or physical checks.

The current Absolute move source compiled into 185 demo packs on all five targets through ni-build (receipt `2cdeaf194c8446249d8527760e191a3b`, exit 0, matching source digest and verified remote cleanup). The staged 160 px axis exact editor initially overlapped its target label and Home action; removing the redundant position readout and hiding Home while editing produced a readable native simulated keyboard frame. This axis change remains staged: numeric commit, toggle and return behavior, other axes and sizes, pack compilation and physical inputs still require verification before adoption.

The compact round demo axis layout is installed after the staged author output matched every pre-existing axis variant structurally. At 160 px native simulated input, the X heading and target field fit; switching Exact to Jog and Escape restored the Move menu. The five-target pack build is pending. Numeric commit, draft restoration, other axes and sizes, touch, alternate round modes, other hosts and physical controls remain open. No machine commands were issued.

For Home axes, the author was reconciled in staging with the installed history-return behavior; generated output matched the current route before adding a round variant. A staged 160 px native rendering now shows the demo label, clearance reminder, first action and footer without clipping; keyboard traversal reaches the later axis actions. This variant is not installed yet; return paths, simulated action outcomes, other sizes and inputs and pack compilation remain open.

The current demo axis source compiled into 185 demo packs on all five targets through ni-build (receipt `2fef4922d87349b185e590b62220ffb3`, exit 0, matching source digest and verified remote cleanup). The staged Home axes variant preserved existing variants structurally. Its 160 px native keyboard pilot displayed the clearance reminder and Home all axes control, traversed individual axis controls, and restored focus to Home axes on returning to Move. It is now installed; simulated action outcomes, Prepare caller return, other sizes and inputs, pack compilation and physical verification remain open.

At 160 px with the installed Home axes route, simulated keyboard navigation from Prepare opened Home axes and Escape restored focus to the originating Prepare action. Activating Home all axes in the simulated native host produced a new frame without a navigation error; that frame alone does not establish the resulting stored axis values, which remain to be checked.

The current Home axes source compiled into 185 demo packs on all five targets through ni-build (receipt `260ad255512b4fd599c0656e34559fe1`, exit 0, matching source digest and verified remote cleanup). The staged bed-leveling menu showed a clipped title and footer at 160 px; its author was reconciled with the installed corner order and IDs, then a compact round variant was added and installed after all existing variants matched structurally. At 160 px native keyboard simulation the menu title, first corner, footer and scrolled mesh choice were visible; entering Front left and returning restored its focus. The corner-adjustment destination still clips. Corner state outcomes, other sizes and inputs, mesh return, pack compilation and physical verification remain open.

The current bed-leveling menu compiled into 185 demo packs on all five targets through ni-build (receipt `04cabbedda8d412e81f32bf89f2a29ef`, exit 0, matching source digest and verified remote cleanup). The corner-adjustment author was reconciled with the installed mesh-return behavior before adding its compact round variant; all existing variants matched structurally. At 160 px native keyboard simulation, Front left, the paper guidance and Check corner were visible, the confirmation changed to Corner checked, and Escape returned to the selected menu action. The layout is installed; other corners, mesh and caller returns, alternate sizes and inputs, compilation and physical verification remain open.

The current corner-adjustment source compiled into 185 demo packs on all five targets through ni-build (receipt `9d5cc391197e493d80b32d09da079706`, exit 0, matching source digest and verified remote cleanup). The mesh author was reconciled with the installed corner-return behavior before adding its compact round variant; all existing variants matched structurally. At 160 px native keyboard simulation the example mesh values, units and footer were visible, and entering the mesh from Front left then returning restored that corner and the View mesh focus. The compact confirmation label was shortened after an initial clipped render; its final render and confirmation, other origins and sizes, inputs, compilation and physical verification remain open.

At 160 px native keyboard simulation the installed example mesh displayed Example accepted after confirming; no machine command was issued. The demo Tune menu had a clipped heading and footer at 160 px. Its compact round layout now fits the title, demo notice and footer, and keyboard traversal reaches the tuning controls; existing variants matched structurally. The Tune source is installed; caller and destination returns, other sizes and inputs, packs and physical verification remain open.

The current example mesh source compiled into 185 demo packs on all five targets through ni-build (receipt `d9a8e93a770c48a18165db67baa7557a`, exit 0, matching source digest and verified remote cleanup). The 160 px native keyboard confirmation showed the complete Example accepted label; other origins, sizes and inputs and physical verification remain open.

The demo fan editor clipped its heading and footer at 160 px. Its installed compact round variant shows the demo percentage target and footer, and keyboard traversal reaches Fan off; existing variants matched structurally. A simulated activation produced a new frame, but target readback, numeric edit and return paths remain unverified, as do other sizes, inputs, screen packs and physical acceptance.

The current Tune menu compiled into 185 demo packs on all five targets through ni-build (receipt `c28390fa0ef24d9398fb490be2ca6a5a`, exit 0, matching source digest and verified remote cleanup). The documented route, size, input and physical verification gaps remain open.

The speed and flow editor clipped its heading and footer at 160 px. Its installed compact round layout gives both percentage editors visible labels, with continuous keyboard scrolling to the focused field; existing variants matched structurally. Numeric commit, draft restoration, return paths, other geometries and inputs, packs and physical acceptance remain open. No machine commands were issued.

The current demo fan editor compiled into 185 demo packs on all five targets through ni-build (receipt `1c8258149066487ab7d8ead652b0f63d`, exit 0, matching source digest and verified remote cleanup). The documented editing, route, geometry, input and physical gaps remain open.

The demo Z-offset editor clipped its heading, direction guidance and footer at 160 px. Its installed compact round layout shows the demo label, millimetres, negative-is-closer guidance, value and footer; existing variants matched structurally. Numeric editing, bed-leveling and caller returns, other geometries and inputs, packs and physical acceptance remain open. No machine commands were issued.

The current demo speed and flow editor compiled into 185 demo packs on all five targets through ni-build (receipt `0129bac592e44ec29bb8fe181ae888df`, exit 0, matching source digest and verified remote cleanup). The documented editing, route, geometry, input and physical gaps remain open.

At 160 px native keyboard simulation, Tune opened Cooling fan and Escape restored focus to Cooling fan on Tune. Fan off was activated without a navigation error; its actual resulting target still requires readback verification. No machine commands were issued.

The demo About screen clipped its heading and footer at 160 px. Its installed compact round layout shows its title, demo notice and footer, with the longer copy in the scrollable content area; existing variants matched structurally. Full copy scrolling, Settings return, other geometries and inputs, packs and physical acceptance remain open.

The current demo About and Z-offset sources each compiled into 185 demo packs on all five targets through ni-build (receipts `01fe9987db5b471da080dc7450919633` and `c1cc76c853404bb888bf0b428c75c083`, both exit 0, matching source digests and verified remote cleanup). Their documented scrolling, editing, return, geometry, input and physical gaps remain open.

The printer demo Wi-Fi page manages device settings and clipped its heading, radio control and footer at 160 px. Its installed compact round layout labels the page Device settings and places controls and credential fields in the continuous scrolling region. At 160 px native keyboard simulation the radio, Scan, network name and password fields were reachable and legible; existing variants matched structurally. No real credentials or device changes were used. Connection, persistence, pending and error states, password editing, return paths, other geometries and inputs, packs and physical acceptance remain open.

The printer demo network-selection page clipped its heading and footer at 160 px. Its installed compact round layout labels the page as device settings and shows Rescan, the empty result and footer; existing variants matched structurally. This is native software rendering only; scanning, populated and error states, selection and return paths, other geometries and inputs, packs and physical acceptance remain open. No network operation was sent.

The current demo Wi-Fi device settings source compiled into 185 demo packs on all five targets through ni-build (receipt `14a320af95b245e9bb3d9af0c5f663fc`, exit 0, matching source digest and verified remote cleanup). The documented connection, state, editing, geometry, input and physical gaps remain open.

The printer demo display settings page controls the device and clipped its footer and crowded both numeric fields at 160 px. Its installed compact round layout labels device settings and pairs each numeric control with its label; focused timeout shows seconds and 0=never. The sound toggle is reachable by keyboard, and existing variants matched structurally. Numeric commit, persistence, denied/error states, return paths, other geometries and inputs, packs and physical acceptance remain open. No real device setting was changed.

The current demo network-selection source compiled into 185 demo packs on all five targets through ni-build (receipt `c646c26406bf4ec4bd226f2d9c46b255`, exit 0, matching source digest and verified remote cleanup). The documented scanning, populated and error states, routes, geometry, input and physical gaps remain open.

The printer demo live-position page clipped its heading and footer at 160 px. Its installed compact round layout distinguishes live data and makes the no-internet message and Wi-Fi recovery action readable in native keyboard simulation; existing variants matched structurally. Online, stale, unavailable and preview states, map interaction, recovery return, other geometries and inputs, packs and physical acceptance remain open. No network operation was sent.

The current demo display-settings source compiled into 185 demo packs on all five targets through ni-build (receipt `ecccaeda173040009ad024763824d00b`, exit 0, matching source digest and verified remote cleanup). The documented editing, persistence, route, geometry, input and physical gaps remain open.

At 160 px native keyboard simulation with internet unavailable, live position opened Wi-Fi settings and Escape restored focus to Wi-Fi settings on the live-position page. No network operation was sent; other state and input checks remain open.

At the compact-layout boundary, native round Z-offset frames at 299 px and 300 px both showed the offset, direction guidance, Bed leveling and Back/Home. These are initial material-dark frames only; they do not establish numeric editing, other themes, inputs, hosts or the rest of the size range.

At the compact-layout boundary, native round Tune frames at 299 px and 300 px showed the heading, first tuning actions and Back/Home; the 300 px variant requires scrolling to later actions. These initial material-dark frames do not establish all actions, themes, inputs or hosts.

The current demo live-position source compiled into 185 demo packs on all five targets through ni-build (receipt `5ae67afd505e4cb298555e01095be06f`, exit 0, matching source digest and verified remote cleanup). The documented live-data states, geometry, input and physical gaps remain open. The native numeric entry overlay at 160 px clipped the X position title; this shared overlay issue remains open.

At 160 px native software rendering, the demo X exact editor committed a synthetic 12 mm after removing the initial zero, and switching to Jog and back retained the 12 mm value. Editing again and cancelling retained the committed 12 mm. Appending 12 to the existing zero produced `012` and did not update the position; this was an invalid-input attempt and is not evidence of a successful commit. The entry overlay still clips its X position title at this geometry. Y/Z, validation feedback, other inputs and physical acceptance remain open. No machine commands were issued.

At 160 px native keyboard simulation, Fan off changed the demo target readback to 0 and Fan full showed 100 after focus returned to the numeric field. These are local demo values, not physical fan operation.

At 160 px native software rendering, wheel scrolling on the About page exposed later copy and the Printer status action while keeping Back and Home visible. This checks wheel input only; touch/encoder scrolling and route return remain open.

At the 299/300 px round boundary, Wi-Fi exposed a separate shared-label defect: the 300 px variant called host-controlled device settings a demo with no commands. The author now labels Wi-Fi, network selection and display settings as Device settings, and ISS as Live data, across their root and existing variants. Structural comparison showed exactly those five caption changes per route; compact variants already used the corrected captions. Current packs, rendered variant checks, host outcomes and physical acceptance remain open. No settings were changed.

The corrected device-setting and live-data captions compiled in 185 demo packs on all five targets through ni-build (receipt `4c38646126454939a3350e1930a84e0c`, exit 0, all four source digests matched, remote cleanup verified). Native 300 px round initial frames showed the corrected captions, and exposed clipped Wi-Fi controls and display timeout guidance; a staged compact-layout extension through 359 px is being evaluated. Host state outcomes, other geometries and inputs, and physical acceptance remain open.

The host-page compact round boundary now extends through 359 px for Wi-Fi, network selection, display settings and live position; structural comparison found only that boundary changed in each generated document. At 300 px, the staged display settings showed the complete timeout guidance; at 359 px staged Wi-Fi showed its radio and network controls, while the 360 px installed Wi-Fi and display layouts showed their full first-view labels. This is native initial-frame evidence only; remaining screens at both boundaries, dynamic states, interaction and current pack qualification remain open.

Native material-dark initial frames at 359 and 360 px round also showed the network-selection empty state and live-position no-internet recovery with legible headings and Back/Home. These frames do not establish populated, scanning, online or error states, other themes or interaction.

The current intermediate-round host-page boundary compiled in 185 demo packs on all five targets through ni-build (receipt `edd1b55e02374bd6b1f4501c03770f9c`, exit 0, all four source digests matched, remote cleanup verified). The documented dynamic-state, interaction, theme, input and physical gaps remain open.

A synthetic populated network row on the 160 px native round display initially truncated a long name and signal. The compact result rows now wrap with a smaller text role and sufficient height; the rerender displayed the synthetic name, -57 dBm and secured marker while focused. Structural comparison confirmed all non-row properties and events unchanged. This synthetic fixture removed the selection event and did not run a scan or change settings; actual populated-state selection, maximum unbroken names, other inputs, current packs and physical acceptance remain open.

A second 160 px native synthetic row containing an unbroken 32-character name displayed all characters plus signal and security marker when focused. Selection behavior, other sizes and inputs remain open.

The 160 px synthetic maximum-length network result was also rendered and visually inspected in the light, blueprint-dark and cyberpunk-dark themes; the full synthetic name, signal and security marker remained visible in each focused frame. This supplements the material-dark frame and does not establish physical display contrast or selection behavior.

The current compact network-result source compiled into 185 demo packs on all five targets through ni-build (receipt `c8a1ab1ef4364ba7859cc08458742b30`, exit 0, matching source digest and verified remote cleanup). The documented selection, size, input and physical gaps remain open.

The printer demo Settings menu links to host-controlled device settings as well as demo controls. Its labels now say so, including the compact accessibility label. Structural comparison found only the intended label changes. A staged 160 px native material-dark frame showed the compact heading and caption; an earlier keyboard simulation returned from About with the originating action focused. Other geometries, device-setting outcomes, inputs, current packs and physical acceptance remain open. No settings were changed.

The current Settings label compiled in 185 demo packs on all five targets through ni-build (receipt `5c1d41a7c3634f14b6886d9996533912`, exit 0, matching source digest, remote cleanup verified). Native material-dark initial frames at 160 and 300 px round showed the caption without clipping. The documented host interaction, other geometry, input and physical gaps remain open.

The open 160 px round entry-title defect has two causes in the native entry model and renderer: the model truncates the title according to the narrow chord width, and its scaled 10 px title band is shorter than the renderer’s 14 px font. The on-screen numeric keypad and draft already share the same constrained circle. A repair must preserve full field identity and units, legible text, distinct draft and counter, minimum usable key geometry, scan and touch modes, and parity with the browser entry model. No repair or passing title verification is claimed yet.

A focused native entry-model regression on 160 px round reproduced the defect in ni-build receipt `b2b88bb3664b458db95b9b89ec3aef07`: the field title was truncated and the title band was shorter than 14 px. The draft separation and numeric key-height checks passed. This was the deliberately failing baseline; later model results and remaining rendered and physical checks are recorded below.

A candidate small-round numeric layout now reserves separate title, draft and counter bands and keeps the model keypad height at least 18 px at the 160 px test case. Both native and browser models have focused regression checks. An intermediate native snapshot passed; the final counter adjustment and rendered key-label fit still require current-source requalification. Small geometry boundaries, scan mode, long field names and physical legibility remain open.

The current candidate numeric-entry model passed the full native entry suite (30 fixture cases, 134,342 checks, ni-build receipt `dba07f123b7849e29cd208b0468c2127`) and browser entry suite (54 tests, 114,944 assertions, receipt `56d853db48c046c1be736044500eba3c`); source manifests match the current changed models and tests. These check modeled behavior and geometry, not rendered text or physical controls. The native renderer build is still needed for visual qualification.

A source-matched native render of that candidate still clipped the unit in “X position mm” and the Esc and Done labels at 160 px round. The model-only passing results therefore do not qualify the layout; a wider title band and usable action labels are being reworked and must be checked in actual native and browser renders.

A follow-up moved the numeric title toward the wider centre of the round display, put the length counter beside the draft, and widened the Cancel key. The 160 px native regression first reproduced all three model geometry failures (ni-build receipt `ac66331ced8e4dcb866e436c1301b4a8`); after the change the native suite passed 30 cases and 134,345 checks (receipt `c3f8b9d3a3d14b0a9b49277969a839ff`) and the browser suite passed 54 tests and 114,947 assertions (receipt `e117bce28db34219aab2542feaf376e5`). The tested model and test source hashes matched the checkout. Rendered label fit, other boundary sizes, scan and touch interaction, and physical legibility still require verification.

The revised candidate was built as a Linux native renderer through ni-build (receipt `770722588895460a994fecff701002ea`, exit 0); all six recorded renderer source hashes match the checkout. A simulated material-dark 160 px round frame now visibly shows the full “X position mm” title, the draft and the Esc, Del and Done labels. This is one native initial-entry frame, not evidence for long titles, counter display, other themes or sizes, scan, touch outcomes, browser rendering or physical legibility.

Native material-dark initial-entry frames at 229 px and 230 px round also displayed the complete “X position mm” title and Esc, Del and Done labels across the small-layout boundary. The 230 px frame uses the existing wider layout. These are simulated initial frames; the remaining input, state, theme, browser and physical gaps above still apply.

A broader browser-platform run on the production-host snapshot passed 429 of 432 tests (ni-build receipt `5f8b0d4a6ccc4a6d8dddb8ac6975b482`, exit 1). The authored Wi-Fi YAML comparison and printer-demo warning assertion failed, and the adaptive demo catalogue check timed out at five seconds. These failures are not resolved by the focused numeric-entry pass and need separate source and fixture investigation. The production web compilation completed, but the failed combined job did not return its bundle; a build-only artifact run is in progress for the visual check.

The printer-demo warning assertion expected only the earlier literal demo captions; Settings now deliberately says “Demo + device settings” because its device settings are real. Its test now accepts that specific Settings caption without weakening the demo-only action checks; the updated broader suite has not yet been rerun. The Wi-Fi equality failure is substantive: the shared library generator produces a round `max_height: 359` variant from the demo source that is absent from the installed shared Wi-Fi YAML. Reconcile generated consumers and verify the variant before updating them.

The missing shared Wi-Fi variant has been generated from the current demo authoring source: a structural diff confirmed the change only inserts the 526-line round variant and preserves all previous lines, and the installed shared YAML now exactly matches `build_library`. The focused Wi-Fi suite passed all six checks (ni-build receipt `3ff85dc0d8ea460085a2b0f2fad71afc`), including source equality, production decoding, long-bar geometry and keyboard focus. Current packs and rendered round verification remain open. The same receipt exposed an obsolete warning assertion on host-controlled Display settings; the test now treats Display, Wi-Fi, network selection and live data as host pages while retaining route, action and button checks, and its retry is pending.

The source-matched production browser bundle (ni-build receipt `264a2719a7a244308bc00d6627021ac2`) reached printer demo → Prepare → Move axes → X → Exact in a headless browser, with no reported page or network errors before opening the numeric field. Two attempts to inspect the field after clicking it ended with the browser target closed; this is unverified and needs diagnosis, not a passing numeric-entry render.

The corrected Wi-Fi and printer-demo focused rerun passed all eight tests and 19,386 assertions (ni-build receipt `09276ebabf1c44cca9df6a29a228f547`, exit 0, remote cleanup verified). The shared Wi-Fi source and updated demo test hashes matched the checkout. The broader browser suite has not been rerun after these corrections, and current screen packs and round-state rendering remain open.

A subsequent clean Chromium replay of the source-matched production bundle reached the 360 px round X-position editor, displayed “X position mm” and all keypad labels, entered `1`, then selected Esc. The draft showed `01|`, the overlay closed, and the original field value remained `0`; no page or failed-request errors were reported. The earlier browser closures did not recur. This verifies one simulated browser route and cancellation, not the 160 px browser boundary, commit, scan mode, other themes or physical controls.

A source-matched Chromium fixture (fixture bundle receipt `4e899a8ba9ba45fdbba35b4a9df36259`) reproduced the numeric editor at 160, 229 and 230 px with a visible five-character limit. At 160 px the title, counter and Esc/Done were visible and Cancel closed the editor; measurement identified the draft line extending into its border. At 230 px the existing counter band was only seven pixels and clipped the count. The browser draft line height and native/browser numeric counter geometry were adjusted; current-source model tests and a fresh fixture build are pending. These findings do not establish physical acceptance.

The 230 px counter repair passed the native numeric-entry suite (30 cases, 134,364 checks, ni-build receipt `f3a3555cd5844134a80f2873824c5d3e`) and browser suite (54 tests, 114,949 assertions, receipt `283888abc22e44a084bc45752d699be7`), with model source hashes matching the checkout. The rebuilt Chromium fixture showed the 230 px counter fitting and preserving Cancel. At 160 and 229 px the counter and buttons fit but the draft font still exceeded its bordered content area by one pixel; the browser draft font was reduced for those short fields and needs fresh rendered qualification.

A source-matched rebuilt Chromium fixture (ni-build receipt `cbefc121e9a8416596d81fd04f81e747`) passed 160, 229 and 230 px round: title, draft, five-character counter, Esc and Done had no measured horizontal or vertical text overflow; each case entered a digit and cancelled with the overlay closed. The 160 px frame was also visually inspected. This synthetic fixture does not establish full production-host behavior at these sizes, scan mode, other fonts or themes, or physical legibility.

The current generated shared Wi-Fi source compiled for all five board targets (ni-build receipt `d3381c2d4ad7463fb63c9c0a5635ebfd`, exit 0, five returned packs, matching source digest and verified cleanup). Synthetic connected-idle Chromium captures at 160, 300 and 360 px round show the current screen; the 160 px initial frame exposes status and Back but no Wi-Fi control. Scrolling and focus reachability must be checked before qualifying that constrained geometry. These captures do not establish device-state changes or physical behavior.

The 160 px shared Wi-Fi baseline could not reveal the full Scan control by simulated scroll or keyboard focus (the focused regression failed in receipt `fd502adebf78479dac900626e05ddf58`). The shared author now adds a compact header/footer variant for round screens up to 200 px, preserving the existing scrolling body. The regenerated source matched its author and passed nine focused Wi-Fi/demo tests (receipt `029f1db4efa64c0abd9f737d94272f5e`), including keyboard focus revealing Scan. Synthetic Chromium scrolling reached and visibly displayed Scan at 160 and 201 px; initial frames at 160, 200 and 201 px were inspected. The current source compiled into all five screen-pack targets (receipt `72d02559e5074e77995468daa424ba6c`, matching source digest). Other Wi-Fi controls and states, all themes, real device outcomes and physical legibility remain open.

The current native renderer (ni-build receipt `3bc4154c89c44eca85c300d8dbe5576f`, six source digests matched) rendered the actual simulated printer X-position editor at 160 and 230 px round. Both initial-entry frames showed the full title, draft and action labels. The actual field does not show a length counter, so these native frames do not verify counter paint. A scratch fixture attempting to add a five-character limit did not load the destination and is not accepted as evidence; native counter rendering remains open.

The expanded 160 px round keyboard regression traversed every initially enabled Wi-Fi control, requiring each focused control to be fully visible. It passed together with the printer-demo route checks: nine tests and 19,388 assertions (ni-build receipt `d076ea74a9fd493091ccaa1910be509c`). Back at this size, other controller states, touch interaction and physical devices remain open.

The focused regression was then extended to require Back in the same 160 px traversal. All seven Wi-Fi layout and state tests passed (ni-build receipt `ca4d8ab4c0f840b6a9e87ee8d405d740`, 161 assertions). This verifies focus visibility, not Back activation or return context.

A separate test now activates Back from the 160 px shared Wi-Fi screen and checks caller focus restoration. Its dispatcher was interrupted before recording a terminal result (attempt `fd166dd206bf461fb8e451a78e0ea7c7`); that interaction remains unverified until the attempt is recovered or safely retried.

A subsequent simulated replay returned to the caller but failed the focus assertion (receipt `a191652acdd0435d845aa5c5795e64e7`). The fixture had not focused the caller before opening Wi-Fi; the corrected test explicitly establishes and checks initial focus before replaying the return.

With caller focus established, the corrected 160 px keyboard replay returned from Wi-Fi and restored that focus; all eight focused Wi-Fi tests passed (ni-build receipt `960b633071b64ebcb15e34bfb460a1a0`, 165 assertions). The author, generated screen, test and shared engine module matched the checkout. Touch and real-host return behavior remain open.

A simulated touch press on the visible Back control also returned to the caller at 160 px; all nine focused tests passed (ni-build receipt `11b5b1fb61e04932bfcddcfd5647d58b`, 167 assertions). This does not establish a physical touchscreen or real host return.

At 160 px, the shared engine produced the expected connecting, failed, missing-credentials, disconnected and connected labels in an unclipped status-node rectangle; all ten focused tests passed (ni-build receipt `a7dd35b00e4149ca8f1d2b4a0301ab96`, 192 assertions). This tests bindings and node geometry, not rendered glyph fit, network operations or physical visibility.

The actual printer-demo Extrusion screen reproduced a separate issue at 160 px: after scrolling to the feed field and opening it, the editor shows only “Extrusion feedr” from “Extrusion feedrate mm per second”. The entry model truncates the title before paint. The browser dialog now retains the full accessible name, and its controller regression passed with the current source (55 tests, 114,950 assertions, ni-build receipt `cbb604cd18a848edb3dda9b2a22a2cfa`). A rebuilt source-matched Chromium fixture (receipt `acf161990d214c8c97587367d5e26835`) confirmed the complete dialog `aria-label` while the visible title remained truncated. A full visible-label treatment and corresponding native/browser verification remain required.

A parsed scan of the printer demo found five distinct input labels over 18 characters: extrusion length and feedrate, acceleration, maximum feedrate, and the screen timeout explanation. This is a lead for the visible-title repair, not a census of other interfaces or proof that every label clips at every size.

For the small-round Motion and Extrusion variants, the author now uses concise field names with units and retains the original full names as accessible descriptions. The two generated screens exactly matched the returned author output (ni-build receipt `1c9f0c59c5024665b0e8f9bb029aa9fd`). Four actual native 160 px round editor frames were visually inspected: extrusion length, extrusion feed, maximum feed and acceleration all displayed their complete concise titles. The browser entry controller now carries the field description into the dialog; its focused suite passed 55 tests and 114,951 assertions (receipt `32caba6e1bac4909be5b21d9b9555daa`). A source-matched Chromium fixture (receipt `100c49e128674c0eb8f9af21325db101`) checked all four 160 px names and full dialog descriptions, with no measured title overflow. The current two sources compiled into all five target packs each, among 185 returned packs (receipt `2b027354c63a4907b82e3b92cc00ba85`). Other states and the generic long-name view remain open. The first generation attempt (receipt `b02eb22a3e3b4020aacd933a2262b3d4`) was rejected because it modified the immutable job source; the successful attempt generated from a separate work copy.

For native counter paint, a disposable printer-demo copy changed the X editor to a supported `text_input` with numeric charset and a five-character limit; numeric fields themselves do not accept `max_length`. The current native software renderer displayed the full title, `1/5` counter, draft and action labels at 160 and 230 px round. The fixture source SHA-256 was `e416b3c0a2f4446da682d45f05e1db85cc70aab1d4c34f847f69a60926b6c012`; the 160 and 230 px frame hashes were `1fe93e4cdf297862d1bf6556bc6808d1b4f52f605d8f1489485850e0ae4a9f60` and `6f4d930dad6cfc37e7ce72913946d38152e20b534596392a9705193808f90135`. Both frames were visually inspected; this simulated fixture does not establish physical legibility or editing outcomes.

The adjacent 229 px native boundary was also visually inspected with the same fixture: title, draft, counter and actions fit (frame SHA-256 `4719a5e42566d16cc26a8405117e3e9fdab154d64fe84bf3cf7601e0cdb26368`).

The production browser build and full browser-platform suite passed on a pinned snapshot (ni-build receipt `20304847ce864d46b328770e8c25cf79`): 433 tests and 136,518 assertions. The numeric entry implementation, its tests, shared Wi-Fi author and generated source matched the checkout at verification. Other sources changed during this work, and the subsequently added Wi-Fi Back interaction test was not included; this is not a full-current-tree qualification.

The returned production bundle subsequently passed a headless 360 px round printer-demo X-position route: typing `1` changed the draft to `01`, Cancel closed the overlay and left the original value `0`, with no page or failed-request errors. The test did not cover smaller production-host sizes, commit or physical input.

The compact display-timeout editor now uses `Timeout s;0=off` with the full description retained. The demo and shared display settings were regenerated from current authoring sources (ni-build receipt `4cf3f3c047e9427bb537598a0ee1850e`, exit 0); the shared output also contains the current authored round layout. A simulated native 160 px round entry frame visibly showed the complete short title. A source-matched browser entry fixture displayed that title without measured overflow and exposed `Screen timeout seconds, zero means never` as its accessible description. This does not establish all variant, route, physical-input or hardware behavior; pack and catalogue requalification remain pending.

The shared display-settings wrapper now selects a compact header and Back button at round heights through 200 px, preserving a scrollable control region. The source-matched native software renderer shows the compact 160 px layout; a focused core replay reached brightness, timeout, sound and Back without clipping at that size (ni-build receipt `28b12a6a7e0d49079bc489c90662bb4b`, 11 tests passed). The demo and shared display-settings sources each compiled for all five pack targets (receipt `1dfa701cb83d4f738556bd944411716e`, exit 0). Touch scrolling, changed-layout boundary states, catalogue refresh and physical verification remain open.

After correcting a generated demo variant that differed from its author, both display-settings files were byte-compared with the verified generator outputs. Their final checked sources each produced five screen-pack artifacts (ni-build receipt `9a4efb1ce1c74f7da50c1ec003eb11fa`, exit 0). The catalogue capture browser closed on two attempts; the catalogue entries remain stale and must be recaptured against the corrected sources before reconciliation.
