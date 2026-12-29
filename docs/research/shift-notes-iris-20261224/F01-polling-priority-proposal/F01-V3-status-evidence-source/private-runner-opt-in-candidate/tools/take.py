"""Synchronous receipts over the native client's JSON lines channel.

Only the native client has a network connection. The director can perform
visible gestures and read the state the client presents. It never retries
commands, even when a frame or an acknowledgement was lost.
"""
from __future__ import annotations

import json
import math
import os
from pathlib import Path
import queue
import signal
import subprocess
import sys
import threading
import time
from typing import TextIO

if __package__:
    from .frame_space import CaptureTarget
    from .take_timing import parse_line, validate_video
    from .frame_sync import Storage, interval
else:
    from frame_space import CaptureTarget
    from take_timing import parse_line, validate_video
    from frame_sync import Storage, interval


def interrupt_on_termination() -> None:
    def stop(signum, _):
        signal.signal(signum, signal.SIG_IGN)
        raise KeyboardInterrupt

    signal.signal(signal.SIGTERM, stop)
    if hasattr(signal, "SIGHUP"):
        signal.signal(signal.SIGHUP, stop)


class Take:
    @staticmethod
    def film_options(offscreen=True, viewport=None, sync_every=1):
        if offscreen is not True:
            raise ValueError("Native film capture requires --offscreen")
        return Take.display_options(True, viewport, sync_every)

    @staticmethod
    def display_options(offscreen=False, viewport=None, sync_every=1):
        options = ["--offscreen"] if offscreen else []
        if viewport is not None:
            if __package__:
                from .frame_space import request
            else:
                from frame_space import request
            options.extend(["--viewport", *map(str, request(viewport))])
        if interval(sync_every) > 1:
            options.extend(["--sync-every", str(sync_every)])
        return options

    def __init__(self, binary: Path, endpoint: str, folder: Path, *,
                 script: Path | None = None, options=(), output: TextIO | None = None,
                 timeout: float = 600, metrics: Path | None = None, gpu_spans: bool = False,
                 private_realtime_endpoint: str | None = None):
        if not math.isfinite(timeout) or timeout <= 0:
            raise ValueError("Expected a positive timeout in seconds")
        if gpu_spans and metrics is None:
            raise ValueError("--gpu-spans needs --metrics NEW_FILE.jsonl")
        self.command = [binary.resolve(strict=True)]
        if metrics is not None:
            self.command.extend(["--metrics", metrics])
            if gpu_spans:
                self.command.append("--gpu-spans")
        self.command.extend([endpoint, script or "--jsonl", folder])
        if script is not None:
            self.command.append("--jsonl")
        self.command.extend(options)
        self.offscreen = "--offscreen" in options
        # Default removes both inherited flags; only the exact private caller
        # conveys the endpoint to this single child, never global environment.
        self.private_realtime_endpoint = private_realtime_endpoint
        if private_realtime_endpoint is not None and (not self.offscreen or private_realtime_endpoint != endpoint):
            raise ValueError("Private realtime endpoint mismatch")
        self.recording_video = "--video" in options
        self.render_target = None
        self.storage = Storage()
        self.stream = script is None
        self.timeout = timeout
        self.output = output or sys.stdout
        self.lines = queue.Queue(maxsize=16)
        self.discard = threading.Event()
        self.output_closed = threading.Event()
        self.serial = 0
        self.frame = -1
        self.last_frame = None
        self.summary = None
        self.video = None
        self.folder = Path(folder)
        self.video_receipt = None
        self.size = None
        self.ended = False

    def __enter__(self) -> Take:
        if __package__:
            from .failed_movie import opening
        else:
            from failed_movie import opening
        opening()
        env=os.environ.copy()
        env.pop("IRIS_SIM_F01_REALTIME_ENDPOINT",None)
        env.pop("IRIS_PRIVATE_PANEL_REALTIME_STATUS_URL",None)
        if self.private_realtime_endpoint is not None:
            env["IRIS_SIM_F01_REALTIME_ENDPOINT"]=self.private_realtime_endpoint
        self.child = subprocess.Popen(
            self.command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, env=env,
            start_new_session=(os.name == "posix"))
        self.reader = threading.Thread(target=self._read, name="film-receipts", daemon=True)
        try:
            self.reader.start()
            if self.offscreen:
                self._bind_texture()
        except BaseException:
            self._close()
            raise
        return self

    def _bind_texture(self) -> None:
        # The Rust runner attaches the texture before processing any input.
        # Do not let even the first workshop gesture precede its receipt.
        deadline = time.monotonic() + self.timeout
        for expected in ("sequence", "take", "render_target"):
            row = self._receive(deadline)
            if row is None or row["type"] != expected:
                raise ValueError(f"Missing native capture header {expected}")
            if expected == "take":
                target = CaptureTarget(row)
                if not target.texture:
                    raise ValueError("The director did not receive an offscreen take")
        target.bind(row)
        if row["device_type"] not in ("IntegratedGpu", "DiscreteGpu"):
            raise ValueError("Native films require a physical graphics adapter")
        self.render_target = row
        if __package__:
            from .failed_movie import registered
        else:
            from failed_movie import registered
        registered(self.folder)

    def _offer(self, message) -> None:
        # A terminated child may have filled the queue before the director
        # observed an error. Do not retain large unread buffers after exit.
        while not self.discard.is_set():
            try:
                self.lines.put(message, timeout=0.1)
                return
            except queue.Full:
                continue

    def _read(self) -> None:
        try:
            while not self.discard.is_set():
                line = self.child.stdout.readline(16 * 1024 * 1024 + 1)
                if not line:
                    break
                if len(line) > 16 * 1024 * 1024 or not line.endswith(b"\n"):
                    raise ValueError("Oversized or incomplete client receipt")
                self._offer(line)
        except Exception as error:
            self._offer(error)
        finally:
            self.output_closed.set()
            self._offer(None)

    def _receive(self, deadline: float) -> dict | None:
        try:
            line = self.lines.get(timeout=max(0.0, deadline - time.monotonic()))
        except queue.Empty:
            raise TimeoutError(f"No client receipt after frame {self.frame}") from None
        if isinstance(line, Exception):
            raise line
        if line is None:
            return None
        row = parse_line(line)
        self.output.write(line.decode("utf-8"))
        self.output.flush()
        self.storage.observe(row)
        if self.render_target is not None and row["type"] in ("sequence", "take", "render_target"):
            raise ValueError("Native capture header repeated after texture attachment")
        if row["type"] == "error":
            raise RuntimeError(f"{row.get('id')}: {row.get('error', 'Capture failed')}")
        if self.summary and row["type"] != "result":
            raise RuntimeError("Capture continued after the summary")
        if row["type"] == "artifact" and "frame" in row:
            if self.video_receipt or row["frame"] != self.frame + 1:
                raise RuntimeError(f"Missing frame {self.frame + 1}")
            self.frame += 1
            self.last_frame = row
            self.size = row.get("width"), row.get("height")
        if row["type"] == "artifact" and "video" in row:
            if self.video_receipt or self.summary or "decode" not in row:
                raise RuntimeError("Unexpected video receipt")
            self.video = row["video"]
            self.video_receipt = row
        if row["type"] == "summary":
            if self.summary or row.get("frames") != self.frame + 1:
                raise RuntimeError("Capture summary does not match the saved frames")
            self.summary = row
        return row

    def _send(self, command: dict) -> None:
        line = json.dumps(command, ensure_ascii=False, allow_nan=False, separators=(",", ":")).encode() + b"\n"
        if len(line) > 4096:
            raise ValueError("Command exceeds 4096 bytes")
        self.child.stdin.write(line)
        self.child.stdin.flush()

    def until_frame(self, index: int) -> None:
        if type(index) is not int or not 0 <= index < 36000:
            raise ValueError("Invalid frame")
        deadline = time.monotonic() + self.timeout
        while self.frame < index:
            if self._receive(deadline) is None:
                raise RuntimeError(f"Capture ended before frame {index}")

    def step(self, command: str, **fields) -> dict:
        if self.ended:
            raise RuntimeError("The take has ended")
        self.serial += 1
        key = fields.pop("id", f"take/{self.serial}")
        self._send(dict(command=command, id=key, **fields))
        deadline = time.monotonic() + self.timeout
        while True:
            row = self._receive(deadline)
            if row is None:
                raise RuntimeError(f"Client exited before acknowledging {key} ({command})")
            if row.get("id") != key:
                if time.monotonic() > deadline:
                    raise TimeoutError(f"Timed out on {key} ({command})")
                continue
            if row["type"] == "state" and command == "inspect":
                return row
            if row["type"] != "result":
                continue
            expected = {
                "play": {"playing"}, "pause": {"paused"}, "speed": {"speed_next_action", "speed_set"},
                "start": {"started"}, "finish": {"finished"},
            }.get(command, {"saved"})
            if row.get("outcome") not in expected:
                raise RuntimeError(f"{key} ({command}) returned {row.get('outcome')}")
            if row["outcome"] == "saved" and row.get("frame") != self.frame:
                raise RuntimeError(f"Missing saved frame for {key}")
            if command == "finish":
                self.ended = True
            return row

    def finish(self) -> dict:
        if self.stream and not self.ended:
            self.step("finish")
        self.child.stdin.close()
        deadline = time.monotonic() + self.timeout
        while self._receive(deadline) is not None:
            if time.monotonic() > deadline:
                raise TimeoutError("Take did not finish")
        code = self.child.wait(timeout=max(0.0, deadline - time.monotonic()))
        if code or self.summary is None or self.frame < 0:
            raise RuntimeError(f"Incomplete capture, exit code {code}")
        if self.summary["encoded"] != bool(self.video_receipt):
            raise RuntimeError("Video receipt and capture summary disagree")
        if self.video_receipt:
            validate_video(self.folder, self.video_receipt, self.frame + 1, self.summary["fps"], self.size)
        self.ended = True
        return self.summary

    def export(self, **observation) -> dict:
        if not self.ended or not self.summary or self.child.returncode != 0:
            raise RuntimeError("Finish the recording before exporting chapters")
        if __package__:
            from .take_export import publish
        else:
            from take_export import publish
        return publish(self.folder, observation=observation)

    def _stop(self) -> None:
        child = self.child
        if child.poll() is not None:
            return
        if not child.stdin.closed:
            try:
                self._send({"command": "cancel"})
                child.stdin.close()
            except (OSError, ValueError):
                pass
        # Keep draining the capture while the child releases held inputs,
        # closes its panel and preserves the diagnostic frame.
        limit = time.monotonic() + 12
        while self.reader.ident is not None and time.monotonic() < limit:
            try:
                if self.lines.get(timeout=max(0.0, limit - time.monotonic())) is None:
                    break
            except queue.Empty:
                break
        for signum in (None, signal.SIGTERM, getattr(signal, "SIGKILL", signal.SIGTERM)):
            try:
                if signum and child.poll() is None:
                    if os.name == "posix":
                        os.killpg(child.pid, signum)
                    else:
                        child.kill()
                child.wait(timeout=3)
                return
            except ProcessLookupError:
                child.wait()
                return
            except subprocess.TimeoutExpired:
                continue
        raise RuntimeError(f"Capture process {child.pid} could not be reaped")

    def _close(self) -> None:
        try:
            self._stop()
        except BaseException:
            # An unreaped writer may still be extending the take. Never start
            # an encoder against it, or fall back to a preceding recording.
            if self.child.poll() is None:
                if __package__:
                    from .failed_movie import opening
                else:
                    from failed_movie import opening
                opening()
            raise
        finally:
            self.discard.set()
            if self.reader.ident is not None:
                self.reader.join(timeout=1)
            for pipe in (self.child.stdin, self.child.stdout):
                if not pipe.closed:
                    try:
                        pipe.close()
                    except BrokenPipeError:
                        pass
            if self.reader.is_alive():
                raise RuntimeError("Native receipt stream did not close")
            while True:
                try:
                    self.lines.get_nowait()
                except queue.Empty:
                    break

    def __exit__(self, exc_type, value, tb) -> None:
        if __package__:
            from .failed_movie import standalone_failure
        else:
            from failed_movie import standalone_failure
        try:
            try:
                if exc_type is None and not self.child.stdin.closed:
                    self.finish()
            finally:
                self._close()
        except (Exception, KeyboardInterrupt) as error:
            standalone_failure(self, error)
            raise
        if isinstance(value, (Exception, KeyboardInterrupt)):
            standalone_failure(self, value)
