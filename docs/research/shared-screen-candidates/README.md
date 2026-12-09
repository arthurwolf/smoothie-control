# Screens that could be shared but are not (2026-12-09)

Read-only study of `examples/interface-sets/` (11 interfaces), `examples/shared-screens/` and `demos/`.
Rerun from the project root: `python3 -I docs/research/shared-screen-candidates/similarity.py <output dir>`.

## Method

- Every YAML screen with a body (631) was parsed; element `id` fields were ignored and `shared/.../x.yaml` treated as `x.yaml`.
- Content score: share of labels, live-value expressions, icons and actions two screens have in common.
- Compression score: how much of one file compresses away when the other is known. Noisier than the content score.
- The causes of differences were read from a field-by-field comparison for the main screens, not for every file.

## Result

214 files are copies of another interface's file (identical apart from the screen id and generated node ids; `count.py`), out of 577 files in the
interface folders: about 33 MB of 76 MB. Forwarding stubs (`jobs`, `axis-info`) are excluded.

Number = how many interfaces hold the same copy.

### A. No parameters
absolute-move 10; cancel-confirm, stop, probe, spindle 9; settings, status, homing, zero-confirm 8;
coordinate-center 6; connection 6 (+3 cnc/laser/printer); motion 5; temperature 5+4; filament 5;
tune 4+3; workspace-guide, peripherals, prepare, z-offset, leveling, babystep 4; job, print-preflight 3.

### B. Parameterized (moved to the shared library on 2026-12-09, see below)
jog-axis, fan, tool-detail 9; move-axis, zero-work-origin, coordinate-system, observe-axis 8;
motion-step-menu 7; output-setpoint, heater-presets 5+4; override-adjust, override-overview,
override-presets 4+3; job-review 3.

### Why the other copies differ
- lathe: only show/hide rules (status, homing, move-axis, jog-axis).
- cnc, lathe, laser, plotter against printer-type interfaces: capabilities written in at generation, `(false) && ...`
  (output-setpoint, temperature).
- universal-large: an extra side menu (links to job, motion, settings, axis-info) inside each screen, plus sizing.
- universal-small: mostly text sizes and heights.

### C. Universal Small and Universal Large
Each keeps 23 local screens that have a shared counterpart. This is a recorded choice (separate layouts and
navigation): `docs/plan/2026-12-07-shared-screen-migration-execution.md`, "Canonical route map".

### D. Different names, nearly the same screen
run-cnc, run-laser, run-lathe, run-plotter, run-printer (content score 0.77 to 0.92): one job monitor with a few
process-specific readouts. `job` copies differ mainly in the monitor's name and link target.

### Not worth sharing
home (score 0.30) and the setup/preflight menus (`media`, `stock`, `*-preflight`): same shape, different entries.

## What the migration record already says
(`docs/plan/2026-12-07-shared-screen-migration-execution.md` and the plan beside it)
- Parameterized screens are kept local on purpose: the old-path redirect takes only fixed arguments and cannot
  forward the caller's, and saved screen edits are tied to the old path. This covers group B, including override-adjust.
- Main menus and process sequences stay family-owned (plan, ownership decision 4). In group A this plausibly covers
  settings, motion, job, prepare, tune, peripherals, coordinate-center and workspace-guide.
- 589 other rows are "unresolved" pending equivalence checks. The rest of group A has no specific recorded reason.

## Suggested order of work
1. Share the non-menu group A screens (the empty-argument redirect they need already exists).
2. Let the machine profile decide what shows, removing the lathe and `(false)` differences.
3. Group B: done 2026-12-09. A relocation redirect now forwards the caller's arguments (`runtime.cpp`), and
   `shared_tasks.py` moves the identical parameterized screens (`--shared-parameter-wave`). Saved edits
   keyed to the removed paths are not migrated; `job-review` stays per interface.
4. Add a check that reports identical family copies with no recorded reason.
5. Merge the job monitors.

## Limits of this study
- The compression score separated poorly (identical copies 0.75 to 0.84, unrelated screens about 0.45 or less);
  it is not normalised. Rely on the content score and `count.py`.
- Demos produced no match at 0.75 or above. The small `examples/` folders other than interface and shared screens,
  `firmware/content`, built output (`web/dist`) and review data (`data/kilo-review`) were not compared.
- Full score table: `scores.txt`.
