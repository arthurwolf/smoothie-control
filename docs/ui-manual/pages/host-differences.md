---
title: "Browser and ESP32 differences"
section: "Component library guides"
description: "What is identical in the browser and on the ESP32 display, what differs by design, and what is not yet verified on the device."
permalink: /pages/host-differences/
---

Both hosts run the same content with **one layout and rendering engine written twice**: the TypeScript core (browser, and the plugin and test tooling) and the C++ core (ESP32). The core computes every rectangle, every draw primitive and every state change. A host does three things: it measures text, it paints the finished scene, and it feeds input and time into the core. The browser does not use CSS flex, CSS grid or any browser layout to place content.

The goal is the same behavior, not the same pixels. This page lists where the two diverge, so you can design content that is correct on both. The sources are the changelog and `docs/implementation/02-esp32-platform.md` and `docs/implementation/03-browser-platform.md`.

## What is identical

- Layout: sizes are snapped to 1/64 px, flex flow, `wrap`, margin, absolute and overlay positions, `z`, aspect ratio, percent limits and bindable sizes ([Layout additions](../layout-additions/)).
- Round displays: the exact-chord layout is the default in both cores (`safe_square` is the explicit opt-out).
- Expressions, bindings, state, actions, timers, `animate`, `next_deadline_ms`, theme resolution (including the `components` overrides and ramps) and registry expansion. Shared fixtures replay the same scenarios through the TypeScript and C++ cores and compare numbers exactly. The native build uses `-ffp-contract=off` so floating-point results do not drift.
- Draw evaluation. Paths, groups, transforms, `repeat`, dashes, per-item opacity and the SVG subset are lowered by the core to the **12 output primitive kinds** (`rect`, `rounded_rect`, `line`, `polyline`, `circle`, `arc`, `ring`, `ellipse`, `triangle`, `gradient_rect`, `text`, `image`). A host never receives an SVG source, a path, a polygon, a group transform or a dash. See [Canvas draw reference](../canvas/) and [SVG](../svg/).
- Text breaking: `wrap` (`word`, `char`, `none`), `max_lines`, `overflow: ellipsis`, `text_align` and hard line breaks use one algorithm per host, `render/text_layout.ts` in the browser and `include/sc_platform/text_layout.hpp` on the device, which mirror each other. Measurement and paint use the same function, so the box height is the painted height.

## What differs, and why

| Subject | Browser | ESP32 |
| --- | --- | --- |
| Font | The page's own font. Measurement is the browser's. | Bundled Montserrat 14, 20 and 28 with a glyph placeholder. Only the bundled glyph subset is installed. |
| Text widths | Different from the device. A line may break at another word. | Measured by LVGL. Text without `wrap` or `max_lines` keeps LVGL's native measurement and drawing. |
| Maximum animation rate (`max_animation_fps`) | 20 (core default 10) | 20 |
| Time and wake-ups | A deadline scheduler plus a 250 ms heartbeat watchdog. No wake-ups while idle. | The main loop ticks the core when `next_deadline_ms` is due (checked at most every 5 ms). |
| Repaint | The whole scene is painted onto a canvas sized from the device pixel ratio. | Only the engine's dirty regions (padded by 2 px) are repainted between consecutive frames of the same screen. Anything else repaints the whole display. |
| Input | Pointer, touch, keyboard and wheel. A simulated controls card offers the three physical control schemes. | The attached hardware: touch, buttons, encoder or joystick, as declared by the board profile. |
| Colors | Theme colors as resolved by the core. | Theme colors through the palette fallbacks in `include/sc_platform/palette.hpp`, which mirror the core's token chains. A fixed emergency palette exists only before any theme is delivered. |
| Machine services | Complete TypeScript machine service, including the Wave 6 intents and snapshot fields. | The C++ machine service is not extended with the Wave 6 intents, `job_time` query or `host_observation` yet. |

### Not reproduced on the device

The LVGL painter does not reproduce:

- batched same-colour triangle fill (tessellation seams are possible),
- miter joins on thick polylines (they use round joints),
- right-to-left text, and text padding inside text nodes (lines break at the full node width).

Anything lowered by the core as described above still appears; only these rendering details differ. Allow for a pixel or two of difference in thick line joins and triangle fans, and avoid fine hairline art that depends on exact joins.

### Limits that matter on the device

| Limit | Value | Where it comes from |
| --- | --- | --- |
| Nodes in a scene | 1024 (`max_nodes`) | Core, both hosts. |
| Expanded library nodes in one screen | 512 (`max_expanded_nodes`) | Core, both hosts. |
| Draw primitives after lowering | 4096 per canvas (`max_draw_primitives`) | Core. The device also refuses a canvas primitive set with more than 4096 points. |
| Out-of-range geometry | Non-finite or out of range coordinates are refused with `render_geometry_invalid` | Firmware present step. |
| Animation rate | 20 fps | Both hosts. |
| Text lines | 16 (`max_text_lines`) | Core. |

On the device the free memory is the real limit, more than any figure above. The frame accounting charges resolved styles, text layout, placeholders, accessibility strings and assets against internal and PSRAM budgets. Test on the device before shipping a dense screen. For the cost of animation see [Timers, animation and the time root](../timers-animation/).

## Settings, network and live data

The `settings`, `network` and `live` roots and the `set_setting` action behave identically in both cores (shared fixtures replay them). What differs is the host behind them.

| Subject | Browser | ESP32 |
| --- | --- | --- |
| Where settings are saved | The browser's local storage, in plain text. Labelled PREVIEW-ONLY. May be unavailable in a private window. | `/sd/config.yaml` on the SD card (atomic write on a worker). Without a card, in memory, with a Wi-Fi record in non-volatile storage. |
| Wi-Fi | A timed simulation (connecting, connected, internet check). A control card forces offline or failed. No radio is used. | The real station with reconnect backoff and an internet probe every 30 seconds. |
| Scan list | Six invented networks | The radio's scan (up to 16, strongest first) |
| Live data | A real open-notify fetch if the browser permits it, else a mock orbit labelled PREVIEW MOCK | Plain-HTTP requests every 10 seconds on a worker |
| Reaching a control | Pointer and wheel scroll a container; keyboard focus follows the core | Encoder and buttons use the same core focus order: a control fully outside the scrolled area is unreachable, so keep controls above the details |
| Write delay | 800 ms before a Wi-Fi change restarts the simulated connection | 1.5 s before a Wi-Fi change restarts the real connection |

Nothing in this table is verified on the physical panel yet. See [Settings and config.yaml](../settings/) and [Network status and live data](../network-and-live/).

## Designing for both

1. **Do not size text to the pixel.** Give labels room (`grow`, `max_lines`, `overflow: ellipsis`) because the font differs. Check the narrowest layout in the browser, then on the device.
2. **Prefer a few simple primitives.** A busy SVG becomes many lowered primitives; both hosts draw them, but they count against the primitive limit and the device's memory budget.
3. **Use `animate` sparingly.** 20 fps is the ceiling; most indicators look fine at 2 to 10.
4. **Use the theme tokens**, not literal colors, so the palette fallbacks give a readable result on both.
5. **Provide a keyboard or button path.** The controls card in the browser simulates the encoder, cross and two-button schemes so you can exercise the same key hints and scroll indicators the device draws. See [Input](../input/).
6. **Test machine controls against a simulator first.** A request that the browser sends through the TypeScript machine service has no equivalent on the device until the C++ service mirrors it.

## Status on hardware

- The ESP32 renderer, text layout, theme resolution and the controls and indicators are covered by host tests, SDK emulator tests and headless LVGL pixel tests. **The behavior of the component library on the physical display is not yet verified.**
- The physical touch controller of the panel is unresolved: it does not acknowledge at its documented address, so touch input is not a working capability today. The two physical buttons do navigate (BOOT is Next, PWR is Click) in recorded sessions.
- The C++ core mirrors the component-library work except the new machine snapshot fields and the Wave 6 machine intents.
