# Typical 3D printer panel demonstration

With compiled `web/dist` assets available, run `PORT=18474 bash web/scripts/serve-preview.sh` from the repository root and open **http://127.0.0.1:18474/**. This serves only compiled assets on the local machine; it does not build sources.

Open the Smoothie Control web shell and choose **Printer demo** in the header. The same package can be imported manually by selecting this folder. `package.yaml` inventories exactly 30 screen documents with SHA-256 digests and byte lengths. The web build bundles these canonical files directly.

This is an original single-extruder FDM demonstration, not a faithful reproduction of any vendor. Every page labels itself DEMO. No machine requests, plugins, real G-code, live telemetry or hardware connections are defined. File names, estimates, temperatures and mesh values are illustrative. Buttons advance explicit simulated milestones rather than inventing a live progress feed. Enter commits number editors; arrows adjust values. Editors belong to a screen instance and reset when that screen is reopened; session presets survive navigation, but are not persistent printer configuration. The four toolbar style buttons control persistent themes. The display selector changes runtime geometry, with dedicated compact/round, desktop, wide and short-screen layouts. Fit is visual zoom; it does not change logical resolution.

## Research basis

The local research records these common patterns:

- Marlin 2.1.2.5: status, Prepare/Motion, Temperature, Tune, Configuration and confirmed stop (`docs/research/panel-research/data/fdm-marlin-reprapdiscount-fgsc-menu.json`; pinned menu sources including [menu_main.cpp](https://github.com/MarlinFirmware/Marlin/blob/2.1.2.5/Marlin/src/lcd/menu/menu_main.cpp)).
- Creality Ender-3 V2: Print, Prepare, Control and Info, with axis and temperature submenus (`fdm-creality-ender3-v2-knob.json`; [official manual](https://cdn.creality.com/ow/official/103db63d-3358-4ca4-8da0-4520e74066c8.pdf)).
- Prusa MK4: Preheat, Filament, Control and axis movement (`fdm-prusa-mk4-lcd.json`; [LCD menu reference](https://help.prusa3d.com/article/lcd-menu-mk4-s-mk3-9-s_413171)).
- KlipperScreen: dedicated movement, temperature, extrusion, fan and fine-tuning panels (`fdm-klipperscreen-touch.json`; [panel reference](https://klipperscreen.readthedocs.io/en/latest/Panels/)).

The corpus is partial and some references are unversioned snapshots. These sources inform familiar categories, not exact wording, safe operating parameters or vendor-complete coverage. Research assets are preserved untouched and are not needed to run this demo.

## Screen inventory

Status; media files; file details; start confirmation; printing; paused; stop confirmation; completion; Prepare; preheat; temperature; axis selection; X movement; Y movement; Z movement; homing; filament; loading; unloading; Tune; fan; speed/flow; Z offset; Settings; leveling; corner adjustment; mesh; motion settings; extrusion settings; Wi-Fi; Wi-Fi networks; Display; Live: ISS; About.

Back opens the parent menu. Home opens status. Routes replace the active page, so extended exploration cannot overflow a navigation stack. Long menus scroll independently of the persistent title and navigation footer. Reset demo session in Settings restores presets. To restart all editor state, reload the demo with the host loader.

## Settings, Wi-Fi and live data

Settings opens four more screens that use the host-owned `settings`, `network` and `live` roots (see `docs/wifi-setup/DESIGN.md` and the manual pages Settings and config.yaml, and Network status and live data).

- **Wi-Fi** edits the network name and password, switches Wi-Fi on or off, starts a scan with the `network.scan` command and shows state, address, signal and internet status.
- **Wi-Fi networks** lists the strongest scanned networks in pages and fills in the network name when one is chosen.
- **Display** sets brightness, screen timeout and sound.
- **Live: ISS** shows the International Space Station position and the number of people in space from open-notify.org once the panel is online.

Every control writes through `set_setting`; there is no Save button. The host stores the values in `/sd/config.yaml` on the device, in plain text for the Wi-Fi password. In the browser the host is simulated and labelled PREVIEW-ONLY. These screens are arranged so every control can be reached with encoder focus on a 320 by 240 panel, and the generated YAML is written in compact flow style to keep the embedded package small. None of it has been verified on the physical panel yet.

## Source authoring and adaptive layout

`source/content.json` holds screen text, actions and explicit parent routes. `source/author.py` applies the shared layout design and writes all per-size restricted-YAML documents of the 34 screens (through `tools/screen_build.py`) plus the `screens` section and exact manifest digests; run `python3 demos/3d-printer/source/author.py` after editing the authoring sources. Do not hand-edit generated YAML independently. Package version 2.1.0 now ships each screen as flat per-size files instead of `variants` (see the manual page Per-size screen files and `contracts/spec/per-size-screens-v0.1.md`): rectangles 320x200, 480x320, 800x480, 1100x420, 1800x420, 1800x900 and 3000x1200, rounds 240, 320 and 466, and the bare `<screen>.yaml` fallback. The four host-data screens ship fewer sizes because they omit the three upscaled ranges. The `screens` section of `package.yaml` lists the candidates of every logical screen and the host loads exactly one when the screen starts. Flex bases adapt columns to the allocated space; stable binding/editor identities preserve state across the files of one screen. The package grows to 440 inventoried files (about 2.7 MB) because every size is a separate document; the largest is 14,016 bytes. `python3 tools/package_limits.py demos/3d-printer` prints the figures. Parity with the former variant output is checked by `python3 tools/variant_parity.py --dir demos/3d-printer --old-dir <old output>`.

The documented round preset is 360 × 360. Interactive content stays inside the core's inscribed safe square. Main content can scroll while title and Back/Home remain fixed; the home screen omits redundant return buttons. At 256 × 144, smaller targets and text are necessary: the preset is useful for layout inspection, not a claim of physical touch ergonomics. Preview resolution does not emulate embedded fonts, pixel density, electrical display configuration or device performance.

## Monochrome icon vocabulary

All thirty-four pages and their adaptive roots use the built-in `kind: icon` component for page identity, plus `button.asset` for action symbols alongside readable labels. The package includes 56 transparent PNG masks from Tabler Icons 3.49.0 and its MIT license: the manifest inventories every screen file, image and license (440 files with the shared Wi-Fi and interface screens). Canonical SVG sources, provenance and raster authoring tool are in `assets/icons/tabler/`. The browser resolves mask foreground from the active theme; native tint/button-asset support is a platform integration responsibility, and physical rendering must be qualified separately.
