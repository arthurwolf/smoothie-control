# ESP32 platform hardware evidence

Initial source-only profile record, 2026-10-13; physical qualification notes updated 2026-10-16. The purchased original ESP32-S3-Touch-LCD-1.85 has since been identified, flashed and observed displaying the internal demo. Default selection remains `unconfigured`; incomplete/unconfirmed profiles return an error before GPIO initialization. Selecting a profile is not hardware qualification. Detailed build, installed-image and measurement history is in `../../docs/implementation/02-esp32-platform.md`.

## Primary sources and interpretation

The [Waveshare original touch documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85), [original schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.85/ESP32-S3-Touch-LCD-1.85.pdf), and [original ESP-IDF tutorial](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85/ESP-IDF) support the `waveshare-original-touch-185` candidate. The schematic PDF was visually inspected during source authoring, including U11 address straps, LCD, TF-card and audio nets. The encoded source is `components/sc_platform/board/profiles.cpp`. The profile evidence string points to the manufacturer's wiring description; this document records the schematic link and interpretation explicitly.

| Circuit | Original-touch source mapping | Owner / qualification limit |
|---|---|---|
| ST77916 round LCD | 360 × 360; QSPI clock40, CS21, D0=46/D1=45/D2=42/D3=41; TE18; reset U11 P1; backlight5 | SPI2/renderer; TE reserved, not consumed; 40 MHz adapter choice, throughput unmeasured |
| CST816 touch | SDA1, SCL3, interrupt4; reset U11 P0; address0x15 | I2C1/input; affine calibration default identity, purchased orientation unverified |
| TCA9554 U11 | SDA11, SCL10; schematic straps suggest0x21, manufacturer original-touch demo uses0x20 | I2C0/Board; selected0x20 acknowledges on attached panel; discrepancy retained, no address guessing; EXIO1/2/3 mean P0/P1/P2 |
| TF/SD SPI | clock14, MOSI17, MISO16; CS U11 P2 | SPI3/RevisionStore; dedicated host, software expander-select transaction wrapper, no formatting |
| PCM5101 audio | DIN47, WS38, BCLK48 | I2S0/Audio; speaker/amplifier behavior, gain and electrical loading unqualified |
| Controller UART candidate | TX43/RX44 | UART1/Transport; shared UART Type-C connection; separate explicit electrical confirmation required |
| Debug USB | D−19/D+20 | USB Serial/JTAG; never controller UART logging |
| External controls | otherwise unused schematic test pads12/13 | Optional configured buttons or one quadrature pair; attachment/pulls/operator wiring remain explicit |
| Onboard buttons | BOOT GPIO0, PWR key GPIO6, both active-low | Inputs owns these as navigation inputs; GPIO7 power control remains unclaimed |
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

Keys: `display.brightness` (5-100), `display.timeout_s` (0-3600), `sound.enabled`, `wifi.enabled`, `wifi.ssid` (1-32 bytes), `wifi.password` (0-63 bytes), `network.hostname`, `live.enabled`. Unknown keys and invalid lines are kept or skipped, never fatal. An empty value must be written as `""` (a bare `wifi.password:` is rejected). Edits made by hand over USB maintenance take effect after the next reboot. With no card the settings stay in RAM, `settings.available` is false and the station record in NVS still bootstraps Wi-Fi.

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

Content location (2026-10-16): demo screens, interface sets and all fonts but Montserrat 14 are read from the SD card (`interfaces/`, `data/fonts/`); the 16 MiB flash holds firmware, two OTA slots and a host-filled `interface` partition. See `docs/esp32-debug-interface.md`.


## Waveshare ESP32-C6-Touch-AMOLED-2.16 (square 480x480)
Second board of the same firmware (`SC_TARGET=esp32c6`, profile `waveshare-c6-touch-amoled-216`). Evidence: the vendor demo repository `waveshareteam/ESP32-C6-Touch-AMOLED-2.16` (no licence file; read only, drivers rewritten from register values) and the Apache-2.0 `waveshare/esp_lcd_touch_cst9217` component (protocol only).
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
