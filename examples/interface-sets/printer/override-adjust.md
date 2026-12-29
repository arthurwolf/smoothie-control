# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `printer-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `783e125160b4513110d2ca779048b2345ad0f68522d59c8d70086edaf67b125b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Change one running override (feed, flow or laser speed, chosen by parameter) in steps.

- Route alias: `examples/shared-screens/machine-v1/overrides/with-extruder/override-adjust.yaml` · [override-adjust.md](../../shared-screens/machine-v1/overrides/with-extruder/override-adjust.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Job] Job > [Tune] Tune job > [Adjust flow %] Override adjustment
- Printer dashboard > [Job] Job > [Print monitor] Print monitor > [Adjust flow] Override adjustment
- Printer dashboard > [Prepare] Print preparation > [Filament] Filament > [Print flow] Override controls > [Precision adjustment] Override adjustment

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2847/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4818/−1746).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−5906).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3/−3).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root cnc/coordinate-systems.yaml cnc/live-network.yaml cnc/axis-info.yaml cnc/cancel-confirm.yaml printer/override-adjust.yaml printer/override-presets.yaml printer/filament.yaml | cut -c1-420 # nofilter
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== printer/override-adjust.yaml -> shared/machine-v1/overrides/with-extruder/override-adjust.yaml [{'max_width': 319, 'when': '(parameters.override == "feed") || ((machine.interface_profile.extruder == true) && (parameters.override == "flow")) || ((false) && (parameters.override == "speed"))'}, {'max_height': 159, 'when': '(parameters.override == "feed") || ((machine.interface_profile.extruder == true) && (parameters.override == "flow")) || ((false) && (parameters.override == "speed"))'}, {'min_height': 160, 'max_height': 240, 'when': '(parameters.override == "feed") || ((machine.interface_
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes; grep -n -A3 -E "There is a path past the disabled|Fan is named three|Back is the instruction and" findings.txt | cut -c1-900; cd ~/dev/smoothieware/smoothie-control; grep -rn "Cooling fan ·\|Cooling fan" examples/interface-sets/*.py examples/shared-screens/author.py | cut -c1-260 | head; F=$(sed -n 's/.*target: "\(shared.*\)"/\1/p' examples/interface-sets/printer/override-adjust.yaml); echo $F; grep -n "override" examples/interface-sets/final_*.py | cut -c1-220 | head -20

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

2.41-inch printer/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch printer/override-adjust.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../docs/research/screen-reviews/printer/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

# Printer override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../printer/adjust-feed.md). SHA-256 `35e63ab2bb6fcb424a90d21ed6f5e48a771d0b02a24ad4e64a1bd8812da26f84`. Alternate states and interactions need separate evidence. Historical compact Printer browser replay JPEG SHA-256 `840bdf19f42959cb362ad47a62b1873a69f43ec5a136d5b1989562094e0d43e8`. The requested percentage, adjustment presets and Apply fit. Historical round Printer browser replay JPEG SHA-256 `ecb75e91b63d90aabadf3e79eaecbd4c727147a97f6a5ab16a86b651ba9b5a2a`. The draft and both adjustment presets fit above Apply.

Related proposals on resolved shared body: [override-adjust.md](../../shared-screens/machine-v1/overrides/with-extruder/override-adjust.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
