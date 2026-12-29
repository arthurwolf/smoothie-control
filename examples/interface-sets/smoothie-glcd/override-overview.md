# Override controls — screen design history

**Source:** [override-overview.yaml](override-overview.yaml) · ID `smoothie-glcd-override-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9b3875ce5a10c0d1242f22c6e61694a52aa6fdb62bc4abbd4b2ff1e126d7852d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See one override's current value and open its adjustment.

- Route alias: `examples/shared-screens/machine-v1/overrides/with-extruder/override-overview.yaml` · [override-overview.md](../../shared-screens/machine-v1/overrides/with-extruder/override-overview.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- Watch > [Menu] Main menu > [Extruder] Filament > [Print flow] Override controls

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2521/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3981/−2508).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+7/−3983).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch smoothie-glcd/override-overview.yaml 2 52.9 x 5.4

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../docs/research/screen-reviews/smoothie-glcd/override-overview.md). Historic evidence; reconcile actual current revision before acting.

# Feed override Historical round browser first frame at 360×360 with the synthetic profile (JPEG `dd3f87585b60d02a697195d84636e1f3b18fb3bc7f3f222e07f08c92550d919d`). The title, Precision adjustment, missing reported percentage and first preset are readable. Additional presets continue below the initial scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop All five percentage presets fit with separate spacing. The reported override is unset. Precision adjustment, the profile-limit note and the fixed footer remain readable. This was a visual assessment of the historical initial frame. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `c9d2dcb3c0659dd5f7b913778067d9695b204f61a7f400bedf33a0d3d14fe5ca`. ## Browser initial 256×144 compact Precision adjustment, the unset reading and 50% fit. The historical down-scroll cue overlaps the partially visible 75% label at the bottom. Check this consumer with the current shared scroll-indicator repair. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `7acfd2eb353e9618cba19cfb4f9a6de3dbefb26134bb6b57e2869458665d5646`. ## Rebuilt compact replay pending The historical capture ledger identifies both the Feed alias (`feed.yaml`) and the parameterized `override-overview.yaml` runtime route. A rebuilt replay must select the alias, wait for the runtime route with zero pending work, and compare the scroll cue bounds with the clipped preset rows. The initial scratch replay retained a wait for the Jog route, so its timeout says nothing about Feed. Two retries with the correct route were interrupted by Chromium closing before a settled frame was collected. Current verification of the historical overlap remains open. See the [shared scroll-indicator repair](../host/shared-scroll-indicator.md) for verified consumers. ### Rebuilt compact result Playwright's installed standalone Chromium headless shell completed the same replay against browser receipt `c5c5fb18aa344e68bcd85477892558b6`. The synthetic Smoothieware GLCD Feed alias settled to `override-overview.yaml` at 256×144 with zero pending work. JPEG SHA-256 `c4e2c893f69eed4c28b79743010022fbf5926bb36087a5861d92c32300a604dc`. The 50% preset is fully readable. The 75% row starts at y=110.8125 and runs behind the scroller's clipped edge. The bottom marker bounds are x=114–142 and y=118–124. The image still shows a fragment of the 75% caption immediately above the cue, which can look like overlap even if the marker and effective text clip do not intersect. Inspect the effective clip and scroll the row fully into view to distinguish a marker collision from a partial caption during continuous scroll. No machine actions were invoked. The rebuilt geometry confirms zero overlap. The initial 75% row clips from y=110.8125 through y=118, where the reserved marker strip begins. A downward wheel event of 45 browser pixels moves the row to y=80.8125–98.8125. Its whole 18 px row is then visible, and the screenshot shows the complete caption. Back and Stop stay at y=125–143 with unchanged bounds. The initial fragment is the scroller's partial next row. No values were selected and no machine requests were sent. | State | PNG SHA-256 | | --- | --- | | Initial | `6c188f978c451cb113afe71cc003bc29a4ece21ceeb0c9bd8ad334b08233e8e5` | | After wheel scroll | `a47d61f803b9b1ff80b0c138d5f0b260d743cb687979ff2d8414522c86cf0e32` |

Related proposals on resolved shared body: [override-overview.md](../../shared-screens/machine-v1/overrides/with-extruder/override-overview.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
