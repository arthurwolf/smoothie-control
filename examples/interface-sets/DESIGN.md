# Interface authoring design

## Edit screen YAML directly

The YAML in `examples/interface-sets/`, `examples/shared-screens/` and `demos/3d-printer/` is the source of truth. Edit the actual screen and the applicable size variants. Families and sizes can diverge independently. Follow route aliases first. For a family-only change, give that family a local body instead of changing every caller of a shared page. Preserve existing links, arguments, state and Back behavior.

Never run or import the historical screen generators or their rewriting passes, including during tests, builds or documentation updates. They overwrite independent edits. Never select controls by English captions. Use stable IDs and typed actions. Read and test the saved YAML. Compiling it into runtime packs and generating contract bindings remain supported.

## Historical decisions

Every built-in machine interface requires a controller at its entry screen.
The runtime owns controller recovery and resumes the same task after reconnecting.
Operating screens show machine observations and readiness. Authoring details are in the
[screen design rules](../../docs/screen-design-rules.md#recover-controller-connections-at-the-system-level).

The dashboard leads with machine state, then preparation, file selection and
current-job actions, followed by relevant observations. Laser dashboards have no
temperature cards. Printer thermal cards require detected extruder/bed modules.
CNC and lathe workspaces emphasize coordinates and spindle observations; plotting
emphasizes media, pen and origin. Hybrid machines retain every detected operation.
Unknown discovery produces a clearly identified waiting workspace.

Semantic homepage versions are mutually exclusive expressions over normalized
configuration flags. The runtime owns version selection. Configuration discovery
runs automatically; inspection pages explain the result rather than establishing
an operator-driven detection prerequisite. The host owns simulated overrides.

The task library covers preparation, program selection, running, interruption
recovery, coordinate reference, output mapping and physical care. Preparation pages
hold links to controls only, never procedures. A set with one kind of operation links
straight to its preparation page. Operations the machine service does not support have
no page or button.

`page_pruning.py` keeps each set to its own machine: pages and controls the set can
never show are not written, forwarding files exist only while something links to the
old name, and stale generated files are deleted on regeneration.

Marlin and Smoothieware GLCD retain their encoder-oriented main trees; Prusa retains
its Print / Preheat / Filament / Control / Settings / Info structure. The shared
library extends those routes rather than replacing every family with identical tiles.

Visual vocabulary follows the original local demo: tonal surfaces, restrained accent,
caption/section hierarchy, rounded grouped observations and prominent task actions.
Colors remain semantic theme tokens. No vendor artwork or new external assets are
introduced. The research synthesis informs mode/tree/touch/workspace distinctions;
its partial corpus is not treated as complete vendor behavior.

This module authors source only. It performs no validation, execution, rendering,
compilation or hardware activity. Pixel quality and usability require subsequent
rendered review by the integration owner under the current task authorization.

## Focused operating surfaces

The precision-control library provides fine/coarse bounded jog pages for X/Y/Z/A,
axis observation pages, editable and preset feed/flow/laser overrides, explicitly
mapped hotend/bed/PWM-fan/RPM-spindle/normalized-spindle setpoint editors, G54–G59
selection and zero-confirmation pages, individual tool-selection pages, and distinct
print/machining/laser/drawing/turning running monitors. Numeric edits remain session
requests until the operator explicitly applies them; observation cards remain separate.
Host capabilities, authorization and machine limits still decide whether a request
is accepted. The content never expands that authority.

Dashboard illustrations are small static schematics labelled SCHEMATIC. They show
context only, never measured geometry, program bounds or an actual toolpath.

Action hierarchy uses the original demo semantic tokens: `accent`/`on_accent` for the committed numeric apply, selection, start and resume request; tonal controls for jog increments, presets and observation refresh; `danger_surface`/`error` for stop and cancellation. Navigation is transparent/accent, with the main dashboard file-selection card filled. Headers identify motion, thermal, laser, plotting, tool/coordinate, job, connection and settings tasks with the bundled Tabler icons. No additional action is executed by these styling changes.


## Round-panel density pass

After the shared-library moves, the packages hold 25 to 32 screen files per named set, 50 for
universal, 79 for universal-large and 80 for universal-small; screens identical across sets
live once under `examples/shared-screens/machine-v1/`. A screen count does
not establish usability.

Home headers use concise family names; all headers use a single line with ellipsis
rather than clipping a wrapped second line. The dashboard hero leads with full-width
machine state beside a labelled schematic. Four concise operating
actions and a Health/Settings pair replace nested descriptive cards on the first
viewport. Detailed explanation stays on the destination task. Shared tonal cards
use 8 px padding and 6 px internal rhythm.

The largest authored screen document is the universal large home at 217,312 bytes,
below the 262,144-byte embedded decoder cap. This is an authored byte size, not a
decoder-pass claim. Whole-corpus decoding and actual round/rectangular browser review
are tracked by the integration owner.


## Workflow and lifecycle pass

Named printer/CNC/laser/plotter/lathe families now narrow shared process references
and navigation, including direct graph jumps. Installed peripheral controls still
require normalized detection flags and explicit host output mappings. Universal
families keep all detected operations rather than choosing one arbitrarily.

No-file, unknown-state, selected-file and completed-program views are distinct.
Pause requires a reported running job; resume requires paused or suspended state;
cancel requires a cancellable active state. Cancel dismissal uses real history Back.
The start review shows the selected controller-side path, reported state and a concise
process-specific physical review. These checks are informative: the interface never
remembers fictional acknowledgements or claims it can certify physical readiness.

The SD browser distinguishes completed-empty, incomplete-with-results, and
not-loaded/incomplete-without-results using the existing listing entries/completeness
contract. That contract has no loading or failure field, so the screen explicitly
explains pending/failed requests as possibilities instead of fabricating a spinner.

Round homes use transparent grouping planes, four 44 px primary actions, and a
32 px Setup / Stop footer. Setup opens settings, with machine health first in that
menu. Two equal-width footer actions leave room for rotary input hints within the
round bottom chord; a root Back button is omitted. The schematic
and state are compact; detailed guidance stays on destination screens. All workflows
remain reachable. Rendered coverage must confirm these choices rather than treating
the source dimensions or the screen count as visual proof.


Dashboard primary actions precede optional telemetry, preserving their priority when
all peripherals are supported. The hybrid operation entry is labelled Tasks. Marlin
and GLCD connection values use existing caption typography and explicit single-line
overflow. Across 88 numeric editor pages, paired step actions use flexible 45% cells
and unbroken signed captions; machine intents, bounds and authored fonts are unchanged.
These changes still require the focused supported-profile rendered checks.

## Semantic and viewport selection boundaries

Semantic home versions require at least 320 px width and 160 px height; the large
workspace with its sidebar requires 700 px width. Between 320 and 699 px, the large
family uses one compact tree with a bound machine title, Tasks entry and guarded
thermal, spindle, door and axis cards. Pure laser profiles cannot show thermal cards.
The compact fallback requires 160 px height. Narrow and micro universal homes use one shared
adaptive task tree instead of duplicating six full dashboards. At 256 × 144 the
micro root wins, with 18 px controls; compact controls and footer rows both use
28 px. Unsupported-page explanations have unconditional compact/micro fallback
versions beneath the conditional available versions, so missing hardware cannot
force a tall desktop root onto a tiny panel. Heading typography is restored after
recursive density conversion.

Large semantic home versions retain a simultaneous status/job sidebar above 700 px.
The largest document is 235,018 bytes and contains 428 nodes across all roots,
leaving room under the embedded limits of 262,144 bytes and 1,024 nodes. Source
boundary assertions cover micro selection and unavailable fallback selection;
actual browser/native qualification remains the integration owner's responsibility.

Home action surfaces use raised theme tokens with licensed Tabler icons; Files, Job
and Move retain their full accessibility labels and existing destinations. Hybrid
headings use the short title Hybrid. Tiny 256 × 144 home buttons omit icons while
retaining input hints and their established 18 px controls. Prusa keeps its eight
original destinations as a two-column tile menu; Marlin and GLCD retain their
watch-state/menu-entry structure. The home refinement changed only eleven home documents
and their package manifests; the workflow screens are retained. Manifest
lengths, hashes, icon references, document budgets and viewport boundaries passed
authoring readback; final rendered qualification remains pending.

For home roots below 160 px height, the outer padding is 4 px to keep headings
inside rounded viewport corners. Fixed-process micro homes replace the static hero
illustration with one observed state/connection line, retaining all four actions and
telemetry below them. Universal micro headings bind to the detected machine, including
Hybrid. Larger layouts are unchanged. All eleven package manifests passed byte/hash
readback after regeneration; actual tiny-screen fit awaits rendered qualification.

Prusa micro home tiles use 2 px grid gaps instead of 8 px, recovering 18 px across
three row gaps. All eight original menu destinations and 18 px button heights are
retained. The correction affects no other family or viewport definition; final
initial-viewport fit requires the focused 256 × 144 render.


## Task action hierarchy

A task-only recomposition removes duplicate in-body title/icon cards while preserving
information/reference layouts. The scope is 462 authored pages across eleven
families: 55 output editors, 33 override editors, 88 fine/coarse jog screens, 66
coordinate selectors, 66 zero confirmations, 44 tool requests, 33 presets, 55 process
monitors, eleven active-job views and eleven start reviews. Existing process and
hardware availability still decides which of those authored pages can be used.

Numeric editors group input, signed draft steps and explicit Apply controls before
extended observation/mapping cards. Setpoint Apply/Off retain their descriptive
accessibility labels. Motion clearance, named-axis zero consequences and tool-change
consequences stay ahead of their requests. Monitors put lifecycle controls ahead of
extended telemetry. Start review keeps all process readiness content before Start;
its selected-file/state context uses less space. Full descriptions, readings,
unknown-state handling, recovery/navigation and history-based cancellation remain.

The accepted home documents are byte-identical. Literal projections of events,
enabled/visible conditions, bindings, numeric bounds/steps/initial values and session
defaults are compared over every scoped generated page, including all variant roots.
Only task presentation and sequence change. These source checks do not establish
initial round-screen fit: output control groups, long paths, selected/unknown job
states and readiness flow still require real rendered qualification.

All non-home micro title rows now have a three-pixel horizontal inset in addition
to the one-pixel root inset. This matches the accepted home title's four-pixel
clearance without changing body height, footer height or the home documents.
