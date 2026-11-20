Superseded by docs/plan/2026-11-20-compiled-screens-plain-folders.md

# Bounded SD pass: current results

Started 2026-11-16 02:41:37 +0100; hard deadline 06:41:37. This is the execution record for `2026-11-16-sd-card-four-display-constrained.md`.

| Board | Current physical observation | SD screen/navigation acceptance |
| --- | --- | --- |
| Round 1.85-inch | Exclusive rescue status succeeded. First supervised read was pending during startup. Changed second attempt waited 65 seconds; SD reported ready but startup remained `rec_iface_begin`, `screen=none`, and the read was still pending at approximately 78 seconds. Returned to held rescue with zero failed attempts; released. | Unverified; two read attempts exhausted for this pass. Queued read is not a measured card read or diagnosis of card failure. |
| Five-inch CrowPanel | Exclusive read-only handshake through the documented CH340 adapter timed out after five seconds. No firmware, settings or card writes commanded; serial closed and released. | Unverified; current application responsiveness and card/switch state unresolved. |
| Long-bar 3.49-inch | Debug handshake and full health succeeded; machine disabled and screen `home`. Requested `interface-demo/home.yaml` read returned zero bytes and `storage_path_missing` in 2,560 microseconds. Settings inspection reported touch-controller invalid-state and stale-render errors; it exposed no package catalogue. Released. | Unverified; the missing named package is not proof that every package or the card is absent. Home alone does not establish SD source. |
| 2.41-inch | Exclusive read-only debug handshake timed out after eight seconds. No reset, firmware, settings or card writes commanded; serial closed and released. | Unverified; application responsiveness unresolved. |

Source integrity recheck: all 12 families and 2,788 inventoried members matched recorded size and SHA-256. This does not establish that current manifests contain no additional members, nor validate font rasterization, physical cards, complete navigation or persistence.

Shared-source inspection: the debug measurement uses the same queued storage worker as interface recovery; a pending result during recovery cannot isolate SD I/O duration. No common production defect has yet been reproduced, and no product source fix was made in this pass. The previously launched full host regression remains monitored as a running attempt; no passing result inferred, no duplicate job submitted.

All hardware reservations acquired by this pass have been explicitly released. No card formatting, firmware update, input injection or machine actuation was performed. Ordinary firmware can still update its own runtime settings; full before/after card and settings comparison was not performed.

Remaining work: establish application responsiveness on five-inch and 2.41-inch without overwriting their preserved fallback firmware; provision and validate suitable SD packages on the long-bar using a qualified non-destructive route; resolve the round recovery/selection path using evidence beyond queued reads. Then verify actual SD screen rendering, switching, navigation and reboot persistence on all four. Missing/corrupt-content physical recovery, comparable SD/flash reads and persistent cache qualification remain unverified.
