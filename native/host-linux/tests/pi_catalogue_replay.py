"""Interface fixtures shared by the headless denial test and the guest touch replay."""
import argparse
import hashlib
import json
import os
import pty
import select
import subprocess
import termios
from pathlib import Path
from pi_settings_persistence_replay import replace_after_load


def fixture(folder, name, home):
    folder.mkdir(parents=True)
    (folder / "interface.yaml").write_text(
        f'schema_version: "0.1"\nid: {name}\ntitle: {name}\ndescription: Fixture\n')
    (folder / "package.yaml").write_text(
        f'schema_version: "0.1"\npackage_id: {name}\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (folder / "home.yaml").write_text(home)


def stage_catalogue(root, panel):
    base = root / "data/screens/src"
    fixture(base / "replay", "replay", """schema_version: '0.1'
id: catalogue-replay
root:
  id: root
  kind: container
  layout: {direction: column}
  children:
    - id: storage
      kind: button
      text: Storage
      layout: {height: 56}
      events:
        activate: [{kind: navigate, target: shared/device-v1/responsive/storage.yaml}]
    - id: select
      kind: button
      text: Select
      layout: {height: 56}
      events:
        activate: [{kind: set_setting, key: interface.select, value: 'sd:target'}]
""")
    staged = root / "data/screens/incoming/target" if panel else root / "incoming"
    fixture(staged, "target", """schema_version: '0.1'
id: installed
root:
  kind: button
  id: previous
  text: Previous interface
  events:
    activate: [{kind: set_setting, key: interface.select, value: 'sd:replay'}]
""")
    return base, staged


def replay(app, theme, shared, root, panel=False):
    base, staged = stage_catalogue(root, panel)
    relative = Path("device-v1/responsive/storage.yaml")
    storage = base / "shared" / relative
    storage.parent.mkdir(parents=True)
    storage.write_bytes((shared / relative).read_bytes())
    icons = storage.parent / "icons"
    icons.mkdir()
    for icon in ("arrow-left.png", "player-stop.png"):
        (icons / icon).write_bytes((shared / relative.parent / "icons" / icon).read_bytes())
    manifest = root / "manifest"
    manifest.write_text(hashlib.sha256(storage.read_bytes()).hexdigest() +
                        "  " + storage.relative_to(root).as_posix() + "\n")
    state = root / "state"
    state.mkdir()
    selection = state / "interface"
    selection.write_text("v2:sd:replay\n")
    out = root / "frames"
    out.mkdir()
    env = {k: v for k, v in os.environ.items() if not k.startswith("SC_MACHINE_")}
    env.update(SC_HOST_TARGET="pi", SC_HOST_EMULATED="1", SC_PI_TEST_SOURCE_MANIFEST=str(manifest))
    size = ("800", "480") if panel else ("400", "240")
    command = [str(app), "--sd", str(root), str(state), str(out), *size, "--theme", str(theme),
               "--tap-id", "storage"]
    # Scripted input has no evdev timestamp. It must not publish files or
    # refresh the trusted catalogue, even with a matching source manifest.
    if panel:
        command += ["--tap-id", "pi_pack_review", "--wait", "pack-check"]
        result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=180)
    else:
        command += ["--tap-id", "shared_storage_recheck", "--wait", "screen-check"]
        result = replace_after_load(command, env, root, out, install_pack=True)
    if result.returncode:
        raise RuntimeError(result.stderr[-1200:])
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith("{")]
    screens = [bytes.fromhex(f["screen_id_hex"]).decode() for f in frames if f.get("type") == "frame"]
    if any(f.get("missing_assets") or f.get("failed_reads") for f in frames):
        raise RuntimeError("Storage check has missing content")
    if screens[:2] != ["catalogue-replay", "shared-storage"] or screens[2:] != ["shared-storage"] * (len(screens) - 2):
        raise RuntimeError(f"Unexpected interface sequence: {screens}")
    if selection.read_text() != "v2:sd:replay\n" or not (base / "replay/home.yaml").is_file():
        raise RuntimeError("Scripted input changed the saved selection")
    if staged.exists() != panel or (base / "target").exists() == panel:
        raise RuntimeError("Unexpected installation state")
    if not any(f.get("appliance_denials") == 1 for f in frames):
        raise RuntimeError("No rejected activation on storage page")
    print(json.dumps(dict(type="result", suite="pi-scripted-storage-denial", panel=panel, screens=screens)))


def replay_damaged_selection(app, theme, root):
    base = root / "data/screens/src"
    broken = base / "broken"
    fixture(broken, "broken", "not a screen\n")
    state = root / "state"
    state.mkdir()
    selection = state / "interface"
    saved = b"v2:sd:broken\n"
    selection.write_bytes(saved)
    env = {k: v for k, v in os.environ.items() if not k.startswith("SC_MACHINE_")}
    env.update(SC_HOST_TARGET="pi", SC_HOST_EMULATED="1")

    def boot(name, block_output=False):
        out = root / name
        out.mkdir()
        if block_output:
            (out / "frame-00.png").mkdir()
        return subprocess.run([str(app), "--sd", str(root), str(state), str(out),
                               "400", "240", "--theme", str(theme)], env=env,
                              text=True, capture_output=True, timeout=120)

    master, slave = pty.openpty()
    try:
        before = termios.tcgetattr(slave)
        env.update(SC_MACHINE_SERIAL=os.ttyname(slave), SC_MACHINE_GENERATION="v1")
        failed = boot("unreadable")
        if termios.tcgetattr(slave) != before or select.select([master], [], [], 0)[0]:
            raise RuntimeError("Damaged startup configured the serial port or sent controller traffic")
    finally:
        os.close(slave)
        os.close(master)
        env.pop("SC_MACHINE_SERIAL", None)
        env.pop("SC_MACHINE_GENERATION", None)
    if failed.returncode != 4 or "no interface could be started" not in failed.stderr:
        raise RuntimeError(f"Unexpected damaged-pack result {failed.returncode}: {failed.stderr[-600:]}")
    if selection.read_bytes() != saved:
        raise RuntimeError("Failed startup rewrote the saved selection")
    fixture(base / "spare", "spare", """schema_version: '0.1'
id: spare-home
root: {kind: text, id: spare_ready, text: Ready}
""")
    restored = boot("fallback")
    frames = [json.loads(line) for line in restored.stdout.splitlines() if line.startswith("{")]
    screens = [bytes.fromhex(f["screen_id_hex"]).decode() for f in frames if f.get("type") == "frame"]
    if restored.returncode or screens != ["spare-home"] or selection.read_bytes() != saved:
        raise RuntimeError(f"Fallback did not preserve the damaged selection: {screens} {restored.stderr[-600:]}")
    blocked = boot("blocked", block_output=True)
    if blocked.returncode != 5 or '"type":"frame"' in blocked.stdout:
        raise RuntimeError("The host reported a frame it could not save")
    print(json.dumps(dict(type="result", suite="pi-damaged-interface", screens=screens)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    for name in ("app", "theme", "shared", "workspace"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    for panel in (False, True):
        root = args.workspace.resolve() / ("install" if panel else "rescan")
        replay(args.app.resolve(), args.theme.resolve(), args.shared.resolve(), root, panel)
    replay_damaged_selection(args.app.resolve(), args.theme.resolve(), args.workspace.resolve() / "damaged")
