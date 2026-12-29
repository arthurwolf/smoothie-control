# F01 V4 diagnostic witness — R3

This candidate is a standalone decision model, not a runtime change. It cannot publish Complete or Running, clear a dispute, authorize a motion or satisfy a film acceptance gate. General and physical controller behavior remain unchanged. The prior native V3 take failed Complete and remains failed; its initial freshness/Running result is not enough to establish motion completion.

## Source custody and causal link

Frozen V3 machine source (unchanged) under the exact staged panel:
- machine_service.cpp SHA256 805a58117edd6c3166d90924bc6c434f9e87bedd16ff65d1937602a8b9e2ef7f.
- telemetry_store.cpp SHA256 5ae18606981585b6de008034ce36ca09a898020672b8ec6b318621ef9fc1df96.
- polling_scheduler.cpp SHA256 a358360e089ed5216537ec5cacfa0594d6143a68f13310be9bc7ed317bc6d58f.

The actual V3 private wire capture recorded named progress ~0.080 s, the first status-only snapshot ~0.230 s, M27 send ~0.294 s, asynchronous file_done ~30.569 s, not-playing ~38.349 s and later fresh Idle. The typed job was running briefly but later stale. TelemetryStore::stale (35–60) clears stale status and retires playback identity/disputes the old report. The nameless Done rule (136–149) deliberately does not resolve competing/ambiguous stale work. Not-playing (270–290) then clears terminal disagreement without claiming completion. Those are correct general safeguards. The scheduler improvement is not sufficient to establish the actual completed job.

## Required future provenance, if separately authorized

- An actual private runner, independently verified exact simulated process and full identity, exclusively owns one fresh session and one reviewed transfer. Identity is not a credential; no profile default or untrusted input may enable this helper.
- Only source-matched typed terminal selection success (machine_service.cpp 483–516; exact confirmed opened path and bytes plus independent uploaded digest) is a selection event.
- Only the exact dispatched Start's owned wire/request identity (machine_service.cpp 266–273 prior existing invalidate/await, and terminal acknowledged command at 483–529) is the submission/ACK pair. No ACK implies Running.
- Only source-valid typed named timing tied to the owned automatic job_time reply, exact name equality to the verified selected file and no disputed/reversed/cancelled state (telemetry_store.cpp 293–317) contributes named evidence. Report name is display evidence and never establishes selected path on its own.
- Async EOF must be actual decoded nameless Done from that same exclusive provider/connection, never lexical class alone or a prior retained frame. No additional mutation or competing job may occur; disconnect, alarm, abort, cancellation, stop, hard stale, ownership change, timeout, malformed/unmatched events invalidate the witness.
- Fresh typed terminal, ACK-matched job_progress Not-playing and fresh typed Idle after EOF must independently match the same current session; any contradictory non-Idle invalidates both. Require an independently authenticated exact simulator sample in the same monotonic clock, with valid expected park and at least 250ms quiet entirely after EOF, then sample timestamp no older than both terminal observations. Samples must be monotonic, fresh, and never replay failed samples. No coordinate or motion authority can originate in a raw bracketed status observer.
- All affirmative correlation hints are time-bounded. The witness is one-shot, starts only on exact Start, hard deadline 90s, freshness window 3s, no soft-stale extension of current UI status. It can produce a private diagnostic proof only. Current general runtime stale/Complete policy and film acceptance remain independent.

R1, R2 and R3 cloud synthetic receipts are retained. R3 3111 assertions, strict g++14.2 C++17 actual exit0. Independent Workshop source-only approval; F08 source re-review requested. No build, user device, or native replay from this model.
