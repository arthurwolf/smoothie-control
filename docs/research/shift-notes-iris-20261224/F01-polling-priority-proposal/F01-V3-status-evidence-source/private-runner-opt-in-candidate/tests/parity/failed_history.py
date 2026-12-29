"""Preserve verified failed movies in the native machine history, never in the pass registry."""
from __future__ import annotations

from datetime import datetime, timezone
import hashlib
from html import escape
import json
import os
from pathlib import Path
import re
import shutil
import stat
import tempfile
from zoneinfo import ZoneInfo

import history_age
import history_bundle
import failed_history_pending
from tools.failed_source import empty_take


ROOT = Path(__file__).resolve().parents[3] / "docs/acceptance-journeys-2026-12-23/rust-history"
FAMILIES = dict(F01="plotter", F02="lathe", F03="mill", F04="mill-atc", F05="laser",
                F06="printer", F07="printer-atc", F08="hotwire", F09="waterjet")
OPERATIONS = dict(reference="F01", draw="F01", portrait="F01", turn="F02", mill="F03",
                  delivery="F03", rotary="F04", engrave="F05", print="F06")
OPERATIONS["bench-turn"] = "F02"
PARIS = ZoneInfo("Europe/Paris")


def sha(path):
    if path.is_symlink() or not path.is_file():
        raise ValueError(f"Expected regular file {path}")
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def retain(path, destination, expected=None):
    if path.is_symlink() or not path.is_file():
        raise ValueError(f"Missing original {path.name}")
    digest = expected or sha(path)
    if not destination.exists():
        with tempfile.NamedTemporaryFile(dir=destination.parent, delete=False) as copy:
            temporary = Path(copy.name)
            try:
                with path.open("rb") as source:
                    shutil.copyfileobj(source, copy, length=1 << 20)
                copy.flush()
                os.fsync(copy.fileno())
                if sha(temporary) != digest:
                    raise ValueError(f"Copy mismatch for {path.name}")
                os.link(temporary, destination)
            finally:
                temporary.unlink()
    if sha(destination) != digest:
        raise ValueError(f"Different retained bytes at {destination}")
    return digest


def retain_tail(folder, target, source):
    """Preserve loose pictures without assigning them a place on the movie clock."""
    hashes = {}
    for image in sorted(folder.glob("??????.png")):
        if not re.fullmatch(r"[0-9]{6}[.]png", image.name) or int(image.stem) < source["frames"]:
            continue
        name = "unpaired-" + image.name
        hashes[name] = retain(image, target / name)
    failure = source.get("failure") or {}
    if failure.get("diagnostic") and type(failure.get("frame")) is int:
        name = f'failure-{failure["frame"]:06}.png'
        path = folder / "diagnostic" / name
        if (Path(failure["diagnostic"]).name == name and path.is_file()
                and not path.is_symlink() and not path.parent.is_symlink()):
            hashes[name] = retain(path, target / name)
    if not hashes:
        return {}
    receipt = target / "additional-images.json"
    data = dict(timing_sha256=source["timing_sha256"], accepted=False,
                included_in_movie=False, files=hashes)
    if not receipt.exists():
        with receipt.open("x") as out:
            json.dump(data, out, indent=2)
    if receipt.is_symlink() or json.loads(receipt.read_bytes()) != data:
        raise ValueError("Changed images outside the movie timeline")
    return dict(hashes, **{receipt.name: sha(receipt)})


def date(value):
    if value is None:
        return "unrecorded"
    stamp = datetime.fromtimestamp(value // 1_000_000, timezone.utc).astimezone(PARIS)
    return f'<time datetime="{stamp.isoformat()}">{stamp:%Y-%m-%d %H:%M:%S} Paris</time>'


def fragment(code, prior, relative, result, note):
    source, movie = result["source"], result["movie"]
    failure = source["failure"] or {}
    frame = failure.get("frame")
    stop = f'frame {frame}' if frame is not None else f'last saved frame {source["frames"] - 1}'
    reason = escape(result["reason"] if failure.get("outcome") == "cancelled"
                    else failure.get("error") or result["reason"])
    render = source["render"]
    label = "no captured sequence"
    if movie:
        label = "partial diagnostic" if movie.get("operation") != "verify" else "full capture · failed review"
    origin = f'<a href="#ref-{prior}">{prior}</a> · ' if prior else ""
    first = source.get("first_request_unix_us") or source["started_unix_us"]
    stale = history_age.relation(first) == "BEFORE"
    style = "filter:grayscale(1);" if stale else ""
    age = ""
    if first:
        seconds = int(datetime.now(timezone.utc).timestamp()) - first // 1_000_000
        age = f' · {seconds // 60} min before publication' if seconds >= 0 else ""
    if stale:
        age += " · STALE · before 25 December review"
    omitted = "".join(f'<p class="hold">{escape(line)}</p>' for line in source["omissions"])
    names = ["timing.jsonl.gz", "take.json", "shot.json", "archive.json"]
    if movie:
        names.extend(["audio.wav", "FAILED.json"])
        display = (f'<video controls preload="metadata" style="{style}width:100%;height:auto" '
                   f'aria-label="{code} FAILED" src="{relative}/FAILED.mp4"></video>')
        media_info = f'{source["frames"]} frames at {source["fps"]} fps · stereo 48 kHz'
        encode_date = f' · Encode {date(movie.get("encode_started_unix_us"))}'
        media_details = (f'<p>Last frame request {date(source.get("last_request_unix_us"))} · '
                         f'Decode verified {date(movie["verified_unix_us"])}</p>'
                         f'<p>Movie SHA-256 <code style="overflow-wrap:anywhere">{movie["file"]["sha256"]}</code></p>')
    else:
        display = (f'<a href="{relative}/failure-000000.png"><img alt="{code} · failure before frame 0" '
                   f'style="{style}width:100%;height:auto" src="{relative}/failure-000000.png"></a>')
        media_info = "0 frames"
        encode_date = media_details = ""
    links = " · ".join(f'<a href="{relative}/{name}">{name}</a>' for name in names)
    return (
        f'<article id="ref-{code}" data-failed-timing="{source["timing_sha256"]}">'
        f'<span class="ref">{code}</span><span class="hold">FAILED · {label} · Unreviewed</span>'
        f'<h2>{origin}{escape(stop)} · {reason}</h2>'
        f'<details><summary>Recording request · {escape(note["timestamp"])}</summary>'
        f'<blockquote>{escape(note["request"])}</blockquote><code style="overflow-wrap:anywhere">'
        f'{escape(note["transcript"])}</code></details>'
        f'<p><span class="native-film-badge">NATIVE RUST · DESKTOP</span> · offscreen · '
        f'{escape(render["adapter"])} · {source["width"]} × {source["height"]} · '
        f'{media_info}</p><p>Capture start {date(first)}{age}{encode_date}</p>'
        f'{omitted}{display}'
        f'<details><summary>Capture and playback evidence</summary><p>{links}</p>{media_details}'
        f'<p>Client SHA-256 <code style="overflow-wrap:anywhere">{source["executable_sha256"]}</code></p>'
        f'<p>{escape(result["reason"])}</p></details></article>'
    )


def _sync_publication_file(path):
    """Sync one known regular publication artifact, refusing replacements."""
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK | os.O_CLOEXEC)
    try:
        before = os.fstat(fd)
        if not stat.S_ISREG(before.st_mode):
            raise ValueError("Expected regular publication artifact")
        os.fsync(fd)
        after = os.fstat(fd)
        named = path.lstat()
        def identity(value):
            return (value.st_dev, value.st_ino, value.st_size, value.st_mtime_ns, value.st_ctime_ns)
        if identity(before) != identity(after) or identity(after) != identity(named):
            raise ValueError("Publication artifact changed during sync")
    finally:
        os.close(fd)


def _sync_publication_directory(path):
    fd = os.open(path, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW | os.O_CLOEXEC)
    try:
        os.fsync(fd)
    finally:
        os.close(fd)


def _durable_movie_publication(page, assets, target, hashes, extra, html):
    """Do not acknowledge a failed movie until its destination is durable.

    Run under the existing family publication lock, including on idempotent
    retries. Sync the exact current archive and its page-owned dependencies,
    then directory entries bottom-up. No unrelated history traversal.
    """
    files = [target / name for name in set(hashes) | set(extra) | {"timing.jsonl.gz", "archive.json"}]
    backups = [path for path in target.glob("prior-*.html.bytes")
               if re.fullmatch(r"prior-[a-f0-9]{64}[.]html[.]bytes", path.name)]
    if not backups:
        raise ValueError("Missing retained pre-publication page")
    for backup in backups:
        if sha(backup) != backup.name[6:70]:
            raise ValueError("Changed retained pre-publication page")
    files.extend(backups)
    files.extend([page, page.with_name(page.name + ".review-evidence.json")])
    age = re.search(r'<script id="review-video-age-v1" defer src="([^"]+)"></script>', html)
    if age and re.fullmatch(re.escape(page.stem) + r"/age-[a-f0-9]{16}[.]js", age[1]):
        files.append(page.parent / age[1])
    for path in files:
        _sync_publication_file(path)
    for path in (target, assets, page.parent):
        _sync_publication_directory(path)


def publish(folder, result, family, *, prior=None, root=ROOT):
    """Keep immutable local media before making it visible. Preserve every earlier entry."""
    import fcntl

    slug = FAMILIES[family]
    page = root / (slug + ".html")
    source = result["source"]
    movie = result["movie"]
    timing = source["timing_sha256"]
    if (result["status"] != "FAILED" or result["accepted"] is not False
            or source["render"]["offscreen"] is not True or not re.fullmatch("[0-9a-f]{64}", timing)):
        raise ValueError("Missing or inconsistent failed native capture receipt")
    if movie is None:
        if result.get("kind") != "failed_native_still" or source != empty_take(folder):
            raise ValueError("A screenshot cannot replace a captured sequence")
    elif (movie["frames"] != source["frames"] or movie["channels"] != 2 or movie["timing_sha256"] != timing
          or json.loads((folder / "FAILED.json").read_bytes()) != result):
        raise ValueError("Diagnostic movie does not belong to this recording")
    note = json.loads((root / "history/failed-movie-request.json").read_bytes())
    assets = root / slug
    assets.mkdir(exist_ok=True)
    if assets.is_symlink() or page.is_symlink():
        raise ValueError("History must be local to the requested machine")
    relative = f"{slug}/failed-{timing}"
    target = root / relative
    target.mkdir(exist_ok=True)
    if target.is_symlink():
        raise ValueError("Expected page-owned storage")
    checks = {"timing.jsonl": timing, "take.json": None, "shot.json": None}
    media = "FAILED.mp4" if movie else "failure-000000.png"
    if movie:
        checks.update({"FAILED.mp4": movie["file"]["sha256"], "audio.wav": None, "FAILED.json": None})
    hashes = {name: retain(folder / name, target / name, expected) for name, expected in checks.items()}
    history_bundle.timeline(target, timing)
    extra = {}
    if movie:
        history_bundle.check_movie(target, timing, hashes[media])
        extra = retain_tail(folder, target, source)
    else:
        hashes[media] = retain(folder / "diagnostic" / media, target / media, source["image_sha256"])
    with (assets / ".history.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        original = page.read_bytes()
        html = original.decode()
        marker = f'data-failed-timing="{timing}"'
        code = (prior + "-FAILED") if prior else f"{family}-D{timing[:12].upper()}"
        record = dict(code=code, prior=prior, family=family, accepted=False, files=hashes, request=note["id"])
        if marker in html:
            if html.count(marker) != 1 or f'src="{relative}/{media}"' not in html:
                raise ValueError("Conflicting diagnostic history")
            registry = target / "archive.json"
            if registry.is_symlink():
                raise ValueError("Changed archive registry")
            saved_record = json.loads(registry.read_bytes())
            if movie:
                # A same-timing movie is not proof of the requested prior.
                # Verify the complete record and the exact matching article.
                articles = re.findall(
                    rf'<article\b(?=[^>]*\bid="ref-{re.escape(code)}")'
                    rf'(?=[^>]*\bdata-failed-timing="{timing}")[^>]*>(.*?)</article>',
                    html, re.DOTALL)
                if (saved_record != record or len(articles) != 1
                        or html.count(f'id="ref-{code}"') != 1
                        or f'src="{relative}/{media}"' not in articles[0]
                        or prior and (html.count(f'id="ref-{prior}"') != 1
                                      or f'href="#ref-{prior}"' not in articles[0])):
                    raise ValueError("Conflicting diagnostic history binding")
            elif saved_record["files"] != hashes:
                raise ValueError("Changed archive registry")
            history_bundle.declare(page, target, {**hashes, **extra}, source["executable_sha256"])
            if movie:
                _durable_movie_publication(page, assets, target, hashes, extra, html)
            return page
        if html.count("</main>") != 1 or f'<span class="ref">{family}</span>' not in html:
            raise ValueError("Unexpected machine history")
        if prior and (not re.fullmatch(f"{family}-R[0-9]+", prior) or html.count(f'id="ref-{prior}"') != 1):
            raise ValueError("Missing original machine attempt")
        if f'id="ref-{code}"' in html:
            raise ValueError("Diagnostic reference already assigned")
        registry = target / "archive.json"
        if not registry.exists():
            with registry.open("x") as out:
                json.dump(record, out, indent=2)
        if json.loads(registry.read_bytes()) != record:
            raise ValueError("Diagnostic source identity changed")
        history_bundle.declare(page, target, {**hashes, **extra}, source["executable_sha256"])
        before = hashlib.sha256(original).hexdigest()
        retain(page, target / ("prior-" + before + ".html.bytes"), before)
        article = fragment(code, prior, relative, result, note)
        revised = history_age.package(page, html.replace("</main>", article + "</main>"), assets)
        with tempfile.NamedTemporaryFile(dir=root, delete=False) as output:
            pending = Path(output.name)
            try:
                output.write(revised.encode())
                output.flush()
                os.fsync(output.fileno())
                os.fchmod(output.fileno(), page.stat().st_mode & 0o777)
                if page.read_bytes() != original:
                    raise ValueError("Concurrent history update. Retained movie is ready to embed")
                os.replace(pending, page)
            finally:
                pending.unlink(missing_ok=True)
        if page.read_bytes() != revised.encode():
            raise ValueError("History changed after publication")
        if movie:
            _durable_movie_publication(page, assets, target, hashes, extra, revised)
        return page


def publisher(operation=None, *, family=None, root=ROOT):
    if family is not None and (family not in FAMILIES or operation is not None):
        raise ValueError("Use one known machine family or one operator film")
    family = family or OPERATIONS.get(operation)
    if family is None:
        return None

    def append(folder, result):
        def destination(folder, result, family, *, prior=None):
            return publish(folder, result, family, prior=prior, root=root)
        page = failed_history_pending.publish_verified(folder, result, family, publish=destination)
        print(json.dumps(dict(type="artifact", kind="failed_history", path=str(page), accepted=False)), flush=True)
    return append
