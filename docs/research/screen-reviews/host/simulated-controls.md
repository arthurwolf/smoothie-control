# Simulated Controls overlay

**Source** — `web/src/components/ControlsCard.vue` and `web/src/styles/shell.css`.

**Observation** — In the existing browser build, open the printer demo at a 1500×1100 browser viewport. With the Controls card expanded and Fit selected, switch to the 800×480 landscape or 1280×720 preset. The card lies over the right side of the rendered panel and obscures parts of Prepare and Settings. Collapsing the card and switching to 100% reveals the full action labels. The collapsed card still intrudes at the edge of the 1280×720 capture. The card's fixed positioning above the workspace is a likely cause. The small host viewport switches the card into normal flow, so the desktop threshold and setup state matter.

**Expected** — The simulated controls remain available while the rendered panel's full interactive area stays visible and usable. Check that both fit and actual-size presentation retain this behavior with Setup open and closed.

**Reproduction and repair** — The recovered browser bundle confirmed the issue with the 800×480 preset at 100% scale in a browser window 851×850. Pointer hit testing found the expanded card above Prepare and Settings on Status, four actions on Prepare, and six actions on Settings. Expanded overlap also occurred at width 1280. Collapsed and expanded cases were clear at widths 849 and 1500 in this fixture.

The browser host now places the card below the workspace in normal flow, matching the existing narrow layout behavior. On narrow hosts it uses the available width. On a wide host the card aligns to the right. The desktop popup still uses its own window rules. The layout leaves the card below the fold when the preview fills the window.

The same recovered bundle with the replacement source styles applied as a browser candidate passed all 24 hit tests across the three routes, four host widths and two expansion states. These captures compare the 851×850 expanded state with the same 800×480 preset. The production rebuild reproduced all 24 clean pointer checks across the same routes and host widths. The built qualification also passed all 80 Controls cases on CNC and Universal, across five window geometries, all four control schemes, and both expansion states. Every Back and Stop center hit the intended button. The qualification exited 1 on two separate graph inventory assertions. Build receipt `6b9b118053f2467a8195d71010d20788`.

| Route | Before PNG SHA-256 | Rebuilt PNG SHA-256 |
| --- | --- | --- |
| home | `14133e4fad0629dc2d55fb10072ccab770a02e94dcc7958b03c67b4b7acc2b01` | `a3a67760b9795fc3c20ad064bdc36078dfe7643e7a50c9ac2b2d7e13271c86eb` |
| prepare | `af60500720b6212d78475f50875012a9aacc9d45f680b5f8ac8f591471799500` | `5f2c7317c9dc3a5cc27ca2f3d09dc6e1049daed44144efa805507a2bd04b8e96` |
| settings | `3e9d54b03c34a6e39b5aa3cdbd27ee9cf27f677845bb0ac6cc7a938f9b8b3ddc` | `d9ec80d203a62718df5355cf92cc7febd3757fede3235e26da352beed3f3a2e2` |

Opening Setup and choosing Fit gave 24 additional clean pointer checks on the same three demo routes and four host widths. The desktop child window still needs verification in Electron.

The targeted browser qualification rerun passed 4,219 checks, zero browser errors and zero failures, including the corrected graph inventory and all 80 CNC/Universal Controls cases. Build receipt `396ce43ce5e44875ad39791b94bb1978`.

## Gamepad input in the browser and desktop hosts

An isolated Chromium replay with the production web bundle from ni-build receipt `1ee876962bd141be84af669ae5629727` supplied synthetic Gamepad API readings at 390×480 and 1280×720. Stick and button input left Setup alone while the toolbar held focus. With the panel focused, the stick advanced to the second action and the button opened its dialog. Disconnect stopped sampling, and Escape returned focus to the second action. Both runs reported zero browser errors.

The same current renderer in the isolated Electron application passed the stick, button and post-disconnect Escape journey in a 118×152 client window. These checks cover the real adapter and render hosts with injected readings. Physical gamepad and device-specific mapping remain open.
