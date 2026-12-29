# Touch probing from Smoothie Control

2026-12-21 · Implementation plan · No machine operations authorized by this document

An operator at the mill should be able to load the wireless probe, find the two stock faces automatically, measure the top and verify the work origin without opening the workshop laptop. On a machine with no configured probe, the operator should see no probing screen or link. Ordinary manual work zero, homing and coordinate inspection must remain usable independently.

## What exists and where to change it

* The [aluminium trial](../../../smoothie-bench/docs/wood-surfacing.html) records the laptop tool change and the measured corner at lines 157–164. Lines 238–247 document a missed corner and a successful retry on displaced stock. Use both placements as regression cases.
* The laptop's [Work zero controls](../../../smoothie-bench/ui/src/components/workshop/ControlWorkZero.vue) lines 2–27 and [routine builder](../../../smoothie-bench/ui/src/workshop/probe_routines.ts) lines 12–61 establish the operator tasks. Its corner sequence assumes a particular approach, a 10 mm sidestep and intermediate zero changes. Reproduce the result while deferring offset writes until all requested contacts succeed.
* [Machine configuration parsing](../../native/machine/src/internal/interface_profile.hpp) lines 7–42 already recognizes enabled `zprobe.enable` and `probe.enable`. It does not validate the probe input there. [Machine service](../../native/machine/src/machine_service.cpp) lines 183 and 227–229 publishes loading, parsed and failed profiles. [Browser wire decoding](../../native/wasm/src/runtime_wire.cpp) line 323 carries the probe flag.
* [Screen authoring](../../examples/interface-sets/generate.py) lines 1058–1064 shows the signal, reported Z and work system. Reported Z is the position reading, never proof of a hit. Some entries already have a guard, for example [Main menu](../../examples/interface-sets/smoothie-glcd/main.yaml) lines 282–285. Audit the final generated routes as well as the generator.
* The [shared task registry](../../examples/interface-sets/shared_tasks.py) lines 10–12 and 45 covers nine families. The [shared probe screen](../../examples/shared-screens/machine-v1/common/probe.yaml) has multiple layout roots. [Universal Small](../../examples/interface-sets/universal-small/probe.yaml) and [Universal Large](../../examples/interface-sets/universal-large/probe.yaml) carry their own layouts. Editing one shared file misses both and regeneration would discard the edit.

## Interface inventory and entry points

Keep the existing paths below. The final action at each path is **Probe**. Use one task definition and the same eligibility rules for every family. The interface name describes navigation. The connected controller determines the operations.

| Family | Route to Probe | Layout today |
|---|---|---|
| cnc | CNC operating modes → Jog | Shared |
| laser | Laser workflow → Move | Shared |
| lathe | Lathe operating modes → Move | Shared |
| plotter | Plot workflow → Move | Shared |
| printer | Printer dashboard → Move | Shared |
| marlin | Info screen → Menu → Motion | Shared |
| prusa | Home → Control → Move axis | Shared |
| smoothie-glcd | Watch → Menu | Shared |
| universal | Machine dashboard → Move | Shared |
| universal-small | Machine dashboard → Move | Local |
| universal-large | Universal workspace → Motion | Local |

Preserve secondary paths from Stock, Prepare, Peripherals, readings and controls, and any shortcuts found by traversing the generated catalogue. Check the actual route after alias resolution and single-link bypass. Include hybrids and changes of machine without restarting the panel. Marlin and Prusa styling alone says nothing about the controller dialect.

Offer Z only with a qualified linear Z axis and the appropriate contact geometry. Offer each edge independently for a qualified linear X or Y. Require both axes and a validated transfer path for a corner. A fixed tool setter, bed sensor or vertical switch alone cannot establish side contact capability. A rotary axis cannot substitute for a missing linear axis. Require explicit verification of lathe radius versus diameter mode and any coordinate transforms before enabling affected operations. A laser must be confirmed inactive. Keep supported tasks available on any family meeting the same conditions.

## 1. Discover the probe from the connected machine

- [ ] Trace automatic configuration acquisition from connection through every host, including the embedded Bench profile. Reuse the machine service and its board-specific selection of `/sd/config.ini`, `/sd/config` or `/sd/config.txt`. Verify which file the running firmware actually uses. Never combine unrelated files or fall through from an explicit disable to an older enabled file. If a host currently depends on opening Settings, schedule retrieval automatically on connection.
- [ ] Use the [automatic tool changer mill configuration](../../../smoothie-bench/crates/bench_config/templates/mill_atc_300/config.ini) lines 48–50 as a positive fixture. It has `[zprobe]`, `enable = true` and `probe_pin = PB10`. Check the template against the effective mounted card in the simulator. Do not hard-code that pin or infer presence from the mill model, a tool slot, a switch reading or a saved preference.
- [ ] Check the supported Smoothieware generations against their actual module loaders. Record accepted section and flat keys, pin syntax, inversion, pull modifiers, defaults, comments, boolean spellings, duplicate precedence and disabled pins. Test the existing `probe.enable` alias against the corresponding firmware before trusting it. Preserve duplicate evidence before the parser flattens records. Treat unresolved conflicts, partial transfers and invalid assignments as unknown. Require a valid effective input, including a proven firmware default if applicable. Never borrow another module's pin.
- [ ] Keep one authoritative derived flag, `machine.interface_profile.probe`. Set it only for a complete, current, ready profile with a validated enabled probe. Carry the source, revision and reason for absence or uncertainty into general configuration diagnostics. Keep `machine.probe` for current electrical state. Configuration cannot prove physical attachment, a functioning wireless link or an open circuit.
- [ ] Invalidate on controller change, reset, reconnect, configuration replacement, reload or validation failure. Bind responses to machine identity, session, connection epoch and read generation. Reject late replies. Distinguish an edited file awaiting activation from confirmed running settings. Re-read automatically on these events and provide a general configuration refresh even when Probe is hidden. Bound retries and never refresh by sending motion.

| Evidence | Operator sees | Execution |
|---|---|---|
| Loading, stale, unreadable, malformed or ambiguous | No Probe entry. Configuration diagnostics explain why | Denied |
| Absent, disabled or disconnected pin designation | No Probe entry or probe-specific readings | Denied |
| Valid configuration, unsupported cycle or unknown geometry | Probe status and supported choices only | Unsupported operations denied |
| Valid configuration, triggered or stale input, busy machine or insufficient permission | Status and specific reason to wait or correct | Start blocked |
| Valid configuration, supported task, fresh observations and authority | Setup and review | Explicit Start required |

- [ ] Apply the same predicate to every navigation link, conditional root, probe-only reading, help shortcut, saved route, search result and direct shared-screen request. Guard navigation before rendering and recheck in the service. Missing fields on older hosts default to hidden. Remove empty sections, repair focus and Back history, and preserve non-probe diagnostics.
- [ ] If eligibility disappears during setup, discard the request and return to the nearest valid parent. During motion keep the general machine operation and Stop controls reachable, inhibit further steps and reconcile the outcome. Never let a hidden screen orphan an active operation.

## 2. Establish the controller contract before adding motion

- [ ] For each supported generation and transport, capture source references and simulated transcripts for configuration, input polarity, active tool, machine position, homing, units, distance mode, compensation, work system and offsets, successful contact, missed contact, alarm, stop and readback. Verify which position the contact report represents and its precision. Qualify serial and network paths separately. A generic acknowledgement, position after retract or old contact record cannot qualify a hit.
- [ ] Extend the existing typed machine operations in [native/machine/src](../../native/machine/src) through profile resolution, capabilities, request policy, command arbiter, protocol encoders, response parsing and delivery tracking. Add contracts and snapshot fields for supported routines, input freshness, phase, contact coordinates, proposed origin, write outcome and failure reason. Check all native, browser, desktop, editor and embedded consumers. Never expose a free-form command field to a screen.
- [ ] Keep machine sequencing in the shared C++ machine service and screen behavior in the shared C++ engine. Use YAML for task composition and bindings. Hosts supply transport, observation and authorization. Rebuild the WebAssembly module and packages through ni-build when affected. Verify the Bench embed loads those exact assets and advertises only proven operations.
- [ ] Treat the laptop's contact command `G38.2` and work-offset commands `G10 L20` or `G10 L2` as candidates to qualify per dialect. Verify mapping of work systems G54 through G59 to controller slots. Distinguish setting coordinates at the current position from writing an absolute offset. Do not issue a current-position zero after retract using the contact value unchanged. Test a nonzero existing offset and a nonactive target. Prefer a single verified multi-axis write. If unavailable, expose partial outcomes explicitly and never claim atomicity.

## 3. Operator workflow

1. **Probe** shows the machine, live input, active tool, work system and available tasks. Keep the existing work-system inspection and selection routes. Show the difference between selecting a system and changing its stored origin. For a tool changer, link to tool selection, identify the configured probe slot and require a verified completed exchange. Never assume tool 1 or treat command acceptance as proof of mounting. Support manual fitting with explicit operator confirmation where applicable.
2. **Setup** collects the target system, approach direction, maximum search travel, probing feed, retract and the geometry specific to the task. Use millimetres and millimetres per minute with explicit conversion if another display unit is supported. Separate plate thickness, ball radius, vertical contact correction and any tool-length correction. Validate finite values, signs, ranges and limits against the machine. Keep drafts per machine and tool. Editing or restoring a value never moves an axis.
3. **Review** shows the intended path, signed axes, travel bounds, tool, corrections, current origin and axes that may change. Provide a deliberate route to Jog for initial placement. On return refresh the start position and rebuild the path. Require a fresh Start after changes. No command on entry, focus, scroll, Back or repeated key events.
4. **Running** shows the current leg, input, position, captured contacts and operational Stop. Acknowledge a stop request separately from confirmed standstill. Do not confuse leaving a page with cancellation. Keep alarms visible. Use the existing system connection recovery behavior.
5. **Result** shows raw contacts, corrected faces and proposed work zero beside the existing values. Offer **Apply to G54** with the actual selected system in the label, or **Discard**. Support measurement without writing. After Apply, read the controller back and show measured versus stored values, unchanged axes and active system. Report whether persistence across reset is proven. Never automatically restore a lost offset.

Follow the [screen rules](../screen-design-rules.md). Use one continuous scrolling area with reachable actions, focus reveal, readable signed values and stable exits. Keep Stop available on the round display and short bar. Test touch, encoder, buttons, directional controls, keyboard and pointer. Show units and direction in accessible labels. Never assume a touch gesture is available.

## 4. Measurement and work-zero calculations

Use one verified Cartesian machine frame in millimetres. Normalize the contact report to the calibrated reference point first. Record which corrections the controller already applied. The following examples are synthetic tests for an unrotated frame with no other active offsets. Block unsupported transforms until verified.

| Task | Measurement | Expected result |
|---|---|---|
| Z touch plate | Descend to the plate on the stock. Subtract its thickness from the calibrated contact plane | Contact −37 mm with a 3 mm plate gives stock top −40 mm |
| X or Y edge | Let direction be +1 or −1 along the chosen axis. Face = ball centre at contact + direction × calibrated radius | X+ at 159 mm with radius 1 mm gives 160 mm. X− at 161 mm gives the same face |
| Automatic corner | Measure both selected faces in sequence. Retain the first result in memory until the second succeeds | X+ at 159 and Y+ at 99 with radius 1 gives X160 Y100. Preserve Z |
| Direct top with a ball | If the reported reference is the centre, subtract the vertical radius. If calibrated to the bottom tip, use that plane once | Centre −39 mm with radius 1 gives −40 mm. A reported bottom tip of −40 stays −40 |
| Work zero | Assign zero to the corrected face or plane in the chosen work system. Preserve every unselected axis and other system | Corner plus top gives G54 X160 Y100 Z−40 in the trial frame |

- [ ] Support X+, X−, Y+, Y− and the four external corner combinations. Show approach arrows in machine coordinates. Verify directions on a moving table independently of camera orientation.
- [ ] For a corner, start outside both faces at an approved contact height. Check the distance to each face, clearance, ball and holder envelope, available travel and step past the adjacent face. Preview each approach, withdrawal and transfer. After the first touch, retract until clear, verify release, return outside the corner and move to the second approach before probing. Derive transfers from the captured start and measured positions in the unchanged frame. Never cross the stock at contact depth. Reject a path that cannot be bounded.
- [ ] Offer a separate top measurement after the corner. Require a verified clear lift and an operator-reviewed position over the top. Do not infer the top from the side contacts. Allow a combined XYZ review if the frame, tool and stock remain unchanged. Preserve an explicitly applied XY result if a later independent Z attempt fails.
- [ ] Provide the same work-zero review for an individual edge, Z alone and a complete corner. Keep manual zero as a separate task. Reject stale results if the tool, job, work system, coordinate transform, stock setup or controller session changes.

## 5. Execution and recovery

Acquire exclusive command ownership before Start. Revalidate permission, idle job and motion state, valid homing, limits, confirmed inactive spindle or laser, tool identity, fresh open probe, validated path and frame. Reject conflicting jog, job start, tool change or offset edits. Keep Stop available. Where other clients can intervene, detect state changes and invalidate the operation.

Advance one confirmed leg at a time. Capture modal state, establish qualified units and distance mode, correlate contact with this leg, wait for motion completion, then perform only the reviewed withdrawal and verify release. Restore and verify prior modes when the controller permits it. Require a fresh observation before the next leg. Use per-leg deadlines derived from distance, speed and measured transport allowance. Never enqueue an entire macro behind an uncertain contact.

| Failure | Required behavior |
|---|---|
| Input already closed, unknown or stale | Block Start and identify the failed check |
| No contact, alarm, unexpected hit, stuck input or limit | Stop sequencing. No automatic unlock, blind retract, second leg or zero write. Show the last confirmed state and required inspection |
| Stop, transport loss, reset or timeout | Inhibit further commands, request supported stop where possible, mark uncertain motion explicitly and reconcile after reconnect. Never replay a move |
| First face succeeds, second fails | Discard the pending corner proposal. Verify the original offsets remain intact |
| Apply acknowledgement lost or readback differs | Read before considering another write. Show confirmed, partial or unknown values. Require renewed review and never silently roll back |
| Modes cannot be restored | Identify affected modes and block further dependent actions until reconciled |

The panel's operational Stop has only the controller's documented semantics. Do not describe it as an emergency stop. Physical machine qualification needs separate authorization.

## 6. Implementation order and acceptance

- [ ] **Baseline.** Inventory the 11 families, all incoming links and variants, current capabilities, controller sources and staged Bench version. Save a reproducible positive mill fixture and an otherwise identical probe-disabled control. Record the current information-only behavior.
- [ ] **Detection.** Exercise enabled, disabled, missing, commented, bad pin, inverted pin, duplicate, malformed, truncated and stale files. Test enabled → disabled → enabled, switch machines, delayed replies and reload during a task. Assert zero probe routes, focus targets and dispatched probe commands on negative cases, including direct entry. Check manual zero still works.
- [ ] **Vertical pilot.** Implement Z measurement through the real service, review, apply and readback on CNC. Test cancellation, missed contact and loss of acknowledgement before extending to edges. Compare native and WebAssembly state transitions and emitted requests.
- [ ] **Edges and corners.** Test both signs on both axes, all four corners, nonzero offsets, tool compensation, plate thickness, frame changes, incomplete transfers and failed second contact. Include a non-default work system and unchanged-axis assertions. Inject every failure above at each applicable phase. Verify no unrequested motion or write follows.
- [ ] **All families.** Generate into an isolated output root, compare with a clean baseline and preserve unrelated edits. Walk every entry and return on all 11 families with enabled and disabled fixtures. Check every generated layout selector, alias, direct link, translations, themes and physical focus path. Exercise a Z-only setup, an X/Z machine, a full mill and a hybrid. Record automated checks and actual interactive review separately.
- [ ] **Host integration.** Run native service and core qualification, renderer parity, generated contract and package checks through ni-build. Verify the browser, desktop, editor preview, supported ESP32-S3 panels and embedded Bench build. Use simulated controllers for panel testing. Keep machine-disabled builds disabled. Report unsupported host operations and unverified hardware separately.
- [ ] **Aluminium replay.** Use an isolated Machine View workshop with the automatic tool changer. From the embedded Smoothie Control panel alone, home, select and verify the wireless probe, position, find the corner, measure the top, apply and read back G54. No laptop motion, console offsets, direct backend commands or preloaded result. Compare against independently recorded stock geometry within a tolerance derived and fixed beforehand from controller resolution and simulator precision. Verify no collision, missed contact or hidden alarm on the successful run.
- [ ] **Displaced stock.** Repeat with the shifted blank. Deliberately miss the old corner in simulation and verify unchanged offsets. Recover through the panel, reposition and measure the actual blank. The historical shifted case measured X205.200 Y61.600 Z−40.000 mm. Confirm the new fixture geometry before using those values. Power-cycle the simulated controller and report the actual retained offsets.
- [ ] **Evidence.** Save a real process recording, request and response trace, configuration identity, before/after offsets and an interface-by-host results table. Include a probe-disabled recording and a failed second contact. Document supported firmware versions, limitations and operator recovery. Update the changelog with implementation.

Completion requires the four requested operations through Smoothie Control, automatic detection with no probe pages on unconfigured machines, verified results across applicable interfaces and a successful panel-only aluminium replay. Keep a missing controller capability or an untested host open in the results. Bore centring, mesh levelling and automatic tool-length calibration are separate tasks.
