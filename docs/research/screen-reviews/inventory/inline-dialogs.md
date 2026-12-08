# Inline dialog destinations

The current 2,091-route inventory contains 56 explicit `show_dialog` actions. Each opens Read alarms from its family’s `alarms.yaml`. The current generated layout variants declare six instances in Universal Large and five in each of the ten other bundled families. Every instance uses the same alarm-message binding, Done choice and cancellation behavior. No demo or shared-library route declares one. The [operator replay](../research-led-pilot.md) covers 880 Read alarms journeys across all eleven families, twenty presets, two focus input schemes and two observation states. The [dialog host review](../host/runtime-dialog.md#alarm-reading-in-the-browser-and-desktop-hosts) covers actual Chromium, Electron and native Pi rendering, reading and return. Authored confirmation routes and forms have their own rows in the family inventory. Native editors, runtime prompts, desktop dialogs and other programmatic surfaces have rows in [programmatic surfaces](programmatic.md).

## Runtime entry points

| Entry point | Consumers and meaningful states |
| --- | --- |
| Core `PlatformDialog` effect | Declared content actions and authorized plugin actions reach the same effect. On browser and Electron it opens the shared dialog service. On firmware it opens the panel renderer dialog. Verify text and numeric input, limits, choice selection, cancellation, focus return and retiring the owner. |
| Firmware assisted editor | Version scope and stale override, multiline prompt, send consent with optional fallback, generation in progress, validation or generation failure, review choices, saving or undoing, save failure, reload failure and saved acknowledgement. Exercise through the isolated emulator fixture. |
| Firmware storage catalogue | The non-cancelable repair warning appears after invalid SD entries are found. View interfaces opens the catalogue. Dismiss returns to Home without opening it. Both choices leave the catalogue untouched. See the [firmware recovery evidence](programmatic-recovery.md). |
| Desktop serial device prompt | The desktop session shows a native no-device message when the picker is empty, presents a device menu for multiple choices and returns an empty selection on dismissal. The [desktop window review](../host/desktop-windows.md) records synthetic-port evidence. |
| Native desktop About | Linux native message box with open, dismiss and focus return, documented in [desktop windows](../host/desktop-windows.md#native-about-dialog). |
| Browser assisted editor | Separate application modal for generation, preview, validation, diff, discard and save. Use disposable browser storage and an intercepted generation fixture. |
