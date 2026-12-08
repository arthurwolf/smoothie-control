# Printer demo — Wifi

## Browser network commands

The original production Chromium host left the simulated connection active after pressing Disconnect. Its settings handler also rejected Connect and Test Wi-Fi as unknown commands and refused the empty network name sent by Forget. The host simulator now owns those transient commands and accepts an empty name just as the firmware settings store does. Disconnect leaves credentials saved, Connect resumes the simulation, and Test Wi-Fi reports a simulated result that is cleared when the network changes. It never uses the operator’s public IP.

The production rebuild and all 15 host preview tests passed (ni-build receipt `1dcf6b73afe84438bcc85a2258853202`). The results cover reconnect, credential clearing, offline testing, stale result cancellation and coexistence with the ISS feed. The scan-selection test now enters through the active Wi-Fi screen and verifies the authored Back transition. Chromium passed Disconnect, offline Test, Connect, online Test and Forget on the authored demo form at 256×144, 360×360 round and 800×480 with all external requests blocked.

Headless Electron used the same rebuilt renderer and entered the shared Wi-Fi form through the installed Universal interface. It scanned and selected the simulated Guest network, disconnected, tested offline, reconnected, tested online, and forgot the saved network at the same three sizes. The desktop runs used disposable profiles and the host simulation.

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/wifi.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `daebfab29f4bbc34a899de87c86772f1e3c136c097af5d030271f0c4530bf012`.

The network name and password placeholders sit against the upper-left border. The status and six actions fit. Check the masked and editing states separately.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

Both placeholders fit against the field edge. The first button row is only partially visible. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `e63f4f74741421cdf2db41c8372b2f2fcb416f69d7f686978c28c9022ce502dc`.

## Round firmware emulator

See [embedded printer demo navigation](round-emulated-navigation.md) for the current 360×360 no-SD framebuffer replay.

## Native rectangular and long-bar initial states

Rendered the current authored route from the native frame-dump runner with Material Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings.

| Viewport | Observation | PNG SHA-256 |
| --- | --- | --- |
| 600×450 | Both fields paint side by side with matching insets. At 600 px all controls and status fit. At 800 px the larger panel style puts Test Wi-Fi, Forget and status below the scroll indicator. | `5f4b5ab57acd86cf43264f80c8380d390702703210a4c1eaabc9e03cc83df154` |
| 800×480 | Both fields paint side by side with matching insets. At 600 px all controls and status fit. At 800 px the larger panel style puts Test Wi-Fi, Forget and status below the scroll indicator. | `1aa93c39428d712aee36f91272f12250d3afb2b4f1cb8760b99888e8d0667c36` |
| 640×172 | Both fields and the first action row fit. The footer and scroll indicator are visible. | `19425d2b1ee33f90bf3f4666e16c0397ab9d754cb3b8f5e2c7c0a79c37b08be8` |
| 172×640 | Both fields and all actions fit in a single column with wider vertical spacing. Footer icons and labels fit. | `85f6ff7cca3d94bbb1cdb825414bcf2bac9676cce2c8061a219c1a0858062d59` |

The [long-bar editor review](../host/entry-keyboard-long-bar.md) covers opening, typing and cancelling in both orientations. The portrait command labels break inside their individual keys. The landscape password is masked and cancellation discards both drafts.

The compact Wi-Fi name placeholder fits beside the keyboard hint. See the [shared gutter and Wi-Fi placeholder comparisons](../host/shared-key-hint-gutter.md) for the measured content box, native orientations and pack readback.

The disconnected native replay entered Wi-Fi from Printer Settings on both long-bar orientations. The radio-off state shows its status and editable fields in both. At 640×172 the list continues below the visible Wi-Fi and Scan actions. At 172×640 the actions and unavailable network details all fit. Neither replay selected a Wi-Fi action. The 640×172 and 172×640 captures have SHA-256 values `0cde0e63f8e8a459d514474d28a3adacbb1b61991652cf12fa090377b6c7f0c7` and `59de6909512f032232f4c0b43c841208ec635521b2a661cbc6ab517aa20624dc`. [Settings scroll and navigation](settings.md#long-bar-list-scroll-and-wi-fi-navigation)

At 640×172, the disconnected Material Dark native replay used wheel detents −2, −4 and +6 at (80,113). Scrolling first revealed Connect, Disconnect, Test Wi-Fi and Forget, then the entire network summary with Internet unknown. Back and Home remain stationary and legible. The first scroll frame differs in a few antialiased pixels within the Back arrow. The footer matches the initial crop at the end and after returning up. The partial Connect and Disconnect row at the upper boundary is a continuous-scroll edge, and the summary is fully visible at the end. Middle and end PNG SHA-256 values are `858267aaeea66b71176dbaa0394fc51d6eb0b3aac27dac74cdf5d4811d129dff` and `868eb7d02675f598581846d975e6fccb2be91d5d91776d5142dccad164b4537b`. No network commands were used.

The Light theme replay at 640×172 also shows the full radio-off summary after six downward wheel detents at (80,113). The status text, unavailable values and footer labels remain legible. Tapping Back at (160,154) returned to Printer Settings without selecting a network action. The initial, scrolled and returned captures have SHA-256 values `d3d7cd0353f70f61f4a5268598d6f8e0937182487bf567266440ef8fe0c28dd9`, `c7481ccfab16beb9b1d6523dca5be80311a6e6ffc1c6fcbd41e5bc3cc7013e09` and `f6abd6f7288334f0971d622babfa2bf2fec06b5d2717c297a0bb0402bdf2b96d`.

The offline capture combines “Wi-Fi: on” with “Radio off.” The native frame dumper loads the saved setting, which defaults to enabled, but its disconnected replay omits the network root. The authored status expression treats a missing root as `off`. These frames verify layout and Back navigation with unavailable telemetry. The actual radio-off and disconnected status labels need separate simulated-network replays with an explicit network root.

The Raspberry Pi native frame dumper replayed the authored shared Wi-Fi screen at 640×172 with `SC_HOST_TARGET=pi SC_HOST_EMULATED=1`, entering it from a fixture's Wi-Fi button at (80,30). With simulated network telemetry, the three isolated settings profiles show “Radio off” with “Wi-Fi: off,” “No network chosen” with “Wi-Fi: on,” and “Disconnected” with “Wi-Fi: on” and the saved name. The screenshots confirm that the conflicting labels above came from the missing-root fallback. Each replay reported zero failed reads and missing assets. PNG SHA-256 values in state order are `4998f9f51ded5dfb1fa2374242c9ff01f588af0d760c5d3b9df115db41f6b67f`, `860ce8f4658a93b21433b6f8754188797a42e4b3ae6ccd84be2e33049b982708` and `18f6d0a1cc974a0eb9fafedbe574f8b3d8f6637bda60c152d4588fa8968ebc17`. The fixture overlays its own theme. No network actions or hardware were used.

## Radio status and action labels

The demo author supplies both Wi-Fi forms. The regenerated demo and shared screens show “Status unknown” when the host omits radio telemetry and “Radio off” only when the host reports it. The button describes the next request, “Turn Wi-Fi on” or “Turn Wi-Fi off,” from the host's authoritative setting. The radio setting action keeps its existing command and identifier. The connection label stays next to its state indicator, and the signal bars move to the details section alongside the dBm reading.

Eight current browser captures covered both forms at 256×144, 360×360 round, 640×172 and 172×640. The 172-pixel portraits showed both full labels after the status row was simplified and sized for the narrow layout. Both catalogue rows were refreshed against the current source and image digests. All eleven bundled machine interface families reference the single shared form.

The ni-build receipt `af98ddbd27f54cb3802b487e6e445b0c` passed 21 tests with 253 assertions. The tests covered missing telemetry, explicit off, connected, independent settings updates, narrow-screen focus and simulated scan and reconnect. Both current form digests, the regression-test source and all ten returned screen packs across five targets matched the receipt. Physical radio interaction and current native rendering were outside this software replay.
