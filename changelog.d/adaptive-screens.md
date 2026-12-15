### Added
- Layout `margin` can name a theme spacing size, like `padding` and `gap`; the screen schema accepts the names. New standard sizes `snug`, `roomy` and `wide`; library components use size names instead of fixed pixel paddings.
- The browser follows the theme's sound setting and volume as the firmware does; shipped themes now allow sound, so the device's sound switch decides. Input error messages appear in the browser, and the theme's `error_label` is the ESP32's short form.
- Displays with a known pixel density get a 7 mm minimum touch size (applied per screen only where nothing becomes hidden, pushed off or overlapping) and a touch in a gap goes to the nearest control; much denser panels (2.41-inch) also get larger text and padding. Browsers and unknown displays are unchanged.
- Translations: a catalogue (`strings`, `direction: ltr|rtl`) replaces on-screen text with English fallback, and right-to-left mirrors the layout. The ESP32 loads the language named in `i18n/selected` on the SD card, and the web app has a Language setting in Appearance (a long translated button label wraps inside its authored width instead of squeezing its neighbours); two catalogues of test data are in `examples/i18n/`.
- Screens adapt to the machine: one row per mapped fan or switched output (name button and on/off switch, up to 16), a Heaters list when there are several hotends or heaters, a Spindles list when there are several spindles, one tool button per extruder, homing and positions for A, B and C axes, and work systems G59.1 to G59.3.
- Screen format: a `repeat` field on child nodes; host mapping kinds `switch` and `laser` with optional `label`, `role` and `tool`; `machine.devices` lists.
- Wi-Fi, Sound and Live data in the 3D-printer demo and the device screens are on/off switches.
- Generated interface screens use a vertical title and stacked navigation on the 640 × 172 display.
- Added quarter-turn text captions and a short landscape Power observations layout with side controls.

### Fixed
- Job recovery keeps its title. Machine panels distinguish tasks with destination icons, name missing readings and unavailable functions, and use spare height for controls. Work coordinate choices fit in a grid on roomy panels. Shared settings have clearer headings, and large workspace menus and short-display rails load their icons from the shared folder.
- Buttons with an icon above their caption are centred again: the icon and caption form one group centred in the button, a caption that fits is placed exactly under the icon, and centred buttons tall enough for icon-over-caption always stack, so neighbours in a row look alike (engine, shared by browser and firmware). Before/after review: `docs/component-set-gaps-review.html`.
