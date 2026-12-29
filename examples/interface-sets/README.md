# Selectable machine interfaces

Eleven authored YAML packages with a shared device-screen library sit alongside the existing `demos/3d-printer` default. They use the same screen interpreter, typed machine requests and host authorization. **Acceptance is tracked separately:** shared device-screen authoring, SD staging and interpreted printer/CNC navigation have focused tests; this is not visual or hardware acceptance of all authored screens.

| Package directory | Screens | Navigation |
|---|---:|---|
| `universal` | 50 | Touch task tiles; all detected manufacturing roles can appear together |
| `printer` | 17 | Print, prepare, thermal controls, filament and active-print adjustments |
| `cnc` | 22 | Position / setup / jog / automatic programs / tools / diagnostics |
| `plotter` | 23 | Media → pen/origin → drawing → active plot |
| `laser` | 27 | Material/enclosure → focus/origin → artwork → active job |
| `lathe` | 33 | X/Z manual setup, programs, tools and spindle |
| `marlin` | 16 | Info → Main → Motion / Temperature / Tune / Configuration → Advanced |
| `smoothie-glcd` | 17 | Watch → Main → Play / Jog increment → axis / Prepare / Custom / Configure / Probe |
| `prusa` | 15 | Print / Preheat / Filament / Control / Settings / Info; extended controls |
| `universal-small` | 90 | Single-column focus navigation with explicit Back and micro-height variants. Holds only small-display size classes: every round display and any rectangle narrower than 600 or shorter than 400 pixels |
| `universal-large` | 89 | Wide task workspace with sidebar; responsive machine-specific homes. Holds only large-display size classes: rectangles at least 600 wide and 400 tall |

Inventory includes **399 family screens**, **449 forwarding files** and **212 shared screens**. Forwarding files preserve links to moved or parameterized screens. Counts describe authored content only. These interfaces are independent designs, without claims of vendor firmware compatibility or feature parity.

The redesign adds grouped live observations, labelled static machine schematics, preparation and recovery routes, focused fine/coarse motion, numeric override/output editors, coordinate/tool selection and process-specific running monitors. Screen count describes authored coverage, not proven visual quality.

Universal pages select machine-specific roots through `variants[].when`. Omit links and controls that a set can never show; in the universal sets, incoming links and direct page access share one availability rule. Descriptive cards disappear together; direct graph navigation to an unavailable page shows a configuration explanation. Bed-only machines retain thermal access, and absent-axis controls are hidden. Browser **Machine & peripherals** presets and individual flags preview these configurations temporarily; simulated profiles deny panel machine requests. Reset restores detected flags. See [redesign contracts and limits](../../docs/implementation/interface-redesign.md).

## Loading a package

`catalogue.json` is the browser/authoring catalogue. Each `package.yaml` uses `package_id: smoothie-control.interface.<family>`, `entry_screen: home.yaml`, and a local `theme.yaml`; it is metadata only (the folder's files are its content, with no inventory or hashes). Every referenced asset is bundled locally; common device screens use explicit `shared/device-v1/responsive/` paths. The bundled icon set is Tabler with its license. No research manuals or vendor screenshots are shipped inside content packages.

The browser family selector loads the matching directory plus the shared library. Use `firmware/tools/build_sd_content.py` to stage the card: family files go under `data/screens/src/<family>/`, and common files go once under `data/screens/src/shared/`. Copying a family directory alone omits the shared screens it uses. See [shared screen libraries](../../docs/shared-screen-libraries.md) for paths, versioning, geometry and standalone-package boundaries. Device activation remains a separate acceptance step.

## Machine discovery contract

Adaptive links use `machine.interface_profile.printer`, `cnc`, `laser`, `plotter`, `lathe`, `extruder`, `heated_bed`, `spindle`, `probe` and `fan`. The discovery page requests `{kind: query, query_kind: machine_config}`. Unknown observations are shown as unknown; unknown machine roles do not reveal their specialized shortcuts. The same profile can enable several roles concurrently.

Screens adapt to how many of each thing the host maps (`machine.devices.fan`, `switch`, `hotend`, `heater`, `spindle`, `tool`): none shows nothing, one a single row, several one row each, up to 16. Fans, lights, coolant, vacuum and air assist are rows of a name button and an on/off switch. A switch shows the last command the host sent (no firmware query reports output state). Firmware has one spindle and one laser command set, so a second spindle or laser mapping is rejected. Homing and positions cover configured axes up to X, Y, Z, A, B, C, and work systems run G54 to G59.3.

Detected modules are descriptions, not permission grants. Heater/fan/spindle actions additionally require an explicitly mapped host output ID, a connected machine, a supported unit and the host machine-service authorization. Discovery cannot safely invent pin mappings or output command formats. Motion uses the established lower-case logical axis IDs (`x`, `y`, `z`, `a`); a host with different logical names must adapt the content or its profile.

## Implemented operating controls

- Host connection guidance, status refresh and machine configuration read.
- Paged machine-SD listing with selectable file rows and disabled directory rows, manual full-path fallback, separate select/review/start, pause/resume and confirmed cancellation. The text field must be committed before selection. The bounded listing exposes its completeness flag; the package never invents filenames.
- Bounded axis jogs at 0.01/0.1/1/10 mm; conservative fixed feed rates; individual-axis homing.
- G54–G59 selection, separate confirmed work-origin zeroing, tool selection, feed/speed/flow overrides and small Z babysteps and a committed M206 Z home-offset field (effective after homing, not persisted by this interface).
- Mapped heater/fan/spindle presets, alarm/sensor/axis observations, configuration provenance and session-local jog defaults.
- Probe-cycle review and discard controls. Execution depends on the controller and host permissions.
- Authorized manual console input without supplied command recipes.
- Explicit Back and software Stop routes; scrollable task areas, compact-width and micro-height variants, and a large workspace layout.

The machine service retains its limits and authorization checks. Software Stop is not a safety-rated emergency stop. The authored screens do not execute commands until an operator activates a control on an authorized connected host.

## Deliberately unavailable operations

These operations have no control, because the interface never sends guessed G-code: filament loading/unloading without extruder policy, mesh leveling, tool-table writes, conversational turning, synchronized threading, pen servo/switch control, crop-mark alignment, laser test fire, automatic focus/framing, arbitrary legacy custom macros, alarm reset and configuration/EEPROM writes. These are distinct machine-service features, not buttons that can safely be filled in with a guessed string.

## Research basis

The historical `research-index.json` lists the original evidence records and their hashes. To inspect an updated private corpus separately, use `tools/index_panel_research.py` with a new output file. Screen editing and compilation never update this index.

The family source IDs are listed in `catalogue.json`, resolving to `docs/research/panel-research/data/<id>.json`, with precise original citations retained there. Principal influences:

- Encoder trees: Marlin Full Graphic Smart Controller, Smoothieware GLCD, Klipper LCD and Prusa MK3S.
- Touch task homes: Prusa MK4, Bambu, Qidi, KlipperScreen and Snapmaker.
- Mode-oriented machines: Fanuc, Centroid, PathPilot and Siemens Manual Machine Plus/ShopTurn.
- Plotting: HP DraftPro / DesignJet and Roland CAMM-1 media, origin and pen workflows.
- Laser: Ruida layer/setup separation, Epilog focus/origin and Snapmaker staged preparation.
- Large workspace: LinuxCNC AXIS, Mach3, OpenPnP and PathPilot simultaneous status/control areas.

The source corpus is mostly partial and includes explicitly inferred transitions. These packages define their own return paths and operational behavior; they do not promote inferred research edges into observed vendor behavior.

## Authoring

From the repository root, run `python3 tools/screen_inventory.py` with PyYAML installed to check membership, component use and counts. Pass `--update-counts` after adding or removing screens to update this table and the catalogue. This command never writes YAML.

Run `python3 tools/screen_inventory.py --components` to find working examples before adding a control. Each component record lists its source pages, the families that package them and pages where the control appears only in size or state variants. A shared page counts once even when several families include it. The report excludes forwarding placeholders and the standalone demo. These counts describe saved layouts, including conditional controls that may be hidden at runtime.

Edit each screen and its size variants directly in YAML. Follow a route alias to its shared page when the change applies to every caller. Replace the alias with a local screen when only one interface should change. The old generators are historical and must never be run.

Forward links push onto the interpreter navigation stack; the Back control and physical Back return through that stack. There is no fake Home reset on deeper screens. Crosslinks share the existing bounded navigation-depth limit; use Back to return rather than repeatedly opening the same task.
