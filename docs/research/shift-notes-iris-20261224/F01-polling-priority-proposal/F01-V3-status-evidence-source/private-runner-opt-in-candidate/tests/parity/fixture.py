"""Private server for native integration tests. Never connects to an existing workshop."""
from contextlib import ExitStack, contextmanager
import json
import os
from pathlib import Path
import secrets
import signal
import socket
import subprocess
import sys
import threading
from urllib.request import build_opener, ProxyHandler, Request

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT))

# These deliberately isolated fixtures never send their requests to a proxy.
urlopen = build_opener(ProxyHandler({})).open


def ports():
    """Choose one API port and four adjacent board pairs while holding every reservation."""
    def bind(stack, port):
        sock = stack.enter_context(socket.socket())
        sock.bind(("127.0.0.1", port))
        return sock.getsockname()[1]
    # The board binds only when its parcel opens, minutes after these sockets
    # close. Keep its ports out of the kernel's outgoing connection pool.
    pool = Path("/proc/sys/net/ipv4/ip_local_port_range")
    low, high = map(int, pool.read_text().split()) if pool.exists() else (32768, 65535)
    candidates = [p for p in range(10000, 65529, 8) if p+7 < low or p > high]
    for _ in range(32):
        with ExitStack() as stack:
            api = bind(stack, 0)
            if api < 10000:
                continue
            try:
                base = bind(stack, secrets.choice(candidates) if candidates else 0)
                if not 10000 <= base <= 65528:
                    continue
                for port in range(base+1,base+8):
                    bind(stack,port)
            except OSError:
                continue
            return api, base
    raise RuntimeError("Cannot reserve adjacent loopback ports for the private simulator")


def stop_group(proc, timeout=15):
    """Ask the supervisor to drain its own children before any forced group cleanup."""
    if proc.poll() is None:
        proc.terminate()
    try:
        proc.wait(timeout)
    except subprocess.TimeoutExpired:
        if os.name == "posix":
            os.killpg(proc.pid, signal.SIGKILL)
        else:
            proc.kill()
        proc.wait()
        raise RuntimeError(f"Child {proc.pid} failed to release its processes in {timeout} seconds")
    if os.name == "posix":
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except ProcessLookupError:
            return
        raise RuntimeError(f"Child {proc.pid} exited without releasing all its subprocesses")


def execute(command, *, timeout=180, check=True, **kwargs):
    """Run a bounded check in a dedicated group. Reap any interrupted helpers."""
    data = kwargs.pop("input",None)
    if data is not None:
        kwargs["stdin"] = subprocess.PIPE
    if kwargs.pop("capture_output", False):
        kwargs.update(stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    process = subprocess.Popen(command, start_new_session=os.name=="posix", **kwargs)
    try:
        out, err = process.communicate(data,timeout=timeout)
        result = subprocess.CompletedProcess(command, process.returncode, out, err)
        if check:
            result.check_returncode()
        return result
    finally:
        stop_group(process)


@contextmanager
def termination():
    if threading.current_thread() != threading.main_thread():
        yield
        return
    def interrupt(number, frame):
        signal.signal(number,signal.SIG_IGN)
        raise KeyboardInterrupt
    signals = [signal.SIGTERM]
    if hasattr(signal,"SIGHUP"):
        signals.append(signal.SIGHUP)
    previous = {s:signal.signal(s,interrupt) for s in signals}
    try:
        yield
    finally:
        for number, old in previous.items():
            signal.signal(number,old)


class Bench:
    def __init__(self, base):
        self.base = base
        self.serial = 0
        self.emulator = None

    def get(self, path, *, timeout=15):
        with urlopen(self.base + '/api/v1/' + path, timeout=timeout) as response:
            return json.load(response)

    def board(self, board_id, action):
        if action not in ('start', 'stop', 'restart'):
            raise ValueError('Invalid board action')
        request = Request(self.base + '/api/v1/boards/' + board_id + '/' + action, data=b'{}',
                          headers={'Content-Type': 'application/json'})
        with urlopen(request, timeout=30) as response:
            return json.load(response)

    def room(self):
        return self.get('workshops/default')

    def apply(self, operation):
        self.serial += 1
        revision = self.room()['revision']
        payload = json.dumps(dict(command_id=f'fixture_{self.serial}', commands=[operation])).encode()
        request = Request(self.base + '/api/v1/workshops/default/commands', data=payload,
                          headers={'Content-Type': 'application/json', 'If-Match': f'"rev-{revision}"'})
        with urlopen(request, timeout=30) as response:
            return json.load(response)


# Do not allow a fixture to override process paths, network listeners or storage.
RUNTIME_SETTINGS = frozenset({
    "boards.emulation", "workpiece.default_pitch_mm", "session.strict_compatibility",
    "session.on_board_restart", "resolution.default_mode", "resolution.target_pixels_per_cell",
    "resolution.memory_budget_mb", "resolution.probe_pitch_mm", "pace.window_us",
    "pace.probe_window_us", "pace.lag_engage_us", "pace.lag_release_us",
    "pace.is_auto_resume", "recorder.auto_start",
})


def effective_overrides(settings):
    if settings is None:
        return {}
    if not isinstance(settings,dict) or settings.keys() - RUNTIME_SETTINGS:
        raise ValueError("Only runtime server settings can be locked by the fixture")
    env = {}
    for key,value in settings.items():
        if type(value) not in (str,int,float,bool):
            raise ValueError(f"Expected a scalar for {key}")
        name = "SMOOTHIE_BENCH__" + key.upper().replace(".","__")
        env[name] = json.dumps(value, allow_nan=False)
    return env


@contextmanager
def isolated(server, directory, firmware=None, *, allow_unpinned=False, renderer="off", locked_settings=None):
    """Fail closed if the exact child never announces the requested port and data root."""
    if renderer not in ("off", "gpu"):
        raise ValueError("Choose off or gpu for the private renderer")
    overrides = effective_overrides(locked_settings)
    directory = Path(directory).absolute()
    directory.mkdir()
    port, board = ports()
    base = f"http://127.0.0.1:{port}"
    env = {k:v for k,v in os.environ.items() if not k.startswith("SMOOTHIE_BENCH__")
           and k not in ("IRIS_SIM_F01_REALTIME_ENDPOINT","IRIS_PRIVATE_PANEL_REALTIME_STATUS_URL")}
    env["XDG_CONFIG_HOME"] = str(directory/"config")
    env["XDG_STATE_HOME"] = str(directory/"state")
    env["XDG_DATA_HOME"] = str(directory/"share")
    env["TMPDIR"] = str(directory)
    env.update(overrides)
    data = directory / "data"
    command = [Path(server).resolve(strict=True), "--bind", "127.0.0.1", "--port", str(port),
               "--data-dir", data, "--no-ui", "--render", renderer, "--board-port-base", str(board)]
    if firmware is not None:
        command.extend(["--firmware",Path(firmware).resolve(strict=True)])
    if allow_unpinned:
        if firmware is None:
            raise ValueError("A diagnostic run must name the unpinned firmware")
        command.append("--allow-unpinned-firmware")
    listening = f"API listening on {base} data_dir={data}".encode()
    ready = threading.Event()
    started = threading.Event()
    errors = []

    def pipe(stream, log):
        try:
            with stream:
                for line in stream:
                    log.write(line)
                    if line.rstrip().endswith(listening):
                        started.set()
                        ready.set()
        except OSError as error:
            errors.append(str(error))
        finally:
            ready.set()

    with termination(), (directory/"server.log").open("xb",buffering=0) as log:
        proc = subprocess.Popen(command, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, start_new_session=os.name=="posix")
        reader = threading.Thread(target=pipe,args=(proc.stdout,log),name="simulator-log",daemon=True)
        try:
            reader.start()
            receipt = dict(type="fixture", server=str(command[0]), pid=proc.pid, endpoint=base,
                           root=str(data), board_base=board, diagnostic_unpinned=allow_unpinned)
            if overrides:
                receipt["locked_settings"] = locked_settings
            with (directory/"fixture.json").open("x") as file:
                json.dump(receipt,file)
            if not ready.wait(45) or not started.is_set() or proc.poll() is not None:
                raise RuntimeError(f"Private server did not start. Read {log.name}")
            bench = Bench(base)
            bench.room()
            try:
                yield bench
            except Exception:
                if firmware is not None and proc.poll() is None:
                    if __package__:
                        from .failure_capture import retain
                    else:
                        from failure_capture import retain
                    result = retain(bench, directory)
                    try:
                        print(json.dumps(result), flush=True)
                    except (OSError, ValueError):
                        pass
                raise
            if proc.poll() is not None:
                raise RuntimeError(f"Private server exited during capture. Read {log.name}")
        finally:
            try:
                stop_group(proc)
            finally:
                if reader.ident is not None:
                    reader.join(timeout=5)
                    if reader.is_alive() or errors:
                        raise RuntimeError(f"Incomplete private server log {log.name}: {errors}")
        if proc.returncode:
            raise RuntimeError(f"Private server shutdown failed ({proc.returncode}). Read {log.name}")


def provision(bench, catalogue_id):
    """Prepare a workshop machine through the same revisioned operations as the shop."""
    product = next(item for item in bench.get('shop/catalogue')['items'] if item['id'] == catalogue_id)
    line = dict(catalogue_id=catalogue_id, quantity=1)
    order = bench.apply(dict(place_order=dict(lines=[line], slot_id=None)))
    parcel, = order['changed']
    result = bench.apply(dict(unpack_parcel=dict(item_id=parcel)))
    room = bench.room()
    item = next(room['items'][key] for key in result['changed']
                if key in room['items'] and room['items'][key]['catalogue_id'] == catalogue_id)
    body = dict(template_id=product['machine']['template'], name=f"{item['name']} ({item['item_id']})",
                create_board=True)
    req = Request(bench.base + '/api/v1/machines/from_template', data=json.dumps(body).encode(),
                  headers={'Content-Type': 'application/json'})
    with urlopen(req, timeout=30) as response:
        definition = json.load(response)
    machine = definition['machine_id']
    boards = [row['definition']['board_id'] for row in bench.get('boards')['items']
              if row['definition']['machine_id'] == machine]
    if not boards:
        raise ValueError('Provisioning returned no boards')
    bench.apply(dict(attach_machine=dict(item_id=item['item_id'], machine_id=machine, board_ids=boards)))
    return bench.get('machines/' + machine)
