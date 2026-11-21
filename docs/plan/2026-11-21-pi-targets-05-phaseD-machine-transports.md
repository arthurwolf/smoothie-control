# Pi targets, phase D: machine transports for the Linux host

Part of `docs/plan/2026-11-21-pi-targets-00-index.md`. Depends on: B4 (`TransportPort`), V7 (event contract table), V8 (pacing decision), V9 (board pinouts).
Ownership: `native/linux/transport/**`, `native/linux/tests/fake_smoothie/**`. The machine service (`sc_machine`) is NOT changed except where V8 requires it (D5).
All classes are written against V7's table: same `MachineEvent` sequences, error codes, limits and one-terminal-event rule as `firmware/components/sc_platform/transport/transport.cpp`.

## D1: Fake Smoothieboard (test double first)

Files: `native/linux/tests/fake_smoothie/fake_smoothie.{hpp,cpp}`. A test helper that exposes (a) a pty pair (`openpty`) whose slave path is the "serial device", (b) a loopback TCP server answering HTTP/1.1 and V2 WebSocket `/command`.
Behaviour (configurable per test): echo `ok\n` per received G-code line with optional delay; `ok` plus payload for query commands used by the machine profiles in `native/machine` tests (read their fixtures to copy exact responses); injected faults: no reply, garbage bytes, a reply split in 1-byte chunks, a reply larger than `TransportLimits`, close mid-reply, a second line sent before the first `ok` (to detect missing pacing, V8), baud mismatch cannot be simulated on a pty (record as untestable).
Verify: its own test starts it, connects by plain `open()`/`socket()`, and checks each behaviour.

## D2: Serial transport (USB CDC and any tty)

File `serial_transport.cpp`. `open(path)` with `O_RDWR|O_NOCTTY|O_NONBLOCK`; refuse paths not under `/dev/` (config also accepts `/dev/serial/by-id/*` and `/dev/serial/by-path/*`, resolved with `realpath` and rechecked); termios raw mode, 8N1, no flow control, the baud from the profile (map to `B*` constants; 250000 and other non-standard rates via `termios2`/`BOTHER` ioctl; reject unsupported rates with the ESP's error code); `TIOCEXCL` to take exclusive access; do not assert DTR/RTS unless the profile says so (V9: toggling DTR may reset a board; default is leave unchanged by clearing `HUPCL` before closing/opening: `c_cflag &= ~HUPCL`). Reader via `epoll`; write queue bounded by `TransportLimits`; inbound chunks bounded; hot-unplug (`EIO`, `POLLHUP`, `ENODEV`) -> one terminal error event, then closed. Reconnect policy is the machine service's (it reopens through the contract); the transport does not retry on its own.
Gate: `serial_electrically_confirmed` must be true for `kind=serial` profiles whose device is the header UART (`/dev/serial0`, `/dev/ttyAMA*`, `/dev/ttyS0`); USB CDC devices (`/dev/ttyACM*`, `/dev/ttyUSB*`) do not need the electrical confirmation (they have no exposed GPIO levels) - this distinction is a decision recorded in findings: the ESP gate protects raw GPIO pins, and a USB device cannot be miswired. If the profile model has no way to say which, treat every non-USB path as gated and any `ttyACM*`/`ttyUSB*` as ungated.
Verify: contract test against the pty from D1: open ok, write 3 lines, read replies with 1-byte chunking, oversize reply -> limit error event, remote close -> terminal event once, `shutdown()` while a write is queued, `cancel(key)`; run under ASan+UBSan, TSan once for the reader thread.

## D3: Header UART (Raspberry Pi 40-pin)

Facts: Pi side GPIO14 TXD0 = pin 8, GPIO15 RXD0 = pin 10, ground = pin 6 (or any ground pin); levels 3.3 V (same as the Smoothieboard UART, FACT-18); cross TX to RX. The Smoothieboard side pins are filled from V9 only. No code differs from D2; the device is `/dev/serial0` (symlink to the primary UART).
Image/config side (task F4): `enable_uart=1` in `config.txt` and, on Pi 5, the dedicated debug connector is NOT the header UART (V10 records and G5 verifies which node `serial0` points to on Pi 5); the serial login console must be disabled (`console=serial0,115200` removed from `cmdline.txt`; `serial-getty@ttyAMA0` masked) or the UART is occupied. Add a documentation page `documentation/raspberry-pi-uart.md` (public) with a wiring table, voltage warning (never connect 5 V levels to a Pi GPIO) and the `host.yaml` snippet, with every Smoothieboard-side pin marked "see source: <url>" from V9 or "not verified".
Verify: build-level only (L1). The electrical test is user-only (G5 rows 4-5).

## D4: HTTP and WebSocket clients (plain TCP, no TLS)

Files: `tcp_http.cpp`, `ws_client.cpp`. HTTP/1.1: one request per connection (`Connection: close`), methods and headers from the contract `HttpRequest` fields only, `Content-Length` bodies, no chunked requests, chunked responses decoded, redirects not followed, response and header limits from `TransportLimits`, connect/read timeouts from the request, `getaddrinfo` in a worker thread so resolution cannot block the loop; the host allow-list rule: whatever the ESP `transport.cpp` enforces about targets (private addresses, credentials) is replicated exactly (read V7 for the rule; if the ESP has none, add none).
WebSocket: RFC 6455 client handshake with a random `Sec-WebSocket-Key` from `getrandom`, validate `Sec-WebSocket-Accept`, masked client frames, handle text/binary/ping/pong/close, fragmentation up to the limit, close handshake with a 2 s timeout, subprotocol none. Path `/command` per `machine_config.cpp:28-30`.
TLS: not implemented (DEC-6). A profile with `https`/`wss` fails with the ESP's existing error code for unsupported scheme (V7).
Verify: tests against D1's TCP server: success, 404, chunked response, response over limit, header over limit, timeout, connection reset; WebSocket: echo text, large binary under limit, fragmented message, ping-pong, bad accept key rejected, close both directions; fuzz-ish: random bytes into the frame parser for 1 s with ASan, no crash.

## D5: Serial pacing (one line per `ok`)

Depends on V8. If V8 found that `sc_machine` already waits for each `ok`: only document and add the E1 test asserting it through the Linux serial transport. If not: implement pacing inside `sc_machine`'s serial send path as profile behaviour `pace_per_ok` default true for `kind=serial` (and cover with cross-language parity tests in `packages/machine` so the TypeScript service matches), with a bounded wait (the profile's existing per-command timeout), and add a native test where the fake sends the second `ok` late and the second line must not appear before. Wire the CHANGELOG `Changed` entry because ESP behaviour changes too.
Verify: native machine tests plus `bun test packages/machine` (cross-language turns) pass; the fake from D1 observes line spacing.

## D6: `transport_native.cpp` and registration

Compose D2-D4 behind `TransportPort` (B4): dispatch by `TransportConfig::Kind` (`serial`, `http`, `websocket`); one worker thread loop with `epoll`; connection table keyed by `connection_key_`; `cancel`, `shutdown` semantics from V7. Unsupported kinds return the contract's error. Add the `transport.serial.usb`, `transport.serial.uart`, `transport.http`, `transport.websocket` capabilities to the `native-linux-dev`, `pi4`, `pi5` manifests (A5) as `yes` only after D2-D4 tests pass.
Verify: the shared contract test file (E1) passes with the Linux implementation and with the ESP-free double.

## D7: Smoothieboard end-to-end (hardware-free)

An L2 script: start the Linux host headless with a profile `serial` pointing at task D1's pty, send the UI action that runs a home command (use the debug injection from C8), assert the fake saw the exact G-code line and the UI shows the state change screenshot (golden pixel check). Repeat with the WebSocket profile. Record both in the status log. The first physical Smoothieboard test is G5 rows 4-6.

## Addendum
- D3 Done when: the documentation page exists with every Smoothieboard-side pin marked sourced or "not verified", and the unit/config lines in task F4 match it.
- If a D task fails: compare with V7's table first (the table is the specification); a divergence from the ESP behaviour is a bug in the Linux class unless V7 records the ESP behaviour as a defect (then record both and keep contract parity).
