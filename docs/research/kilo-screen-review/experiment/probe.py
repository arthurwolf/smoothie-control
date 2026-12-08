import json
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parent
phase, pid, start, boot = sys.argv[1:5]
proc = pathlib.Path(f"/proc/{int(pid)}")
capture = phase == "capture"
total = 20 if capture else len(json.loads((root / "models.json").read_text())["models"]) * 20 if (root / "models.json").exists() else 100
count = len(list((root / "images").glob("*.png"))) if capture else len(list((root / "results").glob("kilo-*.json")))
retry = phase == "retry"
if retry:
    started_at = (root / "gateway.identity").stat().st_mtime_ns
    count = sum(file.stat().st_mtime_ns >= started_at for file in (root / "results").glob("kilo-*.json"))
    total = int(sys.argv[5])
result = root / "gateway.exit"
try:
    fields = (proc / "stat").read_text().rsplit(")", 1)[1].split()
    live = fields[0] != "Z" and fields[19] == start and pathlib.Path("/proc/sys/kernel/random/boot_id").read_text().strip() == boot
except FileNotFoundError:
    live = False
if not capture and result.exists():
    done = result.read_text().strip() == "0" and count == total
    status = "done" if done else "error"
elif capture and count == total and not live:
    status = "done"
else:
    status = "running" if live else "error"
what = "Capturing Smoothie Control review frames" if capture else "Retrying missing Smoothie Control model reviews" if retry else "Reviewing Smoothie Control frames through paid proxies"
report = dict(job_id=f"smoothie-kilo-screen-review-{phase}-{start}", status=status,
              percent=min(100, 100 * count / total), message=f"{what} ({count}/{total})",
              details=f"What: {what}\nWhy: Same images for each reviewer\nNow: {count} of {total} records written\nNext: Check coverage and render the comparison")
if status == "error":
    report["error"] = "Experiment process exited or disappeared before completing its expected records"
print(json.dumps(report))
