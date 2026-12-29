# Proposed typed named playback lifecycle contract (design only)

## Decision to make

The existing firmware cannot independently report the identity of a file whose reader has reached EOF while queued motion is still being consumed. Rather than extend the Control stale timeout or reconstruct public Complete from the private simulator, design a read-only, versioned firmware lifecycle observation with identity retained until a genuinely terminal event. This is an owner-facing design proposal, not an implementation or operational instruction.

## Source-grounded design

The exact source references and failed V3 timeline are in EXISTING-CHANNEL-CONSTRAINT.PRIVATE.md. Current Player::progress_command reads transient reader state; Player::player_thread clears file identity at EOF; on_idle later emits nameless Done; Robot::get_query_string has only anonymous SD fields. All ordinary textual commands share command queue, and the current instant-query handler still depends on command-thread yielding. Therefore a new query using the same ordinary dispatcher is not enough.

An optional explicitly negotiated protocol revision should expose a bounded immutable playback record from the firmware through a read-only observation path that is independent of the ordinary command queue's availability. Do not attempt concurrent ordinary command replies or opportunistically consume unrelated response fragments. Capability and response framing are separate design problems; the owner must qualify synchronization, snapshot atomicity, bounded allocation, nonblocking observation and lifetime at transport disconnect before enabling later work. A second socket alone is not an independent source.

Identity and state:
- Controller-generated boot/session identity plus monotonic per-job identity; exact opened file name and, where available, independently validated immutable file identity (not filename as content proof). A host must match the exact selected/start operation and controller identity; duplicate/reordered/stale events cannot become new facts.
- Record distinct selection, accepted start, parser-active, parser-ended/draining, paused/suspended, abort requested, aborted/faulted and actual terminal lifecycle. These are conceptual states, not existing firmware vocabulary. A request accepted or file reader EOF does not establish physical motion. The completion event must come only from the exact submitted job's own proven terminal boundary, not global queue-empty/Idle alone.
- A planner/dispatcher owner must define how to correlate submitted commands through the queue and prove a job-specific drain, including device operations that may outlive parsing. Never assume that a parser EOF, elapsed timing counter, no SD status, final destination, or a generic Idle state means job-specific completion. A final explicit error, abort, newer job, reset or lost identity invalidates prior progress unless separately retained and clearly historical. No undocumented state change or control action introduced by observation.
- A typed terminal lifecycle record should survive long enough for a consumer to read the exact terminal job id and sequence, while stale transport observations still expire independently. Retained historical result is distinct from current fresh machine mode, coordinate authority or control readiness. A current Complete UI must retain all normal source/freshness/session checks.

Compatibility:
- Preserve existing progress, M27, legacy '?', modal/status framing, alarm, stop, pause, abort, controller and connection behavior for non-negotiated clients. No silent default capability, no repurposing anonymous SD, no automatic retries or fallback that guesses state.
- New capability discovered via typed positive firmware/version/protocol evidence; absent/unsupported/malformed/unverified negotiation leaves general behavior unchanged and explicit unknown/disputed.
- Request/reply correlation, read-only framing, no arbitrary commands or concurrent opaque responses, connection generation and boot identity keyed independently. Preserve strong alarms and all existing physical safety authority; job lifecycle is never emergency stop hardware or proof of safe position, motion permission or clear path.

## Qualification matrix (future owner review, no execution here)

1. Same job identity through parser EOF and genuine job-specific drain; only then typed terminal with exact identity. Distinguish reader exited while queued motion continues, short empty file and independent active unrelated task.
2. Wrong/reused file name, different bytes, new selection/start, command failure, cancellation, alarm/stop, disconnect/reconnect, sequence regression, controller reboot, stale/exhausted snapshot, duplicate/out-of-order terminal, and missing/corrupt reply must not turn into Complete. No positive state inferred from silence.
3. Paused/resumed/suspended lifecycle is distinct from completion. Aborted and faulted are terminal but not successful. Preserve original stop, alarm and abort paths, and no normal command replay.
4. Queue-starved ordinary request while candidate observation remains independently bounded: actual transport framing, source ownership, concurrency safety, and no coordinate/operation authority. Non-yielding handler behavior and transport outage must fail closed.
5. Legacy/default protocol behavior unchanged, including V1 and unqualified V2. Separate fresh machine status and position remain required where applicable; actual strict native Reference test still must pass using real typed observations. No replacement of existing acceptance predicates with private R3 diagnostic witness.

Before implementation: exact source owner review of protocol semantics, scheduler/concurrency, job-specific terminal boundary, and compatibility. No firmware change, compilation, deployment, hardware connection or native capture is included here.


## F01-DT01 · Arthur's actual video feedback (2026-12-29)

Verbatim: “in the latest video for the plotter in SmoothieBench, from like minute two to the end of the video, literally nothing happens so something is broken there, figure out why and fix it.”

Evidence: SmoothieBench's exact F01-DT01 receipt, `docs/acceptance-journeys-2026-12-23/rust-history/history/F01-user-feedback-dead-time-acceptance-20261229.PRIVATE.json`, SHA-256 `6e05dfa1993bdba3b79a9ba3edc50a78092a7441b98405ff362ef395c3fba756`. Run F01-DA0598CE33EC5, 4,425 frames at 12 fps, 368.75 s. From frame 1440 (120.0 s) to frame 4424 (368.666666 s), all **2,985 actual frames** waited for `panel/job/complete`: fresh Idle, job unknown, empty path, fixed reported XYZ [20,20,20] and one distinct simulated XYZ. The strict completion condition was not fulfilled.

Disposition: this feedback is the already identified V3 observation/identity failure, not another independent implementation task. V3 had a brief actual typed Running plus fresh machine status; ordinary M27 then starved observations until file_done/Not-playing after the named path expired. No generic Idle, fixed pose, nameless Done, elapsed time, or private diagnostic token is accepted as job-specific Complete. No shortening/hiding the failed wait or editing footage to simulate completion.

Acceptance: actual native Rust reference replay under a separately admitted offscreen guard, same-job identity observable through parser EOF and the proven job-specific terminal boundary, fresh named typed Complete before strict gate, no unexplained dead tail; wrong job/stale/disconnect/abort/fault/late-drain negatives fail closed with causal partial movie retained. The firmware/transport lifecycle contract above remains design-only with owner review, no implementation/deployment or native rerun authorized by this note. Exact preceding design retained as `PROPOSED-FIRMWARE-LIFECYCLE-DESIGN.PRE-DT01.PRIVATE.md` with original SHA-256 `9e955ddb1b6f98b95afa9f717cddc270aee4e4cdcc7b604c94a466b53c7f5e0e`.
