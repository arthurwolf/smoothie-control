# Compiled Screens, Plain Content Folders and MTP Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking. Work the earliest unchecked task; exactly one task in progress; check a task off only after its verification step passed.

Created 2026-11-20. Status: not started.

**Goal:** Screens stay hand-editable YAML on the SD card, but the device normally loads a precompiled binary "screen pack" instead of parsing YAML; packs are produced by PC/browser tools or, on a cache miss, by a screen compiler that runs on the device as a Wasm module. The revision store is removed entirely: content is plain folders.

**Architecture:** Every YAML source under `data/screens/src/` has a derived, disposable pack under `data/screens/compiled/<target>/`. The pack header records the source's size, FAT modification time and SHA-256 (plus the same for every file it depends on). On the device, a RAM "checked set" remembers which files were verified since the last mount; every firmware write goes through one storage API (`ContentFiles`) that invalidates the set; checks use `stat` first and read/hash the YAML only when the stamp differs; an idle background checker re-hashes everything slowly to catch the rare same-stamp edit. MTP replaces USB mass storage on the three boards that control USB, so PC edits also go through `ContentFiles`.

**Tech Stack:** C++17 native core (`native/core`, symlinked as `firmware/components/sc_core`), ESP-IDF firmware (`firmware/`), WAMR 2.4.4 classic interpreter (`firmware/components/wamr`, adapter `native/plugins`), Emscripten 7.0.0 (`native/wasm/build.sh`) for the browser/PC compiler build, clang `wasm32` + wasi-sdk sysroot for the device compiler module, TinyUSB (`espressif/tinyusb`) MTP class, TypeScript/Bun (`packages/*`, `web/`), Python tools (`firmware/tools`, generators).

**Spec:** this document's "Decisions" and "Target design" sections are the spec. They come from the design conversation of 2026-11-20 (user decisions quoted below). Related, partly superseded documents: `docs/plan/2026-11-16-persistent-screen-cache-wiring.md` (superseded by Phase 4), `docs/plan/2026-11-12-sd-screen-cache-design.md` (superseded), `docs/plan/2026-11-12-sd-provisioning-design*.md` and `docs/plan/2026-11-14-sd-import-stack.md` (superseded by Phase 1), `docs/plan/2026-11-20-single-cpp-engine-wasm.md` (shares the Emscripten route; coordinate), `docs/per-size-screen-files-plan.md` (compatible; see Phase 3 notes).

---

## Table of contents

1. Decisions (user-made and recorded assumptions)
2. Facts about the current code (with file:line)
3. Target design (the spec)
   - 3.1 SD layout
   - 3.2 Interfaces, selection and the embedded demo
   - 3.3 `ContentFiles`: the single storage API and the write hook
   - 3.4 Pack format SCPK v1
   - 3.5 The checked set
   - 3.6 Opening a screen: the decision ladder
   - 3.7 The background checker
   - 3.8 The compile service and the compiler module
   - 3.9 Who compiles where (PC, browser, device)
   - 3.10 MTP
   - 3.11 Edits on the device and the future LLM edit
   - 3.12 What is deleted
4. Global Constraints
5. Review Focus
6. Phases and tasks
   - Phase 0: Baseline measurements
   - Phase 1: Remove the revision store (plain folders)
   - Phase 2: Component registry compiled at build time
   - Phase 3: Pack format and compiler library
   - Phase 4: Device loads packs (checked set, ladder, background checker, compile-on-miss with the native compiler)
   - Phase 5: PC and browser compile
   - Phase 6: The compiler as a Wasm module on the device; firmware drops the native compiler
   - Phase 7: MTP replaces USB mass storage
   - Phase 8: Cleanup, measurement, documentation
   - Phase 9 (gated, optional): binding bytecode and zero-copy packs
7. Definition of done
8. Risks and fallbacks
9. Progress log

---

## 1. Decisions

### 1.1 Made by the user (2026-11-20)

| # | Decision | User's words (abridged) |
|---|---|---|
| U1 | YAML stays the source of truth on the SD card; users can hand-edit it; a future feature lets an LLM edit a screen live. Compiled output is derived. | "I need users to still be able to edit yaml files on the sd card directly ... so I need yaml screen files" |
| U2 | Option A: tools we control write YAML + compiled pack; the device compiles only when they do not match. | "ok I like A" |
| U3 | The on-device compiler is a Wasm module (not in firmware flash). | "and I like the compiler as a wasm module" |
| U4 | Do not checksum on every read: verify once after boot/mount, then remember "already checked" in a very RAM-efficient structure. | "after that, we should find a very ram-efficient way to remember which file we have already checked" |
| U5 | A hook in the file-writing code removes an edited file from the checked set. | "if a yaml file is edited by anything, it's removed from that cache" |
| U6 | Layout `data/screens/src/` for YAML and `data/screens/compiled/` for compiled output. | "screen yaml are under data/screens/src/ and compiled screens are under data/screens/compiled/" |
| U7 | Avoid reading/hashing when possible: use the filesystem's modification time. Edge cases such as `rsync -t` / `cp -p` (timestamp-preserving copies) are ignored for now. | "we can ignore edge cases like rsync and cp -p for now" |
| U8 | Background checks (idle-time slow re-verification) must be implemented. | "your background checks are a great idea and definitely should be implemented" |
| U9 | Screens under `src/` no longer carry hashes in the manifest. | "for sure your idea of having screens under src/ no longer carry hashes in the manifest is fine" |
| U10 | Remove the revision store completely: just YAML/compiled files in folders; several interfaces remain switchable. | "I hate the revisions stuff ... completely nuke/remove it ... just yaml/compiled files in folders" |
| U11 | USB mass storage (MSC) is abandoned; MTP is implemented instead on the three boards with native USB control. CrowPanel has no USB control and gets neither. | "for those, we'll be giving up on MSC, and implementing MTP instead" |

### 1.2 Assumptions recorded by the planner (change only with the user)

| # | Assumption | Why |
|---|---|---|
| A1 | ESP32-C6 is not touched or verified (project rule 2026-11-07). Its files are not deleted. If a shared change breaks the C6 build, that is acceptable and noted, not fixed. | Project CLAUDE.md "ESP32-C6: no longer supported". |
| A2 | Compiled packs are per *target viewport*, stored at `data/screens/compiled/<target>/<interface>/...`, where `<target>` is `round-<d>` or `rect-<w>x<h>` derived from the board profile's viewport. | A pack is pruned for one viewport; one SD card may move between boards. |
| A3 | Screens, themes and shared library YAML get packs. `package.yaml`, `interface.yaml` and `config.yaml` stay YAML read on the device by the small restricted YAML reader (`native/core/src/content.cpp` `Reader`), which therefore stays in firmware; only screen/theme decoding, component expansion, template folding and the component registry leave the firmware (Phase 6). | These metadata files are tiny and read rarely; compiling them would add a compile step just to list interfaces. Note for the user: "no YAML parser on the device" is therefore not a goal; "no screen compiler on the device" is. |
| A4 | The active interface is stored only in NVS key `interface` as `v2:<root>:<folder>` (`root` = `sd`, `flash` or `builtin`). Old `v1:` values are treated as unset. SD `selection.0/1` records are no longer read or written (left on cards untouched). | Removes the SD selection records with the revision store; NVS writes are atomic. |
| A5 | The embedded flash demo becomes a set of precompiled packs embedded in firmware (read-only root `builtin`); the device no longer needs its YAML. | It must work with no SD card and no compiler. |
| A6 | The internal `interface` flash FAT partition (`/flash`, 4,063,232 bytes, never to be reformatted) stays as a second content root with the identical layout `/flash/data/screens/{src,compiled}`. Existing data on it is left in place; an old-layout folder there is simply not listed. | Project CLAUDE.md forbids reformatting it; the folder model makes it trivial to keep. |
| A7 | On-device and LLM edits keep a one-level backup `<file>.yaml.bak` written before replacement. No other history. | Cheap undo after removing revisions; one file per edited screen. |
| A8 | The core contract field `package_revision` (and `base_revision`, `previous_revision`) is renamed to `interface_id` (string `"<root>:<folder>"`), both cores and TypeScript contracts. | The concept disappears; the string still identifies whose files a read belongs to. |
| A9 | The browser IndexedDB revision store (Dexie tables `revisions`, `files`, `activations`, `packages`) is replaced by a plain file map keyed by `(interface_id, path)`; schema version bump with a migration that drops the old tables. | U10 applies to the whole product, and the browser shares the contract. |
| A10 | Serial and HTTP content import (`sd-import`, `PackageDownloader`) become plain folder uploads: files are written into `data/screens/src/.incoming-<name>/` and the folder is renamed into place when complete; an existing folder of the same name is first renamed to `.trash-<name>-<n>` and deleted by the background checker. Font upload (`font-begin`/`font-chunk`) is kept. | Keeps "install a whole interface" atomic enough without revision machinery. |
| A11 | Plugin `.wasm` integrity stays anchored on `trusted_plugins["pkg/plugin"] = sha256` in host configuration (`firmware/components/sc_platform/system/configuration.cpp:122-136`); the device hashes the module at load. The manifest `files` inventory no longer exists. | Trust is a security property independent of revisions. |
| A12 | The FAT "archive" attribute is not used (behaviour on Linux/macOS unverified, and U7 accepts the edge cases). | Avoid unverified signals. |
| A13 | Bindings/expressions stay strings in the pack in v1 (parsed by the existing `BindingCache` at runtime). Compiling them to bytecode is Phase 9, gated by measurement. Same for zero-copy pack views. | Keeps v1 scope bounded; measure first. |
| A14 | The existing HMAC-sealed screen cache (`screen_cache_*`) and the SCD compiled tier in `DefinitionCache` are deleted, replaced by `compiled/`. | Packs written by PCs cannot carry the device key; structural validation replaces sealing (anyone who can write a pack can already write the YAML). |
| A15 | Git: this plan runs in a linked worktree on a non-main branch created at execution time when the user requests it, or uncommitted in the main checkout. "Commit" steps apply only where committing is authorized (see `~/.claude/CLAUDE.md`, Git Branch A/B). |

---

## 2. Facts about the current code (verified 2026-11-20)

Paths relative to the repository root. The tree is dirty with other agents' edits; re-read every file immediately before editing it.

### 2.1 Screen loading today
- `firmware/main/composition.cpp:1241-1285`: a `ReadContent` effect looks up the path in the pinned manifest (`manifests_`), tries the prefetch cache (`serve_prefetched_read`, `firmware/main/content_background.cpp:159`), else submits to the storage worker, which calls `RevisionStore::inspect` (`firmware/components/sc_platform/storage/revisions.cpp:425`) and compares size and sha256 with the manifest (`composition.cpp:1275`), then enqueues `ContentLoaded`.
- `native/core/src/runtime.cpp:256`: `ContentLoaded` → `detail::load_screen(...)` (`native/core/src/definition_cache.hpp:111`) → `decode_with_compiled_tier` (`definition_cache.cpp:166`) → `decode_screen_bytes` (`content_decode.cpp:176`): streaming path `yaml_stream()` (`content.cpp:107`) → `stream_screen()` (`content_decode.cpp:175`) → `screen_impl` (`:158`); fallback `read_yaml_document()` + `screen_from_document`.
- YAML parser: hand-written restricted reader, `class Reader`/`class YamlStream` in `native/core/src/content.cpp:44,93` (TypeScript twin `packages/core/src/content/yaml_reader.ts:62`).
- Output types: `ScreenDefinition`, `ScreenVariant`, `NodeDefinition` (`contracts/native/include/smoothie_control/contracts.hpp:159-164`). Component expansion during decode: `ExpansionState` (`content_decode.cpp:159`), `Expander::build_node`/`template_node` (`native/core/src/components.cpp:364,447`); `{{...}}` folding in `native/core/src/template.cpp` (`scan_placeholders`:19, `fold_expression`:265).
- Variants: selected at layout time by `select_screen_variant`/`variant_fits` (`native/core/src/layout.cpp:240-250`, `when` re-parsed via `parse_binding` at `:246`); decode-time pruning `content_decode.cpp:166` enabled on firmware by `runtime_config.prune_unreachable_variants = true` (`composition.cpp:697`).
- Theme: `decode_theme` (`theme.cpp:35`), `resolve_theme` (`theme.cpp:38`), memoized (4 entries) in `runtime.cpp:56-63`; tokens applied at layout (`layout.cpp:93,146-148`).
- Bindings: strings in `NodeDefinition::bindings`; `parse_binding` (`native/core/src/bindings.cpp:42`), evaluator `:61+`, memo `BindingCache` (`native/core/src/internal.hpp:113`).

### 2.2 Component registry
- `contracts/native/include/smoothie_control/component_registry.inc`: 899,484 bytes, 151 raw-string JSON chunks, `kTotalBytes = 871530`, sorted index + `find_component_json`. Included by `native/core/src/generated_registry.cpp` (in `SC_CORE_SOURCES`, `native/core/CMakeLists.txt:1`). Firmware: `runtime_config.registry = &generated_component_registry()` (`composition.cpp:651`).
- Generated by `contracts/components/build.ts` → `lib/pipeline.ts:21-22` → `lib/emit_native.ts` (`bun run components:build`, check with `components:check`). Canonical source `contracts/components/registry.json` (2,498,737 bytes). TS twin `packages/contracts/src/component_registry.ts`.
- Parsed per kind with `parse_json_text` (`native/core/src/json_text.cpp:48`) in `find_def` (`components.cpp:67-76`), memoized only per `ExpansionState`, i.e. re-parsed on every screen decode. Other decode call sites: `composition.cpp:2347`, `firmware/components/sc_platform/storage/interface_catalogue.cpp:177`.

### 2.3 Existing caches and prefetch (to be replaced)
- SCD v1 (`native/core/src/compiled_document.{hpp,cpp}`): serialized pre-expansion `JsonValue` tree; envelope `SCP\x01`; `DefinitionCache` RAM tiers (decoded + compiled bytes).
- HMAC SD cache: `firmware/components/sc_platform/storage/screen_cache_{auth,files,identity}.cpp`, headers `screen_cache_{pipeline,delivery,content}.hpp`; storage hooks `RevisionStore::read_screen_cache`/`write_screen_cache` (`revisions.cpp:793,800`). **Not wired** in `firmware/main`.
- Prefetch and budgets: `content_prefetcher.hpp` (315 lines), `content_bytes_cache.hpp`, `background_content_work.hpp` (422), `deferred_package_validation.hpp` (267), `content_decode_budget.hpp`; glue `firmware/main/content_background.cpp` (293). Kconfig `firmware/Kconfig.projbuild:313-353` (`SC_PREFETCH_CACHE_BYTES` 524288, `SC_DEFINITION_CACHE_ENTRIES` 6, `SC_DEFINITION_CACHE_SOURCE_BYTES` 1 MiB, `SC_DEFINITION_CACHE_COMPILED_BYTES` 512 KiB, `SC_PREFETCH_DECODE_MAX_BYTES` 131072; smaller on CrowPanel/AMOLED/bar).
- Main task stack `CONFIG_ESP_MAIN_TASK_STACK_SIZE`: 98304 (`firmware/sdkconfig.defaults:15`), 69632 (`sdkconfig.crowpanel-advance-50.defaults:48`). The scheduler is the main task and decodes screens. Storage worker `sc_storage` stack `SC_STACK(32768,16384)` (`composition.cpp:418-431`).

### 2.4 Wasm engine
- WAMR 2.4.4 classic interpreter only (`firmware/components/wamr/CMakeLists.txt:20-32`; `LIBC_WASI=0`, `AOT=0`, `FAST_INTERP=0`), source from `WAMR_ROOT`, never downloaded. Adapter `native/plugins/src/{wamr_engine,wamr_imports,module_inspector,abi_codec}.cpp`; config assertions `native/plugins/src/wamr_internal.hpp:4-9`.
- Arena: 512 KiB PSRAM `heap_caps_malloc(512*1024, kBulkCaps)` (`composition.cpp:795-800`), `Alloc_With_Pool`; guest worker `sc_guest` stack `SC_STACK(8192,4096)` (`composition.cpp:442`).
- Limits `PluginLimits` (`contracts.hpp:177`): module 512 KiB, 32 pages, 32 KiB stack; hard caps in `native/plugins/src/abi_codec.cpp:72`.
- Admission (`module_inspector.cpp`): imports only from `smoothie_control_v1` (`host_request`, `host_read_event`, `host_log`, `host_now_ms`), no WASI, no start section, single unshared memory with max, no SIMD/threads/GC/EH/tail calls; only trusted modules run (`service.cpp:52`, `wamr_engine.cpp load()`).
- Guest SDK: clang `wasm32-unknown-unknown`, `-nostdlib` (`sdk/c/CMakeLists.txt:8`).
- Engine exists only on boards with PSRAM (`composition.cpp:795,810`).

### 2.5 SD writes today (all must move behind `ContentFiles`)
`RevisionStore` internals (`durable_file` `revisions.cpp:59-67`, `begin_stage` 629-652, `write_chunk` 653-694, `seal` 695-702, `record_import` 703-749, `publication` 913-951, `write_root_file` 858-877, `write_screen_cache` 800-817); `with_writable_sd` callers `SdFontFileStore` (`storage/sd_font_files.cpp:30,88,113,120,151`) and `SdShell` (`include/sc_platform/sd_shell.hpp:128-240`: put/cp/mkdir/rm/rmdir/mv/settime; reached from debug console `composition.cpp:581` and web console `POST /api/cmd` `system/web_console.cpp:221`); `sd_firmware.cpp:57` (reads SD, writes OTA flash: no SD write); `update/content.cpp` (`ContentImport`); `storage/screen_edit.cpp`; `composition.cpp:1964` (`publication`); `main/host_services.cpp:251` (`config.yaml`). USB MSC writes raw sectors (`usb_storage.cpp:118-138`). Settings/gestures/favorites are NVS (not SD).

### 2.6 USB and FAT
- Composite CDC + 2 MSC LUNs (`system/usb_device.cpp:215-258`, `CONFIG_SC_USB_COMPOSITE`), TinyUSB `espressif/tinyusb ==0.21.0~2` (`sc_platform/idf_component.yml:9`), `include/tusb_config.h`. Enabled by default on S3 (`sdkconfig.esp32s3.defaults:15`), disabled on CrowPanel, 2.41 AMOLED and 3.49 bar (`sdkconfig.<board>.defaults:7`). Only the round 1.85 uses it now.
- Handoff `usb_storage_claim_mode` (`usb_storage.cpp:100-115`) bumps `mount_generation_` (`:112`).
- TinyUSB upstream has an MTP device class (`src/class/mtp`, `CFG_TUD_MTP`, `tud_mtp_*`; changelog lists GetDeviceInfo, SendObjectInfo, SendObject, events). Whether `espressif/tinyusb 0.21.0~2` contains it is **unverified** (Task 7.1).
- FatFs: `CONFIG_FATFS_LFN_HEAP=y`, `CONFIG_FATFS_MAX_LFN=255`, UTF-8 (`sdkconfig.defaults:21-22,35`); no `f_stat`/`FILINFO` use; `st_mtime` used by `include/sc_platform/file_metadata.hpp:6-10`. Clock from SNTP (`transport/network_time.cpp:9`) or shell `settime`. SD mount `max_files=12`, AU 16384 (`revisions.cpp:269-273`).

### 2.7 Boards (`firmware/components/sc_platform/board/profiles.cpp`)
| Board id | Line | PSRAM | SD | USB | Ilium resource slug |
|---|---|---|---|---|---|
| `waveshare-original-touch-185` (round 360) | 8 | 8 MB | SPI | native USB, composite on | `round-screen-usb` |
| `elecrow-crowpanel-advance-50` (800x480) | 95 | 8 MB | SPI | CH340 UART only | `esp32-s3-5inch` |
| `waveshare-349-bar` | 142 | 8 MB | SDMMC 1-bit | Serial/JTAG (composite off) | `long-bar-esp32-s3` |
| `waveshare-241-amoled` | 184 | 8 MB | SPI | Serial/JTAG (composite off) | `2-41-inch` |
| `qemu-virtual-360` | 222 | 8 MB | emulated | none | (ni-vm QEMU) |
| `waveshare-c6-touch-amoled-216` | 68 | 0 | none | Serial/JTAG | not supported (A1) |

### 2.8 Revision store consumers (removal inventory)
See Phase 1 tasks; the complete list with line numbers is reproduced in Task 1.0's inventory file. Key facts: `RevisionStore` (`storage.hpp:27-99`) also owns mount/unmount/state, USB handoff, root files: it is shrunk and renamed, not deleted. The manifest also carries `entry_screen`, `theme`, `plugins` (needed by prefetcher, `preference_targets`, `file_record` `composition.cpp:2492`, audio, `package_theme` `composition.cpp:2262`, catalogue). The revision string is part of the core contract (`CoreStart`, `ReadContent`, `AssetReference`, `SoundRequest`, `RuntimeSnapshot`, `ScreenEdit`, `ScreenEditCommit`): native/core 109 hits in 16 files, native/wasm 9/2, packages/core 99/18, packages/contracts 10/2, contracts/spec 3/3.

---
## 3. Target design (the spec)

### 3.1 SD layout

```
/sd/
  config.yaml                                   device configuration (unchanged, YAML parsed on device)
  data/
    fonts/montserrat-<N>.bin                    unchanged
    system/
      screen-compiler-v<ABI>.wasm               the device compiler module (Phase 6)
      component-registry-v<ABI>.screg           binary component registry read by the compiler module
    screens/
      src/                                      SOURCE OF TRUTH, user-editable
        shared/                                 reserved name: shared libraries (was /sd/shared)
          device-v1/<geometry>/...
          gestures-v1/...
        <interface-folder>/                     one folder per interface (e.g. cnc, laser, 3d-printer)
          package.yaml                          metadata only: no `files:` list, no sha256 (U9)
          interface.yaml
          theme.yaml
          home.yaml
          sub/dir/screen.yaml
          *.png, *.wav, plugin.wasm ...         assets stay next to the YAML, never compiled
        .incoming-<name>/                       upload of interface <name> in progress (ignored by catalogue)
        .trash-<name>-<n>/                      replaced interface folder awaiting deletion
      compiled/                                 DISPOSABLE; deleting it entirely is always safe
        FORMAT                                  one line: "scpk <format> abi <abi> registry <sha256-hex>" (Task 3.1); mismatch => every pack stale
        <target>/                               e.g. round-360, rect-800x480, rect-640x172, rect-...  (A2)
          shared/device-v1/<geometry>/<file>.scpk
          <interface-folder>/home.scpk
          <interface-folder>/sub/dir/screen.scpk
```

Rules:
- Mapping is 1:1 and computed, never indexed: `src/<P>.yaml` ↔ `compiled/<target>/<P>.scpk` (`.yml` also accepted as source; pack name always `.scpk`).
- Navigation targets, theme references and library references inside YAML always name **source** paths (relative to the interface folder, or `shared/...`). The loader maps them. Nothing ever references `compiled/`.
- Names starting with `.` are ignored by the catalogue, the background checker's listing and MTP listings of `compiled/` (MTP still shows them under `src/` so users can clean up).
- `<target>` string grammar: `round-<diameter>` or `rect-<width>x<height>`, decimal, logical pixels after rotation, exactly as `BoardProfile` viewport; function `target_key(const Viewport&) -> std::string` in `native/core` (Task 3.1) is the single definition.
- `/flash` (interface partition, A6) uses the identical tree under `/flash/data/screens/`.

### 3.2 Interfaces, selection, embedded demo
- An interface is a folder `src/<folder>` containing `package.yaml` (fields kept: `schema_version`, `package_id`, `package_version`, `entry_screen`, `theme`, `plugins`; field `files` is **removed**; any `sha256`/`byte_length` keys are ignored with a one-time log warning, never an error) and `interface.yaml` (unchanged metadata: id, name, selector data).
- `interface_id` = `"<root>:<folder>"`, root ∈ {`sd`, `flash`, `builtin`}. Max 64 interfaces listed (existing cap). Folder name grammar: the existing `revision_name` rule (`revisions.cpp` `revision_name`: 1-64 of `[A-Za-z0-9_-]`).
- Catalogue = scan of `src/*/` in each root; an entry is valid when `package.yaml` decodes and `entry_screen` exists. Invalid entries are listed with their error (for the chooser), never selected automatically.
- Selection: NVS key `interface` = `v2:<interface_id>` (A4). Boot order: stored id if valid → first valid SD interface by folder name → first valid flash interface → `builtin:demo`.
- Switching: `InterfaceTrial` simplified: write NVS, load entry screen; if it fails to display within 10,000 ms, revert NVS to the previous id and show the chooser with the error.
- Embedded demo (A5): `firmware/tools/embed_demo.py` embeds the demo's packs for the firmware's own target (+ a tiny metadata record). Root `builtin` is read-only and immutable: its packs are trusted (verified at build) and never enter the checked set.

### 3.3 `ContentFiles`: the single storage API and the write hook

New header `firmware/components/sc_platform/include/sc_platform/content_files.hpp`, implementation `firmware/components/sc_platform/storage/content_files.cpp`. It absorbs the mount/volume half of `RevisionStore` (which is renamed `Volume`, see Task 1.3) and is the **only** code allowed to write under `/sd` or `/flash`.

```cpp
namespace smoothie_control::platform {
enum class ContentRoot : uint8_t { sd, flash, builtin };
struct ContentPath { ContentRoot root; std::string relative; };   // relative: no leading '/', no '..', validated by check_relative
struct FileStamp  { uint64_t size = 0; int64_t mtime = 0; };       // st_size, st_mtime (seconds) from stat()
enum class ChangeOrigin : uint8_t { editor, llm, mtp, shell, web, import, compiler, fonts, config, sweeper, unknown };
enum class ChangeKind   : uint8_t { written, removed, renamed_from, renamed_to, directory_created, directory_removed, volume_reset };
struct ChangeEvent { ContentPath path; ChangeKind kind; ChangeOrigin origin; uint64_t generation; };

class ContentWriteSession;           // streaming write to a temp file, published by commit()

class ContentFiles {
public:
    Status read(const ContentPath&, size_t limit, Bytes& out) const;
    Status read_range(const ContentPath&, uint64_t offset, size_t count, Bytes& out) const;
    Status stat(const ContentPath&, FileStamp& out) const;
    Status list(const ContentPath& directory, size_t max_entries, std::vector<DirectoryEntry>& out) const; // name, is_directory, FileStamp
    Status write_atomic(const ContentPath&, const Bytes&, ChangeOrigin);       // tmp + fsync + rename, then notify
    Result<ContentWriteSession> begin_write(const ContentPath&, uint64_t expected_bytes, ChangeOrigin);
    Status remove(const ContentPath&, ChangeOrigin);
    Status remove_tree(const ContentPath&, ChangeOrigin, Operation&);           // bounded, cancellable (trash cleanup)
    Status rename(const ContentPath& from, const ContentPath& to, ChangeOrigin);
    Status make_directories(const ContentPath&, ChangeOrigin);
    Status volume_serial(ContentRoot, uint32_t& out) const;                     // FAT volume serial (f_getlabel vsn)
    uint64_t generation(ContentRoot) const;                                       // bumps on every volume_reset
    ListenerId subscribe(std::function<void(const ChangeEvent&)>);               // called after the mutation, outside the lock
    void unsubscribe(ListenerId);
};
}
```

Hook semantics (U5):
- **Packs are removed before their source changes.** When a mutation targets a source file under `data/screens/src/` (write, remove, rename, either name of a rename, or a directory), `ContentFiles` first deletes the matching pack(s) `compiled/<every target dir present>/<P>.scpk` (for directories: the matching pack directories, bounded `remove_tree`) and `fsync`s the directory, and only then publishes the source change. A reset between the two steps therefore leaves either "old source + no pack" or "new source + no pack": never "new source + old pack". This closes the hole where the RAM checked set is lost on reset after a device-side write: device-written files can have a constant `st_mtime` (no RTC; FatFs uses 1980-01-01 when the clock is unset) so a same-size device edit would otherwise pass the stamp check. Pack-path helper: `std::vector<ContentPath> pack_paths_for(const ContentPath& source)` (lists target directories under `compiled/` once per mount, cached, refreshed on directory events under `compiled/`).
- Every successful mutation emits exactly one `ChangeEvent` per affected path **after** the data is durable (after `fsync` + `rename`), for both the final path and, for renames, both names; directory removals emit one `directory_removed` for the directory (listeners treat it as a prefix invalidation).
- Failed mutations emit nothing; a mutation that fails after partially changing the volume (e.g. rename succeeded, fsync of directory failed) emits the event anyway (conservative).
- `volume_reset` is emitted on mount, unmount, remount after I/O failure, and when `volume_serial` changes (card swap detection, §3.7). It bumps `generation(root)`.
- Listeners run on the calling thread after the internal mutex is released; they must be non-blocking (post work to their own queue). Listener registration is fixed at composition time (no re-entrancy).
- Temp names: `<dir>/.<name>.sc-tmp-<n>`; `begin_write` refuses if the target directory does not exist; `commit()` = `fsync` + `rename` over the target (fallback `unlink`+`rename` as in `write_root_file` today, `revisions.cpp:867-875`); `abort()` unlinks the temp. Orphaned `.sc-tmp-*` files older than the current mount are deleted by the background checker.
- Enforcement: tooling test `firmware/tests/tooling/check_sd_writes.py` fails if any file under `firmware/` other than `content_files.cpp`, `volume.cpp` (mount/format-free), `sd_firmware.cpp` (read only) and test fakes contains a write-capable call: `fopen(` with mode containing `w`/`a`/`+`, `open(` with `O_WRONLY|O_RDWR|O_CREAT`, `rename(`, `unlink(`, `remove(`, `mkdir(`, `rmdir(`, `f_write`, `f_unlink`, `f_rename`, `f_mkdir`, `f_chmod`, `ftruncate(`, `sdmmc_write_sectors`.

### 3.4 Pack format SCPK v1

All integers little-endian. Strings are UTF-8, referenced by index into the pack's string table. One pack = one source YAML compiled for one target.

```
Header (fixed part, 64 bytes)
  0   char[4]  magic "SCPK"
  4   u16      format_version = 1
  6   u16      header_bytes   (fixed + variable header, multiple of 4)
  8   u8       kind           1=screen 2=theme 5=library (3 and 4 reserved, unused: metadata stays YAML, A3)
  9   u8       stamp_origin   0=device (stamps are device view) 1=pc (stamps unknown to device; force hash on first check)
  10  u16      reserved = 0
  12  u32      compiler_abi   (constant kCompilerAbi in native/core/include/smoothie_control/screen_pack.hpp)
  16  u32      target_string  (string index)
  20  u32      source_path    (string index; path relative to src/, e.g. "cnc/home.yaml")
  24  u64      source_size
  32  i64      source_mtime   (seconds, as returned by the reader of the stamp)
  40  u32      dependency_count
  44  u32      link_count
  48  u32      body_offset
  52  u32      body_bytes
  56  u32      string_table_offset
  60  u32      string_count
Variable header
  u8[32]       registry_sha256 (SHA-256 of the binary component registry the compiler used, Task 2.1)
  u8[32]       compiler_sha256 (SHA-256 identity of the compiler build: the Wasm module digest, or for native/Emscripten builds the digest of the same compiler sources baked in at build time, `kCompilerSourceDigest`)
  u8[32]       source_sha256
  dependency[dependency_count]: { u32 path_string; u64 size; i64 mtime; u8[32] sha256 }   (theme, libraries, shared files used at compile time)
  u32 link[link_count]: string indices of navigation targets (source paths) for prefetch/priority
  u8[32]       body_sha256 (SHA-256 of body bytes; detects torn/truncated writes)
String table: string_count × { u32 byte_offset; u32 byte_length } then UTF-8 bytes (no NUL)
Body: kind-specific deterministic encoding (below)
```

Body for `kind=screen`: the fully expanded, validated `ScreenDefinition` after component expansion, template folding and variant pruning for the target viewport (the same pruning as `prune_unreachable_variants`, `content_decode.cpp:166`, with the target's fixed viewport). Encoding: a varint/tagged record stream reusing the primitives already in `native/core/src/compiled_document.cpp` (move them to `native/core/src/varint.hpp`), one record per `ScreenVariant`, `NodeDefinition` and field, every string as a string-table index. Field order is the declaration order in `contracts.hpp`; absent optional fields are omitted with a presence bitmask per record. Theme bodies encode `ThemeDefinition`; library bodies encode the decoded library definitions in the same record scheme.

Freshness rule: a pack is current only if `compiler_abi == kCompilerAbi` **and** `registry_sha256 == ` the registry digest the device currently uses (`kRegistrySha256`, generated at firmware build from the same `.screg` that ships in `data/system/`). `compiler_sha256` is informational (diagnostics, `storage status`), not a freshness condition: two compiler builds with the same ABI and registry must produce byte-identical bodies (tested in Tasks 5.1 and 6.1). A component definition change therefore changes `registry_sha256` and makes affected packs stale automatically; no one has to remember to bump the ABI.

Decoder rules (fail closed, never crash, never allocate beyond `Limits`): verify magic, version, `compiler_abi == kCompilerAbi`, all offsets/lengths within the file, `header_bytes` alignment, string indices `< string_count`, string bytes valid UTF-8, counts within `Limits` (`max_nodes`, `max_depth`, `max_document_bytes`, existing fields in `Limits`), `body_sha256` matches, every record tag known; any violation → `PackError{code, offset}` and the pack is treated as missing (recompile). Encoding is deterministic: the same input always yields byte-identical output (tested), so PC- and device-produced packs are interchangeable.

`compiled/FORMAT` holds `scpk <format_version> abi <kCompilerAbi> registry <registry sha256 hex>`. When it differs from the firmware's constant, the device treats every pack in that root as stale (it does not mass-delete; the background checker recompiles/rewrites the file last).

API (`native/core/include/smoothie_control/screen_pack.hpp`):
```cpp
inline constexpr uint16_t kPackFormatVersion = 1;
inline constexpr uint32_t kCompilerAbi = 1;          // bump on any change to body semantics
enum class PackKind : uint8_t { screen = 1, theme = 2, library = 5 };   // 3, 4 reserved
struct PackStamp { uint64_t size; int64_t mtime; std::array<uint8_t,32> sha256; };
struct PackDependency { std::string path; PackStamp stamp; };
struct PackHeader { PackKind kind; bool pc_stamps; std::array<uint8_t,32> registry_sha256, compiler_sha256; std::string target; std::string source_path; PackStamp source;
                    std::vector<PackDependency> dependencies; std::vector<std::string> links; };
struct PackError { std::string code; uint32_t offset; };
Result<PackHeader> read_pack_header(const uint8_t* data, size_t size, const Limits&);          // header only, cheap
Result<std::shared_ptr<const ScreenDefinition>> decode_screen_pack(const uint8_t*, size_t, const Limits&);
Result<ThemeDefinition> decode_theme_pack(const uint8_t*, size_t, const Limits&);
Bytes encode_pack(const PackHeader&, const ScreenDefinition&);                                  // + overloads per kind
Bytes restamp_pack(const Bytes& pack, const PackStamp& source, const std::vector<PackDependency>& deps); // header rewrite only
std::string target_key(const Viewport&);
```

### 3.5 The checked set (U4)

Class `CheckedSet` in `firmware/components/sc_platform/include/sc_platform/checked_set.hpp` (header-only, host-testable, no ESP-IDF).
- Key: `uint64_t` = first 8 bytes (little-endian) of SHA-256 over `"<root>\0<relative-source-path>"` (hardware SHA on S3; host uses mbedtls). Not a Bloom filter: no false "checked".
- Storage: sorted `std::vector<uint64_t> checked_` (8 bytes per checked file) plus sorted `std::vector<uint64_t> dependency_keys_` (keys of every file that appears as a dependency of any checked pack). Capacity `kMaxChecked = 4096` keys per root (32 KiB); when a `mark` would exceed it, that root's keys are cleared first (no recency is tracked; clearing only ever causes extra stats, never a stale load). Memory: internal RAM not required; allocate in PSRAM where available.
- Per root generation: `uint64_t generation_[3]`; `sync(root, generation)` clears that root's keys if the generation changed (cheap compare per lookup).
- Meaning of "checked": since the last `volume_reset` of that root, the source stamp **and** every dependency stamp matched the pack header (or the hashes matched and the header was restamped), and the pack decoded successfully.
- API:
```cpp
class CheckedSet {
public:
    static uint64_t key(ContentRoot, std::string_view relative_source_path);
    bool contains(ContentRoot, uint64_t generation, uint64_t key);
    void mark(ContentRoot, uint64_t generation, uint64_t key, std::span<const uint64_t> dependency_keys);
    void invalidate(const ChangeEvent&);   // see rules
    void clear(ContentRoot);
    size_t size() const;
};
```
- `invalidate` rules: `volume_reset` → `clear(root)`. `written`/`removed`/`renamed_*` of path P → erase key(P); if key(P) is in `dependency_keys_` → `clear(root)` (a library/theme/shared file changed; rare, so whole-root invalidation is acceptable). `directory_removed`/`renamed_*` of a directory → `clear(root)`. Events for paths under `compiled/` → erase the key of the corresponding source path (someone touched the pack). Events with origin `compiler` for a pack path the compiler itself just wrote and then `mark`ed are ignored (the compile service marks after its write; ordering guaranteed because the listener runs before `mark`).

### 3.6 Opening a screen: the decision ladder

Implemented in `firmware/components/sc_platform/include/sc_platform/pack_loader.hpp` (`PackLoader`, host-testable with a fake `ContentFiles`), called on the storage worker for every `ReadContent` of a YAML path:

1. `builtin` root → read embedded pack, done.
2. Read `compiled/<target>/<P>.scpk` (one read; missing → step 6).
3. If `CheckedSet::contains` → `decode_*_pack` → done (zero source reads, zero stats).
4. Else: `stat` the source and every dependency; if `FORMAT` matches, the pack is fresh (§3.4 freshness rule), header `pc_stamps == false`, and every `{size, mtime}` equals the header → `mark` → decode → done. (No source read.)
5. Else (stamp differs, or `pc_stamps`): read the source (and differing dependencies), SHA-256 each; if all hashes equal the header → `restamp_pack` with the device-view stamps, `write_atomic` it (origin `compiler`), `mark`, decode → done.
6. Else (no pack, pack invalid, hash differs, ABI/format differs): submit a **foreground** compile job (§3.8) and deliver a "compiling" placeholder screen (built-in pack `builtin:system/compiling`, shows the screen name and a spinner); when the job finishes, deliver the real screen (navigation stays on the requested logical screen); on compile failure deliver the built-in error screen `builtin:system/compile-error` showing file, line, column and message from the diagnostics, with Back.
- The source file missing while a pack exists → "screen not found" (source is the truth); the orphan pack is left for the sweeper.
- The RAM `DefinitionCache` (decoded `ScreenDefinition` LRU) stays, keyed by `(interface_id, path)`; it applies exactly the `CheckedSet::invalidate` rules (same function, shared helper `affected_by(const ChangeEvent&, key, dependency keys)`): an entry is dropped when its source, its pack, or any of its dependencies changes, and on `volume_reset`. Its SCD compiled-bytes tier is deleted (A14).
- When a `ChangeEvent` hits the source or a dependency of the **currently displayed** screen, the runtime re-requests it (live reload) after a 300 ms debounce; this is what makes LLM and MTP edits appear immediately.

### 3.7 The background checker (U8)

Class `BackgroundChecker` in `firmware/components/sc_platform/include/sc_platform/background_checker.hpp` (pure state machine, host-testable; driven by the existing idle machinery in `firmware/main/content_background.cpp`, replacing `DeferredPackageValidator` and the decode-ahead prefetcher).
- Runs only when idle: no input for `quiet_period_ms = 1000` (same as `deferred_package_validation.hpp:42-47`), no foreground compile, display not animating; input aborts the current slice (the read is discarded, not resumed mid-file).
- One slice ≤ 16 KiB of reading (hash incrementally across slices with a resumable SHA-256 context) or one `stat`/`list` call; slices on the storage worker at most every 50 ms while idle.
- Queue order, rebuilt whenever the displayed screen changes or a `ChangeEvent` arrives:
  1. dependencies of the displayed screen;
  2. `links` of the displayed screen's pack header (likely next screens) — pre-compile missing/stale ones in background priority;
  3. the active interface's `entry_screen` and theme;
  4. every other source file of the active interface (from `ContentFiles::list`, depth-first, names sorted);
  5. `src/shared/` files referenced by any of the above;
  6. orphan sweep of `compiled/<target>/<active interface folder>/` and `.sc-tmp-*`/`.trash-*` cleanup (bounded `remove_tree`, origin `sweeper`).
- Per file, two passes:
  - **Quick pass** (each file once per mount generation): stat; pack missing/stale stamps → hash → compile if differs (background priority) or restamp if equal; mark.
  - **Deep pass** (continuous slow rotation, even for files already in the checked set): full SHA-256 of the source; mismatch with the pack header despite equal stamps (the U7 edge case: same size, same mtime) → invalidate, recompile in background, live reload if displayed. Target rate: whole active interface re-hashed at most once per 10 minutes of idle time (configurable `SC_BACKGROUND_DEEP_PERIOD_S`, default 600).
- Card swap detection: at the start of each rotation read `volume_serial(sd)`; if it changed → `ContentFiles` emits `volume_reset`.
- Counters exposed in the debug `info` output and `storage status` command: `checked`, `quick_checks`, `deep_checks`, `restamps`, `compiles_ok`, `compiles_failed`, `deep_mismatches`, `orphans_removed`, `last_rotation_ms`.

### 3.8 The compile service and the compiler module

`CompileService` (`firmware/components/sc_platform/include/sc_platform/compile_service.hpp`): one worker, bounded queue of 32 jobs, deduplicated by `(root, source path, target)`, two priorities (foreground preempts background in queue order; a running job is not interrupted). Job = `{ContentRoot, source path, target, Viewport, priority}`; result = `{ok, pack bytes or diagnostics[]}`; on success it writes the pack (`write_atomic`, origin `compiler`), then `mark`s, then completes waiters.
- Compiler backend interface `ScreenCompilerBackend { virtual CompileResult compile(const CompileJob&, SourceReader&) = 0; }` with two implementations:
  - `NativeCompilerBackend` (Phase 4): calls the native compiler library in firmware (the existing decode/expand code + `encode_pack`).
  - `WasmCompilerBackend` (Phase 6): runs `data/system/screen-compiler-v<ABI>.wasm` in WAMR.
- The compiler library (`native/core`, target `sc_compiler`, Task 3.3): `CompileResult compile_source(const CompileInput&)` where `CompileInput = {source_path, target Viewport, SourceReader callback (path → bytes or not-found), ComponentRegistry*, Limits}`; it records every file it read as a dependency with its stamp and SHA-256; diagnostics carry `{path, line, column, code, message}` (from existing `SourceLocation`s).
- Wasm module contract (Phase 6), import module `smoothie_compiler_v1` (separate from the plugin ABI `smoothie_control_v1`):
  - imports: `source_size(path_ptr i32, path_len i32) -> i64` (−1 not found), `source_read(path_ptr, path_len, offset i64, dst_ptr, len) -> i32`, `registry_read(offset i64, dst_ptr, len) -> i32`, `output_write(ptr, len) -> i32`, `log(level i32, ptr, len) -> i32`, plus the minimal `wasi_snapshot_preview1` stubs required by wasi-libc (`proc_exit` → trap, `fd_write` → `log` for fd 1/2 else EBADF, `fd_close`/`fd_seek`/`fd_fdstat_get` → EBADF, `environ_sizes_get`/`environ_get`/`args_sizes_get`/`args_get` → empty, `clock_time_get` → monotonic, `random_get` → fills with fixed bytes); the exact list is fixed by Task 6.1's import audit.
  - exports: `memory`, `scc_abi_version() -> i32` (= `kCompilerAbi`), `scc_alloc(i32) -> i32`, `scc_free(i32)`, `scc_compile(job_ptr, job_len) -> i32` (job = small JSON `{source_path, target:{shape,width,height}, limits}`; return 0 ok / 1 diagnostics / 2 internal error; output via `output_write`: pack bytes or diagnostics JSON), `scc_customize(job_ptr, job_len) -> i32` (on-device screen customization, §3.11).
  - Admission profile `ModuleProfile::system_tool`: digest must equal the firmware-pinned constant generated at build (`firmware/components/sc_platform/include/sc_platform/compiler_digest.hpp`, `kScreenCompilerSha256`); limits: module ≤ 2 MiB, memory ≤ 128 pages (8 MiB) **but** capped at runtime by `min(declared max, free PSRAM − 1.5 MiB)`, stack 256 KiB, no call budget, timeout 120,000 ms per job; arena allocated from PSRAM when the first job arrives and freed after 30 s without jobs.
  - **Firmware and SD out of step.** The compiler module and `.screg` file must match the firmware (`kScreenCompilerSha256`, `kRegistrySha256`). Behaviour when they do not: packs that are fresh by §3.4 still load (so an interface fully compiled by a PC tool for this firmware works even without a usable compiler); stale/missing packs show the error screen with diagnostic `compiler_missing` naming the expected file names and digests; the `builtin:` demo and system screens always work; the chooser stays usable. Prevention: every firmware update route (SD firmware update `firmware/main/sd_firmware.cpp`, HTTP/OTA updates under `update/`) installs the matching `data/system/` files from the update bundle through `ContentFiles` **before** activating the new image (Task 6.7), and the release tooling (`build_sd_content.py`) always stages them. `kCompilerAbi` and the registry are changed only when needed, because each change makes every existing pack stale (recompiled in the background, one compile per screen on first open).
  - Speed fallback ladder if Task 6.4's measurement fails the gate (≤ 10 s for the largest demo screen on the S3): WAMR fast interpreter (`WAMR_BUILD_FAST_INTERP=1`, more memory) → WAMR AOT (`wamrc --target=xtensa`, `.aot` file next to the `.wasm`, same pinned-digest rule) → keep `NativeCompilerBackend` in firmware (report to user).

### 3.9 Who compiles where
| Writer | Compiles with | Writes |
|---|---|---|
| Generators (`demos/3d-printer/source/author.py`, `examples/interface-sets/generate.py`, `examples/shared-screens/author.py`) + `firmware/tools/build_sd_content.py` | native `sc-compile` CLI (ni-build) or the Emscripten build via `bun run screens:compile` | `src/` + `compiled/<every supported target>/` with `stamp_origin=pc`, `compiled/FORMAT`, `data/system/*` |
| Browser editor (`web/`) via File System Access API (read-write) | Emscripten build of `sc_compiler` (`native/wasm`) | YAML, then packs for each `<target>` directory already present under `compiled/` (and the selected board's target), `stamp_origin=pc` |
| Device editor, LLM edit, MTP upload, shell/web console, imports | Device `CompileService` (background or foreground) | packs with `stamp_origin=device` |
| Text editor via card reader / MTP without tooling | nothing on PC; device compiles on first open or in background | — |

PC-written stamps are not trusted for equality (PC and device can convert FAT local time with different time zones), so `stamp_origin=pc` forces one hash on first check; the device then restamps (§3.6 step 5). Hash equality, not stamps, is the correctness anchor.

### 3.10 MTP (U11)
- Boards: round 1.85 (`waveshare-original-touch-185`), 3.49 bar (`waveshare-349-bar`), 2.41 AMOLED (`waveshare-241-amoled`). CrowPanel: none (CH340 only). QEMU: none.
- USB composite becomes CDC (console/debug protocol, unchanged) + MTP. MSC (both LUNs) is removed, including the `storage sd|flash host|host-readonly|app` debug command and `usb_storage.*`.
- MTP storages: `0x00010001` = SD card (exposes the whole SD root), `0x00020001` = interface flash (`/flash`). Read-only objects: none (users may delete `compiled/`).
- Object handles: assigned lazily per directory enumeration (`GetObjectHandles` with a parent), table `handle → ContentPath` in PSRAM, max 8192 handles, reset on session open and on `volume_reset`.
- Operations → `ContentFiles` (origin `mtp`): `GetObject`/`GetPartialObject` → `read_range`; `SendObjectInfo` + `SendObject` → `begin_write` (expected size from ObjectInfo) / `append` / `commit` (a cancelled transfer → `abort`, nothing published); `DeleteObject` → `remove` or `remove_tree`; `SetObjectPropValue(ObjectFileName)` and `MoveObject` → `rename`; `SendObjectInfo` with `Association` format → `make_directories`; `GetObjectInfo`/`GetObjectPropValue` → `stat`/`list`.
- Device-originated changes (editor, compiler, sweeper) are announced to the host with `ObjectAdded`/`ObjectRemoved`/`ObjectInfoChanged` events when a session is open, so file managers refresh (nice-to-have, Task 7.5).
- Because the firmware never hands the volume to the host, there is no unmount, no `volume_reset`, and the checked set survives a PC session except for the exact files touched.
- Physical recovery note: on the bar and 2.41 the application currently keeps the USB-Serial/JTAG controller, which is how they are flashed and reached today (automatic reset into download mode over USB). Switching their application to TinyUSB (CDC + MTP) disconnects USB-Serial/JTAG while the application runs, and these boards have **no rescue application** (only the round board does). After that switch, re-flashing needs either the BOOT/RESET buttons (ROM download mode still works, but manually) or a rescue setup like the round board's. Therefore Task 7.3's physical steps on the bar and 2.41 run only with the user present to press BOOT/RESET, or after a rescue path is provisioned for that board; this is a Needs-the-user item. The round board keeps its existing rescue route (`rescue_client.py`).

### 3.11 Edits on the device and the future LLM edit
- On-device customization (`apply_screen_edit_transaction`, `storage/screen_edit.cpp:26`) becomes: read source → customize (native: `customize_screen_yaml`; Phase 6: `scc_customize` in the compiler module) → `write_atomic(<file>.yaml.bak, old bytes, editor)` → `write_atomic(<file>.yaml, new bytes, editor)` → foreground compile → result to UI. No package copy, no staging, no publication.
- LLM edit contract (feature itself is out of scope; this plan only provides the hooks): `ContentEditService::replace_source(ContentPath, Bytes yaml, ChangeOrigin::llm) -> CompileResult` = backup + write + foreground compile, returning diagnostics so the caller can feed errors back to the model and retry; on failure the `.bak` is restored automatically if the caller passes `restore_on_failure=true`.

### 3.12 What is deleted
Revision store (staging, `.staging` markers, `sc-<hex>` names, selection records, pins, import provenance, deferred validation, package coordinator activation, manifest `files` inventory and hash checks), the HMAC screen cache and its key, the SCD compiled tier, the raw-source prefetch caches and decode-ahead, USB MSC, the `storage-measure` protocol, `sd_import_client.py` revision upload, browser revision tables. Full file list per task in Phase 1, 4, 7, 8.

---

## 4. Global Constraints

- Compilation of anything (firmware, native tests, host tests, Emscripten, wasm32 modules, the `sc-compile` CLI) runs only through `ni-build` / `firmware/tools/remote_validate.py` on `ni-vm`; read `~/.claude/docs/ni-build-rules.md` first. Bun tests and Python tests run locally (no compilation).
- Host tests: `python3 firmware/tools/remote_validate.py host --task-dir <ABS_MARKED_SCRATCH_DIR> --suite <suite>`; native qualification: `native/core/qualification/run.sh` inside an ni-build job; Emscripten: `native/wasm/build.sh` inside `ni-build arm` (emsdk 7.0.0 at `/data/emsdk` on ni-vm); firmware target: `python3 firmware/tools/remote_validate.py target ... --confirmed-board-profile <id>`; QEMU: `docs/emulator-guide.md`.
- Scratch only under `/media/arthur/tmp/smoothie-control-compiled-screens/` or `/media/arthur/build/smoothie-control-compiled-screens/` (read `~/.claude/docs/scratch-disks.md`, mark the folder first).
- Hardware: reserve before any board use: `ilium resource reserve <agent> <slug> <duration>` (slugs `round-screen-usb`, `esp32-s3-5inch`, `long-bar-esp32-s3`, `2-41-inch`); one board at a time; release after making it safe. The round board is flashed only with `python3 firmware/tools/rescue_client.py` using serial `80B54ED7B8E8`. Machine actuation is out of scope.
- One engine rule (project CLAUDE.md): layout semantics live in the shared cores; the pack codec and compiler are C++ only (`native/core`), reaching the browser through the Emscripten build. The TypeScript core keeps decoding YAML directly for preview until `docs/plan/2026-11-20-single-cpp-engine-wasm.md` retires it; any change to `contracts.hpp` fields is mirrored in `packages/contracts` in the same task.
- Numeric rules unchanged: 1/64 snapping, `-ffp-contract=off` in every build including wasm32.
- Never reformat or relocate the interface FAT (`0xc20000`) or erase application NVS; never touch rescue/bootloader/partition table.
- ESP32-C6: no work, no verification (A1).
- Every user-visible change adds an entry under `[Unreleased]` in `CHANGELOG.md` (Added/Changed/Removed/Fixed) in the same task.
- Other agents edit the same files concurrently: read immediately before editing; never revert their hunks.
- Every console command (new or changed, e.g. `storage status`, `compile`, `checked`) must work with `--machine` (compact `OK key=value` / `ERR code` reply): implement host-side commands in `ShellText::execute_machine` and add a case to the `--machine` block of `firmware/tests/host/sd_shell.test.cpp` (project CLAUDE.md).
- Final size report (project rule): at the very end only, flash and RAM totals and signed differences in bytes versus the pre-plan baseline from Task 0.1 (same boards, same toolchain, optimized and debug builds).

## 5. Review Focus

1. **Same-stamp hand edit** (size and mtime unchanged, content changed, e.g. a card reader edit within the 2-second FAT time resolution): the user expects the new content eventually. Pinned by `background_checker.test.cpp::deep_pass_detects_same_stamp_change` (Task 4.5).
2. **Power loss or reset while writing a YAML or a pack**: the user expects the old screen or a recompile, never garbage or a boot loop. Pinned by `content_files.test.cpp::interrupted_session_publishes_nothing` (Task 1.2) and `screen_pack_cases.cpp::truncated_or_torn_pack_rejected` (Task 3.1; fuzzed in Task 3.2).
3. **Editing a shared library, theme or other dependency**: every screen using it must change. Pinned by `checked_set.test.cpp::dependency_change_clears_root` (Task 4.1) and `pack_loader.test.cpp::dependency_stamp_change_recompiles` (Task 4.3).
4. **Hand-edited YAML with a syntax or schema error**: the user expects an on-screen error naming file/line/column and a working Back, and the device must not crash, latch rescue or fail its health acknowledgement. Pinned by `pack_loader.test.cpp::compile_failure_delivers_error_screen` (Task 4.3) and the QEMU scenario in Task 4.8.
5. **Card swapped or removed and edited elsewhere while the device runs** (CrowPanel especially): no stale screens after reinsertion. Pinned by `background_checker.test.cpp::volume_serial_change_resets` (Task 4.5).
6. **Write then reset before recompiling** (editor, LLM or MTP write; power loss or watchdog reset before the background compile): after reboot the new content must show, never the old pack. Pinned by `content_files.test.cpp::source_write_removes_packs_before_publish` and `pack_loader.test.cpp::write_reset_reopen_never_serves_old_pack` (Tasks 1.2 and 4.3).
7. **Firmware updated, SD card not** (or the reverse): fresh packs keep working, stale ones show a clear `compiler_missing` error naming the file, the builtin demo and the chooser keep working. Pinned by `pack_loader.test.cpp::compiler_missing_still_serves_fresh_packs` (Task 4.3, with a fake backend that reports missing) and Task 6.7.
8. **Component definition changed in a release**: every pack using the old registry is stale. Pinned by `pack_loader.test.cpp::registry_digest_change_is_stale` (Task 4.3).
Also covered: packs from another target or older ABI are ignored (`pack_loader.test.cpp::foreign_target_or_abi_is_stale`, Task 4.3); SD full when writing a pack still displays the compiled result from RAM (`compile_service.test.cpp::pack_write_failure_still_delivers`, Task 4.2).

---
## 6. Phases and tasks

Order: Phase 0 → 1 → 2 (2 may run in parallel with 1 by another worker; disjoint files) → 3 → 4 → 5 → 6 → 7 (7 may start after Phase 1 by another worker; it depends only on `ContentFiles`) → 8 → 9 (optional).
Every task ends with: its tests green, `CHANGELOG.md` `[Unreleased]` entry when user-visible, docs touched by the task updated, then "Commit" (only where authorized, A15).

### Phase 0: Baseline measurements

#### Task 0.1: Record the before-numbers

**Files:**
- Create: `docs/plan/2026-11-20-compiled-screens-baseline.md` (internal; numbers only)

- [x] **Step 1:** Build optimized and debug firmware for `waveshare-original-touch-185`, `elecrow-crowpanel-advance-50`, `waveshare-349-bar`, `waveshare-241-amoled` with `remote_validate.py target` (record receipts). Record from each build's size output: app image bytes, slot capacity, `.dram0.bss/.data`, IRAM, flash `.rodata`, and the size of `generated_registry.cpp.obj` + `content*.obj` + `components.cpp.obj` + `template.cpp.obj` (from the map file).
- [x] **Step 2:** On QEMU (`qemu-virtual-360`, `docs/emulator-guide.md`) with the `demos/3d-printer` content: record time from navigation request to first frame for (a) first visit of the largest screen (`wifi.yaml` or the largest by bytes; list top 5 by size), (b) second visit, and peak heap (internal + PSRAM) during decode, using the existing trace markers (`nav_*`). (Partial: gaps listed in the baseline file; before-version first/second visit of the largest screen not captured.)
- [x] **Step 3:** On the round board (custody `round-screen-usb`, flash via `rescue_client.py`): same three numbers for the same screen. If the board is unavailable for more than one day, record "unmeasured: board busy" and continue (QEMU numbers suffice for gating). (Before-numbers: unmeasured, never taken before the change; after-Phase-4 board numbers recorded.)
- [x] **Step 4:** Write the table into the baseline file with date, git `HEAD`, receipts. This file is the reference for every "measure" step and for Task 8.4.

### Phase 1: Remove the revision store (plain folders)

#### Task 1.0: Freeze the removal inventory

**Files:**
- Create: `docs/plan/2026-11-20-compiled-screens-removal-inventory.md`

- [x] **Step 1:** Run and save the output of: `rg -n "RevisionStore|revision_pins_|publications_|recovering_|recovery_candidates_|begin_stage|write_chunk|record_import|publication\(|select_verified|builtin_revision|usb_flash_revision|catalogue_revision|PackageCoordinator|ActivationPlan|DeferredPackageValidator|decode_manifest|encode_manifest|package_revision|base_revision|previous_revision|selection\.[01]|SCSEL1|sc-platform/imports" --glob '!node_modules' --glob '!contracts/fixtures/**'` grouped by file with hit counts.
- [x] **Step 2:** For each file, mark one of: delete / shrink / edit / rename-only, using §2.8 and the lists in Tasks 1.1-1.9. Every file must appear in exactly one task below; add missing ones to the most related task.
- [x] **Step 3:** Record the 13 `package.yaml` files and 3 generators, the bun tests and host tests per §2.8, with the task that owns each.

#### Task 1.1: Contract rename `package_revision` → `interface_id`

**Files:**
- Modify: `contracts/native/include/smoothie_control/contracts.hpp` (`CoreStart`, `ReadContent`, `AssetReference`, `SoundRequest`, `RuntimeSnapshot`, `ScreenEdit`, `ScreenEditCommit`; remove `FileRecord` sha256/byte_length usage from `ReadContent` if present), all 16 native/core files with hits, `native/wasm/*` (2 files), `packages/contracts/src/content.ts:7-10,84-87` and the second contracts file, 18 `packages/core` files, `contracts/spec/*` (3 files), `contracts/fixtures/runtime-v0.1.jsonl` and any fixture carrying the field names.
- Test: existing `native/core/qualification/run.sh` suites (trace parity), `bun test packages/core`, `bun test packages/contracts`.

**Interfaces:**
- Produces: field `std::string interface_id` (C++) / `interface_id: string` (TS) wherever a revision string was carried; `base_interface_id` replaces `base_revision`; `previous_revision` is deleted (no history exists). Value format `"<root>:<folder>"`.

- [x] **Step 1:** Rename in `contracts.hpp` and the TS contracts; delete `previous_revision`.
- [x] **Step 2:** Mechanically update every consumer (compiler errors guide the C++ side; `bun x tsc --noEmit -p packages/core` the TS side). Fixture JSONL: rewrite keys with a one-off script under scratch, not by hand; values `"interface-<x>"` → `"sd:<x>"`.
- [x] **Step 3:** Run native qualification via ni-build: Expected: all suites pass, trace parity unchanged except the key name. Run `bun test packages/core packages/contracts`: Expected: pass.
- [s] **Step 4:** Commit. (SKIP: user requires uncommitted work in the main checkout, A15)

#### Task 1.2: `ContentFiles` with the write hook

**Files:**
- Create: `firmware/components/sc_platform/include/sc_platform/content_files.hpp`, `firmware/components/sc_platform/storage/content_files.cpp`
- Create: `firmware/tests/host/content_files.test.cpp`; add suite `content-files` to `firmware/tests/host/run.sh`
- Create: `firmware/tests/tooling/check_sd_writes.py` (+ `firmware/tests/tooling/test_check_sd_writes.py`)

**Interfaces:**
- Produces: the API in §3.3 exactly (`ContentRoot`, `ContentPath`, `FileStamp`, `ChangeOrigin`, `ChangeKind`, `ChangeEvent`, `ContentWriteSession` with `Status append(const uint8_t*, size_t)`, `Status commit()`, `void abort()`, `ContentFiles` methods). Production constructor `ContentFiles(Volume& sd, Volume* flash)` arrives with Task 1.3; this task adds the host-test constructor `ContentFiles(std::string sd_root, std::string flash_root)`, which Task 1.3 keeps for tests.

- [x] **Step 1: Write the failing tests** in `content_files.test.cpp` (temp directories as roots):
  - `write_atomic_emits_one_written_event_after_rename`: after `write_atomic(sd:"cnc/home.yaml")`, file content equals input, exactly one event `{written, editor}`, listener observed the file already present.
  - `interrupted_session_publishes_nothing`: `begin_write`, `append` half, destroy session without commit → target unchanged (old bytes), no event, temp file removed by `abort` or left as `.home.yaml.sc-tmp-*` only.
  - `failed_write_emits_no_event`: target directory missing → error, zero events.
  - `rename_emits_from_and_to`, `remove_tree_emits_directory_removed_once`, `volume_reset_bumps_generation`.
  - `rejects_parent_escape`: `relative = "../x"` and absolute paths → `Status` code `content_path_invalid`.
  - `builtin_root_is_read_only`: any mutation on `ContentRoot::builtin` → `content_read_only`.
  - `source_write_removes_packs_before_publish`: with packs present at `compiled/round-360/cnc/home.scpk` and `compiled/rect-800x480/cnc/home.scpk`, `write_atomic(sd:"data/screens/src/cnc/home.yaml")` → both packs gone; a fault injected between pack removal and the source rename (test hook `fail_after_pack_removal`) leaves old source + no packs; events: `removed` (each pack, origin of the write) then `written` (source).
  - `rename_of_source_directory_removes_pack_directories`.
- [x] **Step 2:** Run `remote_validate.py host --suite content-files`: Expected: FAIL (missing files).
- [x] **Step 3:** Implement. Reuse `check_relative` and the fsync/rename fallback from `revisions.cpp:858-877`; `stat` via POSIX `stat()`; `volume_serial` via FatFs `f_getlabel(drive, nullptr, &vsn)` on target and a fixed value from a fake on host.
- [x] **Step 4:** Write `check_sd_writes.py` per §3.3 with an allowlist file `firmware/tests/tooling/sd_write_allowlist.txt`; initially the allowlist also lists the legacy writers (revisions.cpp, sd_font_files.cpp, sd_shell.hpp, content.cpp, screen_edit.cpp, usb_storage.cpp, screen_cache_files.cpp, host_services.cpp) each with the task number that removes it; `test_check_sd_writes.py` asserts a planted `fopen(p,"wb")` in a temp copy is reported and an allowlisted one is not.
- [x] **Step 5:** Run the host suite and `python3 -m pytest firmware/tests/tooling/test_check_sd_writes.py -q`: Expected: PASS.
- [x] **Step 6:** Commit.

#### Task 1.3: Shrink `RevisionStore` into `Volume`

**Files:**
- Rename: `firmware/components/sc_platform/storage/revisions.cpp` → `storage/volume.cpp`; class `RevisionStore` → `Volume` in `include/sc_platform/storage.hpp` (keep `Settings` there).
- Keep in `Volume`: `mount`/`unmount` (`revisions.cpp:211-330`), `state`, `identity` (generation), `with_readable_sd`, root-file read (`read_root_file`), path checks (`:95-188`), SD mount options. Move write paths into `ContentFiles` (`write_root_file` → `ContentFiles::write_atomic` with origin `config`).
- Delete from it: `pin`/`release`, `read`/`inspect`/`index` (revision forms), `begin_stage`/`write_chunk`/`seal`/`record_import`/`publication`/`recovery`, `interfaces` (moves to Task 1.4), `read_screen_cache`/`write_screen_cache`, `internal_demo`/`embedded_demo`/`select_verified`/`selected`/`removed`, `durable_file` (replaced).
- Delete files: `include/sc_platform/catalogue_revision.hpp`, `interface_preference.hpp`, `interface_preference_transaction.hpp`, `interface_recovery_order.hpp`, `demo_validation.hpp`, `package_inspection.hpp`.
- Tests: delete `firmware/tests/host/revision_store.test.cpp` (806 lines) and `interface_preference.test.cpp`; create `firmware/tests/host/volume.test.cpp` (mount/unmount/generation/root file read).

**Interfaces:**
- Produces: `class Volume { Status mount(); Status unmount(); StorageState state() const; uint64_t identity() const; Status with_readable_sd(const std::function<Status(uint64_t)>&); Status read_root_file(const std::string& name, size_t limit, Bytes& out) const; const std::string& mount_path() const; }` and the friend hooks MSC needs until Phase 7 (kept verbatim, deleted in Task 7.4).
- `ContentFiles` gains its production constructor `ContentFiles(Volume& sd, Volume* flash)`, subscribes to `Volume` mount/unmount to emit `volume_reset`.

- [x] **Step 1:** Write `volume.test.cpp` cases `mount_bumps_generation`, `unmount_with_open_session_refuses` (a `ContentWriteSession` open → `unmount` returns `storage_busy`), `root_file_read_falls_back_to_tmp`.
- [x] **Step 2:** Run suite: Expected FAIL.
- [x] **Step 3:** Perform the rename (`RevisionStore` → `Volume`, file `volume.cpp`) and add the production `ContentFiles` constructor. **Order rule:** the revision methods listed under "Delete from it" stay in `Volume` for now, marked `[[deprecated("removed in Task 1.11")]]`, so every consumer still builds; Tasks 1.4-1.8 migrate their consumers; Task 1.11 Step 0 deletes the methods and the six headers once `rg` shows no callers. Only `durable_file` callers that write SD are switched to `ContentFiles` here.
- [x] **Step 4:** Run host suites `volume`, `content-files`, and the full host run (all existing suites still build because the revision methods remain until Task 1.11): Expected PASS.
- [s] **Step 5:** (SKIP: no commits; the user keeps the work uncommitted in the main checkout, plan A15.)

#### Task 1.4: Folder catalogue and NVS selection

**Files:**
- Rewrite: `firmware/components/sc_platform/storage/interface_catalogue.cpp` (+ its header) as `InterfaceCatalogue`
- Modify: `firmware/main/composition.cpp` functions `select_interface_owned` (2031-2121), `begin_recovery` (2122-2204), `recover_next` (2205-2260), `activated` (2303), `adoption_ready` (2378-2491), `interface_trial_*` (2558-2680), `remember_demo_validation` (2371): replace with catalogue + selection + trial; `firmware/main/composition.hpp:43-48,90,111-121` remove `RecoveryListReady`, `RecoveryReady`, `publications_`, `recovering_`, `manifests_` (replace with `std::map<std::string, PackageMetadata> metadata_`), `revision_pins_`, `recovery_candidates_`
- Modify: `include/sc_platform/interface_trial.hpp` (simplify per §3.2), `firmware/tests/host/interface_trial.test.cpp` + `.sh`
- Modify: `firmware/main/host_services.cpp:145` (`interface.select` handler takes `interface_id`)
- Create: `firmware/tests/host/interface_catalogue.test.cpp`, suite `catalogue`

**Interfaces:**
- Produces: `struct PackageMetadata { std::string package_id, package_version, entry_screen, theme; std::vector<PluginDeclaration> plugins; }`; `struct InterfaceEntry { std::string interface_id; ContentRoot root; std::string folder; InterfaceInfo info; PackageMetadata metadata; std::optional<ScError> error; }`; `class InterfaceCatalogue { Status scan(ContentFiles&, std::vector<InterfaceEntry>& out); }`; `std::string read_selected_interface(Settings&)` / `Status write_selected_interface(Settings&, std::string_view id)` with NVS key `interface`, value prefix `v2:`.
- Decoding `package.yaml` metadata uses `decode_manifest` in a new metadata-only mode `decode_package_metadata(bytes, limits) -> Result<PackageMetadata>` in `native/core` that ignores `files` (with one warning) — this replaces `decode_manifest`/`encode_manifest` (`native/core/src/manifest_encode.cpp` deleted).

- [x] **Step 1: Failing tests** `interface_catalogue.test.cpp`:
  - `lists_valid_folders_sorted`: roots with `cnc/`, `laser/`, `shared/`, `.incoming-x/`, `.trash-y-1/` → ids `["sd:cnc","sd:laser"]`.
  - `legacy_files_list_is_ignored_with_warning`: a `package.yaml` with `files:` and `sha256:` entries decodes; `warnings.size()==1`.
  - `missing_entry_screen_is_listed_with_error_not_selected`.
  - `selection_v1_value_is_treated_as_unset`: NVS `interface="v1:sc-abc:..."` → boot picks first valid SD folder.
  - `selection_falls_back_sd_then_flash_then_builtin`.
  - `trial_reverts_after_10000_ms_without_display` (in `interface_trial.test.cpp`).
- [x] **Step 2:** Run suites `catalogue`, `interface-trial`: FAIL.
- [x] **Step 3:** Implement; scan uses `ContentFiles::list` with max 256 entries per root and 64 candidates (existing caps).
- [x] **Step 4:** Run: PASS.
- [s] **Step 5:** (SKIP: no commits; the user keeps the work uncommitted in the main checkout, plan A15.)

#### Task 1.5: Reads by plain path (no manifest hashes)

**Files:**
- Modify: `firmware/main/composition.cpp:1241-1285` (`ReadContent` path: `ContentFiles::read` of `<folder>/<path>`; the sha256/byte-length comparison at 1275 is removed), `:1695-1777` (`read_plugin`: hash the module and compare with `trusted_plugins`, A11), `:1270,1732,1923,2283,2344,2057,2224,2536` (other `inspect`/`read` uses), `:2262` (`package_theme` from `metadata_`), `:2492` (`file_record` removed; callers use paths)
- Modify: `firmware/main/content_background.cpp:117,201,224,235,239`, `firmware/main/preference_targets.cpp:40,49,70` (no pins; read by path), `firmware/components/sc_platform/audio/audio.cpp:169` and `audio.hpp:7,13` (take `ContentFiles&`), `renderer.hpp:52,58` (`AssetCache(ContentFiles&)`, keyed by `(interface_id, path)`, subscribes to `ChangeEvent` to drop entries)
- Modify: `firmware/components/sc_platform/include/sc_platform/content_prefetcher.hpp` (key `(interface_id, path)`; remove `manifest_record()` `:92`) — the prefetcher itself is deleted in Task 4.7; here it only stops depending on manifests.
- Delete: `include/sc_platform/deferred_package_validation.hpp` and its wiring in `background_content_work.hpp:89-401`; tests `deferred_package_validation.test.cpp`, edit `background_content_work.test.cpp`.
- Delete: `native/core/src/packages.cpp` (`create_package_coordinator`), coordinator contract types in `contracts.hpp:269-274` (`PackageBegin`, `FileInspected`, `PackageRecover`, `Publish`, `ActivationCompleted`, `PackageCoordinator`, `ActivationPlan`), `composition.cpp:1895-1988` (`route(PackageEffect)`), `native/core/qualification/package_cases.cpp`, `manifest_encode_cases.cpp`.

- [x] **Step 1: Failing test** in `firmware/tests/host/interactions.test.cpp` (existing suite) `edited_screen_without_manifest_update_loads`: staging dir with `cnc/package.yaml` lacking hashes and a hand-modified `cnc/home.yaml` → runtime displays it (scene contains the new label text).
- [x] **Step 2:** Run: FAIL (today: `content_digest_mismatch`).
- [x] **Step 3:** Implement the edits above.
- [x] **Step 4:** Run full host run + native qualification: PASS.
- [s] **Step 5:** (SKIP: no commits; the user keeps the work uncommitted in the main checkout, plan A15.)

#### Task 1.6: Screen edit without revisions

**Files:**
- Rewrite: `firmware/components/sc_platform/storage/screen_edit.cpp` (176) and `include/sc_platform/screen_edit.hpp` (24) as `ContentEditService`
- Modify: `composition.cpp:1294`; contract `ScreenEditCommit` (`contracts.hpp:301`): fields `{interface_id, path, bytes, changed}`
- Test: rewrite `firmware/tests/host/screen_edit*.test.cpp` cases (find with `rg -l apply_screen_edit firmware/tests`)

**Interfaces:**
- Produces: `class ContentEditService { Result<EditOutcome> customize(const ContentPath&, const ScreenCustomization&, Operation&); Result<EditOutcome> replace_source(const ContentPath&, Bytes yaml, ChangeOrigin, bool restore_on_failure, Operation&); }`, `struct EditOutcome { bool changed; std::optional<CompileResult> compile; }`. Until Phase 4, `compile` is `std::nullopt` (the runtime decodes YAML as before).

- [x] **Step 1: Failing tests** `customize_writes_backup_then_source` (after edit: `home.yaml.bak` == old bytes, `home.yaml` == new bytes, events in order `.bak` written then `home.yaml` written, origin `editor`); `replace_source_restores_backup_on_failure_when_requested` (compile failure stubbed); `unchanged_customization_writes_nothing`.
- [x] **Step 2:** FAIL. **Step 3:** implement. **Step 4:** PASS (catalogue host suite, round S3 build). **Step 5:** (SKIP: no commits, plan A15.)

#### Task 1.7: Imports as plain folder uploads; delete the revision import stack

**Files:**
- Rewrite: `firmware/components/sc_platform/update/content.cpp` (79) + `include/sc_platform/content_update.hpp` (25) as `FolderImport` (A10)
- Modify: `update/download.cpp:33,36,61`, `include/sc_platform/import_transfer_session.hpp` (keep only the font path + call `FolderImport`), `composition.cpp:3204,3252,3291,3333,3675`
- Delete: `import_identity.hpp` (12), `import_operation_ledger.hpp` (81), `import_fingerprint.hpp` (31) unless the font path uses them (check), `storage_measurement_protocol.hpp` (94), `storage_measurement_slot.hpp` (41) and their wiring (`composition.cpp:549`), tests `content_import.test.cpp`, `import_wire.test.cpp` (font cases move to a new `font_import_wire.test.cpp`), `import_controller.test.cpp`, `storage_measurement_protocol.test.cpp`
- Modify: wire protocol `include/sc_platform/import_wire.hpp:39-77`: `sd-import begin <transfer> <seq> <folder> <total-bytes>`; `path-begin`/`path-fragment`/`chunk` unchanged; `publish` → folder rename; `abort` → `remove_tree` of `.incoming-<folder>`. Document in `docs/esp32-debug-interface.md`.
- Rewrite: `firmware/tools/sd_import_client.py` (411) `upload_revision` → `upload_folder(folder_name, local_dir)`; delete `inspect_file`; tests `firmware/tests/tooling/test_sd_import_client.py` updated.

**Interfaces:**
- Produces: `class FolderImport { Status begin(ContentRoot, std::string folder, uint64_t total_bytes); Status write(std::string relative, uint64_t offset, const uint8_t*, size_t, bool last); Status publish(Operation&); void abort(); }` — `publish`: if `src/<folder>` exists → `rename` to `src/.trash-<folder>-<n>`; `rename(.incoming-<folder>, <folder>)`; events flow through `ContentFiles`.

- [x] **Step 1: Failing tests** `folder_import.test.cpp`: `publish_replaces_existing_folder_via_trash`; `abort_leaves_existing_folder_untouched`; `offset_gap_is_rejected` (existing offset rules kept); `total_bytes_overflow_rejected`.
- [x] **Step 2:** FAIL. **Step 3:** implement + client. **Step 4:** host suite + `python3 -m pytest firmware/tests/tooling/test_sd_import_client.py -q`: PASS. 
- [s] **Step 5:** (SKIP: no commits; the user keeps the work uncommitted in the main checkout, plan A15.)

#### Task 1.8: Shell, fonts, config through `ContentFiles`

**Files:**
- Modify: `include/sc_platform/sd_shell.hpp:128-240` (`put`/`cp`/`mkdir`/`rm`/`rmdir`/`mv` → `ContentFiles`, origin `shell`; web console calls use origin `web`; `settime` unchanged), `storage/sd_font_files.cpp:30,88,113,120,151` (origin `fonts`), `main/host_services.cpp:251` (origin `config`), `composition.cpp:633-645`
- Modify: `firmware/tests/tooling/sd_write_allowlist.txt` (remove these entries), `firmware/tests/host/sd_shell.test.cpp` (incl. `--machine` block), `sd_font_files` tests

- [x] **Step 1: Failing tests** in `sd_shell.test.cpp`: `put_emits_written_event_with_shell_origin`; `mv_emits_rename_pair`; `--machine` case `rm missing → ERR content_not_found`.
- [x] **Step 2:** FAIL. **Step 3:** implement. **Step 4:** host suites + `check_sd_writes.py`: PASS, allowlist now contains only `usb_storage.cpp` (removed in Task 7.4) and `screen_cache_files.cpp` (removed in Task 4.7). 
- [s] **Step 5:** (SKIP: no commits; the user keeps the work uncommitted in the main checkout, plan A15.)

#### Task 1.9: Content tooling, generators and SD layout migration

**Files:**
- Modify: `demos/3d-printer/source/author.py`, `examples/interface-sets/generate.py:282-286,415-416`, `examples/shared-screens/author.py`; delete `examples/shared-screens/sync_gesture_manifests.py:29` hash patching (delete the script if hashing was its only job)
- Regenerate: the 13 `package.yaml` files (no `files:`), move content so the repo mirrors the SD layout: `<content>/src/<folder>/...` is not required in the repo; instead `build_sd_content.py` maps repo folders to `data/screens/src/<folder>/`.
- Rewrite: `firmware/tools/build_sd_content.py` (462): stage `data/screens/src/<family>/` and `data/screens/src/shared/`; drop sha256 verification and `--isolated` (revisions) mode; keep fonts and `config.yaml`.
- Modify: `firmware/tools/target_job.py:484-487` (stop writing `selection.1`; emulator selects via NVS default or `config.yaml`), `firmware/tools/embed_demo.py` (no manifest sha parse; Phase 4 changes it to packs), `firmware/tools/audit_sd_links.py` (folder scan instead of manifest inventory), `remote_validate.py` (`sd-import-*` suites renamed `folder-import-*`)
- Create: `firmware/tools/migrate_sd_layout.py`: one-off migration of an existing card/staging dir: `interfaces/<x>` → `data/screens/src/<x>`, `shared/` → `data/screens/src/shared/`, `revisions/sc-*` → `data/screens/src/imported-<first 8 hex>` (only if complete, i.e. no `.staging`), strips `files:` from `package.yaml`, leaves `selection.*`, `sc-platform/`, `.smoothie-screen-cache-*` in place and prints them as "safe to delete". Dry-run by default (`--apply` to move), JSONL output (`type: progress|result|warning|summary`).
- Tests: `firmware/tests/tooling/test_shared_screen_staging.py` (669), `test_target_job.py`, `check_import_stack.py`, `test_validation_boundaries.py` updated; new `test_migrate_sd_layout.py`.

- [x] **Step 1: Failing tests** `test_migrate_sd_layout.py`: `dry_run_changes_nothing`; `apply_moves_interfaces_and_shared`; `incomplete_revision_with_staging_is_skipped_with_warning`; `package_yaml_files_list_removed_other_fields_kept`.
- [x] **Step 2:** FAIL. **Step 3:** implement all tool changes; regenerate content with the generators (no hand edits of generated output). **Step 4:** `python3 -m unittest discover -s firmware/tests/tooling` PASS; `python3 firmware/tools/audit_sd_links.py <staged dir>` reports zero broken links.
- [s] **Step 5:** (SKIP: no commits; the user keeps the work uncommitted in the main checkout, plan A15.)

#### Task 1.10: Browser side without revisions (A9)

**Files:**
- Modify: `packages/browser-platform/src/content/interface_catalogue.ts` (89; scan `data/screens/src/*/`), `web/src/application.ts:50-58`, `web/src/components/InterfacePicker.vue`
- Replace: `storage/browser_database.ts` (Dexie version 2: drop `revisions`, `files`, `activations`, `packages`; add `content_files` with key `[interface_id+path]`, fields `bytes`, `updated_at`), delete `content/package_repository.ts`, `content/activation_store.ts`; rewrite `content/screen_edit_service.ts` (writes the file entry; no new revision); update `package_theme.ts`, `audio_service.ts`, `composition/types.ts`, `create_browser_application.ts:17-18,86`, `effect_router.ts`, `index.ts:4-5,27`
- Delete: `packages/core/src/packages/activation_coordinator.ts`, `package_validator.ts`; `content/manifest_decoder.ts` → `decode_package_metadata` (TS mirror of Task 1.4)
- Tests: bun tests `032-storage-integration`, `070-assets-audio`, `160-package-theme`, `182-interface-selection-integration`, `183-shared-screen-navigation`, `184-shared-family-references`, `186-sd-interface-catalogue-unit`, `192-screen-edit-integration`, core `040-activation-integration` (delete or rewrite), `web/scripts/qualify-*.ts`

- [x] **Step 1: Failing tests:** `186-sd-interface-catalogue-unit`: directory with `data/screens/src/{cnc,shared,.incoming-x}` → `["sd:cnc"]`; new `193-dexie-v2-migration`: a v1 database with revision rows opens as v2 with `content_files` empty and no throw; `192-screen-edit-integration`: edit writes `content_files` row, no revision rows.
- [x] **Step 2:** `bun run test:browser`: FAIL. **Step 3:** implement. **Step 4:** `bun run test:browser`, `bun test packages/core`, `bun run check:browser`: PASS; `bun run web:build`: PASS.
- [s] **Step 5:** (SKIP: no commits; the user keeps the work uncommitted in the main checkout, plan A15.)

#### Task 1.11: Phase 1 integration and docs

**Files:**
- Modify docs: `documentation/interface-installation.md` (rewrite sections at lines 30-42, 52, 62, 66-91 for folders, MTP note deferred to Task 7.6), `docs/esp32-debug-interface.md` (44-45, 157-170, 222), `firmware/docs/integration.md` (23-44, 62, 74, 86), `firmware/docs/hardware.md`, `firmware/tests/README.md` (44, 82), `docs/implementation/02-esp32-platform.md`, `01-shared-content-runtime.md`, `interface-sets.md`, `docs/ui-manual/pages/packages.md`, `docs/emulator-guide.md`; mark superseded plans (one line at the top of each: "Superseded by docs/plan/2026-11-20-compiled-screens-plain-folders.md").
- `CHANGELOG.md` `[Unreleased]`: Removed: revision store, staged imports, selection records, manifest file hashes. Changed: SD layout `data/screens/src/<interface>/`, migration tool.

- [x] **Step 0:** Delete the deprecated revision methods from `Volume` and the headers listed in Task 1.3 ("Delete from it", "Delete files") and the tests listed there; `rg` for each method name must show no callers first (if one remains, migrate it in this step).
- [x] **Step 1:** Full host run, native qualification, bun suites, tooling pytest: all PASS.
- [x] **Step 2:** QEMU: stage a card with `build_sd_content.py`, boot `qemu-virtual-360`, navigate Home → 3 screens → Back; select another interface via `interface.select`; reboot; selection persists. Capture screenshots under scratch. Expected: no errors in the serial log containing `revision`, `manifest`, `digest`.
- [x] **Step 3:** `rg -n "RevisionStore|begin_stage|publication\(|selection\.[01]|package_revision" firmware native packages web contracts/spec --glob '!**/node_modules/**'`: Expected: no hits (only CHANGELOG/history docs).
- [s] **Step 4:** (SKIP: no commits; plan A15.)

### Phase 2: Component registry compiled at build time

#### Task 2.1: Binary registry format and generator

**Files:**
- Modify: `contracts/components/lib/pipeline.ts:21-22`, `contracts/components/lib/emit_native.ts` (new `emit_binary_registry`)
- Create: `contracts/components/lib/registry_binary.ts` (encoder), `native/core/src/registry_binary.{hpp,cpp}` (decoder + `ComponentRegistry` implementation), `native/core/qualification/registry_binary_cases.cpp`
- Generated: `contracts/native/include/smoothie_control/component_registry.bin.inc` (C array) and `contracts/components/out/component-registry.screg` (file shipped to `data/system/`, Phase 6)

**Interfaces:**
- Produces: format "SCRG" v1: header {magic, version u16, kind_count u32, string table offset/count, kind index offset}; kind index sorted by name `{name_string u32, record_offset u32, record_bytes u32}`; each record = the already-validated component definition encoded with the varint primitives (`native/core/src/varint.hpp`, created in Task 3.1 — if Task 3.1 is not done yet, create `varint.hpp` here and Task 3.1 reuses it). `class BinaryComponentRegistry final : public ComponentRegistry { explicit BinaryComponentRegistry(const uint8_t*, size_t); std::shared_ptr<const ComponentDefinition> find(std::string_view kind) const override; }` with a per-process cache of decoded kinds (bounded LRU 64 kinds).
- `generated_component_registry()` returns the binary-backed registry; `component_registry.inc` (JSON) is no longer compiled into firmware (kept for TS only until the single-engine plan removes it).

- [x] **Step 1: Failing test** `registry_binary_cases.cpp::every_kind_equals_json_registry`: for all 151 kinds, the definition decoded from binary equals the one parsed from JSON (`operator==` on `ComponentDefinition`; add it if missing). `::unknown_kind_returns_null`; `::corrupt_offsets_fail_closed` (flip bytes at 20 fixed offsets → `find` returns null, no crash under ASan/UBSan).
- [x] **Step 2:** native qualification: FAIL. **Step 3:** implement encoder (TS) + decoder (C++); `bun run components:build` regenerates; `components:check` verifies binary is up to date. **Step 4:** native qualification incl. 666 component parity fixtures: PASS. **Step 5:** Commit.

#### Task 2.2: Decode no longer re-parses kinds per screen

**Files:** `native/core/src/components.cpp:49-76` (`ExpansionState::loaded` uses the registry's shared cache), `native/core/src/json_text.cpp` (no change unless unused).
- [x] **Step 1: Failing test** in `native/core/qualification/component_cases.cpp` (or the existing components suite) `kind_decoded_once_across_two_screen_decodes` (instrumented counter in `BinaryComponentRegistry`, test-only accessor `decode_count()`): decoding the same screen twice → each kind decoded once.
- [x] **Step 2-4:** FAIL → implement → PASS.
- [x] **Step 5:** Firmware target build for the round board: record flash delta versus Task 0.1 in the baseline file (expected: smaller `.rodata`; record whatever it is). **Step 6:** Commit.

### Phase 3: Pack format and compiler library

#### Task 3.1: SCPK codec

**Files:**
- Create: `native/core/include/smoothie_control/screen_pack.hpp` (API §3.4 verbatim), `native/core/src/screen_pack.cpp`, `native/core/src/varint.hpp` (moved from `compiled_document.cpp` primitives), `native/core/qualification/screen_pack_cases.cpp`; add to `SC_CORE_SOURCES` and `qualification/run.sh`
- Modify: `native/core/src/compiled_document.cpp` to include `varint.hpp` (file itself deleted in Task 4.7)

**Interfaces:**
- Produces: everything in the §3.4 API block, plus `bool operator==(const ScreenDefinition&, const ScreenDefinition&)` / `ThemeDefinition` if missing (test-only equality is not enough; the decoder test needs it).

- [x] **Step 1: Failing tests** (`screen_pack_cases.cpp`):
  - `round_trip_all_fixture_screens`: for every screen YAML under `demos/3d-printer` and `examples/interface-sets/*` decoded with the current decoder for target `round-360`: `decode_screen_pack(encode_pack(h, def)) == def`.
  - `encoding_is_deterministic`: encode twice → byte-identical; encode on two `Limits` instances → identical.
  - `header_only_read_does_not_touch_body`: `read_pack_header` succeeds on a buffer truncated right after the variable header.
  - `truncated_or_torn_pack_rejected`: every prefix length of a sample pack and one flipped body byte → `PackError` (`pack_truncated` / `pack_body_digest`), never a crash (ASan/UBSan).
  - `wrong_abi_or_magic_rejected`: `pack_abi`, `pack_magic`.
  - `restamp_changes_only_header`: body bytes and `body_sha256` unchanged; new stamps readable.
  - `target_key_grammar`: `{round,360}`→`"round-360"`, `{rect,800,480}`→`"rect-800x480"`.
- [x] **Step 2:** FAIL. **Step 3:** implement. **Step 4:** PASS (native qualification + ASan host build of the cases).
- [s] **Step 5:** (SKIP: no commits; plan A15.)

#### Task 3.2: Pack fuzzing

**Files:** Create `native/core/qualification/screen_pack_fuzz.cpp` (libFuzzer target, built in ni-build with `-fsanitize=fuzzer,address,undefined`), corpus seeded from Task 3.1 packs under scratch.
- [x] **Step 1:** Run 10 minutes per decoder entry point (`read_pack_header`, `decode_screen_pack`, `decode_theme_pack`) in one ni-build job. Expected: zero crashes, zero leaks; record executions/s. Any crash → fix + regression case in `screen_pack_cases.cpp` → rerun.
- [s] **Step 2:** (SKIP: no commits; plan A15; corpus stays in scratch.)

#### Task 3.3: Compiler library `sc_compiler`

**Files:**
- Create: `native/core/include/smoothie_control/screen_compiler.hpp`, `native/core/src/screen_compiler.cpp`, `native/core/qualification/screen_compiler_cases.cpp`
- Modify: `native/core/CMakeLists.txt`: new target `sc_compiler` = sources needed for YAML decode/expansion/validation (`content.cpp`, `content_decode.cpp`, `components.cpp`, `template.cpp`, `registry_binary.cpp`, theme decode, `screen_pack.cpp`, `screen_compiler.cpp` and their helpers) and `sc_core_runtime` = everything the runtime needs including pack *decoding*; `sc_core` remains = both, so existing consumers are unchanged until Task 6.6. The exact source split is produced by Step 1.

**Interfaces:**
- Produces:
```cpp
struct SourceFile { std::string path; Bytes bytes; FileStamp stamp; };            // stamp as seen by the caller
using SourceReader = std::function<std::optional<SourceFile>(std::string_view path)>;
struct CompileDiagnostic { std::string path; uint32_t line, column; std::string code, message; };
struct CompileInput { std::string source_path; Viewport target; SourceReader read; const ComponentRegistry* registry; Limits limits; bool pc_stamps; };
struct CompileResult { bool ok; Bytes pack; PackHeader header; std::vector<CompileDiagnostic> diagnostics; };
CompileResult compile_source(const CompileInput&);
Result<Bytes> customize_source(const Bytes& base, const Bytes& current, const ScreenCustomization&, const Limits&, const ComponentRegistry*); // wraps customize_screen_yaml
```
- Dependencies recorded = every path `read` returned bytes for, except the source itself; kinds: the theme named by `package.yaml` `theme:` → theme pack; files under `src/shared/` referenced as libraries → library pack; every other screen YAML → screen pack; `package.yaml`/`interface.yaml` are never compiled (A3) but **are** recorded as dependencies when the compiler reads them. The compiler embeds `registry_sha256` (digest of the registry it was given) and `compiler_sha256`.

- [x] **Step 1:** Determine the source split: build `sc_core_runtime` without the compiler sources in an ni-build job and list undefined symbols; move pure helpers to whichever side needs them; record the final lists in the plan's progress log.
- [x] **Step 2: Failing tests** `screen_compiler_cases.cpp`:
  - `compiles_every_demo_screen_for_every_target` (one target per S3 board viewport in `firmware/components/sc_platform/board/profiles.cpp`, computed with `target_key`; the test reads the same list `firmware/tools/list_targets.py` emits in Task 3.4 — create that script in this task if 3.4 is not done): `ok`, header kind/target/source path correct, decoded pack equals the direct decode result.
  - `records_theme_and_library_dependencies_with_sha`.
  - `syntax_error_yields_diagnostic_with_line_and_column` (input: a YAML with a bad indent at line 7 → one diagnostic, `line==7`).
  - `unknown_component_kind_is_a_diagnostic_not_a_crash`.
  - `missing_dependency_is_a_diagnostic`.
  - `pc_stamps_flag_written`.
- [x] **Step 3:** FAIL → implement → PASS. **Step 4:** [s] (SKIP: no commits; plan A15.)

#### Task 3.4: `sc-compile` CLI

**Files:** Create `tools/screen-compiler/main.cpp`, `tools/screen-compiler/CMakeLists.txt`, `tools/screen-compiler/test_cli.py`.
**Interfaces:** `sc-compile --src <dir containing src/> --out <dir containing compiled/> (--target <key>)... [--all-board-targets] [--only <relative path>] [--jsonl]`. Exit 0 all ok, 2 diagnostics, 3 internal error. JSONL lines `{"type":"result","source":..,"target":..,"pack":..,"bytes":..}`, `{"type":"error","source":..,"line":..,"column":..,"code":..,"message":..}`, final `{"type":"summary","compiled":n,"failed":m}`. Writes `compiled/FORMAT`. Sets `pc_stamps=true`. Stamps = host `stat`. `--all-board-targets` = the target list generated from `profiles.cpp` into `tools/screen-compiler/targets.txt` by `firmware/tools/list_targets.py` (create).
- [x] **Step 1:** `test_cli.py`: compiles `demos/3d-printer` into a temp dir; asserts exit 0, one `.scpk` per YAML per target, `FORMAT` content `scpk 1 abi 1`; a broken YAML → exit 2 and an `error` line with `line`.
- [x] **Step 2:** Build via ni-build (artifact into `/media/arthur/build/smoothie-control-compiled-screens/`), run test: FAIL then PASS after implementation. **Step 3:** [s] (SKIP: no commits; plan A15.)

### Phase 4: Device loads packs

#### Task 4.1: `CheckedSet`

**Files:** Create `firmware/components/sc_platform/include/sc_platform/checked_set.hpp`, `firmware/tests/host/checked_set.test.cpp`, suite `checked-set`.
**Interfaces:** §3.5 API verbatim.
- [x] **Step 1: Failing tests:**
  - `mark_then_contains`; `different_generation_is_not_contained` (mark at gen 3, query gen 4 → false and the root is cleared).
  - `written_event_erases_only_that_key` (two marked files, write one → other still contained).
  - `dependency_change_clears_root` (A marked with dependency `shared/x.yaml`; write `shared/x.yaml` → A not contained).
  - `pack_path_event_erases_source_key` (event for `compiled/round-360/cnc/home.scpk` erases key of `cnc/home.yaml`).
  - `directory_removed_clears_root`, `volume_reset_clears_root_only` (sd cleared, flash kept).
  - `capacity_overflow_clears_root` (mark 4096 keys, then a 4097th → size 1, only the newest contained).
  - `memory_is_8_bytes_per_entry`: `sizeof(uint64_t)` storage; assert `capacity()*8` bytes reserved at most `kMaxChecked*8`.
- [x] **Step 2-4:** FAIL → implement → PASS. **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 4.2: `CompileService` with `NativeCompilerBackend`

**Files:** Create `include/sc_platform/compile_service.hpp`, `storage/compile_service.cpp`, `storage/native_compiler_backend.cpp`, `firmware/tests/host/compile_service.test.cpp`, suite `compile-service`. Modify `composition.cpp` to create one compile worker task (`sc_compile`, stack `SC_STACK(98304,49152)` with the stack placed in PSRAM where `kHasBulkMemory`, priority 2) — this is the stack that the main task no longer needs once Task 4.6 lands.
**Interfaces:**
- Produces: `struct CompileJob { ContentRoot root; std::string source_path; Viewport target; enum class Priority { foreground, background } priority; };` `class CompileService { using Callback = std::function<void(const CompileResult&)>; void submit(CompileJob, Callback); size_t queued() const; struct Counters { uint32_t ok, failed, deduplicated; } counters() const; }`; `class ScreenCompilerBackend { public: virtual ~ScreenCompilerBackend() = default; virtual CompileResult compile(const CompileInput&) = 0; };`
- Consumes: `compile_source` (Task 3.3), `ContentFiles` (Task 1.2), `CheckedSet::mark` (Task 4.1).
- [x] **Step 1: Failing tests:** `deduplicates_same_job_and_calls_both_callbacks`; `foreground_jumps_background_queue`; `queue_bounded_at_32_drops_oldest_background`; `writes_pack_then_marks_then_calls_back` (order observed via fake listeners); `pack_write_failure_still_delivers` (fake `ContentFiles` returns `ENOSPC` on write → callback receives `ok=true` with pack bytes; nothing marked); `compile_failure_marks_nothing`.
- [x] **Step 2-4:** FAIL → implement → PASS. **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 4.3: `PackLoader` (the ladder of §3.6)

**Files:** Create `include/sc_platform/pack_loader.hpp`, `firmware/tests/host/pack_loader.test.cpp`, suite `pack-loader`.
**Interfaces:**
- Produces: `struct LoadedContent { enum class Kind { pack, compiling_placeholder, compile_error, not_found } kind; std::shared_ptr<const ScreenDefinition> screen; std::optional<ThemeDefinition> theme; std::vector<CompileDiagnostic> diagnostics; PackHeader header; };` `class PackLoader { PackLoader(ContentFiles&, CheckedSet&, CompileService&, Viewport target, Limits); void load(const ContentPath& source, std::function<void(LoadedContent)> deliver); struct Counters { uint32_t bit_hits, stamp_hits, hash_restamps, compiles; } counters() const; };` `deliver` may be called twice (placeholder, then final).
- [x] **Step 1: Failing tests** (fake `ContentFiles` counts `read`/`stat` calls per path):
  - `checked_file_loads_with_zero_source_reads_and_zero_stats`.
  - `unchecked_matching_stamp_loads_without_source_read` (1 stat of source + deps, 0 source reads, then marked).
  - `pc_stamps_force_one_hash_then_restamp` (first load: 1 source read + restamp write with origin `compiler`; second load after `volume_reset`: 0 source reads).
  - `stamp_differs_hash_equal_restamps_no_compile`.
  - `hash_differs_compiles_foreground_and_delivers_placeholder_then_screen`.
  - `dependency_stamp_change_recompiles`.
  - `compile_failure_delivers_error_screen` (diagnostics carried; kind `compile_error`).
  - `foreign_target_or_abi_is_stale` (pack for `rect-800x480` read by `round-360` loader → recompile; ABI 2 → recompile; `FORMAT` mismatch → recompile).
  - `missing_source_with_pack_is_not_found`.
  - `builtin_root_never_stats_or_marks`.
  - `write_reset_reopen_never_serves_old_pack` (write source through `ContentFiles` with a constant device mtime and the same size, simulate reset = new `CheckedSet` + `volume_reset`, reopen → compile, not the old pack).
  - `registry_digest_change_is_stale` (pack with registry digest A, device digest B → recompile).
  - `compiler_missing_still_serves_fresh_packs` (backend reports `compiler_missing`: fresh pack loads; stale pack → `compile_error` with code `compiler_missing`).
- [x] **Step 2-4:** FAIL → implement → PASS. **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 4.4: Built-in system screens and embedded demo as packs

**Files:** Create `firmware/content/system/compiling.yaml`, `firmware/content/system/compile-error.yaml` (bindings `screen_name`, `diagnostic_path`, `diagnostic_line`, `diagnostic_column`, `diagnostic_message`; a Back button), modify `firmware/tools/embed_demo.py` to run `sc-compile` for the firmware's own target and embed packs (+ system screens) as `builtin:` root data; `firmware/components/sc_platform/storage/builtin_demo.cpp` serves packs; delete demo manifest digest logic.
- [x] **Step 1: Failing test** `builtin_demo.test.cpp` rewritten: `builtin_root_lists_demo_and_system_packs`; `system_compiling_screen_decodes_for_each_target`.
- [x] **Step 2-4:** FAIL → implement → PASS (firmware build per target embeds only its own target's packs; record size). **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 4.5: `BackgroundChecker`

**Files:** Create `include/sc_platform/background_checker.hpp`, `firmware/tests/host/background_checker.test.cpp`, suite `background-checker`; modify `firmware/main/content_background.cpp` and `include/sc_platform/background_content_work.hpp` to drive it in place of deferred validation; Kconfig `SC_BACKGROUND_DEEP_PERIOD_S` (default 600) and `SC_BACKGROUND_SLICE_BYTES` (default 16384) in `firmware/Kconfig.projbuild`.
**Interfaces:**
- Produces: `class BackgroundChecker { BackgroundChecker(ContentFiles&, CheckedSet&, CompileService&, Viewport, Clock&); void set_focus(const ContentPath& displayed, const PackHeader& displayed_header); void on_change(const ChangeEvent&); void on_input(); enum class Step { idle, worked, waiting_quiet } poll(uint64_t now_ms); Counters counters() const; }` — `poll` performs at most one slice.
- [x] **Step 1: Failing tests** (fake clock, fake files):
  - `does_nothing_within_quiet_period_after_input` (input at t=0; polls at t<1000 → `waiting_quiet`, zero I/O).
  - `queue_order_focus_deps_then_links_then_entry_then_rest`.
  - `slice_reads_at_most_16_KiB`.
  - `quick_pass_compiles_missing_pack_in_background`.
  - `deep_pass_detects_same_stamp_change` (pack and file stamps equal, file content changed, file in checked set → after enough slices: key invalidated, background compile submitted, `deep_mismatches==1`).
  - `deep_rotation_respects_period` (all files hashed once; next rotation not before 600 s idle time).
  - `volume_serial_change_resets` (serial differs at rotation start → `volume_reset` emitted via `ContentFiles`, checked set cleared).
  - `orphan_pack_and_tmp_removed` (pack without source, `.x.sc-tmp-1`, `.trash-cnc-1/` → removed with origin `sweeper`).
  - `input_aborts_slice_and_restarts_file`.
- [x] **Step 2-4:** FAIL → implement → PASS. **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 4.6: Wire packs into the runtime path

**Files:** Modify `firmware/main/composition.cpp` (`ReadContent` for YAML paths → `PackLoader::load` on the storage worker; deliver a new effect `ScreenReady{key, path, shared_ptr<const ScreenDefinition>}` instead of `ContentLoaded{bytes}` for screens and `ThemeReady` for themes; subscribe `CheckedSet::invalidate`, `PackLoader`, `BackgroundChecker::on_change`, `AssetCache`, `DefinitionCache` to `ContentFiles`; live reload of the displayed screen on change, 300 ms debounce), `native/core/src/runtime.cpp:256-257` (accept pre-decoded definitions: `Runtime::dispatch(ScreenReady)` calls `detail::store_screen(definitions_, ...)` and skips `decode_*`), `contracts.hpp` (`ScreenReady`, `ThemeReady` events; mirror in `packages/contracts`), debug console: `storage status` prints checker/loader counters, `compile <path>` forces a foreground compile, `checked clear` clears the set (all with `--machine` replies, `sd_shell.test.cpp` cases); a "Recheck all screens" entry in the device settings screen (shared settings YAML under `examples/shared-screens/device-v1/responsive/`, generated by `examples/shared-screens/author.py`) triggers the same action plus an immediate deep rotation, for users who copied files with preserved timestamps.
- Main task stack: lower `CONFIG_ESP_MAIN_TASK_STACK_SIZE` only after measurement: run QEMU and the round board through every demo screen with the high-water mark logged (`uxTaskGetStackHighWaterMark`) and set the new value to high-water + 8 KiB rounded up to 4 KiB, in `firmware/sdkconfig.defaults:15` and `sdkconfig.crowpanel-advance-50.defaults:48`.
- [ ] Main task stack lowering: open. Peak 42,144 bytes measured on pack opens only; the YAML decode route on the main task is unmeasured.
- [x] **Step 1: Failing test** in `firmware/tests/host/interactions.test.cpp`: `second_open_after_mount_reads_no_source` (navigate Home→A→Home→A with a fake volume; source `read` count for A == 1 total after the first compile; 0 on later opens), `edit_of_displayed_screen_reloads_within_debounce`.
- [x] **Step 2-4:** FAIL → implement → PASS (full host run + native qualification + firmware target build for the 4 boards).
- [x] **Step 5:** QEMU scenario (Task 4.8 runs the full one). **Step 6:** Commit. (Commit: `[s]` SKIP A15.)

#### Task 4.7: Delete superseded caches and prefetch

**Files:** Delete `firmware/components/sc_platform/storage/screen_cache_{auth,files,identity}.cpp`, headers `screen_cache_{pipeline,delivery,content}.hpp`, `content_bytes_cache.hpp`, decode-ahead parts of `content_prefetcher.hpp` (keep only, if Step 1 shows a need, a pack read-ahead of `links`; otherwise delete the file), `content_decode_budget.hpp` if unused, `native/core/src/compiled_document.{hpp,cpp}`, the compiled tier in `definition_cache.{hpp,cpp}` (`decode_with_compiled_tier`, `export_persistent`, `import_persistent`, `runtime.cpp:355-364`), NVS key `scr_cache_key` handling, tests `screen_cache_*`, `content_bytes_cache`, `content_prefetcher` (or rewrite), `native/core/qualification/prefetch_cases.cpp` compiled-tier parts, `decode_bench` compiled parts; Kconfig `SC_PREFETCH_CACHE_BYTES`, `SC_DEFINITION_CACHE_SOURCE_BYTES`, `SC_DEFINITION_CACHE_COMPILED_BYTES`, `SC_PREFETCH_DECODE_MAX_BYTES` (`Kconfig.projbuild:313-353`) and their board overrides.
- [x] **Step 1:** Measure on QEMU: open time of the largest screen from a cold pack (bit set) vs the baseline second visit. If pack load ≤ 50 ms on QEMU-equivalent and ≤ 100 ms on the round board, delete the prefetcher entirely; otherwise keep a `links` pack read-ahead (≤ 2 packs, ≤ 256 KiB) and record the numbers.
- [x] **Step 2:** Delete; `check_sd_writes.py` allowlist loses `screen_cache_files.cpp`.
- [x] **Step 3:** Full host run, native qualification, 4 firmware builds: PASS. **Step 4:** Commit. (Commit: `[s]` SKIP A15.)

#### Task 4.8: Phase 4 end-to-end on QEMU and the round board

- [x] **Step 1 (QEMU):** card built by `build_sd_content.py` **without** packs; boot; first visit of each demo screen shows "compiling" then the screen; reboot; visits show no "compiling" and the log shows `stamp_hits` (not compiles); hand-edit a YAML on the staged card image between boots (change a label) → shown after reboot; break a YAML → error screen with line/column, Back works, `info` still reports healthy and no rescue latch; let it idle 15 minutes → `deep_checks` > 0, no compiles for unchanged files.
- [x] **Step 2 (round board, custody `round-screen-usb`):** same scenario minus hand edits; record timings into the baseline file next to Task 0.1 numbers.
- [x] **Step 3:** CHANGELOG `[Unreleased]` Added: compiled screen packs, background checker, live reload; Changed: first visit compiles once. Commit. (Commit: `[s]` SKIP A15.)

### Phase 5: PC and browser compile

#### Task 5.1: Emscripten build of `sc_compiler`

**Files:** Modify `native/wasm/build.sh` and `native/wasm/CMakeLists.txt` (or equivalent) to emit `packages/core/generated/screen_compiler.{mjs,wasm}` (committed with a source-hash `--check`, same rule as `engine.mjs` in the single-engine plan); create `packages/screen-compiler/` (TS wrapper): `compileSource(input: {sourcePath, target: Viewport, read: (path) => Uint8Array|null, pcStamps: true}): {ok, pack?: Uint8Array, diagnostics}`; registry embedded in the Emscripten build (binary `.screg`).
- [x] **Step 1: Failing bun test** `packages/screen-compiler/src/test/compile.test.ts`: compiles `demos/3d-printer/home.yaml` for `round-360`; resulting bytes are **byte-identical** to `sc-compile` output for the same input (golden file produced by Task 3.4's CLI in an ni-build job and committed under `packages/screen-compiler/src/test/golden/`).
- [x] **Step 2:** `bun test packages/screen-compiler`: FAIL (module missing).
- [x] **Step 3:** Build with `ni-build arm` running `bash native/wasm/build.sh --target screen-compiler` (add that target flag to the script; it sources `/data/emsdk/emsdk_env.sh`), copy the returned `screen_compiler.{mjs,wasm}` into `packages/core/generated/`, run `bash native/wasm/build.sh --check` (source-hash check) locally; implement the TS wrapper.
- [x] **Step 4:** `bun test packages/screen-compiler`: PASS (golden byte-identical). **Step 5:** [s] (SKIP: A15, no commits).

#### Task 5.2: `bun run screens:compile` and generators/build_sd_content produce packs

**Files:** Create `tools/screens-compile.ts` (Bun; same flags and JSONL as `sc-compile`, using the Emscripten build); `package.json` script `screens:compile`; modify `firmware/tools/build_sd_content.py` to call it for all board targets and to copy `data/system/` files (Phase 6) when present.
- [x] **Step 1: Failing test** `firmware/tests/tooling/test_build_sd_content.py::stages_packs_for_all_targets` (every source YAML has a pack per target; `FORMAT` present with the registry digest; packs have `pc_stamps`) and `::screens_compile_cli_matches_sc_compile` (same input → identical bytes).
- [x] **Step 2:** `python3 -m pytest firmware/tests/tooling/test_build_sd_content.py -q`: FAIL.
- [x] **Step 3:** Implement `tools/screens-compile.ts` (flags/JSONL identical to Task 3.4) and the `build_sd_content.py` call (`bun run screens:compile --src <stage> --out <stage> --all-board-targets --jsonl`; non-zero exit fails staging and prints the error lines).
- [x] **Step 4:** same pytest command: PASS; `bun run screens:compile --src demos-staged --out /media/arthur/tmp/smoothie-control-compiled-screens/cmp --all-board-targets` prints `summary` with `failed: 0`. **Step 5:** [s] (SKIP: A15, no commits).

#### Task 5.3: Browser editor writes YAML and packs to the SD folder

**Files:** Modify `web/src/application.ts:50-58` (request `readwrite` mode from `showDirectoryPicker`), `packages/browser-platform/src/content/directory_source.ts` (add `writeFile(path, bytes)` using `createWritable`), the browser screen edit flow (`screen_edit_service.ts`): after a save to an SD folder, compile with `packages/screen-compiler` for each `<target>` directory present under `data/screens/compiled/` (if none, for the currently previewed board's target) and write the packs; show diagnostics in the editor and do not write packs when compile fails (the YAML is still saved; the device will show the error).
- [x] **Step 1: Failing bun test** `packages/browser-platform/src/test/194-sd-folder-write-integration.test.ts` (in-memory FileSystemDirectoryHandle fake): save → YAML written; before the YAML write, existing packs for that source are deleted (same rule as §3.3); pack written for each existing target dir; broken YAML → diagnostics returned, YAML saved, no pack written.
- [x] **Step 2:** `bun run test:browser`: FAIL. **Step 3:** implement. **Step 4:** `bun run test:browser` and `bun x tsc --noEmit -p web`: PASS. **Step 5:** Real Chromium check (headless, `bun run web:dev` on a random port, NOT the default dev port): open a staged folder, edit a label, verify files on disk with `sc-compile`'s reader (decode → label present). **Step 6:** [s] (SKIP: A15, no commits).

### Phase 6: The compiler as a Wasm module on the device

#### Task 6.1: Build the compiler for wasm32 and audit its imports

**Files:** Create `native/compiler-wasm/CMakeLists.txt`, `native/compiler-wasm/entry.cpp` (exports of §3.8), `native/compiler-wasm/build.sh` (ni-build job: wasi-sdk sysroot pinned version recorded in the script; flags `-O2 -fno-exceptions` if Step 2 allows, `-ffp-contract=off`, `--export=memory`, `-Wl,--max-memory=<computed>`, `-z stack-size=262144`), install wasi-sdk on ni-vm if absent (record version and path in `docs/plan` progress log).
- [x] **Step 1:** Determine exception use: `rg -n "\bthrow\b|\btry\b" native/core/src` restricted to `sc_compiler` sources. If exceptions are used only for internal flow inside the compiler sources, convert those sites to `Result`/`Status` (coding standard: structured results). If conversion is larger than ~300 lines, instead enable WAMR exception handling for the system-tool profile (verify the classic interpreter supports it in 2.4.4 first; if it does not, conversion is mandatory).
- [x] **Step 2:** Build; dump imports with `wasm-objdump -x` (from wabt in the job). Expected: only `smoothie_compiler_v1.*` and a list of `wasi_snapshot_preview1.*` names. Record the exact list in §3.8 (edit this plan) and in `native/compiler-wasm/IMPORTS.md`. Record module size (must be ≤ 2 MiB; if larger, apply `-Oz`, `--gc-sections`, strip `iostream`/`locale` uses).
- [x] **Step 3:** Host-run the module under the WAMR host build (`native/plugins` Linux host already qualified) with a tiny C++ harness `native/compiler-wasm/host_run.cpp` implementing the imports over a directory: compile every demo screen; Expected: packs **byte-identical** to `sc-compile` output.
- [s] (SKIP: no commits; plan A15.) **Step 4:** Commit (build scripts + entry; the `.wasm` artifact is not committed, it is built per release and staged by `build_sd_content.py`; its SHA-256 is generated into `compiler_digest.hpp` by the firmware build, Task 6.3).

#### Task 6.2: `system_tool` admission profile and host imports

**Files:** Modify `native/plugins/src/module_inspector.cpp` (profile parameter: `plugin` (unchanged rules) or `system_tool` (allowed import modules `smoothie_compiler_v1` + the audited WASI list, limits §3.8)), `native/plugins/src/wamr_engine.cpp` (separate engine instance/arena for tools: `ToolRuntime` class, arena allocated on first job from PSRAM, freed after 30 s idle), create `native/plugins/src/compiler_imports.cpp` (import implementations, all bounds-checked against linear memory), tests `native/plugins/test/system_tool_cases.cpp`.
- [x] **Step 1: Failing tests:** `plugin_profile_still_rejects_wasi`; `system_tool_accepts_audited_imports_only` (a module importing `wasi_snapshot_preview1.path_open` is rejected); `source_read_out_of_bounds_traps_cleanly`; `digest_mismatch_rejected_before_instantiate`; `timeout_120s_aborts_job_and_frees_arena` (fake clock).
- [x] **Step 2:** Run the plugins host tests in an ni-build job (the existing Linux-host plugins qualification script under `native/plugins`; add `system_tool_cases.cpp` to it): FAIL.
- [x] **Step 3:** Implement. **Step 4:** same job: PASS, plus the existing plugin admission cases unchanged. **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 6.3: `WasmCompilerBackend`

**Files:** Create `firmware/components/sc_platform/storage/wasm_compiler_backend.cpp`; generated `include/sc_platform/compiler_digest.hpp` (firmware CMake step hashes the module built by Task 6.1's script in the same ni-build job and writes `kScreenCompilerSha256` and `kScreenCompilerFileName = "screen-compiler-v1.wasm"`); modify `composition.cpp` to choose `WasmCompilerBackend` when `CONFIG_SC_SCREEN_COMPILER_WASM=y` (new Kconfig, default y on S3 boards after Task 6.5 passes, n before).
- Missing or mismatching module on the card → every compile returns diagnostic `compiler_missing` ("Screen compiler not found on the SD card: copy data/system/screen-compiler-v1.wasm from the release") shown by the error screen.
- [x] **Step 1: Failing host test** `compile_service.test.cpp::wasm_backend_matches_native_backend` (both backends over the demo set → identical packs, module path from the Task 6.1 build artifact passed via env `SC_TEST_COMPILER_WASM`) and `missing_module_yields_compiler_missing_diagnostic`.
- [x] **Step 2:** `remote_validate.py host --task-dir <scratch> --suite compile-service`: FAIL. **Step 3:** implement. **Step 4:** same: PASS; `remote_validate.py target` for the round board builds with `CONFIG_SC_SCREEN_COMPILER_WASM=y` set in a test overlay. **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 6.4: Speed and memory gate on the device

- [x] **Step 1:** (partial, see progress log 2026-11-26) QEMU then round board (custody): compile the 5 largest demo screens with the Wasm backend; record wall time, peak PSRAM, arena size, and compare with `NativeCompilerBackend`.
- [x] **Step 2: Gate: FAILED** (progress log 2026-11-26; ladder not measured; native backend kept). largest screen ≤ 10 s on the round board and free PSRAM never below 1 MiB. Pass → Task 6.5. Fail → apply the ladder of §3.8 in order (fast interpreter, then AOT), re-measure after each; record each result. If all fail, stop Phase 6 here, keep `NativeCompilerBackend`, write the numbers in the progress log and tell the user (fallback documented in §8).

#### Task 6.5: Customization in the module and switch-over

**Files:** `native/compiler-wasm/entry.cpp` (`scc_customize`), `ContentEditService` (Task 1.6) uses the backend's `customize` when Wasm is active; Kconfig default `SC_SCREEN_COMPILER_WASM=y` for the S3 boards.
- [x] **Step 1: Failing test** `screen_edit.test.cpp::customize_via_wasm_equals_native` (lives in `compile_service.test.cpp`).
- [x] **Step 2-4:** FAIL → implement → PASS (Kconfig default stays `n`: the Task 6.4 gate failed). **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 6.6: Firmware drops the native compiler

**Files:** firmware links `sc_core_runtime` instead of `sc_core` (`firmware/components/sc_core/CMakeLists.txt` or the IDF component wrapper); remove `NativeCompilerBackend` from the firmware build when `SC_SCREEN_COMPILER_WASM=y`; remove `generated_registry` binary from firmware (the module reads `data/system/component-registry-v1.screg` through `registry_read`); remaining firmware screen-decode call sites (`composition.cpp:2347`, `interface_catalogue.cpp:177`) are changed: screen decodes go through `PackLoader`; `package.yaml`/`interface.yaml`/`config.yaml` keep the YAML reader with the metadata-only decoders (A3), so the catalogue never needs the compiler.
- [s] (SKIP: Task 6.4 gate failed; the firmware keeps the native compiler, plan §8.) **Step 1:** Link-map check: `nm` of the firmware ELF contains no symbols from `content_decode.cpp`, `components.cpp`, `template.cpp`, `registry_binary.cpp` (record list).
- [s] (SKIP: gate failed, see Step 1.) **Step 2:** 4 firmware builds; record app size vs Task 0.1 and vs Task 2.2.
- [s] (SKIP: gate failed.) **Step 3:** QEMU end-to-end (Task 4.8 Step 1 scenario) with the Wasm backend: PASS.
- [s] (SKIP: gate failed.) **Step 4:** CHANGELOG: Changed: screen compiler runs from the SD card (`data/system/`). Commit.

#### Task 6.7: Updates install the matching compiler and registry

**Files:** `firmware/main/sd_firmware.cpp` (SD firmware update), the HTTP/OTA update path under `firmware/components/sc_platform/update/` (`download.cpp`, `trust.cpp` transcript), `firmware/tools/build_sd_content.py`, release bundle layout doc in `documentation/interface-installation.md`.
- Update bundle = firmware image + `data/system/screen-compiler-v<ABI>.wasm` + `data/system/component-registry-v<ABI>.screg`; the detached signature transcript (`update/trust.cpp`) covers all three.
- Install order: write the two `data/system/` files with `ContentFiles::write_atomic` (origin `import`), verify their digests equal the new image's embedded `kScreenCompilerSha256`/`kRegistrySha256` (read from the image's app description extension written at build), then activate the image. Old files are kept under their own versioned names when the ABI differs (rollback keeps working); same-ABI files are replaced.
- [x] **Step 1: Failing host tests** `firmware_update.test.cpp::system_files_installed_before_activation`, `::digest_mismatch_aborts_before_activation`, `::rollback_image_still_finds_its_compiler` (old ABI file retained).
- [x] **Step 2:** `remote_validate.py host --suite firmware-update`: FAIL. **Step 3:** implement. **Step 4:** PASS (receipt `b449098121164f6d91b3552f8a6eec1c`). **Step 5:** QEMU: SD firmware update from an older build → after reboot, a screen edited before the update recompiles with the new module. **Step 6:** CHANGELOG (Changed: firmware updates also install the screen compiler). Commit.

### Phase 7: MTP replaces USB mass storage

#### Task 7.1: TinyUSB MTP availability

- [x] **Step 1:** In an ni-build job, inspect the managed component `espressif/tinyusb 0.21.0~2` for `src/class/mtp/mtp_device.c` and `CFG_TUD_MTP`. If present, record the API (`tud_mtp_*` callbacks) in this plan. If absent, find the first `espressif/tinyusb` release that contains it (component registry changelog), bump `firmware/components/sc_platform/idf_component.yml:9`, rebuild all 4 boards, rerun the existing USB/CDC host tests and the round board's rescue/supervise flow (`rescue_client.py supervise --seconds 60`, custody) before continuing. Record the version decision.

#### Task 7.2: MTP responder (host-testable core)

**Files:** Create `firmware/components/sc_platform/include/sc_platform/mtp_responder.hpp` (pure protocol logic over `ContentFiles`; no TinyUSB types), `firmware/components/sc_platform/system/mtp_usb.cpp` (TinyUSB glue), `firmware/tests/host/mtp_responder.test.cpp`, suite `mtp`.
**Interfaces:**
- Produces: `class MtpResponder { MtpResponder(ContentFiles&, Volume* flash); MtpReply handle(const MtpCommand&); Status data_in(std::span<const uint8_t>); std::optional<std::span<const uint8_t>> data_out(size_t max); std::vector<MtpEvent> drain_events(); }` with operations: OpenSession, CloseSession, GetDeviceInfo, GetStorageIDs, GetStorageInfo, GetObjectHandles, GetObjectInfo, GetObject, GetPartialObject, SendObjectInfo, SendObject, DeleteObject, MoveObject, GetObjectPropsSupported, GetObjectPropValue/SetObjectPropValue (ObjectFileName, ObjectSize, DateModified). Storage IDs per §3.10.
- [x] **Step 1: Failing tests:**
  - `send_object_publishes_atomically_and_emits_one_written_event_origin_mtp`.
  - `cancelled_send_object_publishes_nothing`.
  - `delete_folder_emits_directory_removed`.
  - `rename_via_object_filename_emits_rename_pair`.
  - `handles_reset_on_volume_reset`.
  - `device_write_queues_object_added_event_when_session_open`.
  - `send_object_into_compiled_is_allowed_and_invalidates_source_key` (integration with `CheckedSet`).
  - `checked_set_survives_session_except_touched_files` (mark 3 files, MTP-write 1 → 2 still contained).
- [x] **Step 2-4:** FAIL → implement → PASS. **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 7.3: USB composite CDC + MTP on round, bar and 2.41

**Files:** Modify `firmware/components/sc_platform/system/usb_device.cpp:215-258` (descriptors: CDC + MTP, remove MSC), `include/tusb_config.h` (`CFG_TUD_MSC 0`, `CFG_TUD_MTP 1`, buffer sizes), `firmware/Kconfig.projbuild` (`SC_USB_COMPOSITE` help text; enable on bar and 2.41: `sdkconfig.waveshare-349-bar.defaults:7`, `sdkconfig.waveshare-241-amoled.defaults:7` — exact file names from `ls firmware/sdkconfig.*`), CrowPanel unchanged (off).
- [x] **Step 1:** Build all 4 boards. **Step 2 (round board, custody, flash via `rescue_client.py`):** Linux host: `mtp-detect`, `gio mount -l` / `gio list mtp://...`; copy a YAML in, edit it, delete a file, create a folder; device log shows one `ChangeEvent` per action with origin `mtp`; the displayed screen reloads after an edit; `storage status` shows checked-set entries for untouched files retained. Rescue/supervise flow still works (`rescue_client.py supervise --seconds 60`). **Step 3 (bar and 2.41, custody each) — Needs the user present:** before flashing the TinyUSB build on either board, confirm with the user that they can press BOOT/RESET (or that a rescue path has been provisioned for that board); then flash, run the same MTP checks, and verify re-flashing works via manual download mode before releasing the board. If the user is not available, build both images, mark the physical bar/2.41 MTP checks "unverified: needs user for BOOT/RESET", leave the boards on their current firmware, and continue with Task 7.4 for the round board only (keep MSC-free code paths compiled for all three). **Step 4:** Windows/macOS: unverified unless the user tests; note it. **Step 5:** [s] (SKIP: no commits; plan A15.)

#### Task 7.4: Delete MSC

**Files:** Delete `firmware/components/sc_platform/storage/usb_storage.cpp` (202), `include/sc_platform/usb_storage.hpp`, `usb_blocks` code, the friend declarations in `storage.hpp` (`Volume`), the debug command `storage sd|flash host|host-readonly|app` (`system/debug.cpp:255-258`), tests `usb_storage_backend` (+ fakes), `usb_storage_source`, `firmware/tests/host/usb_storage.sh`; allowlist entry `usb_storage.cpp`.
- [x] **Step 1:** `check_sd_writes.py` with an empty legacy allowlist: PASS. **Step 2:** full host run + 4 builds: PASS. **Step 3:** [s] (SKIP: no commits; plan A15.)

#### Task 7.5: MTP events for device-side changes (nice-to-have, do after 7.4)
- [x] **Step 1:** Wire `MtpResponder::drain_events` to `tud_mtp_event_send`; test on the round board that a file manager shows a newly compiled pack without manual refresh (gvfs). If gvfs ignores events, record and keep the code (harmless). Commit.

#### Task 7.6: Docs for MTP
- [x] **Step 1:** `documentation/interface-installation.md` (copying interfaces over MTP on Linux/Windows/macOS; card reader on CrowPanel), `docs/esp32-debug-interface.md` (remove MSC handoff, maintenance-mode storage handoff text; describe MTP), project `CLAUDE.md` lines mentioning "two mass-storage volumes" and "storage handoff requires maintenance mode" → MTP wording, CHANGELOG (Changed: USB file access is MTP; Removed: USB mass storage). Commit.

### Phase 8: Cleanup, measurement, documentation

#### Task 8.1: Remove dead code and Kconfig
- [x] **Step 1:** `rg` for symbols of every deleted file/class from Phases 1, 4, 7; remove leftovers; remove unused Kconfig options; `check_sd_writes.py` PASS; full host + native + bun + tooling suites PASS; 4 firmware builds. Commit `[s]` (SKIP: A15).

#### Task 8.2: Architecture documentation
- [x] **Step 1:** Create `documentation/screen-files-and-compilation.md` (public): SD layout §3.1, what users may edit, what `compiled/` is, that deleting it is safe, the compile-on-device behaviour, error screen, MTP/card reader, `bun run screens:compile` and `sc-compile`. Link it from `README.md` (follow `~/.claude/docs/readme-file-guide.md`). Update `firmware/docs/integration.md` ("Idle-time content work" → background checker). Record the architecture decision in the project's architecture doc (`docs/implementation/01-shared-content-runtime.md`). Commit `[s]` (SKIP: A15).

#### Task 8.3: Plan hygiene
- [x] **Step 1:** Mark `docs/per-size-screen-files-plan.md` with a note: variant pruning now happens at compile time per target; per-size files remain an authoring choice. Add a line in `docs/TODO.md` pointing at this plan's status. Commit `[s]` (SKIP: A15).

#### Task 8.4: Final measurements and size report
- [ ] (partial: sizes and stack settings reported; peak heap and board timings unverified) **Step 1:** Repeat Task 0.1 Steps 1-3 with identical settings. Report per board and per build type (optimized, debug): app flash bytes, static RAM (DRAM/IRAM), peak heap during navigation, main task stack setting, first-visit time (compile), cold-pack time (stamp check), warm time (checked bit), each with signed differences in bytes/ms versus the baseline and the baseline's git revision and receipts.
- [x] **Step 2:** Write the report into the progress log below and the CHANGELOG entry's details. Commit `[s]` (SKIP: A15).

#### Task 8.5: Migrate the CrowPanel 5-inch board's content (user request 2026-11-20)

- [ ] **Step 1:** Reserve the board: `ilium resource reserve <agent> esp32-s3-5inch <duration>`; flash the final firmware (CrowPanel route: CH340 UART).
- [ ] **Step 2:** Build the content locally: `migrate_sd_layout.py` logic applied to the board's current interfaces + `bun run screens:compile --target rect-800x480` + `data/system/` compiler and registry files.
- [ ] **Step 3:** Transfer over Wi-Fi (web console `POST /api/cmd` shell commands / HTTP upload), which is much faster than USB serial; use serial only as a fallback. Old `interfaces/`, `revisions/`, `selection.*`, `sc-platform/`, `.smoothie-screen-cache-*` are listed and left in place unless the user asks to delete them.
- [ ] **Step 4:** Verify on the device: the catalogue lists the interfaces; screens open from packs (`storage status`: `stamp_hits`/`bit_hits` rise, no compiles on second visits); a hand edit via the web console recompiles and live-reloads; a broken YAML shows the error screen with Back. Screenshot evidence in scratch. Release custody.

### Phase 9 (gated, optional): binding bytecode and zero-copy packs

Start only if Task 8.4 shows (a) `parse_binding`/`BindingCache` above 10% of frame time on any board, or (b) decoded `ScreenDefinition` heap above 25% of free internal RAM on any board. Otherwise record "not needed" and stop.

#### Task 9.1: Compile bindings to bytecode
- Pack format version 2 (`kCompilerAbi` 2): binding strings replaced by a per-pack bytecode array (stack machine over the existing evaluator's operations: literal, path lookup, comparison, boolean ops, arithmetic, function call by id); the runtime evaluator gains `evaluate_bytecode`; `parse_binding` remains only in the compiler. Tests: every binding in the demo set evaluates identically through bytecode and through the string evaluator over the existing runtime trace fixtures.

#### Task 9.2: Zero-copy pack views
- The runtime reads node records directly from the pack arena (`PackView`), replacing `ScreenDefinition` construction for screens; requires the layout code to accept a view interface. Parity: identical trace output for all runtime fixtures. Measure heap and open time; keep only if it improves the gate metric by ≥ 30%.

---

## 7. Definition of done

- No revision code remains (`rg` check of Task 1.11 Step 3 clean); SD content is `data/screens/src/<interface>/` folders; interfaces selectable; NVS `v2:` selection.
- Every write under `/sd` and `/flash` goes through `ContentFiles` (`check_sd_writes.py` with an empty legacy allowlist).
- Screens open from packs; after the first check, re-opening a screen performs zero source reads and zero stats until a change event or volume reset; stamp-equal files are verified without reads; the background checker deep-verifies continuously when idle.
- The device compiles stale/missing packs with the Wasm compiler module from `data/system/` (or, if the Phase 6 gate failed, with the native backend, documented); errors show file/line/column on screen; no crash, no rescue latch.
- PC tools (`sc-compile`, `bun run screens:compile`, `build_sd_content.py`) and the browser editor write YAML + packs; packs are byte-identical across native, Emscripten and device Wasm builds.
- MTP works on round, bar and 2.41 (Linux verified; Windows/macOS marked unverified unless tested); MSC is gone; CrowPanel unchanged except plain folders.
- All host, native, bun and tooling suites pass; 4 S3 firmware builds pass; QEMU scenario passes; round-board scenario passes (or is marked unverified with reason).
- Firmware updates install the matching compiler module and registry before activation (Task 6.7).
- Docs, `CHANGELOG.md`, project `CLAUDE.md` wording updated; final size report delivered.

## 8. Risks and fallbacks

| Risk | Detection | Fallback |
|---|---|---|
| WAMR classic interpreter too slow for the compiler | Task 6.4 gate | fast interpreter → AOT → keep native backend in firmware |
| Compiler module needs more PSRAM than free on CrowPanel (800x480 framebuffers) | Task 6.4 peak PSRAM | lower `max-memory`, compile one variant at a time, or allow compile only when the display is idle and release caches first |
| TinyUSB component lacks MTP | Task 7.1 | bump `espressif/tinyusb`; if no release has it, vendor upstream TinyUSB MTP class into `firmware/components/` with its license |
| PC time-zone vs device stamp mismatch | expected | `stamp_origin=pc` → one hash, then restamp (§3.9) |
| Same-size same-time hand edit | expected (U7) | deep background pass |
| Card swapped on CrowPanel with no card-detect | Task 4.5 | volume serial check at each rotation; plus reboot |
| A plugin or future code writes SD without `ContentFiles` | `check_sd_writes.py` in the host test run | test failure blocks the change |
| Firmware updated without the SD `data/system/` files (or the reverse) | Task 4.3 tests, Task 6.7 | fresh packs still load; clear `compiler_missing` error; updates install the files before activation |
| Bar and 2.41 lose automatic USB flashing after switching to TinyUSB | Task 7.3 | user present for BOOT/RESET, or provision a rescue path first; otherwise leave them on current firmware |
| Other agents' concurrent edits in `composition.cpp`, `contracts.hpp`, `native/core` | merge conflicts | read before edit, small hunks, never revert others |
| Contract rename (Task 1.1) breaks the single-engine Wasm plan's in-progress work | bun/native failures in `native/wasm` | coordinate via `ilium chat`; apply the rename to `native/wasm` in the same task |

## 9. Progress log

- 2026-11-20: plan written from the design conversation; code facts verified by three read-only mapping passes (screen pipeline; Wasm/storage/USB/FAT/boards; revision consumers). Not started.
- 2026-11-20: review pass added: packs deleted before their source changes (reset safety with RTC-less constant mtimes), registry/compiler digests in pack headers and `FORMAT`, firmware/SD version skew behaviour and Task 6.7, bar/2.41 USB flashing gate, checked-set eviction = clear root, Phase 1 ordering (deprecated methods deleted in Task 1.11), metadata YAML stays on device (A3). Thin areas left intentionally: Phase 9 (gated, optional) and the SCPK body's field-by-field record layout, which Task 3.1 fixes from `contracts.hpp` declaration order.
- 2026-11-20: Task 1.1 rename applied to 189 files (contracts, both cores, firmware, browser, web, sdk, desktop, 108 component fixtures); `tsc` and `check:browser` pass; engine rebuild + native qualification dispatched. `previous_revision` fields stay until Tasks 1.5/1.6 delete their structures.
- 2026-11-20: Task 1.2 done. `ContentFiles` (+ pure `content_layout.hpp` path rules shared with later tasks) passes the `content-files` host suite under ASan/UBSan (11 groups incl. pack-before-source with injected fault). `check_sd_writes.py` (JSONL, declaration-aware) passes 6 tooling tests; suite `sd-writes` added to `run.sh` "all". Correction: `content.cpp`, `screen_edit.cpp` and `host_services.cpp` write only through `RevisionStore`, so the legacy allowlist is revisions.cpp (1.3), sd_shell.hpp + sd_font_files.cpp (1.8), screen_cache_files.cpp (4.7), usb_storage.cpp (7.4). `volume_serial` on device is supplied by the RootAccess owner (`Volume`, Task 1.3) rather than inside ContentFiles.
- 2026-11-20: Task 1.3 implemented, verification pending (full host suite). Deviations: revision methods are marked with "removed in Task 1.11" comments, not `[[deprecated]]` (`-Werror` would fail builds); one `Volume` serves both roots (`with_root` for SD, `with_flash_root` for `/flash`, refused until `usb_storage_initialize` mounts it) instead of a separate `Volume* flash`; the device volume serial is derived from the SD CID (host: mount generation); `write_root_file` stays until Task 1.8, which must keep a `config.yaml` recovery path because the new temp name `.name.sc-tmp-N` differs from the legacy `.tmp`. Review fixes: `Volume` clears its content hooks in its destructor and `ContentFiles` unregisters itself on destruction; session append/flush/abort run under the root guard; USB SD handoff refuses `storage_busy` while a write session is open and notifies `ContentFiles` of the ownership change after the locks are released. Tasks 1.4 and 1.5 are merged for the composition part (no buildable midpoint); leaf parts land first with their own suites, and the coordinator/contract deletion in both cores (from Task 1.10) moves into the same step.
- 2026-11-20: Task 1.1 verified. ni-build job (engine rebuild + native qualification + bun): all 14 native suites pass and 1767 bun tests pass; the rebuilt `engine.mjs` was written back to `packages/core/generated/`. The only 6 failures are in `210-engine-differential.test.ts`, an untracked file another agent is adding (native and TS error messages differ); they predate this work and are left to that agent. Commit steps throughout this plan are skipped: the work stays uncommitted (A15).
- 2026-11-20: Tasks 1.4/1.5 Stage A implemented in the firmware, verification pending (catalogue + interfaces host suites, round S3 target build, QEMU boot). Boot = `InterfaceCatalogue::scan` → `boot_candidates(entries, stored, pending_switch, builtin)` → one `InterfaceBootTrial` attempt per candidate (`start_next_interface` / `interface_loaded` / `boot_attempt_ended` in `composition.cpp`); success = first flushed frame of that interface. Reads go through `prepare_read` (scheduler) + `read_interface` (worker): folder ids read by plain path via `ContentFiles` and hash the bytes (asset cache keys, plugin trust per A11); `builtin:demo` reads the embedded files; legacy revision ids from the old import protocol keep their manifest check until Task 1.7. `Audio::play` takes a reader function; preference targets list folder YAML by walking `src/<folder>/` and `src/shared/`. Plan corrections: (1) switching is restart-based: choosing writes NVS `interface_trial="v2:<previous>"` then `interface="v2:<new>"` and restarts; a pending switch that fails or is not displayed in 10 s restores the previous id and opens the chooser (the CrowPanel PSRAM cannot hold two interfaces, so the in-place trial is gone); (2) folder grammar = core interface id rule, file `interface_folders.cpp`, `Status` instead of `ScError`; (3) coordinator deletions (`PackageBegin`, `packages.cpp`, `route(PackageEffect)`) move to Tasks 1.7/1.10 because the import path still uses them; (4) `BackgroundContentWork` (prefetch, SD screen cache, deferred validation) is no longer started: it keys content by manifest hashes. Screen-open latency regresses until compiled packs (Phase 4); (5) the SD staging layout change of Task 1.9 (`build_sd_content.py` writes `data/screens/src/<name>/` + `src/shared/`, copies `interface.yaml`; the emulator stage keeps only `demo` + `universal-small` and writes no `selection.1`) is pulled forward because the new firmware reads only `data/screens/src/`; (6) `edited_screen_without_manifest_update_loads` lives in `interface_catalogue.test.cpp`: `interactions.test.cpp` only covers renderer dialogs and cannot drive the composition.

- 2026-11-20: Tasks 1.3, 1.4 and 1.5 verified. Host suites `volume`, `catalogue` and `interfaces` pass (30 boot-trial checks), round S3 target build passes, and the QEMU boot (`remote_validate.py emulate`) shows the SD `demo` folder's home screen from `data/screens/src/demo`. Corrections: (7) the 10 s first-display timeout only reverts a pending switch (a newly chosen interface); at an ordinary boot a slow first screen is kept (QEMU needed more than 10 s), (8) a core `Diagnostic` before the first screen of an attempt counts as that attempt's failure (accepted risk: a benign diagnostic during the first load also fails it), (9) `volume.test.cpp` expected a remount right after card removal; removal invalidates the session (`content_volume_changed` or `storage_unavailable`) and a remount needs an explicit unmount, (10) other fixes found on the way: `native/core/src/layout.cpp` lacked `<cstdlib>` for `std::strtod` (Emscripten build), `target_job.py` reuses the verified ni-vm copy of `libslirp0` because archive.ubuntu.com returns 403 from ni-vm. Full host run after these fixes is rerun with Task 1.6.
- 2026-11-20: Task 1.6 implemented, verification pending. `ContentEditService` (`screen_edit.hpp/.cpp`) edits `data/screens/src/<folder>/<path>` in place through `ContentFiles`: `<path>.bak` then the source, origin `editor`; built-in content, metadata files and paths outside `src/` are refused; `replace_source(..., restore_on_failure)` writes the backup back when the compile hook fails. Corrections: (1) `EditOutcome.compile` is `std::optional<Status>` from an injected compile hook (no `CompileResult` type exists before Phase 3); (2) `ScreenEditCommit` = `{interface_id, path, bytes, changed}` where `interface_id` is the interface now holding the edit: the device returns the same folder id (in-place), the browser still returns a new working revision until Task 1.10/Phase 5, and the engine switches to it; the engine now rejects an unchanged commit naming another interface and any commit whose screen or interface moved; (3) tests live in the catalogue host suite (`interface_catalogue.test.cpp`), like Task 1.5's; the old revision edit test in `revision_store.test.cpp` is deleted; (4) legacy revision interfaces are no longer editable on the device (`edit_unavailable`). Wasm engine rebuilt; engine bun tests and the browser edit-service test pass.
- 2026-11-20: Task 1.6 verified: catalogue host suite passes with the three edit tests; round S3 target build passes; native qualification C++ suites pass; engine bun tests pass after the Wasm rebuild.
- 2026-11-20: Task 1.7 implemented, verification pending (`host-all-6`, `round-build-7`; Python client and rescue-client tests pass locally, 69 tests). `FolderImport` (`content_update.hpp`, `update/content.cpp`) writes `data/screens/src/.incoming-<folder>/` through `ContentFiles` (origin `import`), checks `package.yaml` + `interface.yaml` (id = folder; skipped for `shared`) at publish, moves an existing folder to `.trash-<folder>-<n>`, renames, then removes the trash; any write error discards the upload. Corrections: (1) `import_command_controller.hpp`, `import_operation_ledger.hpp`, `import_fingerprint.hpp` and their tests (`import_wire`, `import_controller`) stay: they carry the retry/acknowledgement protocol and the font uploads still use them; `import_identity.hpp` stays while `Volume` keeps its revision staging methods (dead now, removed with `revision_store.test.cpp` in Task 1.11); (2) `PackageDownloader` (`download.hpp/.cpp`) is deleted rather than modified: its only caller was the host-admin `download_content`, which had no callers; the dead host-admin import entry points (`begin_content_import`, `import_chunk`, `finish_content_import`, `ImportFinished`) and the `ManifestDecoder` wiring are deleted with it; (3) after a successful serial publish the worker rescans the catalogue and posts `InterfacesRescanned`, so the chooser lists the new folder without a restart; (4) the folder tests live in `folder_import.test.cpp` and run in the `catalogue` host suite (including the serial session and font/folder isolation cases from the deleted `content_import.test.cpp`); (5) `rescue_client.py` no longer forwards `storage-measure`; `sd_import_client.py upload` takes `--folder NAME=DIR` / `--staged-root` (staged `data/screens/src/*`); `target_job.py`'s emulated SD upload check now covers create, whole-folder replace, a 128-file folder and invalid-metadata rejection.
- 2026-11-20: Task 1.8 implemented, verification pending (`host-all-7`, `font-files-2`, `round-build-9`). `SdShell` takes `ContentFiles&` and does every read and write through it (no mount-root runner); origin `shell` for the serial console, `web` while `debug_remote_command` runs a web-console line (`debug_command_from_web()`). `fs put` streams into a `ContentWriteSession` committed on `fs close` or the next non-put command; it must start at 0 and stay contiguous (`ERR offset`), a resent last chunk is acknowledged without a second write; multi-slice `fs cp` commits after its last slice. `SdFontFileStore(ContentFiles&)` streams the upload into one session, commits it to the hidden `.sc-font-<id>.tmp`, verifies digest and structure through `read_range`, renames into place (origin `fonts`) and removes the staging file on every outcome; `FontImportStore::discard()` lets `FontImportSession::abort` drop the unpublished temp. `config.yaml` saves use `write_atomic` (origin `config`). Allowlist now: `content_files.cpp`, `volume.cpp` (revision staging writers, removed in Task 1.11), `screen_cache_files.cpp`, `usb_storage.cpp`; `check_sd_writes.py` reports 0 violations. Corrections: (1) missing paths still answer `ERR missing` (not `ERR content_not_found`) because `ShellText` and both clients already map it; the `--machine` test asserts `rm /nope` → `ERR missing` against the real shell; (2) composition.cpp line numbers differed (shell construction ~603, font store ~597); (3) adding `content_files.hpp` to `content_update.hpp` (Task 1.7) exposed the `ContentPath` name clash in five legacy cache headers (`background_content_work`, `content_bytes_cache`, `content_prefetcher`, `deferred_package_validation`, `screen_cache_delivery`), now qualified as `smoothie_control::ContentPath` until Task 4.7 deletes them; `import_path_assembly.hpp` now includes `core.hpp` itself.
- 2026-11-20: Task 1.9 done and verified locally (200 tooling tests pass, 1 skipped; staged tree of 12 interfaces + shared + 9 fonts audits with 0 errors over 1,948 YAML files; no `sha256`/`byte_length` left in any `package.yaml`). `migrate_sd_layout.py` converts old cards (dry run by default, `--apply`; also sets `interface.yaml` `id` of `imported-<hex>` folders to the folder name, because the catalogue requires id == folder; never overwrites an existing target). Generators emit metadata-only `package.yaml`, regenerated by running them; `demos/c6-compact` has no generator and was stripped with `migrate_sd_layout.strip_files_list` (no other C6 work). The content rule (folder minus dot-names, `source/`, `tests/`, `__pycache__/`, `*.py`, `*.pyc`, `*.md`) lives in the new `firmware/tools/content_tree.py`, used by `build_sd_content.py`, `embed_demo.py` and `audit_sd_links.py`. `sync_gesture_manifests.py` and its test are deleted. Corrections: `target_job.py` already wrote no `selection.1`; `build_sd_content.py` never handled `config.yaml`; `--publish-fonts` now takes the card root; `--isolated`/`--publish-card`/`--revision` removed; `stage_interface_fixture.py` also adapted; tooling tests run with `unittest discover -s firmware/tests/tooling` (not pytest, not `-t .`) and need a scratch folder marked `.scratch-reaper`. Remote suites `folder-import-*` (renamed from `sd-import-*`) and C++ consumers of the embed output are verified with the Task 1.11 full run.
- 2026-11-20: Task 1.11 Step 0 implemented in the firmware, verification pending (`host-all-8`, `round-build-10`). `Volume` keeps only mount/unmount/root access/`read_root_file`/`removed`; the revision, selection, screen-cache and demo methods are gone, with the coordinator wiring, activation/publication/adoption, revision pins and legacy manifest reads in `composition.cpp`, `deferred_package_validation.hpp`, `background_content_work.hpp`, the six Task 1.3 headers, `storage/interface_catalogue.cpp` and the tests `revision_store`, `interface_preference`, `deferred_package_validation`, `background_content_work`, `demo_admission`. New `builtin_content.hpp/.cpp` reads the embedded demo (path rule, exact case, limit, cancellation, decompression, SHA256 check). Kept: plugin starts are still refused with `package_unavailable` until compiled packs carry module digests (Phase 4; behaviour unchanged, the manifest table was always empty); the prefetcher/screen-cache headers (Task 4.7); the native coordinator and `builtin_revision()` until the browser stops using them (after Task 1.10). Left for Task 8 cleanup: Kconfig `SC_PREFETCH_*`, `SC_VALIDATION_QUIET_MS`, `SC_DEFERRED_PACKAGE_VALIDATION` are unused; `remote_validate.py` still ships the now-unused `stage_interface_fixture.py`. `check_import_stack.py` now budgets `ContentFiles::commit_session(` (1,024 bytes, not yet checked against a real stack report).
- 2026-11-20: Task 1.10 done and verified: `bun run test:browser` 373/373 pass; `bun test packages/core` 1,565 pass, 4 fail only because they require the remote native qualification route (060, 088, 090, 091); `bun run check:browser` (vue-tsc) exit 0; `bun run web:build` exit 0; no `package_revision|activation_coordinator|package_validator|manifest_decoder` hits. Browser stores plain files in Dexie v2 `content_files` keyed `[interface_id+path]` (old tables dropped; migration test 193); catalogue, interface ids and `choose_interface` mirror the C++ rules; edits rewrite the stored file. Corrections: `packages/core/src/packages/*` and `content/manifest_decoder.ts` did not exist as described (`decode_package_metadata` was already in the Wasm engine, now exported); HTTP directory sources cannot list files, so the browser stores `package.yaml` and fetches other files on first use; a `browser:` root covers picked-file and URL imports; built-in web families are `builtin:<family>`; whole-interface import is bounded to two minutes; edit-conflict detection is gone (edits apply in order). Also fixed: the Wasm runtime omits `theme_tokens` from render frames and the TS wrapper never reattached them (test 183); `EngineRuntime` now reattaches the last accepted theme. Test 170 followed another agent's scrolling Wi-Fi list (no page button; write order not part of the contract). The coordinator/manifest contract types, `decode_manifest`, `create_package_coordinator` and their Wasm handlers are removed separately (needs a Wasm rebuild).
- 2026-11-20: Engine package coordinator and manifest inventory removed (Task 1.5 deferred part, Task 1.11): `packages.cpp`, `manifest_encode.cpp`, `decode_manifest`, the coordinator contract types, Wasm `package_*`/`decode_manifest` handlers, TS wrappers, test 040, `contracts/fixtures/activation-v0.1.json`, two coordinator-only prefetch cases; `contracts/schema/package.schema.json` no longer requires `files`. Kept: `PackageManifest` (only unused `firmware/main/accounting.hpp` `accounting::manifest`, remove with it) and `FileRecord` (test-only prefetcher/screen-cache headers, Task 4.7). Package-wide reference checks are gone until the compiler (Phase 3). Verified: Wasm rebuild `e1a71061f48b4fbc81ac3bd38c389e9d` installed in `packages/core/generated` (source hash matches); native qualification `native-qual-2` passed (676 parity fixtures, cross-language traces); Wasm conformance `wasm-conf-2` passed; round S3 `--debug-usb` target build `7cb7c6328a3a485183468443bf052f74` passed; `bun test packages/core` 1,556 pass, 4 remote-only fail locally (pass in native qualification); `tsc` and `check:browser` exit 0. Environment: ni-vm `/data/emsdk` had been deleted by a `/data` cleanup at 11:32; reinstalled Emscripten 7.0.0 there. `native/wasm/conformance.sh` now marks its output folder CommonJS (the repository `package.json` is `type: module`).
- 2026-11-20: Tasks 1.7 and 1.8 verified by full host suite `host-all-7` (exit 0; snapshot before the Task 1.11 Step 0 deletion). Corrections: the Task 1.8 tests are assertion blocks in `sd_shell.test.cpp` (written/rename-pair events with shell origin), not separately named functions; `rm` of a missing path keeps the shell's existing `ERR missing` code (`content_not_found` is the `ContentFiles` status, covered in `content_files.test.cpp`). Allowlist `firmware/tests/tooling/sd_write_allowlist.txt` holds `content_files.cpp` plus the two legacy writers named in the plan.
- 2026-11-20: Task 1.11 Steps 0, 1, 3 verified (Step 2 QEMU scenario pending). Full host `--suite all` `251c9b60dffe47bb859f3308eb45d8c5` exit 0 on a tree containing Step 0, the coordinator removal and Phase 2 (fix included: `usb_storage.cpp` now includes `sc_platform/builtin_demo.hpp`, previously reached through a deleted header); sanitized native qualification `dd48f0d792504666b8ddd0758b564c18` passed (TS shared-runtime 1,560/0); `bun run test:browser` 373/0 after the Wasm rebuild; tooling unittest 200 OK (1 skipped). Step 3 `rg`: remaining hits are intentional (dated `firmware/docs/latency-final-report.md`, an unrelated local `Operation publication` in `platform_primitives.test.cpp`, migrate-tool tests).
- 2026-11-20: Phase 2 done (Tasks 2.1, 2.2; commit steps skipped, A15). Binary registry `contracts/components/out/component-registry.screg` (418,920 bytes) embedded as `component_registry.bin.inc`; C++ `registry_binary.{hpp,cpp}` decodes a kind on first use into an LRU cache (64 kinds / 512 KiB); `registry_json.{hpp,cpp}` serves browser/tests; `components:check` detects stale binaries. Five cases in `registry_binary_cases.cpp` (every_kind_equals_json_registry, unknown_kind_returns_null, corrupt_offsets_fail_closed, kind_decoded_once_across_two_screen_decodes, cache_evicts_least_recently_used). Receipts: sanitized native `dd48f0d7…`, Wasm conformance `ebfb5453…`, Wasm build `53ce662a…`, host all `251c9b60…`, catalogue `ba7cf84c…`, round optimized target `29ae55b4c8bc42cca374cf5d376abe76`. Size: app .bin −448,784 bytes and `.flash.rodata` −456,640 vs round-build-12 (Phase 1 tree); static RAM +80 bytes. Corrections: the registry API is `contains`/`lookup` (no JSON text from a binary registry); `ComponentDefinition` is an alias of the JSON value type; the `.screg` digest is `kBinarySha256` (`kRegistrySha256` already names the canonical-JSON digest pinned by fixtures); the JSON `component_registry.inc` stays as test reference only; decode-once test is in `registry_binary_cases.cpp`; `core-conformance` is not a remote_validate suite (runs inside `host --suite all`); no failing-first run was captured (first remote failures were missing includes). Follow-up: cap the decoder's reservation for a corrupt array count (needs a Wasm rebuild; batch with Phase 3).
- 2026-11-20: Tasks 3.1 and 3.2 done (commit steps skipped, A15). SCPK codec `screen_pack.hpp/.cpp` (+ `varint.hpp`, `sha256.cpp`, `compiled_document.cpp` touch-ups); cases `screen_pack_cases.cpp` 10/10 (round trip of all 1,901 fixture screens and 15 themes: 67,441,506 bytes of YAML -> 7,087,549 bytes of packs, largest pack 20,494 bytes; 1,354 damaged-body packs with valid digest rejected, 245 decoded, no crash). Sanitized native qualification `e7998a98056b457cb7a4b6bbbcee872f` passed (conformance 262/262, binary registry 6/6, screen pack 10/10); Wasm rebuild `63244e9d123b413d832a6d7b2005734a` installed, conformance `45b44bffef134f3caa94850727290f19` passed; host `--suite all` `d215455014cd4922881f2cafd9788d7c` exit 0 (32 suites). Fuzz job `a494d2f11c554bfca7596719ba47950d` (clang++-21, ASan+UBSan+LSan, 600 s per decoder, 233 seeds): zero crashes/leaks/timeouts/OOM; `read_pack_header` 6,520 exec/s, `decode_screen_pack` 2,009, `decode_theme_pack` 1,550. Phase 2 follow-up done: the binary registry caps its reservation for a corrupt array count (case in `registry_binary_cases.cpp`). Corrections: `ThemeDefinition` is an alias of `ThemeTokens`; reading the header needs the input to reach `body_offset` (string table included); the body digest covers string table plus body; `restamp_pack` accepts only dependency paths already in the pack and sets origin "device"; the library kind is header-only until Task 3.3; `NodeWidget::outlet` and `ScreenDefinition::frame` (added concurrently to the contracts) are in the codec field lists; `kCompilerAbi` must be bumped when contracts change; `firmware/components/sc_core/CMakeLists.txt` keeps its own source list (unchanged). Risks: a hand-made pack with a valid digest skips `validate_screen`; nesting up to 4x `max_depth` uses stack on the ESP32. Firmware target build for this change was not verified by the worker (stopped at the `mtp` name clash in `usb_device.cpp`, since fixed by the Phase 7 worker); the Phase 7 final builds compile the tree including `screen_pack.cpp`.
- 2026-11-20: Phase 7 done (Tasks 7.1-7.6; commits skipped, A15). Round, bar and 2.41 now use CDC + MTP; USB mass storage, `storage ... host|app` commands and `rescue_client.py --allow-sd-write` removed. Receipts: round `7cef9f3edad747d7a4d70813c6310fd7` (4,772,080 bytes), bar `1b194cc39e00446cbdc57655ca7330a1`, 2.41 `530fe2b621474575846a1f4985b3b07d`, CrowPanel `53b3afd8482b457bb80ef2164f9f69df`, host `--suite all` `bc165e77185946b8b505980f71153bb4`, host `--suite debug` `7ccba69f11ab4398a839f5d30b10aaf5`; tooling 200 pass/1 skipped. Physical (round panel only, custody released, runs normal firmware): gio round-trips matched SHA256 for 0, 10, 4,084, 4,085, 8,180, 65,524 and 1,000,003 bytes; rename/delete worked; 0 MTP errors in 1,060 transactions; `reboot rescue` works. A first run found a bug (an upload filling the 4096-byte USB buffer was dropped); fixed in `mtp_out_transfer.hpp` with 9 host cases (not seen failing first). Also fixed: debug console treated `reboot rescue|download` as file-shell commands. UNVERIFIED: bar and 2.41 flashed/physical (need the user for BOOT/RESET); copying INTO the interface-flash storage (only listed); device-to-host MTP events (7.5, wired, never seen); host cancelling mid-upload; Windows/macOS; `SC_DIAG_USB_SD_ONLY` not built. Corrections: responder API uses `MtpVolumes`, refuses unknown upload size with 0xA809; USB glue is in `usb_device.cpp` (not `mtp_usb.cpp`); `CheckedSet` does not exist (tests use substitutes); an empty SD-write allowlist (7.4) is impossible until `screen_cache_files.cpp` (Task 4.7) is gone; no `--machine` case needed (`storage` is a debug-console command). Risks: file writes run in USB callbacks on an 8 KiB USB task stack; on bar/2.41 the console is UART0-only, so early logs are invisible over USB. Proposed CLAUDE.md wording (not applied): replace 'plus the two mass-storage volumes' and 'storage handoff requires maintenance mode' with 'plus MTP file access (SD card and interface flash as two storages, available while the panel runs; `storage` reports volume and MTP state)'.
- 2026-11-20..22: Tasks 3.3 and 3.4 done (commits skipped, A15). `sc_compiler` library (`screen_compiler.hpp/.cpp`, `change_trigger_decode.cpp`) and `sc-compile` CLI (`tools/screen-compiler`, `list_targets.py`). Receipts: sanitized native qualification `457b326849d845f3a6133c24e03d731d` (screen compiler 8/8), Wasm conformance `e72a575d036f4f9e9ea4ae428b49460c` (same 136 packs / 680,111 bytes as native), round build `81a5d0048c79446d927a253f474f64b8`, host `--suite all` rerun p3c-host2 exit 0 (first run `9c03b67215354467abbcea52fd4a6d77` failed on a stale fixture snapshot), CLI build `2e9484c0b56c47de9a7da5a5e14cd6df` (test_cli 4/4), tooling 203 pass/1 skipped, bun 1,556 pass + 4 remote-only. No failing-first capture for the new cases. Corrections: `FileStamp` is `SourceStamp` (clash with `platform::FileStamp`); `CompileInput.registry`/`registry_sha256` required (`registry_missing`); `compiler_sha256` is a fixed placeholder until Tasks 5.1/6.1; NO `PackKind::library` packs: dependencies are the screen's `theme:`, `frame:` and the theme's `extends:` chain, a shared frame compiles as an ordinary screen pack; `compiled/FORMAT` is `scpk 1 abi 1 registry <hex>`; ni-vm has no CMake so `build.sh` uses g++ with the lists read from `native/core/CMakeLists.txt`; test cases read `tools/screen-compiler/targets.txt`, so every remote route (run_job.sh includes) must include `tools`. Source split (`native/core/CMakeLists.txt`): `SC_COMPILER_SOURCES` (20 files), `SC_GENERATED_REGISTRY_SOURCES`, `SC_COMPILER_ONLY_SOURCES` (screen_compiler, screen_customization), `SC_CORE_RUNTIME_SOURCES`, `SC_CORE_SOURCES` = runtime + compiler-only. The runtime still needs the decoder side (content, content_decode, bindings, ...) until Phase 4 switches it to packs, so Task 6.6 gains nothing from the split yet. Risks for Phase 4: packs are pruned at density 1 but the device density may differ and is not in the target key (no demo uses a density variant today); the interface `package.yaml` theme is not recorded as a dependency; the browser must supply its own registry digest; Emscripten at `/data/emsdk` on ni-vm vanished twice (reinstall with emsdk_install.sh).
- 2026-11-24: Task 1.11 Step 2 done: QEMU scenario Home -> Settings -> Wi-Fi -> Wi-Fi networks -> Back confirmed (`540765b2353544228b90abbf8a3be725`); interface selection persists across the restart and a QEMU `system_reset` (`4c45ede78149410eb81a9e4e90fd3a72`); no application log lines with revision/manifest/digest. Caveats: warm resets inside one QEMU process only (a power-on reset loses the PSRAM-held emulated settings); not tested in a fresh QEMU process. Task 0.1 Step 2: baseline doc has a QEMU timings section but NOT the planned comparison: no first/second-visit pair for either version's own largest screen, no current-source heap figures; the emulated debug link answers about 16 requests/s while firmware writes about 48 trace records/s so streaming loses data, and the scratch reaper emptied the build folder on 2026-11-23 before the last two runs (baseline-6, after-5) were read. QEMU times are only comparable within one run (same navigation 3.03 s and 5.10 s in two runs). Step 3 (round-board timings) still unmeasured. Tooling changes by the QEMU worker to review later: `firmware/tools/emulate_scenario_screens.py`, `target_job.py` (--emulate-scenario hook), `remote_validate.py`, `interface_trial.hpp` (per-attempt timeout), `composition.cpp` (600 s boot trial on emulator builds).
- 2026-11-24: Tasks 4.1-4.5 done (commits skipped, A15). New in `firmware/components/sc_platform`: `checked_set.hpp`, `compile_service.hpp/.cpp`, `native_compiler_backend.cpp`, `pack_loader.hpp/.cpp`, `background_checker.hpp/.cpp`; system screens `firmware/content/system/compiling.yaml` + `compile-error.yaml`; embedded demo now also ships packs (`embed_demo.py` runs a host `sc-compile` at configure time, ~2 min 20 s at -O1; 54 round-360 packs, 297,994 raw / 81,249 stored bytes). Receipts: host suites `fb14c27ca67c4197939363643d92824a` (exit 75 after pass: return-size cap), host all `6cec1bda925a4fd6b63bb5412e39fcfb` and the unreached suites `409b8113ee124fa19a84ddd087a71229` (one failure: `settings_store.test.cpp:77` because another agent's uncommitted `usb.mtp_name` setting is not set by the test), sanitized native qualification `711e4c1663b74aee9f88170e42a63cd3` (1579 pass), round build `9d1849f71ed048dda8f7da6e08525d1a`, `check_sd_writes.py` 0 violations; tooling 214 run, 1 failure (`test_targets_file_is_up_to_date`: `tools/screen-compiler/targets.txt` stale after `profiles.cpp` emulated board became `rect-640x172`). Pre-existing broken tests fixed (commit dc4d0020 changed behaviour): `sd_shell.test.cpp:253`, `settings.test.cpp:137` (22 gesture actions). Round optimized size vs Phase 2: app 4,989,856 (+237,984; vs original baseline -227,184), `.flash.text` 3,213,612 (+196,828), `.flash.rodata` 1,674,468 (+40,480), IRAM 79,955 (+620), DRAM data 21,412, bss 36,296, PSRAM bss 13,848; 253,024 bytes left in ota_1. Growth is the compiler in flash text plus about 81 KB of packs, plus other agents' commits. Corrections: `ContentStore` interface lives in `content_files.hpp`; `CheckTicket` instead of epochs; CheckedSet keys drop the YAML extension; it ignores its own compiler pack writes (origin compiler) and dot-named trash/temp folders; compile service writes `compiled/FORMAT`, queue max 32, 3 retries on write conflict, diagnostic `compile_queue_full`; classes take `ContentStore` + injected registry digest; no Clock class (`poll(now_ms)`); deep period in wall time; `background_content_work.hpp` does not exist; `kCompilerAbi` is 3; packs recorded with `pc_stamps` force hashing of all dependencies; a failed pack write still delivers the compiled pack; system screens use `screen.*` bindings not parameters; demo YAML stays embedded until Task 4.6. Kconfig added: `SC_BACKGROUND_DEEP_PERIOD_S` (600), `SC_BACKGROUND_SLICE_BYTES` (16384). Risk: nothing in the firmware creates these classes until Task 4.6 wires `composition.cpp`. Unoptimized size not measured yet.
- 2026-11-26: Tasks 4.6-4.8 done except main-stack lowering (open, above). Prefetcher deleted; a links read-ahead (2 packs, 256 KiB) kept because round-board misses exceed 100 ms (hits meet it); a stale-pack bug in it was found and fixed. Correction: `SC_DEFINITION_CACHE_SOURCE_BYTES` kept (removing it raises the cap on four boards to 1 MiB). Substitution: hand edit, broken YAML and 16 min idle were verified on the round board, not on QEMU. Receipts: host 33/33 `dd9ae62e404a4031a0df61bca5a74757` (pre-fix; changed suites rerun), QEMU qpacks11 passed, four board builds passed (round 5,219,104 bytes, 23.7 KB slot headroom: Phase 6 must fit), Wasm conformance job wasm8 passed. Untested: interface-chooser branch of the compile-error Back fix; tap during a read-ahead read.
- 2026-11-26: Phase 5 done (Tasks 5.1-5.3; commit steps skipped, A15). ni-build job receipt `9b485d9b924142318ecc178589d1ea47` (first attempt `821949eb570a4d409ca9165826768a94` failed only because Bun was not on the job's PATH): `sc-compile` and the Emscripten 7.0.0 compiler module wrote 10,330 byte-identical packs with identical JSONL over demos, interface sets, shared screens, all board targets plus adaptive (the 5 failures are the deliberately broken screen); 31 s native, 50 s Wasm. Local: `bun test packages/screen-compiler` 5/5, `bun run test:browser` 398/0, tooling unittest 219 OK (1 skipped, includes the 3 new staging tests), `check:browser` exit 0, `web:build` exit 0 (emits the `.wasm` asset). `tsc --noEmit -p web` exits 2 with errors only inside `node_modules` (bun-types/vite), none in project files. Headless Chromium against the Vite dev server (port 41873), with the browser's private file system standing in for the picked SD folder: the Open SD button asked for `readwrite` and installed the catalogue; a title edit pushed through `ContentFiles.update` + `save_card_source` (the page's own modules, not a click in an editor) wrote the YAML and replaced the stale round-360 pack with one holding the new label, byte-identical to `tools/screens-compile.ts` on the same files (native `sc-compile` could not be executed from the task's disks, EACCES). Corrections: separate `native/wasm/build_screen_compiler.sh` (build and `--check`) instead of `build.sh --target`, so the engine source hash is unchanged; API is `compile_source`, its reader returns `{bytes, mtime}`; the golden test uses its own copied sources; the emulator and Pi image stage with `--no-packs`; `build_sd_content.py` calls `tools/screens-compile.ts` through Bun directly; only the SD catalogue picker asks for write access; per-parameter overrides are not written to the card; after a page reload the card handle is gone and edits stay in the browser; the device recompiles dependents. Follow-up checks: a router-level test in 182 (select an SD source, edit stored content, YAML and preview-board pack appear on the fake card; browser tests then 399/0), and `bun run screens:compile` on a staged tree: 8,264 compiled, 0 failed. Further correction: compile errors of a saved edit appear as the host error and in the Diagnostics view (`content`/`sd_compile`), not inside an editor. Unverified: the in-app click path of an edit, emulator staging route, firmware and host-suite builds after the `main.cpp` helper split (only `tools/screen-compiler/build.sh` was rebuilt), a fresh `bun install` (lockfile and two workspace links were added by hand; the frozen dry run passed), a real SD card in a real directory picker.
- 2026-11-26: Phase 6 (Tasks 6.1-6.7) implemented; **Task 6.4 gate FAILED**, so the firmware keeps `NativeCompilerBackend` (`CONFIG_SC_SCREEN_COMPILER_WASM` stays default `n`; Task 6.6 skipped; commit steps skipped, A15). Module `data/system/screen-compiler-v1.wasm` 1,498,832 bytes, SHA-256 `d12c61a0…0f3e` (three identical builds), source hash in `native/compiler-wasm/screen-compiler.source-sha256` (`build.sh --check` current). Receipts: host parity `36bce0f402e6433281460b4aba77c6cc` (8,264 packs byte-identical to `sc-compile`; host Wasm 3,319,558 ms vs native 33,694 ms over 8,268 jobs, about 100x; slowest `universal-large/home.yaml` 2.9 s, max 26 pages), module/system-tool/compile-service cases `bf0c5b4c9d394f8980e05b6b45247843` (6/6, Wasm backend equals native, customize equals native). Gate data (round board, local-only WASM image `8de94c006e994a49bd151063b9d99787`): `move-x.yaml` (272 bytes) cold 10.2 s = module load 8.9 s + job 0.88 s, 13 pages, runtime 382,990 bytes, free PSRAM 5.57 MB before, 2.75 MB lowest; `wifi-networks.yaml` (123 KB, largest) rebooted the panel about 30 s into its job (software CPU reset; panic text not observable, the panel's only console is USB). Earlier boards crashed at the first compile: WAMR's ESP-IDF layer calls `pthread_self()`, which asserts on the plain FreeRTOS compile task (QEMU backtrace `pthread.c:583` from `espidf_thread.c:38`); fixed by running the Wasm build's compile worker as a pthread, and the worker now drops to idle priority as its first job (ESP-IDF pthreads map priority 0 to the default 5, so it starts at 1). QEMU (`emulate_scenario_compiler.py`, new): boot compile of `move-x` took 117 s emulated; with the idle-priority worker the emulator's busy CPU left a queued compile unrun for 30 minutes (emulator artefact; emulated times say nothing about the board). Ladder (fast interpreter, AOT) NOT measured: the board went to an unresponsive ROM download state after the second crash (needs a physical replug; the hub-cycle helper only matches the application's USB serial), the WASM image (5,287,072 bytes optimized) no longer fits the 5 MiB ota_1 slot, xtensa AOT code for a 1.5 MB module would need far more executable internal RAM than the S3 has, and a 2-3x faster interpreter cannot bring a >30 s job under 10 s. Corrections: registry stays embedded in firmware (no `data/system/component-registry-v1.screg` file); source stamps reach the module through a `source_mtime` import; jobs are binary records; imports are audited with `imports.py` (no wabt on ni-vm); the module and its source hash ARE committed under `data/system/` (the plan said not committed); identity is the compiler ABI plus the firmware-pinned digest, carried as the string marker `SC-SCREEN-COMPILER:v1:<sha>` in the image (not an app-description extension); timeouts are checked only at import calls; the host harness builds WAMR with REF_TYPES=0 and shares the plugin runtime, the module is a reactor (`_initialize`); tests live in `system_tool_cases.cpp`, `compile_service.test.cpp` (customize included) and `firmware_update.test.cpp`; linear-memory growth allocates a new block before freeing the old, so the page cap is `(available - reserve) / 2 / 64 KiB`; customize runs on the compile worker in three stages (read, customize, re-read and write with `edit_conflict`); updates install the module only on firmware with the Wasm compiler (default images stay within the slot); SD `fs ota` and host imports are covered, network OTA is not. Size (round board `waveshare-original-touch-185`, baseline HEAD `8230f207`, receipts in the baseline doc): optimized native `566b2ab0b4234124aec9eedf98ebcfff` app 5,237,408 bytes (+20,368; 5,472 bytes left in the 5 MiB ota_1 slot, 20,368 fewer than baseline), static internal RAM (IRAM+DRAM data+bss) 140,391 (-11,492, so 11,492 more free); debug native `a8e854d631844053b81b426a5edee1e1` app 5,687,376 (+110,016), static RAM 151,895 (-11,600); optimized WASM `b79fe2bacf0745398d69df152a765ee3` app 5,287,072 (+70,032 vs baseline, +49,664 vs native; does not fit ota_1), static RAM +128 vs native. Growth includes other agents' concurrent changes. Firmware-update host tests pass with reception on and off (157 and 3 checks, receipt `b449098121164f6d91b3552f8a6eec1c`; the marker test image was shrunk from 9,000 to 8,000 bytes to fit the double's 8 KiB slot, and `module_sha256_hex` is `[[maybe_unused]]` for the reception-off build). Unverified: Task 6.7 Step 5 (QEMU SD update from an older build), the board-side cause of the large-screen crash, network-OTA module install. Environment: Ilium `progress set/check` and `resource` commands failed all session ("different build" transport error), so waits used bounded shell loops and the round-board reservation could not be released through Ilium. The round panel is left in ROM download mode with the WASM image in ota_0 (unconfirmed trial) and the native local-only image in ota_1; after a replug it rolls back to ota_1 if the trial fails. SD card: added `data/system/screen-compiler-v1.wasm` and `data/screens/src/p6-demo/` (copy of the demo; pre-existing files untouched).
- 2026-11-26: Phase 8. Task 8.1: removed the legacy `FileRecord`/`PackageManifest` contract types and `accounting::manifest`, `builtin_revision()` and the demo revision hash in `embed_demo.py`, `import_identity.hpp` and `stage_interface_fixture.py`. The listed Kconfig options were already gone; only `sdkconfig.esp32c6.defaults` still sets `CONFIG_SC_PREFETCH_CACHE_BYTES` (C6 files not edited). Kept on purpose: import fingerprint/ledger headers and `sd_import_client.py` (still served), runtime `is_screen_cached`/`prepare_screen` (only qualification calls them). Tasks 8.2/8.3 done (new public page, README, manual, integration and architecture docs, TODO, CHANGELOG). The committed `engine.source-sha256` and both compiler source hashes were stale; rebuild (receipt `6a35c9fcfc5844eab5c9e584999bc782`, Wasm conformance passed) produced byte-identical engine and compiler outputs, so only the three hash files changed. Final tree: sanitized native qualification `71e39db44c2040b6ad5c82ae00856233` passed; tooling 219 tests OK (1 skipped); `check_sd_writes.py` 0 violations; `bun test packages/core` 1578 pass, 4 expected remote-only failures; eight S3 builds passed; QEMU `packs-freeze` rerun `2fe42399a2e3477daeb8aa9d88e16e18` passed. First QEMU run `54e717a18b9b420c898079b3f734b01b` failed while ten other jobs of this phase ran: "Special presses" opened instead of Wi-Fi, and its screenshot shows focus on that button (inferred cause: not all six focus key presses had taken effect when Enter was sent); the unchanged rerun passed. Host suite `cb63ffdf54e948668e811a8cebc9c007`: passed (all suites, exit 0). Ilium progress monitors could not be registered (server mismatch); none to clear.

#### Final size report (Task 8.4)

Assumption: "mainstream" is this project's pre-plan baseline, git HEAD `8230f207` (`2026-11-20-compiled-screens-baseline.md`, receipts there), same boards, toolchain and settings (optimized = the default configuration, which is size optimization at both commits; debug = `CONFIG_COMPILER_OPTIMIZATION_DEBUG`). The measured tree also contains other work done since that commit (including AI screen editing and shared screens), so differences are not this plan's alone. All values in bytes; static internal RAM = IRAM + DRAM data + bss. "Slot free" is against the smallest app slot (round: 5,242,880 `ota_1`, its `ota_0` is 6,291,456; others 8,126,464). The round debug image does not fit `ota_1` (the baseline debug image did not either).

| Board | Build | App flash (diff) | Slot free | .flash.text (diff) | .flash.rodata (diff) | IRAM (diff) | DRAM data+bss (diff) | Static internal RAM (diff) | PSRAM .bss (diff) | Receipt |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| round 1.85 | optimized | 5,237,472 (+20,432) | 5,408 | 3,339,324 (+344,020) | 1,796,373 (-308,547) | 79,955 (-16,744) | 60,436 (+5,252) | 140,391 (-11,492) | 13,848 (-128) | `579d397013584fc38b0d86c6c8444886` |
| round 1.85 | debug | 5,687,408 (+110,048) | -444,528 | 3,623,102 (+404,024) | 1,951,253 (-278,831) | 90,683 (-16,868) | 61,212 (+5,268) | 151,895 (-11,600) | 13,856 (-128) | `66bb5eda0ab84b7abdb631fe76520e32` |
| bar 3.49 | optimized | 5,408,160 (+256,144) | 2,718,304 | 3,390,360 (+452,548) | 1,892,377 (-199,615) | 101,119 (+1,024) | 62,924 (+29,912) | 164,043 (+30,936) | 14,088 (+112) | `f616783dcbf8483f85eacca248c9a8c2` |
| bar 3.49 | debug | 5,875,568 (+379,056) | 2,250,896 | 3,688,578 (+541,684) | 2,049,877 (-165,815) | 112,095 (+1,004) | 63,884 (+29,676) | 175,979 (+30,680) | 14,096 (+112) | `ea337727e0954fdf84cf833b6e6d92dd` |
| 2.41 AMOLED | optimized | 5,237,168 (+82,560) | 2,889,296 | 3,318,548 (+378,644) | 1,793,709 (-298,779) | 100,883 (+788) | 62,604 (+29,600) | 163,487 (+30,388) | 14,088 (+112) | `0defc79432c54f7c8d46060906bb5810` |
| 2.41 AMOLED | debug | 5,684,800 (+185,984) | 2,441,664 | 3,600,006 (+451,008) | 1,948,241 (-267,663) | 111,795 (+704) | 63,572 (+29,372) | 175,367 (+30,076) | 14,096 (+112) | `c63f65f97a2f4ff090f1fcc895b00777` |
| CrowPanel 5 | optimized | 5,343,424 (+171,184) | 2,783,040 | 3,347,420 (+391,016) | 1,873,561 (-224,651) | 100,859 (+3,240) | 33,532 (+2,636) | 134,391 (+5,876) | 14,088 (+112) | `bc7fd09d4b6d4dceaeffb05b2e2a2cf9` |
| CrowPanel 5 | debug | 5,788,832 (+268,640) | 2,337,632 | 3,626,650 (+457,524) | 2,027,617 (-194,399) | 112,463 (+3,956) | 34,292 (+2,380) | 146,755 (+6,336) | 14,096 (+112) | `7d09ab6cbbfa49458f1d07f8646a96a5` |

Main task stack settings (unchanged by this phase): round 90,112, bar 53,248, 2.41 98,304, CrowPanel 69,632. Peak heap during navigation and first-visit/cold/warm times on boards: unverified (no hardware used). QEMU rerun timings are bound by the emulated SD link: first visits 9.3-17.6 s `nav_present`, most revisits 0.2-1.0 s (Home after Settings 6.4-6.8 s); they are not comparable with board or baseline timings.
