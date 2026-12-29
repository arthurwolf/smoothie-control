"""Exercise an operator film on a private server with the pinned simulated board."""
import argparse
import hashlib
from contextlib import redirect_stdout
import json
import os
from pathlib import Path
import subprocess
import tomllib
from urllib.parse import quote

from fixture import ROOT, isolated
from emulation import Image, MODES, settings, identity as board_identity
import mill_trace
import plot_contact
from tools.take_export import index as chapter_index
import portrait_take
from tools import operator_take, process_take
from tools.processes import PLANS
from tools.movie import validate
from tools.failed_movie import attempt, reviewing
from failed_history import publisher
from capture_device import render_device
from workshop_film import check_review, digest
from delivery_result import verify_delivery
from delivery_picture import delivery_picture
from work_picture_evidence import inspect_picture
from milling_evidence import verify_slot
from process_evidence import verify_process
from placement_evidence import Setup
from plotter_evidence import Reference, drawing


def verify_firmware(firmware):
    lock = tomllib.loads((ROOT.parent/"firmware.lock").read_text())
    record = json.loads(firmware.with_name("build.json").read_bytes())
    if (record["staged_inventory_sha256"]!=lock["smoothiev2"]["staged_inventory_sha256"]
            or record["smoothiev2_commit"]!=lock["smoothiev2"]["commit"]
            or record["binary_sha256"]!=lock["gate"]["binary_sha256"]
            or digest(firmware)!=record["binary_sha256"]):
        raise ValueError("This acceptance run requires the pinned simulated board and its build record")
    return record


def mill_setup(private, child):
    """Read the actual loaded configuration after filming. Do not retain card contents."""
    board = quote(child["board"], safe="")
    session = quote(child["session"], safe="")
    config = private.get(f"boards/{board}/config")
    definition = private.get(f"sessions/{session}/machine_definition")
    if (config.get("is_loaded_by_firmware") is not True or not config.get("text")
            or definition.get("machine_id") != child["machine"]):
        raise ValueError("Missing loaded configuration or different mill definition")
    encoded = json.dumps(definition, sort_keys=True, separators=(",", ":"), allow_nan=False)
    return dict(config_sha256=hashlib.sha256(config["text"].encode()).hexdigest(),
                definition_sha256=hashlib.sha256(encoded.encode()).hexdigest())


def exact_board(session, boards, proof):
    if (len(boards) != 1 or type(session["boards"]) is not int or session["boards"] != 1
            or len(session["running"]) != 1 or session["board_image"]["emulation"] != "exact"):
        raise ValueError("Expected one exact board")
    expected = board_identity(boards[0], "exact", proof["session"])
    child = session["running"][0]
    if (any(type(child.get(k)) is not type(v) or child[k] != v for k, v in expected.items())
            or child["machine"] != proof["machine"]
            or not child["image_sha256"] == session["firmware"]["binary_sha256"]
            == session["board_image"]["image_sha256"]):
        raise ValueError("Recording and firmware child differ")
    return child


def verify_pocket_board(session, boards, proof):
    """Link the coordinate observations to the exact live firmware incarnation."""
    child = exact_board(session, boards, proof)
    selected = proof["coordinates"]["selected"]["owner"]
    parked = proof["coordinates"]["parked"]["owner"]
    for owner in (selected, parked):
        if (owner.get("controller") != proof["controller"] or owner.get("started") != child["started_at"]
                or any(type(owner.get(k)) is not type(child[k]) or owner[k] != child[k]
                       for k in ("board", "machine", "session", "pid", "restarts"))
                or any(type(owner.get(k)) is not int or owner[k] < 0 for k in ("connection", "surface"))):
            raise ValueError("Control coordinates belong to another board or connection")
    if selected != parked:
        raise ValueError("Control connection changed between selection and inspection")


# Private source clone ONLY: retain accepted user-authorized failed movie history
# in the same exact canonical machine page, not a disconnected clone.
PRIVATE_HISTORY = Path("/home/arthur/dev/smoothieware/smoothie-bench/docs/acceptance-journeys-2026-12-23/rust-history")
PRIVATE_BACKEND = {
    "smoothie-bench": "03099690eb428050478990095b38b6a8dd53d577a86f877d4ab7a2e952d1da6a",
    "smoothie-bench-sim": "36f425e8a5784a82f2f8be15fa52fb236a50b5b267014a06186eb50ababe1867",
    "smoothie-bench-firmware": "97ed8364300f9075685e7f0913df896118ca05ae92bc3a230e28743528e8defe",
    "build.json": "9e0f2ffc28165d0d7c8ff4ada3f96896c228f6b9df90ff86adfe6b739e9b259b",
    "images.json": "4f7cad696ba2a428bb0bb304632d240719937831d2b1424d11b777c9580e470a",
}

def verify_private_backend(server, firmware):
    server=server.resolve(strict=True)
    if server.name!="smoothie-bench" or firmware!=server.with_name("smoothie-bench-firmware"):
        raise ValueError("F01 realtime diagnostic requires the exact sibling private backend")
    for name, expected in PRIVATE_BACKEND.items():
        path=server.with_name(name)
        if not path.is_file() or path.is_symlink() or digest(path)!=expected:
            raise ValueError(f"F01 private backend identity mismatch: {name}")

def private_realtime_endpoint(private, directory, server):
    receipt=json.loads((directory/"fixture.json").read_bytes())
    pid=receipt.get("pid")
    base=private.base
    prefix="http://127.0.0.1:"
    port=base[len(prefix):] if base.startswith(prefix) else ""
    if (not port.isascii() or not port.isdecimal() or port.startswith("0") or
        not 1<=int(port)<=65535 or receipt.get("endpoint")!=base or
        receipt.get("diagnostic_unpinned") is not False or type(pid) is not int or pid<=0 or
        Path(receipt.get("root","")).resolve()!=directory/"data" or
        Path(receipt.get("server","")).resolve()!=server.resolve(strict=True) or
        Path(f"/proc/{pid}").stat().st_uid!=os.getuid() or
        Path(f"/proc/{pid}/exe").resolve(strict=True)!=server.resolve(strict=True)):
        raise ValueError("F01 realtime diagnostic private process identity mismatch")
    return base

def run(binary, server, firmware, directory, operation, fps, timeout, offscreen=True, viewport=None,
        emulation="exact", buffered=False, full=False, live_percent=None, sync_every=1, pocket=False, smart_camera=False):
    if operation!="reference" or emulation!="exact" or buffered or full or live_percent is not None or pocket or smart_camera or offscreen is not True:
        raise ValueError("This private diagnostic runner is only for the exact offscreen F01 reference")
    if not (PRIVATE_HISTORY/"plotter.html").is_file() or not (PRIVATE_HISTORY/"history/failed-movie-request.json").is_file():
        raise ValueError("Missing canonical failed movie history")
    with attempt(publisher(operation, root=PRIVATE_HISTORY)):
        return _record(binary, server, firmware, directory, operation, fps, timeout, offscreen, viewport,
                       emulation, buffered, full, live_percent, sync_every, pocket, smart_camera)


def _record(binary, server, firmware, directory, operation, fps, timeout, offscreen, viewport,
            emulation, buffered, full, live_percent, sync_every, pocket, smart_camera):
    if offscreen is not True:
        raise ValueError("Operator films require --offscreen")
    if smart_camera and (operation != "mill" or buffered or emulation != "exact"):
        raise ValueError("Smart camera qualification requires a confirmed exact mill job")
    if pocket and (operation != "mill" or buffered or emulation != "exact"):
        raise ValueError("Pocket milling requires exact firmware and confirmed playback")
    if operation == "portrait" and (emulation != "exact" or full or buffered or live_percent is not None):
        raise ValueError("The portrait needs exact firmware, confirmed playback and ordinary workshop pacing")
    directory=directory.absolute()
    firmware=firmware.resolve(strict=True)
    if live_percent is not None and (emulation != "exact" or (operation != "mill" and operation not in PLANS) or operation == "place"):
        raise ValueError("A simulator rate needs a workpiece and exact firmware")
    if full and operation != "mill" and (operation not in PLANS or operation == "place"):
        raise ValueError("This operation has no filmed stock resolution change")
    if buffered and (emulation != "exact" or operation not in ("mill","reference", *PLANS)):
        raise ValueError("Buffered playback needs a job on the pinned SmoothieV2 firmware")
    identity=verify_firmware(firmware)
    verify_private_backend(server, firmware)
    if operation == "delivery" and emulation != "exact":
        raise ValueError("A delivery does not start an emulated board")
    image = None if operation == "delivery" else Image.select(server.resolve(strict=True), firmware, emulation)
    with isolated(server,directory,firmware) as private:
        if image:
            settings(private, emulation)
        if private.room()["revision"] or private.get("boards")["items"]:
            raise ValueError("Expected an unused simulated workshop")
        print(json.dumps(dict(type="progress",operation=operation,endpoint=private.base,
                              path=str(directory),firmware=identity["binary_sha256"])),flush=True)
        args=dict(binary=binary.resolve(strict=True),endpoint=private.base,folder=directory/"take",
                  fps=fps,timeout=timeout,metrics=directory/"metrics.jsonl",offscreen=offscreen,viewport=viewport,sync_every=sync_every)
        with (directory/"operator.jsonl").open("x",buffering=1) as output,redirect_stdout(output):
            if operation == "portrait":
                card_hashes = {}
                portrait_take.film(**args, observe_card=plot_contact.card_reader(private, image, card_hashes))
            elif operation in ("mill","delivery"):
                operator_take.film(**args,pocket=pocket,smart_camera=smart_camera,delivery_only=operation=="delivery",buffered=buffered,
                                   live_percent=live_percent,full=full)
            else:
                endpoint=private_realtime_endpoint(private, directory, server)
                process_take.film(**args,process=operation,buffered=buffered,full=full,live_percent=live_percent,
                                  private_realtime_endpoint=endpoint)
        boards=private.get("boards")["items"]
        room=private.room()
        with (directory/"boards.json").open("x") as out:
            json.dump(boards,out)
        with (directory/"room.json").open("x") as out:
            json.dump(room,out)
        running=[]
        if image:
            if not boards:
                raise ValueError("Missing live board observation")
            for board in boards:
                running.append(image.observe(private, board["definition"]["board_id"], board["session_id"]))
        if operation in ("draw", "portrait"):
            child, = running
            if child["restarts"] != 0:
                raise ValueError("The plotter restarted before contact collection")
            contact_hash = plot_contact.collect(private, directory, child, operation)
            if image.observe(private, child["board"], child["session"]) != child:
                raise ValueError("The plotter changed during contact collection")
        if pocket:
            if len(running) != 1:
                raise ValueError("Expected only the mill board in this workshop")
            child = running[0]
            setup = mill_setup(private, child)
            chapters = json.loads((directory / "take/workshop.chapters.json").read_bytes())
            if chapters["observation"]["session"] != child["session"]:
                raise ValueError("The filmed mill session changed before trace collection")
            trace_sha256 = mill_trace.collect(private, directory, chapters["observation"])
            if image.observe(private, child["board"], child["session"]) != child or mill_setup(private, child) != setup:
                raise ValueError("Board or settings changed while collecting the executed trace")
    # Retain the checked process identities even if an offline assertion fails.
    # A running child cannot be queried again after the private bench closes.
    observed = dict(operation=operation, pocket=pocket, smart_camera=smart_camera, buffered=buffered, full=full, live_percent=live_percent, server=digest(server), client=digest(binary),
                    firmware=identity, boards=len(boards), endpoint=private.base, fps=fps, offscreen=offscreen, sync_every=sync_every,
                    board_image=image.inputs() if image else None, running=running)
    if operation in ("draw", "portrait"):
        observed.update(contact_sha256=contact_hash)
        if operation == "portrait":
            observed.update(card_contacts=card_hashes)
    if pocket:
        observed.update(trace_sha256=trace_sha256, mill_setup=setup)
    with (directory/"session.json").open("x") as out:
        json.dump(observed, out, indent=2)
    takes=recordings(directory, binary, observed, boards, room)
    if operation == "portrait":
        from portrait_schedule import save_card
        previous = None
        for take in takes[1:]:
            folder = Path(take["path"]).parent
            reviewing(folder)
            take["schedule"] = save_card(folder, take, previous)
            previous = take["process"]
    result=dict(type="summary", takes=takes, **observed)
    with (directory/"result.json").open("x") as out:
        json.dump(result,out,indent=2)
    print(json.dumps(result),flush=True)


def recordings(directory, binary, session, boards, room):
    operation = session["operation"]
    buffered = session["buffered"]
    if session["client"] != digest(binary) or session["boards"] != len(boards):
        raise ValueError("The live take refers to a different executable or board count")
    takes=[]
    root = directory/"take"
    names = {"place":("setup","placement"), "draw":("reference","drawing"), "reference":("reference",)}
    cards = {}
    previous = None
    if operation == "portrait":
        if buffered is not False or session.get("full") or session.get("live_percent") is not None:
            raise ValueError("Unexpected portrait playback settings")
        cards = portrait_take.cards()
        if set(session.get("card_contacts", {})) != set(cards):
            raise ValueError("Missing or unexpected portrait contact receipts")
        names["portrait"] = ("reference", *cards)
    shots = [root/name/"shot.json" for name in names.get(operation,("",))]
    reference = None
    if set(root.rglob("shot.json")) != set(shots):
        raise ValueError("Unexpected or missing operation takes")
    setup = None
    for shot in shots:
        folder=shot.parent
        reviewing(folder)
        script=json.loads(shot.read_bytes())
        count=validate(script,folder)
        header=json.loads((folder/"take.json").read_bytes())
        if (header["executable"]["sha256"]!=digest(binary) or not header["jsonl"] or
                header["manual"] or header["endpoint"]!=session["endpoint"] or header.get("offscreen",False) is not session["offscreen"]):
            raise ValueError("The live take refers to a different executable or workshop")
        if header.get("sync_every",1) != session.get("sync_every",1):
            raise ValueError("The live take used a different storage policy")
        check_review(binary,folder,count,session["fps"])
        video=folder/"workshop.mp4"
        chapters=json.loads((folder/"workshop.chapters.json").read_bytes())
        render = render_device(folder)
        target = chapters.get("render_target")
        timing_hash = digest(folder/"timing.jsonl")
        if (chapters.get("timing_sha256") != timing_hash or chapters.get("binary_sha256") != session["client"]
                or chapters.get("script_sha256") != header["script_sha256"]
                or chapters.get("frames") != count or chapters.get("fps") != session["fps"]
                or chapters.get("slowdown") != 1):
            raise ValueError("Chapters do not match the recorded run and its presentation clock")
        if not isinstance(target, dict) or target.get("type") != "render_target" or any(
                target.get(key) != value for key, value in render.items() if key != "offscreen"):
            raise ValueError("Missing or mismatched offscreen hardware receipt")
        if not chapters["observation"] or not chapters["captions"]:
            raise ValueError("Missing chapters or findings")
        if operation=="delivery":
            verify_delivery(room,boards,chapters["observation"])
        take=dict(path=str(video),frames=count,sha256=digest(video),
                  timing_sha256=timing_hash,observed=chapters["observation"])
        dates = chapter_index(folder/"timing.jsonl", 1)[0].get("source_dates")
        if dates != chapters.get("source_dates") or (dates and dates.get("video_sha256", take["sha256"]) != take["sha256"]):
            raise ValueError("Chapter dates do not belong to this native recording")
        if dates:
            take["source_dates"] = dates
        take["render"] = render
        if shot == shots[0]:
            product = (operator_take.MILL if operation in ("delivery","mill") else
                       PLANS["draw" if operation in ("reference", "portrait") else operation].machine)
            take["overview"] = delivery_picture(folder/"timing.jsonl", product)
        if operation=="mill":
            expected = operator_take.POCKET if session.get("pocket") else operator_take.PATH
            if chapters["observation"].get("smart_camera", False) is not session.get("smart_camera", False):
                raise ValueError("Mill camera selection differs from the requested take")
            if chapters["observation"]["program"] != expected:
                raise ValueError("Wrong milling program")
            operator_take.admitted_program(folder, operator_take.MILL_PROGRAMS[expected])
            if chapters["observation"].get("buffered") is not buffered:
                raise ValueError("Milling playback and evidence differ")
            take["slot"]=verify_slot(folder/"timing.jsonl", buffered, chapters["observation"],
                                     live_percent=session.get("live_percent"),full=session.get("full",False))
            if session.get("pocket"):
                verify_pocket_board(session, boards, take["slot"])
                take["slot"]["executed_trace"] = mill_trace.verify(directory, session["trace_sha256"], take["slot"])
        elif operation in ("reference", "draw", "portrait") and folder.name == "reference":
            register = Reference(buffered, plan=next(iter(cards.values())).plan if cards else None)
            register.read(folder/"timing.jsonl")
            reference = register.review(chapters["observation"], header)
            take["reference"] = reference
        elif operation == "portrait":
            card = cards[folder.name]
            card.check_file(root)
            proof = portrait_take.verify_card(folder/"timing.jsonl", card.plan, chapters["observation"],
                                              card.info, previous=previous)
            child = exact_board(session, boards, proof)
            if child["restarts"] != 0:
                raise ValueError("The referenced plotter board restarted")
            if previous is None:
                take["reference_identity"] = drawing(reference, proof, plan=card.plan)
            take["process"] = proof
            take["plot_contact"] = plot_contact.verify(folder, session["card_contacts"][folder.name],
                                                       proof, proof, board=child)
            take["inspection"] = inspect_picture(folder, card.plan, proof)
            previous = proof
        elif operation=="place" and folder.name=="setup":
            plan=PLANS[operation]
            start=Setup(plan)
            start.read(folder/"timing.jsonl")
            setup=start.reviewed(chapters["observation"], digest(root/plan.program))
            take["setup"]=setup
        elif operation in PLANS:
            observed = chapters["observation"]
            plan = PLANS[operation]
            if observed["process"] != operation or (plan.digest and observed["program_sha256"] != plan.digest):
                raise ValueError("Unexpected process or program in the recorded chapters")
            if not plan.digest and digest(directory/"take"/plan.program) != observed["program_sha256"]:
                raise ValueError("Placement program changed after recording the setup")
            take["process"] = verify_process(folder/"timing.jsonl", plan, observed, buffered=buffered,
                                               full=session.get("full",False),setup=setup,live_percent=session.get("live_percent"))
            if plan.inspection:
                take["inspection"] = inspect_picture(folder, plan, take["process"])
            if operation == "draw":
                if not reference:
                    raise ValueError("Missing plotter reference")
                take["reference_identity"] = drawing(reference, take["process"])
        takes.append(take)
    if len(takes) != len(shots):
        raise ValueError("Incorrect number of verified films")
    if operation in ("portrait", "draw"):
        key = "sheet_contact" if operation == "portrait" else "plot_contact"
        takes[-1][key] = plot_contact.verify(directory, session["contact_sha256"],
                                                         takes[1]["process"], takes[-1]["process"])
    return takes


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("binary","server","firmware","directory"):
        parser.add_argument(name,type=Path)
    parser.add_argument("--operation",choices=["mill","delivery","reference","portrait",*PLANS],default="mill")
    parser.add_argument("--fps",type=int,choices=range(12,61),default=24)
    parser.add_argument("--timeout",type=int,default=600)
    parser.add_argument("--offscreen",action="store_true",default=True)
    parser.add_argument("--sync-every",type=int,default=1,choices=range(1,65),metavar="1..64")
    parser.add_argument("--full",action="store_true",help="Require the visible Machine View resolution change")
    parser.add_argument("--pocket", action="store_true")
    parser.add_argument("--smart-camera", action="store_true")
    parser.add_argument("--buffered",action="store_true",help="Require motion, firmware file end and fresh idle for a short job")
    parser.add_argument("--live-percent",type=int,choices=sorted(process_take.LIVE_KEYS))
    parser.add_argument("--emulation",choices=MODES,default="exact")
    parser.add_argument("--viewport",type=int,nargs=2)
    try:
        run(**vars(parser.parse_args()))
    except (OSError,ValueError,RuntimeError,KeyError,TypeError,subprocess.SubprocessError,KeyboardInterrupt) as error:
        print(json.dumps(dict(type="error",error=str(error) or "Cancelled")),flush=True)
        raise SystemExit(1)
