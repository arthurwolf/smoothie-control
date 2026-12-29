# Special presses — screen design history

**Source:** [gesture-help.yaml](gesture-help.yaml) · ID `gesture_help` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `73b6318b59055f55cd87904a2b2a879fb6f75ff2e8f633ba905df84bd06f18c4` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the special presses (long press, double press) configured on the device and illustrates how each works.

- Root kind: `container`.
- Component/node kinds in current source: `text` (8), `circle` (6), `rounded_rect` (6), `container` (4), `rect` (4), `back` (2), `button` (2), `canvas` (2), `list` (2).
- Current visible labels from authored roots (sample, not a render): `Special presses`, `Configured special presses`, `No press selected.`, `Illustrative press demonstration; no action is executed`, `Back`.
- Addressable binding references (sample): `session.gesture_help_entries`.
- Current variant roots: 1 selector records, including: `{"shape": "round", "min_height": 160, "max_width": 240, "max_height": 240, "priority": 10}`.

Authored navigation examples:
- Opened by a special press (long, double or repeated press) configured on the device, not by a link on a screen.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-23 · `e12112ca` · Add configurable button gestures and configured entry list component (+61/−0).
- 2026-11-07 · `8230f207` · Examples and documentation: interface sets, shared screens, UI manual, research, plans (+14/−10).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+35/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+263/−81).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+13/−2).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: d=yaml.safe_load(open('examples/shared-screens/gestures-v1/gesture-help.yaml'))

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 532. Special presses and No special presses to show are the only body content in the supplied views. At 800×480 and 640×172 the text sits at the upper left; on 360 round it wraps into two lines and at 256×144 still fits above the exit shell. No preview is demonstrated. The source's window_size:2 list, selected preview caption and passive canvas form a configuration-referenced example, not a machine workflow. The canvas currently maps several different navigation operations to BACK and relies on timing expressions that need nonzero durations. Do not manufacture a default gesture or reenact an assigned macro. Proposal 1: heading · accept | gesture_help_title | Use a compact foreground heading, centered on round, h3 on micro and short roots. Retain Special presses even when mappings are absent. | Separates the utility name from the status without an added navigation bar. Proposal 2: empty_state · accept | gesture_help_caption | Replace only the zero-entry caption branch with a centered small empty_state titled 'No special presses to show'. Hide the list and canvas together; distinguish missing provider data from a confirmed empty configuration when that information exists. | Explains an empty view without implying that a particular key can be used. Proposal 3: kbd · revise | gesture_help_demo | Use a small outlined kbd only when the supported profile supplies a short, display-ready key name. Pair it with the explicit gesture type, actual action label and positive timing in wrapped text. For missing or long names use plain text. Guard all long_ms and gap_ms divisions/moduli inside their expressions, use static output for unavailable motion or invalid parameters, and keep the canvas noninteractive. | kbd accepts at most 12 characters, has no trigger and draws a monospace rectangle; the preview's button identifier may not be the actual installation label. It could also duplicate the key already drawn on the canvas. Proposal 4: panel · accept | gesture_help_entries | On 800×480 allocate a growing mappings panel beside a preview panel; use a stacked layout on round and short roots. Keep the dynamic list, expand its visible window only where measured, and require the selected mapping and preview to match. | Uses spare width to compare mappings with the illustrated example rather than increasing animation size alone. Proposal 5: scroll_area · accept | gesture_help_caption | Put overflowing passive preview/caption content in a labeled vertical reading viewport with focusable scrolling, separate from the mapping list's own viewport. On 144p prioritize the key, action and timing before the decorative canvas; reserve the existing footer. | Keeps complete instructions readable without paging or shrinking the key example. Checks/uncertainties: Use actual configured button profiles with no assignments, one, many, changed assignments and missing preview. Confirm selection updates the matching preview before showing its action or timing. | Test long, double and triple gestures, zero/missing timing, 650/300 defaults only where actually supplied, reduced motion and capabilities.motion false. Verify previous-screen, parent and history Back remain distinguishable in text. | At 800 compare list and preview panes; at 640 and 256 ensure a complete accessible mapping and caption precede decoration. Check the 360 chords. | Use touch, wheel, keyboard, buttons, rotary and joystick to read full captions and return. No example selection may issue the displayed gesture, macro or machine command. | The provider selecting gesture_help_preview, actual effective button labels, animation scheduling and populated viewport sizes are not supplied.

### Existing Markdown review (recorded at earlier revision) — gesture-help.md
Source: [gesture-help.md](../../../docs/research/screen-reviews/shared/gesture-help.md). Historic evidence; reconcile actual current revision before acting.

# Shared Special presses Historical initial browser replay of `shared/gestures-v1/gesture-help.yaml` through the CNC mount. The [capture matrix](../cnc/browser-capture-matrix-2.md) records the initial default-theme scenes at 256×144, 360×360 round and 1280×720. The compact first frame has the title and an indicator but no visible instructions or way back. Round and landscape show the press illustration, instruction and Back. The shared native/WebAssembly check covers compact Back reachability; capture the current compact browser state and a selected gesture. Additional themes, native rendering and physical input remain open. Browser replay confirms visible, working Back at 256×144, 360×360 round and 1280×720. Selecting a configured gesture and scrolling to the full illustration remain separate checks. See [utility footer evidence](../host/utility-footers.md). The round illustration used left-aligned body text inside narrow drawing rectangles. The preview description also lost its last line in a fixed 40 px text box. The shared source now centers caption-size drawing labels in wider boxes and lets the description take its measured height inside the scroll body. The textual list keeps the full name Previous. Linux-native direct entry rendered at 256×144, 172×640 and 800×480 with Material Dark. The native portrait image showed both default illustration labels fully contained (PNG `05cf86fe09cb1b402fbd89a8902b2caf62cbe1cb4814392561ab0fb834d53503`). The portal browser round view showed the full Contextual actions description before scrolling (PNG `5e8c2a60c7c475310284af9137f3f5493e968a45f525408352363006975f6b8a`). The latest authored source matched the remote return, and all five Special presses packs passed header and length checks within the 280-pack run (receipt `c0fd64bef83f419eb156a39693926c4d`). In the browser, open Printer demo → Setup → Open special-press help at the 256×144, 360×360 round and 1280×720 display presets. Wheel down over the middle of the scene. The compact and round layouts reveal the whole diagram while Back stays visible and returns to Home. The wide layout shows the entire diagram on entry. Both default labels fit inside the boxes in all three captures. These are browser results with the same bundle serving the revised shared YAML. The compact scrolled PNG is `5f84e748137916c5374aad21bdd2fe4e1b43858769172d0001d458689c98aa29` and the round scrolled PNG is `6f83907f3d55946778ffec69582af395e51844cd50cb9435de68f25c7b62aece`. Touch scrolling and physical-button scrolling remain open. Native 172×640 direct entry also rendered both illustration labels within their boxes in all four bundled themes: Light, Material Dark, Blueprint Dark and Cyberpunk Dark. This direct-entry fixture uses the default illustration and an empty configured-press list. Selecting the Enter / Select double-click row in the 360×360 browser preview changed the caption to Switch to previous screen and showed two dots. The screen stayed on Special presses until Back was pressed. With the list focused, the canvas next-focus hint crosses the BACK label (PNG `788c75e4ed8c93c6e108d59e7ee5ea631dd55a7f30abb8cc6174c424acc055da`). The shared input router treats canvases as focus targets, including this inert illustration. Preserve a physical-key path to the bottom of the scroll area while diagnosing the collision, and compare another canvas consumer before changing the shared engine. The rebuilt browser display at 360×360 selected Enter / Select double click with the keyboard and scrolled the illustration into view. The “BACK” label is clear of the old key cap. Explicit keyboard focus still reveals the canvas and draws the outline. Back returns to Home, and the adjacent Favorites and Context routes still open and close. The old pointer-selected and new keyboard-selected frames show the same diagram state with different list scroll positions. The old and new diagram PNGs are `788c75e4ed8c93c6e108d59e7ee5ea631dd55a7f30abb8cc6174c424acc055da` and `4ed8ba58cb647342e1d3a6afc43d3a906aaf0e0c8a4a6f800b9c571ec282817a`. The new focused PNG is `c21fc682e719a220264f847d55f12b2df00147ff4ae5d3d9e752e53de84826e9`. The round browser replay also verified list repaint behavior after a real pointer click on the second gesture. The same visible option keys remained in both builds. The old paint detached the elements, and the rebuilt paint kept the same option elements attached. The new selection state reached `aria-selected=true` and displayed the correct Back illustration in both builds. Before PNG `32e643f7b0424cf0ebe23d767743a8b48bec04a44020ffa6f52afa94ce2486d8`. After PNG `d0877d873fc652adbe5fc83a842af83e49d22155e985461dca5d29b80685747a`. Timing-dependent scroll can differ between captures. ### Historical supplementary compact mount 256×144 engine viewport at browser preview scale. The historical first viewport displays Special presses and a scroll cue. The explanatory content needs a scrolled or gesture-triggered case. Exact JPEG SHA-256 `8ce4bb7abdc38eb2787a1c9628bc91d36d2d7ebaaa489212d76956759bd41b74` for these mounts: marlin, smoothie-glcd. No control was activated. ### Historical round utility follow-up 360×360 engine viewport, retained browser preview. The initial instructions, Enter-to-Menu diagram and Back fit. Playback remains a separate check. Exact JPEG SHA-256 `96ed18e1f762598643ef66a7deb79235095055bcc128b230e9cbee695a2820cf` for marlin, universal-small. No control was activated. ### Historical Plotter round mou

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-26 — R26-S6 actual tiny printer utility story

Actual 144p help route passed semantic navigation and returned Home; long-press label and bottom controls visibly clipped. See docs/research/shift-notes-iris-20261224/r26/stories-local-s6/verification.json. One local synthetic read-only fixture; not physical qualification. No proposal implemented; reproduce and compare actual before/after at applicable sizes before deciding changes.


### 2026-12-28 — GH3-R5 fitted-coordinate candidate (isolated evidence)

| Evidence field | Value |
|---|---|
| Stable item | GH3-R5; fitted-coordinate geometry variant |
| Scope | Passive synthetic gesture-help diagram; rectangular 1100×560 and 1920×720; MACRO / TOOLS / SAVED |
| Status | Actual browser pass, scoped geometry only; candidate not applied |
| Exact source changes | [before/after YAML diff](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/source/candidate.diff): right rectangle x156→148, width80→88; reserved bar x162→158; text center x196→192 |
| Layout evidence | Both before and after: minimum 18.171875 px clearance across all six pairs; greater horizontal clearance after; no new proof of a clipped before |
| Limitations | No active animation (BindingClock absent); no native/device qualification; no operator approval; no production change |
| Remote terminal | Job `807fa8bbf7de45afae83dd54c206c73f`, exit 0; 13 returned outputs, cleanup verified |
| Independent archive readback | [Exact receipt](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/receipt.json) · [integration metadata](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/INTEGRATION.json) · [verified evidence](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/VERIFIED-EVIDENCE.json) · [hash manifest](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/EVIDENCE.sha256) |
| Previous evidence | [Distinct role-only preflight](../../../docs/research/gh3-r5-role-only-preflight-20261227/evidence.json); retained, browser not run for that variant |
| Full acceptance | Not established; separate active-motion and native/other-size scope; existing clipped tiny-printer story unresolved |
| Paired review | [GH3-R5 static preview](../../../docs/research/gh3-r5-fitted-coordinate-review-20261228.html) |

| Reference | Geometry | Preview | Before | After | Changed pixels |
|---|---|---|---|---|---|
| GH3-R5-1 | 1920x720 | MACRO | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1920x720-macro-before.png) | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1920x720-macro-after.png) | 1647/1382400 (0.119141%) |
| GH3-R5-2 | 1920x720 | TOOLS | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1920x720-tools-before.png) | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1920x720-tools-after.png) | 1442/1382400 (0.104311%) |
| GH3-R5-3 | 1920x720 | SAVED | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1920x720-saved-before.png) | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1920x720-saved-after.png) | 1471/1382400 (0.106409%) |
| GH3-R5-4 | 1100x560 | MACRO | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1100x560-macro-before.png) | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1100x560-macro-after.png) | 1647/616000 (0.267370%) |
| GH3-R5-5 | 1100x560 | TOOLS | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1100x560-tools-before.png) | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1100x560-tools-after.png) | 1442/616000 (0.234091%) |
| GH3-R5-6 | 1100x560 | SAVED | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1100x560-saved-before.png) | [PNG](../../../docs/research/gh3-r5-fitted-coordinate-actual-20261228/fit-evidence/1100x560-saved-after.png) | 1471/616000 (0.238799%) |

### 2026-12-28 — GH3-R5 review-page QA (separate from diagram evidence)

| Evidence field | Value |
|---|---|
| Source status | R5 source PASS; 15/15 sealed members; 1 direct-entry regression PASS |
| Actual runtime status | HOLD; 09:22:27 Paris I/O PSI 12.41; runtime fingerprint and namespace not launched |
| Review-page desktop/mobile screenshots | Not run; no screenshot or interactive-layout qualification |
| Remaining prerequisites | Exact owner runtime body pins; actual private network boundary and unweakened Chromium sandbox; independent resource admission |
| Screen YAML / production | Unchanged; no new operator, device, animation or physical verification |
| Source seal | [Exact record](../../../docs/research/gh3-r5-static-qa-20261228/QA-LOCAL-R5-SOURCE.sha256) · `e11722357f62cc1dd1624f9df6db7d7caa992bef90bdf271b76dfb31d04c90d5` |
| Source test | [Exact record](../../../docs/research/gh3-r5-static-qa-20261228/QA-LOCAL-R5-TEST.log) · `b9684cbd20dab26276032b0624a2963f2b6d9ff9ee94f389fe59027e5eb1a7a9` |
| Runtime metadata | [Exact record](../../../docs/research/gh3-r5-static-qa-20261228/QA-LOCAL-R5-RUNTIME-INPUT-INVENTORY-20261228.json) · `6012bf257219e5d404fcb1dd8d6a3772f83ee9094aecc043889ce15470596a4f` |
