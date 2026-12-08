# Input capabilities

Input capabilities tell a screen which controls the operator can use. Use them for control-specific instructions and optional shortcuts. The display host supplies what it can detect, and the operator can override individual inputs for that installation.

## Configure a display

Open **Settings → Input capabilities** in a machine interface or the offline printer demo. Select a control to cycle through its three choices.

- **Auto** uses what the host detected. An input the host could not establish is treated as unavailable.
- **Available** lets screens assume that the operator can use that input.
- **Unavailable** tells screens to use the generic guidance or another available input.

Firmware stores these choices in `/sd/config.yaml`. The Raspberry Pi host uses `config.yaml` in its state directory. These files use flat keys. For example, a keyboard-equipped kiosk with no touch input can use the following settings.

```yaml
inputs.keyboard: available
inputs.touch: unavailable
inputs.pointer: auto
inputs.buttons: auto
inputs.encoder: auto
inputs.joystick: auto
inputs.gamepad: auto
```

Omitted keys default to `auto`. Changes from the settings screen take effect immediately. File edits are read when the host loads its settings. The browser and desktop shell save choices in their own local storage, so changes there apply to that browser or desktop installation.

Firmware detects initialized touch, buttons, encoder and joystick. The Raspberry Pi host checks for an opened touch device and attached keyboards when it starts. In a browser or desktop shell, Auto detects touch and a fine pointer at startup. The browser cannot reliably determine whether a physical keyboard is attached, so set Keyboard to Available when its presence is known.

## Read capabilities in a screen

Use the effective Boolean flags `capabilities.input_keyboard`, `capabilities.input_touch`, `capabilities.input_pointer`, `capabilities.input_buttons`, `capabilities.input_encoder`, `capabilities.input_joystick` and `capabilities.input_gamepad`. These flags work in text bindings and visibility conditions. The raw `settings.inputs.*` values describe the stored preference shown by the settings screen.

```yaml
kind: text
text: Confirm the edited value, then apply it.
wrap: word
bindings:
  text: >-
    capabilities.input_keyboard
    ? "Press Enter to confirm the edited value, then apply it."
    : "Confirm the edited value, then apply it."
```

Keep the generic instruction usable with every supported control. If several inputs are available, keep any input-specific text optional and leave essential controls and exits reachable. Preview screens with the capability both on and off, including the smallest relevant display.

The settings declare hardware availability to screens. The host adapters still determine which events arrive and how they are routed. Machine actions and plugins continue to use their own capabilities and authorization policies.
