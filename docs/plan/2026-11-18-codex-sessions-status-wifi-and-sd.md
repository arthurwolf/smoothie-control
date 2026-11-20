# Status of the two Codex sessions: Wi-Fi and SD card on the four displays

Written 2026-11-18. Source: the two Codex session transcripts plus the plan files they maintained. Nothing was re-run on hardware. Every "PASS" below is the session's own recorded claim.

- Session A (Wi-Fi), 2026-11-15 to 2026-11-16, 97 MB, about 52k records: `~/.codex/sessions/2026/11/15/rollout-2026-11-15T02-01-27-01a1dcb9-34d7-7191-96b7-3afc37996398.jsonl`
- Session B (SD card), 2026-11-10 to 2026-11-16, 385 MB, about 215k records: `~/.codex/sessions/2026/11/10/rollout-2026-11-10T01-43-54-01a1c2e9-55e4-7463-8d3d-2e36de719c2a.jsonl`

Evidence files for the details: `docs/plan/2026-11-16-wifi-four-display-bounded.md` (plus `.archive.md`, `2026-11-07-wifi-round-screen.md`), `docs/plan/2026-11-16-sd-card-twelve-hour-results.md`, and the per-board SD track files `2026-11-16-{round,longbar,fiveinch,amoled}-sd-track.md`.

## What each session was trying to do

**Session A: Wi-Fi working on all four displays.** The `/goal` was to finish Wi-Fi and physically qualify it on the round 1.85", long-bar 3.49", five-inch CrowPanel and 2.41" AMOLED. The work items were:
- fix the initial-connection callback race, the disconnect-reason reporting, the generic wrong-password result and the scan errors;
- on each board, run 20 scans, select and connect with a masked password, check status/SSID/IP/signal, test a real internet request (public IP), and check reboot reconnection;
- capture masked animations and update the report.

After a long run the user asked for a "bounded" milestone (plan `2026-11-16-wifi-four-display-bounded.md`). It used one checklist per board in this order: scan, connect (SSID + local IP), public IP, reboot and auto-reconnect. The user later raised the budget to at least 12 h per board.

**Session B: SD card on all displays.** The `/goal` was to make SD work on every display and have every screen and interface (12 families) read from SD. Its parts were:
- fix SD initialisation, including the round display's crash with the replacement card;
- publish all interfaces and fonts to the cards;
- navigate, switch interfaces and persist the choice across reboot;
- measure SD against flash read times;
- build a hidden persistent screen cache.

After about a day without enough visible progress, the user asked for a constrained plan, then allowed 12 h total across the four panels in parallel. The user stopped A at 2026-11-16 17:17 and B at about 15:00 the same day, in both cases before the goal was complete.

## How far they got, per display

| Display | Wi-Fi (session A) | SD card (session B) |
|---|---|---|
| **Round 1.85"** | PASS on image `8536f35cb2e3` (local-only, SDK-confirmed): scan, select, connect/IP, public IP 82.66.124.5, reboot and reconnect. Captures inspected. Caveat: the SD owner may have since changed the installed image, so this needs reconciling. | SD reads fine. CNC interface loads from SD: Home, Files, Back worked, and CNC was restored after reboot. Comparable warm reads: **682 ms SD vs 44.9 ms flash**. Only CNC verified physically. **Left held in rescue**: an extra launch pushed the recovery counter out of its valid range, so it needs a software repair before it launches again. |
| **Long-bar 3.49"** | PASS on image `99b5a7b8a8b2` (confirmed full mode): scan, connect, public IP, reboot. Captures inspected. Caveat: the SD owner is qualifying a newer candidate. | Best of the four. 4 complete packages (840 files, 20.3 MB) and 9 fonts verified on SD. CNC navigation and reboot persistence passed. **8 of 12 packages are incomplete or absent** (a partial Marlin transfer is preserved). Normal composite-USB confirmation of the new image failed, so it runs the preserved fallback. |
| **Five-inch CrowPanel** | **Not done.** Eight image writes in total. Real scan works (4 networks) after the radio memory fixes: smaller Wi-Fi buffers and moving optional Wi-Fi code out of IRAM (17,664 bytes recovered). Not verified: connect, public IP, reboot. Screenshots after radio start fail from heap fragmentation. The fallback was restored and the board released. | **Blocked.** SD init fails at CMD8 (reply 0x00 instead of 0xaa) before any filesystem access. This is probably a hardware routing issue. It needs **K1 both poles ON** and the printed board revision checked, and the webcam cannot see the board. Fast serial (460800) and config persistence work. |
| **2.41" AMOLED** | PASS on image `27c804722120` (confirmed full mode): scan, connect, public IP, reboot. Captures inspected. Same newer-candidate caveat. | SD, display and services are healthy. A small font upload worked and the rollback test passed. After a maintenance reboot **USB vanished**. It needs **BOOT held, RESET pressed and released, then BOOT released**, then a state check. No interface package published yet. |

## Cross-cutting results

- **Wi-Fi code fixes:** the disconnect-reason and Unicode test failures were deliberate red-first regression tests, not unresolved failures. An independent integrated review passed.
- **Wi-Fi total:** 3 of 4 boards pass the bounded milestone. The 20-scan, masked-animation, signal-strength and wrong-password criteria of the original big goal were not shown as done. The five-inch is the open item, and it is a memory problem. The Wi-Fi radio needs more internal and DMA RAM than the board has left.
- **SD shared fixes:** interface selection, recovery health, transfer handling and USB event fairness. All of them compile and pass 25 SDK checks, but they were **not installed on hardware**.
- **SD staging:** all 12 interface families (2,800 files, 72.4 MB) were validated in staging: 1,913 screens decoded, no errors.
- **Persistent cache:** components pass tests, but normal screen loading does **not** use them yet.
- **Recovery:** on both native-USB panels (long-bar, AMOLED), the confirmation and recovery process was the main time sink, not the SD code itself.

## Reading the session history

- Session B ran about 11.5 h with roughly 4,000 outer tool calls, and much of that was recovery and custody work. This matches the user's earlier remark about looping on fixes instead of progress.
- Session A spent many hours on build-dispatcher failures (exit 75 and "process vanished" monitor errors) and on five-inch memory exhaustion.
- Both sessions kept honest PASS / FAIL / UNVERIFIED accounting. The plan files are reliable as a record of what is unverified.

## Needs from the user (as recorded)

1. Five-inch: check the K1 switch (both poles ON) and read the printed board revision. This is for SD.
2. 2.41" AMOLED: do the BOOT+RESET sequence above.
3. Round: no physical action, but a software repair of the rescue counter is needed before any new launch.
4. Resume or close the two paused goals.
