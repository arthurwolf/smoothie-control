# Portable machine service

Host qualification passes in both implementation languages: 77 TypeScript tests/316 assertions, 191 sanitized C++17 assertions, fifteen matching cross-language turns, strict TypeScript and warning-enabled native checks, and the actual CMake/CTest target. Exact receipts and remaining platform/hardware limits are recorded in the handoff. Endpoint grammar currently admits ASCII DNS or canonical dotted IPv4, optional decimal port 1–65535; IPv6 is explicitly unsupported. Protocol coverage, integration dependencies and unverified behavior are listed in [the Task 05 handoff](../../docs/implementation/05-machine-services.md).

Import `create_machine_service` from `@smoothie-control/machine`. It returns canonical `Result<MachineService>`; all public records come from `@smoothie-control/contracts`. The service owns protocol policy and one response owner, never browser permissions or physical I/O. Configure an explicit firmware generation, transport, axis identities/units, boolean capabilities, output bindings, resource ceilings, polling policy and host authorization port. No capabilities are discovered from an `ok` reply.

The host serializes `dispatch` calls with monotonic milliseconds and executes returned effects in order. Send authored `MachineIntent` only inside a host-created `MachineRequest` with origin and grant reference; a content object cannot authorize itself. Authorization is checked at admission and again before each mutating write. Transport callbacks must preserve effect keys: stream data uses the open-channel key, write receipts use the corresponding write key, and completions retain the original caller key. Never turn a write receipt or WebSocket open into a firmware acknowledgment. Forward late callbacks unchanged so session filtering can reject them without advancing another owner.

V1 serial and V2 serial are selected dialects. A V2 HTTP origin becomes `ws(s)://<origin>/command`; an explicit WebSocket URL must end exactly in `/command`. Platforms send each command in one complete text message. No HTTP POST command endpoint is generated. V1 HTTP/WebSocket and unknown firmware wire operations return explicit unsupported results.

Ticks expire telemetry, deadlines and coalesced polling, and drain retained input work. They are required even with polling disabled. A returned failure must not cause the host to replay effects from another turn. A possibly delivered mutation never retries or survives reconnect. Canceling a submitted caller request does not retract board bytes; its reply owner remains until acknowledgment or session fault. Reconnection requires a new explicit request. Software halt and successful or rejected privileged console operations retire their channel and pending unsent work.

Drain `shutdown` effects before `dispose`; disposal releases local ownership and cannot stop a machine. Snapshots are detached from service internals. `unknown`, `stale`, receipt acceptance, controller acknowledgment and physical observation have distinct meanings. Machine/work coordinates and field timestamps remain separate; outputs stay unknown without an evidenced readback binding. No product screens, production synthetic telemetry or platform transports are included. Protocol fixtures live only in test code.


Run the in-memory suite from this package with `bun run test`. Tests drive real service effects with explicit protocol fixtures and never execute transports. For the required remote compiler route, run from the repository root:

```sh
python3 native/machine/tests/tools/run_remote.py --suite all --output /media/arthur/build/smoothie-control-machine-validation-UNIQUE
```

Choose a fresh task output folder for each source revision. The driver snapshots only machine and canonical contract sources, records SHA-256 inputs and delegates the complete build/check/test job to installed `ni-build`. TypeScript 7.0.2 and Bun types 1.4.3 are installed inside the remote build output with lifecycle scripts disabled. Static checking includes tests, strict optional properties and unchecked indexed access. The remote Bun runtime is 1.4.2; local runtime version is recorded with validation evidence. No root dependency or lockfile is changed. The service owns failed remote-job preservation/recovery; do not rerun a job whose execution state is unknown.
