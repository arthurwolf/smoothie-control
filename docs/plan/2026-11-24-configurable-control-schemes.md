# Configurable control schemes implementation plan

**Goal.** Let panel owners select a navigation scheme and wire onboard or added controls through the device settings file. Ship a complete stock example for each supported physical panel.

**Architecture.** Decode the controls section of the existing device-wide `host_config` YAML into a wiring description. Resolve pin references and validate them against the firmware's board profile before initializing hardware. Pass the selected scheme to the existing navigation and hint logic and expose the registered controls to the gesture system.

**Scope.** This plan covers the supported ESP32-S3 panels. The board build still selects the peripheral drivers and supplies the pin capabilities and connector map. Screen packages consume the resolved navigation capabilities. This file records the design and execution steps.

## Current implementation checkpoint

The working tree contains the settings decoder, board-aware input registration, the four stock examples and their documentation. The normal operator edit path is the SD-root `controls.yaml` file, which replaces only the controls portion of the saved device configuration at startup. Installation-specific port aliases require a verified firmware board mapping. The stock examples use native GPIO names.

An initial remote input and button-gesture run passed (receipt `728943714780495abcb442213b13222c`, cleanup verified). This preceded the final auxiliary pin-string and stock fixture regressions. A subsequent remote input run validated the four stock example files against the production decoder and board profiles (receipt `c3db1529279c46898d1cc1a01e6cbed7`, cleanup verified). The focused settings suite passed (receipt `7361f0376bcf4c9b85a719e1aed6a12e`). The wider settings suite passed 323 firmware settings, 193 settings-store and 591 network checks (receipt `a0657d144c124143895039341cac63b9`, cleanup verified). The final-source input run passed 491 input and 106 button-gesture checks (receipt `cfb4c1dbcc2e4e3ebee744b34f7135ea`, cleanup verified). Four target builds and virtual-SD reboot readback are tracked separately. Physical firmware updates and rewiring have not been performed.

Two verification dependencies needed narrow repairs. The wider settings test now checks the USB file-transfer name already present in the settings schema. The bundled controller profile compiles its existing save payload using a nested concatenation so each call stays within the compiler's argument limit. The payload fields and their order are preserved. The wider settings rerun and all four target builds passed after the corresponding repairs.

## Settings contract

```yaml
# Proposed controls section for the original 1.85-inch round panel.
controls:
  scheme: two_button
  next_pin: "GPIO0!^"
  select_pin: "GPIO6!^"
```

The scheme selects default navigation behavior and hints. Configured controls remain usable across schemes. For example, `two_button` uses Next and Select and keeps their Back chord. An optional `back_pin` provides a dedicated Back input at the same time. A cross setup can also have a wheel assigned to adjustment. Additional buttons can use the existing actions, including directional moves and activation.

| Scheme value | Primary controls and behavior |
| --- | --- |
| `two_button` | `next_pin` and `select_pin` drive scan navigation. Holding both generates Back. |
| `encoder` | `encoder_a_pin` and `encoder_b_pin` drive focus rotation. `select_pin` activates the focused item. |
| `cross` | The four direction roles provide spatial focus movement, with `select_pin` for activation. A calibrated joystick can supply the direction roles. |
| `none` | Touch-oriented defaults and hints. Explicitly configured auxiliary actions still dispatch. |

The proposed pin grammar accepts `GPIO<number>` for native ESP32 pins and `P<port>.<pin>` for a port and pin defined by the board profile. For example, `P1.14` means port 1, pin 14. Resolve that pair through an explicit map and report an unknown port or pin. Document only connector aliases backed by board evidence. Use quoted pin strings in examples.

Support `!` for inversion, `^` for pull-up, `v` for pull-down and `-` for no internal pulls. Propose pull-up as the default for new digital pin strings. Define uninverted button logic as active high and document the common active-low switch-to-ground form `!^`. Apply inversion independently of pull selection and independently to each encoder phase. Reject duplicate flags, conflicting pull flags, and unsupported modes such as open-drain and repeater on digital inputs. [Smoothieware pin configuration](https://smoothieware.org/pin-configuration)

Apply settings on startup. An absent `controls` block retains the legacy onboard registration, numeric GPIO configuration, and scheme inference. A present block owns primary navigation wiring, including any onboard pins explicitly named in it. Keep existing auxiliary button, adjustment encoder and joystick settings usable. Reject ambiguous duplicate declarations of the same physical pin or of the encoder or joystick itself. Retain existing gesture preferences wherever the same semantic button role still exists.

## 1. Decode settings and resolve wiring

- [x] Add configuration tests for stock pin strings, mapped port names, active-high buttons, independent polarity and pull selection, the four schemes, auxiliary inputs and legacy settings with no controls block.
- [x] Extend the settings contract in `firmware/components/sc_platform/system/configuration.cpp` and its accompanying header. Keep pin syntax decoding independent of board lookup. Resolve aliases to physical GPIOs before checking duplicate pins, so two spellings of the same pin conflict. Validate required scheme roles and identify the exact field in each error.
- [x] Reuse the pin claim policy in `firmware/components/sc_platform/input/inputs.cpp` and the capability data in `firmware/components/sc_platform/board/profiles.cpp`. Qualify exposed extension pins using the appropriate board revision and schematic. Route stock onboard input pins through their existing narrowly scoped exceptions. Preserve the original panel's power-key behavior and ownership of its separate power-control line.
- [ ] Verify unknown aliases, unavailable pulls, reserved peripherals, duplicate aliases, incomplete encoder pairs and missing primary roles. Confirm that invalid control settings cannot take over another peripheral's pins.

## 2. Register controls and preserve navigation behavior

- [x] Add input regressions in `firmware/tests/host/inputs.test.cpp` and run them alongside the existing `firmware/tests/host/button_gesture.test.cpp` suite. Cover a configured Next/Select pair plus dedicated Back, the same pair and chord on replacement pins, cross with an auxiliary action, and an adjustment encoder alongside two-button or cross navigation.
- [x] Update startup composition in `firmware/main/composition.cpp` and registration and dispatch in `firmware/components/sc_platform/input/inputs.cpp`. Register navigation and gesture roles from the resolved wiring. Keep the chord scoped to the Next/Select pair. Dispatch a standalone Back press once, without changing the chord or swallowing unrelated button events. Respect the explicitly selected scheme when choosing focus behavior and entry mode.
- [x] Feed gesture settings and help the actual registered button roles and dedicated Back capability. Verify that saved bindings reload by semantic role, that absent controls do not appear as editable, and that extra controls work even when the selected scheme has no default binding for them.
- [x] Verify the legacy startup path in the full-app emulator, and explicit touch-oriented auxiliary controls and registration rollback in host tests. Check the whole explicit wiring plan before registering it. If registration fails, unwind the attempted controls, report the problem and keep touch and recovery usable. Keep unrelated host settings subject to their existing validation.

## 3. Ship board examples and update documentation

- [x] Ship one settings example for each supported physical profile. Cover the original round 1.85-inch Waveshare, the 3.49-inch Waveshare bar, the 2.41-inch Waveshare AMOLED, and the 5-inch Elecrow CrowPanel Advance. Check the inventory against the firmware build profiles. Render stock onboard keys explicitly where applicable and preserve stock touch-first behavior on single-key boards.
- [x] Validate each example with the same parser, board profile, and pin validation path used at boot. Keep custom-wiring examples separate from stock examples and label pin numbers as illustrative unless verified for the named board.
- [x] Add a public guide under `documentation/` and link it from `README.md`. Explain where the active settings live, how to apply and recover from a wiring edit, scheme defaults and Back behavior, extra buttons, board-specific pin maps, supported modifiers, and migration from numeric pin settings. Include a two-button-plus-Back example, an encoder with click and Back, and a cross-button or joystick example.
- [x] Update `contracts/spec/controls-and-indicators-v0.1.md` so scheme descriptions account for optional physical controls and capability-driven hints. Add an Unreleased changelog entry for settings-based control wiring and the per-board examples.

## 4. Verify the complete path

- [x] Run the affected configuration, input and gesture tests through the project's remote build dispatcher. Build each supported ESP32-S3 profile and verify that its stock settings example passes the same configuration checks as the firmware.
- [x] Load the SD settings through the normal startup path in the full-app emulator. Reboot and read back the selected scheme and explicit settings status.
- [ ] With separately authorized physical testing and board custody, load a stock example and a verified custom wiring setup. Exercise Next, Select, the Back chord, dedicated Back and any configured auxiliary input. Exercise encoder and directional behavior on qualified hardware or report which checks were exercised through host tests alone.
- [ ] Verify a rejected pin assignment leaves touch and USB recovery usable. Physically confirm the legacy navigation after loading an older settings file. The host and emulator legacy checks passed. Record parser, build, runtime and physical results separately.

## Target and runtime receipts

- Original round panel target build passed, with 25 ESP32 SDK tests in emulation and verified dispatcher cleanup. Receipt `d5570154610e4706a9d678185f30f4c7`.
- Waveshare 3.49-inch bar target build passed, with 25 ESP32 SDK tests in emulation and verified dispatcher cleanup. Receipt `19d46836f69a485b916de7294feb54c0`.
- Waveshare 2.41-inch AMOLED target build passed, with 25 ESP32 SDK tests in emulation and verified dispatcher cleanup. Receipt `ddd3b97fe8bf494783c6b39e3ea6d89e`.
- Elecrow CrowPanel Advance 5-inch target build passed, with 25 ESP32 SDK tests in emulation and verified dispatcher cleanup. Receipt `fb23ce9971594e9a88477d44e5ba6e01`.

The first full-app emulator attempt stalled while downloading the pinned emulator archive and held the emulator cache lock. The same archive was already cached for the board SDK tests, and its SHA-256 matched the emulator SDK manifest. Adding that exact archive to the emulator cache and ending only this task's stalled installer released the pending runs. No panel or other agent's process was touched.

- Full-app virtual-SD reboot passed. The guest reached an authored screen with legacy settings, restarted after a valid `controls.yaml` was added, and reported explicit settings with the requested touch-oriented scheme. The run also passed 25 ESP32 SDK tests. Receipt `144d8498d6654745be526f46f94e124e`, dispatcher cleanup verified.

Host tests cover unknown aliases, duplicate physical pins, peripheral reservations, missing encoder phases, and rollback and retry after a driver registration error. Electrical pull behavior, physical replacement wiring, and USB recovery after a rejected assignment remain unverified. This goal did not flash or rewire a panel.
