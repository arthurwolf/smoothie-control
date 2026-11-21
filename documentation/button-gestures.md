# Configurable button gestures

Smoothie Control supports long, double and triple presses on its important navigation controls. Settings are stored separately from appearance preferences. The browser saves them in IndexedDB; firmware saves validated scheme profiles in NVS. Changing a profile does not reset themes or other settings.

## Defaults

The initial long-press threshold is 650 ms and the maximum gap between clicks is 300 ms. A single action waits until the press sequence is unambiguous, so a double or triple press cannot first activate the single action. A long press does not also activate a click on release. Ordinary directional movement and hold-to-repeat remain available. ESP32 button presses also use 25 ms electrical debounce; release edges are accepted immediately, separately from the gesture timers. The time from a recognized gesture to a physical LCD update has not been measured on hardware.

| Controls | Press | Default action |
|---|---|---|
| Two-button: Enter | Long | Context menu for the focused item |
| Two-button: Enter | Double | History Back |
| Two-button: Enter or Next | Triple | Special-press help |
| Two-button: Next | Long | Home |
| Two-button: Next | Double | Parent screen, one level |
| Wheel/arrow controls with Back: Enter | Long | Context menu for the focused item |
| Wheel/arrow controls with Back: Enter | Double | Switch to the previous ordinary screen |
| Wheel/arrow controls with Back | Back single | History Back |
| Wheel/arrow controls with Back | Back long | Home |
| Wheel/arrow controls with Back | Back double | Parent screen, one level |
| Wheel/arrow controls with Back: Enter or Back | Triple | Special-press help |

Profiles without a dedicated Back button use the two-button Enter/Next pattern. Controls that are not present on the selected device are not simulated as physical buttons.

## Configure and test

Open **Setup → Special presses** in the browser preview. Choose the control scheme, adjust timing, and select an action for each supported press. Profiles are independent. The tester reports detected press type and its configured label; it does not execute the binding or send machine commands. Use the help screen to review configured gestures at any time. Focused examples illustrate the press and an example result without executing it. Reduced-motion settings keep the diagrams understandable without animation.

The device uses an authored **Settings → Special presses** screen for its attached control profile. Native settings persistence, editor models, destination catalogues and firmware integration have passed host tests and ESP32-S3 compilation. Device rendering and physical interaction remain separate qualification stages. The authored editor includes Favorites editing, timing, defaults reset and a non-actuating tester. Controls reserved for directional repeat display an availability reason and cannot acquire conflicting extra bindings. Device gesture help also reads the persisted **Reduced motion** preference. No updated firmware has been installed as part of this feature.

Actions include Home, parent navigation by a positive number of levels, History Back, previous-screen switching, opening a chosen screen, Favorites, contextual actions, item help, gesture help, fine/coarse input adjustment, reset to the authored value, first/last item, machine controls, brightness, configured macros and No action. Invalid or unavailable screen and macro destinations are shown for correction. Machine controls opens a screen; it does not actuate the machine by itself. Macros use the ordinary confirmation, capability and machine-state checks.

## Contextual actions, favorites and authored screens

The contextual menu, Favorites and special-press help are ordinary editable YAML screens in `examples/shared-screens/gestures-v1/` (`context.yaml`, `favorites.yaml` and `gesture-help.yaml`). They use reusable configurable-entry components and may be adapted to an interface's layout. Favorites entries are configured separately from their presentation. Screen macros are declared under the `smoothie:gestures.macros` extension and can be exposed in context or Favorites with stable identifiers.

The existing Contextual actions binding opens actions for the focused item. With the default key assignments, hold Enter to open it. The menu offers only operations that apply to that item, such as input help, reset, fine/coarse adjustment and collection reordering. Machine controls is near the bottom when available. Closing a contextual screen returns to its originating screen and focus.

Configurable entry lists keep their authored viewport height inside scrolling context, Favorites and reorder screens. The outer screen scrolls when needed, while reorder controls remain reachable outside the list.

Reordering and remembered input increments edit the screen's authored YAML. The editor identifies the screen and component by stable IDs, preserves unrelated text and comments, and rewrites that screen file in place after validation, keeping the previous version beside it as `<file>.bak`. Conflicting changes to the same field, interrupted writes or invalid identifiers leave the previous file intact. Cancel makes no write. Shared templates are read by path; no manifest records need updating after an edit.

Browser edits update the active package copy in IndexedDB, not files in the host folder. To get YAML back out, open **Screen graph** and choose **Download YAML** beside a screen. The browser downloads the exact manifest-verified YAML from the selected revision. The download is a copy; it does not overwrite the original directory. Firmware stores edited package revisions on the interface storage volume.

## Limits

Chord gestures and press-and-turn are not supported. Browser rendering, native host tests and firmware compilation do not prove physical-panel interaction. Verify physical control timing, display rendering and storage behavior on the target device before treating those as hardware-qualified.


### Device destination choices

The authored Special presses and Edit favorites screens offer validated screen and macro lists from the active immutable package revision. Opening an editor loads at most four manifest entries per storage-worker batch; malformed screens, changed hashes and invalid macro action definitions cannot become choices. Choosing a row only changes an inert settings draft. A saved bookmark must name a decoded package screen; a saved macro must have a valid definition in the package. Macro execution remains scoped to the originating screen and follows the normal permission/confirmation pipeline; a macro listed elsewhere in the package can be unavailable in the current context. Existing missing targets remain visible for correction rather than being silently reset. ESP32-S3 target compilation has passed; rendered device acceptance of these editors remains in progress.


## Screen context menu

Hold a finger on the panel for two seconds, right-click the panel with a mouse, or assign **Screen context menu** to a button's double or triple press in Special presses. A touch scroll, second contact, or canceled press clears the hold.

**Home** jumps to the active interface's Home. **Machine status** displays available connection, job, and alarm information without issuing machine commands. Close or Back returns to the originating screen.

Authors can add a third row under `extensions.smoothie:gestures.screen_shortcut` with `label` and `path`. The destination uses the current interface's content and must declare `frame: none` with no lifecycle hooks, triggers, session defaults, or actions other than Back. The engine checks the full destination, including its variants, before entering it.
