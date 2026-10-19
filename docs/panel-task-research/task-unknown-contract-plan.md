# Unknown task evidence implementation plan

**Goal:** Admit documentary tasks without inventing workflow phase, frequency or duration.

**Architecture:** A pure task-evidence validator distinguishes deliberate unknown metadata from accidental missing models. Hypothetical generation emits held-unknown decisions for deliberate unknown tasks, with no numeric episodes. Existing modeled tasks retain their contracts and results.

**Tech stack:** Existing Python research generators and JavaScript viewer; no product changes.

**Spec:** Newly unmodelled tasks require `usage_model_status: unknown`; an unknown phase requires `phase_status: unknown` and an empty phase list. A task cannot simultaneously claim unknown usage and have a supplemental numeric model or an authored numerical owner. Legacy tasks remain strict. Unknown never means zero or inapplicable. Ruida proposals remain outside the canonical registry until isolated consumer verification passes.

## Tasks
- [x] Write failing validation tests for deliberate unknown, accidental missing, duplicate, extra and contradictory data; implement `task_evidence.py` and integrate `verify.py`.
- [x] Write failing hypothetical owner tests; emit held-unknown decisions across every machine/profile/phase without numeric episodes, preserving existing results.
- [x] Expose unknown phases and model coverage in `viewer.js` and `completion_audit.py`; verify actual consumer outputs.
- [ ] Run isolated proposed-task integration, existing research checks and rendered readback; reconcile unknown versus zero and preserve numeric outputs before any adoption.

## Review focus
Missing declarations must reject; unknown phase must not imply nonuse; unknown tasks must not acquire numeric defaults; composite controls must not imply task identity; source evidence does not establish observed usage. No Git mutations, hardware access or advisor-packet retry is authorized by this plan.

Implementation evidence: five validator tests reproduced the absent contract and pass; three owner tests reproduced rejection of a deliberate unknown task and pass; the phase-display test reproduced missing presentation and passes. The existing 167-task inventory passes strict validation unchanged. Full consumer/regeneration acceptance remains pending.

Qualification correction: the full suite exposed an older minimal entity fixture without phase metadata and a verifier fixed at twenty fingerprint inputs. The fixture now explicitly declares its absent supplemental usage model, and the independent verifier requires twenty-one inputs including task_evidence.py. Owner-level missing-model coverage now uses a specified-phase task to avoid a confounded failure. First full run: 215 tests, one failure and one error; focused corrections pass.

Software qualification:215 Python tests and27 Bun tests/237 assertions pass; all seven frozen files and thirteen hypothetical sections preserved. Isolated169-task full build/audit/integrity checks pass, with336 held-unknown decisions and unchanged numerical scope results. Published167-task viewer readback passes. Proposed-task browser acceptance remains unverified after local file protocol was rejected by browser security; no workaround attempted. Proposals stay unadopted. Parent independently verified exact projection file hashes; worker-reported differently normalized digests are retained separately. Continue source-purpose research while preserving this boundary.
