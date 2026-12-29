# Shared screen libraries

## Requested behavior

Machine interfaces share device-level workflows. Printer, mill, laser, plotter,
lathe and general interfaces must point to the same Wi-Fi setup and interface
selection screens when they run on the same device geometry. Changing one shared
flow must not require editing eleven independent copies.

The SD card stores common screens separately from machine-specific screens.
Different device geometries may have separate shared implementations. Geometry
selection belongs to the device/content configuration, not the machine category.

When user feedback applies to a shared workflow or presentation, audit every consumer and effective authored root, including separate family bodies and alias arguments. Fix the shared design where it truly fits and record explicit exceptions; do not rely on a one-off plotter screen change or overwrite unrelated independent variants. Verify actual family/geometry/state coverage as described in [screen design rules](screen-design-rules.md) and [operator recording guidance](operator-recording-guidance.md).

## Content path contract

Use normalized logical paths such as `shared/device-v1/responsive/wifi.yaml` from
interface screen actions. Store the corresponding common files under the SD
card's `shared/` directory. Retain ordinary package-relative paths for local
screens. Paths remain rooted in the content namespace: they are not operating
system absolute paths and do not use `../` traversal.

Every imported shared member must remain declared with its exact byte length
and checksum in the admitted package's inventory. A shared location must not
bypass package validation, file limits, case checks or plugin permissions.
Missing or incompatible shared content fails candidate activation while keeping
the active interface usable. Existing standalone packages remain supported.

Panel pages (`shared/device-v1`, `shared/gestures-v1`) are offered by every
interface, so they link to machine pages by local name only: `stop.yaml`,
`connection.yaml`, `discovery.yaml`. Every interface set and demo therefore has
its own `stop.yaml` (a short forwarding page is enough). A link from a panel page
to `shared/machine-v1/...` fails in each interface that does not list that page
in its `required_content`. `firmware/tools/audit_sd_links.py` reports such links.

Common screens inherit the calling package's theme unless explicitly overridden.
Normal navigation pushes the shared screen onto the same stack, so Back returns
to the caller. Explicit interface selection is a separate host operation: it
validates and activates the selected package and resets that package's navigation
to its entry screen. Shared Wi-Fi screens retain the existing host settings and
network contracts; the library does not store credentials in content files.

## Implementation checklist

- Resolve browser and SD storage mapping without duplicating common physical
  files or adding arbitrary access outside admitted content.
- Define geometry/library selection and versioning explicitly.
- Include all transitive screen, icon, sound and theme references in validation.
- Update content generation, browser loading and SD packaging together.
- Expose interface selection through the same authorized host workflow used by
  the host selector; content must not silently mutate a revision identifier.
- Test two different machine interfaces entering the same shared screen and
  returning independently, geometry differences, absent libraries, changed hashes,
  unsafe paths, export/import and failed activation recovery.

## Authored library and SD layout

The eleven selectable machine families use `examples/shared-screens/` as their
common source tree. `examples/shared-screens/author.py` authors Wi-Fi setup,
network selection and interface selection. The Wi-Fi controls reuse the established
demo controls, with machine navigation replaced by a stack-based Back action.
`examples/interface-sets/generate.py` regenerates the common files; on the card they
are read by path from `data/screens/src/shared/`.

```text
data/screens/src/shared/device-v1/responsive/wifi.yaml
data/screens/src/shared/device-v1/responsive/wifi-networks.yaml
data/screens/src/shared/device-v1/responsive/interfaces.yaml
data/screens/src/shared/device-v1/responsive/icons/...
data/screens/src/printer/package.yaml
data/screens/src/printer/settings.yaml
data/screens/src/cnc/package.yaml
data/screens/src/cnc/settings.yaml
```

A caller uses an ordinary navigation action:

```yaml
kind: navigate
target: shared/device-v1/responsive/wifi.yaml
mode: push
```

`responsive` is the current device geometry implementation; its Wi-Fi screens
contain size and round-display variants. A genuinely different hardware layout
can live in another directory under `shared/device-v1/`, with consuming manifests
and links explicitly selecting that directory. There is no implicit geometry
fallback or path search. The interface chooser is paged; fitting and interaction
on physical devices still require acceptance.

The SD staging tool writes each common member once under card-root `shared/`.
It validates all declared bytes before writing a package, rejects unsafe paths
and missing or changed dependencies, rejects duplicate/case-colliding file and
directory names, and refuses to replace a different shared file. It publishes the
validated manifest snapshot only after its dependencies have been written. Install a new versioned library before dependent manifests; do not overwrite
a library version used by active packages. Logical resource budgets still count
each package's shared dependencies.

The browser fetches only each manifest's declared local and shared members and
admits the resulting self-contained package through normal validation. The
`interface.select` host command uses transactional package selection; it is not
a stored preference value or machine authorization. Browser source lookup has a
bounded timeout; late replies are discarded without interfering with a newer
selection. A failed candidate preserves
the active interface. Imported standalone packages retain their own content tree;
an export must materialize its declared shared dependencies to remain portable.

Browser package admission has a separate two-minute aggregate budget for validating
and publishing every declared file. It does not reuse the ordinary thirty-second
request/source-lookup budget: complete machine packages can require more than
thirty seconds to validate. Expiry preserves the previous published revision,
and a late operation cannot publish over a subsequent selection. This browser
policy does not change content limits or establish embedded admission latency.

The legacy `demos/3d-printer` compatibility package remains self-contained and
retains its original Wi-Fi files. It is not one of the eleven migrated families.
No device installation or physical visual acceptance is implied by source,
staging or host tests. Native qualification is tracked separately in the task list.

## Qualification boundary

Final remote browser qualification passes application/tool type checks, the
production build and 325 tests / 140,536 assertions. Eight printer/CNC scenarios
at desktop, 390px mobile, round and 144p sizes pass 654 interaction/fit checks,
including shared navigation, network selection, all chooser pages and real
transactional interface activation. All eight activations complete; measured
switching takes 15.3–56.3 seconds on this shared headless test host. Representative
captures from the 48 saved views were reviewed; smallest displays intentionally
scroll, and transient shell notifications may temporarily cover controls. This
is not approval of every pixel or every machine-specific screen.

Fourteen Python authoring/staging tests pass. Readback of twelve staged manifests
verifies exact lengths/checksums; eleven migrated families have 66 common
references resolving to six physical files. The compatibility demo remains
standalone. Wi-Fi paging covers all sixteen native scan results, including sparse
and shrinking lists (97 paging tests / 1,637 assertions). Its 220,338-byte screen
fits the unchanged 262,144-byte default decode limit.

Native final-content qualification passes eleven activation cases and decodes
all three actual shared screens. Focused firmware host qualification passes 723
sanitizer checks, including 182 storage checks. The final firmware build and
fifteen SDK QEMU tests pass. The broader host suite still has a separate failure
in 657 stale component-registry fixtures; it is not reported as passing.

Verified remote receipts:

- Browser: `39b9e06e712a4e0aad48541f76f80b4b`.
- Native activation/content decode: `ac7b76a171cd4e319a7639af08caf40c`.
- Focused firmware storage/network/settings/online: `d2d65ba5637a4252ace67782a009acc7`.
- Firmware target and SDK QEMU: `c8acb0bb639642b6b3333082c18b67d8`.

These are software checks. Physical memory/latency, Wi-Fi radio behavior, font
installation, live native interface switching and SD/device deployment remain
unverified. No SD card was written and no firmware was flashed for this change.
