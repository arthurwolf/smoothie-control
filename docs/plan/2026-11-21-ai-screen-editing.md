# AI Screen Editing Implementation Plan

> **For agentic workers** — Use Superpowers executing-plans for direct execution or subagent-driven-development when authorized. Execute and verify the checked steps in dependency order.

**Goal** — Let a user open any screen’s context menu, describe a change, review it in the actual screen engine, and explicitly save it for all parameter values or the current argument tuple.

**Architecture** — The shared C++ runtime owns the edit session, validation policy, and preview isolation. Browser and ESP32-S3 hosts supply storage, text input, and asynchronous network effects. Smoothieware-managed services own prompt assembly and provider access.

**Stack** — C++, the shared WebAssembly engine, TypeScript/Bun browser adapters, ESP32-S3 firmware, restricted YAML and generated component contracts.

**Spec** — The product and behavior contract is in this document. Integration prerequisites are the [screen context menu plan](2026-11-21-screen-context-menu.md), its [specification](../superpowers/specs/2026-11-21-screen-context-menu.md), and the [compiled screen and source edit plan](2026-11-20-compiled-screens-plain-folders.md), especially sections 3.8 and 3.11.

## Product behavior

- Add **Edit screen with AI…** after **Machine status**, before any authored shortcut. A trusted menu action opens the same editor from right-click, touch hold, or the assigned physical gesture. Read-only, built-in, non-YAML, or storage-unavailable targets explain why editing is unavailable. Shared writable sources also require a clear owner and known impact before they can be edited.
- Capture the originating instance and its interface, source identity, revision, typed parameters, focus, scroll and pending edits. Keep the origin suspended. For an unparameterized screen proceed to the prompt. For a parameterized screen offer **All versions** and **This version only**, with human-readable values such as **Z axis only**. Default to the current version when both choices are available. Keep the selected scope visible.
- Prompt with **What would you like to change?** Support multiline entry, Unicode, paste where available, an on-screen keyboard on touch panels, and readable editing on small round displays. Keep drafts in memory across Back, failed requests and retry. Use **Generate preview** to submit. Use an initial budget of 32 KiB UTF-8 for the instruction, show the limit near exhaustion, and reject oversize input without truncation. Screen source and compiler limits remain independent.
- Show submission progress and **Cancel generation**. Keep the prompt and last validated candidate on timeout, offline, overload or invalid output. Route errors to editable instructions or a retry, with technical diagnostics available on demand.
- Use an **Original / Preview** switch and a trusted review surface. On sufficiently large displays the review controls can sit next to the preview. On small displays use a separate review sheet reachable from the preview and by physical focus. Keep generated content from drawing across review controls. Browser review also exposes a source diff. Preview uses the current panel, theme and parameter tuple, with a local read-only telemetry snapshot. Where there are multiple versions, allow inspection of representative valid parameter values without changing the save scope.
- **Apply changes** is the sole save action. **Refine** uses the current candidate as input for a new instruction. **Try again** resubmits the last instruction against the same input, even when that input was a refined candidate. **Discard** closes the session and restores the origin. An invalid retry leaves the previous valid candidate available. For an unchanged candidate, disable Apply and explain that there are no changes.
- After a successful save, reload the committed source at the original screen and parameter tuple. Use the established pending-edit policy before activation and preserve compatible local state. Offer **Undo screen edit** as a scoped, revision-checked operation. Discard and preview never create an undo entry.

## Global constraints and implementation decisions

- The shared C++ engine performs interpretation, layout and rendering on every host. Generated content is data. The generator has no tools, filesystem access or machine access.
- The first editable policy permits presentation and allowlisted read-only bindings. Existing commands, writes, setting targets, navigation, plugin permissions and behavior-bearing hooks must retain their effective semantics. Reject changes whose effect cannot be established. A separate feature can explicitly broaden the policy.
- Browser and firmware use the same state transitions, parameter identity and admission policy. Only host adapters handle credentials, network transport, storage mechanics and platform text input.
- A provider response, preview, failed validation, cancellation or network error cannot write live source or durable compiled caches. Apply and Undo have explicit storage boundaries.
- Parameter support is a dependency with an acceptance contract below. Integrate the project's parameter feature as delivered. Keep current-version scope unavailable until exact tuple resolution works end to end.
- ESP32-S3 is the firmware target. All compilation and tests run through the documented ni-build routes. Follow the repo guides for build, test, scratch, progress monitoring, Git and hardware custody. Live provider access and any rollout, flash or installation require applicable authorization.
- The proposed service protocol and limits below are implementation decisions. Verify the existing Smoothieware API ownership, contract and operational route before publishing them. Preserve backward compatibility with any existing clients.

## File map

| Area | Existing entry points and planned ownership |
| --- | --- |
| Shared contracts | Add `contracts/types/screen-ai-edit.yaml` and corresponding generated schema and bindings using the existing generator. Own scope, origin reference, effects, results and user-visible error categories. |
| Runtime and menu | Extend `native/core/src/runtime.cpp`, the screen-wide context action and `examples/shared-screens/gestures-v1/`. Add `native/core/src/screen_ai_edit.hpp` and `.cpp` for session transitions and target identity. |
| Admission and preview | Extend the compiler path in `native/core/src/screen_compiler.cpp` and add `native/core/src/screen_edit_policy.cpp`. Integrate isolated preview construction and native/Wasm operations. Extend `native/core/qualification/runtime_cases.cpp` and `screen_compiler_cases.cpp`. |
| Browser | Compose adapters in `packages/browser-platform/src/composition/create_browser_application.ts`. Extend `packages/browser-platform/src/content/screen_edit_service.ts` and `content_files.ts` for conditional saves, variant resolution and undo. Add a generation adapter alongside existing browser platform network adapters. |
| Firmware | Compose adapters in `firmware/main/composition.cpp`. Extend `firmware/components/sc_platform/storage/screen_edit.cpp` and the content resolution path. Use existing ESP32 networking and cancellation conventions under `firmware/components/sc_platform/transport/`. |
| Authoring bundle and service | Define shared wire schemas in `contracts/schema/`. Generate a versioned reference bundle from `contracts/components/` and the examples, with authoring guidance from `docs/ui-manual/pages/authoring-components.md`. Implement the primary and fallback adapters in the repositories that actually own those deployments. |
| Documentation | Update the gesture and screen-authoring documentation, add a user guide for scope and preview, and add an Unreleased changelog entry or fragment. |

## Review focus

- A valid response arriving after cancel, navigation, interface switch or a newer attempt never opens or overwrites another preview.
- An edit to an existing command's guard, bound argument or reachable component must fail admission even when the action name is unchanged.
- Z-only apply, reload and undo leave X and Y untouched. A base edit cannot silently revive or overwrite a stale Z override.
- Save detects changes from another browser tab or device-side file edit. A fault during publication leaves a complete old or complete new source and recoverable undo metadata.
- A primary service outage can reach fallback independently. A user who declines fallback sees a recoverable error and their draft stays available.

## Task 1 — Wire the context menu and edit session

**Consumes** — The screen context menu's captured origin and current content authorization. **Produces** — A shared edit session and typed generation, cancel, validation and commit effects.

- [ ] Confirm the planned menu is available through all three input paths. Integrate after its origin and stale-load guards are in place. Use a fixed menu row with a runtime-owned action, independent of authored rows.
- [ ] Add native cases for menu order, read-only explanation, nonparameterized prompt, cancel/return preserving focus and drafts, active modal, duplicate open, and stale responses after origin retirement. Run the native qualification checks and observe the new cases fail before adding behavior.
- [ ] Represent target identity as interface, normalized source path, origin instance, and source version. Carry immutable typed parameter values and scope separately. Use a session identifier and a per-attempt sequence on each asynchronous effect and reply.
- [ ] Implement transitions for scope, prompt, generating, validating, review, committing and error recovery. During commit suppress duplicate requests. On session teardown cancel in-flight work and drop responses that fail identity and phase checks.
- [ ] Implement multiline text input and retain drafts through transitions. Use native host text input in browser. For firmware use an editable text buffer with UTF-8-safe cursor, insertion, deletion, line breaks, scrolling, symbols, case, and focus for touch and physical controls. The existing 16-character keyboard component cannot hold the prompt.
- [ ] Check that blank input never submits, exact-limit input submits once, oversized pasted input remains editable, and interrupted requests return to the correct draft. Run native and Wasm parity plus browser menu tests.

## Task 2 — Enforce parameter scope at the source boundary

**Consumes** — Typed parameter definitions and resolved argument tuples from normal screen navigation. **Produces** — Deterministic effective source resolution and explicit save targets.

- [ ] Identify the authoritative parameter contract, validation/default rules, and the normal runtime load entry point. Verify resolved values are available at menu open and during reload. If parameter work is still underway, finish the ordinary-screen path and leave this task incomplete.
- [ ] Specify and test canonical tuple encoding with ordered names, explicit types, defaults, and unambiguous text escaping. Use a digest as the storage key and verify the full tuple on read. Test reordered arguments, missing/default equivalence, different types and general path injection attempts.
- [ ] Store current-version overrides by interface, normalized base path and canonical tuple. Record base source revision, parameter schema identity and complete candidate source in each override. Apply all-versions edits to the base source. Show the affected overrides before Apply.
- [ ] Resolve matching overrides before compilation in normal navigation, preload and reload. Require matching base revision and schema. On mismatch render the base for that tuple, mark the local override stale, and offer explicit regeneration or reviewed rebase. Preserve stale override bytes for recovery.
- [ ] Include scope and effective source identity in cache keys. Validate an all-versions edit against the parameter schema and affected screens. Exercise every tuple for small finite domains and declared representative/boundary cases for larger ones. Reject transformations that rely on observed values where their validity for the declared domain cannot be shown.
- [ ] Run tests for Z-only apply and cold reload, base edit with a Z override, stale override, undo, independent X/Y renders, and argument schema changes. Confirm no text label or model response can select the write target.

## Task 3 — Build admission and isolated preview

**Consumes** — Original and candidate YAML, scope, dependencies and viewport. **Produces** — A validated preview and revision-bound candidate, or structured diagnostics.

- [ ] Add failing cases for malformed and oversized YAML, unknown components, forbidden references, read-only telemetry binds, changed command guards/arguments, modified lifecycle hooks, unsafe nested templates, and broken navigation.
- [ ] Decode with the existing restricted reader and project limits. Check source and screen identity. Resolve dependencies within the existing content rules. Apply policy to effective expanded content, including relevant bindings, conditions, navigation targets and hooks. Preserve effectful nodes' identity, semantics and reachable activation context or reject the edit.
- [ ] Compile through the shared compiler using an overlay source reader. Intercept only the candidate path, read dependencies from the captured interface, and capture the resulting dependency revisions. Validate links explicitly because the compiler records navigation targets without opening them.
- [ ] Render Original and Preview in isolated runtime state. Deny machine sends, writes, plugin execution, refresh effects, external navigation and other side-effect dispatch in that runtime. Seed read-only display values locally. Use the actual viewport and normal host measurement. Enforce memory limits with original and candidate both available.
- [ ] Verify that discard, failure and cancellation leave live files, caches and the origin unchanged. Test the side-effect dispatcher with a valid machine-control screen containing lifecycle actions and prove zero external effects even while interacting with preview.

## Task 4 — Implement generation and service fallback

**Consumes** — A typed user request from the active session. **Produces** — Candidate YAML or a typed generation failure. Start against a deterministic fixture service so generation and validation can be tested without traffic.

- [ ] Define a versioned request with request ID, authoring version, original scope and typed parameters, viewport, bounded authoring context, input YAML and instruction. Return the request ID and one replacement YAML document, or a structured error with a stable code and optional retry delay. Include no writable destination in the response contract.
- [ ] Generate and version the reference bundle with supported screen syntax, props, slots, events, themes, bindings and examples for common edits. Retrieve a bounded subset per request, including exact definitions referenced by the source. Keep compatibility with deployed registry versions. Test bundle and registry drift.
- [ ] Assemble XML with an escaping serializer and explicit sections for rules, authoring reference, examples, scope, existing screen and the user instruction. Treat source and user text as data. Request unchanged identifiers and minimal unrelated churn. Reject empty, truncated, malformed, oversized or error-bearing successful responses. Compiler diagnostics may be sent as context in a user-initiated retry. Candidate admission remains local.
- [ ] Verify the Smoothieware service contract. Use the primary API first and an independently reachable Smoothieware-managed fallback route for eligible timeout, unavailable or capacity failures. Use Kilo Auto Free (`kilo-auto/free`) through the approved paid-proxy path. Keep credentials server-side. Use an initial 30-second deadline per attempt, one fallback per submission, and a 60-second overall ceiling. Honor a bounded server retry delay without exceeding the ceiling. Do not switch providers on authentication, bad input, a policy refusal or a valid response rejected by local admission.
- [ ] Show what content leaves the device and where before first submission. Provide a fallback preference and check it at dispatch. Send only source safe to share and authoring metadata required to edit it. Exclude secrets, private source, user identity and raw telemetry. Keep prompt and source bodies out of routine service logs. Apply authentication or abuse controls, request limits, cancellation, and TLS on both routes. Surface a recoverable error if a permitted provider route is unavailable.
- [ ] Test success, 429/capacity, 503, network outage, timeout, disabled fallback, HTTP success carrying a provider error, cancellation during fallback, duplicate request IDs and late responses. Use a separately authorized canary with public fixtures to qualify the actual service routes and document outcomes.

## Task 5 — Publish, reload and undo

**Consumes** — A locally admitted candidate with captured source and dependency revisions and an explicit Apply action. **Produces** — A durable committed revision and a revision-checked undo record.

- [ ] Write storage tests for stale source/override/dependencies, simultaneous Apply, failed backup, storage removed or full, failure between publication steps, restart recovery and undo conflict. A rejected Apply keeps the last valid preview.
- [ ] Extend existing edit services with conditional replacement. Browser uses one persistent transaction for comparison, source or override, and undo metadata. Firmware uses the content writer's serialization and atomic replacement, with durable recovery metadata for multi-file steps. Test recovery at every durable boundary. The existing firmware write-then-compile path cannot be used for candidate inspection.
- [ ] Verify revisions and authorization under the publication boundary. Compile before that boundary, then recheck dependencies before writing. Use write provenance for AI edits. Store prior bytes or the prior absence of an override and the exact committed revision. Reject Undo if another edit has since changed that target.
- [ ] Invalidate derived packs and decoded definitions for affected sources and tuples. Reload from persistent storage through normal navigation. Preserve compatible drafts and use existing pending-edit handling for incompatible state. Preview success never implies save or activation success.
- [ ] Run browser persistent reload and firmware host storage tests, including external changes and a simulated interruption. Verify explicit readback of both Apply and Undo for base and scoped edits.

## Task 6 — Qualify the complete workflow and document it

- [ ] Run the native qualification launcher documented in `native/core/qualification/README.md` with a marked output directory and `--check-native --check-types`. Rebuild generated WebAssembly and contracts as required. Run the existing browser gesture qualification through `web/scripts/gesture-settings-remote.sh` and extend its coverage to the AI action. Verify original item gestures and preferences still work.
- [ ] Exercise desktop and 390 px browser layouts on round and rectangular presets. Test right-click, touch hold, physical focus offscreen, multiline paste and editing, cyclic refinement, retry failure, Original / Preview, source diff, discard, Apply and Undo. Confirm review controls remain reachable with a full-screen candidate.
- [ ] Build the supported ESP32-S3 target with `firmware/tools/remote_validate.py` through ni-build. Use the emulator for menu, editor, preview and failure flows. On authorized, reserved hardware verify real touch and available physical controls, text entry, network cancellation, bounded memory, and persisted readback after reboot. Record emulator and physical results separately.
- [ ] Run the acceptance scenario on a maximum-speed screen parameterized by axis. Ask to display the current axis position in the top-right area. For Z-only scope, verify the appropriate read-only value and units in preview, verify zero machine effects, apply, reload, confirm the change is limited to Z, then undo. Repeat with all-versions scope and exercise the stale-override behavior.
- [ ] Document edit eligibility, service data handling, offline behavior, scope, undo and troubleshooting. Record the service readiness and authorization status, exact verified hosts and unverified checks. Update the changelog. Follow the active checkout's Git authorization for any commits or push.

The feature is complete when the normal context-menu entry reaches a durable, reversible edit on browser and ESP32-S3, both parameter scopes are enforced by the content resolver, provider fallback is verified, and preview has no effect on live content or machine state.
