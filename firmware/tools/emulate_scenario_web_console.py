"""Exercise the actual Web Console handlers on the machine-disabled QEMU guest."""

import base64
import hashlib
import http.client
from pathlib import Path
import socket
import zlib
from urllib.parse import quote


def monitor_command(monitor, command):
    monitor.sendall(command.encode("ascii") + b"\n")
    return read_prompt(monitor)


def read_prompt(monitor):
    response = bytearray()
    while not response.endswith(b"(qemu) "):
        chunk = monitor.recv(4096)
        if not chunk:
            raise RuntimeError("The emulator monitor closed before its prompt")
        response.extend(chunk)
    return bytes(response)


def run(ctx, _argument):
    if ctx.sd_root is None:
        raise RuntimeError("Web Console qualification requires an isolated virtual SD card")

    with socket.socket() as reservation:
        reservation.bind(("127.0.0.1", 0))
        port = reservation.getsockname()[1]
    with socket.create_connection(("127.0.0.1", ctx.monitor_port), 10) as monitor:
        read_prompt(monitor)
        reply = monitor_command(monitor, f"hostfwd_add tcp:127.0.0.1:{port}-:80")
    if any(error in reply.lower() for error in (b"unknown command", b"error", b"could not", b"invalid")):
        raise RuntimeError(f"Unable to forward the isolated Web Console port: {reply!r}")

    def request(method, url, expected, body=None, headers=None):
        connection = http.client.HTTPConnection("127.0.0.1", port, timeout=40)
        try:
            connection.request(method, url, body=body, headers=headers or {})
            response = connection.getresponse()
            content = response.read()
            if response.status != expected:
                raise RuntimeError(f"{method} {url}: expected {expected}, got {response.status}: {content[:240]!r}")
            return response.headers, content
        finally:
            connection.close()

    def command(line):
        return request("POST", "/api/cmd", 200, body=(line + " --machine").encode())[1]

    def require(condition, message):
        if not condition:
            raise RuntimeError(message)

    expected_page = (Path(__file__).resolve().parents[1] / "components/sc_platform/web/console.html").read_bytes()
    headers, page = request("GET", "/", 200)
    require(page == expected_page, "The live console page did not match the reviewed firmware payload")
    require(headers.get_content_type() == "text/html" and headers.get_content_charset() == "utf-8",
            "The live console page did not declare UTF-8 HTML")
    headers, compressed = request("GET", "/", 200, headers={"Accept-Encoding": "gzip, deflate"})
    require(headers.get("Content-Encoding") == "deflate" and headers.get("Vary") == "Accept-Encoding",
            "The console did not negotiate HTTP deflate")
    require(len(compressed) < len(page) and zlib.decompress(compressed) == expected_page,
            "The compressed console did not restore the authored page")
    headers, plain = request("GET", "/", 200, headers={"Accept-Encoding": "deflate;q=0, *;q=1"})
    require(not headers.get("Content-Encoding") and plain == expected_page, "The console ignored a deflate refusal")
    request("GET", "/", 406, headers={"Accept-Encoding": "identity;q=0, deflate;q=0"})
    request("GET", "/favicon.ico", 204)
    request("POST", "/api/cmd", 400, body=b"")

    fixture_name = "smoothie-console-http-qualification.bin"
    fixture_path = "/" + fixture_name
    require(not (ctx.sd_root / fixture_name).exists(), "The console fixture path must be unused")
    file_url = "/f?p=" + quote(fixture_path, safe="")
    request("GET", file_url, 404)
    payload = b"Smoothie Control Web Console fixture\x00\x01"
    encoded = base64.b64encode(payload).decode("ascii")
    require(command("fs stat " + fixture_path) == b"ERR missing", "The virtual fixture already exists")
    put = f"fs put {fixture_path} 0 {encoded}"
    require(command(put) == f"OK {len(payload)}".encode(), "Fixture upload failed")
    require(command(put) == f"OK {len(payload)}".encode(), "Retry of the same upload chunk failed")
    require(command("fs close").startswith(b"OK"), "Fixture close failed")
    headers, body = request("GET", file_url + "&dl=1", 200)
    require(body == payload and headers.get("Content-Length") == str(len(payload)),
            "Full file download changed the contents or length")
    stamp = headers.get("X-SC-Stamp")
    require(bool(stamp), "Download did not report the volume and modification stamp")
    headers, body = request("GET", file_url, 206, headers={"Range": "bytes=3-9"})
    require(headers.get("X-SC-Stamp") == stamp, "Unchanged range returned a different stamp")
    require(body == payload[3:10] and headers.get("Content-Range") == f"bytes 3-9/{len(payload)}",
            "Partial file download returned the wrong range")
    request("GET", file_url, 416, headers={"Range": "bytes=300-"})
    require(command("fs rm " + fixture_path).startswith(b"OK"), "Fixture removal failed")
    request("GET", file_url, 404)
    require(not (ctx.sd_root / fixture_name).exists(), "Removed fixture is still present on virtual SD")
    ctx.event("web_console_http_qualified", page_sha256=hashlib.sha256(page).hexdigest(),
              plain_bytes=len(page), compressed_bytes=len(compressed),
              upload_bytes=len(payload), download_bytes=len(payload), range_bytes=7, hardware=False)
    return ctx.client
