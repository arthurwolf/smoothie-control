# Live Z adjustment — screen design history

**Source:** [babystep.yaml](babystep.yaml) · ID `printer-babystep` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `16e329aa83f091d4fbcc37976cb75800f929ff9ebd04c18807697f11bc018154` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Nudge the Z height in 0.01 mm steps while a job runs, typically to fix a first layer. Check the delivery status and the reported Z.

- Route alias: `examples/shared-screens/machine-v1/common/babystep.yaml` · [babystep.md](../../shared-screens/machine-v1/common/babystep.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Printer dashboard > [Job] Job > [Tune] Tune job > [Live Z adjustment] Live Z adjustment
- Printer dashboard > [Move] Manual movement > [Z offset] Home Z offset > [Live Z adjustment] Live Z adjustment
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration > [Live Z adjustment] Live Z adjustment

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+543/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1825/−203).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+8/−2171).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /media/arthur/tmp/smoothie-control-shift-fixes/b7/examples/interface-sets; python3 ../../../t2.py root marlin/heaters.yaml marlin/fans.yaml marlin/fan.yaml marlin/home.yaml printer/prepare.yaml printer/babystep.yaml universal/status.yaml | cut -c1-420 # nofilter
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ['examples/interface-sets/universal-large/babystep.yaml', 'examples/interface-sets/universal-small/babystep.yaml', 'examples/interface-sets/prusa/babystep.yaml', 'examples/interface-sets/universal/babystep.yaml', 'examples/interface-sets/smoothie-glcd/babystep.yaml', 'examples/interface-sets/printer/babystep.yaml', 'examples/interface-sets/marlin/babystep.yaml', 'examples/shared-screens/machine-v1/common/babystep.yaml']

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

3.49-inch bar, landscape printer/babystep.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/babystep.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/babystep.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/babystep.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../docs/research/screen-reviews/printer/babystep.md). Historic evidence; reconcile actual current revision before acting.

# Printer babystep ## Browser initial 256×144 Both signed adjustments and the clearance warning fit. This is a visual check with no activation. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `eaa1d9ca0af0e0b1cc36be6d2e78f1e7d817d438a56402d6679d20940bc4bc37`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay Both signed controls fit with the clearance advisory and fixed footer. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `237aaff7a0a33b9ba2b5634d0f11e4c04413655faf5e1517efb979e10e5527c2`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 Both signed controls and the full clearance advice fit. The two movement controls stretch across the whole panel. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `c99e56d67e03411f426da5121c2a81d1f36f22ef61da439a7b8c6f016b5dfdfa`. Viewed in the desktop overview. No active controller.

Related proposals on resolved shared body: [babystep.md](../../shared-screens/machine-v1/common/babystep.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
