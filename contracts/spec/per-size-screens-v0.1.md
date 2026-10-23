# Per-size screen files 0.1

Normative. Replaces the screen-level `variants` field, which no longer exists. A logical screen is shipped as several flat, single-size YAML documents; a host loads exactly one. There is no runtime merge and no runtime include. The TypeScript core (`packages/core`) and the C++ core (`native/core`) implement identical semantics, covered by `contracts/fixtures/screen-selection-v0.1.json`.

## 1. File name grammar

`<stem>[.<shape>-<size>].yaml`, where `<stem>` is the logical path without `.yaml`.

| File | Meaning |
| --- | --- |
| `wifi.rect-480x320.yaml` | rectangular display, authored for 480 wide by 320 high; `<w>x<h>` are positive integers without leading zeros |
| `wifi.round-320.yaml` | round display, authored for diameter 320 (positive integer) |
| `wifi.yaml` | fallback; also the logical path |

The logical path is the bare file (`wifi.yaml`, `shared/device-v1/wifi.yaml`). It is what `navigate`, `entry_screen`, theme-independent references and the interface graph use. Sized files are never navigation targets.

## 2. Manifest `screens`

`package.yaml` gains an optional top-level `screens` sequence. Absent means every listed screen file is its own single fallback file (a package without `screens` behaves exactly as before for screens that are not sized).

```yaml
screens:
  - logical: "wifi.yaml"
    files:
      - {path: "wifi.round-320.yaml", shape: "round", size: [320]}
      - {path: "wifi.rect-480x320.yaml", shape: "rect", size: [480, 320]}
      - {path: "wifi.yaml", fallback: true}
```

Rules, all enforced at manifest admission in both cores:

- `logical` is a normalized content path ending in `.yaml`, unique across `screens`. Order of `screens` and of `files` is significant only for tie-breaking (section 3).
- Each file entry is `{path, shape, size}` or `{path, fallback: true}`. Unknown fields are rejected. `shape` is `rect` (`size` is `[w, h]`) or `round` (`size` is `[d]`); every size is a positive integer no larger than 65535 (so the exact area `w*h` is below 2^32 and fits an unsigned 32-bit integer on every host, section 3). A fallback entry is exactly `{path, fallback: true}`.
- A sized entry's `path` must equal `<stem>.<shape>-<size>.yaml` for the entry's `logical` stem and declared size. A fallback entry's `path` must equal `logical`. At most one fallback per screen, and at most one entry per (shape, size).
- Every `path` must be listed in `files` (that inventory carries the byte length and SHA-256; activation checks every listed file, so every candidate is verified, not only the one a host will select). Candidate paths are not valid navigation targets, and a path may be a candidate of only one `screens` entry (a second claim is `invalid_content`).
- A screen with no fallback entry fails selection for a viewport shape that has no sized entry (`missing_file`, section 3).
- `entry_screen` is a logical path: it must be a `logical` of `screens`, or a listed file that no `screens` entry claims as a candidate (`missing_file` when absent, `invalid_content` when it is a claimed candidate). Every selected-file screen document is validated as a screen; navigation targets are validated against the logical set.

A target that has no `screens` entry resolves to itself, as the single fallback file.

## 3. Selection rule

Input: the screen's candidate list (manifest order) and the viewport at the moment navigation or `start` begins loading. Output: one candidate path, or `missing_file`.

1. Keep candidates whose `shape` equals `viewport.shape`. If none, return the fallback entry, or `missing_file` if the screen has none. The fallback is used only in that case.
2. Define the viewport's extent: rect = `width x height`; round = diameter `min(width, height)`. A candidate fits when its authored size is not larger than the viewport in every dimension (rect: `w <= width` and `h <= height`; round: `d <= diameter`).
3. If any candidate fits, choose among the fitting ones the largest by authored area (`w*h`; round `d*d`, exact integer arithmetic). Otherwise choose among all same-shape candidates the smallest by authored area.
4. Ties on area: choose the smaller absolute aspect-ratio difference `abs(w/h - width/height)` (IEEE double division; a round candidate or viewport has ratio 1). Remaining ties: first in manifest order.

The chosen file is never scaled. When it is smaller or larger than the panel, the flex engine reflows it to the real viewport.

Selection happens when a screen starts loading. A later `viewport_changed` re-lays-out the loaded document but does not swap files; a host that wants a different file after a large viewport change navigates again (recorded assumption 2026-10-20: devices have fixed viewports; the browser preview re-selects on the next load).

## 4. Runtime wiring

The core runtime owns the resolution so hosts stay path based. The `start` event carries the manifest's resolved `screens` list; `navigate` normalizes the logical target, applies section 3 with the current `config.viewport`, and emits `read_content` for the concrete path. The `content_loaded` reply path is the concrete path. Prefetchers, definition caches and the content byte cache key on the concrete path; a prefetcher resolves the logical target through the same function first. A failed selection is a navigation failure with `missing_file` (carrying the logical path); a `navigate` whose target is a claimed sized candidate path that is not itself a logical path fails with `invalid_content` and reads nothing. A `content_loaded` reply whose path differs from the requested concrete path is `invalid_content`. The runtime snapshot's `screen_path` stays the logical path (it is what `navigate`, the back stack and the interface graph compare); the concrete file is reported separately as `screen_file`, present only when it differs from `screen_path`.

## 5. Build-time includes

Authoring happens in a source tree; the build tool (`tools/screen_build.py`) expands it into the flat files above and writes the `screens` section and the `files` inventory. Nothing in this section is understood by the device, the browser runtime or the cores. Fragments are build input and are not shipped.

A source screen is a normal screen document except that, anywhere a node is allowed in a `children` sequence, an include entry may appear:

```yaml
children:
  - include: "parts/wifi-status"
  - include: "parts/wifi-credentials"
  - {kind: button, id: scan, text: "Scan"}
```

- `include` names a fragment stem, relative to the package source root (never absolute, no `..`). The fragment file is `<stem>.yaml` with the sized variants `<stem>.rect-<w>x<h>.yaml` and `<stem>.round-<d>.yaml`. Its document is `{nodes: [<node>, ...]}`; the nodes replace the include entry in place.
- For each target size the tool selects the fragment file with the same rule as section 3, using the target size as the viewport.
- Includes may nest to a depth of 4. A cycle, a missing fragment, a depth overflow, a node `id` that is not unique in the expanded tree (one tree per output file), a path escaping the source root, or an unknown field in an include entry fails the build with a named error.
- A path-valued field inside a fragment that starts with `./` or `../` is relative to the fragment file and is rewritten to a package-root-relative path; other paths are already package-root-relative and are left alone.
- Output is deterministic (stable key order and bytes), so manifest digests follow bytes.
- The source tree uses the file name grammar of section 1: every source screen file `<stem>[.<shape>-<size>].yaml` produces exactly one output file of the same name, and the set of source screen files defines the outputs and the manifest `screens` entries. A sized source screen is expanded with its own size as the viewport for fragment selection. Fragments live below a fragment directory (`parts/` by default); every other `*.yaml` source file is a screen.
- The bare source screen `<stem>.yaml` has no viewport. For it, step 1 of section 3 applies to fragments: only the bare fragment `<fragment>.yaml` can serve it, and a missing bare fragment is the build error `fallback_fragment_missing`.
- Build error codes: `include_cycle`, `include_depth`, `fragment_missing`, `fallback_fragment_missing`, `duplicate_id`, `path_escape`, `unknown_include_field`, `invalid_include`, `invalid_document`, `invalid_yaml`, `invalid_file_name`, `retired_field`. The rewritten path fields are `asset`, `target`, `icon`, `close_icon` and `theme`.

## 6. Retired

`variants` (and its `when`, `priority`, `min_*`, `max_*`, `shape`, `density` predicates) is removed from the screen format, the schemas and both decoders. A document that contains `variants` is rejected as an unknown field. Theme part `variants` (component style variants) are unrelated and unchanged.
