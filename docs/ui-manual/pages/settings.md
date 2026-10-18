---
title: "Settings and config.yaml"
section: "Guides"
description: "Persisted preferences, the settings root, the set_setting action, the registry of keys and the config.yaml file on the SD card."
permalink: /pages/settings/
---

A panel keeps a few preferences that must outlive a restart: display brightness, screen timeout, sound, the Wi-Fi network and its password, the host name and whether live data is on. They are **settings**. Settings belong to the host, not to your package. A package reads them through the `settings` root and asks the host to change them with the `set_setting` action. The package never stores them itself, which is why it contains no Save button.

This page covers the content side (what you write) and the storage side (what the host does). Wi-Fi status and live data are on [Network status and live data](../network-and-live/).

## Settings are not state

| | `screen` / `session` state | `settings` root |
| --- | --- | --- |
| Written by | `set_state` | `set_setting` |
| Lifetime | One screen instance, or one runtime session | Survives restarts and package changes |
| Stored in | Memory | `/sd/config.yaml` on the device, browser storage in the preview |
| Validated by | The core (inert data only) | The host, against its registry of keys |
| Shown with | `screen.key`, `session.key` | `settings.display.brightness` |

A package that needs a durable preference of its own has no way to create a key: the registry below is fixed by the host. Use `set_state` with scope `session` for anything that may be forgotten.

## Read a setting

`settings` is a read-only JSON object that the host replaces as a whole. A dotted key is a nested path, so the key `display.brightness` is read as `settings.display.brightness`. It is readable in bindings, draw expressions and event expressions, like `machine`.

```yaml
- id: sound_state
  kind: text
  text: "Sound"
  bindings:
    text: '(settings.sound.enabled ?? true) ? "Sound: on" : "Sound: off"'
```

A missing path is Unknown, never a default chosen by the core, so always add `??` with a sensible fallback. Until the host has delivered its first `settings` object every path is Unknown, which is what a package sees while it loads.

## Write a setting

`set_setting` takes a dotted lowercase `key` and exactly one of `value` (inert JSON) or `value_expr` (an event expression), with an optional `if` guard. It is listed with the other kinds in [Events and actions](../actions/#set_setting).

An edited control commits its draft, then runs its `change` handler. The draft is `screen.draft_<id>`, so the whole pattern is one action:

```yaml
- id: wifi_ssid
  kind: text_input
  max_length: 32
  charset: ssid
  placeholder: Network name
  bindings: {value: 'settings.wifi.ssid ?? ""'}
  a11y: {label: Network name}
  events:
    change:
      - {kind: set_setting, key: wifi.ssid, value_expr: screen.draft_wifi_ssid}
- id: brightness
  kind: number_input
  min: 5
  max: 100
  step: 5
  bindings: {value: 'settings.display.brightness ?? 80'}
  a11y: {label: Brightness percent}
  events:
    change:
      - {kind: set_setting, key: display.brightness, value_expr: screen.draft_brightness}
```

The `value` binding means the control shows what the host really stored, not what was typed. If the host refuses the write, the field returns to the stored value on the next frame.

### Toggles: use a button

An on/off setting is a button that negates the current value:

```yaml
- id: sound_enabled
  kind: button
  text: Sound
  bindings:
    text: '(settings.sound.enabled ?? true) ? "Sound: on" : "Sound: off"'
  events:
    activate:
      - {kind: set_setting, key: sound.enabled, value_expr: '!(settings.sound.enabled ?? true)'}
```

The primitive `toggle` node is not used for settings. It keeps the draft of its first change and reports that same draft on every later change, so a second tap cannot switch the setting back. This is a known defect of the current runtime (`packages/core/src/runtime/runtime.ts`, mirrored in `native/core/src/runtime.cpp`); the button works on both hosts. The [Toggle](../component-toggle/) page describes the node itself.

### What the core does

1. It evaluates `value_expr`. An unknown result skips this action with a diagnostic and writes nothing.
2. It writes the value at the dotted path of the `settings` root immediately, so the screen updates in the same frame.
3. It emits one `setting_write` effect `{key, value}` for the host.
4. The host validates, persists, applies side effects and answers with a new `settings` object. That object is authoritative: it replaces the optimistic one.

The key grammar is dotted lowercase segments `[a-z][a-z0-9_]*`, at most 8 segments and 64 bytes. A key outside this grammar makes the screen invalid content. `set_setting` never creates a machine request and needs no machine authorization. A plugin-owned view may not use it (`permission_denied`), and [change triggers](../change-triggers/) still allow only `set_state`.

### A refused write

The host reports a refused value (out of range, too long, unknown key) in its answer. Each refusal becomes a diagnostic `setting_rejected` with the message `<key>: <reason>`, and the replacement object puts the old value back. The core does not compare the optimistic value with the answer, because a debounced or reordered answer would raise false alarms.

## The registry

The host accepts only these keys. Anything else is refused. `network.scan` is a command, not a stored setting; it is described on the [network page](../network-and-live/#asking-for-a-scan).

| Key | Type | Range | Effect on the device |
| --- | --- | --- | --- |
| `display.brightness` | number | 5 to 100 (%) | Backlight level |
| `display.timeout_s` | number | 0 to 3600 (seconds, 0 never) | Screen blanking delay |
| `sound.enabled` | boolean | | Mutes or enables the sound output |
| `wifi.enabled` | boolean | | Starts or stops the station |
| `wifi.ssid` | text | 1 to 32 bytes | Network to join |
| `wifi.password` | text | 0 to 63 bytes | Password; empty means an open network |
| `network.hostname` | text | host name rules | Name announced on the network |
| `live.enabled` | boolean | | Starts or stops the ISS polling |

Changing any `wifi.*` key or the host name restarts the connection after a short delay (1.5 seconds on the device, so typing a password is not a reconnect storm). The setting itself is written when the field is committed, not on every key press.

## config.yaml on the SD card

On the device every accepted setting is saved in `/sd/config.yaml`, at the root of the SD card. It is outside the package folder and outside the package inventory, so replacing or removing a package never touches it, and the package loader never reads it. The file is a flat list of dotted keys:

```yaml
# Smoothie Control settings (edited on the panel or by hand)
display.brightness: 80
display.timeout_s: 0
sound.enabled: true
wifi.enabled: true
wifi.ssid: "MyNetwork"
wifi.password: "secret"
live.enabled: true
```

- The file may be edited by hand on a computer. The panel reads it at start.
- Keys the panel does not know (for example keys of a newer firmware) are preserved when it rewrites the file. Do not rely on comments surviving a rewrite.
- Writes are atomic: the new file is written next to the old one and renamed, so removing power cannot leave half a file. Writing runs on a worker, never on the interface turn.
- When `config.yaml` exists it is the single source of truth.

### Without an SD card

If the card is missing or read-only, `settings.available` is `false` and the values stay in memory until the next restart. Show that to the user:

```yaml
- id: no_sd_note
  kind: text
  text: "No SD card: changes last until restart."
  visible_when: '(settings.available ?? true) == false'
```

The Wi-Fi station record is mirrored into the device's non-volatile storage, only so that the panel can still join its network after a restart when the card is absent.

### The Wi-Fi password is stored in plain text

The Wi-Fi password is written to `config.yaml` as readable text. This was a deliberate request: it keeps the file hand-editable and avoids a key store. It means anyone who can read the SD card can read the password. Use a network you are content to share with whoever has the card, and do not reuse a password. The panel never shows a stored password: a `secret: true` field masks its text, and the demo never prints it.

## Preview and device

The browser preview has no SD card. It simulates the host: settings are validated against the same registry and kept in the browser's local storage, labelled PREVIEW-ONLY in the page. Local storage is plain text too, and it can be unavailable (private windows), in which case settings last until the page is closed. See [Browser and ESP32 differences](../host-differences/#settings-network-and-live-data).

Nothing on this page has been verified on the physical panel yet. The content contract, both cores and the browser simulation are tested; the firmware settings store is covered by host tests only.

## Where the details live

The exact shapes of the `set_setting` action, the `setting_write` effect and the `host_root_changed` event are in `contracts/spec/serialized-fields-v0.1.md` and `contracts/spec/content-format-v0.1.md`. The error is listed in `contracts/spec/error-codes.md`. The design record is `docs/wifi-setup/DESIGN.md`.

The [printer demo](../printer-tour/#settings-wi-fi-and-live-data) and the downloadable [settings example](../examples/#settings-and-wi-fi-example) use these actions.
