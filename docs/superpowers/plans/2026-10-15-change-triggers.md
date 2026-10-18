# Bounded authored change triggers implementation plan

**Goal:** React to authored state and machine snapshot changes identically in the browser and native cores without granting machine authority.

**Architecture:** Add screen/node subscriptions backed by dedicated cloneable evaluators. Settle bounded state-only cascades after ordinary dispatch work and before the existing single render/commit boundary. Keep parsing and validation separate from evaluation and lifecycle integration.

**Tech stack:** Existing TypeScript/Bun and C++17 shared core, restricted YAML, JSON Schema; whole-job ni-vm qualification.

**Spec:** `contracts/spec/change-triggers-v0.1.md`.

## Constraints

No hardware operation, flash, deployment, Git mutation or worktree. Preserve layout and machine-service owners' concurrent changes. Triggers only write screen/session state; navigation, timers, plugins, sounds, dialogs and machine requests are excluded. Preserve ordinary dispatch transactionality; quarantine trigger failures inside the transaction without rejecting an admitted connection snapshot.

## Sequence

- [x] Add regression tests proving on_change is currently rejected and state changes cannot trigger actions; capture isolated remote failure.
- [x] TypeScript owner: additive contracts, dedicated decoder/evaluator, screen-session cloning and final settlement integration; component expansion preserves and namespaces triggers.
- [x] Native owner: matching records, decode/encode/programmatic validation, dedicated evaluator and final settlement integration; register native tests and trace runner.
- [x] Primary: shared schema and generator preservation, explicit expected cross-language traces, authoring spec/manual and executable examples.
- [x] Run whole-job sanitizer/native and TypeScript tests, strict type checking and native no-exceptions/no-RTTI check remotely. Repair failures and repeat affected gates; final receipts and counts are recorded in `docs/TODO.md`.
- [x] Independent verification: assess actual final source and trace evidence against user acceptance, repair substantive findings, reconcile TODO/changelog and limits. Component trigger ID normalization was repaired and qualified with an explicit cross-language fixture; final 389-input source comparison matched.

## Qualification coverage

Initialization, equal values and aggregate structural equality; each rapid snapshot admitted separately; reconnect and explicit stale metadata; unknown/null; nested state writes and coherent wave evaluation; deterministic ordering and coalesced ordinary writes; cyclic feedback quarantine; screen cover/restore/replacement, hidden subtree retirement/remount and late completions; plugin exclusion; schema/runtime rejection of privileged trigger actions; both authored examples.
