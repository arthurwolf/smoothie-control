# CrowPanel Advance 5.0 port plan

Goal: run our firmware on the Elecrow CrowPanel Advance 5.0 HMI (ESP32-S3, 800x480 RGB). Pin map, timings and unverified items are in `firmware/docs/hardware.md`.

Decisions
- New board option `SC_BOARD_CROWPANEL_ADVANCE_50`, profile `elecrow-crowpanel-advance-50`, overlay `firmware/sdkconfig.crowpanel-advance-50.defaults`, partition table `firmware/partitions/crowpanel-16mb-ota.csv` (no rescue partition).
- Renderer: `esp_lcd_new_rgb_panel` with one PSRAM framebuffer; strips are copied by `draw_bitmap`, completion is signalled in `flush()`; no byte swap.
- Touch: GT911 polling in `Inputs`; STC8H1K28 (`Board::stc_command`) does backlight and the vendor touch-recovery pulse.
- Bootloader: the custom rescue selector is compiled out for this board (UART only).

Open: hardware version, octal-PSRAM speed at boot, DIP switch state (SD), touch orientation, SD operation.
