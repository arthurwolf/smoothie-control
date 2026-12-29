# Choosing controls on Smoothie Control panels

## What the operator is changing

A fan preset sends a request. A number in the output editor is a draft. The reported fan speed comes back from the controller. These can all say 50% at once and still be three different things. Give the draft a range control, keep the exact value and Apply action, and leave the report read-only. Never send a machine request just because a thumb crossed a tick.

## Existing machine interfaces

I searched the title, labels and features of every screen in the [local panel corpus](panel-research/data/), counting a screen once per whole English word (including plural forms for slider, override and preset). The current 83 graphs contain 2,107 records. The older synthesis counts 2,102. This is a count of mentions in partial documentation. An absent term tells us little about the actual machine.

| Term | Screens | Interfaces |
| --- | ---: | ---: |
| Slider | 12 | 7 |
| Override | 32 | 23 |
| Preset | 18 | 16 |
| Progress | 34 | 25 |
| Keypad or numpad | 18 | 10 |
| Jog | 100 | 41 |

[OpenPnP](panel-research/data/pnp-openpnp-desktop.json) pairs speed and distance adjustments with separate movement controls. [Hypertherm](panel-research/data/plasma-hypertherm-edge-connect-phoenix.json) keeps Start and Stop distinct from speed. The [LulzBot display](panel-research/data/fdm-lulzbot-taz5-glcd-2016.json) combines progress feedback with knob adjustment. Each is a reason to separate a quantity from the action that uses it.

[OctoPrint’s custom control example](https://docs.octoprint.org/en/master/features/custom_controls.html) gives the fan a range input and a separate Off command. [KlipperScreen](https://klipperscreen.readthedocs.io/en/latest/Panels/) separates Fan, Fine Tune and Job Status. [LinuxCNC AXIS](https://linuxcnc.org/docs/stable/html/gui/axis.html) makes the maximum feed override configurable. Keep Smoothie’s own limits, device mapping and rounding. For example, the operator edits a fan percentage and only the outgoing request converts it to a value from 0 to 255.

## Mobile design translated to a machine panel

| Evidence | Decision for this review |
| --- | --- |
| [Android sliders](https://developer.android.com/develop/ui/compose/components/slider) distinguish continuous ranges from snapped values. [W3C dragging guidance](https://www.w3.org/WAI/WCAG22/Understanding/dragging-movements.html) gives track taps as an alternative. | Match the editor’s increment. Keep a direct path to a precise number when range resolution exceeds track resolution. Test tap and physical adjustment. |
| [Android switches](https://developer.android.com/develop/ui/compose/components/switch) have two states. [Segmented controls](https://developer.android.com/develop/ui/compose/components/segmented-button) express a selection. | Use switches for persistent binary preferences. Leave requests with unknown or unconfirmed outcomes as actions. A set of preset commands has no selected state. |
| [Android progress](https://developer.android.com/develop/ui/compose/components/progress) distinguishes known completion from activity of unknown length. | Only show a filled bar for a real fraction. Keep the percentage readable. An idle job, a missing sample and zero progress are different. |
| [Android target sizes](https://developer.android.com/develop/ui/compose/accessibility/api-defaults) use 48 density-independent units. [Window classes](https://developer.android.com/develop/ui/compose/layouts/adaptive/use-window-size-classes) consider height separately. [Wear OS](https://developer.android.com/design/ui/wear/guides/foundations/getting-started) calls out the reduced space on a circle. | Do not equate Android units with LCD pixels. Check actual hit bounds. Keep controls near the widest chord. Check short landscapes separately from narrow portraits, with return actions visible. |
| [UK Health and Safety Executive control room guidance](https://www.hse.gov.uk/comah/sragtech/techmeascontrol.htm) calls for clear alarm causes and responses and redundant coding when using colour. | Preserve explicit text for blocked actions, units and request outcomes. A coloured fill alone cannot tell an operator whether a command succeeded. |

## Baseline

The repository scan found 1,049 YAML documents with a screen root. Of these, 982 are active product, demo, example or firmware sources (455 aliases), with 2,837 variants in addition to default roots. Eight manual examples get separate checks. The remaining 59 are 51 historical research/review exhibits, four unsupported C6 examples and four test fixtures. Package metadata, translations, themes and component schemas do not have a screen root.

The main review expands declared parameter values and the 20 display presets, respects both size-specific Universal families, and shares matching destinations only for identical arguments, theme and preset. This gives 20,806 cases. Another 420 cover standalone examples, system screens and manual examples. The browser uses the shared engine, a synthetic connected idle machine, and no hardware commands. A layout check can establish geometry, not delivery, reach with gloves or behavior on every possible machine profile.

## Measurements that affect the design

Research ran from 18:19 to 18:50 Paris time on 2026-12-19, with the full baseline rendering continuing afterward. In a separate 112-case check I supplied a synthetic running job at 64%. A zero timestamp correctly yielded “Waiting for job status”. Repeating with a nonzero timestamp revealed the job readings. On Printer → Job the percentage had 41 px of width at 172 × 640, 61 px on the 360 px circle and 241 px at 800 × 480. Keep the number separate from the bar. Reserve its space only for a valid measurement.

At 800 × 480 the Printer override input measured 384 × 169 px. At 256 × 144 it measured 119 × 45 px. A 120 px minimum slider belongs across the group, outside that field. Keep the exact entry and ±5% actions. Do not trade away Apply for a range control. The demo fan input was partially clipped on entry at 256 × 144. Fold its unit into the adjustment. For brightness, a range of 5–100 in steps of five fits 19 intervals. Avoid repeated writes to settings storage during a drag.

The two standalone component examples that referenced unavailable local icons rendered when the browser supplied the matching shared icons. Verify the actual paths after repairing them. Preserve the existing one-tap commands on the cooling fan page. In the 800 × 480 pilot, the five presets already had 48 px of height each.

Reviewed the repository’s [screen rules](../screen-design-rules.md) and [input guidance](small-screen-ui-guidance.md) alongside these measurements. Keep continuous scrolling for overflow and verify actual bounds after applying the package theme. Check unseen, invalid and stale readings separately from a real zero.

## What changed and what was checked

The [file inventory](panel-controls.csv) lists the 982 active screen sources and eight manual examples. For a changed file the decision column lists the relevant controls present after the review, including existing switches. Follow an alias to its destination for the actual change. The 127 edited files include 121 generated pages and six directly authored ones. The comparison also found missing local icons in the component lab. Nine matching assets now sit in its own icons directory.

- Added draft ranges for overrides, fan and spindle where there was room. Kept the exact editors, increment buttons, command gates and explicit submission. Short setpoint layouts keep their original numerical controls because another row displaced Apply. Coordinates, offsets, temperature and gesture timing still use precise entry.
- Added a progress indicator alongside a valid percentage. The bar uses space from tile padding and gaps. Unknown and stale measurements never appear as an empty track. Job shortcuts keep their text and existing action.
- Replaced brightness entry with a stepped slider. Movement previews a draft and release saves the setting. Updated reduced motion and the manual sound example to use switches. The speed and flow demo keeps exact entry alongside the slider. On the smallest landscape preset the demo indicator shares the title line.
- Browser checks covered 20,806 baseline layouts and 420 additional layouts. A running-job pass checked 3,971 candidate layouts. The first pass flagged 24 partially visible or offscreen controls. After spacing changes, 62 targeted cases left one scroll boundary at 256 × 144. The final compact retest at 256 × 144 and 640 × 172 showed both adjustments completely. Native-size visual inspection covered speed and flow, job status and override adjustment. Other checks used rendered geometry, not individual visual verdicts.
- Remote build receipt `912e41d74d824b9ab8f4594792e41104` records 982 adaptive compilations with no errors and 174 passing tests across the input, setting and operator control suites. The interaction tests exercised eight selected authored range controls in isolation. No physical panel, connected machine or live job was used.

## 26 December 2026 · numeric controls

The [numeric inventory](panel-numeric-controls.csv) lists individual controls by source hash, layout and node ID. A layout index of zero identifies the default. Other indices follow the order of the variants in the file. The [checker](../plan/component-adoption/check_numeric_controls.py) compares the actual bindings and verifies the sign assets. These are authored references. Shared screens and size variants mean that a reference count cannot measure operator activity.

On a simulated 480 × 480 display, [Flow](../proof-matrix/observations/controls-override-adjust-480.png) showed 100 at 56 pixels. Activating minus, plus, plus and minus produced 95, 100, 105 and 100. No machine request was issued. On the [800 × 480 display](../proof-matrix/observations/controls-display-settings-800.png), brightness showed 80% in the right column at 32 pixels. The separate input test dragged brightness to 5%, 65% and 100% on the settings page, demo and gesture shortcut. Each wrote the setting once on release.

The [component review](../component-opportunities.html) shows the related motion menus, simulation warnings and hardware discovery screens. All captures use simulated inputs.
