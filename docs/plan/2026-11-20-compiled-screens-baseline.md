# Compiled screens: before-numbers (Task 0.1)

Reference for every "measure" step of docs/plan/2026-11-20-compiled-screens-plain-folders.md and for the final size report (Task 8.4).

## Step 1: firmware size (recorded 2026-11-20)

Source: `git archive` of HEAD `8230f207` (the last commit before the plan's work), built with `firmware/tools/remote_validate.py target --confirmed-board-profile <board>` through ni-build. "optimized" = default (`CONFIG_COMPILER_OPTIMIZATION_PERF`); "debug" = `--extra-config CONFIG_COMPILER_OPTIMIZATION_PERF=n --extra-config CONFIG_COMPILER_OPTIMIZATION_DEBUG=y`. No `--debug-usb`. Sizes in bytes from the linker map (`.flash.text`, `.flash.rodata`, IRAM = `.iram0.*`, `.dram0.data`, `.dram0.bss`, PSRAM `.ext_ram.bss`) and the app `.bin` file. Extraction: `map_sizes.py` (task scratch).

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

## Steps 2-3: screen-open timings

Not yet recorded.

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
