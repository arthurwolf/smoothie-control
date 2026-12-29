# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `cnc-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `eee966774c0bb4321c91043ed13031154a6036ca35b4b912c85ddc5533507773` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (49), `container` (45), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Installed peripherals`, `Precision output controls`, `Heated bed`, `Cooling fan`, `Spindle`, `Spindles`, `Probe`, `Back`, `Stop`, `Peripherals`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/output-editors.yaml`, `shared/machine-v1/outputs/without-extruder/heater-presets.yaml`, `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/spindle.yaml`, `spindles.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+930/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1588/−408).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+89/−221).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+575/−269).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+68/−54).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+23/−17).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control/examples/interface-sets; grep -n -A3 'target: "shared/machine-v1/common/temperature.yaml"' cnc/prepare.yaml | grep -A3 "n11" | head -3; awk '/id: "n11"/{f=1} f&&NR<400' cnc/prepare.yaml | sed -n 1,4p | cut -c1-200; for p in fans heaters switches; do echo "== $p"; grep -ln "target: \"$p.yaml\"" cnc/*.yaml | head -3; done; grep -n -B2 -A12 'target: "fans.yaml"' cnc/peripherals.yaml | grep -n "visible_when\|text:\|enabled_when" -A1 | head -12 | cut -c1-200; grep -n "empty\|No fans\|none" cnc/fans.yaml | head -5 | cut -c1-160
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control/examples/interface-sets; grep -rn "fans.yaml\|heaters.yaml\|switches.yaml" cnc/ ../shared-screens/machine-v1 | grep -v "^.*package.yaml" | cut -c1-180 | head -8; grep -rn -B30 'fans.yaml' cnc/peripherals.yaml | grep -E "visible_when|enabled_when|text:" -A2 | head -14 | cut -c1-200

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 91. The 256×144 Precision output contr… truncation is a genuine internal button-label defect, not a scroll boundary. At 800×480 five links fit but Probe is disproportionately wide. The 360 single column is readable; the 640×172 3+2 layout uses width well and already centers symbols and captions. The first link opens precise editors, while the other four lead to device workflows. A generic menu overlay or speed dial would hide them and complicate capability filtering. Proposal 1: stack · accept | n6, n8, n9, n10/spindles_link and n12 | Put Precision output controls on a full-width first row at 256×144 and 800×480, followed by two equal growing device columns when four are visible. Keep singular/plural spindle alternatives in the same logical slot and repack after filtering; use a measured short “Output setpoints” on micro only if the full label still fails, with the full accessible name. Keep the round single-column list and compare the bar's 3+2 layout with the full-width-link alternative. Refit icon and caption peers together without shrinking hit areas. Verify the sole-precision-link branch before bypassing a redundant menu; never bypass an unavailable explanation or start an editor action. | Eliminates the visible precision-link ellipsis and gives Probe equal standing without hiding the main precision route. Proposal 2: badge · revise | spindles_link | Prefer a directly bound plural button caption such as concat('Spindles · ', text(len(machine.devices.spindle))) where it fits, keeping its original sole push and full accessible name. If a separate badge materially improves the wide layout, use size:small, tone:neutral and bindings.value with the validated count inside the same guarded row, without stealing button hit area or adding focus. | badge has a bindable value, not text, with an eight-character limit. Placing a badge beside an ordinary button can create a misleading non-tappable part of what looks like one row. The current fixture has a singular spindle and supplies no evidence that a separate count is needed. Checks/uncertainties: Compare the full-width first row and two device pairs at 256×144 and 800×480 against each original. Use a genuine compact caption only if necessary and preserve the longer accessible name. Retain the existing bar arrangement if a three-row alternative loses touch height. | Exercise heated bed, fan, probe and spindle combinations, counts zero, one, two and maximum, and profile/count disagreement. Preserve n10's profile-plus-count condition and spindles_link's separate length condition. | Confirm precise editors, heater:bed, default fan, single spindle, local spindles.yaml and probe pushes. Verify the downstream default fan identity and one-Back behavior before considering a sole-link bypass. | Check light/dark themes, translated names, controller key gutters, touch separation and physical traversal, including a count change while focused. No navigation sends set_output. | Plural spindle geometry, actual device counts, fan default argument and usefulness of the precision-only branch have not been rendered.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/peripherals.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/peripherals.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/peripherals.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #peripherals-2-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#peripherals-2-4). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Spindle · 81 × 56 → 166 × 54 px The immediate task is choosing an installed device while keeping Back and Stop accessible. Precision output controls is repeatedly clipped, especially on square displays and short landscape bars. Give it a larger share of its row, keep its icon inline and use smaller lettering where necessary. On narrow portrait displays, turn paired rows into full-width lists so device names remain distinguishable and the enormous gaps between rows disappear. Match button height limits to their rows on larger panels. Compact the Universal Large status column with inline State and Progress readouts while retaining the job filename and independent scrolling. Leave the readable round lists unchanged. The portrait title lacks a symbol, which needs a structural change. Verify conditional Spindles visibility, populated device coverage, focus reveal, rail continuity between destinations and unpictured sizes after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. These presentation changes cannot enforce that policy or establish runtime behavior.

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/cnc/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# CNC Peripherals Reviewed the historical initial browser previews in the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [capture matrix](browser-capture-matrix.md). Round truncates Installed peripherals and the historical marker crosses Cooling fan. Compact reaches Spindle at the fold. Landscape shows the output links and Probe. See the [shared findings](../shared-causes.md). Current renders, alternate themes, editors, and physical behavior remain open where applicable.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
