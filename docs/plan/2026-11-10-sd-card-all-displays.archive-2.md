# SD card support — additional history

## Archived 2026-11-11

Inventory recheck: all twelve current package manifests and all 2,788 indexed member entries were compared with the current source bytes, sizes and SHA-256 values; zero differences were found. This is a source-only check, not an SD-card, navigation, asset-decoding or display qualification.

Literal reference recheck: parsed 1,936 distinct current manifest-listed YAML files across all twelve families, traversing `kind: navigate` targets and `asset` fields. All literal targets and assets were listed in their consuming package; zero missing references, parse errors or non-string values were found in those fields. This does not cover dynamically generated targets, reachability, decoding, rendering or actual SD-card contents.

The reproducible `firmware/tools/audit_sd_links.py` source audit discovered 12 package families and parsed 1,936 distinct YAML files with zero missing literal navigation or asset references, malformed documents, missing members or unsafe paths in this snapshot. Its five focused remote regressions passed (receipt `bdc5af8ae3664eb09d616d22494f9c78`; cleanup verified). Dynamic navigation, reachability, hashes, decoding, rendering and actual SD copies require separate checks.

The current source package manifests range from 18,181 bytes for the demo (107 members) to 42,017 bytes for smoothie-glcd (246 members); the remaining ten contain 243–246 members apiece. Discovery parses each candidate manifest and separately validates its interface metadata and three screen files. These source sizes motivate checking memory, stack and duration, but the actual replacement-card manifest bytes and the failure mechanism have not yet been established.

## Archived 2026-11-11

Emulation receipt `676404e23d9b4076b70851200d09c8fb` passed 18 SDK tests and captured eight display screens with 177 emulated SD requests; cleanup was verified. Nine fonts were staged, but font source at rendering was not established. No physical behavior or corrupt-font safety follows from this result.

Catalogue mixed-validity regression passed 6,076 storage checks and admission of all 12 interface packages (2,788 manifest members) in receipt `6df4ba3edd314b68a050ad16f1bed6ce`; dispatcher cleanup was verified. This snapshot does not include the later startup discovery-status changes, decode every screen, load fonts, render or qualify hardware.


## Archived 2026-11-11

Round-card diagnostic trial: verified application `84882486853b1a74aa1611ed51aef4e7c580150a0506ced4a380b8e288455833` reached manifest decoding before USB disconnected and rescue resumed; the cause is unproven. A subsequent supervised launch did not enumerate. The board was released with rescue held, two failed attempts and no selected boot image; install a verified image before further trials. No card-data comparison or successful SD screen is claimed.

Round diagnostic receipt `8160c67656cc4a1191f7470c3efd616d` passed compilation and 18 SDK tests, with cleanup verified. Its 5,237,328-byte image fits the 5 MiB slot by 5,552 bytes; SHA-256 `b9ab77d7af1303ca103b88b26deafcbd193eedb70e9162c6a48820d9af252301`. It is diagnostic, not a demonstrated fix. A separate supervised trial recorded 20,148 bytes of stack headroom before manifest decoding, which does not measure the decoder's peak. The board remains held after two failed launches; the cause remains unknown.


## Archived 2026-11-11

A subsequent supervised attempt selected that demo, but the capture helper consumed the supervisor's final result without retaining its details, so display and preference outcomes are unknown. A separate supervised boot reported previous stage `adoption_ready`, indicating the earlier run reached the successful package-adoption callback, but not that the home screen appeared or selection was saved. Both sessions ended with held rescue and attempts=0; custody was released. Diagnostic-only markers around trial startup may affect timing.

Control runs on the same diagnostic image remained USB-responsive through 123 seconds without input and 135 seconds after demo-selection commands without screenshot transfer. The latter reached `trial_core_return`; neither run establishes rendered home or persisted selection. Both returned to held rescue with attempts=0 and released custody. These comparisons leave the earlier transfer interruption unexplained.

## Archived 2026-11-11

Round-card universal-large retry: the complete read-only SHA-256 comparison found 58 identical files, 170 conflicts and the descriptor missing. The staged and current source manifests matched; shared assets and other families were excluded. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot returned to held rescue with attempts=0; custody was released. No card writes were commanded.

Round-card font subtree: all nine staged binary fonts matched the card byte for byte in a read-only SHA-256 comparison. This is separate from the interface and shared-file comparisons. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot returned to held rescue with attempts=0; custody was released. No card writes were commanded.

Read-deadline regression reproduced the conflated SD error (receipt `8f73b8386a5f4f448e801b9153790e84`) and passed after distinguishing cancellation from timeout (receipt `19cb3f524c194455a4742f94655aa871`, 376 revision-store checks); cleanup verified. The original physical failure did not recur in these trials and its cause remains unverified.

Round diagnostic target receipt `81a98ae6efc846c3b01b6395ef2fe036` passed compilation and 23 SDK tests, with cleanup verified. Its 4,864,240-byte application fits the 5 MiB slot and has SHA-256 `fbf5065ed1f359950a07d26d5c3eaff46044d8fbdb002f341d4d8d856860ea36`; it was installed through restricted rescue for supervised trials.

## Archived 2026-11-11

Read-only inspection: host receipt `c79ecc38bc7d4271825e6b22b5631adb` tests the production storage backend against simulated drivers; supervisor receipt `ec0c9a37cd944980af560423a8441d30` passes 27 tests. Diagnostic target receipt `c3356be773074ffe96fc66ff2f6bf4d8` passes 23 SDK tests; its 4,862,144-byte image was verified and installed via rescue. Remote cleanup verified. On the original round panel, supervised maintenance entry, read-only handoff, Linux read-only mount, unmount, application reclaim and maintenance-off passed. Card folders for all eleven non-demo families lack `interface.yaml`; their existing manifests list 227–230 local members, all present by path. Demo has its descriptor; its shared paths require separate resolution. No card writes were commanded; no full before/after comparison was made. Actual rejected USB writes, physical eject/reload and complete card preservation remain unverified. Board released in held rescue with the diagnostic image selected.

Preference-error recovery: host receipt `75c7d232722446a5a08f5ba4bfa121fe` passed 6,101 storage checks, 12 package admissions and 1,913 screen decodes; no fonts or rendering were included. Round target receipt `ae4e6e46545f4da6b597ad52e63d9913` passed 23 SDK tests; both verified cleanup. The 4,861,776-byte image fits the slot; SHA-256 `54eab4d99cbdb0005d3281a8736022ce897dadf9338f037ec36fe37f5c1a0b1a`. It has not been installed; physical recovery remains unverified.


FAT hidden-attribute route: the ESP-IDF FatFs configuration enables `FF_USE_CHMOD`, and the mounted SD card has a physical-drive mapping through `ff_diskio_get_pdrv_card`. A future implementation can investigate `f_chmod(..., AM_HID, AM_HID)` on a verified task-owned cache directory under the existing volume lock; verify the correct drive/path mapping and errors on real FAT media. A dot-prefixed name alone does not set the FAT hidden attribute. The cache-file publisher now asks the SD adapter to set `AM_HID` on an owned directory and declines publication if that fails, under the storage lock. The expected failure reproduced in host receipt `4cacd0b809484b7f93281604c0c59649` (cleanup verified); corrected host receipt `faa4bf1b63c9413d96f199044150243f` passed the cache-file regression and 359 revision-store checks with cleanup verified; the target build `f2b83dc4dfd24854b8f3d726bd59662b` passed 18 SDK tests with cleanup verified (5,239,952 bytes; 2,928 bytes free in the smaller slot; SHA-256 `ce00897174f173757e1c80e1d01f04dcc0e8b131346ab88131653001565edd74`). Device FAT behavior, integration into screen loading and physical qualification remain unverified; this image was not installed.

A cache engine-identity helper now accepts only a nonzero 32-byte digest and encodes it consistently; settings/cache host receipt `dbac8bf18c7a456fa2d47c0183de81dc` passed with cleanup verified. The helper is not yet connected to the running application's firmware digest or the screen-loading path.


Native packaged-screen audit: receipt `2f3f354514f74904ad32a974f6b53835` passed 1,913 distinct path-and-digest screen decodes, 12 interface admissions and 6,081 storage checks; cleanup verified. Variant syntax is decoded; runtime navigation, rendering and physical cards remain unverified. Current settings suite receipt `639671f1e38a41368422f6f3e5a6d99c` passed 359 storage checks and network/settings checks with cleanup verified; the earlier cache-write failure did not reproduce, but its cause remains unknown.

With the checked decoder, full-app emulator receipt `b23dfc6cf7704412a49125d6ac73b41f` passed, with 182 emulated SD requests, eight captures and 19 SDK tests; cleanup verified. Hardware and real heap exhaustion remain unqualified.

Round isolated-catalogue target receipt `c76f12fb60f74e9e987c5413a25c5b93` passed 23 SDK tests and cleanup, but its 5,251,264-byte image exceeds the 5 MiB slot by 8,384 bytes and was not installed. Unlike the earlier fitting image, it enabled the optional speed-optimized rendering path; rebuild with size-focused rendering and measure performance.

Size-focused round receipt `cfc6c068cb27439795022277b303bacc` passed 23 SDK tests and cleanup; its 4,869,664-byte image fits and has SHA-256 `d976d071081cba966fad249a5562eaf30c7e36edf06266d2e18fbe215f3bd5ca`. It predates the digest-pinning change and was not installed. Rebuild current source and measure rendering on hardware.

## Archived 2026-11-11

Round diagnostic candidate receipt `6d0607a1ef3d4cc3898b64dc89022ff5` passed target compilation and 22 SDK tests with remote cleanup verified. App size 4,860,416 bytes, SHA-256 `ab267e511612b9072fd89dffcdea3f28196d1e72a9b5151ec6316f9559d61b41`; it was installed in the later physical trial below. The first 32-child boundary fixture failed JSON depth admission before measurement (receipt `f030bc2298684a60903134bb23778c04`); corrected boundary is 15 child edges because each adds an array and mapping. Full-path and physical qualification remain open.

Current-decoder host corpus receipt `ebe198ff98544d64ad7d441c04f97cf2` passed 12 package admissions, 1,913 screen decodes and 6,094 revision-store checks; cleanup verified. The fixture did not render or establish physical card contents.

Firmware isolated-revision discovery failed the new regression in receipt `517a2a596f8c494eae493b2a17cf9f5f`, with cleanup verified. The catalogue and selection paths have since been changed to carry the actual revision and check its manifest identity; current regression and target checks are pending. Remembered selections now encode the full manifest digest; integrated persistence and recovery remain unverified.


## Archived 2026-11-11

Preference identity: focused receipt `f706a7bfe8bf4c5cb2527e3a63da1d04` reproduced the absence of revision-and-digest matching; receipt `35f83714a7f24246b5526e558e14fc43` passed matching, mismatch, malformed, unsupported-version and published-package checks with cleanup verified. Settings rollback receipt `90477b994fcc4847bb58aad603f2317e` passed 328 checks including absent, concurrent, corrupt, unsupported and failed-commit cases with cleanup verified. Integrated firmware and device startup remain pending.

A subsequent 90-second supervised machine-disabled launch returned to held rescue with zero failed attempts; no card writes were commanded, serial was closed and the reservation released. It does not add screen or navigation qualification.



## Archived 2026-11-11

Current round diagnostic receipt `9f0abc3ae7fc44b5ba3f9cb8ea9f2047` passed 20 SDK cases and verified cleanup, with the confirmed round profile, machine-disabled mode and larger worker stack. Its 5,249,120-byte image exceeds the available 5 MiB slot by 6,240 bytes. Trace-disabled receipt `6d597f13f6174a6cbab31106b12661db` also passed 20 SDK cases and verified cleanup, but its 5,246,576-byte image still exceeds the slot by 3,696 bytes. Neither was installed. Size-focused receipt `ac3e94075d5342e5aeb9fe0257beb349` passed 20 SDK cases; its 4,861,584-byte image fit and installed via held rescue. In a supervised trial, USB failed again after `rec_iface_begin`, with 48,756 bytes storage-task headroom observed at 2.02 seconds. A second supervised launch did not enumerate; rescue returned held with boot=none, attempts=2. Custody released; restore a verified application before normal operation. A read-only NVS capture after the trial found checksum-valid `entry_enter candidate=2 id=aefd3536 stack_low_bytes=13476`; that identifier matches demo among the inventoried names but is not collision-proof. In the current source demo, the home variants have declared child-tree depths up to 8, versus 5 for settings; component expansion can add depth, and card bytes are unverified. The diagnostic build reports a 2,784-byte static catalogue frame, excluding nested decoder frames. Peak decode stack use and cause remain unknown. Recovery was rechecked held and released. This diagnostic does not represent normal optimized timing.


## Archived 2026-11-11

Source inventory refreshed after concurrent Wi-Fi changes: all 2,788 current manifest entries resolve to files with matching recorded sizes and SHA-256 digests; 26 package-member records changed relative to the earlier inventory. The refreshed index reflects those manifests; navigation, variants, actual SD copies and physical behavior require separate revalidation.

A before/after comparison of current written NVS entries from the long-bar backup and post-trial readback found changes only to the diagnostic namespace's `stage` and `usb_error` entries. This is a bounded logical-record comparison; it does not inspect SD contents, prove every record's semantic integrity, or establish power-loss safety.

The demo's local Settings links to its local `wifi.yaml`, which links to its local `wifi-networks.yaml`. Its separately packaged shared Wi-Fi pair is not directly referenced by the demo's local YAML; the shared Wi-Fi screen links to the shared network list. This explains the literal graph distinction without establishing dynamic reachability or actual navigation.


## Archived 2026-11-11

Persistent-envelope regression receipt `380a3079a40a4626a3abcc5cee035789` reproduced the intended failure of the unused seal/open stubs and verified remote cleanup; it also contained the older gesture-label failure. The stubs have been replaced with a size-bounded versioned envelope carrying source and engine identities and a SHA-256 corruption check. A fresh qualification is pending. No storage integration, authenticity guarantee, hardware performance result or crash-recovery claim follows from this envelope alone.

The mixed-catalogue regression reproduced the silent-skip defect (receipt `faacea61bb6042aa9cf636b5f71c2a02`); corrected-source checks remain pending.

## Archived 2026-11-11

Empty-file cancellation regression: host receipt `15942327955a4922b2daf18f4c71c41e` passed all 380 revision-store checks, including expired, cancelled and normal empty reads; the settings, network and cache component checks also passed, and remote cleanup was verified. The exact tested storage and test source hashes match the current files. The earlier physical storage failure remains undiagnosed; this host result does not prove that the board failure is fixed.

Isolated package staging now places each package and its declared shared files under a manifest-derived revision, without writing an existing card. The expected missing-mode regression failed in receipt `18fad4724e534d6494c99fcb62910024`; receipt `18d93744b0af42ee81de739cd5a176ff` passed 34 staging and audit tests with cleanup verified. The experimental single-revision publisher passed 41 staging and audit tests in receipt `4df5ae8954bd4fc6a1d98c45e9685c80`, including collision, injected write failure, tampering, bounded reads and a fresh retry preserving an interrupted revision; cleanup was verified. It has not been used on a real card; power-loss behavior, recovery procedures and firmware discovery remain unverified.

The experimental font installer adds missing matching fonts and rejects conflicts before writing; receipt `7a66bf01bf4b476b948dcbb686441448` passed 43 host tests with cleanup verified. A write-interruption regression then exposed a partial live font (receipt `5957ca04c49946549a879da57267614a`); the installer now writes and verifies a uniquely named temporary file before atomic no-replace publication. Receipt `b64e804ce0dd4bb6a23b817e1698746a` passed 45 host tests, including command-line invocation, interrupted retry and a concurrent destination collision, with cleanup verified. Actual FAT support for no-replace rename and power-loss durability remain unverified; unsupported filesystems fail without replacing the destination.


## Archived 2026-11-11

Disconnect investigation: SD block callbacks execute synchronously on the same TinyUSB task that services the debug serial connection, and the host gives a request five seconds to complete. This is a possible contention path, not proof of the failed comparison's cause; capture timing and failure evidence before changing scheduling or repeating a full-card scan. Comparison results now stream before completion, while errors omit the summary; host receipt `e820df8258df43c7a628b0d554f8d4c2` passed 21 tests with cleanup verified.

Host kernel evidence for the failed scan: at 08:08:58, an SD SCSI READ(10) at sector 53312 timed out after 30 seconds and the host reset the full-speed USB device; at 08:09:13 the device disconnected and re-enumerated as rescue. The timeout preceded the disconnect. It does not distinguish a stalled card read from the firmware or USB transport; no complete comparison resulted.

The installed TinyUSB 0.21.0~2 source limits a service pass to 16 events by default; the project configuration does not override that limit. Its mass-storage callback computes the offset modulo sector size, matching the backend's offset check. Neither observation establishes the cause of the physical timeout.

Round-card shared subtree: read-only SHA-256 comparison against the staged snapshot found four identical files, two differing responsive Wi-Fi screens and nine missing gesture screens among 15 staged assets. This is a separate point-in-time comparison from the interface subtrees. The card was unmounted and reclaimed, maintenance-off reboot acknowledged, and a 60-second supervised boot returned to held rescue with attempts=0; custody was released. No card writes were commanded.


## Archived 2026-11-11

Read-only comparison against current source manifests: each non-demo family lacks ten listed paths and has 171–174 listed paths of different sizes; demo lacks nine and has five of different sizes. Shared paths resolve at the card root. Equal sizes do not prove equal hashes. Existing manifests and shared files therefore cannot be replaced as a mere descriptor addition without accounting for existing card data. The card was unmounted and reclaimed, maintenance-off verified, and the display released in held rescue after a 60-second supervised session reset its failure count.

The hash-based update comparison passed 20 host staging tests (receipt `6287bf11732543538d8d6a5a15677676`, cleanup verified). A full round-card comparison failed with host I/O error when the supervised application stopped acknowledging and the read-only mount disappeared; its cause remains unknown. No complete comparison or before/after card proof exists; no card writes were commanded. After repeated launches drove the counter to four and invalidated recovery health, a verified restricted update restored attempts=0. During a 60-second supervised run, maintenance was off, machine operation disabled, the application SDK-valid and recovery metadata healthy. The board was released held in rescue with ota_0 selected. The installed rescue can increment the counter beyond the application's accepted range; investigate and correct this source mismatch without assuming the revised rescue is installed.

## Archived 2026-11-11

Round retry target receipt `ba8bcdf546e944c782ac151476aa5362` passed 23 SDK tests and cleanup, but its 5,257,456-byte image exceeds the 5 MiB recovery slot by 14,576 bytes and must not be installed. A new diagnostic build uses the previously fitting configuration with hot-path optimization disabled; its size and behavior require verification.

A subsequent supervised boot and injected recovery navigation displayed the chooser with `Interface 1 / 13` and the legacy demo title. Thirteen entries is consistent with the legacy demo plus twelve isolated revisions, but the capture does not identify the other twelve entries or prove they switch successfully. Rescue again returned held with zero failed attempts.

An injected switch to chooser entry 2 still displayed the checking screen after 180 seconds; supervision then ended and reset the application, so completion or failure was not observed. Selection rescans the catalogue before the package coordinator's 180-second validation timeout starts. The longer observation is needed to distinguish slow validation from a failed switch; no switch pass is claimed.


## Archived 2026-11-12

The smaller round retry target `dd4bbe484c5e42209867767198dd0e69` passed 23 SDK tests and cleanup. Its 4,874,560-byte image, SHA-256 `6d9db604da955a297b69fbdf285d0eb354166cf9ad4eb632f6d3f52442c074cb`, was uploaded through restricted rescue after an interrupted launcher was checked and retried. A 60-second supervised boot returned held with zero failed attempts, and custody was released. No timeout, screen navigation or optical behavior was exercised; the later storage-availability retry is not in this image.

Round availability-retry target `c28e2b15b20b42c4a03a412b028b79ff` passed 23 SDK tests and cleanup. Its 4,874,624-byte image has SHA-256 `ed200070899c793d4f36fa4041cc9226e3a97f0df1e056517947f02c0d7a08f3`; it fits the slot but has not been installed or physically tested, and predates the stream-error correction.

## Archived 2026-11-12

Another supervised round-board capture again selected CNC and displayed its home screen. Incremental trace collection retained a 346,553-microsecond screen-read sample and a 1,176,160-microsecond presentation trace, but substantial cursor loss prevents binding these reliably to the selected transition or comparing them with flash. Held rescue reported zero failed attempts; serial was closed and custody released. Switching reliability remains unverified.

Round stream-error target `5e82b546bb6849189b1b0352b5ad8581` passed 23 SDK tests and cleanup. Its 4,874,800-byte image has SHA-256 `ed58f8045cd5650fa06eb5b6e31519af0fd6594c78a32e48587e9c1ff28540bf` and was installed through restricted rescue. A supervised trial showed chooser entry 3, “Info screen,” then CNC home; this does not prove a switch. Trace records were lost. Machine access stayed disabled; rescue was held with zero failed attempts, serial closed and custody released. Optical output, navigation and storage-error recovery remain unverified.

## Archived 2026-11-12

Round supervised retry activated chooser entry 3 (“Info screen”), displayed “Checking selected interface from SD,” then returned “Package inspection expired during read.” Wi-Fi was enabled by concurrent qualification; machine access stayed disabled. Held rescue had zero failed launches and custody was released. This reproduces a switching failure; trace overflow prevents locating the file or read duration.

The re-enumerated 2.41-inch board's serial port opened for a five-second passive read but emitted no bytes; this does not identify its boot state. No commands or writes were sent, the port closed and custody was released. Normal-mode restoration and SD qualification remain unverified.

Round card rejection: supervised target receipt `958771df5bae434b81f324ae962ae7f4` passed 23 SDK tests and fit the slot. On the physical board the first rejected folder was `cnc`: its package manifest lacks an `interface.yaml` member. Eleven folders were rejected; the other reasons are unknown. Machine disabled, no card write commanded, rescue held and custody released.

Catalogue diagnostic host receipt `7cd4cc0912de4478beb3afb20d4c9f7a` passed 6,096 storage checks; cleanup verified.

The long-bar target with the empty-read fix passed 23 SDK tests in receipt `c7d2d58c97a548169b3082eb59900ac6`; cleanup was verified and the storage source hash matches the current file. The 5,218,928-byte image has SHA-256 `9f063f665db421a83bf857c76e0af9f81f21186b726815ccadfb52042650c500`. It has not been installed or physically qualified.

The no-hot-path diagnostic attempt `3c8838a458a04bf3b963661cc6fff12b` ran 24 SDK tests with zero failures but failed its older 23-test transcript validator; cleanup verified. The current validator includes all 24 cases. A fresh target build is pending; no image from the failed attempt was installed.

## Archived 2026-11-12

Inspection-timing target `b9759c7e8e3d4929a1284e2e60ad1c6d` compiled and passed 23 SDK tests, but its 5,259,248-byte image exceeds the smaller OTA slot by 16,368 bytes and was not installed. A size-optimized build is pending; dispatcher cleanup for the oversized attempt was pending at inspection.

Size-optimized inspection target `a7d3aaee2e8d41b78c10e283bdf3ec7c` passed 23 SDK tests but remained 5,259,248 bytes, 16,368 bytes over the smaller slot. It was not installed. The prior installable target disabled rendering hot-path optimization while this target enabled it; a diagnostic build disabling that option is pending. Dispatcher cleanup was pending at inspection.

## Archived 2026-11-12

The retry target `697d21dbe0084c8797ba652ff8ec6322` passed 24 SDK tests and cleanup; its 4,875,296-byte image was installed through restricted rescue. Its first supervised launch returned to rescue with an unconfirmed attempt. A later capture ran the confirmed ota_0 fallback, showing the saved interface title behind the repair warning; rescue returned held with zero attempts and custody was released. The previous allocation trace resolves to Wi-Fi receive-buffer initialization, requesting 1,604 bytes when 807 internal bytes were free. The SD inspection diagnostic did not run successfully, and no SD writes were commanded.

## Archived 2026-11-12

On a second supervised launch, opening the recovery chooser showed exactly one admitted interface, `3D printer demonstration`. No interface was selected, so activation, navigation, persistence and content integrity remain unverified. Machine control stayed disabled; the board returned to held rescue with attempts=0 and custody was released. No card writes were commanded.

Round activation diagnostic: target receipt `561ccb1b8fda4de3ae96b1fb5819558e` passed 23 SDK tests with cleanup verified; the 4,864,176-byte image SHA-256 `4c67f235bee96672890caefc0e159b62357b20d074ed2d41687fc72af8800c84` was installed in ota_1. During a supervised demo selection, screenshot transfer failed at byte 216,576 when the application stopped acknowledging USB supervision. A later supervised boot reported `trial_core_return`, proving the initial candidate runtime dispatch returned, not that a home screen appeared or preference persisted. Both runs ended in held rescue with attempts=0; custody was released. No card writes were commanded. Investigate the USB interruption and capture the actual screen before claiming activation.

A later delayed capture visibly showed the SD demo Printer status home, machine disabled. The board returned to held rescue with attempts=0; custody was released. A later Print attempt showed interface checking and `adoption_package_fail`, and a repeat visibly reported `Storage operation cancelled or expired`; navigation remains unverified.

A subsequent boot without input showed the recovery screen reporting 11 invalid or unreadable folders, rather than the demo. Startup deliberately treats a partial catalogue as an error before trying saved candidates; the image alone does not show whether preference persistence failed. The board returned to held rescue with attempts=0 and custody was released.

External-memory diagnostic target `175780486619473b81d1e7756a316a99` passed 24 SDK tests and cleanup and was installed through restricted rescue. Its first supervised launch lost USB and returned held with one failed attempt; the next supervised boot ran confirmed ota_0 and returned held with zero attempts. Its retained failure trace again identifies Wi-Fi receive-buffer initialization, requesting 1,604 bytes with 1,159 internal bytes free. Moving optional LVGL allocations alone did not prevent the failure; no SD write was commanded and custody was released. The later smaller-strip result is recorded below.


Long-bar target receipt `e2d2cf6f815244d0adcc4a24c1f5d7e5` passed compilation and 23 SDK tests with cleanup verified. The 5,229,376-byte application hashes to `081b9f9410deac62d1c7a8dac6f019ed67c97a501bfee3990d85763b0149f624`. It has not been installed or physically qualified; the build predates the pending background-read retry fix.

Storage stream classification: receipt `3db5375f3be64c3680baf73766c9e8a8` reproduced a failing stream reported as a content error; cleanup verified. The reader now returns `storage_io_error` when `ferror` is set. Receipt `5f04b907d69c47a4a02e518167a7643d` failed the newly added clean-short-read assertion; cleanup verified and diagnosis is running. Both cases and physical behavior remain unverified.

Full host receipt `d8ee5c8dd3d24d9cab718ef119fa6ff4` passed 405 revision-store checks, then failed because the remote snapshot lacked a panel driver header; cleanup verified. The snapshot now includes the driver directory and a full retry is pending.


SD-backed emulator receipt `eab4a435127247e18da64b354c9ad8c2` reached Print, Home and Settings with 166 emulated SD requests, but Settings reported a cancelled read of `icons/info-circle.png`. The storage error conflates explicit cancellation with deadline expiry; the current handler retains the failure for that package. A diagnostic rerun did not reproduce it; the cause and recovery remain unverified. Host receipt `8f67f08b5ff2464c97e8b5f1795fd7f0` passed cache-file, identity and authentication checks and 359 revision-store checks, with remote cleanup verified; cache integration and card behavior remain open.


Disconnected host prototypes now derive a public ownership identifier from a private settings key and authenticate cache bytes with HMAC-SHA256. Sanitizer-backed host receipts `f4f9481da722423b920b4abc48416227` and `dd8fb70edc984b6eab8089579554fbb6` passed with remote cleanup verified; actual ESP-IDF cryptography, durable on-device key creation, integration and card operation remain unverified. An intentional failing test aborted and the dispatcher preserved job `49a0195ee81f466faa091e1b0ccfd5b7` after a receipt mismatch; do not treat its cleanup as verified.


Round diagnostic trial: after exclusive custody was verified, the existing ota_1 supervised launch did not enumerate and rescue reported no selected application. The restricted rescue updater accepted and verified diagnostic receipt `ebf01c8a4ad043d4a2e0bbd4ad47b643` into ota_0. Its supervised application initially answered the recovery heartbeat, then disconnected; rescue returned held with ota_0 selected. A read-only application-NVS read, followed by watchdog reset and verified rescue status, found the current written `stage` string `rec_iface_begin`; entry and string CRCs match. The immediately preceding historical strings include `rec_scan_done`, and no later `rec_iface_done` was recorded. The last stage is immediately before `store_.interfaces(discovered)`, narrowing the failure to that call or before its return, but not proving its cause or SD mount success. The read did not compare SD contents; application card access may have changed them. The board and serial were released with rescue held and no upload active.

## Archived 2026-11-12

The round diagnostic containing the empty-file read fix compiled in target receipt `4c88e0e712274e27bda0b4a37f145ffb`, with 23 SDK tests passing and dispatcher cleanup verified. The 4,863,984-byte image has SHA-256 `1232cec764f69d91f23920b41e23c632e5d1fb9600d8ed60c765ac14f07e3f08`. This build is not physical evidence of the earlier failure's cause or resolution.

On the round display, that image was installed through restricted rescue. A supervised machine-disabled trial rendered the SD demo home and, after a pointer tap, visibly reached “Print from media.” The trace recorded a 254,487-microsecond storage read and a 1,135,141-microsecond request-to-LCD completion; these are diagnostic samples, not controlled SD-versus-flash or cache measurements. A separate injected activate command remained on home. Both runs returned to held rescue with zero attempts, the reservation was released, and no card writes were commanded. The original crash's cause and the remaining navigation and persistence cases remain unverified.

A later short startup inspection was stopped twice before sustained health acknowledgement, leaving held rescue with two unconfirmed attempts. The second run reported SD application ownership, machine access disabled and a capturable 360×360 frame, but its pixels were not inspected and no navigation was attempted. No card writes were commanded; serial was closed and the reservation released. A future supervised launch must allow the health window to complete, and repeated failed launches require a verified update rather than exhausting recovery metadata.



## Archived 2026-11-12

Current 2.41-inch target receipt `5d00f79cff8f4909aca9f440c5dd1cbc` passed 24 SDK tests and cleanup; image size 5,198,032 bytes. Physical boot, SD content, navigation and recovery remain unverified.

Current five-inch target receipt `cc4bb338039648ac92670efe80d7ef99` passed 24 SDK tests and cleanup; image size 5,215,936 bytes. Hardware identification, SD loading and physical qualification remain unverified.

Current long-bar target receipt `f1f2169b235542779ba21d51cea51172` passed 24 SDK tests and cleanup; image size 5,205,728 bytes. SD interface loading and touch remain physically unverified.

Long-bar target receipt `2f01a44282e64d6d94bdbb7aba2119c1` passed 24 SDK tests with cleanup verified; it predates the latest importer changes and does not establish physical SD operation.

## Archived 2026-11-12

2.41-inch composite diagnostic receipt `cfeba981d4104335b0424a359ec2c28e` passed compilation and 18 SDK tests; image SHA-256 `81295aae4a49d8f8fda390315d5971019e009ff54b4c990d8bc7092ebe0c8fed`. Its verified trial enumerated composite USB and answered hello; info reported `/sd=application`, `maintenance=0`, `sdk_valid=0`, and unavailable host configuration. After `maintenance 1` acknowledged reboot, the board disappeared from USB. On 2026-11-12 its original serial and topology reappeared; a no-reset identification attempt gave no captured result and framed hello blocked in kernel transmit drain. The task-owned client was terminated, serial closed and custody released; no reset, flash or SD write was requested. Original boot selection and maintenance remain unverified, as do SD handoff and card contents.

Current source inventory recheck (2026-11-11): all 12 manifests retain the indexed membership, and all 2,788 indexed source files match the indexed sizes and both indexed and manifest SHA-256 values. This does not check runtime references, actual card copies or physical behavior.

## Archived 2026-11-13

Source link audit on 2026-11-11: 12 families, 1,936 unique YAML files, zero literal-reference errors. Dynamic routes, hashes, rendering and physical SD copies remain unverified by this audit.

Round digest-pinned target receipt `c444a08845c8407985c28a3355b91e90` passed 23 SDK tests with cleanup verified. Its 4,872,432-byte application fits the 5 MiB slot and hashes to `7a62b8eaef1e250e0317f2f363df3d21d20d36c1c1049c3bd8129e36cbdd89fd`. Restricted rescue installed it. At 61 seconds, SD remained application-owned and machine access disabled; the captured frame reported missing CNC metadata and 11 invalid or unreadable interface folders. Recovery was held with zero failed launches, serial closed and custody released; no SD writes were commanded. This verifies the partial-catalogue recovery screen, not interface navigation or a fix for the original crash. The persistent cache is not integrated.

On 2026-11-11 the round card received one new isolated demo revision (`sc-e5f7342493473c1c94b80323fc2c628df61db57f`); the publisher read back all 108 files and did not replace existing folders. After unmount and application reclaim, the recovery chooser showed two demos. Selecting the second revision rendered the printer status screen with machine access disabled. The next reboot returned to the warning for 11 invalid legacy folders instead of reopening the selected screen: automatic reboot persistence fails in this case. Rescue was held with zero failed launches, serial closed and custody released. Navigation, full card preservation and the other boards remain unverified.

The replacement startup policy admits only an exactly pinned, independently discovered interface when siblings are invalid, and retains a visible repair warning. Host receipt `a628a757a89a4f86a599b49598411ebf` passes matching and mismatched isolated pins, absent or corrupt preferences, corrupt selection and storage error cases; cleanup verified.

Round target receipt `56b8912e5fcd443b86e3913a63998a44` passed 23 SDK tests and cleanup; application SHA-256 `7a243cf39cae90ba87d38071a486fdcdae156c6efe67d7ce9acc684d16345499`. Restricted rescue installed it. A supervised reboot reopened the saved SD printer screen with a visible repair warning for the other folders; `sdk_valid=1`, machine control disabled, SD application-owned, and held rescue reported zero failed launches. Dismissing the warning, navigation, other boards and all-interface physical coverage remain unverified. A separate earlier-source integrated suite receipt `b2137991b7704956bc6f9dfbe7ce215e` passed 12 interface admissions, 1,913 screen decodes and 6,117 revision-store checks; it did not render screens.


## Archived 2026-11-13

Representative emulator home and settings captures from that receipt were visually inspected: text and icons are readable, and settings shows its scroll affordance. This is not complete screen coverage or optical display evidence.
The installed round diagnostic ELF's DWARF unwind frames report 6,464 bytes for each `node_impl` call, 112 bytes for its recursive `node` wrapper, and 5,936 bytes for `validate_screen`; these figures apply to that build only. Eight nested child edges imply nine node calls and approximately 59,184 bytes in those recursive frames alone, before other frames. This makes stack exhaustion a strong hypothesis, not a proven cause: the actual SD document, executed branch and peak remain unverified. Reduce recursive stack use and qualify the exact device before asserting a fix.

## Archived 2026-11-14

Later catalogue host receipt `9fed6ad9b2824b26b4ed41b107a4d6ee` passed all 12 first-party admissions, 1,913 screen decodes and 6,113 revision-store checks; cleanup verified. It did not render screens. Explicit writable SD handoff in supervised stdio is covered by 30 host client tests (receipt `626606cd830c4d4694641bb999929c74`, cleanup verified); hardware qualification is pending.
Browser catalogue discovery of isolated revisions passed nine focused tests and a strict focused TypeScript compiler check in receipt `37d6a2bf60e84fc68d0a2673f3ba7d1a`, with cleanup verified and current source hashes matching. The checks cover isolated-only and mixed roots, separate shared screens, unfinished revisions, manifest identity, folder collisions and a separately named retry beside an interrupted revision. End-to-end activation and the broader TypeScript check remain unverified.
Background validation regression receipt `e4031b0594df4315b1470c19fd8f6dcd` confirmed that one transient member-read deadline permanently rejected otherwise valid content. The coordinator now requeues deadline failures after its quiet interval; receipt `3a3c8f5a95174de88e3a75547bddd135` passed 225 background checks with cleanup verified, while the full host run remains pending. This separate background path is not established as the cause of the round panel's foreground adoption deadline.

## Archived 2026-11-14

Long-bar safe-reset target receipt `62be611e39c0409dbf1c81ddc4fd24b0` passed 23 SDK tests with cleanup verified; its 5,217,856-byte image fits the application slot. It has not been flashed; physical reset and SD behavior remain unverified.

Round target receipt `9db8bbf24bf84e1eaaec11740ce4df9d` passes 24 SDK tests with cleanup verified. Its 4,874,736-byte image fits the restricted slot; it has not been installed for SD qualification. The Wi-Fi task currently holds the board, so its recovery state and later changes must be checked before any further SD trial.


## Archived 2026-11-16

On 2026-11-15, an exclusively reserved 2.41-inch trial verified the previous task-owned inactive slot and boot metadata, wrote and read back the current debug image, and obtained hello and health. A second trial used that verified image: a read-only `interface-demo/home.yaml` inspection completed with `storage_path_missing`, zero bytes and 1,347 µs; this is not an SD screen read. Health reported storage and display services healthy, unavailable configuration and machine control disabled. After each trial, both original boot-selection sectors were restored and read back exactly; watchdog return re-enumerated USB and custody was released. The original application execution after return and automatic NVS/card effects were not compared. No SD write was commanded; full card preservation and physical rendering remain unverified.

A later supervised round-display capture showed the warning “Some SD interfaces need repair.” The debug settings response reported partial catalogue rejection `metadata_missing_cnc;_11_` and the SD volume ready. The `available=1` field indicates settings availability, not a count of admitted interfaces. The first rejected folder does not identify the outcome for the staged revisions. No input or SD write was commanded; held rescue was confirmed and custody released.

A supervised round-display capture reached `shared-interfaces` after dismissing the SD repair warning and opening Settings. Its framebuffer showed the printer demonstration, CNC operating modes and Home entries with a scroll indicator. It does not prove selection, navigation, persistence or the full catalogue; held rescue and zero failed attempts were confirmed before custody was released.

Earlier supervised round-display CNC selection attempts are preserved in archive 3.

On the subsequently installed Wi-Fi-qualified round firmware, a supervised framebuffer again showed the printer, CNC and Home choices. A separate trial admitted a printer-row tap but USB disconnected before its status read; held rescue reported zero failed launches. A short subsequent diagnostic boot and rescue entry left two unconfirmed launches; the board was released in held rescue on ota_0. The previous-stage record from that short boot cannot be attributed to the selection failure. Cause, selection completion and persistence remain unknown. The earlier control is in archive 3.

Round selection diagnostic receipt `653fb153a1a4485f9f4ba358528f105f` passed 25 SDK tests and verified remote cleanup. The 4,915,344-byte local image has SHA-256 `d986741c7b5b5a356a297564570693ecff53f065040dc57852afdd1bc34a5c9f`; its composition source matched at build time before the later missing-component diagnostic, local-only and diagnostic-stack flags are enabled, and hot-path optimization is disabled. Rescue accepted the image into ota_1, but a supervised trial disconnected before chooser input; a subsequent supervised read reported `scheduler_allocation_failed` with 791 bytes free and 512 bytes largest internal block at failure. Normalizing recorded Xtensa return addresses and consulting that image's linker map points to Wi-Fi RX buffer initialization; this is diagnostic-build evidence, not proof of the original selection failure. SDK rollback selected ota_0; rescue was held with two unconfirmed launches and custody released. The 60 KiB diagnostic worker reduces Wi-Fi headroom; timings would not represent normal firmware. Markers identify queue admission, not completion. A later diagnostic target with four static Wi-Fi TX buffers passed 25 SDK tests (receipt `6afd31c2dc9444c4b9e508b37ca130af`, cleanup verified); its 4,915,584-byte image SHA-256 is `5beabd18e9c563d64107cb5e0f12640da93b642a555e3bb1bba61988b50ee07b`. It also includes later source changes, so it is not a one-variable comparison. A supervised trial stayed up for more than 210 seconds, rendered the chooser and admitted a printer-row tap; USB disconnected before the next status read. A subsequent supervised boot reported `select_queued` and zero recorded allocation failure, establishing queue admission but not worker completion or the disconnect cause. Held rescue reported ota_1 and one unconfirmed launch; serial closed and custody released. Selection and persistence remain unverified. Earlier target attempts are in archive 3.


A fresh source inventory readback matched all 2,788 member lengths and hashes after the Wi-Fi screen changes. All 12 package manifests matched the 2,788 inventory records; screen reference locations were recomputed and variant geometry was unchanged. This is source evidence only, not physical card deployment or navigation qualification.

Earlier 2.41-inch settings and first diagnostic trial evidence is preserved in archive 3.

A newer 2.41-inch diagnostic image (target receipt `3164ef5e2f6c4dcb8f0a24fe899c739e`, 25 SDK tests passed) identified `interfaces` as the missing component in a zero-byte SD lookup (794 µs). The store reported ready or read-only; this does not establish card presence or complete contents. Image readback matched SHA-256 `ea6889b0ec135ef2cc4075e4ba844c14f759db8745080f228fd6c17073a29c58`; original boot-selection sectors matched before and after, watchdog return was requested, and custody released. Original application execution and automatic card/NVS effects were not compared. Serial protocol and storage host regressions passed; storage receipt `3866a5cc8d984cf7b6df70d82b1837fb` recorded 561 revision-store checks with matching source and verified cleanup.

The round selection worker now has a separate, bounded diagnostic trace, avoiding global-stage overwrites; the host regression failed as expected before implementation (`0fdb11f7f18d44a0bf44f09e18bcd3c4`) and passed restart, isolation and write-limit checks (`4d9246c78fdf4570ba918006593c4b46`), source matched and cleanup verified. Target and physical checks remain pending. Stage writes can fail or perturb timing and memory, and are diagnostic evidence rather than proof that a later operation did not execute.
