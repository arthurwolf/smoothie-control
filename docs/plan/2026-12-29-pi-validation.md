# Raspberry Pi · 2026-12-29

- [x] [`control.pi.delivery.uncertain-return`](../proof-matrix/receipts/pi-delivery-return-20261229.json) · source · passed · 36 shared page cases, 108 assertions. Acknowledged query and earlier unconfirmed Stop or Cancel. Synthetic live roots, no controller.
- [x] [`control.pi.delivery.offline-recovery`](../proof-matrix/receipts/pi-offline-recovery-keyboard-20261229.json) · source · passed · 94 semantic checks, 9 peer tests, 11 collector tests. Synthetic frames and command streams only.
- [x] [`control.pi.installation.offline-update`](../proof-matrix/receipts/pi-card-offline-update-20261229.json) · source · passed · Synthetic operator partition preserved, later verification read-only, changed inputs and publication failures detected.
- [x] [`control.pi.screens.pack-controls`](../proof-matrix/receipts/pi-pack-controls-20261229.json) · source · passed · 71 cases, 548 assertions, existing browser engine. Additional installed pack selectable at 320 × 240, 800 × 480 and 1024 × 600. No Pi boot.
- [x] [`control.pi.installation.preflash`](../proof-matrix/receipts/pi-card-preflash-20261229.json) · source · passed · Lite and Desktop archive integrity, card capacity, partition geometry and corruption checks passed with synthetic images.
- [ ] [`control.pi.inputs.probe-feedback`](../proof-matrix/receipts/pi-probe-tool-feedback-blocked-20261229.json) · physical · blocked · No qualified physical tool sensor or authorized machine test. Smoothieware V1 can return 0 without a tool manager and the inspected V2 modal response always emits T0.

- [x] [`control.pi.installation.readback`](../proof-matrix/receipts/pi-card-readback-20261229.json) · source · passed · Raw file checked against each archive. Replaced copy, short sector and mismatched bytes rejected. 512 extra bytes reported separately.

- [x] [`control.pi.inputs.press-owner`](../proof-matrix/receipts/pi-keyboard-press-owner-20261229.json) · source · passed · PiScreenActivation · pointer_cancel, repeat, alarm, runtime, screen, generation, repaint · exit 0
- [x] [`control.pi.inputs.rotation-interlock`](../proof-matrix/receipts/pi-keyboard-rotation-interlock-20261229.json) · source · passed · allows_display_trial · disconnected, error, connected, paused, idle + /sd/job.nc · exit 0
- [x] [`control.pi.first-boot.policy`](../proof-matrix/receipts/pi-keyboard-policy-20261229.json) · source · passed · direct_interface_choice · cnc, printer, laser, demo · duplicate, session, screen, direct_activation · exit 0

- [x] [`control.pi.file-recovery.record`](../proof-matrix/receipts/pi-request-sync-record-20261229.json) · source · passed · pi_program_record_test.cpp · exit 0 · upload, select, clear, checked, invalid, symlink

- [x] [`control.pi.file-recovery.inspection-sync`](../proof-matrix/receipts/pi-request-sync-inspection-sync-20261229.json) · source · passed · PiProgramRecord::inspect_or_refresh · upload + select · fsync(directory) = EIO · checked record visible · invalid · exit 0

- [x] [`control.pi.inputs.connection-review`](../proof-matrix/receipts/pi-keyboard-connection-review-20261229.json) · source · passed · ConnectionReview · job, path, reported_name, machine_state, alarms, generation, timestamp, expiry · exit 0

- [x] [`control.pi.startup.storage`](../proof-matrix/receipts/pi-verify-startup-storage-20261229.json) · source · passed · StartupTest · 7 tests · exit 0 · synthetic

- [x] [`control.pi.startup.shutdown`](../proof-matrix/receipts/pi-verify-startup-shutdown-20261229.json) · source · passed · PowerRequestTest · 8 tests · exit 0 · synthetic

- [x] [`control.pi.recovery.handoff`](../proof-matrix/receipts/pi-verify-recovery-handoff-20261229.json) · source · passed · DisplaySwitch · 6 tests · exit 0 · synthetic

- [x] [`control.pi.recovery.overlay`](../proof-matrix/receipts/pi-verify-recovery-overlay-20261229.json) · source · passed · SavedPanel · 5 tests · exit 0 · synthetic

## Lite · Desktop

- [ ] `control.pi.startup.desktop` · `pi-startup.json` · `pi-startup.sha256` · `desktop-return.json` · `desktop-fixture.sha256`

- [ ] `control.pi.screens.pack-guest` · `pi-install-pack` · `pack-replay.json` · `pack-captures.sha256`

- [ ] `control.pi.delivery.guest-stop` · Withhold the Stop reply in the packaged guest. Verify a fresh identity and playback read, one Stop, no other write and the warning on return.
- [ ] `control.pi.delivery.guest-cancel` · With cancellation enabled and only a reported name, verify the disabled confirmation, file identity warning and zero writes in the packaged guest.
- [ ] `control.pi.delivery.guest-damaged-chooser` · Boot the disposable disk with mounted data and a broken chooser. Verify failed startup and an isolated recovery screen without machine controls.
- [ ] `control.pi.delivery.hardware` · Observe labeled controls and actual results under approved machine profiles on the installed Pi
- [ ] `control.pi.screens.pack-switch` · Keep the old interface and settings when entry actions request side effects or the displayed package changes. Select a newly discovered interface after checking storage.
- [ ] `control.pi.installation.card` · Flash a verified archive to a card of sufficient capacity, boot the installed Pi and compare the panel digest and operator storage with the installation record.

```sh
SC_PI_PIN_INPUTS=1 bash distribution/pi-image/dispatch.sh lite travel-reboot
SC_PI_PIN_INPUTS=1 bash distribution/pi-image/dispatch.sh desktop travel-reboot
SC_PI_PLUGIN_RUNNER=1 SC_PI_PIN_INPUTS=1 bash distribution/pi-image/dispatch.sh lite travel-reboot
SC_PI_PLUGIN_RUNNER=1 SC_PI_PIN_INPUTS=1 bash distribution/pi-image/dispatch.sh desktop travel-reboot
```
