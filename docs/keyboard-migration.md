# Panel text entry

Tapping a panel text field opens a keyboard with all 26 letters. ABC, 123 and #+= switch between letters, numbers and symbols. Use the arrows to move the insertion point. Del removes the character before it. Tap aA once for one capital, twice to lock capitals and again for lowercase. Done commits the draft. Esc discards it. A dialog still waits for its own choice after Done.

## Display layouts

The table gives the smallest letter width and height in display pixels measured in Chromium. Physical size depends on the panel.

| Display | Letter arrangement | Minimum width × height |
| --- | --- | --- |
| 172 × 640 | Three columns in alphabetical order | 50 × 46 |
| 360 × 360 round | Four rows of 6, 8, 7 and 5 letters inside the circle | 40 × 39 |
| 640 × 172 | QWERTY with controls on the sides | 44 × 43 |
| 600 × 450 | QWERTY with mode buttons above | 55 × 74 |
| 800 × 480 | QWERTY with an extra digit row | 74 × 66 |
| 256 × 144 preview | Title and draft share a row | 22 × 21 |

## What changes for screen authors

Keep using `text_input`. The examples and demos contain 87 direct fields and 24 search fields. Search, autocomplete, combo boxes, tags and text areas use that same field internally. The editor inherits the field label, initial value, masking, character rules and length limit. A hostname offers letters, digits and a hyphen. Numeric fields retain their numeric keypad. A wheel or two buttons can still select groups and then characters.

The component lab deliberately demonstrates an inline `keyboard` and a `password_input` with its own keyboard, reveal toggle and open/close events. These two components still use their authored layouts. For a password with the adaptive editor, use a `text_input` with `secret: true`, as the shared Wi-Fi screen does. Browser setup forms and source editors keep normal browser editing.

## Implementation and checks

The shared C++ model in [entry_model.ipp](../native/core/include/smoothie_control/entry_model.ipp) selects the layout, measures keys and edits the draft. Firmware and the Linux panel renderer use it directly. The browser sends the draft, cursor, mode and viewport through [the WebAssembly handler](../native/wasm/src/entry_handlers.cpp). The hosts paint those rectangles and send the completed value to the original field. Touch text dialogs start with the alphabet even when physical buttons are present.

Chromium exercised the pointer adapter, overlay and compiled engine with a test field on all 20 presets in [display_presets.ts](../web/src/display_presets.ts). Each run checked the alphabet and key centers, switched modes, typed `a2!` and verified the committed text. A separate dialog test used a 390-pixel browser window. These checks cover the shared route. They do not replay every application screen.

The native entry suite passed 105,346 checks. The browser passed 62 tests and type checking. Native interactions passed 328 checks and direct framebuffer capture passed. The round ESP32-S3 build passed 25 software tests before the final 256 × 144 preview adjustment. That adjustment was checked by the native entry suite and Chromium. No panel was flashed or physically tested.
