# Compiled screens: before-numbers (Task 0.1)

Reference for every "measure" step of docs/plan/2026-11-20-compiled-screens-plain-folders.md and for the final size report (Task 8.4).

## Step 1: firmware size (recorded 2026-11-20)

Source: `git archive` of HEAD `8230f207` (the last commit before the plan's work), built with `firmware/tools/remote_validate.py target --confirmed-board-profile <board>` through ni-build. "optimized" = default (correction 2026-11-26: the default at `8230f207` is `CONFIG_COMPILER_OPTIMIZATION_SIZE`, set in `firmware/sdkconfig.defaults`, not `..._PERF` as first written here); "debug" = `--extra-config CONFIG_COMPILER_OPTIMIZATION_PERF=n --extra-config CONFIG_COMPILER_OPTIMIZATION_DEBUG=y`. No `--debug-usb`. Sizes in bytes from the linker map (`.flash.text`, `.flash.rodata`, IRAM = `.iram0.*`, `.dram0.data`, `.dram0.bss`, PSRAM `.ext_ram.bss`) and the app `.bin` file. Extraction: `map_sizes.py` (task scratch).

| Board | Build | App .bin | .flash.text | .flash.rodata | IRAM | .dram0.data | .dram0.bss | PSRAM .bss | Receipt |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| elecrow-crowpanel-advance-50 | optimized | 5,172,240 | 2,956,404 | 2,098,212 | 97,619 | 19,608 | 11,288 | 13,976 | `14ba1a15afd54a4182f30f38194d6ce3` |
| elecrow-crowpanel-advance-50 | debug | 5,520,192 | 3,169,126 | 2,222,016 | 108,507 | 20,136 | 11,776 | 13,984 | `89a7efd8085d4316960639f926dc4874` |
| waveshare-241-amoled | optimized | 5,154,608 | 2,939,904 | 2,092,488 | 100,095 | 21,716 | 11,288 | 13,976 | `2248860834024fc797b7ebe1029573ba` |
| waveshare-241-amoled | debug | 5,498,816 | 3,148,998 | 2,215,904 | 111,091 | 22,424 | 11,776 | 13,984 | `2fe76403a4094dbe9f7a62ca3245ebcd` |
| waveshare-349-bar | optimized | 5,152,016 | 2,937,812 | 2,091,992 | 100,095 | 21,716 | 11,296 | 13,976 | `06d3815a4694499abe5ddf544b31bffe` |
| waveshare-349-bar | debug | 5,496,512 | 3,146,894 | 2,215,692 | 111,091 | 22,424 | 11,784 | 13,984 | `e17cbc0969dd49969a04a148563bd639` |
| waveshare-original-touch-185 | optimized | 5,217,040 | 2,995,304 | 2,104,920 | 96,699 | 19,720 | 35,464 | 13,976 | `377520354ff540009a7d1bc1d04c516f` |
| waveshare-original-touch-185 | debug | 5,577,360 | 3,219,078 | 2,230,084 | 107,551 | 20,248 | 35,696 | 13,984 | `3d284d4f1a124b52b8f887ce614a3934` |

App slot capacity: 6 MiB (ota_0, 0x600000) on the round board's 16 MiB layout; see each board's partition table for the others.

## Step 2: QEMU screen-open timings (recorded 2026-11-20 to 2026-11-21)

Target: `qemu-virtual-360` display emulator (ESP-IDF 5.5.2 Espressif QEMU on ni-vm), `demos/3d-printer` staged on the emulated SD card. Sources: "before" = `git archive` of `8230f207`; "after Phase 1 (no prefetch)" = snapshot of HEAD `c6562047` plus the uncommitted tree of 2026-11-20 17:05, with the then-uncompilable `native/core/src/screen_pack.cpp` (Phase 2 work in progress) left out of the build. Command (from each source tree):

```sh
python3 firmware/tools/remote_validate.py emulate --emulate-scenario firmware/tools/emulate_scenario_screens.py:<step> --task-dir <dir>
```

`<step>` = `measure` (streams the trace), `measure-full` (streams `trace 1`, keeps heap samples on current firmware), `measure-freeze` / `measure-freeze-full` (freeze the trace ring once the new screen is shown, read it back). Scenario: Home -> Settings -> Wi-Fi -> Wi-Fi networks -> Back -> Wi-Fi networks -> Home -> Settings -> Home.

Figures come from the device's own `nav_*` trace: `nav_present` = navigation request to first frame handed to the renderer, `nav_lcd` = request to LCD transfer done. Heap = `nav_heap_int` / `nav_heap_psram` free bytes, sampled at most 4 Hz at scheduler turns: "min during" is the lowest sample, not the true transient peak.

### Largest screens (bytes on the card)

| Rank | 8230f207 | after Phase 1 |
| ---: | --- | --- |
| 1 | settings.yaml 124,642 | wifi-networks.yaml 123,081 |
| 2 | home.yaml 68,447 | wifi.yaml 77,510 |
| 3 | live-iss.yaml 59,799 | home.yaml 73,494 |
| 4 | printing.yaml 57,875 | settings.yaml 70,419 |
| 5 | homing.yaml 57,435 | live-iss.yaml 62,230 |

In 8230f207 wifi.yaml is 57,305 and wifi-networks.yaml 44,208 bytes.

### Timings captured (QEMU, seconds)

| Source | Navigation | nav_present | nav_lcd | storage read | activate | Receipt (step) |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| 8230f207 | Wi-Fi, first visit | 4.96 | 5.18 | 2.46 | 2.21 | `ef366c6e99b14f2eb243e9317ef4e511` (measure-freeze) |
| 8230f207 | Wi-Fi networks, first visit | 3.95 | 4.16 | 2.03 | 1.80 | same |
| 8230f207 | Wi-Fi networks, second visit | 3.03 | 3.31 | 1.20 | 1.59 | same |
| 8230f207 | Wi-Fi networks, second visit | 5.10 | 5.32 | 1.61 | 3.38 | `b2aeacabdf124383aad8abaf79176169` (measure) |
| after Phase 1 | Wi-Fi, second visit (Back) | 1.60 | n/a | 1.33 | 0.17 | `75424df798c14a7c9bbdb700bc29e6d5` (measure-full) |
| after Phase 1 | Settings, second visit | 5.08 | 5.51 | 4.73 | 0.23 | `540765b2353544228b90abbf8a3be725` (measure) |
| after Phase 1 | Home from Wi-Fi networks | 4.27 | 4.61 | 3.76 | 0.26 | same |
| after Phase 1 | Home from Settings | 2.18 | 2.40 | 1.96 | 0.13 | same |

### Heap during decode (8230f207, receipt `ef366c6e99b14f2eb243e9317ef4e511`)

| Navigation | internal free before | internal min during | drop | PSRAM free before | PSRAM min during | drop | samples |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Wi-Fi, first visit | 74,223 | 74,047 | 176 | 17,572,144 | 17,512,640 | 59,504 | 15 |
| Wi-Fi networks, first visit | 74,191 | 73,903 | 288 | 18,829,824 | 18,728,240 | 101,584 | 11 |
| Wi-Fi networks, second visit | 74,079 | 73,903 | 176 | 18,645,384 | 18,604,048 | 41,336 | 6 |

Receipt `b2aeacabdf124383aad8abaf79176169` (Wi-Fi networks second visit): internal 74,187 free, drop 112; PSRAM 18,649,172 free, drop 41,436.

### Gaps (not measured)

- First and second visit of each version's largest screen: Settings (8230f207) and Wi-Fi networks (after Phase 1) were never captured on the same run. The trace link of the emulator (about 16 requests/s) is slower than 8230f207's trace output (about 48 records/s), and current firmware's `trace navigation` filters out the heap samples. The streaming runs lost the `nav_*` records of most navigations. The first freeze runs froze on an intermediate frame, and the firmware drops records while frozen. The corrected freeze run of 8230f207 finished, but its results were reaped before they were read. The after-Phase-1 freeze run (`75196e4c27c748ddb74a4f61c585abc5`, measure-freeze-full) reached every screen but recorded no `nav_present` (cause not diagnosed).
- No after-Phase-1 heap figures.
- QEMU timings are not hardware timings and vary between runs: 3.03 s and 5.10 s for the same 8230f207 navigation. Compare only within a run. The after-Phase-1 build also carries a 64 KiB PSRAM noinit segment (emulated NVS persistence, emulator builds only).

## Step 3: round-board screen-open timings

No round-board numbers exist from before the plan, so there is no before/after comparison on the board. The tables below are the after-Phase-4 state only.

### Round board, packs (Task 4.7 Step 1 and Task 4.8, 2026-11-25)

waveshare-original-touch-185, USB local-only debug build with `CONFIG_SC_DEBUG_TRACE=y`, demo interface copied to the card (`data/screens/src/demo`, `data/screens/src/shared`). SD is SPI at 20 MHz with chip select on the I2C expander, so every card command also costs expander writes.

Screen opens from packs (trace `nav_*`, milliseconds; build `ea1641d504604f46a55d570ee9fd57b8`, stdio `fread`; scenario `packs-freeze`, second pass, all bit hits):

| Navigation | Pack bytes | storage read | activate | nav_present | nav_lcd |
| --- | ---: | ---: | ---: | ---: | ---: |
| Settings | 9,573 | 109 | 64 | 211 | 348 |
| Wi-Fi | | 164 | 120 | 357 | 509 |
| Wi-Fi networks (largest) | 20,596 | 225 | 151 | 490 | 591 |
| Home | | 98-112 | 56-67 | 210-269 | 315-373 |

First and second pass agree within a few ms: once the pack exists, a first visit after a reboot costs the same as a later one.

Split of the storage read (`storage status` `pack_read_us` / `pack_decode_us`, build `7c974d830d224b8da22ac971b4dc9e93`, still stdio `fread`), two rounds each:

| Screen | read (ms) | decode (ms) |
| --- | ---: | ---: |
| Settings | 78, 78 | 20, 25 |
| Wi-Fi | 127, 119 | 32, 30 |
| Wi-Fi networks | 174, 175 | 62, 65 |
| Home | 72, 74 | 18, 22 |

The file read is 73-80 % of the storage step. Two read-path changes were measured (same screens, two rounds each, `pack_read_us` / `pack_decode_us` in ms):

| Screen | stdio `fread` (above) | `open`/`fstat`/`read` (build `023d9fe0bec440e3bdb0506e19c9d086`) | + internal DMA bounce chunk (not kept) | links read-ahead, round 1 / round 2 (build round17) |
| --- | ---: | ---: | ---: | ---: |
| Settings | 78 / 20-25 | 58-60 / 20-25 | 57-69 / 20 | 57 (miss) / 0.1 + 24 (hit) |
| Wi-Fi | 119-127 / 30-32 | 86-89 / 33-35 | 92-100 / 35-44 | 86 (miss) / 0.1 + 30 (hit) |
| Wi-Fi networks | 174-175 / 62-65 | 123-128 / 54-58 | 132 / 52-60 | 119 (miss) / 0.1 + 55 (hit) |
| Home | 72-74 / 18-22 | 50-51 / 19-20 | 49-51 / 19-23 | 0.2 + 18 (hit) / 0.2 + 23 (hit) |

`open`/`fstat`/one `read` (kept) saves about 30 % of the read; reading through an internal DMA-capable chunk made no difference and was reverted. With it, Wi-Fi (about 120 ms) and Wi-Fi networks (about 180 ms) still missed the 100 ms round-board gate, so the plan's fallback applies: a `links` pack read-ahead of at most 2 packs and 256 KiB (`PackReadAhead`). On a hit the read costs about 0.1 ms and the storage step is the decode alone (at most 55 ms here, under the gate). Round 1 shows its limit: the first visit from a screen with many links (Home links to more than two) misses until the read-ahead has seen which screen the user opens from there; from round 2 every open hit (hits 5, misses 4, reads 16, dropped 9 unused reads after the 8 opens). A tap that arrives while a read-ahead read is running waits for that one read (at most about 130 ms); this case was not measured separately.

Correction after review (build round18, 2026-11-26): round17 kept read-ahead bytes across source edits, but a source write deletes that screen's packs because stamps cannot see a same-size, same-mtime edit, so old bytes could have been served and marked checked. Now every change event clears the read-ahead without re-reading (host test `read_ahead_never_serves_a_pack_whose_source_was_rewritten_unnoticeably`). On the board with a fresh demo copy (no packs yet), the first walk ran during the background compile of the whole interface: 14 read-ahead reads, 0 hits, because each pack the compiler writes clears the entries; opens were then plain misses (Settings 55 + 20 ms, Wi-Fi networks up to 135 + 53 ms). After the compile queue drained (`compiles_ok=45`, `checker_compiles_ok=115`, `compile_queued=0`), the second walk missed only the first Settings open (56 + 21 ms) and every later open hit (read 0.1-0.4 ms, decode 17-51 ms; hits 7, misses 9 cumulative, reads 28, dropped 7). `hw_main` stayed at 47,840 bytes free. Limits of this fallback: hits meet the 100 ms gate, misses do not (Wi-Fi networks 135 + 53 ms during the compile, Wi-Fi 86 + 30 ms on round17); while a whole interface compiles for the first time the read-ahead is pure cost (its reads are cleared by each pack write); a tap that arrives during a read-ahead read (up to about 130 ms) was not measured.

Other Task 4.8 checks on the board:

- First visit of a screen without a pack: the "compiling" placeholder appeared (placeholders=1), then the screen after its compile; background compiles of the rest of the interface ran meanwhile.
- After a reboot: `stamp_hits=1`, `loader_compiles=0`, home pack read 54.7 ms + decode 15.9 ms.
- Hand edit of `demo/settings.yaml` over MTP while it was displayed: the edited title showed about 5 s after the copy finished (one foreground compile, live reload, no placeholder).
- Broken YAML (`title: [oops` on line 3): the compile-error screen showed `settings.yaml`, "Line 3 column 1", "Unclosed flow collection". Back did nothing at first, because the demo navigates with `mode: replace` and the error screen was the only screen on the stack; firmware now restarts the interface at its entry screen in that case (verified: error screen -> Home).
- 16 minutes idle (18:48:43-19:04:53): `deep_checks` 72 -> 144, no compile, no failure counter changed; a deep rotation took 25.9 s.
- `info` throughout: `trial_health=1`, `sdk_valid=1`, `machine_allowed=0`.
- Main task stack (`hw_main`, 90,112-byte stack): 47,968 bytes free at the lowest, i.e. 42,144 used; identical in QEMU (98,304-byte stack, 56,160 free). This covers pack opens of Home, Settings, Wi-Fi, Wi-Fi networks, the placeholder, the error screen and live reloads, not the YAML route (a screen with a saved edit override, a theme that is not the package theme or whose pack is not ready, or a pack that failed), which still decodes on the main task (`ContentLoaded` is decoded by `load_screen` inside the runtime dispatch, `native/core/src/runtime.cpp`). Same minimum on round15-17 and during a 40-step focus walk (Home, Prepare, Move, Move axis). Task 4.6 decision: the stacks were not lowered (round overlay 90,112, `sdkconfig.defaults` 98,304, CrowPanel 69,632, bar 53,248), because the YAML route that once overflowed 64 KiB is unmeasured and high-water + 8 KiB (about 53 KiB) would sit below that.

### QEMU, packs (qpacks9, receipt `f8d9d70f476a4695b46221abc1e8621d`)

QEMU pack timings are bound by the emulated SD link, not by the loader: packs written at runtime are not in the flash overlay, so their reads cross the shared UART at about 1 KB/s (Wi-Fi networks pack, 20,596 bytes: 18.9 s storage read; Settings pack, 9,573 bytes: about 7.6 s). They cannot be compared with the 50 ms gate or with the board. Rerun with the final read-ahead (qpacks11, 2026-11-26, passed): the compile queue had drained before the first tap, so no placeholder appeared; first visits still read 7.5-15.6 s, but read-ahead hits cut later opens to 0.06-0.2 s of storage read (for example Wi-Fi networks second visit 19.1 s -> 0.07 s). Final counters: read-ahead reads 25, hits 10, misses 7, dropped 13; compiles_dropped 0, compile_write_failures 0, yaml_reads 0, `hw_main` 56,032 free; no scenario errors. The "compiling" placeholder appeared 183 ms after the Settings tap (storage read 43.8 ms) while background compiles were running; the screen followed after 57.6 s. Second pass: all opens from packs (bit_hits 7 -> 15, yaml_reads 0). Two background compiles were dropped by the full queue (32) during the first scan and recompiled later; two pack writes failed, at least one on a lost emulated `fsync` reply (`no reply header for op 13`), and those screens still opened.

## Phase 2 measurement (Task 2.2 Step 5, 2026-11-20)

waveshare-original-touch-185, optimized, same arguments as Step 1. "Phase 1 tree" = round-build-12 equivalent optimized build before Phase 2; it also contains other agents' concurrent edits.

| Column | Before (8230f207) | Phase 1 tree | After Phase 2 (`29ae55b4c8bc42cca374cf5d376abe76`) | vs before | vs Phase 1 tree |
| --- | ---: | ---: | ---: | ---: | ---: |
| App .bin | 5,217,040 | 5,200,656 | 4,751,872 | −465,168 | −448,784 |
| .flash.text | 2,995,304 | 3,009,088 | 3,016,784 | +21,480 | +7,696 |
| .flash.rodata | 2,104,920 | 2,090,628 | 1,633,988 | −470,932 | −456,640 |
| IRAM | 96,699 | 79,263 | 79,335 | −17,364 | +72 |
| .dram0.data | 19,720 | 21,268 | 21,364 | +1,644 | +96 |
| .dram0.bss | 35,464 | 36,040 | 36,112 | +648 | +72 |
| PSRAM .bss | 13,976 | 13,792 | 13,792 | −184 | 0 |

Registry object read-only data: 876,480 → 418,920 bytes. Decoded-kind cache: up to 64 kinds / 512 KiB on the heap (PSRAM on S3).
