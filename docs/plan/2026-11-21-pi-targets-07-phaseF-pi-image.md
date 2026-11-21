# Pi targets, phase F: flashable Raspberry Pi image

Part of `docs/plan/2026-11-21-pi-targets-00-index.md`. Depends on: C11 (aarch64 binary and NEEDED lib list), V3, V10, V11. Ownership: `native/linux/image/**`.
Tool: `rpi-image-gen` (DEC-9). Everything here is L4 at most without a Pi; boot claims stay "unverified" until G.
Pin everything: `rpi-image-gen` commit SHA (from V11), Raspberry Pi OS suite (Debian 13 trixie arm64), package versions come from the snapshot/mirror the tool uses.

Layout:

```
native/linux/image/
  README.md
  config/smoothie-pi.yaml            top-level rpi-image-gen config (device layer pi4/pi5, image layout, layers)
  layer/smoothie-control.yaml        layer: package list, files, services
  rootfs-overlay/                    files copied into the image (units, config, polkit/sudoers, helper scripts)
    etc/smoothie-control/host.yaml
    etc/systemd/system/smoothie-control.service
    etc/systemd/system/smoothie-desktop.service
    etc/polkit-1/rules.d/50-smoothie-control.rules   (or sudoers.d file, see G1; contents blocked on V11/G1)
    usr/local/sbin/smoothie-boot-mode
  hooks/customize90-smoothie            hook script
  build.sh                              wrapper: fetches pinned rpi-image-gen, builds, audits
  audit.sh                              L4 audit (below)
```

## F1: Build route and a minimal image

Depends on: V11 (IMAGE_HOST). Steps: clone `rpi-image-gen` at the pinned SHA into a task scratch dir (not into the repo); build the unmodified `slim` example for pi5
to prove the toolchain on the chosen host (`./rpi-image-gen build -S <assets> -c <config>`, exact command from its README read at execution time); record time, output size
and the image path. Then write `smoothie-pi.yaml` extending `slim`. The Pi4 and Pi5 variants differ only in the device layer.
Verify: `file image.img` / `fdisk -l image.img` show an MBR/GPT with a boot FAT and a root partition; `losetup`-free inspection with `7z l`/`debugfs` or the tool's SBOM output (V11). Done when an image exists and is audited by F7. If the host cannot run the tool, mark F1-F7 "unverified: no image host" and deliver the recipe.

## F2: Package set and the application payload

Layer `smoothie-control.yaml` installs: the aarch64 `smoothie-control-host` into `/usr/local/bin/`, runtime libs from C11's NEEDED list (libdrm2 and whatever readelf showed; no desktop at this point), `libinput`-free (we read evdev ourselves), `alsa-utils` only if audio is enabled, `systemd-timesyncd`, `ca-certificates` not needed (no TLS), `udev`, `kmod`, plus tools used by hooks (`rsync` not needed). Create user and groups in the hook: `useradd --system --home-dir /var/lib/smoothie-control --shell /usr/sbin/nologin smoothie`, groups `video render input dialout` (DEC-12). Payload provenance: the build script copies the binary from the ni-build receipt output and verifies its SHA-256 recorded in `native/linux/image/payload.sha256`; the image build never compiles.
Verify: audit lists the binary and each NEEDED library present in the rootfs (`readelf -d` vs file list).

## F3: Boot service (default boot into Smoothie Control)

`smoothie-control.service`:
```
[Unit]
Description=Smoothie Control
After=systemd-udevd.service local-fs.target
Conflicts=smoothie-desktop.service
[Service]
User=smoothie
Group=smoothie
SupplementaryGroups=video render input dialout
ExecStart=/usr/local/bin/smoothie-control-host --config /etc/smoothie-control/host.yaml --log-json
Restart=on-failure
RestartForceExitStatus=75
SuccessExitStatus=76
StateDirectory=smoothie-control
RuntimeDirectory=smoothie-control
PrivateTmp=yes
NoNewPrivileges=yes
ProtectSystem=strict
ProtectHome=yes
ReadWritePaths=/var/lib/smoothie-control
DevicePolicy=closed
DeviceAllow=char-drm rw
DeviceAllow=char-input rw
DeviceAllow=char-ttyACM rw
DeviceAllow=char-ttyUSB rw
DeviceAllow=char-ttyAMA rw
DeviceAllow=char-ttyS rw
[Install]
WantedBy=multi-user.target   # G1 replaces this by smoothie-boot-mode.service: then remove this line and audit that the oneshot is enabled instead
```
`DeviceAllow=` takes a device path or a `char-<group>` specifier from `/proc/devices`, not globs (systemd.resource-control(5)); the `char-` names above are drafts: check them against `/proc/devices` on the Pi kernel (G5); validate each device node against what DRM, evdev and serial need (some Pi kernels expose `ttyAMA10` on Pi 5); loosen with a reason only after G tests. Set `systemctl set-default multi-user.target` and enable the unit (hook); no display manager is installed at this point. A drop-in `smoothie-control.service.d/` is not needed.
Seat/VT handling: DRM master needs no logind session when the process owns `/dev/dri/card0` exclusively and runs as a user in `video`; if V10/G shows DRM master needs a VT, add `TTYPath=/dev/tty1`, `StandardInput=tty`, `TTYReset=yes`, `TTYVTDisallocate=yes` and `PAMName=login`-free alternative (document the one that works; today unverified).
Quiet boot: `quiet loglevel=3 logo.nologo vt.global_cursor_default=0 consoleblank=0` in `cmdline.txt` (hook edits via the tool's cmdline option), `disable_splash=1` in `config.txt`. A splash image is optional (H list).
Verify: audit: `systemd-analyze verify` on the unit files inside a chroot-free static check (`systemd-analyze verify --root=<extracted rootfs> ...`), plus `systemctl --root=<rootfs> is-enabled smoothie-control` equals `enabled`.

## F4: Boot configuration, display and UART lines

`config.txt` fragment (device-agnostic; display overlays come from V10 and are listed here once known):
```
dtparam=audio=off        # unless audio.backend alsa
enable_uart=1
disable_splash=1
# display: auto-detected DSI panels need no line per V10, else the exact overlay line from V10
```
Rules: `cmdline.txt`: remove `console=serial0,115200`/`console=ttyAMA0,115200` (D3); add `video=` options only for rotation when `display.rotation` is set at image time (V10 step on `panel_orientation`), default none. Do not hard-code a viewport anywhere (the manifest rule).
Verify: audit greps the produced `config.txt` and `cmdline.txt`, asserts the three required properties.

## F5: Read-only root and writable data partition

Depends on V11 outcome. Layout target: boot (FAT, ro after boot or ro mount), root (ext4, read-only), data (ext4, label `SMOOTHIE`, mounted at `/var/lib/smoothie-control`, writable, created on first boot and grown to fill the card by the tool's first-boot step or a unit `smoothie-growdata.service` using `sfdisk`+`resize2fs` guarded by a stamp file). `/var/log` as `tmpfs` (journald `Storage=volatile`) to protect the card; `/tmp` tmpfs. Mount options in `fstab`: `ro,noatime` for root, `noatime,nodev,nosuid,noexec` for data. If `rpi-image-gen` has no read-only-root feature (V11), use the Debian `overlayroot` approach or Raspberry Pi OS's `raspi-config nonint enable_overlayfs` equivalent documented by the project; record which. Provide a documented maintenance switch: `smoothie-boot-mode maintenance` remounts root rw until reboot.
Power-loss test (L5 only, G5 row 8): pull power during a settings write loop; the data partition `fsck` clean, last settings value is old or new, never corrupt.
Verify (L4): audit parses `fstab` and the partition table.

## F6: Network and time defaults

Wired DHCP via `systemd-networkd` (`80-wired.network`); no Wi-Fi until H; `hostname` `smoothie-control`; `avahi-daemon` optional (H); `systemd-timesyncd` enabled; no SSH by default? Decision: SSH is OFF in the shipped image, ON only when a file `ssh` exists on the boot partition at boot (the Raspberry Pi convention) handled by a tiny unit `smoothie-enable-ssh.service`; root login disabled; no default password; the image has a locked `smoothie` user, and a documented way to set a key by placing `authorized_keys` on the boot partition (copied by a first-boot unit into the maintenance user, G1). Record the maintenance user name (`maint`) in the index decision table if used.
Verify (L4): audit confirms `sshd` not enabled, no password hashes in `/etc/shadow` except locked entries (`!`).

## F7: Audit script (the L4 gate)

`native/linux/image/audit.sh --image IMG --out DIR` (JSONL output): extracts partitions without root where possible (`7z`/`debugfs -R`; if a loop mount is needed it is a user-only step), then asserts: partition table and labels; fstab content; binary present and SHA equals `payload.sha256`; NEEDED libs present; users/groups; unit files verify and enablement; default target; `config.txt`/`cmdline.txt` properties; no private keys, no `.git`, no build paths (`/media/arthur`), no home directory leftovers; image size under a limit (record; start with 2 GiB, adjust with a reason); a list of installed packages with versions (SBOM) saved as an artifact.
Verify: run against the F1 image; save the JSONL as an artifact in the task scratch dir (not in the repo).

## F8: Packaging, naming, checksums, docs

Output names `smoothie-control-<version>-pi5.img.xz`, `...-pi4.img.xz` (or a single image if V11 shows the pi4/pi5 images can be shared: record). Checksums `SHA256SUMS`. Documentation (public) `documentation/raspberry-pi.md`: supported models, flashing with Raspberry Pi Imager "Use custom", first boot expectations, display connection, wiring pointer, how to enable SSH, how to exit to desktop (G1), troubleshooting, an honest "verified on" table that lists only what G5 actually verified. `README.md` link; `CHANGELOG.md` Added. Distribution location: a `final` image goes only to a user-named location or stays in scratch with the report naming the path (Preservation rule); never into the repository.

## Addendum
- Blocked-on-V11 contents: the YAML in F1-F5 (`smoothie-pi.yaml`, the layer, the partition layout and read-only mechanism) cannot be written until V11 has read the tool's configuration docs; write them from those docs, never from this plan's pseudo-keys.
- F6 Done when: audit asserts sshd disabled, no password hashes, maintenance user locked, and a documented way to enable SSH exists. F8 Done when: `SHA256SUMS`, doc page, README link and changelog entry exist and the doc's "verified on" table lists only G5 passes (initially empty).
- If an F task fails because the host cannot build images: do not fake it; mark "unverified: no image host", keep the recipe, and continue with other phases.
