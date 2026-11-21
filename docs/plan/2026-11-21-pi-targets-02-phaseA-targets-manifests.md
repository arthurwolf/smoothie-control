# Pi targets, phase A: vocabulary, target manifests, generated support table, boundary check

Part of `docs/plan/2026-11-21-pi-targets-00-index.md` (rules R1-R15 apply). No product code changes in this phase; it
adds data, two Python scripts, tests and documentation. It can run in parallel with phase B. Ownership: `targets/`,
`tools/targets/` (scripts and tests), `documentation/targets.md`, `documentation/support-matrix.md` (generated), plus
one line each in `README.md`, `CLAUDE.md`, `CHANGELOG.md`, `package.json`.

Layout created by this phase (all new; nothing moved):

```
targets/
  README.md                      two lines: what this folder is, link to documentation/targets.md
  capabilities.yaml              closed registry of capability keys (A3)
  platforms.yaml                 platform ids, composition root path, adapter directories (A4)
  boundaries.yaml                scopes and forbidden patterns for the boundary check (A7)
  boundary-baseline.json         violations that exist today; may only shrink (A7)
  schema/target.schema.json      JSON Schema, additionalProperties false everywhere (A2)
  <target-id>.yaml               one manifest per target (A5)
tools/targets/
  targets.py                     subcommands validate | list | matrix | support-table | check | boundaries
  test_targets.py                unit tests (python3 -B -m unittest)
documentation/
  targets.md                     public: vocabulary, how to add a target
  support-matrix.md              GENERATED from the manifests; header says so
```

`tools/` already exists with `tools/screen-compiler/` (another agent's untracked work): add `tools/targets/` beside it, do
not touch it (R9).

## A1: Tooling decision and skeleton

Depends on: none. Steps:
1. Check what is installed (local, read-only): `python3 -c "import yaml; print(yaml.__version__)"`;
   `python3 -c "import jsonschema; print(jsonschema.__version__)"`; `bun -e "console.log(typeof Bun.YAML)"`;
   `ls node_modules | rg -n '^(ajv|yaml|js-yaml)$'`.
2. Decision rule (record in findings): if both `yaml` and `jsonschema` import under `python3`, write `targets.py` in
   Python with them. Otherwise if `Bun.YAML` and `ajv` are available, write `targets.ts` and run it with `bun` (adjust file
   names in this phase). Otherwise write manifests as JSON (`<id>.json`) and implement the small structural validator by
   hand (the schema is flat; the validator checks required keys, enum membership, unknown keys, string patterns, and
   value types). Do not add a dependency to the repository for this. The rest of this file says "YAML" and
   "`targets.py`"; substitute the chosen format.
3. Create the folders and `targets/README.md`.

Verify: `ls targets tools/targets`; `python3 -B -c "import sys; print(sys.version)"`. Done when the decision is recorded and
the skeleton exists.

## A2: Manifest schema

Files: create `targets/schema/target.schema.json` (JSON Schema 2020-12). Fields (all required unless marked optional;
`additionalProperties: false` at every object level):

- `schema`: integer, const 1.
- `id`: string, pattern `^[a-z][a-z0-9]*(-[a-z0-9]+)*$`, equals the file name stem.
- `title`: string, 1-80 chars.
- `platform`: enum `esp32-idf`, `web`, `native`.
- `device`: object: `id` (kebab string), `family` (string), `drivers` (array of strings from the `drivers` list in
  `platforms.yaml`; may be empty for `web`), optional `notes` (string).
  NO size/shape/resolution/density/viewport key may exist anywhere in the manifest: the object has no such property and
  `additionalProperties: false` rejects them; A6 tests assert a manifest with `display: 720x1280` or `viewport` fails.
- `distribution`: object: `kind` enum `esp32-image`, `web-bundle`, `electron-app`, `pi-image`, `dev-binary`;
  `artifacts` array of strings (file names or glob-free descriptions, no absolute paths).
- `capabilities`: object whose keys must all be keys of `targets/capabilities.yaml` and whose values are enum `yes`,
  `no`, `partial`; every registry key must be present (explicit `no` beats absence).
- `build`: object: `route` enum `ni-build-host`, `ni-build-wasm`, `ni-build-idf`, `ni-build-aarch64`, `bun`, `electron-builder`,
  `image-gen`; `command` string (the documented command, may contain `$OUT`); `notes` optional.
- `qualification`: object with keys `build`, `host_tests`, `emulator`, `hardware`, each an object `{status, evidence}`
  where `status` is enum `unverified`, `pass`, `fail`, `not-applicable`, and `evidence` is a string (a receipt id and
  date, or a doc path) required when status is `pass` or `fail`, forbidden otherwise.
- `supersedes`/`notes`: optional strings.

Verify: `python3 -B -c "import json; json.load(open('targets/schema/target.schema.json'))"` (valid JSON). Done when
A6's tests (written next) load it successfully.

## A3: Capability registry (closed set)

Depends on: V6 (findings table of existing keys). Files: create `targets/capabilities.yaml`:

```yaml
schema: 1
capabilities:
  - key: display.output        # a panel the engine paints to
    meaning: ...
    maps_to: runtime            # runtime = RuntimeConfig.capabilities key "display"
  - key: input.touch           # maps_to: runtime ("touch")
  - key: input.buttons         # maps_to: runtime ("input_back" is the back button; document the difference)
  - key: input.encoder
  - key: input.joystick
  - key: input.keyboard
  - key: input.gamepad
  - key: audio.output          # runtime ("audio")
  - key: storage.writable      # runtime ("storage")
  - key: storage.removable
  - key: storage.mtp
  - key: transport.serial.usb
  - key: transport.serial.uart
  - key: transport.http
  - key: transport.websocket
  - key: plugins.wasm          # plugin host present (WAMR or browser Wasm)
  - key: update.firmware
  - key: update.content
  - key: session.exit_to_desktop
  - key: debug.console
```

This list is a draft; V6 finalizes it: every key that the code already uses for a host fact is mapped (`maps_to`:
`runtime`, `plugin-policy`, `machine`, `browser-inventory`, or `none`). Each entry has `key`, `meaning` (one line) and
`maps_to` plus the exact existing key name. Keys describe STATIC support. Runtime detection (is the SD present now?) stays
in code. This plan does not introduce a runtime capability contract (DEC-11).

Verify: the file parses; every key is unique and matches `^[a-z]+(\.[a-z0-9]+)+$`. Done when A6's `validate` passes it.

## A4: Platform map

Files: create `targets/platforms.yaml`:

```yaml
schema: 1
platforms:
  esp32-idf:
    composition_root: firmware/main/app_main.cpp
    adapter_dirs: [firmware/components/sc_platform]
    drivers: [st77916, sh8601, axs15231b, rgb-parallel, cst816, cst9217, gt911, ft6336, nvs, sdmmc, uart, tinyusb]
  web:
    composition_root: packages/browser-platform/src/composition/create_browser_application.ts
    adapter_dirs: [packages/browser-platform, web]
    drivers: [dom, canvas, web-serial, fetch, websocket, indexeddb, webaudio]
  native:
    composition_root: native/linux/main.cpp          # created in phase C; check skips a missing file until C0 is done
    adapter_dirs: [native/linux]
    drivers: [drm-kms, sdl, headless, evdev, posix-serial, gpio-uart, tcp, alsa, posix-files, file-settings]
```

`drivers` is the closed set a manifest's `device.drivers` may use (copy exact names of panel/touch kinds from
`PanelKind` and `TouchKind` in `firmware/components/sc_platform/include/sc_platform/board.hpp`). Done when `validate` passes.

## A5: Manifests for the existing targets and the new ones

Depends on: A2-A4; board data from `firmware/components/sc_platform/board/profiles.cpp`, `firmware/tools/remote_validate.py
--help` (confirmed profile ids), `docs/emulator-guide.md`, `documentation/engine.md`, `desktop/README.md`.

Create one manifest per target. Ids and facts:

| id | platform | device.id / drivers | distribution | build.route and command (copy from the cited doc, do not invent) |
|---|---|---|---|---|
| `esp32s3-waveshare-185` | esp32-idf | board profile `waveshare-original-touch-185` (read `PanelKind`/`TouchKind` for it) | esp32-image | `ni-build-idf`: `python3 firmware/tools/remote_validate.py target --confirmed-board-profile waveshare-original-touch-185 --task-dir $OUT` |
| `esp32s3-crowpanel-50` | esp32-idf | `elecrow-crowpanel-advance-50` (rgb-parallel) | esp32-image | same pattern |
| `esp32s3-waveshare-349-bar` | esp32-idf | `waveshare-349-bar` (axs15231b) | esp32-image | same pattern |
| `esp32s3-waveshare-241-amoled` | esp32-idf | `waveshare-241-amoled` | esp32-image | same pattern |
| `esp32s3-qemu` | esp32-idf | emulated board (`CONFIG_SC_BOARD_EMULATED`) | esp32-image | `remote_validate.py emulate ...` (see `docs/emulator-guide.md`) |
| `web-browser` | web | none | web-bundle | `bun`: `bun run web:build` (note: `documentation` says builds go through the remote route; copy the wording used by `README.md`) |
| `electron-linux` | web | none | electron-app | `electron-builder`: `bun run desktop:dist` (`desktop/README.md`) |
| `native-linux-dev` | native | `headless, sdl, evdev, posix-serial, tcp, posix-files, file-settings` | dev-binary | `ni-build-host` (command filled in by C0) |
| `pi4` | native | `raspberry-pi-4`: `drm-kms, evdev, posix-serial, gpio-uart, tcp, alsa, posix-files, file-settings` | pi-image | `image-gen` (command filled in by F1) |
| `pi5` | native | `raspberry-pi-5`: same drivers | pi-image | same |

ESP32-C6 has no manifest (R8). Pi Zero 2 W has no manifest until it is tested (DEC-10). The Pi display models are NOT targets
and NOT in manifests (displays are discovered at run time); their `config.txt` lines live in the image recipe (F4).

`capabilities`: fill every registry key per target from the code, not from memory (for example `input.encoder` is `yes` for
the bar board only if `profiles.cpp` configures an encoder; `storage.removable` is `yes` where an SD slot is used;
`plugins.wasm` is `yes` for esp32 builds that include `sc_plugins`: check the Kconfig/`CMakeLists`; `transport.websocket` for
`esp32-idf` is `yes` because `transport.hpp` uses `esp_websocket_client`). For targets that do not exist yet (`native-linux-dev`,
`pi4`, `pi5`) set a capability `yes` only if the plan commits to it (this plan's phases C-G) and mark the whole `qualification`
block `unverified`.

`qualification`: all four statuses `unverified` unless a doc cites a receipt or physical result; then copy the receipt
id and doc path into `evidence` (examples that exist: `CLAUDE.md` records Python host-client and SDK receipts; the
compiled-screens plan log records receipts). When in doubt, `unverified`.

Verify: `python3 -B tools/targets/targets.py validate` (after A6) prints one `{"type":"ok","id":...}` line per
manifest and a summary line with `errors: 0`. Done when all ten manifests pass and each cites its source in `notes`.

## A6: Generator and its tests

Files: create `tools/targets/targets.py`, `tools/targets/test_targets.py`. Command line (defined flags, JSONL on stdout, R7):

```
targets.py validate [--root DIR]            validate schema + registry + cross rules; exit 1 on any error
targets.py list [--root DIR]                {"type":"target","id","platform","device","distribution"} per manifest, then a summary line
targets.py matrix [--root DIR]              {"type":"build","id","route","command"} per manifest
targets.py support-table [--root DIR] [--write]   markdown on stdout, or write documentation/support-matrix.md
targets.py check [--root DIR]               exit 1 when documentation/support-matrix.md is stale or validate fails
targets.py boundaries [--root DIR] [--update-baseline]   see A7
```

Cross rules (each an `{"type":"error","code":...}` line): file stem equals `id`; unique ids; `device.drivers` subset of the
platform's drivers; every registry capability present; no unknown capability; qualification evidence rules; composition
root of the platform exists (skipped with a `warning` for `native` until `native/linux/main.cpp` exists).

`support-table` output (deterministic, sorted by platform then id, no timestamps): a header line `<!-- Generated by
tools/targets/targets.py support-table; do not edit. -->`, a table `target x capability` with `yes`/`no`/`partial`, and a
second table `target x qualification` (`build`, `host_tests`, `emulator`, `hardware`) showing the status words.

Tests in `test_targets.py` (use `unittest`, temp directories built in the test, never the real tree except in one
integration test): (1) every real manifest validates; (2) a manifest with an extra key `viewport`, `display`, `width`,
`height`, `resolution`, `shape` fails with `unknown_key`; (3) missing capability fails; (4) unknown capability fails;
(5) `pass` without evidence fails; (6) `support-table` output is byte-identical across two runs and across key-order shuffles
of the input; (7) `check` fails after one manifest capability is flipped and passes after `--write`; (8) the schema
file is valid JSON and each real manifest's keys are subset of it.

Verify: `python3 -B -m unittest tools.targets.test_targets -v` exits 0 with all cases listed (expected: 8+ tests OK);
`python3 -B tools/targets/targets.py check` exits 0. Done when both pass and `documentation/support-matrix.md` exists.

## A7: Boundary check

Depends on: A6 skeleton. Files: `targets/boundaries.yaml`, `targets/boundary-baseline.json`, subcommand `boundaries`.

`boundaries.yaml`:

```yaml
schema: 1
portable_scopes:                   # code that must not know a platform
  - native/core
  - native/machine
  - native/plugins
  - firmware/components/sc_machine
  - firmware/components/sc_plugins
  - firmware/components/sc_core
  - contracts/native
forbidden_includes:                # regexes applied to #include lines
  - '^(esp_|freertos/|driver/|nvs|soc/|hal/|sdkconfig\.h|lvgl|lv_|emscripten|linux/|windows\.h)'
forbidden_tokens:                  # regexes applied to code outside comments
  - '\bCONFIG_[A-Z0-9_]+\b'
  - '\bESP_PLATFORM\b'
  - '\b__EMSCRIPTEN__\b'
  - '\b__linux__\b'
  - '\b_WIN32\b'
  - '\b__APPLE__\b'
  - '\bESP_LOG[A-Z]\b'
allow:                             # per-file exceptions with a reason; keep this list short
  - {path: native/plugins, include: '^wasm_', reason: 'WAMR public headers'}
```

Behaviour: scan every `*.{hpp,h,cpp,c,cc}` under the scopes, strip `//` and `/* */` comments before token checks, report
`{"type":"violation","file","line","rule","text"}` per hit. Exit 1 when a violation is neither allowed nor in
`boundary-baseline.json`, or when a baseline entry no longer matches (the baseline must shrink: remove it with
`--update-baseline`, which refuses to ADD entries unless `--allow-additions` is also given and prints a warning).

Steps: write the code; run `targets.py boundaries` on the current tree; review every hit (expect hits in
`native/core` size/limit macros, `sc_plugins`, `sc_machine` tests; some are legitimate allow-list candidates, some are
baseline). Put real fixes out of scope (R: no unrelated cleanup): record each existing hit in the baseline with the date.
Add the stricter rule note: new code in these scopes gets no baseline entries.

Tests (add to `test_targets.py`): synthetic tree with one forbidden include and one `CONFIG_` use is reported; the same
inside a comment is not; an allowed entry is not; the baseline suppresses an existing hit and flags a stale entry; the real
tree run exits 0 after the baseline is written.

Verify: `python3 -B tools/targets/targets.py boundaries` exits 0 and prints `{"type":"summary","violations":0,"baselined":N,...}`.
Done when the baseline is committed-ready and the tests pass.

## A8: Documentation, pointers, scripts

Files: create `documentation/targets.md`; modify `README.md` (one line linking it, per the README guide), `CLAUDE.md`
(append a section "Targets" of at most six lines: vocabulary pointer, the viewport-key wording, "add a manifest and run
`bun run targets:check`"; read `CLAUDE.md` right before editing, it has other agents' uncommitted changes), `package.json`
(add `"targets:check": "python3 tools/targets/targets.py check && python3 tools/targets/targets.py boundaries"`),
`CHANGELOG.md` (`[Unreleased]` Added: target manifests, generated support matrix, boundary check).

`documentation/targets.md` content (public, no internal paths to `docs/`): the four words (platform, device,
distribution, target) and "viewport key", why the viewport is not in a manifest (every platform reads it from the display),
the table of current targets (link to `support-matrix.md`), how to add a target in six steps (manifest, drivers/capabilities,
composition root, build route, tests, qualification evidence), the dependency rule (core never includes platform headers),
and where the boundary check runs.

Verify: `bun run targets:check` exits 0; `rg -n "targets" README.md CLAUDE.md package.json CHANGELOG.md` shows the edits.
Done when `README.md` renders the link and the changelog entry exists.

## A9: Final verification for phase A

Run: `python3 -B -m unittest tools.targets.test_targets -v`; `bun run targets:check`; `python3 -B tools/targets/targets.py list`
(expect 10 targets plus a summary line); manually break one manifest (add `viewport: 1x1`), confirm `validate` fails with
`unknown_key`, restore it. Record the outputs (trimmed) in the findings file and update the index status log with level L0.
Done when the log line exists. Phase A makes no claim beyond L0.
