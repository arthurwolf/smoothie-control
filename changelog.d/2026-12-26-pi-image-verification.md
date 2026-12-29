### Added

- Before saving a controller profile, you can correct a first-boot choice from Device setup with Choose interface.

- Fresh Raspberry Pi cards offer the mill, printer, laser and printer demo on first boot. The panel saves your choice for the next boot.

- The Pi blanks the display after the saved timeout and consumes the wake touch or key. A configured controller, an alarm or loss of all input devices keeps the display visible. Blanking leaves the backlight powered.

- Raspberry Pi builds compare the decompressed archive with the original disk and supply a checksum file alongside the archive. The emulator accepts a raw disk checksum for checking cached images.

- New Raspberry Pi image builds include the minimum card size, available operator storage and checksums for the archive, disk and panel in `installation.json`.

- If the Pi cannot mount its data partition or find its settings and interface folders, a read-only recovery screen reports the storage fault and unknown machine state.

- Prepare an offline test image with your existing operator partition when both factory images have identical data and partition layouts. The original card stays available for rollback.

- Open Pi diagnostics from Data storage to check the panel build, services, detected devices and recent controller errors.

- In Display, open Sound output and use Refresh to list playback devices. Save a choice and test it with a short tone. If the saved card disappears, the panel reports it as unavailable instead of playing through another output.

- On a Pi without a controller profile, open Startup and desktop to request shutdown. The panel requires a second press after one second and before 15 seconds. Shutting down the Pi does not stop the machine.

### Fixed

- The Raspberry Pi image collector checks each file before giving it its final name. After an interrupted download, rerun the collector to finish the archive, checksum and installation record.

- Raspberry Pi diagnostics now hash the installed panel executable and report whether it matches the image record. They also show the effective startup interface, boot and hostname service states, and controller installation mismatches.

- Pi diagnostics shows “Controller history unavailable” when the service journal is empty or the panel cannot read it.

- The Raspberry Pi emulator refuses to refresh a backing image used by saved panel data or another emulator. Choose a separate cache for a new image.
