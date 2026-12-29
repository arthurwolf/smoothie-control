### Added

- Raspberry Pi · Time zone shows whether the system clock was synchronized at the last check. If the time service cannot answer, the panel still shows the saved zone and local time.

- Raspberry Pi · Display orientation previews a 180° turn of the panel and touchscreen together. Keep saves it. Revert or 15 seconds without confirmation restores the previous orientation.

- Raspberry Pi · `python3 distribution/pi-image/verify_image.py ARCHIVE --card-bytes BYTES` checks the compressed and expanded image against the adjacent trusted installation record, validates the partition layout and compares the measured card capacity. It writes nothing to the card.

- Milling preparation now opens Stock and workholding and the feed override review.

- Raspberry Pi · Controller setup asks before disconnecting or switching controllers. Keep connection leaves monitoring active.

- Fan and switch lists in the mill, printer and laser interfaces show each device’s request result separately from its reading.

- Move Axis, Jog Axis and Filament show step delivery. A successful reply for an earlier step no longer hides a refused or unconfirmed step in the same group.

- Probe review and fitting show whether the latest request was sent, accepted or left unconfirmed. Stop keeps its own result.

- Raspberry Pi · Recheck the configured firmware version before staging, publishing or selecting a program.

- Raspberry Pi · Choose one detected USB serial adapter without losing the manual draft · stable Linux device path when available · Save and Connect remain separate

- Raspberry Pi controller setup · Optional exact version check on every firmware identity read · connection closed and queued requests retired on mismatch

- Raspberry Pi · On a Linux computer, run `python3 distribution/pi-image/prepare_installation.py --controller-card /media/operator/CONTROLLER` with the mount point of the intended Smoothieware V2 card. Enter the returned `installation_id` in Controller setup. The tool preserves existing markers.

- Probe review and tool fitting · Stop feedback distinguishes an unsent request from an unconfirmed one and keeps the probe stage visible.

- Mill, printer and laser · G59.1 to G59.3 selection and origin controls show pending, accepted, unsent and uncertain requests separately from the active work system.

- Raspberry Pi · Manual Smoothieware V2 configuration discovery over serial or a network connection with a saved installation ID · Firmware and idle checks before reading

- Controller setup · Connection errors for reserved, busy and unavailable ports

- Raspberry Pi image collection · `--require-printer-transfer` · Printer review, controller readback and screenshot checks

- Controller setup · Current endpoint and saved connection target beside Connect

- Raspberry Pi · Controller setup → Scan serial ports · Device paths and available USB serial numbers

- Raspberry Pi · Job Review · Exact controller path after verified selection on mills, printers and lasers

- Raspberry Pi · Smoothieware V1 USB · Optional cancellation of an active, previously selected controller file

- Raspberry Pi · Mill, printer and laser · Settings → Favorites → Edit favorites
- Raspberry Pi · Screen storage → Recheck all screens · Packaged file checksums and first mismatch
- Raspberry Pi · Settings → Special presses · F2 (Enter) and F3 (Back) with one keyboard attached

- Raspberry Pi · Programs on this Pi · Upload percentage, “Sent · Verification pending” and “Cancel upload”
- Raspberry Pi emulator · Offline image and cache verification with `distribution/pi-qemu/run.sh --bundle DIR --verify-only`

### Fixed

- Axis observations now show the selected B or C axis and its mapped readings. Both could previously show X.

- Printer demo · The paused dashboard keeps progress and both button rows in view on short displays. Choose file is reachable from empty file details at 256 × 144.

- Printer demo · Live Z adjustment buttons now have room for touch input. The file tabs and bed mesh use the accessibility labels required by their components.

- Raspberry Pi · Opening an interface can no longer change the saved startup interface through an automatic screen action.

- Raspberry Pi · Data storage distinguishes a full partition from an invalid zero-capacity reading.

- Raspberry Pi file transfer · An idle reading taken during the firmware check cannot count as a reply to the later motion query.

- Raspberry Pi · Connect and Retry recheck the saved profile and storage directory before opening a link. A storage error leaves monitoring active. A retry from an earlier connection cannot reopen a replacement controller.

- Raspberry Pi · Controller hostname resolution and connection attempts share one timeout. Slow response fragments no longer extend the read timeout, and retiring the controller worker interrupts pending socket waits.

- Raspberry Pi · Detected hardware distinguishes an unsent configuration read from a missing reply or a failed read. The Read button stays disabled while a request is pending.

- Raspberry Pi · Controller setup follows the most recent request. A late reply cannot replace its result. An unconfirmed Pause keeps its warning across a reconnect.

- Raspberry Pi · Time spent waiting in the input queue now counts toward the 500 ms authorization limit for machine controls. Events without a trustworthy input time cannot authorize a command.

- Raspberry Pi · If a keyboard disconnects or loses synchronization, the panel discards keys from that input batch. Release held keys and press again.

- Raspberry Pi · Keyboard and touchscreen settings preserve newer edits and refuse to save to replacement storage. Touchscreen repair applies only to the damaged record that the panel read.

- Linux keyboard navigation · Back follows history and returns to the interface entry screen when a replacement page has no previous screen. A button labelled Back can no longer trigger an unrelated action through the keyboard fallback.

- Raspberry Pi · Pause, software Stop and Cancel job check the displayed caption and accessibility label against the approved interface and action, including translated labels.

- Raspberry Pi · Device setup and reconnect on a disconnected alarm use the visible controls’ identifiers, so translated labels work.

- Raspberry Pi · Before saving an interface choice, the panel prepares its first frame and checks referenced images. A failed trial leaves the current interface selected.

- Coordinated XY moves · Profiles with machine travel limits now check the work offset and the rounded command against machine coordinates.

- Raspberry Pi · Upload and file selection now check that the pending request still belongs to the same storage directory.

- Raspberry Pi · Settings, controller profiles, travel limits, interface selection, favorites and gesture edits now reject a replacement data directory even when its saved values match.

- V2 serial discovery · Discard partial configuration after an alarm or controller restart

- Machine status · Clear superseded feed, spindle and laser readings · Ignore ambiguous laser settings when displaying spindle speed

- Raspberry Pi · Saved USB serial check before opening the controller port and a second device check after opening

- Raspberry Pi · System console exclusion for manual serial paths, aliases and reconnects

- Raspberry Pi · Immediate removal of serial scan results on leaving controller setup

- Controller setup · Separate Pause, Cancel and software Stop permissions for a replacement USB controller

- Raspberry Pi · Job Review · Start stays disabled after verification loss, even if the same path returns

- Raspberry Pi · Settings · Rejection of stale edits after another writer changes the saved settings

- Raspberry Pi · Mill, printer and laser job screens · Persistent “Pause outcome unknown” after a lost reply
- Raspberry Pi · Controller media path and file identity rechecked before accepting a selection result
- Raspberry Pi · Withdrawal of queued upload and selection confirmations on input loss
- Raspberry Pi · Last operator request result preserved during automatic axis and status reads
- Raspberry Pi · Disabled controller permissions shown as off in settings and excluded from travel setup
- Machine-coordinate travel · Referenced axes, complete travel and feed bounds, and an in-range starting position required for jogs and coordinated moves
- Homing · Pending, rejected and conflicting controller reports excluded from motion checks
- Controller alarms · Homing status unknown until a fresh report after recovery
- Controller playback · Invalidation of file selection after an alarm or a conflicting Smoothieware V2 idle report
- Raspberry Pi · Rejection of duplicate control IDs for Pause, software Stop, program selection, transfer and appliance settings
- Raspberry Pi image collection · Matching disk and variant required for emulator results
- Linux serial connections · Invalid device detection and automatic channel closure after a write timeout
