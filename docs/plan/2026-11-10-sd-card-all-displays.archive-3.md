# SD card qualification history

## Archived 2026-11-15

The cache-file prototype keeps 16 candidate slots per key across four bounded namespaces and falls back to source when full; this is not eviction or proof of full coverage. Repeated valid imports failed in receipt `677f5fd38a0c4ce58a27792cce1350e8`. The identity-validating fix passed 31 cache cases and 1,762 TypeScript tests in receipt `a1f37046290a4e30be774ccfed3f0504`; cleanup verified. The firmware-wide allocation-failure latch prevents assuming safe fallback after an exception. Integration and real-card exhaustion and interruption checks remain open.

Browser catalogue receipt `37d6a2bf60e84fc68d0a2673f3ba7d1a` passed nine tests and verified remote cleanup, including isolated revisions, incomplete publications and name collisions. This does not establish device behavior.

On 2026-11-11, the round card received the eleven remaining isolated revisions, with 2,692 files and 69,985,664 bytes read back by the add-only publisher. Together with the previously verified demo publication, all twelve staged families are present; existing card files were not intentionally replaced. After host unmount and application reclaim, a supervised boot reached `adoption_ready` by 124 seconds with SD application-owned, maintenance off, machine access disabled and all reported health fields true. Rescue returned held with zero failed attempts, serial closed and the reservation released. The captured pixels and individual catalogue entries were not inspected in this boot; full-card preservation, all-family discovery and navigation remain unverified.

The round panel reopened CNC home from SD after reboot, with a repair warning for damaged siblings; a previous final capture was black, so no transition was inferred from it. Intermediate frames then confirmed a repeat selection of CNC, which failed with `Storage operation deadline expired` and stage `adoption_package_fail`. This locates the error in package validation, but not yet in queueing versus I/O. All sessions ended machine-disabled in held rescue with zero failed attempts and released custody; reliable switching and navigation remain unverified.

A later CNC reselection returned to home. The navigation trace overflowed with heap samples; its cause remains unresolved. The machine-disabled board returned to held rescue and custody was released.

The full firmware host run reached transport tests and failed because its fixture sent an address event without the required Wi-Fi association or address. After correcting the fixture, focused receipt `21f61d5350044a67a4162a10b7590a3f` passed 134 transport checks with cleanup verified. A later full run, receipt `9cff9ba5a91c4a5ca7d74dfeb2641ab7`, passed transport but failed because its snapshot omitted `boot_trace.cpp`; cleanup verified and the snapshot manifest is corrected. The complete host suite still needs a fresh pass.


The long-bar lacks qualified composite storage; staging needs a transfer route or physical card access. Importer and downloader have no firmware callers; import activates on finish. Digest-named revisions are discoverable, but root fonts need safe transfer. Import readback and cancellation before sealing pass host receipts `f21a1b53535a485aa9669852163a6ab7` and `725a9ca210fd4c3aa9f79b86767b8315`; physical qualification remains open.


The storage-unavailable regression failed in receipt `537bc31abce1433a8ecaabf66c97922f`, confirming that an availability error also permanently rejected valid content. Background validation now requeues unavailable, removed, busy and I/O errors after its quiet interval; receipt `412178a9f00146b49b6f545b9ec623f2` passed 253 checks with cleanup verified. This does not establish actual card-removal recovery, and a failed mount may still require a restart.


Timing preparation: navigation-only tracing included `nav_heap_*` events and lost records; receipt `6a5388334aba4cee8be13f4fcd86135a` reproduced overflow in the host protocol. Receipt `38a43138429f4d6f816c918857f3d951` passed the filter and sequence regression, with dispatcher cleanup pending. Built-in flash decompresses members, whereas writable flash reads files; identify the flash source and compare matching bytes. Existing `core_decode` combines parsing, expansion and typed decoding, so separate stages still need instrumentation.

Round navigation-filter target `760d8de38de74aac8fde7f8ab003ac58` compiled and passed 23 SDK tests; its 4,874,816-byte image SHA-256 `1c2074099a2e6ea386c1eb15d7161ccfb67f8843d37db0ef9114615c4479df2b` was installed through rescue. A supervised retry selected “Info screen” and captured its Marlin-style home, establishing one SD interface switch; the preceding timeout leaves reliability unverified. Wi-Fi remained enabled, machine access disabled, rescue held with zero failures and custody released. Title-drawing records still overflowed the navigation trace; optical output and reboot persistence remain unverified.

Supervised round-board boots restored Info behind the SD repair warning. After dismissing it, captured navigation reached Settings and the Interfaces chooser, visibly listing the 3D printer demonstration, CNC and Info. Complete navigation and catalogue coverage remain unverified. Runs ended in held rescue with zero failed launches and released custody; no SD writes were commanded.

A traced 2.41-inch hello was accepted by the Linux serial driver but received no reply in four seconds; delivery to the board is unknown. The client exited, serial closed and custody was released; no reset, flash or SD write was requested.

Root configuration read: host receipt `235e6d3a07be48f59117114449d10d55` reproduced a media error misclassified as truncation. The reader now discards partial output, reports an I/O error and marks storage failed; corrected host receipt `b5a94e4a6dcb4ae291559c5ff89eebd6` passed 402 revision-store checks including remount and configuration readback. Cleanup verified for both. Physical recovery remains pending.

Package read-error regression: host receipt `6920a90f0c6c4f4badf33e2cf9c4af69` passed 6,123 revision-store checks, including injected clean short reads and stream errors; dispatcher cleanup verified. Actual SD failure behavior remains unverified.


Smaller-strip diagnostic target `7255db02fd084df68254a0ccecdcc8d2` passed 24 SDK tests, booted as confirmed ota_1 with local health and machine control disabled, and returned to held rescue. Selecting Info screen failed: the instrumented inspection reported 29,498 ms in the storage queue and 502 ms in the call before its 30-second deadline. The coordinator can issue 32 inspections at once; the firmware starts their deadlines before the single storage worker handles them. This establishes a deadline/queue interaction, not that every preceding operation or the SD card itself is healthy. The board was released; full physical acceptance remains open.

Literal entry-screen reachability audit: demo 37/46 YAML members; the eleven other families 168–174/182–185. See `2026-11-10-sd-reachability-review.md` for all unmatched members and limitations. No rendering or physical navigation was tested.

Inspection deadline regression receipt `1636e571455d401db421b4abeeef5ef3` failed at the expected read after a simulated 31-second queue delay; remote cleanup verified. The implementation now uses the package-wide deadline and retains separate diagnostic queue timing. Corrected host and target results and physical selection remain pending.


Failed activation now cancels matching admitted and deferred inspections. Executor receipt `d5d41c986fe241b9aa57e72b6fa1d05e` passed 284 checks. Round builds `a620d913dc3e427494455f62e38767c1` and `8b16d792bc62480b8dde29c93c053aa7` passed 24 SDK tests and cleanup; both images are 5,258,768 bytes, exceeding the 5 MiB update slot. Later receipt `988b9318bddd4b55a303a064739d1b47` also passed 24 SDK tests but produced a 5,259,040-byte image. Physical verification remains open.

Round deadline retry: target receipt `8c1f3b7d0eb644ca8edde273a3532efd` passed 24 SDK tests; supervised selection of Info reached the rendered Info screen where the prior attempt expired. The machine remained disabled; held rescue reported zero attempts and custody was released. A diagnostic navigation trace recorded an SD screen read of 244,102 microseconds and request-to-LCD completion of 980,439 microseconds; it is not a controlled flash comparison. Repeated switching, navigation and reboot persistence remain unverified. Long-bar target receipt `2f01a44282e64d6d94bdbb7aba2119c1` and 2.41-inch target receipt `a8b2d1b3fb2448c4bad1dafd9585213b` each passed 24 SDK tests; physical qualification remains open. The first five-inch build was rejected before compilation for unsupported USB debugging; supported-profile retry receipt `4c0fcf46597b4ab6aecbdd921a72809d` passed 24 SDK tests with cleanup verified. Physical identification and qualification remain open. After correcting the test clock reset, host receipt `afee9c95c2884edc9c7806277c1b07ac` passed 407 revision-store checks and associated settings suites, with cleanup verified.

Round hardware follow-up: selecting Universal from Info rendered the Universal home screen, and Universal remained visible after a supervised reboot. Startup warned that some SD interfaces need repair; catalogue qualification remains open. Info was selected again and visually confirmed before held rescue and resource release. This verifies one switch and reboot, not all interfaces or navigation.

Font audit: text-entry and default labels previously used compiled Montserrat 14 after SD fonts loaded. They now request the SD font provider. Round target receipt `e42783589b954a2eadd7464d5d32761d` includes these changes and cache-handle cleanup; 24 SDK tests and dispatcher cleanup passed, but the 5,258,848-byte image exceeds the update slot. It predates the latest catalogue diagnostic; physical verification remains pending.

Round target receipt `14d32b256501488884c6ddb3bb755d63` disables optional hot-path optimization: 24 SDK tests passed and the 4,874,576-byte image fits. Restricted rescue installed it; supervised boot reached SDK-valid local health with machine control disabled. Diagnostics reported `metadata missing cnc` and 11 rejected folders; their contents were unchanged. Rescue returned held with zero attempts and custody was released. Font rendering, full navigation and timing remain unverified. Newer uninstalled receipt `21d6732211ad4eedac4cd01a46fa0f16` also passes 24 SDK tests and fits at 4,874,640 bytes; it includes import cancellation changes.

Host settings receipt `0fed79cff2c841ac99f90f73157474eb` passed the cache-file and pipeline suites, 407 revision-store checks and related settings/network checks, with cleanup verified. Allocation-failure injection and cache integration remain open.

SD emulator receipt `2a5450dc61a84bd19f4751adcbaff1a7` timed out before final capture. Isolated retry `5c7edf87f5a2461b8d3e343c6b0d61bc` passed with 182 SD requests, eight captures and 24 SDK tests; cleanup verified. Home, print, settings and Wi-Fi captures were inspected. Hardware remains unverified.

The 2.41-inch board's framed application hello received no response; a separate no-reset, no-stub bootloader identification timed out writing to USB serial. Its firmware and maintenance state remain unknown. No reset or flash write was issued, serial was closed and custody released.

Later long-bar target receipt `a11dc5e34599457ea0e6229289fa21dc` includes the importer changes and passes 24 SDK tests with cleanup verified; the 5,205,920-byte image has not been installed or physically qualified.

Current 2.41-inch target receipt `ed9c9c939bc54bb3a3ff065b21eecd2e` passes 24 SDK tests with cleanup verified; the 5,198,192-byte image has not been installed and the board remains unresponsive to identification.

Current five-inch target receipt `634c86930c1247cfa57fd8c69eedd613` passes 24 SDK tests with cleanup verified; its 5,216,096-byte image is uninstalled and board identity and physical SD operation remain unverified.

The Wi-Fi task reports that its subsequent read-only round-card inspection ended with the card reclaimed, maintenance disabled and held rescue reporting four launch attempts. Do not initiate another manual trial before a verified update; actual startup metadata health remains unresolved.

Supervisor host receipt `a2cf8612bcef42d184fd6a565b2399b9` passes 30 tests with cleanup verified: read-only flash handoff and return are permitted, while writable flash handoff remains rejected. Matching SD/flash timing remains unverified.


Host receipt `c0335c6d49b34eb88c4bdab97a064ddd` passed admission for 12 interfaces, decoded 1,913 distinct screens without errors and passed 6,164 revision-store checks; cleanup verified. This did not render screens or qualify any physical board.

Round-card comparison: supervisor exposed both flash and SD read-only; Linux reported both block devices and mounts read-only. Five corresponding demo screens (`home`, `settings`, `files`, `printing`, `about`) had different lengths and SHA-256 values, so they are not comparable timing inputs. Both mounts were unmounted; the application disconnected around SD reclaim, and supervisor recovery hit a transient USB enumeration exception. Kernel evidence shows a flash USB read timed out after 30 seconds and a USB reset preceded the disconnect; the cause and the relationship to reclaim are unproven. Rescue subsequently reconnected; both volumes returned to application ownership, maintenance was cleared, normal startup reached recovery health, and held rescue reported zero attempts before release. No card file writes were commanded. Physical read-only write rejection remains unverified.

Five-inch coordination update (2026-11-13): another owner reported that a reduced-buffer Wi-Fi diagnostic remained responsive initially but showed no ready raster and failed configuration/storage health; a subsequent startup trace timed out after the serial interface stopped responding. That owner reported restoring the original valid boot selection and releasing the board. These reports do not qualify SD operation; verify fresh identity, custody and actual installed state before this task uses the panel.

Five-inch normal-profile build receipt `eb5435bffdac4c0889184f09c9f7c02e` reports exit zero and 24 SDK tests passed; its 5,216,272-byte image has SHA-256 `052494bca445c0af2120ab593cfbf9a1a902a0892a3766cffa6fab2910d27ab6`. Dispatcher cleanup was verified. This snapshot predates the serial upload integration, does not enable the diagnostic UART, and was not flashed or physically qualified.

Passive USB inventory on 2026-11-13 showed Espressif serial identities `80:B5:4E:D7:B8:E8`, `28:84:85:8D:5B:08` and `28:84:85:B1:5A:44`, plus one CH340 serial adapter. The known round and 2.41-inch identities are present; the long-bar identity and CH340 association still require fresh verification under custody. Enumeration opens no serial port and does not establish boot mode, working firmware, card presence or SD operation.

Under a fresh exclusive long-bar reservation on 2026-11-13, passive enumeration again found serial `28:84:85:8D:5B:08`, matching the long-bar MAC identified during the earlier ROM readback. No serial port was opened and no reset, flash or card operation was performed. The chatroom claim and resource reservation were released. This corroborates the identity, not the current firmware, SD or display behavior.

Under fresh exclusive round-panel custody on 2026-11-13, the rescue client reported held rescue, zero failed launch attempts, settings ready, boot selection `ota_0`, and no active upload. The client was closed and custody released without launching the application or writing flash or SD. This establishes the observed rescue status only; normal boot and the installed application's current SD behavior were not tested.

Under a later exclusive long-bar reservation, the debug console accepted a read-only inspection of `interface-demo/package.yaml` but returned `content_case_mismatch`, zero bytes and no digest. The diagnostic result was cleared, serial closed and custody released. This does not distinguish an absent expected path from a case mismatch and does not qualify SD content or card presence.

A later read-only long-bar framebuffer capture showed “Printer status”, “DEMO · No machine” and “Local demo”; some labels visibly wrapped and clipped. This software raster does not identify the screen source or establish SD operation. No input, reset, firmware or card write was requested; serial was closed and custody released.

Round SD follow-up: diagnostic target `630f1653a69e43fcb7f46b85baeed81a` passed 24 SDK tests and was installed through rescue. One mount reported `no_mounted_card`; eight supervised restarts mounted successfully; the cause remains unknown. The create-only revision `sc-c070622e729a5eb3d54e1b7de7fc028f6a5f5279` was read back and selected; the demo home rendered and reappeared after reboot behind the existing repair warning. Held rescue returned zero failed attempts and custody was released. Pointer navigation to Print rendered; other routes and boards remain unverified.

A later supervised round-panel trial reached the SD demo Settings screen, but an injected tap on the Bed leveling button had not changed `screen=settings` after 15 seconds. The capture showed the intended button at the tapped coordinates. The asset-status failure hashes match `icons/droplet.png` and `timeout` among current source candidates; FNV identifiers are not unique and do not establish cause. The application reported machine disabled and both volumes application-owned; held rescue reported zero failed attempts, serial closed and custody released. Return navigation was not reached.

A supervised retry with 45-second settling reached the SD demo Settings, Bed leveling and Front left bed-corner screens; the on-screen Choose next corner link returned to Bed leveling. Captured rasters and reported screen identities agree, and asset-status reported zero failures. The retry does not establish why the preceding 15-second attempt missed its transition, prove optical output or physical touch, or qualify other routes. Its retained trace reported lost records, so it does not provide a valid correlated transition timing. Machine access remained disabled, held rescue reported zero failed attempts, serial closed and custody was released; no card or firmware write was requested.

Further navigation evidence: `2026-11-14-sd-navigation-evidence.md`.

Current provisioning and emulator evidence is tracked in `2026-11-14-sd-import-stack.md`. The latest full host suite passed all twelve first-party interface admissions and 1,913 screen decodes, but its fixture contained no fonts and did not render. A synthetic 128-member serial import passed in the emulator; its empty members, diagnostic stacks and longer deadline do not qualify representative packages or physical writes. Firmware font upload is not connected, transfer identities are not restart-safe, and the persistent cache remains unintegrated. All board/interface matrix cells remain unverified until the required physical evidence exists.

Round SD chip-select safety: host regression receipt `50a97816cc6c44cb8ef66dab6ef62514` reproduced clock pulses after a simulated expander release failure. After stopping clocks on that failure, receipt `9f0c66bb4b0245329b15a7bdbb228cb4` passed the focused production-path cases with dispatcher cleanup verified. The successful cases also cover startup clocks and command-error cleanup. Round diagnostic target receipt `e165f7e79cca46c2a72300fd092bfed6` passed 24 SDK tests with cleanup verified; its 4,908,064-byte image fits the 5 MiB secondary slot. Rescue verified and installed this image in ota_1. One supervised startup reported SD ready and application-owned, SDK-valid and machine disabled; no SD file writes were requested. Following a short diagnostic session that returned with one unacknowledged attempt, a 60-second supervised session returned to held rescue with zero attempts; serial and exclusive custody were released. The release-failure branch was not physically injected; this finding does not establish the cause of intermittent physical SD mount failures or prove stable mounting.

Eight subsequent supervised round-panel starts on that diagnostic image each reported SD ready, application-owned, SDK-valid and machine-disabled at approximately two seconds, before interface selection; each returned to held rescue with zero failed attempts. No SD file writes were requested, serial was closed and custody released. These eight observations add reliability evidence but do not prove the earlier intermittent failure fixed, establish its cause or qualify screen navigation.

A further supervised startup on the same diagnostic reached `adoption_ready` and `screen=home` with SD ready, SDK-valid and machine-disabled after 176 seconds. Its captured framebuffer shows a printer status screen behind the warning “Some SD interfaces need repair”; the capture alone does not identify the home screen's source. No input or SD file writes were requested; rescue returned held with zero attempts, serial closed and custody released. The warning and all-interface qualification remain open.

A later read-only diagnostic on the same image repeated the previously observed catalogue result: the first rejection was `metadata missing cnc`, with the bounded debug response truncated after a count beginning `11`. The current source manifest for CNC does list `interface.yaml`; that does not establish which manifest is on the card or why the card's entry failed. No input or SD writes were requested; rescue returned held with zero attempts and custody was released.

A supervised device-side read and hash of `interfaces/cnc/package.yaml` returned 38,469 bytes and SHA-256 `425d7370eea65cf2e51a069786b76747cdcefbb252053c55280c0439c2096d49`; the then-current source manifest was 41,507 bytes and SHA-256 `0252d67c5d36c70e79b1559828a5793cb5d2fb6095c2e295e16803fbb776f267`. This confirms different manifest bytes, consistent with stale card content, but the hash does not identify every differing member or explain other rejected packages. No SD writes were requested; held rescue reported zero attempts and custody was released.

The previously absent 2.41-inch display's known USB serial `28:84:85:B1:5A:44` reappeared. Under exclusive custody a single framed `hello` timed out; the operating mode, maintenance state and SD status remain unknown. The serial client was closed and custody released without reset, firmware update, input or SD write. USB enumeration alone does not establish a running application.

A fresh isolated staging run validated current manifest-pinned bytes for all 12 interface families and all nine generated fonts. The 11 non-demo revisions in the earlier staged set have different manifest identities from this snapshot; the current demo revision was published separately. The newly staged set is not evidence of card installation, on-device admission, rendering or physical acceptance.


## Archived 2026-11-15

On 2026-11-14, a fresh read-only reconciliation found no member identity, size or digest differences between the inventory and all twelve current manifests, and no size or SHA-256 differences among the 2,788 inventoried member occurrences (2,623 distinct source paths). This does not validate card contents, rendering or runtime navigation.

The inventory counts shared screens once per consuming family; its 1,913 distinct path-and-digest pairs match the host decoder. Receipt `a7862a83d81c4290b04b499d593c1f73` passed all twelve admissions and decoded all 1,913 distinct screens, with 2,788 member inspections and cleanup verified. Its 2,648 source files under the interface trees match current hashes. It did not include fonts, render screens, select variants or exercise a physical card.

A fresh current-source literal-reference audit on 2026-11-14 completed with exit zero: all 12 families, 1,936 distinct YAML files and zero missing literal navigation or asset references. Dynamic destinations, reachability, member hashes, rendering and physical card contents were outside this check. A separate read-only hash and length comparison against the current manifests found zero mismatches or missing files among 2,788 listed member occurrences across the 12 families; this does not verify deployed media.

## Archived 2026-11-15

Font inventory: `firmware/tools/generate_sd_fonts.py` enumerates sizes 12, 14, 16, 18, 20, 22, 24, 28 and 32. Its header says most faces load from SD, while `docs/esp32-debug-interface.md` says the S3 compiles all nine; the S3 default config currently enables eight sizes and the common default enables 14. Resolve actual per-board build overrides and runtime font source during implementation; do not infer SD font use from staged files.

The `debug_ready` stage is recorded unconditionally after `debug_start` returns, including its driver-install failure path. It establishes that the call returned, not that a debug session was installed or could answer; use the console-enabled diagnostic image to distinguish those cases.

Persistent-cache investigation: the native core already has a versioned compiled-document representation used by its in-memory definition cache. Whether it can safely support a persistent SD cache, including integrity, invalidation, interrupted writes and bounded resource use, requires further investigation and actual-board measurement; its existence alone does not establish feasibility or correctness.

## Archived 2026-11-15

The separate TypeScript check failed in receipt `b9d5eb8a931a45769503e107a894a601` because two gesture tests supplied `node_id` to a button-activation event, which the contract does not allow. The tests already focus the intended target before activation; their helpers now send the contracted activation event without that field. The fresh type check passed in receipt `16ad22240995413996e47e72fecab52f`, with matching test source hash and cleanup verified; the affected runtime tests still need rerunning. Cleanup of the failed attempt was also verified.

The two-button reader regression failed as expected in receipt `9a1956275c97455eb8421e3022e4e309`: the prior recovery focus cycle activated the only action when the user tried to read the long message. An initial retry failed before execution with dispatcher exit 75 (receipt `62d11553f1004fef95019dc50b38dc60`); the subsequent retry passed 159 interaction checks in receipt `d3359a87488746b0abde5b9c46563146`, including reading forward and back and returning to the action. The tested interaction source hashes match and all three cleanups were verified. The host fixture does not compile or rasterize the hint; visible hints, all input types, target compilation and physical rendering remain open.

## Archived 2026-11-15

SD ownership regression: receipt `b348b0b9ce2a4d7bbca991dd8f2873e4` demonstrated that an unguarded read permits concurrent unmount; remote cleanup verified. Font loading now executes under the same volume mutex as unmount and USB handoff, with a mount-generation check and explicit unavailable-state rejection. Host receipt `831367df0008491fb0539aa8289f4b1a` passed 6,094 revision-store checks, including serialized read/unmount, plus all twelve interface admissions; its fixture did not include fonts or render screens. Full-app emulator receipt `bf39aff368ea458ca39f973ce5fbddbc` passed scripted navigation with 180 emulated SD requests, eight screenshots and all 20 SDK tests. Both receipts verified remote cleanup; direct USB handoff, physical removal and corruption remain unverified.

ESP32 emulator receipt `2ca8ebab9bdf45ef920924535a99d3a8` passed all 22 SDK tests and verified dispatcher cleanup. Nested screen validation used 20,360 bytes at eight child edges and 24,328 bytes at twelve; both pass the 30,720-byte regression budget. The earlier twelve-edge candidate used 34,200 bytes and failed (receipt `5086b26521ce4c3f9c395d186d733900`). These measurements exclude the full storage path and do not prove the round-board crash cause or physical recovery.


## Archived 2026-11-15

Recovery geometry source review found that recovery text is centered relative to a 360 × 360 baseline while buttons and touch hit boxes use fixed x=80–279 and y=216–299 coordinates. On the 172-pixel-wide profile the text extends beyond the viewport and buttons are clipped; on taller profiles the text can overlap the fixed button region. A host regression exercising the actual recovery frame and center touch on all four dimensions is running before a fix. Optical output and physical touch have not been tested.

The recovery host regression reproduced the narrow-display bounds failure in receipt `3e4c4be7fbbe441e84077eca19ef6405` with remote cleanup verified. Recovery text, button drawing and touch hit testing now share viewport-sized geometry; the focused host retry is running. Target compilation, visual fit, physical touch and recovery revision-label disambiguation remain unverified.

The strict native firmware-language compilation exposed three misleading-indentation errors in the shared input source (receipt `41441067b0194f3ba13fad3ce17946a9`). After formatting the affected statements without changing their behavior, the same check passed in receipt `22af533d13de4a4fa5f03baadc007481`; the current input source matches its snapshot and cleanup was verified. This is a compilation check, not a display qualification.

Shared TypeScript and native runtime tests and cross-language traces passed in receipt `b1bcaf0fe662433197e08f2c2f0ee3d0`; the corrected gesture test and selector content match current source, and dispatcher cleanup was verified. The native runtime test file has since changed for the stricter drawing-limit test, so this receipt does not verify that newer case or hardware.


The stricter native selector test passed in receipt `06e338b89ba545c6b794ad75de21f078`: 64 entries on a 172 × 640 viewport with the firmware limit of 256 draw primitives, including selection of the offscreen final identity. The test and selector content match current source; the input source differs only by the separately compiled formatting fix. Cleanup was verified. This is runtime evidence, not raster or hardware qualification.


The recovery chooser now includes the same installation folder identity used by the selection operation, ahead of the title and description; rendering and physical selection still need verification. A touch regression exposed a different pointer moving the text during a drag (receipt `b02626bc02ba4397817195098a152076`); after pointer capture was corrected, 173 host interaction checks passed in receipt `10ef34d5b7ac45e1832abdaeea061f58`. A further 176-check pass in receipt `50162dfa5fde4bc9af6b17c6282205f7` also verified that a second pointer cannot activate a choice during the drag. Relevant current source hashes match and all cleanups were verified. Current round target compilation and physical touch remain pending.


Recovery scroll regression receipt `536ce9d3b71b49f18b82433835ba2252` reproduced the missing text movement while confirming no action fired. An initial measured, clipped scroll and drag implementation passed 148 host interaction checks in receipt `ddabbb3c00aa48b1bacdf43dbe3510f3`, with matching affected source hashes; cleanup of both attempts was verified. The new test sends a scroll event and does not rasterize or exercise a physical gesture. Physical-control access, full installation identity, untruncated Unicode text, raster fit and hardware recovery remain open; the initial change alone is not the completed recovery design.


The 512-byte cutoff failed the long-Unicode diagnostic regression (receipt `92660a53aa4a40adbbe558ba56887bb4`). Recovery now keeps up to 4,096 message bytes, stops at a UTF-8 codepoint boundary and marks any omitted remainder explicitly. The host interaction suite passed 164 checks in receipt `cb26ca99a0dc44f781c5ffe8c8ca0467`, including the original failure and a multibyte cutoff; affected source hashes match and dispatcher cleanup was verified. Longer messages are deliberately truncated, not fully readable. Actual display rasterization, touch gestures and physical controls remain unverified. The full-app emulator failure receipt `c37bd953143c4b5680f3e2b7bfa50774` also has verified remote cleanup.


For the full-app emulator timeout, the tooling now includes observed input-dispatch and trace-loss counts in timeout diagnostics. The missing-diagnostic regression failed as expected in receipt `177573c3bb4c44269b0baaad53970f68`, and all 24 tooling tests passed after the change in receipt `e2ff244bcf294f16b76974cf873bd832`; source hashes and both cleanups were verified. Full-app retry `7cd2ec7ebbb8442497484f295bc11a81` passed the previously failing Home–Print–Settings–Wi-Fi–Home script, with 184 emulated SD requests and 24 SDK tests passing; remote cleanup was verified. That script did not visit the interface selector. A new selector route and exact screen-identity check have been added, but their end-to-end result is pending. The identity helper passed 25 host tooling tests in receipt `edb2ad5f6e314abd94d890d2b306169b`, with remote cleanup verified. The later tooling attempt could not complete because the local build disk was full; its remote job was retained. Emulation does not qualify physical SD or display behavior.


The selector emulator attempt in receipt `62bf12209c7c4fb88e009b0a3ea98aea` reached Settings but still reported `screen=settings` after the selector tap and an input-related frame. Cleanup was verified; selector navigation did not pass. A bounded exact-identity wait has been added without replaying input, but whether the original outcome was a slow transition or a missed tap is unproven and the full emulator route must be repeated.
The bounded identity wait's regression first failed in receipt `e858ff490868426bb11e361a585d04a6`; all 27 tooling tests then passed in receipt `31f94c6bb193417086e263a497bb9e36`, with both cleanups verified. A fresh full-app attempt is running; these host tests do not prove the selector opens.


Narrow demo-home repair design: preserve the four existing icon-labelled actions and their targets, but use a single-column compact layout for tall viewports at or below 200 pixels wide. Retain the existing tiny-height and wider/round layouts; a taller scrollable column avoids squeezing labels into half-width buttons. Test variant selection, full action identities and usable geometry on 172 × 640 plus unaffected wider and short viewports; regenerate only the affected authored screen and manifest after checking for concurrent changes, then inspect a raster and qualify the physical panel. The currently installed image may differ from current source.


On 2026-11-15 a fresh exclusive, read-only 2.41-inch trial found USB serial `28:84:85:B1:5A:44`, but `hello` timed out. The client closed and custody was released without reset, input, firmware update or SD write. USB enumeration alone does not establish running firmware, the cause of silence or card readability.


On 2026-11-15, a separately reserved 2.41-inch ROM identification entered the downloader without issuing a flash or SD write and confirmed MAC `28:84:85:B1:5A:44`. A watchdog reset was issued; the original serial re-enumerated but application `hello` timed out. Serial closed and custody released. Boot selection, automatic application effects and card state were not observed or compared, so the reset does not qualify recovery or establish data preservation.


A read-only 2.41-inch inactive-slot inspection was interrupted before it produced a file. A fresh ROM connection confirmed the same device and issued watchdog return; its serial re-enumerated and custody was released. No flash or SD write was commanded. The inactive slot identity, application execution after return and automatic card effects remain unverified.


A fresh exclusively reserved long-bar read-only debug session answered `hello` but returned `unsupported` to `sd-import state`. The client was closed and custody released without input, upload, reset, firmware update or SD write. This does not prove the card contents or rule out an import implementation that requires a different enable sequence; no transfer was attempted.


A further exclusively reserved read-only check of the 2.41-inch display found its expected Espressif USB JTAG/serial identity `28:84:85:B1:5A:44`; passive serial produced no bytes in eight seconds. This does not distinguish a quiet application from a stopped or otherwise unresponsive device and does not establish SD or firmware state. No reset, firmware, input or storage write was made; serial closed and custody released.


The available webcam view on 2026-11-15 did not identify the five-inch display or its USB adapter. No serial command was sent to the unidentified CH340; the board/adapter association and physical qualification remain open.


A further exclusive 2.41-inch ROM read of both OTA selection sectors found CRC-matching sequence 1/state 2 and sequence 2/state 4 records; the latter is an aborted trial, leaving the first valid selection. After watchdog return the serial re-enumerated but hello timed out. No flash or SD write was commanded; application boot and any automatic card effects remain unobserved. Serial closed and custody released.


The nine generated fonts in the revised-selector staging output match the sizes and SHA-256 values in the prior emulator font inventory. This checks staged bytes only; physical font publication and rendering remain unverified.


The board-candidate inventory has exactly 8,180 unique screen/board pairs across four profiles, including 48 selector pairs with no authored variants. This checks coverage of the candidate index, not runtime variant choice or physical display behavior.


A fresh long-bar raw-console trial booted the verified slot-1 diagnostic image and reported the same unavailable interface directory. Both its catalogue and mount source hashes match its receipt, confirming SD FAT mount but not directory contents or screen loading. The AXS15231B touch controller did not acknowledge. NVS differed from the prior readback, though the fresh bytes contained no `host_config` key; no NVS write was commanded. The original OTA sector was restored and verified, slot 0 boot was captured, serial closed and custody released. Card contents were not compared. Safety correction: the matching board source can drive TCA9554 EXIO5 if the expander responds, despite the open TODO restriction against driving it before the board revision is confirmed. The warning-only capture does not establish whether this happened; do not repeat that image. Current source leaves EXIO5 untouched, and the later long-bar build receipt matches that source; hardware behavior remains unverified.



## Archived 2026-11-15

The five-inch confirmed-profile target receipt `4195c6bf833646749e76b7ef23df96d9` passed compilation and 25 SDK tests with verified remote cleanup. Its 5,229,008-byte application has SHA-256 `5e49814ff0e40277986647edbf85123cfc8d6b9317dfe6df9372e2180e3a7ec1`; its demo home, package manifest and board-profile defaults match current files. It was not installed; display identification, SD access and physical rendering remain unverified.

Full firmware host regression receipt `baaa76ddf1fa404dab068dd0678fcc76` passed with verified remote cleanup. It admitted all twelve first-party packages, inspected 2,788 members and decoded 1,913 screens without errors; the fixture included no fonts and did not render. Demo home and manifest, revision storage and native prefetch test hashes match current files, while `firmware/main/composition.cpp` has changed since the snapshot; therefore this is not a full current-source or physical acceptance result.


## Archived 2026-11-15

A separate supervised round-display run read `home.yaml` from each of the eleven staged non-demo SD revisions through the firmware storage worker. All eleven lengths and SHA-256 hashes matched their staged copies; warm read-and-hash times ranged from 277,503 to 1,097,744 µs for 25,798–235,018 bytes. Supervisor returned held rescue with zero failed attempts and custody was released. The installed application identity was not independently checked, and these file reads do not establish catalogue admission, screen decoding, rendering, selection, navigation, other members, fonts or a controlled flash comparison.


## Archived 2026-11-15

Current font-validator host receipt `2a93e4cfe3bb4cc8a4b265deada9a338` passed 163 checks across nine generated sizes, including malformed tables, truncation and read failures; source hashes match and remote cleanup was verified. Decoder allocation failure and real-device font recovery remain unverified.



## Archived 2026-11-15

On 2026-11-15 the exclusively reserved round display inspected `package.yaml` from all eleven newly staged non-demo SD revisions through the firmware storage worker. Each read completed without error and all eleven byte counts and SHA-256 values matched the staged source; measured read-and-hash times ranged from 240,708 to 286,700 µs for 41,507–42,017 bytes. The supervisor returned held rescue with zero failed attempts and custody was released. These reads do not establish catalogue admission, member or font completeness, rendering, navigation, persistence or a controlled flash comparison; the installed application identity was not independently rechecked.


## Archived 2026-11-15

Font host receipt `1baa94327f8e48c18f24cb9278089889` passed 163 validator checks and 64 decoder checks over nine generated sizes, including forced decoder allocation failures and leak checks; all seven source hashes match and remote cleanup was verified. The decoder host test uses a display-library double. Separately, the 2.41-inch SDK build receipt `8587954f181d4adb8b91dead15149006` passed a simulated-filesystem test using real LVGL: five corruptions, failures at nine allocation positions and glyph parity against the LVGL loader. It reuses one generated face for the size cases. Relevant font source and test hashes match; actual card recovery and other generated faces on LVGL remain unverified.


## Archived 2026-11-15

A confirmed-profile long-bar debug target including the revised home screen compiled and passed 25 SDK tests (receipt `2435f106ad9342cdbc963aef990faf64`, remote cleanup verified). The 5,274,176-byte image has SHA-256 `cd0f49e30d6ad0c6cf67fa901489de4fc87a6883baa0b33508691a199e26460b`; it was not installed. Both application slots contain data, so this result alone does not establish a safe update, rendered fit or physical SD behavior.

The retried full ESP32 host suite passed in receipt `968ee001082d4c9b8ea9aee721b5d804`, with verified dispatcher cleanup: all twelve first-party interfaces admitted, 2,788 member inspections, 1,913 distinct screen decodes and 6,287 revision-store checks. Its snapshot predates the latest selector and recovery geometry changes; its fixture contained no fonts and performed no rendering. It is not current-source or physical qualification.

Round selection diagnostic receipt `eb3c739c241441e1b726f9357d03466a` passed 25 SDK tests, but its 5,302,736-byte image exceeds the inactive 5 MiB slot and was not installed. A size-optimized build also passed (receipt `35ec42153f684be4ba22487d7ceb84f0`) but had the same size. With speed optimization disabled, retained remote result `cb8353397db244a9acbb024c406b0639` reports 25 tests passed and a 4,915,344-byte image; the composition digest matches, but local disk exhaustion interrupted retrieval and cleanup remains unverified. Its timings would not represent normal firmware. Markers identify queue admission, not completion.

The 2.41-inch target's retained remote result `46a0988c8c2c441f8a9889d1167acb48` reports exit 0 and 25 SDK tests passed; its debug source digest matches. Local disk exhaustion interrupted retrieval, so the image and remote cleanup remain unverified and no physical readback is claimed.

Current 2.41-inch debug target receipt `8587954f181d4adb8b91dead15149006` passed compilation and 25 SDK tests with verified remote cleanup. The 5,266,288-byte image has SHA-256 `47d425793e5954a08a62829080c134d6cd0bacf010b3e6c3cec96bc2b7f206c3`; it was subsequently installed for the temporary trial below; compilation does not prove recovery, SD access or physical rendering.

A later exclusively reserved full inactive-slot read completed and verified its 8,126,464-byte SHA-256 `b7724611ff2a4fa00e6a0ceb42c1a9c78169ff678e252dd104950838afca8897`. Its 5,241,200-byte image matches the task-created composite diagnostic from receipt `cfeba981d4104335b0424a359ec2c28e`; the remaining bytes are erased. Watchdog return re-enumerated USB and custody was released. No flash or card write was commanded; application execution and automatic effects after return remain unverified. Identifying the inactive image does not establish safe rollback, SD handoff or card preservation.

A control run confirmed the chooser in its framebuffer and debug screen identity, then admitted a tap on the printer demonstration row. USB again disconnected before a three-second status read. Supervisor reported held rescue and zero failed launches, and custody was released. System USB logs show transition to the rescue device immediately afterward; the cause and completion of selection remain unknown.


## Archived 2026-11-15

The retried full-app emulator built and reached Home, Print, Home, Settings and the first Wi-Fi focus transition, then the debug reply timed out while waiting for the second focus transition (receipt `c37bd953143c4b5680f3e2b7bfa50774`). Repeated guest network connection timeouts were also logged, but their relationship to the debug timeout is unproven. The captured trace shows continuous frame activity; the emulator did not exercise the revised interface selector. Dispatcher cleanup was pending when the receipt was inspected. Diagnose the trace/debug bottleneck and rerun; this is not a selector or physical-display pass.

A follow-up supervised round-display attempt issued a pointer tap on the visible CNC interface row and disabled input; USB disconnected before the subsequent capture. The supervisor reported held rescue with zero failed launches and custody was released. A repeat also lost USB before the three-second status read; held rescue and zero failed launches were confirmed. Input admission does not prove selection completed; the selected interface, disconnect cause and persistence remain unverified.

Legacy USB/UART read-only settings diagnostics failed the new regression before implementation (receipt `97035c3f40044289a9b132754414d0a3`) and passed the debug suite afterward (receipt `472711e9351c4e3db1f1e74e0dd2cace`), with matching source and verified cleanup. Compact 2.41-inch target receipt `7b8f254b28ae40e488600d0155f4b642` passed 25 SDK tests with verified cleanup; debug and export sources match. The 5,266,704-byte image SHA-256 is `58219de714e1e37ca191fc786e448fee0b6778f144d2d15bd114cfa837a629d9`. An exclusive trial read back the image, received default settings and repeated `stale_render` diagnostics, and found `interface-demo/home.yaml` missing. Storage health alone does not establish SD mount or card contents. Original boot-selection sectors matched before and after, watchdog return was requested, and custody released. Original application execution, card and NVS effects, and physical rendering remain unverified. An initial slot read at 921600 baud failed before writes; the retry at 460800 passed. Earlier retrieval failure is in archive 3.

A subsequent controlled 2.41-inch watchdog reboot with raw serial capture showed the bootloader load the application at `0x20000`, followed by `settings_not_found`, `interface_directory_unavailable`, `content_selection_missing` and `stale_render` logs. This establishes an application startup into content recovery, not the SD mount state, directory contents, optical output or settings persistence. No flash or SD write was commanded; automatic application effects were not compared. The serial client closed and custody was released.

The full-app emulator retry passed the exact SD interface-selector identity check (receipt `59a2c742714e41d390ffbe78419d0e50`, exit 0 and remote cleanup verified). Its captured framebuffer visibly shows the Interfaces screen with the demo and machine-dashboard entries. This establishes the scripted route in emulation, not scrolling, selection persistence or physical SD operation; the previous failure may have been timing or input delivery, and its cause remains unproven.

## Archived 2026-11-16

Five-inch identity inspection found a CH340 adapter matching the documented type but lacking a unique USB serial; the available camera did not identify a panel. No serial, reset or flash operation was attempted. Custody was released; board identity and SD qualification remain unverified.

Historical USB topology evidence: the port currently hosting the unidentified CH340 adapter previously hosted an ESP32-C6. Its location therefore does not establish the five-inch board identity; the current device remains unverified.


## Archived 2026-11-16

Long-bar reset safety: the unconfirmed source profile now leaves expander EXIO5 untouched. The profile regression failed before the change (receipt `2f8b83b0543a4e6fb46c6ca00a2d75f9`) and passed all six configurations afterward (receipt `7b0a97571ab84991927d0c3ff74d124e`); cleanup verified for both. No new image was flashed; panel reset and physical SD qualification remain open.

