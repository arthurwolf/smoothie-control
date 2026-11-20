# Archived SD card plan evidence

## Archived 2026-11-10

The interface host baseline on the earlier snapshot passed discovery and admission for all twelve staged first-party packages and 2,788 manifest members (receipt `c1f6777d822743d48b3821d9b1350ac5`, exit 0, cleanup verified). The fixture contained zero fonts and did not render, and later Wi-Fi, font-test and SDMMC edits are not covered by this receipt.

Round-board diagnostic image: receipt `ebf01c8a4ad043d4a2e0bbd4ad47b643` passed target compilation and 17 SDK tests, with remote cleanup verified. The application is 5,214,928 bytes, SHA-256 `9eb0273f76f7e02c99bbd435a9ad2ebea3594de725517bc12a02ee7286aac3e8`, only 27,952 bytes below a 5 MiB slot. It contains the recovery-stage instrumentation from its submitted snapshot, not subsequent edits. It has not been flashed; verify exact slot capacity and hardware custody before any attempted update. The unresolved crash remains unverified.


Profile-test coverage correction: the earlier five-configuration host suite did not invoke the existing CrowPanel branch. The runner now selects that branch explicitly and asserts its SPI SD pins; the six-configuration run passed, including CrowPanel (receipt `3a4d47121fab4895a16285e3f5b0f20d`, exit 0, cleanup verified). Additional round and 2.41-inch SPI pin assertions passed in the current six-configuration run (receipt `7a3099569ef148748c281867652ad6ec`, exit 0, cleanup verified). No profile test proves physical SD operation.

Long-bar target build: receipt `b665ace3f23745a390eb99bf5ab6be34` passed ESP-IDF compilation and 17 SDK tests with remote cleanup verified. The application is 5,194,016 bytes, SHA-256 `787ac470b67f665154e920e461c69d200c1705db7d98c423ec2d3845c7e80287`; its source snapshot precedes subsequent font-regression changes. Neither the build nor SDK tests establish card operation on the physical display.

Newer shared-runtime receipt `9a59a07a42d246a8b64147c15b5b1c43` passed all 1,762 TypeScript tests, traces and 31 native cache cases; receipt `30d86f003800468995518d731f8ca0b9` admitted all 12 interface packages and 2,788 entries on the host. Both dispatchers verified cleanup. Neither test rendered those packages or exercised a physical SD card.


## Archived 2026-11-10

A current-source ESP32 interface-admission host run and a separate 2.41-inch confirmed-profile startup-console build have been submitted through ni-build. Their results and remote dispatcher cleanup are pending; neither establishes physical SD behavior. The first attempted 2.41-inch launcher exited before submission because the marked output directory did not yet exist; the actual submission used a newly marked task directory.

A disconnected cache-file prototype now uses private ownership tokens, bounded dot-prefixed directories, exclusive create and no removal or replacement. Multiple candidate slots permit a later complete write after an interrupted one; every candidate still requires envelope verification. Host regression runs for the initial and token-bound revisions are pending. A token must be generated and durably retained independently of the card before the helper is called. FAT exclusive-create, directory visibility, storage handoff, full/read-only behavior and interruption recovery remain physically unverified; this prototype is not yet used by screen loading.

The first cache-file host regression passed with address and undefined-behavior sanitizers (receipt `a28a61dc22fd4329917680665bdc1857`; cleanup verified), covering foreign-directory preservation, exclusive candidate creation and a later entry after a partial file. That snapshot predates the independent ownership-token change. The updated version has separate remote runs; one uses an isolated remote executable path to avoid interference between test attempts. Neither result validates FAT or a physical card.

Long-bar next diagnostic: the tested `--debug-usb` image disabled the ESP-IDF console and used legacy USB serial/JTAG debug, so the unanswered framed command contains no startup log. A separate confirmed-profile target build using the board's USB serial/JTAG INFO console is submitted to capture startup/panic evidence. No diagnosis or SD pass is inferred from the silent trial.

An isolated host regression of the ownership-token version passed with address and undefined-behavior sanitizers (receipt `9de55eb0a5824350a1607794cb7aaf45`; remote cleanup verified). A subsequent change requires an explicit per-board entry-byte budget before allocating cache data; its new regression is pending. Neither version is integrated with the storage worker, tested on FAT or measured on a display.

The token-bound file prototype with an explicit per-board allocation budget passed its host sanitizer regression (receipt `e09bb6712cc24d6c86877cc8720fdef4`; cleanup verified). A separate native runtime import/export boundary now computes its key from source bytes and accepts an imported entry before startup, while preserving normal decompile, screen validation and source fallback. Its new regression is running. Neither boundary is wired to card I/O or physically verified.

A first native definition-cache import/export boundary now seals the compiled entry under a length-delimited revision, content path, source digest and engine identity, and inserts a matching envelope into the existing bounded compiled tier. The normal load still decompiles and screen-validates it, falling back to source on failure. The added identity and round-trip regression is under remote qualification; no card I/O or build identity is connected yet. The eventual caller must derive the key from the currently verified source bytes, not untrusted cache metadata.


Shared-runtime qualification receipt `a10498772bb0458d9db178dccacd8463` passed all 29 native cache cases, including persistent-envelope corruption and identity checks, but the complete run failed native reorder and a TypeScript inventory test. The latter exceeded its five-second per-test timeout while decoding all twelve manifests; all twelve and all pinned byte checks remain required, with a 30-second bound. The native reorder code used labels through a pointer into session state after replacing that state. It now copies the labels before the transition; the existing failing assertion exercises the original-position behavior. A fresh full qualification is running, so neither fix is yet marked passed. Dispatcher cleanup for the failed receipt was verified.


SD-font emulator receipt `26c48d9e6d5b4129823c771b23fe087f` generated nine nonempty font binaries and staged twelve interfaces, then failed after six Wi-Fi focus frames, 182 emulated SD requests and a navigation capture reply timeout. The staging record alone does not prove which fonts were decoded or rendered. Repeated TLS connection timeouts were also logged, but their relationship to the capture failure is unproven. The dispatcher verified cleanup. This is not a passing font, navigation or physical-media result; retry after investigating the timeout and relevant concurrent network changes.


Long-bar reconnecting-console follow-up: a capture that reopened the exact USB serial identity 235 ms after reset recorded bootloader output loading the original slot at `0x20000`. Readback showed the new trial record in state 4 (aborted). The cause and timing of that abort are not established; an intervening reset or connection-line transition is possible. This capture therefore does not establish that the console image reached application startup. The original second OTA sector was again restored and digest-verified, watchdog reset issued and custody released. The original application and SD remain unverified.


Long-bar console trial: receipt `ee8376c7eccd45ae9110ba2c9df983f5` compiled the console-enabled profile and passed 18 SDK tests; its 5,180,800-byte application SHA-256 is `c70881e73d638723f68ec57b00dae4b9288b5ff456485a391fc0fcad69fc3600`. After exclusive reservation, the original OTA selection matched the original flash backup; the task-owned slot 1 image and the new trial record were each written and digest-verified. The USB serial device disappeared during watchdog reset, so the initial capture could not open it; after re-enumeration, a 20-second capture was empty. This does not diagnose startup or establish SD operation. The original second OTA metadata sector was restored and digest-verified, watchdog reset issued, and custody released; original application execution remains unobserved. The trial application may have accessed the SD card; its contents were not compared.


Round recovery snapshot `86088cb7efb24d60b3e84f85a63de9e2` passed target compilation and 18 SDK tests, cleanup verified; image SHA-256 `8f228dba710350df01f443ff7c6fbc1d3582ebb1a66468a0a7a5f4dc1da51e95`, size 5,239,792 bytes (3,088 bytes free in the 5 MiB slot). It predates the latest discovery-status change and does not diagnose or correct the round crash; it was not installed.

## Archived 2026-11-10

2.41-inch diagnostic target receipt `a29fef436fcc4b3da058e084cda5d026` passed compilation and 18 SDK tests with cleanup verified; image SHA-256 `6e06ba6e8d5c57307b28c8cdaf16ee5c528ee87644a857086caa4b6b0e5b9290`. After checking device identity, security and the erased inactive slot, its verified image was written there and a temporary trial record was installed. The trial reached aborted state and the bootloader instead loaded original slot 0; console output reported missing host configuration and an unavailable interface directory. The original selection sector was restored and verified, original slot 0 boot was recaptured, serial closed and custody released. The diagnostic image remains in slot 1. Card contents were not compared, and SD functionality remains unverified.

A second 2.41-inch trial used a raw serial capture without pyserial's control-line updates or input flush and captured the diagnostic image booting from slot 1. It again reported missing host configuration and an unavailable interface directory. The catalogue and mount source hashes match the target receipt: the former returns that error only for ready/read-only storage, and the latter marks storage ready after a successful SD FAT mount. Thus this trial confirms a mount, but the interfaces directory was absent or unreadable and no SD screen loaded. The original selection sector was restored and digest-verified, and a watchdog reboot was requested. Its late capture had no output, so the subsequent original-slot boot was not observed in this trial. Serial was closed and custody released; SD contents were not compared.

2.41-inch legacy USB diagnostic: receipt `6210ceb9970344bfb4496a7ad0e33817` passed build and 18 SDK tests; image SHA-256 `39792ad1d7381d960608df7a6b066e67fa591c870ebed45c70ce21c7d70804d2`. With exclusive custody, verified original OTA metadata and the previous task-owned inactive image, then wrote and verified the new image and a temporary trial record. The trial record reached pending verification, but framed hello timed out; startup cause remains unknown. Its SDK configuration explicitly disabled composite USB, so it could not provide the intended SD handoff; an explicit composite override build is pending and board wiring remains unqualified. Restored the original metadata sector with digest verification and requested watchdog reboot; original application execution was not observed. Released custody. No card handoff or card-content comparison occurred.

## Archived 2026-11-10

Cache fallback regression: remote receipt `3b36d71ae9c543b09135838f30fbc160` reproduced failure on a structurally decodable but invalid cached screen and verified dispatcher cleanup. It also reported two independent gesture-test fixture failures: an obsolete seven-file expectation against nine current shared files, and reuse of a selection-only identifier for a move operation. The compiled tier now discards a screen that fails current validation and retries the original source; both test fixtures were corrected. A fresh full native/TypeScript qualification is submitted; no green result is claimed yet.

Round follow-up: after a fresh verified reservation, one supervised launch attempted to capture `storage` and `info` during startup. The application did not enumerate during the 30-second window, so no storage status or stack measurements were obtained. The client reconnected to held rescue, which reported no selected application and no upload active; serial was closed and custody released. The next trial requires a verified rescue update, and the card's contents and mount status remain unverified.


## Archived 2026-11-10

For `universal`, the nine YAML members outside the literal entry graph are `interface.yaml`, `theme.yaml`, and seven shared gesture/context/favorites/help/control/reorder files. Classify and test their non-navigation entry points before treating them as unreachable screens; the other families still need equivalent classification.

Literal-graph exceptions classified by name: all three universal variants have only interface/theme metadata and seven shared gesture files outside that graph. Machine-specific families also include `operation-center.yaml`, generally `media.yaml`, and run screens for other machine types; whether these are intentionally inapplicable or dynamically reachable requires domain/runtime review. The demo has shared Wi-Fi and Wi-Fi-network screens outside the literal graph in addition to interface metadata and gesture files; verify their intended entry paths rather than declaring them unused.

Concurrent source change: the Wi-Fi agent reported changing shared Wi-Fi screens and updating their entries in all twelve manifests on 2026-11-10. The source-manifest digest and navigation snapshots above predate that change and must be regenerated after those edits settle; their results do not validate the changed files.

## Archived 2026-11-10

Host fallback and package admission receipt `86dfbcda7ce84faaa6c47a7353c245f4` and cache-key/authentication settings receipt `013431561b8c42d9866f491aff45b60f` passed with cleanup verified. Emulator receipt `549bc0702f5a4062a454ce7eddcd5d3c` failed waiting for a frame after the Wi-Fi activation input; Print and Settings frames completed, but the cause and SD-font rendering remain unverified.

## Archived 2026-11-10

Cache import qualification receipt `87266f3da03c4b35aad28f6b92e42953` passed all native cases, including 30 cache cases, but five TypeScript cases timed out under load; the overall suite failed and cleanup was verified. A newer qualification is recorded below. The separate key test including malformed records and failed commits passed receipt `d298c64e2d014fb7bc97eb5d6309f13a` with cleanup verified.

## Archived 2026-11-10

The cache-volume host regression passed 6,049 storage checks and all 12 package admissions in receipt `a84de84669e24815a2212fcffc62affb`, with dispatcher cleanup verified. The fixture had no fonts and did not render; cache integration, device behavior and timings remain unverified.

## Archived 2026-11-10

Recovery font-selection host regression passed 6,079 checks and 12 package admissions (receipt `34c05be733de476aad76c4ad4ada53da`, cleanup verified); actual font decoding and later discovery changes remain unverified.

## Archived 2026-11-10

Instrumented emulation receipt `301d3b852ad74f9e8a0efb8eaa6fd926` failed after all six Wi-Fi focus steps and the focused-settings capture, during the button sequence to open Wi-Fi; 182 emulated SD requests were observed and remote cleanup was verified. The timed-out command and input outcome are unknown. A further diagnostic records each command without replaying an ambiguous input; the Wi-Fi screen and remaining navigation are unverified.

## Archived 2026-11-10

SD staging font validation: the focused remote test reproduced that an empty font input publishes a package and reports zero fonts (receipt `9257e27c0b4143ecab740e41aa6f337e`, 11 existing tests pass and the new regression fails). The stager now checks all nine required font names for regular, nonempty, non-symlink files before publishing; partial and complete-set cases were added. Binary font validity and actual board use remain unverified.

## Archived 2026-11-10

The previous session's diagnostic target build exited before compilation because --internal-demo is restricted to emulation; no resulting image or fix exists. A local serial-port ownership check on 2026-11-10 found no process holding the listed serial ports, but this alone does not fence old control paths or establish a safe board state.

2.41-inch physical baseline (2026-11-10): reserved and verified exclusive custody; framed debug `hello` on USB serial 28:84:85:B1:5A:44 timed out. No reset, flash, input or storage handoff occurred; serial was closed and reservation released. SD state remains unverified.

3.49-inch long-bar physical baseline (2026-11-10): reserved and verified exclusive custody; framed debug `hello` on USB serial 28:84:85:8D:5B:08 timed out. No reset, flash, input or storage handoff occurred; serial was closed and reservation released. SD state remains unverified.

## Archived 2026-11-10

Long-bar implementation in progress: the profile regression failed as intended on `selected.sd==Presence::present` (remote receipt `46d75bd489c04d8fbdc7a79dd232876d`, cleanup verified). An SDMMC one-bit transport and pins, a no-format FAT mount and board pin reservations have since been added. The revised profile suite passed all five configurations (remote receipt `7517ac11db034a89807cdf2c724be677`, exit 0, cleanup verified); the target build is pending. Mount, unmount, card reads and USB handoff remain physically unverified.

Font lifetime concern: `sd_fonts::load` short-circuits forever after `ready` becomes true, and its current callers do not compare the storage mount generation. A replacement or rewritten card could therefore continue using the previous loaded faces; establish ownership and safe replacement of LVGL font pointers before adding reload/invalidation. The new SDK regression for missing SD fonts and compiled recovery is submitted; its remote result is pending.

SD-font regression: receipt `578396e7421c45259f9e1a8dfea2b95b` compiled successfully and reproduced the expected failure: the absent SD path returned success because all faces were compiled in (17 tests, one failure; cleanup verified). The normal loader now attempts all nine SD binaries while compiled faces remain the recovery fallback; the updated 18-case SDK suite is submitted. Actual valid font decoding, board memory use, card replacement and stale-font invalidation remain unverified and are not solved by removing the shortcut.

## Archived 2026-11-10

Source screen-variant inventory (2026-11-10): for manifest-listed YAML, counted documents with a top-level `root` and the lengths of their top-level `variants` lists. Counts are root documents / variants: demo 46/234; cnc 181/577; laser 181/562; lathe 181/571; marlin 184/580; plotter 181/574; printer 181/574; prusa 183/578; smoothie-glcd 184/580; universal 181/604; universal-large 181/773; universal-small 181/604. Shared documents count once per consuming package, and parse or source changes after this snapshot require rechecking. These counts do not prove each document is a reachable screen or that any variant applies to a particular board.

Font source gap confirmed in code: `sd_fonts::load` uses the full compiled set and never opens the card when all nine LVGL sizes are enabled; the common and S3 defaults together enable those sizes, and an SDK test explicitly expects that behavior for an absent path. The target overrides and actual installed binaries still require verification. Change normal SD interface admission to load and validate the SD font files, while retaining an explicit usable compiled recovery fallback for unavailable or corrupt card content. Adjust the existing SDK tests and qualify memory usage, retry, removal/reinsert and physical rendering rather than claiming the staged font files are in use.

Navigation references rechecked against refreshed manifests: all literal string targets of YAML `kind: navigate` entries are listed in their consuming package, with zero parsing or missing-target errors. Counts remain 38 for demo; 167 for cnc, laser, lathe and printer; 168 plotter; 169 prusa; 170 marlin and smoothie-glcd; 173 for each universal variant. This is static membership only, not proof of runtime reachability or successful navigation.

## Archived 2026-11-10

Static reachability audit (2026-11-10), following only literal `kind: navigate` targets from each manifest's entry screen: demo 37 of 47 YAML members; cnc, laser, lathe and printer 168 of 183; marlin and smoothie-glcd 171 of 186; plotter 169 of 183; prusa 170 of 185; each universal variant 174 of 183. The denominator includes themes, metadata, components and other non-screen YAML, and dynamic or non-navigate transitions are not followed. These figures are leads for a classified screen-by-screen audit, not proof that the remainder are missing or broken.

Shared cache qualification receipt `0ff3a5a25f514992a2a4949edc31a069` reports 28 native cache cases passed and 1,762 TypeScript tests passed, but one native gesture reorder case failed because its snapshot predates the current original-position label implementation. The local task monitor falsely declared the launcher gone while the remote worker was still running; its dispatcher later returned a receipt and verified remote cleanup. The full suite has not passed. A later source snapshot is under test.

## Archived 2026-11-10

Post-change focused staging regression passed all 13 tests on ni-vm (receipt `a7a9303c57d04ba193957b4b1d2d3c90`, dispatcher exit 0 and cleanup verified). Empty and partial input are rejected before publication; a complete nine-file fixture stages successfully. The fixture does not establish that the bytes are valid LVGL fonts or that real board firmware consumes them.

SD-font target regression: receipt `f6224336b52f465b80f28d352128efd7` passed target compilation and all 18 SDK cases, including missing-SD-font admission and compiled recovery fallback; remote cleanup was verified. The application image is 5,238,112 bytes, only 4,768 bytes below a 5 MiB slot, so later builds must be checked against the actual destination before upload. This snapshot is not a valid-font, SD-media, card-replacement or physical-display qualification.

## Archived 2026-11-11

Shared-runtime qualification receipt `aa1478ce28ff43ea8adeec244e7db27b` subsequently passed the complete native and TypeScript suites and cross-language traces, including 29 native cache cases and 8 gesture cases. Dispatcher exit was zero and remote cleanup verified. This verifies the current in-memory fallback, persistent envelope and reorder repair in that snapshot, not persistent card integration or physical behavior.

The earlier staging host-run receipt `44f183db54b143f2b4fae522d32cb954` exited 2 because its snapshot did not include `firmware/tests/tooling/test_shared_screen_staging.py`; cleanup was verified. The later focused remote job `a7a9303c57d04ba193957b4b1d2d3c90` explicitly included the test and stager and passed all 13 cases. That focused reroute does not by itself qualify the full ESP32 host suite.


## Archived 2026-11-11

Round recovery discovery snapshot `1bd65b357f594696beeab1f915ffaf8a` passed compilation and 18 SDK tests with cleanup verified; image SHA-256 `c7db440c290d2fea4d281d8a41199cc9235648e7f5a61b1b794708f48a6a574e`, size 5,239,840 bytes (3,040 bytes free). It includes the discovery-status change but does not fix or diagnose the round crash; it was not installed.

SD staging checks font table framing and declared size and copies the inspected bytes. Remote receipt `3b4b235b63414dd885b50fe5e4e7b35c` passed 16 tests, including nine generated fonts; cleanup verified. Framing alone does not validate glyphs; firmware performs additional checks.


SD-backed emulator receipt `12b1a936c9c848f1986e6dfd8bb2077e` passed with cleanup verified and 182 emulated SD requests. The round-profile demo reached Print, Home, Settings, Wi-Fi and Home again; screenshots show Settings and Wi-Fi, and asset status reported zero failures on both. This does not qualify physical cards or resolve the earlier intermittent icon cancellation.


SD font precheck receipt `befa72c8712a4be09ca079e2036b6ad5` passed 72 sanitizer-backed checks across nine generated fonts. SDK receipt `59b38d53c47a469baf3ce6dce8abb90f` reproduced an invalid glyph mapping; `60e02eb93d7e4f24ac5d9dff6e4edccb` rejected five malformed cases and passed 19 tests. Cleanup verified. The fixture reuses one face for nine paths.

## Archived 2026-11-11

Gesture qualification substitute: the retained result of the separately reported gesture triage was not located, so its outcome remains unverified. Independent sanitizer receipt `bf708f2a59264c1c98437854dc7e9cd9` passed 8 native gesture cases, 12 shared gesture corpus cases and 18 gesture-settings cases; these do not establish the missing triage result or hardware navigation.

## Archived 2026-11-11

Current-source image audit: all 696 manifest PNG entries match source length and SHA-256 and decode on the host (56 distinct images). This does not verify card copies or device rendering.

## Archived 2026-11-11

SDK emulator receipt `165b310db6ec4eb8b31480cdbcaa2488` passed all 20 tests, including actual embedded-library cache authentication; cleanup verified. A previous attempt ran all 20 successfully but failed its outdated 19-test transcript gate, now corrected. This does not establish physical SD or cache integration.

## Archived 2026-11-11

Authenticated cache-record boundary: remote receipt `4e48cd0d55b3430c9e458a9b8b0ca370` reproduced the missing record identity; receipt `be6b3a5559764041ae1c2955c2bd38cb` passed authentication, changed identity, tampering, truncation and size tests, with cleanup verified. These functions are not connected to screen loading; ESP target and physical card behavior remain unverified.

## Archived 2026-11-11

Font recovery: generated-format validation and checked transactional decoding now precede publication. SDK receipt `d37fa9f74a9d42dfb346c9a7b2c4f1d8` reproduced LVGL's null-write crash; `dee51c06222944888049df73bfdb0509` passed 19 tests, including injected failure at each staged face and glyph comparison against LVGL for one generated face. Cleanup verified. Real allocation failure triggers the global shutdown boundary; card replacement, face lifetime and physical recovery remain open.

## Archived 2026-11-11

Current interface host receipt `eb04accaccd2464abbc99868eef47c2e` passed all 12 package admissions, 1,913 screen decodes and 6,087 storage checks; cleanup verified. Fonts and rendered or physical behavior were not covered.

## Archived 2026-11-11

Cache insertion allocation regression: receipt `fba58ed1bd544ea19987692b9a63a4c5` reproduced inconsistent compiled-cache occupancy after a failed insertion. Recency rollback and delayed accounting passed three injected failures in receipt `e120aac20a3449c79bf4a53f1f340d4f`; sanitizer qualification `bf708f2a59264c1c98437854dc7e9cd9` passed the native suites and 1,762 TypeScript tests. The decoded-screen cache had the same issue, reproduced by receipt `9415dbe33d544bf6b1404c921dabfb22`; corrected receipt `15db8418c868451cad35513b4b6dc93a` passed two decoded and three compiled injected failures. Each receipt verified remote cleanup. Full shared-runtime sanitizer qualification `ab9e705dd48b40d19326887bdf18723d` passed native suites, 1,762 TypeScript tests and cross-language traces; remote cleanup verified. The global allocation-failure shutdown callback prevents simply treating real heap exhaustion as an optional cache miss. Cache integration and hardware tests remain open; this is not proof of infeasibility.

## Archived 2026-11-11

Long-bar backup (2026-11-10): after verified exclusive reservation, the existing framed console and the no-reset ROM connection did not respond. The standard serial reset entered the ESP32-S3 downloader; its identified MAC was 28:84:85:8d:5b:08 and flash size 16 MiB. A complete 16,777,216-byte flash read succeeded (SHA-256 `749158950560aa83411f0fa4049193582aef77b6a4e9a91cd718024a7c839ae9`), retained in marked task scratch. The existing partition table has NVS at 0x9000, OTA metadata at 0xf000, 0x7c0000-byte slots at 0x20000 and 0x7e0000, and interface data at 0xfa0000; the second slot was entirely erased in the readback. Reset to the existing boot selection and released the reservation. No flash or SD writes were performed. Backup read success is not a restore test, and normal firmware responsiveness and physical card state remain unverified.


## Archived 2026-11-11

2.41-inch backup (2026-11-10): after verified exclusive reservation, standard serial reset entered the ESP32-S3 downloader; MAC 28:84:85:b1:5a:44 and 16 MiB flash matched the board. A full 16,777,216-byte flash read completed (SHA-256 `4d50b7d9303dac63a81d6ced2c649bcf267f171b63df1ed84492a52c321978a6`) and is retained in marked task scratch. The partition table has NVS at 0x9000, OTA metadata at 0xf000, 0x7c0000-byte application slots at 0x20000 and 0x7e0000, and interface data at 0xfa0000. Reset to the existing boot selection and released the reservation; no flash or SD data was written. A readback is not a tested restore, and the installed app and SD operation remain unverified.


## Archived 2026-11-11

The diagnostic ELF reports YAML reader frames of 144–320 bytes for value, mapping and block parsing; nested total and execution remain unmeasured. Target emulator receipt `68b373b94bed4af0bd3cafc6d0341592` reproduced 69,816 bytes of stack use validating an eight-edge screen. Two intermediate decoder changes reduced this to 34,936 and 32,776 bytes (receipts `f8830094975840b8a0f374b44e0cb6ec`, `d7d6485eaae545f3b828e48ba65c7caf`), above the 30,720-byte budget. Receipt `97af53af0537436b8b48763d7dc20ec4` passed that budget and all 21 SDK tests after shortening temporary lifetimes. Dispatcher cleanup verified throughout. Deeper trees and physical hardware remain unverified.

## Archived 2026-11-11

Cache capacity regression: host receipt `839d2f34cbf04ca2b151319f07109637` passed with cleanup verified. Four namespaces filled with 128 entries refuse a further key while retaining their existing records. Application fallback and real-card behavior remain unverified.

## Archived 2026-11-11

Full SD-backed application emulation receipt `5f417d72a01d488597e495db953bcbfb` passed scripted navigation and all 20 SDK tests, including the font mount-generation regression; remote cleanup verified. The regression changes a simulated generation, not a physical card. The application is not qualified for a swap without an observed storage transition.

## Archived 2026-11-11

Read-only navigation inventory on 2026-11-10: YAML objects with `kind: navigate` and a string `target` were traversed in every manifest-listed YAML member (including shared files); all such targets appeared in the respective package manifest. Distinct targets: demo 38; cnc, laser, lathe and printer 167 each; plotter 168; prusa 169; marlin and smoothie-glcd 170; universal, universal-large and universal-small 173 each. This is a narrow static check: it does not establish runtime reachability, dynamic targets, per-size correctness, missing features or rendering.

Literal asset-reference audit (2026-11-10): traversed parsed manifest-listed YAML and compared every string-valued `asset` field with the package's manifest paths. All references were listed, with no parse errors or non-string asset values in this pass. Distinct references per package: demo 39; cnc, laser, lathe, plotter, printer and the three universal variants 15 each; marlin, prusa and smoothie-glcd 17 each. This does not inspect dynamic references, decode images or fonts, establish reachability, or validate card copies; repeat after concurrent source updates.

## Archived 2026-11-11

Recovery host receipt `2d0e9c97f55e4c759b9eb8107e364637` passed 6,070 checks and admitted all 12 packages (2,788 member inspections); remote cleanup was verified. This snapshot predates the partial-catalogue chooser, directory error and latest locking changes. Native decoding checks for every packaged screen and declared theme have been added but are not yet run; decoding does not establish navigation or rendering.

Two later recovery snapshots passed 6,075 host checks and all 12 package admissions (receipts `eb952ee7699d4c77a04d66cba4fa1303` and `a579a2a7610b46d1bdcd1664e14589ab`); both verified remote cleanup. They include corrupt-publication and USB ownership checks but predate the volume-lock and partial-catalogue changes.

## Archived 2026-11-11

The volume-lock snapshot also passed 6,075 checks (receipt `76d3e1d5995e477e8b5ade155270d428`, cleanup verified). A concurrent USB handoff race is not directly tested.

Shared-runtime sanitizer and cross-language qualification passed (receipt `9f15d1c3fb204c4d90672451c247ff62`); remote cleanup verified. Physical SD behavior remains unverified.

ESP32 emulator boundary receipt `fcca17089f69437e9225ca70cfa07567` passed 23 tests with verified remote cleanup: decoder stack was 27,312 bytes at 15 child edges, 24,328 at 12 and 20,360 at 8. This simple unexpanded screen reaches the default JSON-depth boundary; component expansion, full storage path and physical boards remain unverified.

Round physical trial: diagnostic app `ab267e511612b9072fd89dffcdea3f28196d1e72a9b5151ec6316f9559d61b41` uploaded through restricted rescue, became SDK-valid and remained USB-responsive under supervision. Settled capture showed 11 invalid or unreadable SD interface folders; chooser offered one 3D-printer demonstration. Selection returned “Storage operation cancelled or expired” after 120 seconds; no normal SD screen was shown. The last-error action showed a later `stale_render` diagnostic rather than the catalogue rejection. Card was not written; serial closed, recovery held, attempts=0, ota_0 selected, machine disabled, resource released. No claim of root-cause proof or physical SD qualification. Source hypothesis: package inspection work receives 30-second deadlines before queue execution; verify which read expired before correcting. Host receipt `8fa1824a6931495d863c28b1d7549ab2` passed 12 admissions, 1,913 screen decodes and 6,094 revision-store checks with cleanup verified; it predates the latest decoder extraction.

Round retry: target receipt `9272752dead94900a7bbb37ac47cf518` passed 23 SDK tests with cleanup verified. Supervised, machine-disabled image `de830e1ccb39dbd9148abf3d6527703add579fecd0612cdc469bde993f3b268f` reached printer-status pixels and `adoption_ready`; the prior timeout did not reproduce. Screen source, persistence and optical output remain unproven. No card write was commanded; recovery held, serial closed, resource released.

Round reboot observation: a fresh supervised boot with no injected input settled on recovery reporting 11 invalid or unreadable interface folders, not the previously captured printer screen. Reboot persistence fails under these card conditions; screen source and selection-record state remain unproven. No card write was commanded; recovery held, serial closed and resource released.


## Archived 2026-11-11

Long-bar physical trial (2026-11-10): reserved and verified exclusive custody; ROM security info reported secure boot and flash encryption disabled, and a whole-device digest matched the prior backup. Flashed and digest-verified target receipt `b665ace3f23745a390eb99bf5ab6be34` in erased slot 1, leaving slot 0 intact, and wrote a CRC-checked new-trial record only in the previously erased second OTA metadata sector. RTS and software resets did not establish a boot; with the chip watchdog reset, the trial record advanced from new to pending verification, while framed debug `hello` timed out. No SD diagnosis follows from that timeout. Restored and digest-verified the original erased second metadata sector, issued a watchdog reset and released custody. The original slot 0 selection is restored; actual original application execution is unobserved. The inactive test image remains in slot 1. No SD write or format was commanded, but the trial application's card access or writes were not observed and cannot be ruled out. The earlier 2.41-inch RTS reset also did not establish a normal boot; after reacquiring custody a watchdog reset was issued and the board released, with actual application execution unobserved.

Long-bar mount host regression: receipt `abf9278837a94678b539452cd7d85f79` passed with dispatcher cleanup verified. Revision-store tests completed 6,037 checks, including the one-bit mount double's pin and width selection, no-format setting, mount failure, retry and unmount. The same run admitted all twelve first-party packages and 2,788 listed members in a host fixture, but contained zero fonts and performed no rendering; it does not establish actual card or display behavior. Its snapshot predates the subsequent font-loader change.


## Archived 2026-11-11

Source-package extras audit: each of the eleven interface-set directories contained no unlisted local files. The demo had four unlisted files: README.md, source/author.py, source/content.json and source/__pycache__/author.cpython-311.pyc; these are authoring or generated artifacts, not proof that runtime assets are missing. No files were removed or modified.

Long-bar retained-stage readback: after the trial and restoration, read the application NVS partition without writing it, then issued a watchdog reset and released custody. CRC-checked string entries ordered by NVS page sequence show the trial reached `debug_ready`, `application_ready`, `rec_scan_begin`, `rec_scan_done`, `rec_iface_begin` and `rec_iface_done`; the next `app_main` begins a later boot. The current written stage was `adoption_ready` on that later boot, consistent with the restored original slot, not the trial. Strings were decoded from NVS entry states and CRCs using the ESP-IDF 5.5.2 partition format; erased historical entries are explicitly historical. These stages do not identify SD mount success, card presence, actual screen pixels, or the reason framed `hello` timed out.


## Archived 2026-11-11

Long-bar source gap found before the change: `firmware/components/sc_platform/board/profiles.cpp` declared its card absent and supplied no SD SPI bus; `firmware/docs/hardware.md` records the vendor's one-bit SDMMC wiring as CLK GPIO41, CMD GPIO39, D0 GPIO40. The previous storage mount called the SPI-specific FAT mount for every physical board. The ESP-IDF 5.5.2 SDMMC driver supports a one-bit slot with explicitly mapped signals ([Espressif documentation](https://docs.espressif.com/projects/esp-idf/en/v5.5.2/esp32s3/api-reference/peripherals/sdmmc_host.html)). Add an explicit transport and pin contract, validate pin conflicts, initialize the correct host without formatting, and verify safe unmount/remount and USB ownership on actual hardware; do not treat source pin information as physical acceptance. A profile regression expecting the long-bar SD device is submitted remotely before implementation.

The refreshed shared-runtime receipt `bde7b15c4bf448c5a6457bde8507b896` also passed 1,762 TypeScript tests, cross-language traces and 31 native cache cases with cleanup verified. These are host results, not physical or persistent-cache acceptance.


## Archived 2026-11-11

Round comparison setup on 2026-11-11 was abandoned after a closed input stream consumed an extra launch. Maintenance-off reboot was acknowledged, and the same verified diagnostic image was reinstalled through restricted rescue to clear the counter. A 60-second supervised boot returned to held rescue with attempts=0 and ota_1 selected; custody was released. No SD host handoff or card write was commanded in this attempt.

## Archived 2026-11-11

Round-card CNC subtree: one completed read-only, SHA-256 comparison of 229 staged files found 58 identical, 170 conflicting and one missing (`interfaces/cnc/interface.yaml`). The staged and current source manifests had the same digest at the time. This excludes the root-level shared assets and other interface families; no card write was commanded. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised run ended held in rescue with attempts=0; custody was released.

## Archived 2026-11-11

Round-card laser subtree: a subsequent read-only SHA-256 comparison found 58 files identical, 170 conflicting and one missing (`interfaces/laser/interface.yaml`); the staged manifest matched the current source manifest. Shared root assets and other families were excluded. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot ended held in rescue with attempts=0; custody was released. No card writes were commanded.

## Archived 2026-11-11

Round-card lathe and plotter subtrees: each separate read-only SHA-256 comparison found 58 identical files, 170 conflicts and the `interface.yaml` descriptor missing; staged manifests matched their current sources. Shared assets and other families were excluded. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot returned to held rescue with attempts=0. Custody was released; no card writes were commanded.

## Archived 2026-11-11

Round-card printer and Marlin subtrees: read-only SHA-256 comparisons found 58 identical, 170 conflicts and one missing descriptor for printer, and 58 identical, 173 conflicts and one missing descriptor for Marlin. Staged manifests matched current sources; shared assets and other families were excluded. After unmount and reclaim, maintenance-off reboot was acknowledged and a 60-second supervised boot returned to held rescue with attempts=0. Custody was released; no card writes were commanded.

## Archived 2026-11-11

Round-card Prusa and Smoothie GLCD subtrees: separate read-only comparisons found 58 identical, 172 conflicts and one missing descriptor for Prusa, and 58 identical, 173 conflicts and one missing descriptor for Smoothie GLCD. Staged manifests matched current sources; shared assets and other families were excluded. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot returned to held rescue with attempts=0. Custody was released; no card writes were commanded.

## Archived 2026-11-11

Round-card universal and universal-small subtrees: separate read-only SHA-256 comparisons each found 58 identical files, 170 conflicts and a missing interface.yaml descriptor; staged manifests matched current sources. Shared assets and other families were excluded. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot returned to held rescue with attempts=0. Custody was released; no card writes were commanded.

## Archived 2026-11-11

Round-card universal-large comparison timed out after 35 seconds: 196 partial results included 58 identical, 137 conflicts and one missing; no complete summary was produced. The demo comparison was not attempted. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot returned to held rescue with attempts=0; custody was released. No card writes were commanded.

## Archived 2026-11-11

Round-card demo subtree: read-only SHA-256 comparison found 89 local files identical, none missing and four conflicts: package.yaml, settings.yaml, wifi-networks.yaml and wifi.yaml. The staged manifest matched its current source; shared assets and other families were excluded. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot returned to held rescue with attempts=0; custody was released. No card writes were commanded.


## Archived 2026-11-11

The read-only comparison command can now limit its scope to a staged subtree, retaining streamed partial results on failure and identifying the scope in a successful summary. Host receipt `2a8cc13f17e046ba9e8207b87cf0d522` passed 23 tests with cleanup verified. Subtree runs at different times are not one atomic card snapshot.

Bounded round-card retry: after verified exclusive custody and read-only handoff, Linux mounted the card read-only and read a 235,018-byte `universal-large/home.yaml` file (SHA-256 `8a4bc445a5031c8f01955d875c4e39f602dec6e111024d65aaa09a356b2a7669`, matching current source). Raw block access was denied and direct file I/O was unsupported; the timed-out sector was not retested and cached reads cannot be excluded. No card writes were commanded. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised run ended held in rescue with attempts=0; custody was released.

Rescue counter source correction: explicit retries retain the three-failure latch, while already-invalid counts fail closed. Host regression receipt `313fbd1ac96341119d3a11330077b98e` and rescue target build receipt `d351a69b77bf49619dfa67cb9c682cec` passed with cleanup verified. The revised rescue is not installed; the physical board retains the previous behavior.

SD staging now rejects FAT-invalid characters, trailing dots or spaces and paths over the firmware's 512-byte limit. Host receipt `0ebe2a8a51f34f89b9474a8c41ae9f20` passed 23 tests with cleanup verified; this does not validate the physical card. The 2,788-member source inventory snapshot contains only ASCII paths; its longest path is 46 bytes.


## Archived 2026-11-11

The current staging-path validation passed the full emulated application runner and 23 SDK tests (receipt `4f27d7844e364882a0eaaf71fb7f2d0f`; dispatcher cleanup verified). The runner reported 182 emulated SD requests, eight screenshots and zero recorded asset failures at the checked Settings and Wi-Fi points. The home, Settings and Wi-Fi screenshots were visually inspected and show recognizable screens. Emulated navigation exercised only its scripted subset; it is not physical qualification or proof that every interface screen was rendered. The emulator log also contains failed outbound HTTP connection attempts.

Staging and literal-reference auditing now report interface directories missing package manifests instead of omitting them; staging rejects them before writing any package. The combined host suite passed 31 tests (receipt `88f1c283b7f344bea34a25515d403819`, cleanup verified). This does not establish dynamic navigation or physical completeness.

The revised source audit enumerated 12 families and 1,936 distinct YAML files with zero missing literal references or other reported errors. It does not examine dynamic navigation, reachability, hashes, rendering or deployed card content.


## Archived 2026-11-11

SD staging now refuses a symbolic link as the output directory before writing files; host receipt `727fbd80a9364e729c2efb1bea2d372f` passed 24 tests with cleanup verified. This is a final-component check, not a guarantee about linked ancestors or concurrent filesystem changes.

Follow-up regressions confirmed that dangling links in the interface-family directory were also silently skipped. Staging and auditing now reject those entries; the combined host suite passed 33 tests (receipt `f47a7c5bb7434c16b69a8fa4f87c1862`, cleanup verified).

## Archived 2026-11-11

Round trace diagnostic: target receipt `3e221f8f9f624a84b6180c80259d5ba3` passed 23 SDK tests with cleanup verified. Its 4,863,968-byte image (SHA-256 `1d060e72d5c56512d94541fcac8e12f2e62bd1bedcae2c1d102b8cb5ad9f69e5`) was accepted by restricted rescue update into ota_0. A supervised 60-second machine-disabled run reported trace available, application-owned SD and `sd_fonts_ready`, and returned numeric trace records through the new client command; it ended in held rescue with attempts=0 and custody released. These heap records are not SD screen-read measurements, and no card writes were commanded. The supervised trace-client host suite passed 28 tests (receipt `ec50ccb499b047ed99556ba41345e6d5`, cleanup verified).

## Archived 2026-11-11

Original round panel normal-mode status: with the replacement card inserted, the installed diagnostic image reported application-owned SD, maintenance off, machine disabled and `sd_fonts_ready` at 43 seconds. Local-only health does not prove interface admission or diagnose the original crash. A 60-second supervised session returned to held rescue with attempts=0; custody was released.

## Archived 2026-11-11

The trace-enabled round panel was captured under supervision with the replacement card inserted. The visible recovery screen reports `metadata missing cnc` and 11 invalid or unreadable interface folders, and offers interface selection and repair. This confirms the present card does not admit the complete interface catalogue; it does not prove why the original crash occurred or that the remaining interface can be activated. The application reported machine disabled, maintenance off and SD application-owned; after capture it returned to held rescue with attempts=0, and custody was released. No card writes were commanded.
