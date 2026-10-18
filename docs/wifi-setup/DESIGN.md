# Wi-Fi, settings and text entry — design (2026-10-16)

Goal: Wi-Fi on the ESP32 firmware, a general "screens edit settings" mechanism persisted to `config.yaml` on the SD card, a text-input entry screen adapted to the available controls, demo settings/Wi-Fi screens with live status, a live-internet demo screen, and updated authoring documentation.

Existing facts (verified in source, 2026-10-16):
- `text_input` / `number_input` primitives exist (contracts/spec/serialized-fields-v0.1.md). Activation draft/commit path: native/core/src/runtime.cpp:100-101 (draft state `draft_<id>` in screen scope, authored `change`/`submit` events).
- Firmware overlay editor: firmware/components/sc_platform/display/editor.cpp (6-column key grid driven by one-dimensional next/previous/activate scan; pages a-z, A-Z, symbols).
- Firmware station record in NVS (`wifi_station`), `Network` class (firmware/components/sc_platform/transport/network.cpp) has no status, no reconfigure, 3-retry limit.
- Host-owned state roots today: `machine`, `capabilities`, `time`. No settings root, no persistence action.

## 1. Contract additions (both cores, identical semantics)

### Host-owned roots
`settings.*` (persisted preferences) , `network.*` (Wi-Fi status), `live.*` (internet demo data). Each is a JSON object supplied by the host through ONE new core event `HostRootChanged{root: "settings"|"network"|"live", value: object}` (full replacement, bounded by existing limits). Bindings read them like `machine` (`settings.display.brightness`, `network.state`). Missing paths are Unknown, never defaulted by the core.

`network` object fields: `state` (`off|no_credentials|connecting|connected|failed`), `ssid` (string), `ip` (string), `rssi` (number dBm, absent unless connected), `internet` (`unknown|checking|online|offline`), `error` (short string, absent when none), `scanning` (bool), `networks` (array of `{ssid, rssi, secure}` newest scan, max 16, strongest first).
`live` object: `status` (`idle|loading|ok|error`), `updated_ms`, plus per-source fields (see section 4).

### Action `set_setting`
`{kind: set_setting, key: "wifi.ssid", value: <json> | value_expr: <expr>}`. `key` is dotted lowercase segments `[a-z][a-z0-9_]*`. Core behaviour: writes the value into the `settings` root immediately (optimistic) and emits a host effect `SettingWrite{key, value}`. The host validates against its registry (type, range, length, enum), persists, applies side effects and replies with `HostRootChanged{settings, authoritative_object}`. A rejected write is reverted by that authoritative reply (full replacement) and reported by the host itself: the reply carries an optional `rejected: [{key, message}]` list and the core turns each entry into a diagnostic `setting_rejected` (`message` = `<key>: <message>`). The core does not diff the optimistic value against the reply, because debounced or reordered replies would raise false rejections (implemented decision, Lane A, 2026-10-16).

Exact shapes (identical in both cores):
- Event (TypeScript): `{kind: "host_root_changed", root: "settings"|"network"|"live", value: <object>, rejected?: [{key: string, message: string}], now_ms}`. Native: `HostRootChanged{std::string root; JsonValue value; std::vector<SettingRejection> rejected;}`, `SettingRejection{key, message}`.
- Effect (TypeScript): `{kind: "setting_write", key: string, value: <json>}`. Native: `SettingWrite{std::string key; JsonValue value;}`.
- Unknown root or non-object value: `invalid_content` error, state unchanged. `set_setting` is denied (`permission_denied`) on plugin-owned views; change triggers still only allow `set_state`. The effect is state-only: it never creates a machine request and needs no machine authorization. Also add `Action.kind` JSON support in schema, validator, TS and native encoders/decoders, parity fixtures.

Authoring pattern (no Save button anywhere): a control's `events.change` runs `set_setting` with `value_expr` = the committed draft (`screen.draft_<id>`). Toggles/number_inputs/lists use the same action. Convenience sugar is NOT added in v0.1.

### Text input node additions
`text_input` gains optional `secret: bool` (display masked `•`, draft still bounded) and `charset` (`text|ssid|password|hostname|number`, default `text`) selecting the key pages. `a11y.label` is the entry-screen title. Activating a `text_input` always opens the host entry screen; committing it injects focus + text(replace) + activate through the existing commit path (editor.cpp content_input), so `change` fires through the single commit semantics.

### Entry screen modes (host chrome, chosen from `ControlScheme`)
- **Grid mode** (controls include directional keys, joystick or touch): navigable keyboard, arrow keys move in 2D (wrap), activate types, long rows for letters, a bottom row `Shift`/`123`/`Space`/`⌫`/`Done`. Physical keyboard text goes straight into the draft.
- **Scan mode** (encoder-only, wheel, or two-button): two-level group scan. Level 1 cycles groups (`abc def ghi jkl mno pqrs tuv wxyz | ABC… | 0-9 | symbols | ⌫ | Done | Cancel`); activate enters the group; level 2 cycles that group's characters plus `‹ back`. Wheel rotation = next/previous (with sign), two-button = A next / B select, one-button: short press next, long press select. Expected cost ≈ 7 actions per character versus ≈ 15 for a flat scan. The draft with cursor is always visible above the picker; a `Done` group validates; `Cancel`/Back discards.
- Mode is derived, never configured per screen; `capabilities.keys` etc. remain available to authored content.

## 2. Settings persistence — `config.yaml`
File: `/sd/config.yaml` at SD root, OUTSIDE the package inventory (package files live under the package folder; admission must keep ignoring it — verify in packages.cpp/composition before first flash). Flat dotted-key YAML subset written by the firmware:
```yaml
# Smoothie Control settings — edited on the panel or by hand
display.brightness: 80
wifi.ssid: "MyNetwork"
wifi.password: "secret"
wifi.enabled: true
```
Registry (typed, default, range, apply): `display.brightness` 5..100 (backlight PWM), `display.timeout_s` 0..3600, `sound.enabled`, `wifi.enabled`, `wifi.ssid` (1..32), `wifi.password` (0..63), `network.hostname`, `live.enabled`. Unknown keys preserved on rewrite. Writes are atomic (temp file then rename) via the storage module, executed on the worker, never on the UI turn. SD absent/read-only → `settings.available=false` shown by UI, values kept in RAM and `wifi_station` NVS fallback remains source for boot-time Wi-Fi when SD is absent. config.yaml is the single source of truth when present; NVS mirrors the station record only to bootstrap.
Wi-Fi credentials in plain text on the SD are an explicit user-requested trade-off; document it.

## 3. Network service (firmware)
`Network` gains: status enum + snapshot (`state, ssid, ip, rssi, error`), `reconfigure(ssid, password)` (shutdown + start with bounded exponential backoff, no 3-retry cliff), `scan()` (non-blocking, results ≤16), periodic internet probe (DNS lookup + TCP connect to `connectivitycheck.gstatic.com:80` `GET /generate_204` expecting 204; every 30 s while connected, immediately after got-IP; on the transport worker, never the UI turn), and a bounded plain-HTTP GET helper (max 4 KiB body, 5 s timeout). Status changes are pushed as `HostRootChanged{network,…}` through the existing enqueue path. Applying `wifi.*` settings calls `reconfigure` (debounced 1.5 s so typing a password is not a reconnect storm: the setting is written only on commit anyway).

## 4. Live data demo
Chosen source: International Space Station position + crew count — `http://api.open-notify.org/iss-now.json` (plain HTTP, tiny JSON; no TLS or key) and `http://api.open-notify.org/astros.json`. Polled every 10 s while `network.internet == online` and `live.enabled`. `live` fields: `iss_lat`, `iss_lon` (numbers), `iss_time` (unix s), `people_in_space` (number), `craft_count`, `status`, `updated_ms`. Demo screen "Live: ISS" shows lat/lon, last update age, a small canvas map dot, and a "needs internet" state otherwise. The browser preview fetches the same API via simulated/mock data labelled PREVIEW-ONLY when offline.

## 5. Demo screens (demos/3d-printer, Settings group)
`settings.yaml` gets entries: Wi-Fi, Display, Live data. New screens: `wifi.yaml` (status card: state, SSID, IP, signal, internet badge; buttons Network name / Password / Scan / Enable toggle), `wifi-networks.yaml` (scan list → pick SSID writes `wifi.ssid`), `display-settings.yaml` (brightness number_input, timeout, sound toggle), `live-iss.yaml`. All built from existing primitives + `set_setting`.

## 6. Verification
Host tests: settings round trip + registry rejection, atomic write failure, `set_setting` parity (native vs TS fixtures), entry-screen state machine in both modes, network status machine on the fake netif, internet-probe parse. Target build via ni-build (`target --debug-usb`), monitored. Hardware over `/dev/ttyACM0` using `firmware/tools/debug_client.py` (`enable 1`, `input …`, `snapshot`/screenshots), persistence proven via maintenance + `storage sd host` read of config.yaml. Real "connected/internet" needs an AP and credentials; if none are available, those states are verified on host fakes + browser preview and marked so in the report. The report lives in `docs/wifi-setup/index.html` with screenshots under `docs/wifi-setup/shots/`.

## 7. Ownership (parallel lanes)
A core/contract (contracts/, native/core, packages/core) · B firmware settings+network (firmware/main, sc_platform storage/transport, host tests) · C entry screen (display/editor.cpp, renderer.hpp, browser equivalent in packages/browser-platform) · D demo screens + browser preview integration + ui-manual documentation. Lane A owns every edit to shared contract files; other lanes consume the spec above and add new files.
