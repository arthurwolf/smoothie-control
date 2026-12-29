# Software stop — screen design history

**Source:** [stop.yaml](stop.yaml) · ID `cnc-stop` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b62818b2101f71c045ef831f8e05b0b7bd98a0026952fba8a6ddc8d7c991edbb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The software stop confirmation screen reached from the Stop button on almost every page. It is not a physical emergency stop.

- Route alias: `examples/shared-screens/machine-v1/common/stop.yaml` · [stop.md](../../shared-screens/machine-v1/common/stop.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Stop] Software stop
- CNC operating modes > [Jog] Manual movement > [Stop] Software stop
- CNC operating modes > [Setup] Milling preparation > [Stop] Software stop

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+531/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1340/−179).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−1709).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: set command: cd /home/arthur/dev/smoothieware/smoothie-control; for d in examples/interface-sets/*/; do [ -f $d/package.yaml ] && { printf '%s ' $d; [ -f $d/stop.yaml ] && grep -c . $d/stop.yaml || echo NO; }; done; cat examples/interface-sets/cnc/stop.yaml | head -30; ls demos/c6-compact demos/plugin-hello; grep -n "^parameters" -A8 demos/3d-printer/stop-confirm.yaml; grep -c "variants\|min_width" demos/3d-printer/stop-confirm.yaml; head -20 demos/3d-printer/load.yaml; ls demos/3d-printer/source; grep -rln "stop-confirm" demos packages web firmware tools examples docs/*.md 2>/dev/null | grep -v node

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-8
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-8). Historic evidence; reconcile actual current revision before acting.

Software stop: The compact Stop screen fits the hardware emergency-stop guidance without scrolling and keeps the software command distinct from controller state. Session transcript line 89128. The compact round Software Stop screen shows the physical emergency stop guidance without scrolling. Before route examples/interface-sets/cnc/stop.yaml · source SHA-256 e7c7b5580f5ec89b370454bb3c9ba41ffca7fca876999bfafe70b0e0db94bbda After route examples/interface-sets/cnc/stop.yaml · source SHA-256 b5140882ad237aadce14c91d33f0a252fef0a1872ef9e5d11037d7e1196e8bd8 Selected rendered-source diff

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../docs/research/screen-reviews/cnc/stop.md). Historic evidence; reconcile actual current revision before acting.

# Stop request Historical initial browser replay of `stop.yaml` through the synthetic CNC profile. The [capture matrix](browser-capture-matrix-2.md) identifies the original default-theme scenes at 256×144, 360×360 round and 1280×720. The advisory explains the software stop and directs the operator to physical emergency stop when required. Round truncates the title and splits the disabled Stop now footer into two lines. Verify readability with all input hints and confirmed disabled/enabled visuals in a synthetic fixture. This review performed no stop action. Other themes, native rendering and physical input remain open. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

Related proposals on resolved shared body: [stop.md](../../shared-screens/machine-v1/common/stop.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
