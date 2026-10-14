# ESP32 platform hardware evidence

Source-only profile record, 2026-10-13. No purchased board was identified, connected, flashed or qualified. Default selection is `unconfigured`; incomplete/unconfirmed profiles return an error before GPIO initialization. Selecting a profile is not hardware qualification.

## Primary sources and interpretation

The [Waveshare original touch documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85), [original schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.85/ESP32-S3-Touch-LCD-1.85.pdf), and [original ESP-IDF tutorial](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85/ESP-IDF) support the `waveshare-original-touch-185` candidate. The schematic PDF was visually inspected during source authoring, including U11 address straps, LCD, TF-card and audio nets. The encoded source is `components/sc_platform/board/profiles.cpp`. The profile evidence string points to the manufacturer's wiring description; this document records the schematic link and interpretation explicitly.

| Circuit | Original-touch source mapping | Owner / qualification limit |
|---|---|---|
| ST77916 round LCD | 360 × 360; QSPI clock40, CS21, D0=46/D1=45/D2=42/D3=41; TE18; reset U11 P1; backlight5 | SPI2/renderer; TE reserved, not consumed; 40 MHz adapter choice, throughput unmeasured |
| CST816 touch | SDA1, SCL3, interrupt4; reset U11 P0; address0x15 | I2C1/input; affine calibration default identity, purchased orientation unverified |
| TCA9554 U11 | SDA11, SCL10; A0 high via R50, A1/A2 ground =>0x21 | I2C0/Board; serialized shadow registers; EXIO1/2/3 mean P0/P1/P2 |
| TF/SD SPI | clock14, MOSI17, MISO16; CS U11 P2 | SPI3/RevisionStore; dedicated host, software expander-select transaction wrapper, no formatting |
| PCM5101 audio | DIN47, WS38, BCLK48 | I2S0/Audio; speaker/amplifier behavior, gain and electrical loading unqualified |
| Controller UART candidate | TX43/RX44 | UART1/Transport; shared UART Type-C connection; separate explicit electrical confirmation required |
| Debug USB | D−19/D+20 | USB Serial/JTAG; never controller UART logging |
| External controls | otherwise unused schematic test pads12/13 | Optional configured buttons or one quadrature pair; attachment/pulls/operator wiring remain explicit |
| Reserved other circuits | boot0, battery key6/power7/ADC8, RTC IRQ9, microphone2/15/39 | Reserved; battery/RTC/microphone services are outside this lane |
| Memory | advertised flash16 MiB / PSRAM8 MiB; conservatively reserve GPIO26–37 | Actual capacities checked at startup; flash/PSRAM mode and exact module remain qualification dependencies |

The [1.85B documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B) describes a different design, including four-bit SDMMC on GPIO12–17. `waveshare-touch-185b` deliberately has no copied original wiring and is rejected as incomplete. Original non-touch hardware has no candidate profile. Neither is advertised as supported by the original-touch adapter.

The original profile has no verified spare ADC1 pair. The ADC1 joystick adapter is production source but rejects this profile's unavailable/conflicting attachments. A future separately evidenced board profile can expose two valid ADC1 pins. ADC2 is rejected to avoid Wi-Fi ownership conflicts. There is no guessed joystick wiring, deep-sleep wake circuit, wired Ethernet PHY, hardware emergency-stop guarantee, battery management or microphone implementation.

## Ownership and ordering

Board validates all reservations, capacities and confirmation before creating I2C0/U11, I2C1, LCD SPI2 and SD SPI3. U11 initializes outputs before output direction, with LCD/touch reset held then released. SD chip select remains deasserted except within one serialized command; startup/trailing idle clocks are explicit. The SD SPI host is not shared with another peripheral. Renderer owns panel IO/panel/display/two DMA buffers; Inputs owns the CST816 device and configured external GPIO/ADC handles; Audio owns I2S0; Power owns LEDC timer0/channel0. All live devices retire before Board releases buses. Partial startup follows the same ownership flags.

UART is never probed or opened during startup. A canonical machine connect request, compile gate, host policy, valid live owner/grant and confirmed UART electrical configuration are all required before its driver can open. Wi-Fi can reach Smoothieboard Ethernet HTTP through a LAN; it does not make the panel an Ethernet device. Task05 owns generation-specific endpoints and framing.

Panel rotation, RGB order, inversion and timing use the selected driver baseline and identity touch calibration; a later hardware phase must confirm them. No unrelated register sequence was copied. Unknown fitment/revision remains unknown even when the schematic is sufficient to write a candidate profile.
