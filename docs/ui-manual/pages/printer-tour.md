---
title: "Tour the thirty-four-screen printer package"
section: "Examples"
description: "A complete navigable demonstration built from ordinary screen documents."
permalink: /pages/printer-tour/
---

<figure><img src="{{ '/assets/screenshots/design-blueprint-wide.png' | relative_url }}" alt="The complete demonstration scales to a wide console while retaining its menu structure."><figcaption>The complete demonstration scales to a wide console while retaining its menu structure. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Open it

Open the [local panel preview](http://127.0.0.1:18474/?display=esp-round), then choose **Printer demo**. The package is bundled from the repository's canonical `demos/3d-printer/` files. Setup can also import that folder manually.

The demo has **no machine requests or plugins**. File names, temperatures, estimates and mesh values are illustrative. The Settings group is the exception to "nothing is real": its Wi-Fi, display and live-data screens read and write the host's settings, network and live roots (see below). Progress advances through explicit simulated milestones, not a fabricated live feed. Every screen identifies itself as DEMO.

## Screen map

![Printer demo navigation map]({{ '/assets/diagrams/printer-map.svg' | relative_url }})

Status; files; file details; start confirmation; printing; paused; stop confirmation; completion; Prepare; preheat; temperature; axis selection; X/Y/Z movement; homing; filament; loading; unloading; Tune; fan; speed/flow; Z offset; Settings; leveling; corner adjustment; mesh; motion; extrusion; Wi-Fi; Wi-Fi networks; Display; Live: ISS; About.

Back opens the explicit parent; Home opens status. Routes replace the active page. Menus scroll while title/navigation stay available. Numeric editors are local to a screen instance. Presets use separate session state, and Settings provides an explicit local reset.

## Adaptive authoring

`source/content.json` holds text, action definitions and parent routes. `source/author.py` generates ordinary restricted YAML, seven variants per screen (five on the four host-data screens, which skip the three upscaled roots for 1800 pixels and wider) and exact manifest records. It is an authoring tool, not a runtime dependency. Editing only a generated YAML file will be overwritten by regeneration; change the source model/generator deliberately.

## Settings, Wi-Fi and live data

Settings now opens three more screens. They are ordinary screens built from the same primitives; the host supplies the data.

| Screen | What it shows | What it writes |
| --- | --- | --- |
| Wi-Fi (`wifi.yaml`) | State dot and bars, network name and password fields, a Wi-Fi on/off button, Scan, then a card with network, address, signal, internet state and any error | `wifi.ssid`, `wifi.password`, `wifi.enabled`, and the `network.scan` command |
| Wi-Fi networks (`wifi-networks.yaml`) | The strongest scanned networks, paged, with an asterisk after secured ones; picking one returns to the Wi-Fi screen | `wifi.ssid`, and an empty `wifi.password` for an open network |
| Display (`display-settings.yaml`) | Brightness, screen timeout and sound | `display.brightness`, `display.timeout_s`, `sound.enabled` |
| Live: ISS (`live-iss.yaml`) | Latitude, longitude, people in space, update age, a simplified map; a "needs internet" card when offline | `live.enabled` |

No control has a Save button: each commit writes the setting. Controls are arranged so that all of them can be reached with next and previous on a 320 by 240 panel (see [Reaching controls on a small panel](../network-and-live/#reaching-controls-on-a-small-panel)). The two guides are [Settings and config.yaml](../settings/) and [Network status and live data](../network-and-live/). In the browser preview the data is simulated and marked PREVIEW-ONLY; nothing in this group has been verified on the physical panel.

## Try these routes

1. Prepare → Preheat → select PLA → Home: session target labels change.
2. Prepare → Temperature → edit a number → Enter: local editor commits without machine I/O.
3. Files → file details → start confirmation → printing → pause/resume → stop confirmation.
4. Settings → leveling/mesh: inspect illustrative geometry, then return Home.
5. Settings → Wi-Fi: type a network name and a password (8 or more characters for a secured network) and watch the state change; open the PREVIEW-ONLY panel under the preview to force an offline or failed connection.
6. Settings → Live data: wait for the simulated internet check, then read the labelled mock position.
7. Repeat on round, square, desktop and narrow portrait presets in all four styles.

## Embedded use

The package format is shared, but native image tint, fonts, touch calibration, available memory and physical display initialization remain platform responsibilities. A browser screenshot is not evidence that the same pixels appeared on an ESP32 panel. Installing SD content or flashing firmware follows the firmware owner's procedure.
