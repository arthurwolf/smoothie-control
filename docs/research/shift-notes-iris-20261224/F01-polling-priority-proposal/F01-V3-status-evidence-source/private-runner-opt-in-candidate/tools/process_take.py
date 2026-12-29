"""Film a manufacturing operation on an isolated simulated bench.

Use a new folder. Placement reads the nozzle position before making its
program. Drawing references the empty plotter before fitting the pen.
"""
from __future__ import annotations

import hashlib
import json
from pathlib import Path

if __package__:
    from .operator_take import Workshop, Take, arguments, main, isolated, fixture, item, panel_safe, require, admitted_program, same_blank
    from .machine_tools import choose
    from .fittings import place
    from .resolution_take import LIVE_KEYS, full_resolution, live_speed, pace_clock
    from .processes import PLANS, PLOTTER, SCARA, at_machine, clean, pick_program, placement_visible, result
    from . import plotter_take
    from .work_picture import move_to_result
else:
    from operator_take import Workshop, Take, arguments, main, isolated, fixture, item, panel_safe, require, admitted_program, same_blank
    from machine_tools import choose
    from fittings import place
    from resolution_take import LIVE_KEYS, full_resolution, live_speed, pace_clock
    from processes import PLANS, PLOTTER, SCARA, at_machine, clean, pick_program, placement_visible, result
    import plotter_take
    from work_picture import move_to_result


class Operation(Workshop):
    def enter(self, plan, powered):
        self.wait("workshop", 120)
        self.wait("models_ready", 120)
        state = self.observe()
        obj = item(state, plan.machine)
        require(obj["powered"] is powered, "The machine power state changed")
        host = obj["id"]
        self.frame(host, 1.65, 24, 10)
        self.point("machine/use/" + host, 0.8)
        self.wait("view/settled")
        return host

    def unpack_machine(self, plan):
        wanted = self.shop(plan.products, own=(), expand=plan.benches, caption=plan.caption)
        self.unpack(wanted, plan.products)
        return self.enter(plan, False)

    def prepare_process(self, plan):
        require(plan.machine != PLOTTER, "Reference the unloaded plotter first")
        host = self.unpack_machine(plan)
        self.fit_parts(plan, host)
        self.power_machine(host, stock=plan.machine != SCARA)
        return host

    def fit_parts(self, plan, host, *, parked=None):
        self.setup_view()
        for index, (sku, receiver) in enumerate(plan.fittings, 1):
            self.chapter(f"fit-{index}", "Fit the " + plan.products[sku] + ".")
            product = item(self.observe(), sku)
            key = product["id"]
            placement = {"at_mm": plan.offset} if sku == plan.sheet and receiver == "bed" else {}
            if parked:
                placement["parked"] = parked
            mounted = place(self, host, product, receiver, **placement)
            if parked:
                self.wait(f"stock/{host}/ready", 120)
                self.quiet(host, spindle=False)
            if receiver in ("spindle", "turning") and not mounted["tight"]:
                self.tool_view()
                choose(self, host, "wrench")
                self.wait(f"item/{key}/tight")
                self.setup_view()
            if plan.grip and sku == plan.sheet:
                self.phase_grip(host, plan.grip, key, sku)
            attached = item(self.observe(), sku)
            require(attached["id"] == key and attached["mounted_on"] == host and not attached["warning"],
                    "Check the fitting of " + product["name"])
            self.still(f"fitted-{index}")

    def power_machine(self, host, *, stock):
        self.point("workshop/home")
        self.wait("view/front")
        self.point("operator/on/" + host, 0.9)
        self.wait(f"item/{host}/powered", 120)
        if stock:
            self.wait(f"stock/{host}/ready", 120)

    def phase_grip(self, host, grip, key, sku):
        self.chapter("secure", "Secure the stock before switching on the board.")
        self.tool_view()
        if item(self.observe(), sku)["held"] != grip:
            choose(self, host, grip, key)
            self.wait(f"item/{key}/{grip}")
        if grip != "chucked" and not item(self.observe(), sku)["tight"]:
            choose(self, host, "wrench", key)
        self.wait(f"item/{key}/tight")

    check_start = staticmethod(clean)
    measure_result = staticmethod(result)

    def start_position(self, plan, host):
        self.chapter("panel", "Open Smoothie Control and check the machine.")
        self.connect(host)
        self.quiet(host, spindle=bool(plan.grip))
        jobs = {"unknown", "idle", "complete"} if plan.machine == PLOTTER else {"unknown", "idle"}
        identity, before = at_machine(plan, self.idle_sample(host, stock=plan.machine != SCARA), jobs)
        self.check_start(plan, before)
        self.still("before")
        return identity, before

    def placement_view(self, host):
        for i, (azimuth, elevation) in enumerate(((12, 38), (115, 30), (-90, 36), (178, 45))):
            self.take.step("placement_camera", target=host, number=1, frames=self.frames(1.7 if not i else 0.9),
                           azimuth_deg=azimuth, elevation_deg=elevation, radius_m=0.042)
            self.wait("view/free")
            if placement_visible(self.observe(), host):
                return
        raise RuntimeError("The camera cannot see the component and both contacts")

    def inspect_process(self, plan, host, finished):
        self.panel("device-close")
        self.wait("panel/closed")
        if plan.machine == SCARA:
            self.placement_view(host)
        elif plan.inspection:
            move_to_result(self, plan, host, finished=finished)
        elif plan.centre:
            self.part_view(host, list(plan.centre), plan.radius, 62, -10)
            self.wait(f"stock/{host}/{plan.effect}", 120)
        else:
            self.take.step("camera", frames=self.frames(1.6), azimuth_deg=15,
                           elevation_deg=62, radius_m=0.46)
        self.still("result")
        self.take.step("hold", frames=self.frames(3))
        self.point("workshop/home")
        self.wait("view/front")
        self.point("workshop/leave")
        self.wait("view/room")
        self.still("workshop")
        self.take.step("hold", frames=self.frames(1.5))

    def operate(self, plan, host, initial, *, buffered=False, pacing=None):
        identity, before = initial
        self.chapter("program", f"Copy {plan.program} to the controller and select it for review.")
        path = self.select_program(plan.program)
        if plan.centre:
            self.part_view(host, list(plan.centre), plan.radius, 32, -15)
            self.wait(f"stock/{host}/ready", 120)
        self.still("selected")
        self.chapter("start", plan.operation)
        state = self.idle_sample(host, stock=plan.machine != SCARA)
        current, selected = at_machine(plan, state, {"selected"})
        self.check_start(plan, selected)
        if pacing:
            pace_clock(selected, pacing["after"])
        require(current == identity and panel_safe(state)["path"] == path, "The setup or file changed")
        if plan.machine == SCARA:
            require(pick_program(selected) == pick_program(before), "The nozzle moved before Start")
        else:
            same_blank(before["workpiece"], selected["workpiece"])
        self.play_selected(host, buffered=buffered, activity="running", timeout=600)
        self.quiet(host, spindle=bool(plan.grip))
        self.wait(f"stock/{host}/{plan.effect}", 120)
        state = self.idle_sample(host, stock=plan.machine != SCARA)
        current, after = at_machine(plan, state, {"complete", "unknown"} if buffered else {"complete"})
        require(current == identity, "The machine, tool, workpiece or session changed")
        require(panel_safe(state)["path"] in ("", path), "Controller changed files during playback")
        if pacing:
            pace_clock(after, pacing["after"])
        measured = self.measure_result(plan, selected, after)
        self.still("stopped" if buffered else "complete")
        self.inspect_process(plan, host, after)
        return measured


def film(binary: Path, endpoint: str, folder: Path, process: str, fps=24, slow=False, timeout=3600,
         metrics=None, gpu_spans=False, offscreen=True, viewport=None, buffered=False, full=False, live_percent=None, sync_every=1,
         private_realtime_endpoint=None):
    isolated(endpoint)
    reference_only = process == "reference"
    if private_realtime_endpoint is not None:
        require(reference_only and not buffered and offscreen is True and private_realtime_endpoint==endpoint,
                "Realtime opt-in is private exact reference only")
    plan = PLANS["draw" if reference_only else process]
    require(not (reference_only and full), "Reference has no workpiece")
    require(not full or plan.machine != SCARA, "The placement table has no stock resolution")
    if live_percent is not None:
        require(type(live_percent) is int and live_percent in LIVE_KEYS and not reference_only and plan.machine != SCARA,
                "Live speed requires a visible stock pacing strip")
    pacing = None
    resolution = None
    options = ["--fps", str(fps), "--size", "1600", "900", "--video", *Take.film_options(offscreen, viewport, sync_every)]

    def capture(target, extra, samples):
        return Take(binary, endpoint, target, options=options + extra, timeout=timeout,
                    metrics=samples, gpu_spans=gpu_spans, private_realtime_endpoint=private_realtime_endpoint)

    def start(take):
        if slow:
            take.step("speed", permille=500)
        return Operation(take, fps)

    def close(take, kind, **findings):
        summary = take.finish()
        extras = take.export(process=kind, **findings)
        return dict(kind=kind, video=take.video, sidecars=extras, frames=summary["frames"], timing=summary["timing"])

    initial = None
    parked = None
    outputs = []
    if plan.machine == PLOTTER:
        folder.mkdir(exist_ok=False)
        samples = metrics.with_name("reference-" + metrics.name) if metrics is not None else None
        reference = fixture(plotter_take.REFERENCE, plotter_take.DIGEST)
        program = fixture(plan.program, plan.digest)
        expected = plan.digest
        with capture(folder / "reference", ["--input", "program", reference], samples) as take:
            operation = start(take)
            # Popen returns before the viewer has written its launch record.
            operation.wait("workshop", 120, show=False)
            admitted_program(folder / "reference", plotter_take.DIGEST)
            parked = plotter_take.reference(operation, plan, buffered=buffered)
            outputs.append(close(take, "reference", buffered=buffered, parked=parked,
                                 program_sha256=plotter_take.DIGEST))
        if reference_only:
            print(json.dumps(dict(type="result", process=process, buffered=buffered, parked=parked,
                                  program=str(reference),sha256=plotter_take.DIGEST,takes=outputs)),flush=True)
            return
        folder /= "drawing"
    elif plan.machine == SCARA:
        folder.mkdir(exist_ok=False)
        samples = metrics.with_name("setup-" + metrics.name) if metrics is not None else None
        with capture(folder / "setup", [], samples) as take:
            operation = start(take)
            host = operation.prepare_process(plan)
            initial = operation.start_position(plan, host)
            source = pick_program(initial[1])
            operation.panel("device-close")
            operation.wait("panel/closed")
            outputs.append(close(take, "setup", position=initial[1]))
        program = folder / plan.program
        with program.open("xb") as target:
            target.write(source)
        expected = hashlib.sha256(source).hexdigest()
        folder /= "placement"
    else:
        expected = plan.digest
        program = fixture(plan.program, expected)
    with capture(folder, ["--input", "program", program], metrics) as take:
        operation = start(take)
        if initial is None:
            host = plotter_take.resume(operation, plan, parked) if parked else operation.prepare_process(plan)
            if live_percent is not None:
                pacing = live_speed(operation, host, live_percent)
            if full:
                resolution = full_resolution(operation, host)
            initial = operation.start_position(plan, host)
            if pacing:
                pace_clock(initial[1], pacing["after"])
            if parked:
                require(initial[0][:3] + [initial[0][5]] == parked["identity"],
                        "A new board session cannot use the old reference")
            if full:
                require(initial[1]["workpiece"]["mode"] == "full", "Resolution changed before connection")
        else:
            host = operation.enter(plan, True)
            current = operation.start_position(plan, host)
            require(current[0][:3] + current[0][4:] == initial[0][:3] + initial[0][4:]
                    and pick_program(current[1]) == source,
                    "The machine or nozzle changed between takes")
            initial = current
        admitted_program(folder, expected)
        effect = operation.operate(plan, host, initial, buffered=buffered, pacing=pacing)
        outputs.append(close(take, process, buffered=buffered, resolution=resolution, pacing=pacing, session=initial[0][2], observed=effect, program_sha256=expected))
    print(json.dumps(dict(type="result", process=process, buffered=buffered, resolution=resolution, pacing=pacing, session=initial[0][2], observed=effect,
                          program=str(program), sha256=expected,
                          takes=outputs, speed_permille=500 if slow else 1000)), flush=True)


if __name__ == "__main__":
    parser = arguments(__doc__, playback=True)
    parser.add_argument("process", choices=["reference",*sorted(PLANS)])
    parser.add_argument("--full", action="store_true", help="Switch from Optimized to Full through Machine View")
    parser.add_argument("--live-percent", type=int, choices=sorted(LIVE_KEYS),
                        help="Set the simulator rate with Machine View before Start")
    main(film, parser)
