# Desktop display and child windows

The Electron host ran on an isolated 1600×1000 X display with fresh application state. It used the available desktop main-process bundle with the web renderer from receipt `c9ba73d59b204e04811b52e8f43fbb1d`. The renderer is the historical scroll-indicator qualification build. Allow the startup notification to expire and open Settings and Controls with the panel title bar. No controller or native device chooser was opened.

The loaded window measured 532×566 and showed the disconnected Universal panel at the round preset. Settings opened at 940×700. The left navigation, section header and Done remained visible while sections with longer content could scroll. The Controls child showed the selected scheme, key names, and distinct actions. The Off screenshot was interrupted by the test deadline. The headless display backend without an X server reported a 1×1 available display, so its main-window size is excluded from layout evidence.

| Surface | Initial visual result | PNG SHA-256 |
| --- | --- | --- |
| display | Main tasks and footer fit, with disconnected state shown in both title bar and panel | `a06201d1edcc96ea228f37fbd754fa46c72e74d68b361cbcdc37eb501514c165` |
| settings-interface | Catalogue rows and selected Universal card are readable; lower routes need scrolling | `6b7d2926af87b5a17f2870431644d0b2fbc84c8d164dcb9a06314b6a5962e976` |
| settings-display | All visible resolution groups fit; the round layout submenu still needs interaction | `f96f26d62567a070c471e1a0cf9cb70cdcf2549426821ca7e0d4a6c3f04f48c0` |
| settings-connection | Saved profile and admission controls are readable; disconnected only | `c08439cd58b0c116b1a08258bf44d3c2e30e480e56695e091336cde8208030d1` |
| settings-appearance | Four theme previews are visible; sound settings continue down the page | `a5166f9f62f96fbb8d28a5ae8e8b32d3bc1e77ed8410fade1b6f81a67ee6d7c2` |
| settings-input | Special presses and timing fields fit; expand gesture assignment and favorites separately | `eeaf2b86b4c917cf8510913009a44e853da3097e434dadbc1f45ff4e20de4c73` |
| settings-simulation | Both preview groups are collapsed and visually distinct | `c06ef27f53c9dadb81feca44fc1ea5a7cb65e97e4ffa6414053e2e1b9b867df1` |
| settings-window | Title-bar, window position and opacity controls are readable | `28eedb4cd6a3e5919c5b3beffd86a0bbf4ec3b104d56995a6f82086a18b7c286` |
| settings-about | Version and state directory are readable; diagnostics remain collapsed | `ac4b6de0ef1b88c4301c449d26de58d997a3e738745715cd1a9195fbfc466367` |
| controls-encoder | Dial and both primary actions fit | `967c88c7f910b76f87658d989724b4e746b819a036005865259c7f21d686c75b` |
| controls-cross | All four direction buttons and both actions fit | `f5efe5569926fefdedfd403ed2fe09efc82dbd4954619d7b45dd57b252727d57` |
| controls-2-buttons | Both buttons and the combined Back description fit | `57691ae4784329fddaec456c78c00e913970639deb165e375f8341b50a8ab34d` |

Fullscreen, persistence, key forwarding, actual desktop compositor behavior and the native device picker remain open.

The Connection child window was replayed at 940×700 for the firmware option label change. See the [browser and Electron Connection checks](web-host-setup.md).

The current production renderer was also opened in native Electron with an isolated user profile. The Connection child window rejected malformed profile JSON, then saved a valid simulated serial profile. After closing Settings and relaunching the application, the saved profile was still available and required explicit selection. Readback preserved generation and baud, omitted the transient serial token and left Disconnect disabled. Done closed the real child window in both sessions.

The same native child window replayed the failed serial connection with an injected picker and transport. Cancelling preserved the baud value. The next attempt moved from selection to Connecting, then a simulated refusal restored the editable form. About → Diagnostics showed one transport failure occurrence, matching the Chromium result. No physical serial port was opened.

## Native About dialog

The historical Electron bundle opened the actual About dialog on an isolated Linux X display. Right-click the loaded Content display, choose About Smoothie Control from the context menu, then press Enter to dismiss the dialog. The main panel remained open and no browser errors were reported.

The 608×185 dialog shows the application icon, version, runtime versions and settings path. The long disposable path wraps onto a second line and remains readable. The OK button is fully visible. PNG SHA-256 `80a49bf05fc1e5f11c29fbc3774e1c97f076a1989d1b32ef425e26023299fbff`. Main process bundle SHA-256 `4be1bb810027c55066d8d3d805b4bfda23301e6a5988c55ccacdaf7e2cb074cc`. This is a native Linux dialog under an isolated X server. Other compositor and platform themes remain unverified.


## Storage warning across windows

The rebuilt renderer and historical Electron main process ran on an isolated Linux X display. A synthetic storage-blocked notification displayed the warning in the round Universal panel. In Settings → Interface, Retry storage successfully completed and cleared the warning in the main window. The baseline renderer kept it visible. Browser-side evidence with real database contention is in [storage recovery](web-package-setup.md#browser-storage-recovery-alert).

The baseline post-retry PNG SHA-256 is `aeb2b24edbb37ca3d14ee439d055bcfcc9c1e6d7da39104c68353093f2720e60`. The repaired post-retry PNG SHA-256 is `4dcc3d6d390351909c7ad344641f569fbc13e249c8adb6035c835192cba76c11`. The warning while storage is blocked still partly covers Setup and Stop (PNG SHA-256 `9e76a3ed9375b3903481035f24215b5f3e70d77daa794aa0208f3729be8be12c`). The shared placement repair is verified below.

### Desktop alert placement

The shared desktop notification region now occupies space below the panel. The panel refits to the remaining space. The region collapses when empty and is scrollable if several messages exceed its height budget. The warning text and status roles are unchanged.

The isolated X display pilot applied the candidate placement to the previous renderer, then reproduced the blocked-storage warning with a concurrent interface confirmation. Both notices remained below the panel. Setup and Stop were fully visible. The round scene changed from about 462 px to 405 px while the storage warning was present and returned to its pre-warning size after Retry storage. Pilot warning PNG SHA-256 `ae9cbc852a547fcec591bb26200dc44448328be3a647e58d1112cd5c70cd41bf`. The rebuilt renderer (receipt `4ce81f343dfb4636bd22d000eb44fea4`) passes the isolated Electron replay. At the usual window size, the round panel refits from 504 px to about 446 px during the warning. Retry storage clears the warning and restores the 504 px panel. At 320×380 both Setup and Stop remain fully visible with a warning in the framed and fullscreen presentation. The isolated X server leaves the window size unchanged when full screen is requested. A second replay resized the window first and verified the actual fullscreen presentation at 1599×999. Both controls and the warning were fully visible in the large window and fullscreen. Compositor-driven resizing on a physical monitor remains unverified.

| Rebuilt state | PNG SHA-256 |
| --- | --- |
| Warning at usual window size | `e2d981eb4c8fbb9552f8407ce3f77a683392a4bd510ccdfcf00dac38157d0ee1` |
| After retry | `670e612e2ef4881f9a05459eb071e2cfdeeb721d84d6f5c1efcf0fbf650d117a` |
| 320×380 window | `caa3f57ad51476150cd20b8fc55e4085f4cca8ddd6559a6a14e48bdf4374db6c` |
| 320×380 fullscreen presentation | `47fb135e203f43c355ffb6c2dd211956f5a610611ea1970c23183be342a606ff` |
| 1599×999 window | `332be7ca5c1e77fb9443f73cfaf617101ad878c6fd1fbc3fd387c646b181b85a` |
| 1599×999 fullscreen presentation | `14b9874c254db1108cc4099212d2e8bdb6fa9595958a8a6a956ab7440982d51a` |

## Compact job-state text in the desktop renderer

The Linux Electron desktop main process loaded the rebuilt qualification renderer through its normal application protocol. It used fresh application settings, a headless display backend, and the isolated loopback controller fixture. Selecting the 256×144 preset through the desktop settings bridge yielded a 256×144 engine viewport. Both “Reported job state” and “unknown” were painted on one line and remained visibly complete in the scaled scene capture. Back and Stop also fit. Screenshot PNG SHA-256 `c95f10e3f780af4f53aeb2abec55885a3a164e2926a8aba6bbe949add57f5431`. This run checks the renderer in the desktop app, while physical compositor behavior and the installed package remain unverified. No control was activated. The [isolated browser comparison](../plotter/job-review.md#isolated-browser-measurement-comparison) supplies the matched baseline.

## Settings labels at narrow window sizes

The 620 px renderer hid every section name and the connection status. The native Settings minimum is 700×480, which also fell into the icon-only layout. The compact navigation now shows the same section names and connection status as the full-width layout. Its sidebar uses 140 px at widths through 760 px.

The production web build passed in ni-build receipt `74294acc9bba4eadbd697d50f1b51da1`. Chromium used the desktop Settings renderer with a simulated bridge. All eight sections opened at 620, 700, 760, 761 and 940 px, with 480 px height at the native minimum and 700 px at the other widths. All 40 captured views had zero horizontal overflow at the document, shell and content boundaries. The selected section, section names, connection status and Done action remained visible. The 700×480 Connection capture SHA-256 is `69e7264457fe8a7c1c0c6162540aee242fae1a278de59bcb95f662a295848e82`. Native window manager behavior was outside this replay.

At 700×480, keyboard activation opened Appearance and About in all four shipped themes. The selected section exposed its current-page state. Computed text contrast for the section labels and connection status ranged from 5.82:1 to 13.53:1 across normal and selected states.

## Serial device chooser routing

Headless Electron with a disposable profile exercised the desktop session’s serial chooser callback with synthetic ports. With no ports, it opened the no-device message and returned an empty selection. With two ports, the menu identified both and offered Cancel. Dismissing it returned an empty selection. Choosing the second port returned only that port and remembered exactly its identifier in Settings. The replay replaced the native menu and message-box presentation with test doubles. No machine commands or physical port opens occurred. The later [operator workflow qualification](../../plan/2026-12-02-operator-workflow-coverage.archive-part-3.md) replayed synthetic cancellation and permission denial in the native Electron Connection settings window at 700×480 and 940×700. Both outcomes preserved the generation and baud fields, opened no port and supported a keyboard retry. Visual inspection confirmed the complete denial message at the native minimum. Native chooser and permission prompt presentation and actual device selection remain open.

## Context menu keyboard focus

Headless Electron opened the real panel context menu through the application gesture at 256×144, 360×360 round and 800×480. The old renderer lost browser focus in the menu and after return in all three cases. With the verified renderer from ni-build receipt `94371890875843b7a94f4bc7af8fa268`, focus stayed within the menu and Escape returned both the engine focus indicator and actual keyboard focus to the same Home button at all three geometries.

### Native menu inventory

The host registers one main window and two named child windows in `desktop/src/main/main.ts`. `web/src/desktop/DesktopApp.vue` mounts Controls and Settings; `SettingsWindow.vue` defines eight operator pages. The eight-section compact renderer replay covers opening each page. The remaining page-level interaction evidence is tracked below.

| Settings page | Reviewed evidence and remaining acceptance |
| --- | --- |
| Interface | Native storage warning and Retry. The default Printer demo loads from Settings, and the screen graph supports keyboard open, empty search and Escape with focus restored. The native context-menu Reload interface command reloaded the selected Printer demo and its graph reopened with populated routes. Native local-folder import passed using the machine-free navigation tutorial package. Its graph switched to the Preparation tools route and marked it current. The native menu then showed Imported package and an enabled Reload interface action. Invoking that action left the Preparation tools route selected; the renderer explicitly ignores the command for imported packages. The desktop command now selects the active stored package through the host package API. The production renderer built through ni-build (receipt `6f4233bae44f4a3f9fc39709e96edf51`), with 411 tests and 134,432 assertions passing. An isolated Linux Electron replay confirmed reload returns the imported package from Preparation tools to its entry screen and reports success. A malformed manifest injected into the isolated profile raised an alert without losing the active route. Restoring the fixture and retrying cleared the alert and reopened the entry screen. The Printer demo reload and graph reread also passed on this artifact. A one-shot storage index read failure in the isolated desktop profile produced a graph alert. Keyboard Retry restored the routes and moved focus into the search field. |
| Display | Native Size menu and keyboard-driven compact/round preset changes verified, including retained round layout and main renderer geometry. Native compositor focus return on closing Settings remains unverified. |
| Connection | Native malformed and valid simulated profile, and serial chooser; live device behavior is separate. |
| Appearance | Compact renderer keyboard and stock theme checks; Light theme, density, sound preference and volume persist across an isolated native restart. Audible playback remains unverified. |
| Input | Native ordering, safe tester, invalid-draft rollback, Favorites capacity across restart, and distinct unreadable and unsupported Favorites alerts verified. |
| Simulation | Native Electron opened Settings from the panel, applied Mill / router, showed the simulated indicator and selected Spindle, then restored Automatic detection. The network simulation’s Reset simulated settings action leaves Connection fails selected. Review the reset wording and outcome before accepting this workflow. |

| Window | Native persistence across restart; verify compositor behavior and actual fullscreen transitions. |
| About | Compact renderer keyboard and theme checks, native About dialog, empty and populated diagnostics, and native runtime reload verified. Developer tools dispatch reached the main renderer. Visual Developer tools opening remains open. |

The shared preview reset now restores the Normal network condition in the same transition as resetting saved settings. The existing defaults-and-storage regression asserts this outcome after setting Connection fails. Isolated Chromium also reproduced the prior behavior at 320 CSS pixels after selecting Connection fails and clicking Reset simulated settings. The production renderer build, browser-platform tests and fixed-result Chromium and Electron replays are pending.

Isolated Linux Electron Settings → About showed the Electron and Chromium version fields. Enter expanded Diagnostics to show the empty-session message and collapsed it again. Activating Reload interface runtime reloaded the main renderer document through the native bridge, removed an in-memory marker from the old document and recreated the Settings action. The main and child windows reported no page errors.

The About Developer tools button invoked `toggleDevTools` once on the main renderer through the production preload and native handler. This was captured by wrapping the actual method and forwarding the call. The headless display did not emit an opened event, and `isDevToolsOpened` remained false. A visual tools window needs verification on a desktop display.

A separate isolated restart with an unsupported Favorites record produced one real startup diagnostic. Keyboard expansion of About → Diagnostics showed the settings service, restore operation, preservation message, error code and occurrence count. The empty-session message was absent and the database readback matched the original fixture. The first attempt timed out opening the headless Input page to seed the fixture. The retry wrote the same fixture through the isolated main renderer before restarting.

In isolated Electron Settings → Appearance, selecting Light, entering density 1.4 and volume 0.45, and enabling Sound yielded those exact stored values. All four controls showed the saved values after a full Electron restart. The first attempt timed out waiting for the saved status. A fresh replay passed with the same renderer and unchanged application source.

In isolated Electron Settings → Display, Enter selected the 256×144 compact preset and left keyboard focus on its button. The round controls disappeared and the main renderer changed to rectangular geometry. Enter then selected ESP32 round, restored the saved Safe square layout, and returned the main renderer to 360×360 round geometry. Corner markers were disabled in Safe square. Done left the main renderer on the selected round geometry.

The display window owns the panel menu. Settings child windows expose a separate text-edit menu when a field is editable or has selected text. The Smoothie Control desktop menu source and window registration resolve the following states and destinations.

| Surface | Destination and state to verify |
| --- | --- |
| Status header | Starting, no interface loaded, selected interface and current connection text. Both rows are informational. |
| Settings, Controls, Connect | Open the Settings or Controls window and select Connection when requested. |
| Interface | Current selection, empty catalogue, change interface, Browse and import, and Reload interface. |
| Display and Theme | Display groups and checked selection; More display options opens Display settings. Theme lists the available palettes and marks the active one. |
| Size | Seven scales, Fit to screen, and a disabled wheel-zoom hint. Verify selection and resized bounds. |
| Window | Always on top, title bar, shadow, one of four opacity values, full screen, remember position, center and minimize. The drag hint is informational. |
| Application | Open settings folder, Developer tools, About and Quit. Run any state-changing checks in an isolated app instance. |
| Settings text selection | Cut, Copy, Paste and Select All. Verify enablement, focus and draft retention with disposable text and clipboard fixtures. |

The three-geometry focus replay above covers opening and dismissing the root menu. The table records the current source inventory. Separate submenu and settings-selection evidence is required wherever the window review does not already record it.

An isolated headless Electron check confirmed that the retained main-process bundle builds the Interface, Display, Theme, Size and Window entries through the real context-menu handler. The run intercepted native popup painting to inspect the generated menu. The static size list contained seven percentage choices. The startup scale is 140%, as defined in the current settings defaults. A corrected replay passed: it found all fourteen startup root entries, all seven fixed scale choices, four opacity choices and the disabled wheel hint. No fixed scale is marked at 140%. This leaves the current scale invisible in the native menu when it falls between presets. Review a visible current-scale label that preserves the fixed choices and Fit to screen. The web renderer was still loading, so populated theme and submenu interaction coverage remain open.

The Size menu source now presents the current percentage as a disabled readout when none of the seven radio choices matches. It uses the same rounded percentage as Display settings and the same matching tolerance as the existing radio choices. This keeps the Size entry stable, preserves the existing preset actions and gives Fit to screen and wheel zoom a readable result. The isolated Electron assertion against the retained pre-change executable failed specifically because the 140% readout was missing. The regression probe can launch a returned desktop bundle from an isolated app directory. The 150% negative control passed against the retained build with only the 150% radio marked and no custom readout. The remote job needs to run the desktop bundle and type-check scripts and return both main and preload outputs. The remote desktop bundle attempt (dispatcher receipt `7198f975a3024159a490e5188162ffb6`) ended with exit 75 when its SSH preflight returned 255. The compiler and type checker did not run. The fresh build and Electron replay of default, preset and Fit values remain pending.

The retained Electron bundle opened a Settings window through its named popup handler in a disposable profile. A synthetic context event on ordinary unselected text opened no menu, while editable content and selected text each produced Cut, Copy, Paste and Select All for the Settings window. The replay intercepts menu painting and verifies the main-process routing and roles. It does not exercise native clipboard behavior, individual command enablement or draft retention.

A second headless Electron replay supplied the focused editor's available actions through the production context-menu event. The previous menu enabled Cut, Copy and Paste with no selection and an empty clipboard. It also enabled Cut and Paste for a read-only selection. The menu now uses the renderer's flags for each command. The type check and production bundle build passed through ni-build (receipt `70015630fa094da6a9a645440baaf8d1`). Both menu sources match the receipt. The returned bundle passed all four editing-context cases.

An actual secondary click in the isolated Settings text field then exercised Copy, Cut, Paste and Select All through the native menu roles. Copy preserved the draft and populated the clipboard. Cut emptied the field, Paste inserted the disposable replacement, and Select All retained keyboard focus and selected the entire new draft. Paste was unavailable with the empty clipboard. Cut and Copy were unavailable after the field was emptied. The headless run recorded real clipboard operations with intercepted popup painting. The native compositor's rendering of the menu remains open.

The recovered remote dispatcher reached the desktop type check. The first run exposed the missing standalone desktop dependency install. The next run installed both locked projects and found that the union of four event names did not match Electron’s individual listener overloads. Registering those same four events individually retained their actions. The final desktop type check and both bundles passed through ni-build (receipt `e7c2afb968884466b3a87c6adee9c1ad`). All desktop snapshot input hashes and the returned archive matched.

In isolated headless Electron, the rebuilt main and preload bundles opened the real Size submenu through the native host context-menu handler. An injected 720×720 work area and 360×360 display report resolved headless display constraints. A 140% setting showed the disabled current-scale readout. Activating 150% selected only its radio and removed the separate readout. Activating Fit to screen saved 1.827777… and displayed a disabled Current scale: 183%. Readback used the production settings bridge. The test intercepted popup painting and did not verify native menu pixels, a desktop compositor work area or physical inputs.

### Window settings across restart

The verified desktop main and preload bundles saved title bar, opacity, always-on-top and position-memory settings through the production preload bridge. The disposable profile file and a second app instance agreed on all four values. The headless display fixture clamped a custom scale to its minimum, so scale persistence across restart remains open. The restarted browser window reported default opacity and stacking under the headless backend despite the persisted preferences. The production preload subscriber received the expected ordered state after synthetic enter-fullscreen, blur, focus and leave-fullscreen native events. This verifies event forwarding. Desktop compositor behavior and actual fullscreen transitions remain unverified.

The Simulation reset regression passed in the full browser-platform attempt (301 passed, four failed; ni-build receipt `fbf7295240384f4fb2f544e87cdaba01`). The snapshot omitted the shared Python YAML scalar helper, which prevented two Wi-Fi test files from loading. Two Printer demo integration assertions still expected the old filament alias arguments. The retry includes the helper and verifies the authored history return argument for both aliases. Mounted verification awaits the rebuilt artifact.

The next attempt passed 408 tests and continued to pass the reset regression (ni-build receipt `37f1244920e84326a40546c83010effc`). It uncovered one missing firmware header input for the Wi-Fi scan capacity check and two further assertions that still expected the old Printer Move axis alias arguments. The full retry includes the native header and checks the authored history return for all five aliases.

The source-matched production build passed all 411 browser-platform tests with 134,429 assertions (ni-build receipt `e4a60e267cf4487098d09161e1717317`). Dispatcher cleanup and the returned renderer archive digest were verified. Mounted Chromium at 320, 390 and 1280 px restored Normal from both Connection fails and Internet offline, cleared the simulated network state to No network chosen, and reported no page errors. In isolated Electron, the live Settings window applied Mill / router, restored Automatic detection, then restored Normal from Connection fails. The replays used simulated controller and network state.

The rebuilt Favorites renderer produced “Saved favorites use an unsupported version. Their data was preserved.” in native About → Diagnostics after startup, with one occurrence and the version-specific error code. The byte-for-byte fixture readback still passed. The first run raced initial browser database schema creation; the successful replay waited for the settings store before staging the record.

A separate desktop startup timing check opened Settings and imported before the initial built-in package had settled. The native menu reported the imported package and the graph showed its Preparation tools route, then Universal replaced it. Waiting for the initial Universal screen made the reload test deterministic. A controlled replay held the startup asset fetch, completed the tutorial package import, released the fetch and observed Universal replace the import. The startup fallback now checks for an active or pending selection after the fetch and releases its unused package source. The production renderer passed all 411 browser-platform tests with 134,432 assertions (ni-build receipt `f9aa9c786ec345cf9fa02935eb75bcee`). The matched Linux Electron replay confirmed that releasing the default fetch left the imported tutorial active, persisted its desktop selection, loaded its two graph routes and restored it after restart. The default Universal startup, Printer demo reload, and imported-package reload success, manifest failure and retry also passed on this artifact.

A follow-up restart used the same ni-build main and preload bundle with Electron's headless display set to 1200×900. Electron reported that work area and kept a custom 137% scale through the settings bridge, disposable profile readback and a second app instance. The two bundles still match the archive in receipt `e7c2afb968884466b3a87c6adee9c1ad`. This closes the custom-scale persistence check under headless Electron. Native menu painting, window stacking and opacity on a desktop compositor remain open.

### Native Size and Opacity menus

The matched desktop type check and production bundle passed through ni-build (receipt `74339b533ba44cd2b466d81cd4e6b4d4`). Electron on an isolated X11 desktop painted the saved 137% size and 82% opacity as readouts. All seven Size presets and four Opacity presets were enabled, with no preset selected for either custom value. Native keyboard actions applied 150% size and 75% opacity. Reopening each submenu marked only its active preset. Settings and Controls each opened by keyboard, and closing either restored focus to its title-bar button. The window manager reported that the panel was above other windows. Linux panel transparency and Opacity slider acceptance are tracked separately.

The populated Display menu exposed a separate native rendering defect. The isolated desktop painted ESP32 round, 144p compact and Square 720 as selected simultaneously. The Electron menu reported only ESP32 round as checked. Each separator began an independent native radio group. Display items now use explicit check markers derived from the one saved display ID. The catalogue groups, preset actions and More display options entry are preserved. The source-matched rebuild passed the desktop type check and production bundle (receipt `4f70d795de314e489294b8957fbb9f8b`). Isolated Electron showed only ESP32 round checked. Keyboard selection switched to the 144p compact preset, resized the panel, and reopened the native menu with a single check on 144p compact.

The same isolated desktop verified both F11 transitions in the renderer, Electron and the window manager. F12 emitted Electron's developer-tools-opened event for the panel window.

### Linux panel transparency and Opacity label

The native Electron opacity property stayed at 1 on Linux while the saved setting was 82%. The Linux renderer now applies the saved value to the panel, including its title bar. The Window settings range initially had no accessible name because its nested percentage output took the label association. The explicit label association now identifies the Opacity slider. The source-matched production renderer passed all 411 browser tests (receipt `45c933f5a751470297c7d5ea6e43821e`). Isolated Electron found the slider by its accessible name, used the keyboard to set 50%, returned focus to the main panel when Settings closed and restored 50% after restart.

Pixel comparison exposed the page-level background behind the panel content. It made an opacity change dim the panel against its own opaque page. The desktop-only root background now clears along with the body in the main window. The physical screen remains outside this software compositor check.

The production build with the transparent root matched all three changed renderer sources (receipt `050f413482d34c389764d1ee7237b419`). The isolated Electron replay again passed keyboard adjustment, focus return and restart. A root screenshot comparison found 82,261 of 82,326 panel pixels within two channel values of the expected half-opacity blend.

### Connection editor and Settings stacking

The painted Connection editor menu showed Cut, Copy and Select All available, and Paste disabled with the isolated clipboard empty. Keyboard Copy placed the selected controller URL draft on that clipboard, retained the field value and kept focus. No connection attempt was made. With the panel pinned, the capture also showed it covering the middle of Settings. The Settings window now declares the panel as its native owner. The matched build passed the desktop type check and production bundle (receipt `18ef2b59a5f64ba1b437b42a13521563`). The window manager reported Settings above its pinned panel and confirmed the ownership link. The rebuilt capture showed the unobscured Connection form, and the same native Copy and focus checks passed.

Settings and Controls also passed keyboard entry, native close and return to their original title-bar controls on the rebuilt bundle. Fullscreen and Developer tools replayed successfully with owned Settings.

The Interface submenu had shown Printer demo selected while the active native menu header correctly reported Imported package. The screenshot and the saved package state agreed that the import was active. When the current package is outside the built-in choices, the submenu now shows the active label and leaves built-in choices enabled as ordinary actions.

The updated main and menu sources matched the returned bundle (ni-build receipt `9068b3b531ab49fc9b9526c29c26d06b`). An isolated Electron import confirmed the native submenu painted Imported package above the twelve unmarked built-in choices. Keyboard selection switched to Printer demo and reopening marked only that package. The replay used the shipped Navigation example and a disposable profile.
