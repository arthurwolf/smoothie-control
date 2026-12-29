# Smoothie Control · four shifts, one repair plan

20 December 2026 · Proposed work, no product changes. Read the [walks and captures](../research/shift-notes.html) alongside this plan. A numbered register item is an acceptance case, not necessarily a current defect.

[Current per-case verification](shift-verification.md) · [Walk setups, actions and original frames](shift-walk-inputs.json) · [Screen variants, controls and consumers](shift-route-inventory.json) · [Display presets and boundary inputs](shift-display-inputs.json) · [Before and after](../shift-repairs.html)

**Start with controls whose appearance and action disagree.** Prioritize moving targets, stale job actions and unknown outcomes. Then fix getting to the right target, using it on a small display and returning with the right context. The same change must work from a shortcut, a shared page, a family menu and a restored history entry.

## Scope and evidence

| Chapter | Walks | Cases | How to locate a case |
|---|---:|---:|---|
| Morning | 55 | 195 | M001–M195 match the printed numbers |
| Afternoon | 35 | 47 | A01–A47 correspond to rows 196–242 in the status file |
| Night | 21 | 72 | N/ followed by the printed code, including gaps |
| Fourth | 14 | 21 | D01–D21, distinct from night N/D1 |
| Total | 125 | 335 | One row per observation in the linked register |

Jump to [delivery order](#delivery-order), [implementation](#architecture-and-implementation), [coverage](#coverage-and-release-gates) or the [case register](2026-12-20-shift-notes-cases.md).

The [earlier repair record](../research/shift-notes-status.md) matches all 242 earlier titles in order. All rows say Fixed, including positive observations. Preserve those results as tests. The earlier caption measurement missed a whole clipped control, and the 172 × 640 absolute move with Go visible remained unchecked. Repeat that specific test. Treat later reports as reproductions on their stated builds. The fourth shift used the December 18 demo. Its keyboard trace, page loads and temperature examples cannot prove physical device behaviour. The first tap on Stop was observed, the second was not. The Door string was synthetic. A missing reply in a fixture cannot establish missing firmware support.

**Decision for each row.** Capture the original entry on the current checkout first. If it passes, keep the implementation and add the missing assertion to the existing test owning it. If it fails, follow the linked work package, repair at the first layer where the trace diverges and repeat on every consumer. If evidence is insufficient, supply the missing fixture or profile and leave the row open. A passing later walk is a positive control for an earlier failure. Never discard either. Historical Fixed does not close a new check.

**Working rules.** Follow [screen design](../screen-design-rules.md), [repair examples](../screen-repair.md), [physical input semantics](../input-capabilities.md), [shared migration](2026-12-07-shared-screen-migration-execution.md), [simplification decisions](2026-12-09-screen-simplification.md) and [measured savings](2026-12-11-screen-simplification-report.md). Preserve simple names, direct controls, short state and reasons. Put procedures in documentation. Keep continuous scrolling. Retain the single C++ engine on hardware and WebAssembly, with host measurement and painting only. No replacement layout in Vue, separate demo interpreter or global rewrite of screen documents.

**Execution update, 26 December 2026.** The current project instructions supersede the historical screen generation steps below. Edit saved screen YAML directly and rebuild packs, contract bindings and browser modules in isolation. Arthur requested independent implementation work throughout remote builds and tests. Preserve running snapshots and use fresh inputs for later changes.

## Delivery order

- [ ] **Baseline.** Freeze a source manifest and generate a clean comparison outside the checkout. Index all resolved screens and reproduce the priority cases below. Save failing tests before edits. In parallel land isolated corrections to icons, names, percent display and redundant captions once their owners are known.
- [ ] **Contain misleading actions.** Implement State, Guard, Job and Demo first. Pilot the mill under Hold, a remote file, a stale stop review and the paused demo. Require request traces as well as screenshots. Fix Shell hit stability in this wave.
- [ ] **Remove navigation failures.** Apply Routes, Input and Edit to one shared editor and the smallest input row. Extend to the register once alias, focus, permission and draft tests pass. Run Files against both controller generations.
- [ ] **Finish workshop tasks.** Roll out Motion, Origin, Heat, Health, Setup and Home by common task, followed by family differences. Run the entire consumer matrix after each shared change. Keep host onboarding changes independently reversible.
- [ ] **Close by evidence.** Complete the register, source-to-package checks, visual and interaction gates below. Keep release blockers and unmet evidence separate from completed code.

Use one reviewable change per behaviour, with its producer, generated output, callers and tests. Do not mix layout churn with protocol changes. Revert a failed experiment by dropping that isolated change and retaining its failing case. Never roll back unrelated workspace edits.

## Architecture and implementation

### Change ownership and migration

| First failing comparison | Fix owner | Proof before expansion |
|---|---|---|
| A task is wrong in one authored family | Its source task, label or icon | Original walk plus one sibling that must stay unchanged |
| Several families generate the same wrong route | Shared task authoring and destination map | Compare resolved action, arguments, guards and return paths in every caller |
| Generated output is correct but the selected root is wrong | Variant eligibility, pruning or package staging | Compare the catalogue, browser pack and staged device pack at both sides of the threshold |
| A correct control moves or loses its target during input | Common engine geometry, focus or event dispatch | Same normalized inputs, frame rectangles and intents in native and browser runs |
| Browser input differs before reaching the engine | Host adapter or preview settings | Match events with hardware simulation off and in each explicit simulation mode |
| Identical controller replies produce different snapshots | Machine protocol service in each host | Replay the same raw transcripts and compare validity, time, identity and delivery |
| Demo status and controls disagree | Demo session transitions | Replay through Back, direct entry and the wide menu with an empty machine request log |

**Refactor in place.** For each repeated behaviour capture the old effective output first. Extract the smallest pure function that can reproduce it without a visual change. Replace a single authoring call, compare the emitted structure, then change the behaviour and migrate the remaining callers. Use the existing shared library for identical tasks and arguments for genuine variations. Keep machine-specific operations at the family boundary. Delete the old branch only after the reverse reference census is empty. Do not add a parallel registry of all screens.

**Contract changes.** Where host capabilities must grow, start with the typed contract and a fixture for an older host that lacks the field. Extend both decoders and validators, the host observation or request layer and its tests before binding the new data. Missing optional facts leave an honest unavailable state. New mutating operations stay disabled on old hosts. Preserve existing settings keys, package routes and valid user customizations. For favourites with changed destinations, migrate by resolved task and arguments, never by translated label. Keep unresolved entries inspectable and editable.

**Pilot cases that determine the rollout.**

| Start with | Compare | Required result |
|---|---|---|
| M177, A15, N/J5 | Scrolled laser menu, refresh and pause feedback | Same position activates the same target or nothing, never motion or cancellation |
| M024, N/A3, N/S1 | Alarm without details, then link loss | No all-clear text or stale live commands, no replay after reconnect |
| M102, N/H3, N/J6 | Delayed playback, hold and an external file | Status remains truthful through late packets and stale cancellation review |
| M054, A28, N/F1 | Numeric names, a locked panel and entry 170 | Exact file identity, no write on denial, demonstrated lookup beyond first retained set |
| M122, A36, D07–D09 | Directional and linear input on the same row | Correct target, device and state remain visible through commit |
| M136, A37, D01–D02 | Pause, decline Stop, Back and stale Finish | Paused job remains unchanged without Resume or deliberate cancellation |

Use these comparisons to choose the layer to change. They do not replace the remaining cases.

Source locations are starting points in the reviewed checkout. Follow symbols if lines have moved. Each register row inherits the implementation, failure handling and tests in its named package.

### Routes

1. Build on the existing graph and shared task mapping in `examples/interface-sets/shared_tasks.py:88`, `examples/interface-sets/generate.py:71,1666` and `examples/interface-sets/section_menu.py:24`. Record family, entry path, aliases, arguments, selected root, requirements, guard, return mode, visible label, accessible name, icon and final action. Include saved favourites, special presses, direct paths, keypad activations, task guides, the browser graph, and inbound links from other packages. Resolve references after filtering. Detect loops, duplicate parents, lost arguments, broken relative links and hidden sole actions.
2. Extract a small authoring record for destinations already repeated in menu, sidebar and shortcut code. Key it by task and arguments. Derive compact and full labels, icon and accessible name from that record. Apply it **before** `examples/interface-sets/presentation.py:71`, `examples/interface-sets/operator_text.py:220` and final pruning. Stop using translated text or a file stem as a command discriminator. Keep distinct tasks separate even when their labels coincide. Audit final emitted labels for later rewrites. A single wrong label stays a one-line edit at its source.
3. Filter by profile and supported operation before counting choices. Zero leaves a named reason and usable exit. One safe link may replace its wrapper if the wrapper owns no state, action, review or useful information. Two or more retain the chooser. A shortcut never auto-selects a file, changes an offset, issues a request or skips confirmation. Preserve old package-relative targets as forwarding routes where persisted links require them. Retain shared `required_content` and check fresh and upgraded cards.
4. Push for a child task, replace for a mode change, collapse a return to the same logical parent. A reselected active destination is a no-op. Restore valid focus, scroll, selection and draft by route plus target. Distinguish two axes or tools sharing one file. When the target vanishes, choose the next safe peer and state what changed. No implicit retargeting. Exercise deep links, repeat visits, modal dismissal and the navigation-depth limit.

### State

**One interpretation of a reading.** Use the existing machine snapshot, observation timestamps, capability profile, connection epoch and request delivery fields. Keep protocol parsing in the machine services. Author shared expressions for consumers in `examples/interface-sets/design_system.py:11–31`. Only add an observation or derived field to the shared contract when the snapshot cannot answer a question. Give both machine services the same recorded inputs and expected outputs. No second poller per tile.

| Evidence | Render | Action rule |
|---|---|---|
| Explicitly absent device | Omit irrelevant tile, name missing mapping on direct entry | No request |
| Capability not established | Unknown configuration, short reason | Detection or read-only diagnosis |
| First query outstanding | Checking, stable geometry | Coalesce duplicates |
| Fresh reading including zero | Value, unit, device and frame | Existing guards still apply |
| Refresh within freshness window | Keep reading with checking indicator | No state reset |
| Expired or conflicting | Last value marked stale with age, or No reading if none | Block operations needing fresh proof |
| Delivery pending, refused, uncertain, acknowledged | Name the request and its outcome separately from measured state | No blind retry or invented success |
| Lost controller or changed installation | Last state marked historical and identity invalidated | Reconnect and review again |

Use monotonic observation age and each channel’s freshness policy. Never renew an old axis from an unrelated temperature packet. Share request generations so late replies cannot clear newer feedback. Test empty, delayed, reversed, partial, duplicated and malformed replies, plus a controller restart during refresh. Compare Home, sidebar, detail and editor at the same snapshot revision.

### Guard

- **Authority.** Share the visible reason and eligibility calculation across entry, detail, preset, review and shortcut. The host revalidates the actual command, capability, target, limits, authorization, freshness and session at dispatch. Preserve read-only inspection. Differentiate unsupported, disconnected, locked, busy, pending and missing evidence. Remove any generic disabled reason masking a specific failure. Never enlarge permissions to cure a grey button.
- **Alarm.** The checkout already has `native/core/src/alarm_overlay.hpp:10`, modal input dispatch in `native/core/src/runtime.cpp:998–1019`, a typed unlock in `packages/machine/src/protocol/supported_operations.ts:30` and a matching firmware policy in `firmware/components/sc_machine/src/request_policy.cpp:45`. Test that path first. Alarm outranks empty message arrays, stale normal readings and recommendations. Show a cause when observed, otherwise “Alarm · cause unknown”. Capture focus and cancel outstanding touches. Do not let a finger release activate the overlay. Keep acknowledgment, unlock, axis referencing and restart distinct. Audit any combined unlock/home flow for explicit scope, fresh clearance and separate motion authorization. Never infer Idle from an acknowledgment. Retain existing permission requirements and never send free-form console text as a fallback.
- **Stop.** Trace `native/core/src/operator_navigation.hpp:101–111`, `examples/interface-sets/generate.py:763–774` and `packages/machine/src/protocol/gcode_serializer.ts:158`. Classify each painted control by its actual event. A review link says “Stop…” and opens “Software stop” with a distinct “Send stop” action. An existing direct command must keep its semantics. Do not add a review to a direct path or silently turn navigation into a command. Keep the command slot reserved through load, alarm transitions and keyboard editing where supported. Verify the reserved queue slot in `packages/machine/src/command_arbiter.ts:28` with a full ordinary queue. Distinguish simulation, file cancellation, best-effort software halt and physical emergency protection. Never assert motion ceased from command delivery.
- **Link loss.** Retain the system recovery boundary in `native/core/src/connection_recovery.hpp:17`. Replace machine interaction with recovery, identify the prior controller and last job, and state “Connection lost · motion unknown” for a previously active machine. Never display an operable remote Stop without a transport. Preserve the selected safe profile, never silently regrant control or replay a motion. On reconnect restore inspection context only after identity checks. Test unplug during a pending request, alarm plus link loss, restart with the same address, changed controller and successful recovery.

### Job

Refactor the transition logic at `packages/machine/src/telemetry_store.ts:243–301` and `firmware/components/sc_machine/src/telemetry_store.cpp:98`. A named timing reply can currently assign running and retain a path only on equality with a previous path. Feed the two implementations a common event table and golden traces. Keep controller motion state, file playback state, reported file identity, local selection, delivery and completion evidence separate. A view cannot promote one to another.

| Input sequence | Expected state and controls |
|---|---|
| Run without a confirmed file | Keep Run and any valid metrics. Explain unknown playback identity. No fabricated file. |
| Pause requested, then byte progress | Pending stays pending until qualifying observation or timeout. No duplicate command. |
| Hold plus a fresh timing report | Show Hold and progress together. Do not equate feed hold with a confirmed file pause or infer Resume. |
| Confirmed file pause with matching file | Offer Resume only under the serializer’s state and permission rule. Hold the action slot fixed. |
| File started elsewhere | Preserve reported name for display with provenance. Permit reviewed cancellation only with a fresh unambiguous active identity and validated controller support. |
| Idle after activity | Distinguish observed completion, explicit cancellation, abort and unknown end. Save a bounded last result with time and file. Repeat returns to review. |
| New file, epoch, stale reply or changed path | Expire the review and old actions. Require a new selection or confirmation. |

Use `packages/machine/src/protocol/gcode_serializer.ts:145–157` as a boundary. A displayed string must never become authorization through a missing optional path. Check replay of same-name files and reuse of a path after reconnect. Where a generation cannot identify a run reliably, keep cancellation blocked with its reason. Preserve path checks on Start and Resume. Keep Pause and Resume mutually exclusive in one stable slot with an explicit pending state. Suppress double activation across transitions. Put Cancel apart from Pause, review its target and retain independent Stop access. Consolidate timing on Job. Show byte detail on demand and a truthful status/diagnostics page when recovery cannot restore playback.

### Shell

Fix placement in the emitting layout first. Use `native/core/src/operator_navigation.hpp:14,138`, `native/core/src/motion_toast.hpp:13`, `native/core/src/layout.cpp:32`, `native/core/src/button_fit.hpp:32,104` and `examples/interface-sets/long_bar.py:6` for repeated defects. Reserve title, status, feedback and footer bounds before fitting the continuously scrolling body. Use the same bounds for painting and hit testing. Keep order, footprint and rail width unchanged when a request, warning, lock, profile or status appears. Clear ordinary transient feedback on leaving its task. A persistent alarm belongs to Guard.

Measure the final icon, badge, press hints, text and focus outline against the clipped hit region and actual round chord. Reserve the badge gutter before page-wide type fitting. Preserve minimum theme type and target size. Reduce decoration or stack the icon, shorten a label with full accessible text, then scroll content. Never scroll within buttons. Keep at least the documented horizontal and vertical breathing room in [button sizing](../screen-design-rules.md#size-buttons-together). Avoid reintroducing a global frame conversion without measured benefit and parity.

For every potentially moving control, record rectangles and target IDs before press, during refresh, after expiry and on release. Tap the old centre, edges and adjacent gap, then drag. Verify the emitted intent and payload. Include the 7 mm target extension in `native/core/src/input.cpp:30`. A gesture cannot become motion after a reflow. Cancel the press if its logical target or enabling context changed. Require fixed exits and zero unintended requests.

### Input

Trace physical or browser input → normalized event → target → scroll → frame → accessible focus. Start at `web/src/composables/use_controls.ts:40`, `native/core/src/input.cpp:54,169–184` and `examples/shared-screens/author.py:146–177`. Spatial navigation and the focus-context hint already exist. Reproduce with the panel focused, simulation off, then with encoder and two-button simulation. Verify whether Down became Next in the adapter before changing spatial scoring. Tab leaves the preview at its ends. Never steal keys from a host field.

Use directional neighbours within the active region, prefer overlapping cross-axis bounds and preserve the column across rows. Linear Next and Previous follow logical order, including offscreen rows. For an active value that becomes disabled, keep its check mark and relocate focus within the same group without activating anything. Do not select Stop as a fallback. Keep a single focus outline separate from recommendation, current setting and press feedback. Preserve the last working input path when changing overrides.

Reveal the complete focused row and its named context inside every ancestor clip, excluding fixed controls. If the context plus row cannot fit, use the existing title slot for the focused device and value, including on return from a detour. Keep a stable accessible name. Add a shared engine facility only if authored grouping cannot express this. Test pointer, keys and touch on the same row, last row removal, disabled current choice, resized viewport, mirrored layout, focus loss and Escape.

### Edit

Extract common authoring for observed value, unsent draft, presets, validation, review and delivery. Keep drafts keyed by installation, epoch, task, device, units and axis or work system. Never restore one into a different target. A matching Back restores the draft and marks it on the parent. Changing target invalidates the action and requires review. Clear transient validation locally on correction or exit. Use selection on first edit, preserve valid zero, accept leading zeros under the existing numeric grammar, validate range and precision before dispatch and keep signs and units through reformatting.

Use labelled, visibly editable fields with accessible units and large equal steps. Presets populate the same draft as exact input. Apply issues one typed request. Confirmed values change only on matching evidence. Keep local preferences distinct from machine drafts. Display user units once, convert at the boundary, and round-trip minimum, maximum, zero, signed decimals and the value between two presets. For fan speed test raw 0, 1, 127, 128 and 255 without rewriting the raw value on mere navigation.

### Files

1. Keep the existing continuous table in `examples/interface-sets/controller_files.py:3–26,78–88`. On entry request a listing once if permitted and not fresh or pending. Key cache and request by installation, epoch and folder. Show checking, complete empty, complete populated, partial, denied, unreadable and timeout as distinct results. Keep manual Refresh. Never describe a truncated or failed reply as an empty card.
2. Trace the cap through `packages/machine/src/config.ts:38,75`, `packages/machine/src/protocol/response_assembler.ts:71,86`, `packages/machine/src/jobs.ts:5` and `firmware/components/sc_machine/src/machine_config.cpp:25,58`. The default depends on queue depth. The observed 128 is not a universal constant. Distinguish omitted malformed entries from capacity exhaustion. Do not raise limits globally. Preserve path bytes, spaces and numeric suffixes according to the proven dialect. Display sizes and reliable dates in separate fields. Never strip a possible filename suffix to infer metadata.
3. **Find file 170.** First test whether the transport actually delivers that entry. For a full stream with a bounded retained set, introduce a query-scoped prefix/filter applied during validated ingestion before the retained-entry limit. Continue parsing under existing byte and timeout limits. Keep bounded matches, a partial flag and counts only where known. For a complete stream that exceeds memory, evaluate bounded sorted windows with a stable full-path tie-breaker, refetched on scroll and invalidated on change. Prefer an evidenced controller cursor if supported. Avoid unbounded caching or arbitrary page controls. Mark search scope explicitly when only cached rows can be searched.
4. If the wire itself truncates, a local filter cannot recover omitted names. Test a supported subfolder or validated exact path with completion from known entries. Specify a separate controller-side listing/search capability and matching protocol tests if no existing operation can reach the entry. Until implemented, label the limitation and keep the full discovery case open. Do not promise full sort or search over an incomplete result.
5. Folder taps enter folders. A file name opens review with the full path. Keep selection, request acknowledgment and Start separate. Make the row action clearly review-oriented and large enough for touch. Never start on a row tap. The manual path buffer must not receive the last denied selection. Capture path and epoch on review and compare them again at activation. Test rename, replacement, duplicate basenames, UTF-8, nested folders, zero bytes, card removal, changed epoch and selection timeout. Verify no unintended selection or start on scroll.

### Motion

Use `examples/interface-sets/generate.py:371–451,493–521`, `examples/interface-sets/final_structure.py:35–62`, `examples/interface-sets/position_help.py:6` and the shared motion components. Split procedures from axis movement. Show the selected axis, increment, sign, units, position and freshness before a jog. Put the dial and related step pad near each other. Keep same-axis Exact, Map and Reference links bound to their real parameters. Preserve live checks on repeat presses and stop accumulation on release, stale position, alarm or changed target.

Separate fixed increments from the positive session distance used to populate an Exact draft. Do not change fixed steps, signs or rotary controls when editing that preference. Mode changes update the editor in place. Give the primary field and move action the largest usable targets. Offer an XY pad only for a valid pair, with independent X and Y taps. A true diagonal needs an evidenced coordinated operation, limits and a reviewed target. Never synthesize one by sending two unreviewed moves. Keep radial and longitudinal lathe axes, rotary degrees and reported radius/diameter convention explicit. Do not invent a Y axis or convert X silently.

### Origin

Use one parameterized picker and one scoped review model for inspection, activation and setting offsets. Start at `examples/interface-sets/generate.py:429,1321` and `examples/interface-sets/parametric_pages.py:54`. Carry active system, inspected system, requested system, operation, axes and coordinate frame separately. Preserve the stable G54 through G59.3 order, mark current independently of focus, and keep configured fixture names secondary. Use three columns where legible and fewer columns with continuous scrolling otherwise. No silent fallback to G54. Inspecting another fixture must emit no write.

Show work, machine and displayed readings with distinct labels. Put affected axes, active system and applicable prerequisites above the committing action. Invalidate review on a modal or system change. A Z-only focus path cannot expand to all axes. Keep probe, endstop, position and actual reference proof distinct. Show effect timing for stored Z, live adjustment and coordinate zero. Never sum quantities with unknown inclusion or units. Test a second vise, an unknown modal state, a fresh idle controller with an old selection, and a changed offset during review.

### Heat

Generate a repeated device group from mapped identities in `examples/interface-sets/generate.py:461,1100` and the shared outputs and overrides library. A sole heater opens directly when that loses no status or choice. Multiple devices retain named readings and individual routes. No configured device leaves an unavailable reason on direct entry. Distinguish reported actual, target, requested and stale. Do not infer a nozzle from a bed-only profile or a fan from a default fixture. Offer preheat and manual filament tasks in context. Flow tuning belongs to the job. Keep existing limits and interlocks independent of screen order. Test one missing sensor among several, a tool change while editing and no machine permission.

### Home

Compose one prioritized status group from State and Job. Show an active job with file and progress, otherwise the family’s most useful valid observations. Use strong fill for one available next action, never for focus, active settings or a denied request. Always retain a route to the active job. Apply shared sizing through `examples/interface-sets/presentation.py:44,71`, `examples/interface-sets/long_bar.py:6` and `examples/interface-sets/section_menu.py:24`. Use width for grouped readings and larger numerals before expanding navigation. Preserve distinct family structures.

| Consumer | Keep prominent | Remove or regroup |
|---|---|---|
| Mill and universal | Work position, fixture, feed, active job | Duplicate Files and preparation links |
| Lathe | Radial X, longitudinal Z, tool and units | Inapplicable plane and unmapped axes |
| Laser | Start corner, focus height and observed enclosure | Unsupported automation without a reason |
| Plotter | Sheet origin, pen assignment and lift state | Generic tool numbers as the primary route |
| Printer and compact universal printer | Nozzle, bed, current job | Empty hardware tiles and one-item menus |
| Prusa-inspired | Filament, temperature, movement, calibration | Overlapping Control and More controls groups |
| GLCD and Marlin-inspired | Watch or Info, file, progress, useful position | Duplicate Back tiles, decorative empty cells |
| Large workspace | Stable section rail, live details, labelled axis actions | Duplicate dashboard menus and repeated unavailable legends |

### Health

Build one read-only health summary with populated values and drill-downs using the existing diagnostics and observation channels. Include controller link, firmware, configuration, panel network, mapped inputs, alarms, power and peripherals. Distinguish unsupported, missing and stale. Group repeated absence without hiding individual exceptions. Retain the console as a permissioned tool. A rejected query stays local with a recovery path unless the connection itself failed. Do not grant console access as part of detection.

Put Detect machine and Choose interface together. Detection reads configuration only. Present positive matches, ambiguity and explicitly unavailable capabilities separately. Rank compatible packages, show current and proposed selection, then switch only on an explicit choice. Preserve old package and selection until the new package loads. Reject incompatible sizes with a usable alternative. Test no match, hybrid, failed switch, missing shared content and reconnect to a different machine. Move rare absence detail off the main list. A laser enclosure signal must never be inferred from an arbitrary state string.

### Setup

Separate host responsibilities at `web/src/components/ConnectionSetup.vue:2–10`, `ConnectionRecovery.vue`, `DisplayStage.vue`, `InterfacePicker.vue`, `FavoriteSettings.vue`, `InterfaceGraph.vue:2` and `web/src/stores/shell.ts`. Present Connect, existing profiles and Try demo first. Keep imports and customization reachable. Adapt the form to actual browser transport support, expose required firmware and address choices together and validate near the field. Offer only evidenced baud presets. Keep machine and console permission explicit and separate. No silent connection, default control grant or automatic transport fallback.

Collapse setup sections independently on a phone. Focus the opened section, retain the form on failure and return to the panel on success. Fit inside the usable stage after host controls, scrolling and keyboard insets. Keep host resizing separate from engine layout. A preview device toggle cannot assert controller detection. Use the same validated destination list for graph search and favourites. Undo edits, prevent empty entries becoming live, restore after reload and flag removed routes. Keep explicit host actions separate from machine intents.

Author shared device settings in `examples/shared-screens/author.py:63,87,146,190`. Reuse the current input context extension. Keep display, sound, reduced motion and favourites available independently of gesture support. Network selection only populates a form. Give secured choices password focus, mark security in each row, and keep connection result beside the selected network. Isolate simulated results from device settings. Never persist secrets in captures.

### Demo

In `demos/3d-printer/source/session_tasks.py:6–12,34–68` state injection currently recognizes literal status messages. Replace that dependency with explicit named transitions in the demo authoring source and derive status wording from the transition. Use `demos/3d-printer/source/author.py:748,1029,1045` and source content, not edits across generated size roots. Keep one session owner for selection, active job, progress, heater targets, filament, corner checks and the last simulated reference. Do not copy real-machine authority into the demo.

| From | Event | Required effect |
|---|---|---|
| Idle | Browse or review | Changes candidate only. Cancel returns to the same file. |
| Idle with reviewed file | Start | Copy candidate into active file once, reset progress and enter running. |
| Running | Pause | Replace active-job presentation with paused state. Preserve file and progress. |
| Paused | Back, Home, Tune, filament, decline Stop | Preserve pause. Every re-entry resolves to the current job state. |
| Paused | Resume | Return to running once. Ignore stale Pause or Finish inputs. |
| Running | Advance or finish | Advance only below 50%. Finish once. Show completed file and allow repeat via review. |
| Active | Confirm simulated stop | End only that job. Decline preserves the prior state. |
| Any | Reset demo | Clear only documented demo state. Preserve actual panel preferences. |

Make stale controls ineligible at activation as well as hidden at render. Resolve any legacy running/paused path through a state-aware job presentation. Use replacement history for state transitions. Guard alternatives in sidebar, shortcuts and restored history. Test the original Back path at 0% and 50%, direct stale entry, double activation, reload and repeat. Keep simulated targets separate from readings. Never infer actual loaded material from a preset. Derive corner progress from a set of four unique identities, retain front/rear orientation and require four before acceptance. Keep the mesh visibly illustrative.

## Where the sketches need a different solution

| Suggestion in the walks | Implementation decision |
|---|---|
| Make Stop immediate everywhere | Preserve established command semantics and separate navigation from dispatch. Record taps, bytes and response. Treat a change in actuation policy as its own reviewed contract change. |
| Cancel an unidentified job or add Delete to file rows | Keep provenance and authorization checks. Fix identity loss. No deletion capability follows from a listing or a Play icon. |
| Hold means Resume, idle means Finished, Door means lid open | Keep independent signals. Label the actual observation and expose only a supported action. |
| Default to a specific baud rate or merge permission switches | Prefer a documented matching profile. Keep read-only setup useful without device control. |
| Always sort newest first or show an omitted count | Offer date order only with trustworthy timestamps and a stable tie-break. Show exact omitted counts only with a known total. |
| Always add new shortcuts, gestures or instructions | First reduce redundant routes and show the actual state. Keep a visible route for people without that gesture. |
| Reuse one layout everywhere | Share task meaning, data and guards. Keep genuine size, shape and machine differences. Compare actual resolved roots. |

## Coverage and release gates

1. **Inventory before implementation.** Read `examples/interface-sets/catalogue.json` and every package entry. Include cnc, laser, lathe, plotter, printer, prusa, marlin, smoothie-glcd, universal, universal-small, universal-large and the separate 3D printer demo. Include all inbound consumers of shared machine, device and gesture pages, system overlays, imported packages using changed primitives, browser preview, editor, desktop and firmware hosts. For shared engine changes add representative custom screens that opt out of default controls. Enumerate unreachable definitions and explain exclusions. The retired C6 target stays excluded.
2. **Size coverage.** Enumerate `web/src/display_presets.ts:3–23` at execution time. Today this includes round and square 360, 480 square, 800 × 480 and its portrait, both 640 × 172 orientations, 600 × 450, 1024 × 600, 256 × 144, 640 × 480, 1280 × 720, 1920 × 1080, 2560 × 1440, 3840 × 2160, 720 and 1080 square, 1920 × 720, 3440 × 1440 and 720 × 1280. Add every supported board viewport, web widths 390 and 1280, actual round chords and each exposed round layout. Test each root at the threshold and one pixel either side in each relevant dimension. Inspect both orientations after live resize.
3. **Eligibility.** `examples/interface-sets/generate.py:166–167` uses 600 × 400 for large layouts. The design feedback asks for larger than 800 × 600 yet calls out 1024 × 600. Preserve current eligibility while measuring. Test 599/600/601 × 399/400/401 and 799/800/801 × 599/600/601, plus 1024 × 600. Trial a fit-based rule requiring the rail, readings and minimum controls to coexist. Record which sizes pass. Change catalogue, picker, generator, pruning, staging and review matrix together only after reconciling the boundary. Keep all classes in general universal, specialized sizes in small and large, and shipping-time pruning for other families.
4. **Build the cross-product.** For every case enumerate eligible family × resolved root × size × input × relevant profile/state. Run reachability, guard and geometry checks on every applicable combination. Record why a cell is inapplicable. Cover zero, one, several and maximum mapped devices, removed selection, hybrid machines, aliases, unavailable features, empty and full lists, unknown, zero, signed extremes, stale transitions, long words, mirrored text and light/dark themes. Exercise touch, pointer, keyboard, encoder, two-button, directional pad, joystick and gamepad as supported. Verify both logical focus and the resulting action. A missing fixture is an open cell.
5. **Replay the whole journey.** Run each of the 125 original walks on its original setup, then the affected task through every route and applicable root. Use recorded or labelled synthetic controller sequences. Hold the scroll position for three status updates, repeat a denied file selection during playback, interrupt two different numeric edits and a two-corner check, then compare taps to a numeric hotend target with identical equipment. Record taps, scrolls, wrong destinations, stale identities, command count and delivery. A shorter route cannot count as a win if it skipped a review.
6. **Proof at each layer.** Extend existing machine service fixtures and native qualification, then compare native and WebAssembly event traces. Reuse `tools/screen-trace/census.py`, `compare.py`, `web/scripts/qualify-interface-redesign.ts`, `qualify-shared-screens.ts`, `qualify-alarm.ts` and `qualify-demo.ts` with appropriate fixtures. Capture the interactive renderer at the selected root, including the actual demo launch. Compare enabled state, label, focus, clipping, target, request and postcondition. Inspect each changed visual layout, the smallest and largest consumers and every reported failure. Store screenshots and label manual review separately from automation. For before/after HTML use equal native dimensions and `docs/research/pixel_diff.py` with percent changed. A pixel diff alone proves no behaviour.
7. **Regeneration and deployment boundary.** Use isolated output for each generator, compare parsed output against a clean generation from the same source, and preserve independent themes, artwork and edits. Rebuild the generated WebAssembly module after engine changes. Check contract decoding, reachable aliases, `firmware/tools/audit_sd_links.py`, shared package references, staged SD contents, demo embedding and emulator behaviour. Compare generated document size with `contracts/types/common.yaml:84,117` (262,144 bytes per document), decoded memory, pack sizes, frame time, peak heap and firmware image against both application slots. The existing [project backlog](../TODO.md) records image-size and hardware gaps. Preserve these as distinct release gates. Never bypass a limit or silently strip a variant. Run compilation, browser rendering and heavy qualification through remote ni-build infrastructure. Hardware and machine actuation are outside this planning task.
8. **Close independently.** For each row save the tested revision, source owner, resolved path and arguments, displays, input modes, fixture, precondition, action, observed result, comparison and remaining exclusions. Report coverage by cases and by combinations. A row is verified only when all required cells have evidence. Keep historical reports intact. Never mark the entire family fixed from a pilot, a build or a caption check.

## Case register

Open the [335-case register](2026-12-20-shift-notes-cases.md). The case links open the original walk. The middle column names the shared implementation above. Each row gives the specific change or regression check in addition to the package tests. Where controls already satisfy the check, preserve them. Recheck all later edits labelled unchecked in the report.
