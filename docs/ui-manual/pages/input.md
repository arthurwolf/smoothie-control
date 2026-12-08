---
title: "Touch, keyboard and controllers"
section: "Guides"
description: "Author interactions against normalized input rather than browser event names."
permalink: /pages/input/
---

<figure><img src="{{ '/assets/screenshots/design-narrow-interaction.png' | relative_url }}" alt="A narrow viewport retains persistent navigation while the content body scrolls."><figcaption>A narrow viewport retains persistent navigation while the content body scrolls. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Focus and activation

Focusable primitives are button, toggle, number_input, text_input, list and canvas. Text, image and icon are not focus targets. The runtime computes focus from the selected visible, enabled tree and optional `layout.focus_order`. `initial_focus` must identify a focusable node in every possible root.

| Input | Author-visible behavior |
| --- | --- |
| Pointer/touch | Hit test, press capture, release/activation; cancellation drops capture |
| Tab and directional keys | Move focus through eligible targets |
| Enter | Activate, or submit when a submit handler exists |
| Space | Activate a non-text editor control |
| Escape / Back | Cancel unfinished text edit, cancel modal/pending navigation, or navigate Back |
| Encoder / joystick / gamepad | Normalized focus/adjustment/activation according to host mapping |
| Composition input | Draft text remains uncommitted until composition ends |

The host's device adapter determines physical mappings. A screen cannot assume a browser keyboard event such as `onclick` or install its own listener.

## Stable targets

Use a coherent focus order matching visual reading order. Keep controls large enough for the intended panel. A pointer capture cannot cross a screen-instance change; a release after navigation must not activate a new screen's unrelated control.

## Editing

Numeric and text inputs have explicit drafts. A committed draft is written to `screen.draft_<id>`. Arrows and encoder adjustments do not imply machine motion. A text input's placeholder is not its accessible name. Escape first cancels unfinished editing, preserving the operator's ability to leave without applying a value.

Choose an editor by the range and required precision. Use visible presets for common values, coarse and fine steps for broad ranges, and exact entry when rounding matters. Keep units, bounds and applied values visible while editing. Verify that focus and increment changes leave a draft until deliberate commitment.

For consequential numeric changes, present the current and proposed values together, with units and valid bounds. Choose a keypad that supports the field’s accepted sign, decimal and range. Explain unusual permitted values separately from invalid values and preserve the draft while correcting errors.

## Scrolling

Scrolling is bounded by the node's clipping region and content. Put long content in an overflow-scroll container while persistent navigation remains outside. Browser wheel input is normalized; do not depend on a particular wheel pixel delta as application state.

## Test a route with more than a mouse

Open the package, navigate only with Tab/Enter/Escape, adjust an editor, cancel it, and change display presets. Then test pointer activation at the edges and scrolling. Physical encoder detents, joystick thresholds, touch calibration and embedded latency require target-specific verification.
