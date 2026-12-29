# V13 — Explain the prior-connection warning

**What happened:** The current warning is caused by an intentionally broad persisted marker, rather than proof of an interrupted command. R40's first controller dock was opened, reference/jog requests were made, and the last displayed state was Idle. Closing and reopening the dock restored the warning. The recording does not establish the previous operation's terminal receipt. Do not remove the warning simply because the display says Idle.

## Actual R40 source evidence

Archived `smoothie-bench/docs/acceptance-journeys-2026-12-23/plotter/attempt-r40-uninterrupted-final/events.jsonl` SHA256 `815c3e76c92895e753222f975eedcd3de85c15ddfca29037c518a6ae6a382a59`.

| Event line | Actual elapsed | Observation |
|---|---:|---|
| 42 | 61.674 s | First actual Controller dock opened. |
| 49–73 | 85.823–182.436 s | Actual previous reference and jog controls were used; no claim of forbidden/current operations. |
| 75 | 184.686 s | Last observed panel state before closing was Idle, X/Y/Z 20 mm. |
| 77 | 184.866 s | Controller dock closed to reach pen rack. |
| 122 | 251.545 s | Actual dock reopened. |
| 124 | 259.290 s | First smoothie-control-observed event with warning. |
| 1159 | 1225.108 s | Last of 86 warning observations. |

This is a genuine connected-session restoration, not a direct proof of an in-flight request. In browser composition source, `request_connection` unconditionally stores `prior-session.v1 = outcome_unknown` after connect success before granting command authority; unload writes the same marker if connected; recovery decodes it as `prior_outcome_unknown`. Only those three references exist: there is no per-command correlation, successful-terminal record or clean-session completion write in this path. See exact source hash and line extracts in staged source-proof.json. Thus the persistence and broad warning are explained. R40 actually included previous machine commands, so it cannot honestly be marked false merely from the Idle snapshot. No terminal correlation was found in the retained trace; that does not establish an interrupted command either.

The R18 prior-session read-only proof establishes how current observation differs from previous outcome. R6 receipt `63d6d6edd6e5454d8a65a9c887dbb1e5` passed narrow/wide synthetic warning/details and retained unresolved state with 22 read-only requests. R28 freshness receipt `bench-r28-printer-status-freshness.json` shows even a prior Idle report can expire: 5271 ms between reported Idle states; rejected at 5184 ms against a 5000 ms cutoff. R30 printer Stop source audit preserves missing exact positive origin-correlated acknowledgement and does not conclude successful Stop or physical isolation. None establishes the earlier R40 operation's outcome.

## Narrow proposed presentation repair (not deployed)

**Previous connection: command outcome not verified. Do not resume until checked.**

Expandable **Check current status (read only)** says why the app warns, shows connection, last reported controller/job/work-system and exact paired current coordinates if present. Idle is not proof of earlier completion or safety; the user may compare with the expected last operation, or ask the responsible operator/technician if uncertain. No dismiss/reconcile button or state change, no additional machine requests; both web/embed and desktop hosts keep the identical existing warning condition. All interface sets and sizes inherit the same host notice; native panel has no matching persisted browser marker. Eight isolated projection tests pass, 50 expectations; exact guard and no-action static checks pass. New copy/layout not yet visually qualified.

Future prevention of an unnecessary warning requires a distinct, separately qualified durable operation-receipt and ownership protocol, tied to the actual controller and specific request, with storage failure, lost reply, concurrent clients, clean disconnect, interrupted unload, and stale/unknown negative tests. It must account for operation-specific observed outcome independently of transport acknowledgement; no clearance, auto-dismiss or automatic replay is offered here. Existing blanket marker retained until such evidence exists. The next video must show real warning disposition and not hide it through profile reset, camera crop, alternative control UI or new browser storage.

Candidate and exact pre/post manifests, evidence: `/media/arthur/tmp/iris-v13-prior-session-warning-20261226/`. No actual machine commands, state/storage changes, motion, Start, or production code edits. No build or visual capture dispatched.

## Offline evidence-classification experiment

A separate pure synthetic model at `/media/arthur/tmp/iris-v13-session-ledger-design-20261226/` distinguishes a fully evidenced closed never-issued session, a live correlated submitted request, complete historical terminal records, and unknown. It does not classify physical motion or provide a readiness/clearance/authorization output. 32/32 isolated tests pass; all identity, durable coverage, exclusive-owner, clean-boundary and terminal proofs in the model are **fictional prerequisites**, not existing capabilities. Existing runtime RequestKey/delivery receipts are scoped and not a durable physical-operation receipt. Actual R40 remains unknown; no legacy marker clearing, state/authorization change or real controller work. See the model's README, exact source hash record and tested failure matrix.
