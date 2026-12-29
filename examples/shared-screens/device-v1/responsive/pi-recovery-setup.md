# Device setup — screen design history

**Source:** [pi-recovery-setup.yaml](pi-recovery-setup.yaml) · ID `pi_recovery_setup` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `035b757b152af881142227f994af7623d94a38ad612438bbdf05d596c3b91b60` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Current authored title is “Device setup”. No authored purpose comment was found; interpret the current root and linked routes below, not the historical filename alone.

- Root kind: `container`.
- Component/node kinds in current source: `button` (9), `navigate` (8), `container` (2), `text` (2), `set_setting` (1).
- Current visible labels from authored roots (sample, not a render): `Device setup`, `Controller connection`, `Wi-Fi`, `Ethernet`, `Pi hostname`, `Inputs and keyboard`, `Display`, `Data storage`, `Raspberry Pi login`, `Return`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Outgoing authored navigation targets (sample): `shared/device-v1/responsive/controller-profile.yaml`, `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/ethernet.yaml`, `shared/device-v1/responsive/pi-hostname.yaml`, `shared/device-v1/responsive/input-capabilities.yaml`, `shared/device-v1/responsive/display-settings.yaml`, `shared/device-v1/responsive/pi-data-storage.yaml`, `shared/device-v1/responsive/raspberry-login.yaml`.

## Dated implementation history

No matching commit for this exact current pathname in reachable Git history; do not infer when the screen was first designed. New or renamed paths require historical reconciliation.

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 523. Device setup is the recovery utility, not an ordinary settings page. At 800×480 all six links and Return fit. The 360 circle spends much of its narrow body on the two-line heading and four-line notice, exposing only Controller connection fully. At 256×144 the warning is cut at the viewport edge and no setup action is initially visible; 640×172 is similarly dominated by heading, warning and Return. The six repair links must remain available without a controller. Return is a host recovery operation, not a history Back or a machine command. Proposal 1: heading · accept | pi_recovery_setup_title | Use Device setup as a centered h3 on round and short roots, h2 on the large rectangle; remove redundant top padding before the notice. | Preserves the task name while making a complete first action more likely than the current large title. Proposal 2: banner · revise | pi_recovery_setup_notice | Use a short nonclosable tonal warning banner with a11y.label and text such as Machine state may be unknown. Preserve any required immediate return consequence concisely. Use wrapping primitive text if the banner cannot fit; never claim a current connection or add a controller-required marker. | The suggested warning risks introducing procedural copy, and banner has a three-line ellipsis limit. The 360 narrow column may not display the full message. Proposal 3: panel · accept | pi_setup_exit | Reserve the existing Return button outside the menu; use a right-hand column on 640×172 and trial it on 256×144. Give the remaining plain panel small padding and grow 1. Keep the existing exit setting action unchanged. | Recovers vertical room for setup rather than enlarging an already dominant exit. Proposal 4: stack · accept | pi_setup_controller | At 800×480 try three equal growing rows of two buttons in existing order, each peer grow 1, basis 0, with visible gaps. Preserve the six IDs and push targets. Use one column on narrow panels. | Improves grouping and target height without sacrificing the explicit labels. Proposal 5: scroll_area · revise | pi_setup_wifi | Keep one labeled vertical fill area for the six links with fade:false where the engine cue is sufficient. Reserve the complete Return action first, trial a narrow right Return column on the bar, and ensure the first link is fully usable. Keep short lists top-aligned and allow genuine overflow. | scroll_area.fade is a permanent 20 px bottom gradient, not an overflow-aware cue. On very short bodies it can obscure the first actionable row. Checks/uncertainties: Compare all six exact shared push targets, their order and permissions. Returning from controller-profile, Wi-Fi, Ethernet, inputs, display and login should restore the invoking link without leaving recovery. | Check 256×144, 640×172, both 360 chords and 800×480 with large text and translations. Compare three paired rows against the existing six rows before changing the successful large layout. | Exercise swipe, wheel, encoder, joystick, keyboard and two-button traversal to login and back. Verify Return produces precisely one pi_recovery.exit=true only on deliberate activation. | Check controller loss and restoration while setup is open; underlying ordinary actions stay blocked and context-sensitive commands are not replayed. | The unsupported-host previews of destination pages do not establish that the actual Pi recovery stack, entry permissions and resume behavior work.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
