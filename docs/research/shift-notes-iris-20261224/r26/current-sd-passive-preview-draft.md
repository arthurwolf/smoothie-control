# R26-SD · Host memory card status: four cases to check

**Source verified, visual review not run.** A missing card and a missing report are different. The diagnostics screen should say “Missing” only when the host reports that the card is absent. It should say “Unknown” if it has no report. A positive report means “Present,” not that file access is ready.

| R26-SD state | Synthetic input | Expected on screen |
|---|---|---|
| TRUE | Explicit present | Host SD card · Present |
| FALSE | Explicit absent | Host SD card · Missing, bad-status lamp |
| NULL | Explicit unknown | Host SD card · Unknown, hollow ring |
| ABSENT | No field | Host SD card · Unknown, hollow ring |

These are expected labels, not screenshots or observed runtime behavior. No hardware, host settings, controller connection or machine requests were used. The fixture is for the isolated static preview only, and contains no authorization capabilities.

## What is staged

[Exact passive preview fixture](current-sd-passive-preview-stage.json) contains 68 cases: 17 authored screen roots, each with the same four states. The three source bodies and shared SD component still match the earlier [source audit](current-sd-readonly-source-audit.json). Every selected geometry satisfies the recorded selector and the highest numeric priority in a lightweight source check. Actual renderer resolution and layout remain unverified.

- Shared diagnostics: eight roots (default, wide, narrow, tiny, short, two round and exact long-bar).
- Universal Small: seven roots.
- Universal Large: two roots, including one internal narrow source-body preview **not** a supported deployment size.

The next isolated visual run should check the actual resolved root, exactly one card-status label, correct status and state-specific lamp, legibility inside the real viewport and available scroll/focus behavior. It must preserve the actual source and distinguish any unavailable runtime fixture. Capture actual frames before deciding whether an authored change is needed. No before/after proposal exists yet.

Fixture SHA-256: `fc09fcbc1e86c5b05dc6488e257cbe5335636660577f204d14e7b2eb1b507fd1`. No heavy build/browser or remote dispatch. The earlier R26 nine-case historical navigation batch and R31 visual comparison batch remain unchanged. None of these 68 unrun frames counts as completed navigation stories or verified original proposals.
