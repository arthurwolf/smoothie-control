#!/usr/bin/env bash
# Run as smoothie inside a disposable Raspberry Pi image guest.
set -euo pipefail
grep -Fqw 'smoothie_control.emulated=1' /proc/cmdline
test "$(id -un)" = smoothie

source=$(mktemp --suffix=.nc /data/home/intake-qualified-XXXXXXXX)
rejected=
cleanup() {
    local status=$?
    if [ "$status" -ne 0 ]; then
        printf '{"type":"result","suite":"pi-packaged-program-intake","status":"failed"}\n'
    fi
    rm -f -- "$source"
    if [ -n "$rejected" ]; then rm -f -- "$rejected"; fi
}
trap cleanup EXIT
printf 'pi-packaged-program-intake phase: staged import and program review\n'
rejected=$(mktemp --suffix=.nc /data/home/intake-rejected-XXXXXXXX)
program="/data/programs/${source##*/}"
rejected_program="/data/programs/${rejected##*/}"
printf 'G21\nG90\nG0 X1\nG1 X2\nX3\n' > "$source"
printf 'G20\n' > "$rejected"
digest=$(sha256sum "$source" | cut -d ' ' -f1)

/usr/bin/python3 - "$source" "$program" <<'PYTHON'
import fcntl
import json
import os
import pathlib
import subprocess
import sys

directory = os.open("/data/programs", os.O_DIRECTORY | os.O_RDONLY)
try:
    fcntl.flock(directory, fcntl.LOCK_EX | fcntl.LOCK_NB)
    attempt = subprocess.run(["/usr/bin/smoothie-import-program", sys.argv[1]],
                             check=False, text=True, capture_output=True)
    assert attempt.returncode == 1, attempt
    assert json.loads(attempt.stdout)["message"] == "Another program import is in progress"
    assert not pathlib.Path(sys.argv[2]).exists()
finally:
    os.close(directory)
PYTHON

/usr/bin/smoothie-import-program --expect-sha256 "$digest" "$source"
cmp "$source" "$program"
if /usr/bin/smoothie-import-program --expect-sha256 "$digest" "$rejected"; then
    echo 'Program import accepted a mismatched digest' >&2
    exit 1
fi
test ! -e "$rejected_program"
printf 'G20\n' > "$source"
if /usr/bin/smoothie-import-program "$source"; then
    echo 'Program import overwrote an existing file' >&2
    exit 1
fi
/usr/bin/python3 - "$rejected" "$rejected_program" <<'PYTHON'
import json
import os
import pathlib
import subprocess
import sys

source = pathlib.Path(sys.argv[1])
capacity = os.statvfs("/data/programs")
with source.open("r+b") as stream:
    original_size = os.fstat(stream.fileno()).st_size
    # The sparse file exercises the capacity gate without filling the guest disk.
    stream.truncate(capacity.f_bavail * capacity.f_frsize + 1)
    attempt = subprocess.run(["/usr/bin/smoothie-import-program", str(source)],
                             check=False, text=True, capture_output=True)
    assert attempt.returncode == 1, attempt
    assert json.loads(attempt.stdout)["message"] == "Insufficient space in the program library"
    assert not pathlib.Path(sys.argv[2]).exists()
    stream.truncate(original_size)
PYTHON
printf '%s  %s\n' "$digest" "$program" | sha256sum -c -
/usr/bin/smoothie-review-program --expect-sha256 "$digest" --library /data/programs -- "${program##*/}" | /usr/bin/python3 -c '
import json, sys
review = json.load(sys.stdin)
assert review["program_sha256"] == review["reviewed_sha256"] == sys.argv[1]
assert review["program_bytes"] == review["reviewed_bytes"] == int(sys.argv[2])
assert review["first_unsupported_line"] is None
assert review["programmed_endpoint_bounds_mm"] == {"X": [1, 3]}
' "$digest" "$(stat -c %s "$program")"
if /usr/bin/smoothie-review-program --expect-sha256 "$(sha256sum "$rejected" | cut -d ' ' -f1)" "$program"; then
    echo 'Program review accepted a mismatched digest' >&2
    exit 1
fi

printf 'G21\nG90\nG2 X3 Y4 I1 J2\n; bytes after the unsupported command\n' > "$rejected"
/usr/bin/smoothie-review-program "$rejected" | /usr/bin/python3 -c '
import hashlib, json, pathlib, sys
review = json.load(sys.stdin)
program = pathlib.Path(sys.argv[1]).read_bytes()
assert review["type"] == "result"
assert review["program_sha256"] == hashlib.sha256(program).hexdigest()
assert review["program_bytes"] == len(program)
assert review["first_unsupported_line"] == 3
assert review["programmed_endpoint_bounds_mm"] is None
assert review["reviewed_sha256"] is None
assert review["reviewed_bytes"] is None
' "$rejected"

printf 'pi-packaged-program-intake phase: mounted importer and operator picker\n'
SC_HOST_TARGET=pi SC_HOST_EMULATED=1 /usr/bin/python3 - "$program" <<'PYTHON'
import hashlib
import json
import os
import pathlib
import runpy
import shutil
import subprocess
import sys
import tempfile
import time
from unittest.mock import patch

volume = pathlib.Path("/run/smoothie-media/intake-fixture")
assert volume.is_mount()
importer = "/usr/bin/smoothie-import-program"
importer_module = runpy.run_path(importer)
assert importer_module["MEDIA_ROOT"] == volume.parent
assert pathlib.Path("/media/smoothie").resolve(strict=True) == volume.parent
import_mounted = importer_module["import_mounted"]

print("pi-packaged-program-intake phase: full disposable filesystem", flush=True)
with tempfile.TemporaryDirectory(dir=volume, prefix="intake-full-") as directory:
    library = pathlib.Path(directory)
    existing = library / "existing.nc"
    existing.write_bytes(b"G20\n")
    filler = library / "capacity-fixture"
    capacity = os.statvfs(library)
    assert 0 < capacity.f_bavail * capacity.f_frsize <= 2 * 1024 * 1024
    with filler.open("wb") as stream:
        os.posix_fallocate(stream.fileno(), 0, capacity.f_bavail * capacity.f_frsize)
    assert os.statvfs(library).f_bavail == 0
    try:
        importer_module["import_program"](pathlib.Path(sys.argv[1]), library)
    except ValueError as error:
        assert str(error) == "Insufficient space in the program library", error
    else:
        raise AssertionError("The importer accepted a program on a full filesystem")
    assert sorted(entry.name for entry in library.iterdir()) == [filler.name, existing.name]
    assert existing.read_bytes() == b"G20\n"

boot_args = pathlib.Path("/proc/cmdline").read_text().split()
if "smoothie_control.intake_usb_fixture=exfat" in boot_args:
    def find_exfat_mount():
        for _ in range(60):
            scan = subprocess.run(
                ["findmnt", "--json", "--types", "exfat", "--output", "TARGET,OPTIONS"],
                capture_output=True, text=True)
            if scan.returncode == 0:
                for mount in json.loads(scan.stdout)["filesystems"]:
                    directory = pathlib.Path(mount["target"])
                    if directory.parent == volume.parent:
                        assert {"ro", "nodev", "nosuid", "noexec"} <= set(mount["options"].split(","))
                        return directory
            time.sleep(1)
        raise AssertionError("The virtual exFAT partition was not mounted")

    print("pi-packaged-program-intake phase: virtual exFAT storage discovery", flush=True)
    usb_partition = find_exfat_mount()
    assert not list(usb_partition.iterdir()), usb_partition
    print("pi-packaged-program-intake phase: request virtual USB removal", flush=True)
    for _ in range(60):
        if not usb_partition.is_mount():
            break
        time.sleep(1)
    assert not usb_partition.is_mount(), usb_partition
    print("pi-packaged-program-intake phase: request virtual USB reinsertion", flush=True)
    assert not list(find_exfat_mount().iterdir())
elif "smoothie_control.intake_usb_fixture=1" in boot_args:
    print("pi-packaged-program-intake phase: virtual USB storage discovery", flush=True)
    for _ in range(60):
        entries = importer_module["mounted_programs"](volume.parent)["entries"]
        matches = [entry["key"] for entry in entries
                   if entry["text"].split("/")[-1].casefold() == "usbtest.nc"]
        if matches:
            break
        time.sleep(1)
    assert len(matches) == 1, entries
    usb_partition = volume.parent / matches[0].split(":", 1)[1].split("/")[0]
    mount_options = subprocess.check_output(
        ["findmnt", "--noheadings", "--output", "OPTIONS", "--mountpoint", usb_partition],
        text=True).strip().split(",")
    assert {"ro", "nodev", "nosuid", "noexec"} <= set(mount_options), mount_options
    expected_data = b"G21\nG90\nG0 X1\n"
    copied = subprocess.check_output(
        [importer, "--import-mounted-selection", matches[0], "--expect-sha256", hashlib.sha256(expected_data).hexdigest()],
        text=True)
    copied_result = json.loads(copied)
    usb_program = pathlib.Path(copied_result["path"])
    selected_mount, selected_path = matches[0].split(":", 1)[1].split("/", 1)
    assert copied_result["mounted_source"] == {
        "mount": selected_mount, "relative_path": selected_path,
    }, copied_result
    assert usb_program.read_bytes() == expected_data
    usb_program.unlink()

    print("pi-packaged-program-intake phase: request virtual USB removal", flush=True)
    for _ in range(60):
        if not usb_partition.is_mount():
            break
        time.sleep(1)
    assert not usb_partition.is_mount(), usb_partition
    attempt = subprocess.run([importer, "--import-mounted-selection", matches[0]], capture_output=True, text=True)
    assert attempt.returncode == 1 and not usb_program.exists(), attempt
    entries = importer_module["mounted_programs"](volume.parent)["entries"]
    assert not any(entry["key"] == matches[0] for entry in entries), entries

    print("pi-packaged-program-intake phase: request virtual USB reinsertion", flush=True)
    for _ in range(60):
        entries = importer_module["mounted_programs"](volume.parent)["entries"]
        reinserted = [entry["key"] for entry in entries
                      if entry["text"].split("/")[-1].casefold() == "usbtest.nc"]
        if reinserted:
            break
        time.sleep(1)
    assert len(reinserted) == 1, entries
    copied = subprocess.check_output(
        [importer, "--import-mounted-selection", reinserted[0], "--expect-sha256", hashlib.sha256(expected_data).hexdigest()],
        text=True)
    usb_program = pathlib.Path(json.loads(copied)["path"])
    assert usb_program.read_bytes() == expected_data
    usb_program.unlink()

with tempfile.TemporaryDirectory(dir="/data/home", prefix="unmounted-picker-") as staging:
    root = pathlib.Path(staging)
    media, library = root / "media", root / "library"
    underlying = media / "intake-fixture"
    underlying.mkdir(parents=True)
    library.mkdir()
    (underlying / "part.nc").write_bytes(b"G21\n")
    # Simulate an unmount after the mount check, exposing a same-named file.
    with patch("os.path.ismount", return_value=True):
        try:
            import_mounted("intake-fixture/part.nc", media, library)
        except ValueError as error:
            assert str(error) == "The selected volume is no longer mounted", error
        else:
            raise AssertionError("Importer accepted the file underneath a vanished mount")
    assert not list(library.iterdir())

with tempfile.TemporaryDirectory(dir=volume, prefix="jobs-") as temporary:
    folder = pathlib.Path(temporary)
    source = folder / (folder.name + ".nc")
    source.write_bytes(pathlib.Path(sys.argv[1]).read_bytes())
    (folder / "linked.nc").symlink_to(source)
    relative = source.relative_to(volume.parent).as_posix()
    scan = subprocess.run([importer, "--list-mounted"], check=True, capture_output=True, text=True)
    entries = [entry for entry in json.loads(scan.stdout)["entries"]
               if entry["text"].split("/")[0] == volume.name]
    assert len(entries) == 1, entries
    original_selection = entries[0]["key"]
    assert entries[0]["text"] == relative and entries[0]["bytes"] == source.stat().st_size, entries
    moved_source = source.with_suffix(".original")
    source.rename(moved_source)
    source.write_bytes(moved_source.read_bytes())
    stale = subprocess.run([importer, "--import-mounted-selection", original_selection],
                           capture_output=True, text=True)
    assert stale.returncode == 1 and "selected program changed" in json.loads(stale.stdout)["message"], stale
    assert not (pathlib.Path("/data/programs") / source.name).exists()
    selection = next(entry["key"] for entry in importer_module["mounted_programs"](volume.parent)["entries"]
                     if entry["text"] == relative)

    for invalid in ("missing/absent.nc", "intake-fixture/../outside.nc",
                    (folder / "linked.nc").relative_to(volume.parent).as_posix()):
        rejected = subprocess.run([importer, "--import-mounted=" + invalid], capture_output=True, text=True)
        assert rejected.returncode == 1 and json.loads(rejected.stdout)["type"] == "error", rejected
    expected = hashlib.sha256(source.read_bytes()).hexdigest()
    copied = subprocess.run([importer, "--import-mounted-selection=" + selection, "--expect-sha256", expected],
                            check=True, capture_output=True, text=True)
    result = json.loads(copied.stdout)
    assert result["sha256"] == expected
    published = pathlib.Path("/data/programs") / source.name
    assert pathlib.Path(result["path"]) == published and published.read_bytes() == source.read_bytes()
    published.unlink()

    real_fsync = os.fsync
    removed = source.with_suffix(".removed")

    def remove_source_after_sync(descriptor):
        real_fsync(descriptor)
        source.rename(removed)

    # Wait until the destination bytes are durable, then remove the source
    # before the importer checks its identity and publishes the file.
    with patch("os.fsync", side_effect=remove_source_after_sync):
        try:
            import_mounted(relative, volume.parent, published.parent, expected)
        except ValueError as error:
            assert str(error) == "Program source was removed during import", error
        else:
            raise AssertionError("Importer published a program after its source disappeared")
    assert not published.exists()
    removed.rename(source)

    with tempfile.TemporaryDirectory(dir="/data/home", prefix="mounted-picker-") as staging:
        root = pathlib.Path(staging)
        screens = root / "data/screens/src"
        interface = screens / "intake"
        interface.mkdir(parents=True)
        (interface / "interface.yaml").write_text(
            'schema_version: "0.1"\nid: intake\ntitle: Intake\ndescription: Mounted program fixture\n')
        (interface / "package.yaml").write_text(
            'schema_version: "0.1"\npackage_id: intake\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
        shared_relative = "shared/device-v1/responsive"
        shared = screens / shared_relative
        shared.mkdir(parents=True)
        packaged = pathlib.Path("/data/sd/data/screens/src") / shared_relative
        shutil.copyfile(packaged / "local-programs.yaml", interface / "home.yaml")
        shutil.copyfile(packaged / "mounted-programs.yaml", shared / "mounted-programs.yaml")
        (root / "programs").mkdir()
        run = subprocess.run(
            ["/usr/bin/smoothie-control", "--sd", root, root / "state", root, "400", "240",
             "--theme", "/usr/share/smoothie-control/themes/material-dark.yaml",
             "--tap", "245,210", "--wait", "mounted-scan", "--tap", "110,56",
             "--tap", "200,210", "--wait", "mounted-import"],
            check=True, capture_output=True, text=True, timeout=180,
        )
        frames = [json.loads(line) for line in run.stdout.splitlines() if line.startswith('{"type":"frame"')]
        assert frames and not any(frame["failed_reads"] or frame["missing_assets"] for frame in frames), run.stdout
        assert any(frame["step"] == "wait:mounted-scan" for frame in frames), run.stdout
        assert published.is_file(), f"Picker did not publish the selected file: {run.stdout}\n{run.stderr}"
        assert hashlib.sha256(published.read_bytes()).hexdigest() == expected
        published.unlink()
PYTHON

printf 'pi-packaged-program-intake phase: review screen rendering\n'
SC_HOST_TARGET=pi SC_HOST_EMULATED=1 /usr/bin/python3 - "$program" <<'PY'
import json
import pathlib
import shutil
import subprocess
import sys
import tempfile

screen = """schema_version: "0.1"
id: home
title: Program review
frame: none
root:
  id: root
  kind: container
  layout: {direction: column, padding: 8, gap: 4}
  style: {background: background}
  children:
    - id: review
      kind: button
      text: Review
      layout: {width: 120, height: 40}
      events: {activate: [{kind: set_setting, key: program_library.review, value: part.nc}]}
    - id: endpoint
      kind: text
      layout: {height: 40}
      style: {foreground: foreground}
      %s
"""
with tempfile.TemporaryDirectory(prefix="smoothie-intake-render-", dir="/data/home") as scratch:
    root = pathlib.Path(scratch)
    interface = root / "data/screens/src/replay"
    interface.mkdir(parents=True)
    (interface / "interface.yaml").write_text(
        'schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Synthetic program review fixture\n')
    (interface / "package.yaml").write_text(
        'schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    library = root / "programs"
    library.mkdir()
    shutil.copyfile(sys.argv[1], library / "part.nc")
    command = ["/usr/bin/smoothie-control", "--sd", root, root / "state", root, "400", "240",
               "--theme", "/usr/share/smoothie-control/themes/material-dark.yaml"]

    def render(content, steps):
        (interface / "home.yaml").write_text(screen % content)
        run = subprocess.run(command + steps, check=True, capture_output=True, text=True, timeout=90)
        frames = [json.loads(line) for line in run.stdout.splitlines() if line.startswith('{"type":"frame"')]
        assert frames and not any(frame["failed_reads"] or frame["missing_assets"] for frame in frames), run.stdout
        return frames[-1]["fnv"]

    actual = render(
        """bindings: {text: 'live.program_review.type == "result" ? concat("X ", fmt(at(live.program_review.programmed_endpoint_bounds_mm.X, 0), 0), " to ", fmt(at(live.program_review.programmed_endpoint_bounds_mm.X, 1), 0)) : "Awaiting review"'}""",
        ["--tap", "60,28", "--wait", "program-review"],
    )
    expected = render('text: "X 1 to 3"', ["--tap", "60,28"])
    waiting = render('text: "Awaiting review"', [])
    assert expected != waiting, "Reference review and waiting screens rendered identically"
    assert actual == expected, (
        f"Rendered review did not match the expected endpoints: actual {actual}, "
        f"expected {expected}, waiting {waiting}"
    )
PY
printf '{"type":"result","suite":"pi-packaged-program-intake","status":"passed"}\n'
