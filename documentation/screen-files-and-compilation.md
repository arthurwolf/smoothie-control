# Screen files and compilation

Screens are YAML files that you can read and edit. The panel does not display the YAML directly: each screen is first compiled into a binary "pack" for the panel's display size. This page describes where both kinds of file live, which ones you edit, and when compilation happens.

Installing, selecting and copying whole interfaces is described in [Interface installation](interface-installation.md).

## Files on the card

```text
config.yaml                      device configuration
data/
  fonts/                         font files
  screens/
    src/                         your screens (edit these)
      shared/                    screens and libraries shared between interfaces
      <interface>/               one folder per interface
        package.yaml             interface metadata
        interface.yaml           title and description in the interface list
        theme.yaml
        home.yaml                screens, in this folder or in subfolders
        ...                      images, sounds and plugins stay beside the YAML
    compiled/                    generated packs (safe to delete)
      FORMAT                     pack format, compiler version and component library
      <target>/                  one folder per display size, such as round-360
        shared/...
        <interface>/home.scpk
```

The interface flash inside the panel uses the same layout.

The panel firmware also carries a demo interface that works without a card.

## What you may edit

Edit anything under `data/screens/src/` with a text editor, through a card reader, over USB (MTP, on panels with native USB), or with the console file commands. There is no file list or checksum to update.

Do not edit `data/screens/compiled/`. Everything in it is derived from `src/`, and deleting the whole folder is always safe: the panel compiles the screens again. A pack built for one display size is ignored by panels of another size, so one card can move between panels.

| Display size folder | Panel |
|---|---|
| `round-360` | 1.85-inch round |
| `rect-172x640` | 3.49-inch long bar |
| `rect-600x450` | 2.41-inch AMOLED |
| `rect-800x480` | CrowPanel Advance 5-inch |

## Find an existing control in the repository

Run this from the repository root with Python 3.11 or later and PyYAML installed.

```sh
python3 tools/screen_inventory.py --locate axis_jog_steps
```

Look for lines with `"type": "component_site"` in the JSON output. Package and catalogue errors stop the search before it prints matches.

| Field | Meaning |
|---|---|
| `file` | Editable YAML path relative to the project root |
| `layout` | Base layout or variant number, starting at 1 |
| `selector` | Exact position in the file, with array offsets starting at 0 |
| `node_id` | Authored control identifier, or `null` if absent |
| `families` | Interfaces that include the screen |
| `entry_paths` | Shortest sequence of literal screen links from each interface’s entry page, including redirects |

For example, `variants[1].root.children[0]` selects the first child of the second variant. The path leads to the screen and combines links across layouts. Conditions may hide the control. A gesture or host shortcut can still open a screen whose path is `null`.

| Other searches | Scope |
|---|---|
| `--components` | All registered kinds, including unused controls |
| `--details` | Source files and layout numbers grouped by interface and component |
| `--components --details --locate axis_jog_steps` | Both inventories and the individual jog controls |

The command checks the printer demo and redirect fallback layouts but excludes them from the search results. Edit a shared file only when the change applies to all its callers.

### Find gaps in a component report

The check flags missing layouts and duplicate rows without reading the screens again.

```sh
python3 tools/inventory_coverage.py components.jsonl
```

### Which conditions apply to a control?

With the component and Pi inventories saved from the same revision

```sh
python3 tools/pi_action_evidence.py pi.jsonl
python3 tools/inventory_evidence.py --components components.jsonl --pi pi.jsonl --explain
```

| Input or output | Contents |
|---|---|
| `components.jsonl` | Output of `python3 tools/screen_inventory.py --components --details --locate axis_jog_steps` |
| `pi.jsonl` | Output of `python3 tools/pi_action_inventory.py` |
| `authored_conditions.variant` | Layout constraints, including display size and shape when specified |
| `authored_conditions.guards` | Visibility and enabled rules on the control and its ancestors, in outermost-first order |

These are saved expressions. Their values depend on the machine and display at runtime.

## Compiling on the panel

When you open a screen, the panel reads its pack. The first time after a start or a card change, it also checks that the YAML and the files it depends on (theme, shared libraries, frame) still match the pack. File size and modification time are compared first, and file contents are hashed when those differ. After that first check, reopening the screen reads only the pack.

A screen without a current pack is compiled when you open it. A placeholder is shown meanwhile, then the screen. While the panel is idle it also compiles linked screens and the rest of the active interface in the background.

- An edit made through the panel, the console or USB deletes the affected pack before the file changes, so a reset in the middle never shows the old screen as current. If the edited screen is on display, it reloads by itself.
- A card reader or computer edit is picked up by the stamp check after the card is inserted again or the panel restarts. The idle background check also re-reads every file in turn (by default each pass is at least ten minutes apart), which catches an edit that kept both the size and the modification time.
- An edit made by the panel's own screen editor keeps the previous version as `<file>.yaml.bak`.

## Errors

If a screen does not compile, the panel shows an error screen with the file, line, column and message. Fix the YAML and save it again. **Back** returns to the previous screen; if there is none, the interface restarts at its home screen.

On the serial console, `storage status` shows the compile and check counters, and `compile <path>` compiles one screen. Add `--machine` for a compact reply.

## Compiling on a computer

Packs made on a computer save the panel the first compile. The panel checks their contents once before trusting them.

`bun run screens:compile` needs [Bun](https://bun.sh) and the repository. `--src` is the folder that contains `src/`, and `--out` is the folder that receives `compiled/`. With the card mounted at `/media/$USER/PANEL`:

```sh
bun run screens:compile --src "/media/$USER/PANEL/data/screens" --out "/media/$USER/PANEL/data/screens" --target round-360
```

Repeat `--target` for more display sizes, or use `--all-board-targets`. It exits with status 0 when every screen compiled, 2 when some screens have errors, and 3 for a wrong argument or a file error.

The native command `sc-compile` takes the same options and writes the same files; build it with `tools/screen-compiler/build.sh` on the build server.

`python3 firmware/tools/build_sd_content.py` stages a complete card, including packs for every supported panel (`--no-packs` leaves them out).

In the browser app, **Open SD interfaces** asks for write access to the card. Saving a screen edit then writes the YAML and its packs back to the card and reports compile errors. After a page reload you must grant access again; until then edits stay in the browser.

## Panels and firmware updates

Standard firmware has the screen compiler built in. Firmware built with `CONFIG_SC_SCREEN_COMPILER_WASM` (off by default, and not yet fast enough for large screens) loads the compiler from the card instead; see [the screen compiler file](interface-installation.md#the-screen-compiler-file).

After a firmware update that changes the compiler or the component library, old packs are treated as stale and compiled again.

## Screen icon, title binding and frames

A screen can carry `icon:` (an asset path such as `icons/arrows-move.png`) beside `title:`. When a title or icon depends on a parameter or a live value, `title_bind:` and `icon_bind:` hold an expression (it may read `parameters`, `screen`, `machine` and the other roots, but not `page`). A frame draws them with the `page` root: `page.title`, `page.icon`, `page.id`, `page.path`, `page.depth`, `page.can_back`, `page.is_root`, `page.embedded`. An icon node can bind its image with `bindings: {asset: page.icon}`.

A frame is a screen-shaped file with one container marked `outlet: true`. The screen's root replaces that container, and every size variant of the screen is paired with every compatible size variant of the frame (frames select by size only, never by `when`). The package default is `frame:` in `package.yaml`; a screen names another with `frame:` or opts out with `frame: none`. List the frame file in `required_content`.

The bundled interfaces keep headers and footers in their screen variants. Edit those YAML files directly. The original frame experiment increased the total size for several interfaces.
