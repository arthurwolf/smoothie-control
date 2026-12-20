### Added
- The ESP32 console reports completed display pixel transfers in bytes through the `info` field `lcd_spi_bytes`.

### Changed
- Switching browser interfaces skips layout updates for images preloaded for a different interface, reducing startup work while keeping the visible interface responsive.
- The panel skips drawing content hidden by the keyboard. On the bar display, typing and deleting with a physical keyboard can redraw just the draft and counter.
- The shared layout engine skips copying and styling hidden rows when scrolling long menus.

### Fixed
- Image dimensions remain correct when an older cached version is evicted after an interface update.
- Tapping a file name or size shows its path without selecting or starting the job. The Refresh button has the accessible name “Refresh files”.
- ESP32 screen preloading can start on the next available storage turn after navigation instead of waiting for an idle check.
- Browser text entry keeps the on-screen keyboard in place when only the draft or character count changes.
- After reconnecting, playback shows “Waiting for job status” until a fresh report arrives, even if the previous job was running or paused.
- Repeated trips between two screens avoid reading an unused second screen from the card on each visit.
- Compact printer demo Settings labels fit beside the bar display’s button hints. Full accessibility labels and touch targets are unchanged.
- Serial reboot commands after a memory card update now wait for the reply and disconnect composite USB before restarting, so the computer can reconnect to the panel.
- When the 3.49-inch bar has a complete screenshot in memory, it can reuse unchanged rows above a button during focus changes.
- USB screenshots use a packed coverage map without reserving unused space and copy completed strips in bulk after the first full frame.
- On the 3.49-inch bar, partial screen updates now start at the top and continue through the last changed row, as required by the display driver.
- The USB debug and rescue clients can read panel health reports longer than 4 KiB when the USB trace is full.
- Notification fades wake an idle screen and repaint the area vacated by the final notification. Text layout changes invalidate stale measurements and pixels.
- Panel notifications now draw their explicitly styled backgrounds and borders.
- Long-bar firmware defaults retain the stack and external-memory settings used by the previously working build.
- Temporary panel image failures can recover. Late browser images use current geometry and survive unrelated updates.
- Read-only context screens no longer request a prohibited navigation action in their short-display variant.
- ESP32-S3 builds count compressed built-in screens against the existing flash budget, allowing current screen content to build while preserving the application slot-size check.
- The SD console safely retries a lost read-only firmware-update status reply without repeating the update itself.

### Changed
- The shared engine reuses immutable state, frames and focus order. Panel rendering reuses paint plans, batches image arrivals and releases compressed data after conversion.
- Browser input starts sooner and unchanged controls, hints, text and images stay in place across frames.
- On ESP32-S3 builds with external static storage enabled, the USB console keeps its two software queues in external RAM and skips a redundant copy after transmission.
- Panel text measurement and painting share font lookups and avoid temporary strings. USB console transfers copy contiguous spans across queue boundaries.
