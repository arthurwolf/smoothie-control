# Browser preview toolbar and display selectors

Reproduced in the production browser entry point from the existing qualification bundle. At 390 px on the round preview the Round layout select covered the Display size control. The Display size select's center hit the overlying control. At 320 px, the round toolbar exceeded the page width and the rectangle's Fit button overlapped the Display size select.

The browser host stylesheet let the display wrapper shrink independently of its select. The shared host toolbar now wraps whole groups, preserves the display selector's intrinsic width when a row wraps, and lets the round-specific group wrap internally when the row is especially narrow. Panel geometry and settings bindings are unchanged.

Replayed the actual browser DOM with the current stylesheet applied to the prior built app. Checked relative bounds of every button and select, the Display size select center hit, and horizontal overflow for both the round and compact rectangular settings at widths 320, 390, 479, 480, 481, 768, 849, 850, 851, 1024, 1099, 1100, 1101 and 1280. Twelve baseline rows had overlap or overflow. All 28 candidate rows passed. The 390 px visual comparison shows separate readable selectors and a taller toolbar with the same controls.

| 390 px round toolbar | PNG SHA-256 |
| --- | --- |
| Before | `523b0701708d9d17c893ab4354c2a8cecd9cbdac26e258a36c68e759a2627e89` |
| Candidate stylesheet | `ade7cde716d43a94e4df5b3716430df851956008ec3451323bc71fd679db21bf` |

The rebuilt production entry point passed the same 28 width and shape checks without stylesheet injection (build receipt `a495eafaec7741a6a8637071841e6ff6`). The native select responds to keyboard choice. The rebuilt 390 px round toolbar PNG SHA-256 is `70e7f3187e0cc5185740dbcaa03831134f1443bbed90aa227c07bdb236881387`. The initial workspace render at 390 px confirms disconnected onboarding and a disabled Screen graph control. After selecting the printer interface, the toolbar controls remain distinct and the loaded workspace has no horizontal overflow. The graph's populated, alarm-filtered and empty-search states rendered. The empty search shows “No matching screens” with the filter and zoom controls visible. At its initial 8% fit, the full 201-screen graph is too dense to read on the mobile viewport. Search and the route list are the readable navigation surfaces at that scale.

Replayed at 390×844 and 1280×900. Both widths fit the workspace with zero horizontal overflow. Captured the loaded workspace, Setup, and the populated, filtered and empty-search graph. At both widths the first Escape clears the browser's populated search box, the second closes the dialog, and focus returns to Screen graph. Setup's appearance controls and permission checkboxes fit at 390 px. No connection or permission was changed.

At 1280 px the filtered diagram remains very dense even though the route list correctly finds the alarm screens. Fit all stopped at 8% and cropped the 201-card Printer map by 103.5 px at each vertical edge on mobile and 6 px on desktop. Fit all now uses the actual viewport limit and lets interactive zoom reach the fitted scale. The rebuilt 390 and 1280 px scenes have zero card overflow, and zooming in and back out preserves the full fit. Current screen still centers the card within 2.1 px on both axes. The desktop replay also verified focus restoration after using Close. Error-state workspace inspection remains open.

| Rebuilt Fit all graph | PNG SHA-256 |
| --- | --- |
| 390×844 | `46dac551ce93a143aba9c27b253864012028d69a1cea84f9d26f91be4bf8e939` |
| 1280×900 | `b63edcf5b0082aeba9373dd36b99b2124e7d81ac9b5a5a0238814361199e117c` |

The production source with the graph repair also passed all 6,722 browser qualification checks across 11 families with zero browser errors and zero failures (build receipt `63d5cf51ee5c40148ee47231f360b945`).

| Capture | PNG SHA-256 |
| --- | --- |
| 390×844 Setup | `7d1e6b865e9ad63c070e3e6e08a32b1bb743bb6d9f7680bb73c31de95d10fa6e` |
| 1280×900 Setup | `f0eb9cad70e555a40b26c6d08cbfd71a88c67165b067d60ee1dca8968be5f165` |

The later production receipt `422886d033aa417389bb3e05852e1ab8` also passed all 28 toolbar checks on its shipped stylesheet, including the three neighboring widths at each of the 480, 850 and 1100 px host breakpoints. Opening Setup fit the page at all fourteen tested host widths. No toolbar controls overlapped, Display size received the hit at its center, and Chromium reported no page errors.

The production browser also rendered the loaded Printer demo in all sixteen selectable browser presets at 390 and 1280 px. Fit and 100% passed all 64 cases with the expected runtime scene dimensions, selected zoom state and no page-level horizontal overflow. Firmware-only panel profiles retain their separate acceptance.

### Keyboard route selection

The production graph opened with search focused at 320, 390 and 1280 px in Chromium. Filtering for alarms exposed two matching route actions and zero duplicate diagram cards in the tab order. Enter on the exact `alarms.yaml` result highlighted the current route. Escape closed the dialog and restored focus to the launcher. Diagram cards retain pointer click handlers. The production web build receipt is `d2b89b7c4b7d4149854b91971776598b`.

A second replay at 390 and 1280 px checked the empty-search message and selected the exact alarms diagram card with a pointer. The current route changed and Close restored focus to the launcher at both widths.

The Printer graph exposed its loading status before the first graph card appeared at 390 and 1280 px. At both widths Escape closed the loaded graph and restored focus to the launcher.

A separate two-file package imported into an isolated Chromium session contained a valid Home and an action pointing to a missing YAML route. At 390 and 1280 px the graph showed one note naming the missing target. Enter opened and closed the notes disclosure and Escape restored focus to the launcher. The fixture used local files and did not connect to a machine.

At those same widths, downloading Home from the graph produced `home.yaml`; the downloaded content preserved both the screen identifier and the authored target. An isolated Chromium fixture returned one explicit listing failure from the graph service, then delegated the retry to the actual service. At 390 and 1280 px Retry built the graph and Escape restored the launcher, but activating Retry by keyboard left focus on the document body. The component now moves focus to the persistent search before removing the retry button. The rebuilt production web host passed at both widths. Keyboard Retry restored focus to Find a screen while the graph loaded, the alert cleared when the graph appeared, and Escape returned focus to the launcher. The production build and returned archive digest were verified from ni-build receipt `f894af020d064784b6cb344701870eef`.

## Browser startup failure

Chromium at 320, 390 and 1280 px reproduced the shell showing Setup, Printer demo, preview controls and simulated input after the application constructor returned an error. The fixture injected an invalid startup clock once per fresh browser context.

The browser now announces the startup failure, exposes the original detail and offers a keyboard-reachable Reload page button. Workspace commands wait for an application instance. The production renderer built in ni-build receipt `2b8888684e8c4d11896a6912b25ac3eb`, with the exact `App.vue` digest and dispatcher cleanup verified. The three-width replay found only Reload page in the failed state, with visible text and at least 44 px of target height. Tab focused it and Enter reloaded the page, restored the workspace and Setup, and dismissed the alert. All requests stayed within the isolated test server.

The same artifact passed the three-width serial and WebSocket refusal replays. Serial refusal produced one occurrence with the confirmed no-commands-sent wording. Two refused WebSocket handshakes sent zero bytes and left no restart marker. The successful simulated handshake still wrote the marker.

The desktop host has a separate construction-failure presentation in `web/src/desktop/DesktopApp.vue`. Previously it showed an Open settings action while the application instance was absent. The browser replay above does not exercise that desktop path. The older browser build receipt is no longer available for a current source-digest comparison, so its replay remains historical evidence.

A later production browser build (receipt `511eeb1e56904903ac46d9b720bfed80`) matches all 149 retained manifest entries under the web source, browser platform source and generated engine directories, including the current `App.vue`. This provides a current build artifact for the startup replay. It does not itself verify the failure interaction.

The current build passed a refreshed Chromium startup replay at 320, 390 and 1280 px. A synthetic invalid clock triggered the startup alert once in each fresh session. Tab focused Reload page, Enter reloaded the page, and Setup returned with the alert dismissed. No page errors were recorded.

The desktop panel now offers Reload panel after construction fails, which retries startup in the same window. A production renderer build passed with the current desktop source (ni-build receipt `4b4a99c59ef54509b7190f4944ec3a8e`, including 15 host-preview tests). A headless Electron replay injected a one-time invalid clock, observed the failure and Reload panel, then activated it and waited for the runtime scene to return. This checks the desktop recovery path with isolated profile data.

A follow-up desktop replay using a saved long-bar landscape preset focused Reload panel programmatically and pressed Enter. The failure screen did not clear within 30 seconds because the panel control adapter captured Enter. The button now opts into the existing local keyboard handling. The rebuilt renderer passed 15 host-preview tests (ni-build receipt `c7865faf57df48e59fd9ea474309ee6c`, matching current desktop source). Repeating the same focused Enter interaction restored the runtime scene. Pointer activation passed at the default display. Visible focus and traversal from Tab remain separate checks.

A subsequent isolated Electron replay reached Reload panel by repeated Tab presses and restored the runtime scene with Enter on the saved long-bar landscape preset. The headless screenshot returned a blank 1×1 image, so it does not establish visible focus or actual window geometry. Those visual checks remain open.

Computed styling in that replay gave the focused button a solid 2 px outline, but Electron reported a 1×1 viewport and scaled the panel to 32×8.6 px. The resulting geometry cannot represent the configured panel. Use a display-backed or suitably sized virtual display to inspect focus and clipping before accepting the visual layout.

A 1920×1080 headless virtual display exposed clipping in the saved long-bar landscape preset: the mark and reload button extended beyond the short panel. The short desktop layout now reduces spacing and hides the decorative mark. The rebuilt renderer passed 15 host-preview tests (ni-build receipt `eff254060e08495b83d4db0b2ec2a5b4`, matching both changed source files). The repeated Electron replay reached Reload panel by Tab, showed a visible focus outline with the message and button within the panel, and restored the runtime scene with Enter. The captured panel was scaled to 392×105 px within a 420×460 window.

The same build also passed the 256×144 compact preset in the virtual display. The inspected capture shows the complete failure message and focused Reload panel button within the panel. Tab reached the button and Enter restored the runtime scene. The panel was rendered at 256×144 within a 284×206 window.

At the 360×360 round preset, the inspected virtual-display capture shows the complete failure message and focused Reload panel button inside the circle. Tab reached the button and Enter restored the runtime scene. The panel was rendered at 360×360 within a 388×422 window.

A synthetic long error on the compact preset previously clipped the heading and reload button. The short layout now keeps both visible and allows the error text to scroll. The text is keyboard-focusable and retains its local keyboard input. The current build passed 15 host-preview tests (ni-build receipt `5627223e08ae4426b23c1197eb89670d`, matching both changed source files). In a virtual-display Electron replay, End scrolled the long error, Tab reached Reload panel and Enter restored the runtime scene. The inspected capture shows the heading, scrollable text and focused button within the panel.

The same synthetic error fit without scrolling on the round preset in a virtual-display replay. Its inspected capture shows the full text and focused Reload panel inside the circle, and Tab followed by Enter restored the runtime scene. A first assertion expecting scrolling failed because this text did not overflow at that geometry; the follow-up checked the rendered content and recovery instead.

A fivefold longer synthetic error did overflow the round panel and clipped the reload action. The round layout now constrains the text to a scrollable area with a circular inset. The current build passed 15 host-preview tests (ni-build receipt `3101f888955445dfb4a71835bc2bfd80`, matching the changed stylesheet). In the repeated Electron replay, End scrolled the text, the inspected capture showed the heading and focused reload button inside the circle, and Tab followed by Enter restored the runtime scene.

A fivefold synthetic error also clipped the heading and reload action on the portrait long-bar preset. The shared desktop failure layout now constrains the message and keeps the heading and action from shrinking at every shape. The current production build passed 15 host-preview tests (ni-build receipt `be5e689dd82d43cb836393810a3ad514`, matching both desktop source files). In isolated virtual-display Electron replays, the portrait message scrolled from 0 to 794 px, the inspected capture retained the heading and focused action, and Enter restored the runtime scene. Compact and round replays also restored the scene; the round message scrolled from 0 to 378 px. These are simulated startup failures, not physical panel acceptance.
