# Preparing screen — screen design history

**Source:** [compiling.yaml](compiling.yaml) · ID `system_compiling` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9802610a8ee74f841327836c0b835db35c0388778bee5977601b963b3dced906` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shown automatically by the panel while it prepares a screen for first use.

- Root kind: `container`.
- Component/node kinds in current source: `text` (2), `container` (1).
- Current visible labels from authored roots (sample, not a render): `Preparing screen`.
- Addressable binding references (sample): `screen.screen_name ?? ""`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- Shown by the panel itself while loading a screen; no button leads here.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `76cab29e` · Firmware: on-device screen compile pipeline, dev watchdog, USB and controls (+24/−0).
- 2026-12-09 · `6360fb86` · Firmware: ESP32-S3 screen compiler module, AI screen edits and host tooling (+7/−0).
- 2026-12-15 · `0e449363` · Engine, machine service and web shell: button fitting, motion toast, jog accumulation, polling freshness (+1/−0).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-11-24 · Session input (authorship unverified), Claude agent-a9fd27f15a4b344f2 item 90376f8c-6d74-4b83-8b39-1dc96f0af8c0: - Create firmware/content/system/compiling.yaml and compile-error.yaml (bindings screen_name and diagnostic_*, plus a Back button).
- 2026-11-24 · Session input (authorship unverified), Claude agent-ac0d6a89e74be3ef0 item 63a49be4-31af-4887-bc36-904ac50e280b: - Fixture: ContentFiles, CountingStore, CheckedSet, NativeCompilerBackend, ManualWorker, CompileService, PackLoader (builtin packs compiled from stand-in `system/compiling.yaml` and `system/compile-error.yaml`), ScreenSource, and the real runtime (`themes/light.yaml`, round 360). Folder `cnc` holds package.yaml (theme `theme.yaml`), theme.yaml, home.yaml and a.yaml.
- 2026-11-24 · Session input (authorship unverified), Claude agent-ac0d6a89e74be3ef0 item c87a2a78-22d3-4976-b9e8-db15b27ec003: - SCPK compiled screen packs at `data/screens/compiled/<target>/<P>.scpk`; sources `data/screens/src/<folder>/<P>.yaml`; roots sd/flash/builtin; builtin interface id `builtin:demo`; pack keys below src (`demo/home.yaml`, `shared/...`, `system/compiling.yaml`, `system/compile-error.yaml`).
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: "shared/...", "system/compiling.yaml": the compiler needs <folder>/<file> paths); the runtime reads them as builtin: packs. The

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 647. Preparing screen is legible as a centered, single-line waiting state at 800×480, 360 round and 640×172. At 256×144 it breaks into two lines whose text is left-aligned inside a roughly centered block; the second line is visually offset. None of the idle fixtures has a visible destination name. The supplied node facts expose only screen.screen_name, not progress, elapsed duration or an estimated time. A progress_circular unknown quarter arc is static in the expansion, and a skeleton would add animation without representing the loading task more accurately. Proposal 1: heading · accept | compiling_title | Use a centered heading with the existing Preparing screen wording. Choose a compact role at 256×144 so a two-line translation and available destination name fit; retain a prominent title on 800×480, 640×172 and the middle chord of 360 round. | Improves the compact line alignment without inventing a progress figure or adding interaction to a waiting state. Proposal 2: stack · accept | compiling_name | Place title and bound name in a centered column stack with a small gap. Include the existing wrapping name only when screen.screen_name is nonempty. Keep the standalone title centered when unknown and allow the name to use its two lines without displacing the message off the smallest panel. | Identifies a populated destination and avoids reserving blank text space when no name is available; simpler than a progress indicator with no progress source. Checks/uncertainties: Check the built-in firmware pack with screen.screen_name absent, empty, short, translated, unbroken and long enough to wrap twice. Retain the original binding and ensure empty name space is not reserved. | Compare 256×144 with a compact centered heading and explicit centered name text to ensure the full title and up to two name lines remain visible. Check 640×172 horizontal fit, the 360 middle chord and preservation of the prominent 800×480 state. | Confirm the heading's two-line limit and the name's separate wrapping behavior with the actual host font measurements. Check light and dark themes, mirrored layouts and a long translated title without a lost distinguishing word. | Verify cold first-use preparation, a valid cached pack that does not need this placeholder, successful transition to the requested destination and failure transition to the embedded compile-error screen. Check repeated loads do not carry a stale name. | Confirm that there are no new focus stops, button actions, timers, machine requests or claims of completion. A waiting placeholder must not introduce a Cancel or Back operation that the underlying loader does not support. | Compare the primitive baseline against the expanded centered heading and stack on native firmware and the shared Wasm rendering path separately; retain the simple primitive presentation if the built-in pack cannot depend on the library. | The actual populated screen name, waiting duration, embedded component availability and native font layout are not evidenced. The current single-line large and round views are already adequate; no visual gain is established there.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
