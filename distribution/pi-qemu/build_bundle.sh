#!/usr/bin/env bash
# Builds the kernel + initramfs used to boot the Pi image's userland under QEMU (arm64 "virt" machine, virtio disk, GPU, tablet).
# Runs only inside an ni-build job on ni-vm. Debian trixie arm64 kernel (matches the Raspberry Pi OS trixie userland); modules the
# boot needs are unpacked, decompressed and loaded by a tiny busybox initramfs, so the Pi image itself stays unchanged.
set -euo pipefail
test -n "${NI_BUILD_REMOTE_JOB:-}" || { echo 'Remote ni-build job required' >&2; exit 64; }
export PATH=$PATH:/usr/sbin:/sbin
T=/data/smoothie-control-pi-cache; ARTIFACTS=${SC_PI_ARTIFACT_DIR:-$T}; OUT=$ARTIFACTS/qemu
COMPOSITE_USB=${SC_PI_QEMU_COMPOSITE_USB:-0}
case "$COMPOSITE_USB" in
  0) ;;
  1) : "${SC_PI_ARTIFACT_DIR:?Composite USB requires an isolated emulator artifact directory}" ;;
  *) echo "SC_PI_QEMU_COMPOSITE_USB must be 0 or 1." >&2; exit 64 ;;
esac
PACKAGES=${SC_PI_QEMU_PACKAGE_CACHE:-$T/base}
test "$(findmnt -n -o TARGET /data)" = /data
mkdir -p "$OUT" "$PACKAGES" host-output
W=$(mktemp -d "$ARTIFACTS/qemu-work-XXXXXXXX")
touch "$W/.scratch-reaper"
MIRROR=https://deb.debian.org/debian/pool/main
KDEB=linux-image-6.12.117+deb13-arm64-unsigned_6.12.117-1_arm64.deb; BDEB=busybox-static_1.37.0-6+b9_arm64.deb
fetch() (
  local package="$PACKAGES/$2" incoming
  # Never share a partial file between simultaneous emulator builds.
  if [ ! -s "$package" ]; then
    incoming=$(mktemp "$package.part.XXXXXXXX")
    trap 'rm -f -- "$incoming"' EXIT
    curl -fsSL --retry 3 -m 900 "$MIRROR/$1/$2" -o "$incoming"
    printf '%s  %s\n' "$3" "$incoming" | sha256sum -c -
    mv -nT "$incoming" "$package"
  fi
  printf '%s  %s\n' "$3" "$package" | sha256sum -c -
)
fetch l/linux "$KDEB" cc5be026b4113d670d4355f719b7a0103297a36e59717e45a89d0fbd985af041
fetch b/busybox "$BDEB" c833be48abfa16bc19c4966ec93e289ff1ce5d2f1476cad3a57bd105378cd15c
dpkg -x "$PACKAGES/$KDEB" "$W/k"; dpkg -x "$PACKAGES/$BDEB" "$W/b"
MODDIR="$W/k/lib/modules"; [ -d "$MODDIR" ] || MODDIR="$W/k/usr/lib/modules"; KVER=$(ls "$MODDIR"); echo "kernel $KVER"
[ -e "$MODDIR/$KVER/modules.dep" ] || depmod -b "$(dirname "$(dirname "$MODDIR")")" "$KVER"; ls "$MODDIR/$KVER/modules.dep"
cp "$W/k/boot/vmlinuz-$KVER" "$OUT/vmlinuz"; file "$OUT/vmlinuz" | cut -c1-160
python3 - "$W" "$KVER" "$MODDIR" "$COMPOSITE_USB" <<'PY'
import sys, os, subprocess, gzip, stat
W, KVER, MODDIR, composite_usb = sys.argv[1:]
mod = f"{MODDIR}/{KVER}"
deps = {}
for line in open(f"{mod}/modules.dep"):
    k, _, v = line.partition(":"); deps[k.strip()] = v.split()
byname = {os.path.basename(k).split(".ko")[0].replace("-", "_"): k for k in deps}
usb_modules = ["xhci_pci", "usbhid", "hid_generic", "sd_mod", "usb_storage", "exfat", "ftdi_sio"]
if "ftdi_sio" not in byname:
    raise SystemExit("Emulated USB serial requires the FTDI driver in the guest kernel bundle.")
if composite_usb == "1":
    fixture_modules = ["dummy_hcd", "configfs", "libcomposite", "usb_f_acm", "usb_f_mass_storage", "cdc_acm"]
    missing_fixture_modules = [module for module in fixture_modules if module not in byname]
    if missing_fixture_modules:
        raise SystemExit(f"Composite USB fixture modules missing: {', '.join(missing_fixture_modules)}")
    usb_modules.extend(fixture_modules)
roots = ["virtio_pci", "virtio_blk", "virtio_net", "ext4", "vfat", "virtio_gpu", "virtio_input", "nls_utf8", "nls_cp437", "nls_ascii", "evdev", "crc32c_generic", "libcrc32c", "crc16", *usb_modules]
need = []
def add(path):
    if path in need: return
    for d in deps.get(path, []): add(d)
    need.append(path)
missing = []
for r in roots:
    if r in byname: add(byname[r])
    else: missing.append(r)
print("modules:", len(need), "built-in or absent:", missing)
files = {}   # path -> (mode, data or link)
def put(p, data, mode=0o644): files[p] = (stat.S_IFREG | mode, data)
def link(p, target): files[p] = (stat.S_IFLNK | 0o777, target.encode())
dirs = ["bin", "sbin", "dev", "proc", "sys", "newroot", f"lib/modules/{KVER}", "etc", "tmp"]
put("bin/busybox", open(f"{W}/b/usr/bin/busybox", "rb").read() if os.path.exists(f"{W}/b/usr/bin/busybox") else open(f"{W}/b/bin/busybox", "rb").read(), 0o755)
for a in "sh mount umount mkdir sleep modprobe switch_root ls cat echo mknod uname dmesg".split(): link(f"bin/{a}", "busybox")
ordered = []
for path in need:
    out = f"lib/modules/{KVER}/{path[:-3] if path.endswith('.xz') else path}"
    data = subprocess.run(["xz", "-dc", f"{mod}/{path}"], check=True, capture_output=True).stdout if path.endswith(".xz") else open(f"{mod}/{path}", "rb").read()
    put(out, data); dirs.append(os.path.dirname(out))
strip = lambda p: p[:-3] if p.endswith(".xz") else p
with open(f"{W}/modules.dep", "w") as f:
    for p in need: f.write(f"{strip(p)}: {' '.join(strip(d) for d in deps.get(p, []))}\n")
put(f"lib/modules/{KVER}/modules.dep", open(f"{W}/modules.dep", "rb").read())
for n in ("modules.alias", "modules.symbols", "modules.builtin", "modules.order"): put(f"lib/modules/{KVER}/{n}", b"")
put("init", f"""#!/bin/sh
export PATH=/bin
mount -t proc proc /proc; mount -t sysfs sysfs /sys; mount -t devtmpfs devtmpfs /dev
echo "initramfs: kernel $(uname -r)"
for m in crc32c_generic libcrc32c virtio_blk virtio_net ext4 vfat nls_utf8 nls_cp437 nls_ascii virtio_gpu virtio_input evdev; do modprobe $m || echo "initramfs: modprobe $m failed"; done
for m in {' '.join(usb_modules)}; do modprobe $m || echo "initramfs: modprobe $m failed"; done
i=0; while [ ! -b /dev/vda2 ] && [ $i -lt 100 ]; do sleep 0.1; i=$((i+1)); done
if mount -t ext4 -o ro /dev/vda2 /newroot; then exec switch_root /newroot /sbin/init; fi
echo "initramfs: cannot mount /dev/vda2"; cat /proc/filesystems; ls -l /dev/vd*; dmesg | tail -15; exec sh
""".encode(), 0o755)
# newc cpio writer
def newc(entries):
    out = bytearray(); ino = 1
    def rec(name, mode, data):
        nonlocal ino
        nb = name.encode() + b"\0"
        h = b"070701" + b"".join(b"%08X" % v for v in (ino, mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(nb), 0))
        ino += 1
        out.extend(h + nb); out.extend(b"\0" * (-len(h + nb) % 4)); out.extend(data); out.extend(b"\0" * (-len(data) % 4))
    seen = set()
    for d in sorted(set(dirs)):
        parts = d.split("/")
        for i in range(1, len(parts) + 1):
            p = "/".join(parts[:i])
            if p not in seen: seen.add(p); rec(p, stat.S_IFDIR | 0o755, b"")
    for p, (mode, data) in sorted(entries.items()): rec(p, mode, data)
    rec("TRAILER!!!", 0, b"")
    return bytes(out)
cpio = newc(files)
open(f"{W}/initrd.cpio", "wb").write(cpio)
print("initramfs bytes", len(cpio))
PY
gzip -9 -n -c "$W/initrd.cpio" > "$OUT/initrd.img"
echo "$KVER" > "$OUT/KVER"; ls -l "$OUT"; sha256sum "$OUT/vmlinuz" "$OUT/initrd.img" | tee host-output/qemu-bundle.sha256
