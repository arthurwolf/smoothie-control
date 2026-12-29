# Screen authoring · 2026-12-29

**2026-12-29 · Browser checks complete · package checks complete on captured files**

| Browser check | 390 px | 1280 px |
|---|---:|---:|
| Chapters | 5 | 5 |
| Paired rows | 81 | 81 |
| Images opened and closed | 166 | 166 |

[Browser result and image hashes](../architecture-rework/authoring-view-39255068c334.json)

Sprint workflow · Arthur, 2026-12-29 · one established headless browser runner and one completion notification per job · revisit infrastructure only after new failure evidence or a changed condition

| Current responsibility | Design | Boundary |
|---|---|---|
| tools/screen_inventory.py and tools/pi_action_inventory.py | One package reader for both inventories | Manifest from captured bytes, local ownership check before reads, required members after bundling |
| Component coverage | One source record per kind and file, with consuming families | Preserve aggregate and family output |
| Component search | Exact registry kind → file, selector, node ID and consuming families | Authored controls only, no runtime visibility inference |
| Layout traversal | Iterative traversal of root and children | Ignore actions and metadata, terminate recursive references |
| Screen cache | Source identity and bytes | Reject conflicting versions in one scan |
| Inventory CLI | Structured diagnostics and exit code | Final success summary only after document checks |

## Captured authoring inputs

Input list · SHA-256 `bf09ff74d2c90334e03bf67c97efd568d97c1994537ca9e65a00538a4b99f260`

| Check | Result |
|---|---|
| [Combined run](../architecture-rework/authoring-combined-e6d518cf41a9.json) | 18 commands (15 retained, 3 rerun) · 200 tests |
| Package links | 12 installations · 1132 distinct files · 0 errors |
| [Component use](../architecture-rework/authoring-adoption-e9b6e0ecbb8f.json) | 42 of 114 registered kinds · 399 local screens · 212 shared screens |
| [Saved report](../architecture-rework/authoring-coverage-658b86b30109.json) | 449 family and component combinations |
| [Jog controls](../architecture-rework/authoring-conditions-61c3ef29d49b.json) | 129 locations · 429 literal routes · 117 Pi comparisons |
| Panel research | 83 indexed records |

| Family | Distinct component kinds |
|---|---:|
| cnc | 41 |
| laser | 41 |
| lathe | 41 |
| marlin | 41 |
| plotter | 41 |
| printer | 41 |
| prusa | 41 |
| smoothie-glcd | 41 |
| universal | 41 |
| universal-large | 41 |
| universal-small | 39 |

Unused · accordion, app_bar, autocomplete, avatar, avatar_group, badge, bar_chart, bottom_nav, bottom_sheet, breadcrumbs, button_group, carousel, checkbox, code, color_picker, combobox, console_log, context_menu, data_table, date_picker, definition_list, donut_chart, drawer, dropdown_button, fab, histogram, hold_button, icon_button, joystick, kbd, keyboard, knob, leveling_heatmap, line_chart, menu, multiselect, navigation_rail, numeric_keypad, page_indicator, pagination, password_input, pie_chart, pin_input, popover, power_status, progress_steps, radio, range_slider, rating, rating_display, sheet, skeleton, slide_to_confirm, snackbar, spacer, sparkline, speed_dial, splitter, status_bar, stepper, table, tabs, tag_input, temperature_graph, textarea, time_picker, timeline, timeline_chart, toast, tooltip, tree_view, wizard

Only in variants · axis_jog_steps, axis_pad, progress_circular, z_control

Only shared · configurable_entry_list, footer, listbox, panel, radio_group, select, stepper_input, toggle_button

## Additional design decisions

| Problem | Ownership | Acceptance |
|---|---|---|
| Shared redirects attributed to first family | ScreenInventory | Per-package redirect totals independent of iteration order, global unique total |
| Partial output on later failure | Command boundary | Emit only after all packages, icons and document counts accepted |
| Unused kind versus misspelling | Search summary | Zero matches for valid unused kind, error for unknown kind |

## Verification checklist

Whole-job environment · complete project snapshot · Python 3.11+ with PyYAML · marked job scratch at `SC_VALIDATION_SCRATCH` and `TMPDIR` · no historical generators

- [x] `python3 -B tools/test_screen_inventory.py -v` — locations, invalid children, shared file changes, caller-specific links, aliases, demo exclusion, captured manifest
- [x] `python3 -B tools/test_inventory_counts.py -v` — disposable catalogue and README, concurrent edits, replacement failure, unchanged bytes and permissions
- [x] `python3 -B tools/test_panel_index.py -v` — graph boundaries and output publication
- [x] `python3 -B tools/index_panel_research.py --output "$SC_VALIDATION_SCRATCH/panel-index.json"` — fresh output, then same path again for refusal with original bytes preserved
- [x] `python3 -B tools/test_architecture.py -v` — package structure, layouts, research index
- [x] `python3 -B tools/test_pi_action_inventory.py -v` — routes, guards, permissions and plugin fixture
- [x] `python3 -B firmware/tests/tooling/test_audit_sd_links.py -v`
- [x] `python3 -B firmware/tests/tooling/test_shared_screen_authoring.py -v`
- [x] `python3 -B firmware/tests/tooling/test_embedded_shared_screens.py -v`
- [x] `python3 -B firmware/tools/audit_sd_links.py` — final summary with zero errors
- [x] `python3 -B tools/screen_inventory.py --components --details --locate axis_jog_steps` — match selectors to saved nodes, exclude alias fallback and demo, reconcile unique bodies against family unions
- [x] `python3 -B tools/screen_inventory.py --locate invalid_kind_for_sprint` — exit 1, one error event, no success summary
- [x] `python3 -B tools/pi_action_inventory.py` — all three family summaries, plugin declarations, setup restrictions and file hashes
- [x] Compare both inventory outputs against the same source revision, including receipt inputs for tools/screen_packages.py
- [x] Update proof matrix and illustrated architecture chapter after verification

### Reading a location

| Field | Example | Meaning |
|---|---|---|
| source | shared/status.yaml | Library path relative to the installed package |
| file | examples/shared-screens/status.yaml | Editable path relative to the checkout |
| layout | variant:2 | Second saved variant |
| selector | variants[1].root.children[0] | First child in that variant, zero-based indices |
| node_id | null | No authored identifier |
| families | mill, printer | Bundled by both packages, reachability unknown |

Synthetic example · one record per authored node per layout · a repeated YAML anchor uses its first path

## Count refresh · design

| Risk | Edit boundary |
|---|---|
| Catalogue reformatted despite matching counts | Change decimal fields only, parse again and compare expected object |
| Malformed table or duplicate metadata | Reject before any writes |
| Concurrent edits | Original byte snapshot, whole batch preflight, second check before each replacement |
| Interrupted writes | Same-directory atomic replacement per file, no cross-file transaction |
| Parallel work | High-strength Python validation · native workers with inherited model and effort, exact model unverified · aliases, Pi routes and panel records |
| Redirects | Native literal argument constraints, separate fallback navigation |
| Panel index | Local graph references, reserved viewer index, strict JSON numbers |

## Literal paths for component searches

| Input | Output |
|---|---|
| Package entry, navigate targets and one-hop aliases | One shortest literal path per family to each matching screen |
| Conditional actions or alternative layouts | Combined static edges, no runtime guarantee |
| Gesture-only, native utility or disconnected screen | null when no literal route from entry |
| Shared body, two packages | Independent paths per family, one physical site |
| Redirect fallback | Follow only the declared destination |
| Pi route diagnostics | Shared breadth-first traversal with Pi-specific gesture edges and setup restrictions |

- [x] Compare `entry_paths` from the location search with the saved navigation targets and aliases in each contributing family
- [x] Compare cached and direct Pi routes, including cycles, equal-length alternatives and denied setup edges

## Command output

| Case | Expected stream |
|---|---|
| Unknown kind | One error, exit 1 |
| Invalid registry or library policy | File context, one error, exit 1 |
| Broken or absent package | Family context, one error, exit 1 |
| Stale catalogue | No partial family results or success summary |
| Valid filtered scan | Family results, sites, requested detail rows, final summary |

- [x] `python3 -B tools/test_inventory_command.py -v` — temporary authored package, read-only totals, invalid registry, stale docs and malformed package

## Runtime contract notes

| Source | Example | Expected interpretation |
|---|---|---|
| native/core/src/content.cpp | mode: on | String, never boolean true |
| native/core/src/content.cpp | 1e3 | Number, invalid as a fixed navigation string |
| native/core/src/content_decode.cpp | 17 fixed arguments | Reject, maximum 16 |
| tools/test_pi_action_inventory.py | events.activate | List of actions under an event name |
| tools/index_panel_research.py | record_index | Zero-based array offset including intervening metadata objects |
| tools/index_panel_research.py | Output publication | Complete sibling file, exclusive hard link, error on unsupported filesystems |

## Independent location replay

| Evidence | Replay |
|---|---|
| Component sites | Read only the corresponding family or shared YAML beneath known source roots |
| Variant selectors | Zero-based array indices converted independently to one-based layout labels |
| Control identity | Exact kind and ID match, including absent IDs |
| Entry routes | Saved manifest entry, every consecutive literal edge, alias destination instead of fallback, final source path |
| Missing routes | Bundled but no literal path claimed |
| Pi corroboration | Same-file digest and home reachability when a component reports an entry route in a Pi family |
| Missing or truncated output | Require a final summary and reconcile counts |

- [x] `python3 -B tools/test_inventory_evidence.py -v` · [16 synthetic cases](../architecture-rework/location-replay-9277412fd88e.json)
- [x] `python3 -B tools/inventory_evidence.py --components "components.jsonl" --pi "pi.jsonl"`

## Repeatable authoring run

| Decision | Scope |
|---|---|
| One entry point | `python3 -B tools/authoring_checks.py` inside the approved runner |
| Output | Unique directory beneath an already marked SC_VALIDATION_SCRATCH |
| Ownership | Read-only project inputs, no update flags or screen generators |
| Failure isolation | Continue independent checks, skip cross-report replay on producer failure |
| Result identity | Input fingerprints before and after the batch, command exit status and output digests |
| Boundary | Source behavior only, no claim of browser or physical behavior |

- [x] `python3 -B tools/test_authoring_checks.py -v` · [nine runner fixtures](../architecture-rework/authoring-runner-b9c32e87b660.json), including invalid scratch roots, changed bytes and dependency failures
- [x] Combined runner on a fresh snapshot · one completion notification · separate replay and Pi results

| Batch artifact | Use |
|---|---|
| inputs.json | File digests from the start of the run |
| commands.jsonl | Completed commands, including failures and blocked steps, in execution order |
| results.json | Final status, changed inputs and unsuccessful command names |
| replay.jsonl | Locations, literal family routes and Pi comparisons |
| panels.json | Panel source paths and original byte digests |

A changed source marks a successful run stale. A skipped suite or missing test count fails the batch.

## Storage recheck contract

| Host | Enable condition | Evidence |
|---|---|---|
| Raspberry Pi | Neither a screen recheck nor a pack installation in progress | native/host-linux/src/frame_dump.cpp:1006–1008 |
| Other hosts | Explicit storage recheck availability | examples/shared-screens/device-v1/responsive/storage.yaml:71 |
| Both | Same storage.recheck action, same chooser navigation | firmware/tests/tooling/test_shared_screen_authoring.py |

Regression change · exact conditional expression for all layouts · independent safe YAML loader with native acceleration when available

## Observations · 29 December

| Step | Evidence |
|---|---|
| First remote submission | Insufficient scratch capacity, no test result |
| First local run | Temporary directory removed during execution, incomplete evidence |
| Fresh local run | One stale storage expectation across five layouts |
| Storage rerun | [All five shared authoring tests](../architecture-rework/authoring-storage-c1addf49fd3d.json) |
| Collector | 83 research panels, existing destination refused with exit 2 |
| Unknown component | invalid_kind_for_sprint, exit 1 |
| Browser | First capture finished both sizes but timed out during shutdown. Final run used explicit browser close. |

## Earlier source fixture results

| Scope | Cases | Saved evidence |
|---|---:|---|
| Portable screen links, literals, redirects and manifests | 34 | [Audit](../architecture-rework/fixture-audit_sd_links-9cdc68a2fb3d.json) |
| Layout selectors, sharing and package reader | 22 | [Locations](../architecture-rework/fixture-screen_inventory-abd9aba5fceb.json) |
| Command behavior | 6 | [Command](../architecture-rework/fixture-inventory_command-4b364a160336.json) |
| Count-only edits | 7 | [Refresh](../architecture-rework/fixture-inventory_counts-b010f0e9d0cc.json) |
| Pi actions and route classifications | 38 | [Pi](../architecture-rework/fixture-pi_action_inventory-8193d94f56c2.json) |
| Research records and publication | 18 | [Panel index](../architecture-rework/fixture-panel_index-8896c1a00fda.json) |
| Replayed locations | 16 | [Replay](../architecture-rework/location-replay-9277412fd88e.json) |
| Batch execution and isolation | 9 | [Runner](../architecture-rework/authoring-runner-b9c32e87b660.json) |
| Shared authoring after correcting the host expectation | 5 | [Storage](../architecture-rework/authoring-storage-c1addf49fd3d.json) |

## Pi source evidence

| Row | Independent check |
|---|---|
| Host operation | Reopen the recorded relative source, reproduce its text digest and check one-based line bounds |
| Transfer and selection | Include nested stage and wire traces |
| Plugin contract | Reproduce the declaration file digest without executing a plugin |
| Screen | Original byte digest for every reported match |

Source checks establish file identity and line bounds only. They do not prove machine authorization, hardware execution or deployment.

## Conditional control evidence

| Source | Observation |
|---|---|
| examples/interface-sets/cnc/home.yaml:243 | Push motion.yaml |
| examples/interface-sets/cnc/motion.yaml:1355 | axis_jog_steps, identifier motion_x_steps |
| examples/interface-sets/cnc/motion.yaml:1361–1367 | Lathe profile required, competing printer, CNC, laser and plotter profiles excluded |
| contracts/components/registry.json:2445 | Actuating control, no automatic interaction |

Decision · optional replay output for layout selection, inherited visibility and enabled conditions · exact authored expressions only · no expression evaluation or machine requests

## Machine screen icon prerequisites

Full package audit · 9 of 12 installations omitted shared icon prerequisites · per-family additions limited to the exact missing icons reported by the dependency traversal · no screen generation, control changes or catalogue edits

[Icon files, hashes and referring screens](../architecture-rework/authoring-icons-1a6861ce04f1.json)

| Interface | Declarations added | Machine screens using those icons |
|---|---:|---:|
| cnc | 10 | 4 |
| laser | 11 | 4 |
| lathe | 11 | 4 |
| marlin | 10 | 4 |
| plotter | 10 | 4 |
| printer | 10 | 4 |
| prusa | 10 | 4 |
| smoothie-glcd | 10 | 4 |
| universal | 12 | 4 |

94 declarations · 12 distinct images · 13 distinct shared screens · 9 packages

`cnc/package.yaml` → `shared/icons/antenna-bars-5.png` ← `shared/machine-v1/information/live-network.yaml` (lines 181, 515, 819)

| Manifest diagnostic | Expected result |
|---|---|
| shared/machine-v1/start.yaml → shared/machine-v1/review.yaml → local-review.yaml | `missing` in path order, `referenced_by` keyed by omitted path |
| Two screens, same icon, repeated use | Both source paths once, in path order |
| Another family without those screens | No inherited requirements |
| Complete manifest | No error |

## Pi home path replay

| Recorded path ending at the correct page | Check |
|---|---|
| Different start, invented intermediate hop or cycle | Reject even if the screen digest matches |
| Gesture → open_screen → shared/status.yaml | Accept for Pi, exclude from literal navigation alone |
| Route alias with a fallback button | Follow the alias only |
| No home path in either inventory | Leave reachability unresolved |

Source · `tools/inventory_evidence.py:replay_site` checks the final page · `tools/pi_action_inventory.py:outgoing` resolves gesture destinations · reuse the latter for every recorded Pi hop on matched screens

## Concurrent screen edits

| Run | Input identity |
|---|---|
| Default | Compare live input hashes before and after the batch |
| `--freeze` | Capture and fingerprint the same bytes in marked job scratch, run against the copy and check it again |
| Copy interrupted by an edit | Reject mismatched bytes before tests |
| Original changes after copying | Evidence applies only to the listed hashes |

Observed failure · `shared/device-v1/responsive/interfaces.yaml` changed between family reads · 189 tests · component inventory rejected · replay blocked

## Component coverage reconciliation

| Source | Independent cross-check |
|---|---|
| Saved `--components --details --locate` output | One aggregate per registered kind, including unused controls |
| Per-family layouts | Union of physical paths per kind, identical layout labels for shared paths, base versus variant-only |
| Located controls | Exact set of source, family and layout triples, unique file and selector pairs |
| Empty result | Registered but unused kind only |
| Reuse | Read the completed stream without scanning the live tree or running the application |

| Authoring check | Command |
|---|---|
| Test a fixed copy | `python3 -B tools/authoring_checks.py --freeze` |
| Find gaps in a component report | `python3 -B tools/inventory_coverage.py components.jsonl` |
| Verify the route to a control | `python3 -B tools/inventory_evidence.py --components components.jsonl --pi pi.jsonl --explain` |
| Trace a missing file | `python3 -B firmware/tools/audit_sd_links.py` → `referenced_by` |

### Capture during authoring

| Incident | Correction |
|---|---|
| `lathe/coordinate-g59-1.yaml` changed between scanning and copying | One checked read per file via `content_tree.read_snapshot`, digest and copy from identical bytes |
| In-place edit during that read | Reject changed identity, timestamps or length |
| Several authors saving related files | File-level capture only. The package checks still have to accept the resulting set. |

### Pi action counts · A78

| Incomplete evidence | Check against the same saved Pi report |
|---|---|
| Action removed but screen retained | Count actions and guidance by family, group and category |
| Setting write missing | Compare setting keys and occurrence totals with reference rows |
| Missing profile | Recount each version’s request classifications |
| Setup shortcut | Unique denied edges and known source and target pages |
| Destination correct but page ownership wrong | Match action page and group to the preceding screen, exclude redirect fallbacks |
| Truncated or duplicate family | Require one summary for each of the three Pi families |

Boundary · report consistency only · no runtime, machine authorization or observed delivery claim

[Saved Pi report and eight tests](../architecture-rework/authoring-pi-counts-0a772af92db7.json) · row consistency only · live component scan rejected during concurrent edits

| Interface | Screen records | Action records | Setting writes | Machine requests | Denied setup links |
|---|---:|---:|---:|---:|---:|
| CNC | 258 | 8,208 | 702 | 1,163 | 1 |
| Printer | 267 | 8,407 | 702 | 1,212 | 1 |
| Laser | 255 | 8,285 | 702 | 1,155 | 1 |

```sh
python3 -B tools/pi_action_evidence.py pi.jsonl
python3 -B tools/test_pi_action_evidence.py -v
```

| Equal totals, different records | Identity within one screen |
|---|---|
| One replaced action, duplicate of a neighbour | Category and full authored location |
| Two categories at one node | Distinct records |
| Same location on the next page | New screen, new set |
| Guidance layout | Layout index within this screen |

## Screen total correction

| Captured run | Evidence |
|---|---|
| Input list | `93734ec5eea4734d1143ffaaa13a8421f6c0d4752f262ab0a8d8dcc0f11149f5` |
| Tests | 200 across 12 suites |
| Literal links | 12 installations · 1,132 distinct YAML files · 0 errors |
| Component inventory | Stale README count · 211 listed, 212 shared screens present |
| Correction | `examples/interface-sets/README.md` line 19 · 211 → 212 |
| Reuse | Original test logs, links, panel index and Pi output with byte hashes |
| Rerun | Component inventory, coverage and route replay with conditions |

[Captured Pi report and ten tests](../architecture-rework/authoring-pi-counts-b15c1a0e107d.json) · 24,787 action rows on 780 packaged screens · per-family totals include shared screens

| Interface | Screen records | Action records | Setting writes | Machine requests | Denied setup links |
|---|---:|---:|---:|---:|---:|
| CNC | 258 | 8,147 | 702 | 1,163 | 1 |
| Printer | 267 | 8,395 | 702 | 1,212 | 1 |
| Laser | 255 | 8,245 | 702 | 1,155 | 1 |

| Check | Captured suite evidence |
|---|---|
| Package links and declarations | [35 tests](../architecture-rework/authoring-audit_sd_links-b93fc8e25c37.json) |
| Screen locations | [22 tests](../architecture-rework/authoring-screen_inventory-9729cc306180.json) |
| Component command | [6 tests](../architecture-rework/authoring-inventory_command-703606ca1003.json) |
| Pi and literal routes | [18 tests](../architecture-rework/authoring-inventory_evidence-7b359eb9de32.json) |
| Count refresh | [7 tests](../architecture-rework/authoring-inventory_counts-de7ca4e65baf.json) |
| Research index | [20 tests](../architecture-rework/authoring-panel_index-cb4f7195a1d7.json) |

### Comparing a captured run with the checkout

| Evidence | Decision |
|---|---|
| `inputs.json` digest differs from `results.json` | Reject before comparing |
| Changed, removed or newly added input | Exact repository path, captured and current digests, no automatic approval |
| Same content with a newer timestamp | Unchanged |
| One changed README count | Show the path separately from screen changes. A rerun still has to confirm that the count is right. |
| Changed input definition | List obsolete inputs and new paths as differences. Never execute code from the saved directory. |
| Failed run on unchanged inputs | Keep the original outcome separate. Matching bytes cannot turn failure into success. |

```sh
python3 -B tools/authoring_drift.py "$FIRST_RUN" --against "$SECOND_RUN"
python3 -B tools/authoring_drift.py "$FIRST_RUN"
```

| Exit | Input comparison |
|---|---|
| 0 | Identical file names and bytes |
| 1 | Changes listed before the summary |
| 2 | Invalid or incomplete evidence |

`FIRST_RUN`, `SECOND_RUN` · directories from the runner’s initial artifact records · `before_outcome` and `after_outcome` remain independent of the comparison exit code
