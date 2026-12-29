# Input capabilities — screen design history

**Source:** [input-capabilities.yaml](input-capabilities.yaml) · ID `shared-input-capabilities` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `217b28920adff0010089618e4df02a45bd4369917d476924b9a1689aec87e93a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Tell the panel which input hardware it has (keyboard, touch, mouse, buttons and so on), overriding auto detection.

- Root kind: `container`.
- Component/node kinds in current source: `button` (140), `set_setting` (130), `text` (60), `container` (56), `back` (5), `navigate` (5).
- Current visible labels from authored roots (sample, not a render): `Panel · Input capabilities`, `Panel settings · Input capabilities`, `Keyboard layout`, `US`, `Keyboard layout · US`, `French`, `Keyboard layout · French`, `live.pi_keyboard.message ?? ""`, `Keyboard`, `Auto`, `Keyboard · Auto`, `On`, `Keyboard · On`, `Off`, `Keyboard · Off`, `Touchscreen`.
- Addressable binding references (sample): `concat("Keyboard layout · ", (live.pi_keyboard.layout ?? "us") == "fr" ? "French" : "US")`, `live.pi_keyboard.message ?? ""`, `live.pi_touch.message ?? ""`, `concat("Connected · ", live.pi_touch.device ?? "")`, `$item.label`.
- Current variant roots: 4 selector records, including: `{"priority": 20, "max_width": 319}`; `{"priority": 44, "shape": "round", "max_height": 479}`; `{"priority": 45, "shape": "round", "max_height": 359}`; `{"priority": 47, "shape": "rect", "min_width": 480, "max_height": 200}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Input capabilities] Input capabilities
- CNC: CNC operating modes > [Settings] Settings and information > [Special presses] Special presses > [Input capabilities] Input capabilities

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (14, not a reachability claim): [settings.md](../../../../demos/3d-printer/settings.md), [settings.md](../../../interface-sets/cnc/settings.md), [settings.md](../../../interface-sets/laser/settings.md), [settings.md](../../../interface-sets/lathe/settings.md), [settings.md](../../../interface-sets/marlin/settings.md), [settings.md](../../../interface-sets/plotter/settings.md), [settings.md](../../../interface-sets/printer/settings.md), [settings.md](../../../interface-sets/prusa/settings.md), [settings.md](../../../interface-sets/smoothie-glcd/settings.md), [settings.md](../../../interface-sets/universal-large/settings.md), [settings.md](../../../interface-sets/universal-small/settings.md), [settings.md](../../../interface-sets/universal/settings.md), [pi-recovery-setup.md](pi-recovery-setup.md), [settings.md](../../gestures-v1/settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+742/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+8/−2).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3680/−493).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: events: {activate: [{kind: navigate, target: shared/device-v1/responsive/input-capabilities.yaml, mode: push}]}
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/device-v1/responsive/input-capabilities.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 106533 examples/shared-screens/device-v1/responsive/input-capabilities.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: shared/device-v1/responsive/input-capabilities.yaml 141515 [(20, ['shared_title', 'input_list', 'shared_footer']), (44, ['shared_title', 'input_list', 'shared_footer']), (45, ['shared_title', 'input_list', 'shared_footer']), (47, ['shared_main', 'shared_footer'])]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 03:33 examples/shared-screens/device-v1/responsive/input-capabilities.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 519. The 800×480 view shows five status/control groups before a cue crosses the Rotary encoder row. On 360 round Mouse or trackpad wraps at the boundary; on 256×144 even the first Auto/On/Off row meets the cue. At 640×172 only the first group fits fully. Dimmed Auto currently indicates the stored choice; the text identifies effective detection. This distinction must survive any new selection styling. The screen concerns seven device policy settings, not machine Live inputs. The latter's restored cards and centered readings should remain untouched. Proposal 1: segmented_control · revise | input_keyboard / input_touch / input_pointer / input_buttons / input_encoder / input_joystick / input_gamepad | Retain the individual Auto/On/Off buttons and their per-setting enabled_when, focus-context and typed writes. Give the active policy a persistent named status and a distinct selected boundary separate from focus. Trial a controlled segmented_control only after proving equivalent per-item focus semantics, prevent unchanged writes, and retain Pi US/French per-option locks and saving guard. Do not invent last-input protection. | segmented_control emits change even for the selected item, its item enabled fields are decode-time constants, and generated buttons take only the item text as their accessible name. A guarded write does not preserve the current individual disabled controls or their smoothie-control:focus-context extensions. Proposal 2: stack · accept | input_keyboard_status / input_pointer_status / pi_keyboard_layout_status | Use measured small-gap column stacks for each status/control pair. On 800 and the bar try an aligned device/status column beside the three segments if the longest text fits. Keep a full-width group at 256 and round, shorten Mouse or trackpad only with an equivalent accessible name, and give wrapping status enough height. | Displays more complete groups and associates each forced-state decision with the right device rather than a row of identical controls. Proposal 3: scroll_area · accept | input_keyboard_status / input_gamepad_status | Place the ordered groups in one labeled vertical fill viewport with fixed exits. Keep a minimal header on 144p, avoid a cue over the choice text and reveal the entire focused group whenever it fits. Retain logical device identity and scroll through rerender and resize. | Allows the operator to find and reverse an offscreen policy without pages or losing the surrounding context. Proposal 4: alert · revise | pi_keyboard_layout_message | Keep the wrapping Pi message neutral until a documented error result exists. Use a nonclosable alert only for a verified failure with bounded message and overflow detail; preserve the original Pi gate. Report unsupported last-input safeguards as a host requirement, not a screen binding. | Only pi_keyboard.type == saving and a free message are evidenced. A failure enum and last-input blocker are not supplied. Checks/uncertainties: Test all seven raw inputs settings against effective capability flags, including Auto detected/not detected and forced on/off. Verify exactly the intended auto, available or unavailable write and no setting change through browsing. | Inspect Pi layout insertion, saving, success and rejection. Check the current choice remains nonactivating and device context is announced for each option. | Compare complete status/choice groups at 256×144, 360 round, 640×172 and 800×480. Reach Gamepad by swipe, wheel, arrows, encoder, joystick and two-button traversal; return and resize. | Check recovery access when changing the only effective input with a safe simulated fallback, all eleven hosts and the offline demo separately. | Actual last-input policy, Pi error type, layout visibility and component focus-context propagation are unavailable. Detection fixtures do not establish real hardware absence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S6 actual operator navigation
Read-only synthetic lathe, 144p; staged YAML SHA-256 217b28920adff0010089618e4df02a45bd4369917d476924b9a1689aec87e93a. R14-S6-F3: Inputs has a legible Keyboard · Auto · not detected state; lower rows require scrolling.. See docs/research/shift-notes.html#ref-R14-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S8 actual operator navigation
Synthetic read-only browser preview laser, small-panel; staged YAML SHA-256 217b28920adff0010089618e4df02a45bd4369917d476924b9a1689aec87e93a. R17-S8-F3: Input capabilities; each input has Auto, On, Off and status.; R17-S8-F4: Actual scroll reveals rotary encoder and nearby rows.; R17-S8-F5: Encoder status reads Forced on.; R17-S8-F6: Encoder status reads Forced off.; R17-S8-F7: Encoder status reads Auto · not detected.. See docs/research/shift-notes.html#ref-R17-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S12 actual operator navigation
Synthetic read-only browser preview laser, long-bar-portrait; staged YAML SHA-256 217b28920adff0010089618e4df02a45bd4369917d476924b9a1689aec87e93a. R17-S12-F3: Input capabilities rows and availability modes.; R17-S12-F4: Actual scroll exposes intended control without activating it.; R17-S12-F5: Gamepad status reads Forced on.; R17-S12-F6: Gamepad status reads Forced off.; R17-S12-F7: Gamepad status reads Auto · not detected.. See docs/research/shift-notes.html#ref-R17-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S20 actual operator navigation
Synthetic read-only browser preview cnc, esp-round; staged YAML SHA-256 217b28920adff0010089618e4df02a45bd4369917d476924b9a1689aec87e93a. R17-S20-F3: Inputs with keyboard and touch rows.; R17-S20-F4: First scroll reveals physical buttons and rotary encoder.; R17-S20-F5: Second scroll reveals joystick and gamepad.; R17-S20-F6: Joystick Forced on, other row unchanged.; R17-S20-F7: Joystick Forced off.; R17-S20-F8: Joystick Auto · not detected.. See docs/research/shift-notes.html#ref-R17-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R22 astra-518-2: compact local preferences
At 800, all seven groups visible without scroll. At 640, first candidate clipped status and was rejected; wider two-line reading clips less, though the bottom Gamepad controls still partly clip near the captured focus. Pi-specific Touchscreen group unchanged. Keyboard/Gamepad policy transitions and re-entry verified in isolated host state. No production edit, physical control, device detection or full locale/input qualification. Baseline 217b28920adff0010089618e4df02a45bd4369917d476924b9a1689aec87e93a; draft 07cf9a12a8b216c6153071e1945ec45821db2117a45b53b60a2f834baaffdde7. [Paired actual visuals and recordings](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r22-astra-518-2).
