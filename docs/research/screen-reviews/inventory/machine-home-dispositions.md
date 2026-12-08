# Bundled machine Home screens

Reviewed 22 current Chromium frames across eleven bundled machine interfaces at 256×144 and 360×360 round, using each interface’s default theme and a synthetic connected-idle fixture. The printer demo has its own [review](demo-initial-dispositions.md). The [browser ledger](current-browser-cases.tsv) records source and frame digests. The decisions below cover initial Home presentation on those displays.

| Interface | Disposition |
|---|---|
| CNC | Move Prepare, Files, Job and Move into the first long-bar view. Preserve X/Y readbacks. |
| Laser | Apply the same dashboard change. The door readback remains in the scrolling body. |
| Plotter | Apply the same dashboard change and preserve X/Y readbacks. |
| Lathe | Apply the same dashboard change and preserve X/Z readbacks. |
| Printer | Apply the same dashboard change and preserve nozzle and bed readings. |
| Marlin | Improve connection priority and suppress stale job readings on the Info screen. Keep Main menu and Tune visible before progress. |
| Smoothieware GLCD | Apply the same change to Watch, using the common authoring source. |
| Prusa | Keep the existing destinations. Fit the More controls link on narrow layouts with the visible label More and the full accessible name. |
| Universal | Fit Tasks, Files, Job and Move above the horizontal long-bar scroll boundary. Optional cards extend the round layout. |
| Universal Large | Apply the same change to the adaptive dashboard. |
| Universal Small | Apply the same change to the compact dashboard. |

Setup and Stop remained visible in every reviewed frame. An initial six-state replay found ten incomplete connection labels on Marlin and Smoothieware GLCD at 256×144 and 640×172. Both could display the last reported Alarm state and old job progress when disconnected. The replacement shows connection state first and clears the file and progress values until connected. Four fresh Chromium frames for the two changed routes show the status and both menu links. At 256×144 the complete progress readback can require scrolling when the job path wraps. The long bar can also scroll to progress. The two changed layouts preserve the authored Main menu and Tune targets.

The follow-up engine replay passed 264 frames across the eleven Home entries, four presets and six controller fixtures. For the two changed routes, all 48 expected primary status labels fit in their clips. The connecting, disconnected and error fixtures exposed neither the retained file path nor the old 42% reading. No diagnostics, unavailable machine-only controls or outbound machine requests were observed in the tested scenarios. This replay used synthetic measurement. Remaining themes, interactions, specific host and physical-panel qualification are tracked separately.

The two Home screens compiled into ten packs across five targets. Each returned artifact matched its receipt and embedded source digest (ni-build receipt `215d439a688e4ea9b2a579f8ecc57ab2`). The browser ledger reconciles 2,564 cases to 2,091 source documents with zero authored digest mismatches. The subsequent replay replaced both Home entries with 40 exact-preset geometry frames and 48 state frames. Matching the consumed and resolved source digests leaves 51,280 geometry frames and 61,536 simulated state frames across all 2,564 keys, with no reported diagnostic or action finding under those checks.

The shared engine also passed 320 directional inputs and 80 complete button journeys across the two changed routes and all 20 exact presets. Main menu and Tune each loaded their actual bundled destination. Activating the destination’s authored Back restored the original Home instance and the same focused control. Physical input and host-specific painting remain separate checks.

The Linux-native renderer exposed two limits in the previous layout. The horizontal long bar clipped both navigation labels, and the vertical long bar clipped the second line of Main menu. The shared authoring now places navigation ahead of file details and gives both links 36 px in the compact non-micro layouts. The short rectangular variant covers 160–240 px in height. Disconnected, Main menu, Tune, Setup and Stop were readable in the corrected horizontal render. Main menu and Tune also fit in the vertical render.

The receipt-matched Linux binary produced 48 current disconnected frames across six rectangular presets and all four bundled themes for both families. Asset and content loading passed in all 48. Visual inspection covered all eight corrected compact frames and the corrected Material Dark long-bar frames at native scale. Four corrected 640×172 native journeys opened the bundled Main menu or Tune screen by touch injection, then returned Home with Escape. Physical response and native round rendering remain open.

The other nine Home entries produced 27 current Linux-native disconnected frames in Material Dark across 256×144 and both long-bar orientations. Initial 640×172 frames for the five fixed-machine dashboards placed all primary routes below the fold. The three Universal dashboards clipped the second row. The revised 640×172 native frames show both action rows across those eight interfaces. The revised 172×640 Prusa frame shows the full More label. Prusa still scrolls to secondary actions on 640×172. On the fixed-machine dashboards, compact connection feedback takes precedence over the schematic and explicitly displays a lost or changing link.

The nine updates passed 180 exact geometry frames, 216 simulated state frames and 1,440 directional inputs. Eighteen fresh Chromium captures renewed the compact and round browser ledger entries. The merged matrices still account for 51,280 geometry frames and 61,536 state frames across all 2,564 keys. The nine screens returned 45 current packs across five targets. The eight non-Prusa sets match ni-build receipt `42f25f042e7045e4ba343b6cbc9999ff`. The final five Prusa packs match receipt `66ee236aabfa44c3b8649c751829bb5e`.

The nine Home entries passed 760 shared-engine journeys across all twenty presets. Each tested shortcut loaded the expected bundled path, and the destination’s authored Back restored the original Home instance and focused shortcut. The eight dashboard families covered Prepare or Tasks, Files, Job and Move. Prusa covered Print, Control, Settings, Info, Tune and More. Another 34 Linux-native 640×172 journeys injected touches on the first two Prusa links and the four dashboard links. Each loaded content and changed the header. Escape restored the original Home header pixel for pixel without a new content read. The fixture used no physical device. Browser and firmware host interaction, the remaining native theme and state combinations, and physical input remain open.

The native Prepare journeys uncovered a shared [preparation screen finding](machine-preflight-dispositions.md).

## Connection state and detected role

The Universal pilot reproduced an old Alarm displayed as the primary state while disconnected, connecting or in a transport error. On the 172×640 layout, the heading remained Universal for all five machine roles and a hybrid profile. The shared dashboard status now shows the connection state until connected. The narrow Universal heading uses the same detected-role binding as the other compact layouts. The wide Universal Large sidebar suppresses its status and job detail rows until connected, while keeping its navigation links.

The current state replay passed 305 cases across the eight affected families and five geometries. The three Universal families exercised all five known roles, a hybrid profile, loading, an unclassified profile, and transport transitions on the same screen instance. The five process-specific dashboards exercised connected and offline states. Updated replays verified that the old Alarm and job path did not present as current while offline, and navigation remained available. The runtime replay used synthetic observations and deterministic measurements. Physical input and actual controller transport remain separate.

The eight current catalogue pairs at 256×144 and 360×360 were refreshed with 16 verified Chromium frames. The original build supplied 35 current packs across seven families (receipt `1558db1ba901453fb19a848d4265bb54`). The updated Universal Large build supplied the final five packs (receipt `80e0023cab41450491cfb8c46846d512`). Target and source identity, compiled payload and returned artifact hashes matched.

The eight amended Home sources also passed 256 shortcut journeys across compact, round, long-bar and wide layouts. Encoder and synthetic touch opened each actual Prepare or Tasks, Files, Job and Move destination. The authored Back action restored the original Home instance. Encoder focus returned to the exact shortcut. No journey emitted a machine request. These replays used the disconnected fixture so setup and recovery could be checked without a controller.

The Universal Home layouts share stable identifiers for the Files, Job and Move axes shortcuts. A profile change can replace the visible layout while the operator is on Home. Synthetic encoder replay reproduced four Move axes focus losses on Universal Small at 360×360 round and 800×480. After regeneration, the three shortcuts passed 540 state checks across the three Universal families and five geometries.
