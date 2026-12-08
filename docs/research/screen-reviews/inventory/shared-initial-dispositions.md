# Shared screen initial browser dispositions

Reviewed the 256×144 and 360×360 initial Chromium frames at original pixel size using the [case ledger](current-browser-cases.tsv). All 42 image digests matched. The three Raspberry Pi-only screens share one byte-identical browser fallback pair, leaving 19 distinct pairs. Decisions below apply to these initial fixture states. Actual host capability, caller context and interactions retain their own acceptance checks.

| Route | Disposition in the initial browser fixture |
| --- | --- |
| Controller profile, Ethernet, Raspberry Pi Login | Keep the explicit Raspberry Pi requirement and visible Back in the browser fallback. |
| Display settings | Keep the two visible value fields and fixed Back. Timeout help and Sound follow in the continuous body. |
| Interfaces | Keep the empty list explanation and Back. |
| Local programs | Keep the unavailable state and readable Refresh, Review, Media and Back after the shared footer repair. |
| Mounted programs | Keep the empty state and readable Refresh, Import and Back. |
| Screen storage | Keep the visible unavailable action and Back. The explanation is in the scroll body. |
| Wi-Fi networks | Keep the empty list state with Rescan and Back. |
| Wi-Fi | Keep visible radio status, Scan and Back. The round view also exposes the credential fields. |
| Brightness | Keep the labeled current value and Back. |
| Contextual actions | Keep the populated list entry point. The reorder journey opened from its item-specific list and restored focus to that item. |
| Edit favorites | Keep the unavailable status and Back. |
| Favorites | Keep the empty state with a Settings hint and Back. |
| Special presses help | Improved the no-bindings state. Both sizes show an explicit status and Back. |
| Item help | Keep the explicit empty state and Back. |
| Machine controls | Keep the explicit empty state and Back. |
| Machine status | Improved alarm priority. The current compact and round browser layouts show the alarm before the routine details. |
| Reorder | Keep the populated editing flow. The replay verified move, Save and Cancel through the actual context entry. |
| Screen context | Keep the populated Machine status shortcut. The replay closed it and restored the caller’s focus and draft. |
| Special-press settings | Keep the visible control availability status and Back. The round body also exposes help. |

The Machine status pilot used the qualified browser engine and a connected controller fixture with one synthetic alarm. At 256×144 the alarm description has a 22.41 px text box and zero visible height. At 360×360 the entire 22.41 px box is visible. This reproduces the initial-load issue before any scroll input.

The shared source now places the alarm row first. The same compact browser fixture shows all 22.41 px of the X limit message above the routine information, and the round fixture still shows it in full. Both standard catalogue frames were renewed with their matching current source digest. The source passed 20 exact-preset geometry frames and 24 state-by-preset frames with zero diagnostics or action findings. The combined shared gesture build below qualifies the packed screen.

Special presses help now collapses the list and demonstration when no entries exist. Twelve direct-entry checks across four control modes and three viewports showed the full empty status. Twelve runtime-populated checks matched the prior geometry and content under the same profiles. In those populated compact and long-bar frames the list starts in view and the caption and illustration are below the scroll edge. The current compact and round browser digests are recorded in the ledger. Twenty exact-preset frames and 24 controller-state frames passed. The combined shared gesture build below qualifies the packed screen and the help regression.

Twelve simulated context journeys passed across 256×144, 640×172, 172×640 and 360×360 round. Screen context opened Machine status, displayed the full synthetic X limit alarm and restored the exact caller, focus and uncommitted value via Close. Item context opened Reorder. The fixture moved a list entry, emitted one correctly ordered edit on Save, emitted zero edits on Cancel, and restored the caller and list focus both ways. No machine or plugin requests were emitted. This verifies shared engine interaction on software fixtures. Device persistence and host gestures have their own acceptance checks.

Both shared-source replacements reconcile to the complete current catalogue. All 51,280 exact-preset geometry frames and 61,536 simulated controller-state frames match the consumed digests for all 2,091 source routes.

The combined ni-build qualification passed 25 tests and 158 assertions. All ten screen packs matched the two current source digests, five targets, receipt artifact digests and embedded integrity hashes (receipt `292f7f4c83e3485095c6bcfd2d72c7bf`). The first submissions omitted the bundled Light theme from their test snapshots. The corrected submission returned exit zero. The initial monitor result on the corrected submission was a false failure from looking for an unrelated pack path, which was corrected and checked against the returned artifacts.
