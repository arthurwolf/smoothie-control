# Configure physical panel controls

Copy the stock example for your panel to the root of its SD card as `controls.yaml`, then restart the panel. On a panel with USB file access, place the file on the **SD card** volume. Keep the file's `version: 1` and `controls` mapping. The file controls input wiring only. It takes precedence over the saved device control settings, including the saved auxiliary buttons, encoder and joystick. Include any of those settings you want to keep. Removing the SD file restores the saved device configuration at the next startup. Existing device settings without a `controls` mapping keep the legacy board defaults and scheme inference.

| Panel | Stock navigation |
| --- | --- |
| [Waveshare round 1.85-inch](../examples/control-settings/waveshare-original-touch-185.yaml) | BOOT on GPIO0 is Next. PWR on GPIO6 is Select. |
| [Waveshare 3.49-inch bar](../examples/control-settings/waveshare-349-bar.yaml) | User key 1 on GPIO0 is Next. User key 2 on GPIO16 is Select. |
| [Waveshare 2.41-inch AMOLED](../examples/control-settings/waveshare-241-amoled.yaml) | Touch navigation with the existing BOOT key on GPIO0. |
| [Elecrow CrowPanel Advance 5-inch](../examples/control-settings/elecrow-crowpanel-advance-50.yaml) | Touch navigation with the existing BOOT key on GPIO0. |

## Pins and modifiers

Use a quoted pin string such as `"GPIO12!^"`. The suffixes can appear in either order. A pin without a pull suffix defaults to pull-up. A button is active high unless inverted.

| Suffix | Effect |
| --- | --- |
| `!` | Invert the digital input. A switch to ground normally uses `!^`. |
| `^` | Enable the internal pull-up. |
| `v` | Enable the internal pull-down. |
| `-` | Disable internal pulls. Use this with an externally biased line. |

Use one pull suffix per pin. Hardware resistors still affect the input. The `P1.14` syntax means port 1, pin 14, and requires a verified mapping in the selected board's firmware profile. The stock panels use GPIO names. An unused number alone does not establish that a pin is safe or accessible on a board. The round panel profile currently qualifies GPIO12 and GPIO13 as external-control test pads. Other profiles require board-specific qualification before using additional pins. [Smoothieware pin configuration](https://smoothieware.org/pin-configuration)

## Wiring examples

The following two-button example retains the round panel's stock keys and adds a switch to ground on its qualified GPIO12 test pad. Holding Next and Select together still goes Back.

```yaml
version: 1
controls:
  scheme: two_button
  next_pin: "GPIO0!^"
  select_pin: "GPIO6!^"
  back_pin: "GPIO12!^"
```

For focus navigation by encoder, connect its phases to the qualified round-panel pads. This example uses the stock PWR and BOOT buttons for Select and Back.

```yaml
version: 1
controls:
  scheme: encoder
  encoder_a_pin: "GPIO12^"
  encoder_b_pin: "GPIO13^"
  select_pin: "GPIO6!^"
  back_pin: "GPIO0!^"
```

For `scheme: cross`, use `up_pin`, `down_pin`, `left_pin`, `right_pin` and `select_pin`. A calibrated top-level `joystick` can supply the directions instead. This illustrative example requires an extension with the stated port pins mapped to qualified board GPIOs.

```yaml
version: 1
controls:
  scheme: cross
  up_pin: "P1.0!^"
  down_pin: "P1.1!^"
  left_pin: "P1.2!^"
  right_pin: "P1.3!^"
  select_pin: "P1.4!^"
```

Use the top-level `buttons` list for additional actions. With explicit controls, an entry can use `pin: "GPIO12!^"` and `action: focus_previous`. A pin string carries its own polarity and replaces the numeric pin and polarity fields. Existing entries with numeric `gpio`, `active_low`, `action` and optional `direction` or `repeat_ms` still work. When moving a switch to a named role, remove its old entry. Two assignments resolving to the same GPIO are rejected. Keep a top-level `encoder` in `adjust` mode to adjust values alongside button navigation, or use the named phase pins outside encoder navigation.

If a wiring edit is rejected, read the startup control diagnostic for the field and reason. Touch and the board's existing recovery path remain available. Correct the SD file or remove it and restart to restore the saved wiring.
