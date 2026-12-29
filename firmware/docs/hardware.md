# ESP32 platform hardware evidence

Initial source-only profile record, 2026-10-13; physical qualification notes updated 2026-10-16. The purchased original ESP32-S3-Touch-LCD-1.85 has since been identified, flashed and observed displaying the internal demo. Default selection remains `unconfigured`; incomplete/unconfirmed profiles return an error before GPIO initialization. Selecting a profile is not hardware qualification. Detailed build, installed-image and measurement history is in `../../docs/implementation/02-esp32-platform.md`.

## Primary sources and interpretation

The [Waveshare original touch documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85), [original schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.85/ESP32-S3-Touch-LCD-1.85.pdf), and [original ESP-IDF tutorial](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85/ESP-IDF) support the `waveshare-original-touch-185` candidate. The schematic PDF was visually inspected during source authoring, including U11 address straps, LCD, TF-card and audio nets. The encoded source is `components/sc_platform/board/profiles.cpp`. The profile evidence string points to the manufacturer's wiring description; this document records the schematic link and interpretation explicitly.

| Circuit | Original-touch source mapping | Owner / qualification limit |
|---|---|---|
| ST77916 round LCD | 360 × 360; QSPI clock40, CS21, D0=46/D1=45/D2=42/D3=41; TE18; reset U11 P1; backlight5 | SPI2/renderer; TE reserved, not consumed; 40 MHz adapter choice, throughput unmeasured |
| CST816 touch | SDA1, SCL3, interrupt4; reset U11 P0; address0x15 | I2C1/input; affine calibration default identity, purchased orientation unverified |
| TCA9554 U11 | SDA11, SCL10; schematic straps suggest0x21, manufacturer original-touch demo uses0x20 | I2C0/Board; selected0x20 acknowledges on attached panel; discrepancy retained, no address guessing; EXIO1/2/3 mean P0/P1/P2 |
| TF/SD SPI | clock14, MOSI17, MISO16; CS U11 P2 | SPI3/Volume; dedicated host, software expander-select transaction wrapper, no formatting |
| PCM5101 audio | DIN47, WS38, BCLK48 | I2S0/Audio; speaker/amplifier behavior, gain and electrical loading unqualified |
| Controller UART candidate | TX43/RX44 | UART1/Transport; shared UART Type-C connection; separate explicit electrical confirmation required |
| Debug USB | D−19/D+20 | USB Serial/JTAG; never controller UART logging |
| External controls | otherwise unused schematic test pads12/13 | Optional configured buttons or one quadrature pair; attachment/pulls/operator wiring remain explicit |
| Onboard buttons | BOOT GPIO0, PWR key GPIO6 (GPIO16 on the 3.49 inch bar), both active-low | Inputs owns these as navigation inputs; GPIO7 power control remains unclaimed |
| Reserved other circuits | power7/ADC8, RTC IRQ9, microphone2/15/39 | Reserved; battery/RTC/microphone services are outside this lane |
| Memory | advertised flash16 MiB / PSRAM8 MiB; conservatively reserve GPIO26–37 | Actual capacities checked at startup; flash/PSRAM mode and exact module remain qualification dependencies |

The [1.85B documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B) describes a different design, including four-bit SDMMC on GPIO12–17. `waveshare-touch-185b` deliberately has no copied original wiring and is rejected as incomplete. Original non-touch hardware has no candidate profile. Neither is advertised as supported by the original-touch adapter.

The original profile has no verified spare ADC1 pair. The ADC1 joystick adapter is production source but rejects this profile's unavailable/conflicting attachments. A future separately evidenced board profile can expose two valid ADC1 pins. ADC2 is rejected to avoid Wi-Fi ownership conflicts. There is no guessed joystick wiring, deep-sleep wake circuit, wired Ethernet PHY, hardware emergency-stop guarantee, battery management or microphone implementation.

## Ownership and ordering

Board validates all reservations, capacities and confirmation before creating I2C0/U11, I2C1, LCD SPI2 and SD SPI3. U11 initializes outputs before output direction, with LCD/touch reset held then released. SD chip select remains deasserted except within one serialized command; startup/trailing idle clocks are explicit. The SD SPI host is not shared with another peripheral. Renderer owns panel IO/panel/display/two DMA buffers; Inputs owns the CST816 device and configured external GPIO/ADC handles; Audio owns I2S0; Power owns LEDC timer0/channel0. All live devices retire before Board releases buses. Partial startup follows the same ownership flags.

UART is never probed or opened during startup. A canonical machine connect request, compile gate, host policy, valid live owner/grant and confirmed UART electrical configuration are all required before its driver can open. Wi-Fi can reach Smoothieboard Ethernet HTTP through a LAN; it does not make the panel an Ethernet device. Task05 owns generation-specific endpoints and framing.

Panel rotation, RGB order, inversion and timing use the selected driver baseline and identity touch calibration; a later hardware phase must confirm them. No unrelated register sequence was copied. Unknown fitment/revision remains unknown even when the schematic is sufficient to write a candidate profile.

## Settings file and Wi-Fi

Preferences live in `config.yaml` at the root of the SD card, outside every package folder, so package admission and recovery never see it. The firmware reads it once at boot and rewrites it atomically (temporary file, `fsync`, rename) on the storage worker after a screen commits a `set_setting` change; the UI turn never waits for the card. The format is flat dotted-key YAML, one `key: value` per line, `#` comments allowed, for example:

```yaml
display.brightness: 80
wifi.ssid: "MyNetwork"
wifi.password: "secret"
wifi.enabled: true
```

Keys: `display.brightness` (5-100), `display.timeout_s` (0-3600), `sound.enabled`, `wifi.enabled`, `wifi.ssid` (0-32 bytes), `wifi.password` (0-64 bytes in storage), `network.hostname`, `live.enabled`. The connected network and radio determine which password forms are accepted. Unknown keys and invalid lines are kept or skipped, never fatal. An empty value must be written as `""` (a bare `wifi.password:` is rejected). Edits made by hand over USB maintenance take effect after the next reboot. With no card the settings stay in RAM, `settings.available` is false and the station record in NVS still bootstraps Wi-Fi.

**Credentials are stored in plain text on the SD card.** This is an explicit user-requested trade-off: anyone who can read the card can read the Wi-Fi password. The debug `settings` command redacts it, but authored screens can read `settings.wifi.password`.

Network behaviour: after a `wifi.*` change the station reconnects 1.5 s later (so typing a password does not cause a reconnect storm). A failed connection retries forever with exponential back-off from 1 s up to 30 s; there is no retry limit. The firmware probes `http://connectivitycheck.gstatic.com/generate_204` after each address and every 30 s (only HTTP 204 means `internet: online`; captive portals answer 200 or 302 and read as `offline`). While online and `live.enabled`, it polls `api.open-notify.org` (ISS position and crew count) every 10 s over plain HTTP with a 4 KiB body bound. The `network.scan` command key (`set_setting` with `key: network.scan`, `value: true`) starts a scan and is never stored. Real connected and internet states need an access point; the host suite verifies them on SDK doubles only.

## Remaining physical input checks

Serial-injected next/select, pointer navigation and framebuffer captures have been exercised. They verify the software routes, not the electrical switches, touch controller or appearance on the glass. Timestamped GPIO edges retain short button taps across delayed UI turns; startup-held buttons and queue overflow require release before rearming. The button mapping (thresholds in `include/sc_platform/button_gesture.hpp`, applied in `input/inputs.cpp`) is:

| Physical action | Expected UI action |
|---|---|
| Tap BOOT and release | Move focus to the next control; the outline marks current focus and the arrow hints the next target |
| Tap PWR and release | Activate the focused control |
| Hold BOOT for0.6–1.5s and release | Activate the focused control |
| Hold either button for at least1.5s and release | Back |
| Hold both together, then release both | One Back action, without a trailing next/select action |

Use the unconnected internal demo and focus Print, then activate it to open its screen. Do not activate a machine-start control. Back depends on authored navigation history: a replace route may have no previous screen, so use its visible Home control to return. Repeat a few ordinary taps after each screen change; the next independent tap must not be swallowed. Do not hold BOOT during reset, which selects the chip's boot mode rather than UI navigation.

For a supervised physical check the agent records serial `sc_input` signal/release messages and correlated UI captures while the user presses the switches. GPIO0/6 signal messages without a navigation message locate a gesture/admission problem; no signal message leaves an electrical/profile question. A navigation message without a changed screen is insufficient to diagnose a fault until the focused control and authored route are checked. Serial injection cannot substitute for these presses. Serial custody must be explicitly released by its current owner before capture and returned with Home restored, trace/input injection disabled and serial closed.

Touch address0x15 did not acknowledge on the attached panel during recorded qualification, despite documented reset and standard-speed retry. Touch presence/revision or connection remains unresolved; do not claim pointer injection proves touch works or guess alternate wiring. After identifying that hardware boundary, physical touch location/orientation and optical text/icon quality remain manual checks. No software probe can certify finger input or glass appearance from framebuffer pixels alone.

### Press-to-dispatch path and what bounds it

Source evidence, not a hardware measurement. A press travels: GPIO interrupt (`ButtonEdgeCapture`, `input/button_edges.cpp`, stamps the edge and queues it) -> `Inputs::poll` once per scheduler turn replays edges through `ButtonDebouncer`/`classify_button_hold` (`include/sc_platform/button_gesture.hpp`) -> `incoming_` queue -> core dispatch. Gesture meaning and event timestamps come only from edge times, so the polling cadence cannot change a classification or lose a short tap; button events carry the physical edge time in `InputEvent.timestamp`, which makes the `input_read`/`input_dispatch` trace show the real delay.

- The scheduler is one task and a core dispatch cannot be preempted (scene rebuild about 120-150 ms), so the measured 154-161 ms "polling alive: max gap" is one dispatch plus the turn's other work. A dedicated input task could only queue the event earlier into `incoming_`, which only that same task drains, so none is used.
- A release is declared after a 25 ms trailing debounce (`ButtonConfig::debounce_ms`), and the action fires on release by design; both are part of the latency a user feels and are unchanged.
- A press admitted by the end-of-turn poll is dispatched in that same turn, and the effects it returns (the new frame) are handed to the renderer under a second 4 ms budget, so the renderer tick of that turn paints it. Before this change the press waited out the renderer tick (an LCD flush wait of up to tens of ms when a flush was in progress) and the 2 ms scheduler delay, and its frame waited a further turn. This applies only when no earlier work is pending. FIFO order in `incoming_` is kept. Not measured on hardware.
- A touch controller that read its identity but then fails reads is retried every 10 ms twice, then every 200 ms until it answers, instead of blocking the scheduler for the 10 ms I2C timeout on every turn. A controller that never acknowledged identity (as on the attached panel) is never polled.
- Not measured: electrical bounce, real press-to-screen time on hardware, and the touch interrupt pin (IRQ4 read low with the controller absent, polarity unverified, so it is not used for gating). Edges that arrive while flash is being written are lost silently because the GPIO interrupt service is not installed in IRAM.

Content location: SD-hosted interfaces and their fonts, including Montserrat 14, are loaded from the SD card (interface folders under `data/screens/src/`, and `data/fonts/`). Compiled fonts remain available for recovery before SD fonts load. The 16 MiB flash holds firmware, two OTA slots and a host-filled `interface` partition (the same `data/screens/src/<folder>/` layout, interface ids `flash:<folder>`). Full interface and hardware qualification remains open; see `docs/esp32-debug-interface.md`.


## Waveshare ESP32-C6-Touch-AMOLED-2.16 (historical, unsupported)
This former board profile (`SC_TARGET=esp32c6`, profile `waveshare-c6-touch-amoled-216`) is no longer supported; the details below are retained as historical evidence. Evidence: the vendor demo repository `waveshareteam/ESP32-C6-Touch-AMOLED-2.16` (no licence file; read only, drivers rewritten from register values) and the Apache-2.0 `waveshare/esp_lcd_touch_cst9217` component (protocol only).
- Chip: ESP32-C6, one RISC-V core at 160 MHz, no FPU, no PSRAM, 16 MB flash, console and debug link on USB-Serial/JTAG.
- Display: 480x480 AMOLED, QSPI (CLK 0, D0..D3 = 1..4, CS 15), SH8601-compatible init, brightness by DCS 0x51, no reset or backlight pin; power-cycled through AXP2101 ALDO3. Windows must start even and end odd.
- Touch: CST9217 at I2C 0x5A (SDA 8, SCL 7), reset GPIO 11 (active low), INT GPIO 5; 16-bit register 0xD000 report, valid when byte 6 is 0xAB. Orientation: swap XY, mirror Y.
- Unresolved vendor conflict: LCD CS 15 / INT 5 (display driver, XiaoZhi config) versus CS 5 / INT 15 (`user_config.h`). 15/5 is used until checked on hardware.
- Accepted downsides: no Wasm engine and arena; prefetch cache 32 KiB, asset cache 96 KiB; debug screenshots unavailable; SD disabled (GPIO 0/1/2 shared with the LCD), content from the flash partition; no composite USB, storage handoff or maintenance mode; audio, IMU and RTC absent; KEY button GPIO unknown (BOOT = GPIO 9); slower rendering with software floats.

### C6 measured state (2026-10-21)
- Runs from a flash-embedded built-in package (4 small screens, compact theme without per-component overrides); the 3D-printer demo does not fit in about 350 KiB of RAM.
- Main task stack 48 KiB (38,032 B free minimum); free internal heap 99,172 B at adoption_ready; asset cache 48 KiB, prefetch cache 32 KiB; Wasm engine off; no debug screenshots; SD, composite USB and maintenance mode unavailable.
- Verified on hardware (2026-10-23): Home screen renders; CST9217 touch reports coordinates and press/release events (read register 0xD000, 10 bytes, valid when byte 6 is 0xAB; the chip reports zeros while idle). LCD CS 15 / touch INT 5 is correct (matches the vendor DisplayPort defaults). `power_configuration_invalid` at boot is expected (no backlight pin).
- Touch was dead for a while after earlier register-level experiments and recovered only after a USB unplug/replug (cold power cycle); the touch reset wait is now 150 ms. Unverified: touch after a plain software reset, BOOT button navigation, finger navigation across the 4 screens.

## Elecrow CrowPanel Advance 5.0 HMI (800x480)

Evidence: the vendor repository `Elecrow-RD/CrowPanel-Advance-5.0-HMI-ESP32-AI-Display-800x480` (Version 1.3 hardware guide and LovyanGFX driver; untrusted third-party data) plus read-only probing of the purchased unit (ESP32-S3 rev v0.2, 16 MB flash, 8 MB PSRAM, MAC 90:da:72:50:8e:a0, CH340 `1a86:7522` on UART0). Hardware version 1.0 to 1.3 of the purchased unit is not verified.

- Panel: ST7262 parallel RGB565, pixel clock 21 MHz, porches 8/4/8 on both axes, one PSRAM framebuffer. Data pins D0..D15 = GPIO 21,47,48,45,38, 9,10,11,12,13,14, 7,17,18,3,46; DE 42, VSYNC 41, HSYNC 40, PCLK 39. GPIO45 and 46 are strapping pins: no pull resistors.
- Touch: GT911 at I2C 0x5d (0x14 alternative) on SDA 15 / SCL 16, shared with the STC8H1K28 and the RTC. INT is GPIO1 and is never driven high.
- Backlight and touch recovery: STC8H1K28 at I2C 0x30, one command byte (0 brightest, 245 off, 250 touch recovery). Version 1.0 boards use a PCA9557 at 0x18 instead and are not supported.
- SD: SPI on SCK 5, MOSI 6, MISO 4; chip select has no GPIO and the K1 DIP switch routes these pins between SD and the I2S speaker.
- Host link: CH340 UART0 only. No composite USB, debug USB or rescue application; the bootloader skips the rescue selector for this board. The vendor firmware is restorable only from a full-flash backup.

## Waveshare ESP32-S3-Touch-LCD-3.49 (172x640 native, bring-up)

Evidence: the vendor repository `waveshareteam/ESP32-S3-Touch-LCD-3.49` (Arduino `07_BATT_PWR_Test/user_config.h` pin table and the AXS15231B panel and touch demos; untrusted third-party data; no licence file) and the Waveshare wiki. The wiki contradicts itself (features say 172x320 with resistive touch; the table says 172x640 capacitive), so the table and the vendor code are the working source.

- Panel: AXS15231B over QSPI, native 172 wide by 640 tall, SPI mode 3 at 40 MHz. CS 9, PCLK 10, D0..D3 = 11..14. Reset and backlight wiring depend on board revision; the unit's revision is unverified.
- Touch: AXS15231B on I2C at 0x3B, SDA 17, SCL 18. INT and RST are not wired in the vendor example, so the driver polls and does not trust an interrupt line.
- System I2C: SDA 47, SCL 48 (RTC PCF85063 0x51, QMI8658 IMU 0x6B, TCA9554 expander 0x20). EXIO6 holds battery power on the expander and is not driven by this bring-up.
- SD: the vendor uses SDMMC 1-bit (D0 40, CLK 41, CMD 39). A diagnostic build mounted a card with formatting disabled, but could not read an `interfaces` directory; SD screen loading, USB handoff and recovery remain unverified.
- Flash 16 MB (W25Q128JVSI), PSRAM 8 MB (ESP32-S3R8). The wiki mentions one Type-C port; whether it is native USB or a UART bridge is unverified.
- Reset and buttons: the source profile pulses GPIO21 and leaves TCA9554 EXIO5 untouched until the revision and wiring are confirmed. The prior diagnostic image could pulse EXIO5; its warning-level log does not establish whether it did. Panel reset and display operation with the revised profile remain unverified. A RST press resets the whole chip (reset reason equals power-on). BOOT and PWR have a 5 ms level poller (15 ms debounce); `buttons` debug output carries a 32-entry event log, shown live by `tools/button_watch.py`. Gesture timing delays a single tap 300 ms; a hold of 650 ms or more fires the long-press action.
- Open points: board revision V1 versus V2 (backlight and EXIO_INT swapped) is unverified; landscape rotation is not implemented (native portrait only); no rescue bootloader is qualified for this board.

## Waveshare ESP32-S3-Touch-AMOLED-2.41 (600x450 landscape, bring-up)

Evidence: the Waveshare wiki and vendor ESP-IDF demos `09_LVGL_Test` and `10_FactoryProgram` (untrusted third-party data), the schematic PDF, and the board's own flash (backup of the vendor demo kept in scratch; ESP32-S3 QFN56 rev v0.2, 16 MB flash, 8 MB PSRAM, USB-Serial/JTAG 303a:1001, MAC 28:84:85:b1:5a:44).

- Panel: RM690B0 AMOLED (SH8601-compatible command set) over QSPI, SPI mode 0, command word `0x02`/`0x32` framing like the C6 AMOLED. CS 9, PCLK 10, D0..D3 = 11..14, RST 21 (active low), no backlight pin: brightness is DCS 0x51. Native 450x600; MADCTL 0x36 = 0x30 gives 600x450 landscape and the window then starts at row 16 (`sh8601.cpp`, `new_panel_rm690b0`). Even column/row boundaries only; the invalidate callback rounds areas as on the C6.
- Panel reset (found by bring-up, user-confirmed working): with only GPIO21 pulsed the screen stayed black. Waveshare documents two revisions: V1 resets the panel from GPIO21, the "Rev2.0" silkscreen (V2) from TCA9554 EXIO0. This board needed the expander reset, so it is a V2-style board. The profile sets `lcd_reset_alt = expander pin 0`, `expander_address = 0x20`, and the firmware pulses both GPIO21 and EXIO0 after a 100 ms power-up wait, since the purchased revision cannot be told apart in software. EXIO1 is PWR_EN on V1 boards and is never driven. Register readbacks at 40 MHz returned 0xFF and are not evidence of panel state (reads need a slow clock).
- Init sequence (vendor): page 0x20 registers 0x26=0x0A and 0x24=0x80, RGB565, 0xC2=0, TE on (0x35, no parameter), brightness 0, sleep out (80 ms), display on, MADCTL 0x30. The firmware leaves brightness at 0, paints GRAM black, then sets 0xFF.
- Touch: FT6336 (FT5x06 protocol) at I2C 0x38 on the shared bus SDA 47 / SCL 48, reset GPIO3. INT is on TCA9554 EXIO2 and is not read, so touch is polled. Vendor orientation (landscape): swap_xy and mirror_y, so screen x = 599 - controller Y, screen y = controller X.
- System I2C (same bus): TCA9554 0x20 (EXIO0 is panel RST on V2 boards and is pulsed by the firmware, EXIO1 is PWR_EN on V1, EXIO2 TP_INT, EXIO5 used by the demo as an output), QMI8658 IMU, PCF85063 RTC. None is driven by this bring-up.
- SD: SPI, CS 2, SCLK 4, MOSI 5, MISO 6.
- Only BOOT (GPIO0) is a readable key; controls are touch plus that key.
- Open points: touch and display orientation are from the vendor demo and not yet checked by eye. A diagnostic build mounted an SD card but could not read an `interfaces` directory; SD screen loading, removal and recovery remain unverified. No rescue bootloader or composite USB is qualified for this board (console and debug protocol share the native USB port).
