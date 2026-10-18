---
title: "Network status and live data"
section: "Guides"
description: "The network and live roots: Wi-Fi state, signal, internet check, the scan list, and the International Space Station demo data."
permalink: /pages/network-and-live/
---

Two more host-owned roots, `network` and `live`, let a screen show whether the panel is on Wi-Fi and display data fetched from the internet. Like `settings`, they are read-only JSON objects that the host replaces as a whole whenever something changes. They are readable in bindings, draw expressions and event expressions. A path the host has not provided is Unknown, so write every binding with a `??` fallback.

Nothing here lets content open a connection, choose a URL or run code. The host decides what is fetched. A screen only reads the result.

## The network root

| Field | Type | Meaning |
| --- | --- | --- |
| `network.state` | text | `off`, `no_credentials`, `connecting`, `connected` or `failed` |
| `network.ssid` | text | The network being joined or joined |
| `network.ip` | text | Address; present when connected |
| `network.rssi` | number | Signal strength in dBm (for example -57); absent unless connected |
| `network.internet` | text | `unknown`, `checking`, `online` or `offline` |
| `network.error` | text | Short reason after `failed`; absent otherwise |
| `network.scanning` | boolean | True while a scan runs |
| `network.networks` | list | Newest scan, strongest first, at most 16 entries of `{ssid, rssi, secure}` |

Connected to a router is not the same as having internet: the router may have no uplink. The host checks separately, so test `network.internet` before you show anything that needs the internet.

```yaml
- id: wifi_state
  kind: text
  text: Wi-Fi is off
  bindings:
    text: '(network.state ?? "off") == "connected" ? concat("Connected to ", network.ssid ?? "") : (network.state ?? "off") == "connecting" ? "Connecting..." : (network.state ?? "off") == "failed" ? concat("Failed: ", network.error ?? "") : "Wi-Fi is off"'
```

A signal bar or state dot is a small [canvas](../canvas/) whose draw expressions read the same root, for example a circle filled with `(network.internet ?? 'unknown') == 'online' ? 'success' : 'disabled'`. A decorative canvas takes focus unless you disable it, see [Reaching controls](#reaching-controls-on-a-small-panel).

### Scan results

`network.networks.0.ssid`, `network.networks.0.rssi` and `network.networks.0.secure` pick the strongest network. A path past the end of the list is Unknown, so a slot bound to `network.networks.5.ssid` with `visible_when: '(network.networks.5.ssid ?? "") != ""'` hides itself when there are fewer results. There is no list-expansion for a runtime array, so the demo declares a fixed number of slots and a "More networks" button that pages through them with `screen.page`.

Choosing a network is a [`set_setting`](../settings/#write-a-setting) action:

```yaml
events:
  activate:
    - {kind: set_setting, key: wifi.ssid, value_expr: network.networks.0.ssid}
    - {kind: set_setting, key: wifi.password, value: "", if: 'network.networks.0.secure == false'}
    - {kind: navigate, target: wifi.yaml, mode: replace}
```

The second action clears a stored password when an open network is picked. A secured network keeps the old password field for the user to type.

### Asking for a scan

A scan is started by writing the command key `network.scan`:

```yaml
- {kind: set_setting, key: network.scan, value: true}
```

It is not a stored setting. The host starts the scan, answers with the unchanged `settings` root, and publishes `network.scanning` and then `network.networks`. If the scan cannot start, the host reports a `setting_rejected` diagnostic.

## The live root

`live` carries the demo data source: the International Space Station position and the number of people in space, fetched from the public open-notify service. The host polls only while the panel is online and `live.enabled` is on, and it stops when either becomes false.

| Field | Type | Meaning |
| --- | --- | --- |
| `live.status` | text | `idle`, `loading`, `ok` or `error` |
| `live.updated_ms` | number | Host time of the last successful poll, in milliseconds |
| `live.iss_lat`, `live.iss_lon` | number | Position in degrees |
| `live.iss_time` | number | Time of the position, Unix seconds (UTC) |
| `live.people_in_space` | number | People currently in space |
| `live.craft_count` | number | Crafts carrying them |
| `live.source` | text | Preview only: `open-notify` or `preview-mock`; absent on the device |

The device checks the internet with a plain-HTTP request to `connectivitycheck.gstatic.com/generate_204` every 30 seconds while connected, and polls `api.open-notify.org/iss-now.json` and `astros.json` every 10 seconds. Both are plain HTTP and need no key or TLS, so the demo carries no secret.

Show a "needs internet" state instead of stale or zero values:

```yaml
- id: needs_internet
  kind: container
  visible_when: '(network.internet ?? "unknown") != "online"'
  children:
    - {id: needs_text, kind: text, text: Needs internet}
- id: latitude
  kind: text
  text: "Latitude: -"
  visible_when: '(live.status ?? "idle") == "ok"'
  bindings: {text: 'concat("Latitude: ", fmt(live.iss_lat ?? 0, 2), "°")'}
```

The "Updated N s ago" line subtracts `live.updated_ms` from `time.ms`. Both must come from the same clock. On the device both are uptime; in the preview the host aligns them. Treat the number as a rough age.

The demo's world map is a simplified illustration drawn with canvas primitives. It is labelled not to scale and is not a cartographic projection.

## Reaching controls on a small panel

Encoders and buttons move focus with next and previous. The core's focus order contains only controls that are visible, enabled, have a non-empty clipped area and are interactive. It never scrolls to reach one. A control that is entirely below the visible edge of a scrolling container cannot be focused, and scrolling itself is a pointer or wheel event. On a 320 by 240 panel the demo has about 116 pixels of content height, so a second row of controls is already out of reach if the first rows are tall.

Practical rules, used by the demo screens:

- Put every control above the information. The status card is last and only needs scrolling to read.
- Put two controls side by side with `grow: 1` and `basis: 0` instead of stacking them.
- On compact and tiny variants use the label as the `placeholder` instead of a separate label line.
- A canvas used only as an indicator is a focus stop by default. Give it `enabled_when: "false"` (the documented workaround in `contracts/spec/components-gaps-disposition.md`) so next and previous skip it.
- Page long lists. Do not rely on scrolling to reach a button.

## Preview and device

| | Browser preview | ESP32 panel |
| --- | --- | --- |
| Wi-Fi | Simulated with timers: connecting, connected, then an internet check. A control card forces offline or failed. | The real station, with reconnect backoff |
| Scan list | Six invented networks | The radio's scan, strongest first |
| Password check | Secured networks need 8 or more characters | Decided by the access point |
| Live data | A real fetch of open-notify when the browser allows it, otherwise a mock orbit labelled `PREVIEW MOCK` | Real plain-HTTP requests on a worker |

Everything labelled preview-only in the page is a simulation. No radio is used and nothing here is verified device behavior. The device code is tested on a host; the state sequence with a real access point (connected, internet online, offline) has not been observed on hardware.
