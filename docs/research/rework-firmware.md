# Firmware boundaries and build selection

## Application lifecycle

The panel currently stores a draft, preview frames and a cancellable network operation directly in Application. The scheduler inspects these fields while the screen pack loader inspects the same fields to decide whether to reuse content. Moving only the dialog code would leave several writers in charge of the same editor lifetime.

Use one noncopyable editor service per Application. Keep the optional session private, route completions through typed entry points, and let the service retire work when the screen identity changes or the deadline passes. Keep callbacks on the existing queue and preserve the original worker budgets. Split plugin handling from startup and the main pump at the translation-unit boundary. The panel still owns hardware and the queue. Avoid new allocations on the render path. This follows the [C++ Core Guidelines on invariants and ownership](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#c2-use-class-if-the-class-has-an-invariant-use-struct-if-the-data-members-can-vary-independently).

## Board identity

The six target records currently give the same unconfigured command and omit the required task directory. The firmware launcher accepts four confirmed physical profiles and a separate display emulator. The 1.85B has no confirmed build selector.

Record the exact selector and scratch argument in each available recipe. For the unconfirmed board mark the recipe unavailable. Validate the board, device and recipe together, and check the build settings that the existing firmware builder actually selects. A generic compilation cannot qualify hardware. See the [ESP-IDF build system guidance on defaults](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/build-system.html#custom-sdkconfig-defaults).

## Acceptance

Build the firmware through the whole-job dispatcher. Check the target table, wrong-board substitutions, emulator selection and the unsupported profile. Keep device operation out of this change.

## Results

The panel application fell from 4,144 to 3,183 lines. The 580-line editor service owns the active session, expiry, cancellation and reload matching. The pack loader asks whether a particular interface and path are reloading. The 376-line plugin bridge separates the implementation of plugin routing while retaining application ownership of links and hardware.

The original round ESP32-S3 debug build compiled both new translation units. All 25 SDK tests passed in QEMU with zero ignored, verified in dispatcher receipt `e4fa9afef22943498207680d9fc26deb`. A first build caught a probe comparison name collision already corrected in the shared tree. The next exposed a missing frame admission include, now fixed. This build used the pinned alternate toolchain cache. The separate standard build encountered a tool installation delay. No hardware, physical editor operation or machine commands were exercised.

All nine manifests passed validation and the published target table matched. The board test checked all six panel manifests, including rejection of a generic recipe and an incorrect device, selection against the actual board configuration overlays and the unsupported 1.85B. Dispatcher receipt `56303b43df9e4005a7e81a2a1e0718ce` records this separate test. Only the original round panel received a full firmware build in this check.

## Standard build follow-up, 2026-12-26

The first standard build exceeded the service runtime during tool installation. The replacement used remote_validate.py target with --confirmed-board-profile waveshare-original-touch-185 and --reuse-emulator-toolchain, without --debug-usb. Receipt d785b9483ce64f12b55f29bab515f68c returned zero. The emulator ran 29 tests with zero failures and zero ignored. This is compilation and emulation only.
