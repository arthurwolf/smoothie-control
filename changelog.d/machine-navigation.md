### Added
- A `menu_link` library component (side-menu entry with icon, label, right-pointing triangle and a highlighted current state). The large workspace "Tune job" screen uses it and has a vertical divider between its menu and content; other screens are unchanged pending review.
- Move axes links to Filament setup in the printer demo and when a connected machine profile reports an extruder.
- The printer demo returns from Home axes to the Prepare or Move axes control that opened it.
- Viewing the printer demo bed mesh from a leveling corner preserves the selected corner on Back.
- Printer demo temperature and material presets preserve the opener when switching views or going Back.
- The browser and desktop display selectors include both long-bar orientations, the small AMOLED panel and the Pi touch display.
- Compact axis editors share a six-button jog component with one negative and one positive button per step size.
- Configured A, B and C rotary axes offer degree steps and exact entry when the connected controller and profile support bounded rotary jogging.
- Connection includes a firmware check on hosts where the configured controller supports it. The screen reports whether the check has enabled configured rotary or coordinated movement.
- Reference axes, machine status, dashboards, job monitors, probing and calibration use configured axis identifiers. Homing sends the selected configured axis, and position readings show their reported units.
- Work coordinate screens show mapped readings for the active coordinate system and explain how to view readings for an inactive system. Zero-origin confirmation follows the configured axis identifiers.
- On roomy Move axes screens, the reusable Z control places direct Raise and Lower steps around the reported height.
- Cancel confirmation checks that the reviewed job still matches controller playback when the command is sent.
- The interface chooser opens Screen storage on panels that can recheck compiled screens.
- Tool selection shows the controller-reported tool alongside compact choices and enables changes only when the controller is idle and supports tool selection.
- Move axes includes B and C jog shortcuts when those axes are reported. The controls show steps in the configured axis units when the controller supports jogging that axis.
- Absolute move offers a focusable coordinate editor for selecting a target without touching the map.
- Absolute move offers a focusable Move control and one-shot armed tap for eligible controllers. The map shows delivery status and uses newer position readings to confirm arrival.
- The Absolute move preview lets operators select and inspect a target on the work-area map.
- Bundled movement screens link to an Absolute move preview for the reported XY work position.

### Changed
- The side menu (divider, icons, right-pointing triangles, highlighted current section) now covers every large-workspace screen, including Motion, and the 3D printer demo's wide layout. The current work coordinate system and exact-move axis are highlighted instead of greyed out.
- Explain job-control prerequisites, distinguish unknown alarm and controller capability states, and keep reported numeric readings steady across machine screens.
- Give setup lists larger targets when vertical space permits and distribute jog increments and selected printer demo actions across available row width.
- Clarify work-coordinate readiness and why the current axis is disabled in Exact jog. Keep reported coordinates and override values steady with fixed-width figures where space permits.
- Use monospaced figures for job timing and network and power measurements where the display layout allows, and explain missing timing readings alongside the live values.
- Clarify on override preset screens that the selected percentage is a draft and that the next step opens it for review.
- Add per-display input capability settings and use them to show keyboard instructions only on displays configured with a keyboard.
- Show a shared connection recovery screen when a machine interface loses its controller. Resume the active task after reconnecting and keep connection prompts out of operating screens.
- Use the compact Back, Home and Stop rail with sideways labels on 480 × 220 screen variants.
- Show the current jog step before the choices in Preferences, put Print from media first in Marlin, and separate laser controller readings from physical setup checks.
- Put CNC work position near Jog, Setup and Programs, link plotter instructions to their controls, and keep print readings close to Pause. Group Prusa Control and Universal Settings, and separate work-system selection from inspection.
- Show a shared orange help bar when Axis observations detects stale position data, with an explanation and recovery steps.
- Give override presets equal-width buttons, add a side-by-side layout for short wide panels, and keep operation names visible when a screen is unavailable.
- Put axis movement controls before guidance, use live telemetry on Axis observations, and give the long-bar Home Z offset editor a larger, centered value.
- Group tuning actions by override, list independently mapped cooling fans, and prefer compatible machine samples in screen review.
- Share Preferences and machine file browsing across nine interfaces. Keep each family's theme and job review, preserve the Pi-only program entry where provided, and continue opening the old screen paths.
- Share Inputs, Job timing, and Power observations across nine interfaces while preserving their existing links and display layouts.
- Use shared machine screens for alarms, maintenance, console, work systems, discovery, network status, output editors, and tool selection. Keep the existing interface-specific destinations and access rules.
- Use the same printer playback screen in Marlin, Prusa, and Smoothieware GLCD interfaces.
- Share connection review, diagnostics, machine setup, observed machine state, job recovery, and work-offset navigation across nine interfaces.
- Show operating guidance with the relevant controls, preparation checks, and job status across all eleven interface sets. Open the controls directly from the observation menu.

### Fixed
- The Preparation library and Choose operation screens in single-machine interface sets now list the preparation guides matching the discovered machine, instead of one fixed entry, and explain when none applies. Library entries are drawn as buttons.
- "Preparation library" and "Guided preparation" now open the preparation checklist directly when only one applies to the machine; the menu appears only for several operations or none.
- Keep compact screen headings readable and make controls reachable by scrolling in the machine component labs.
- Disable Start, Cancel and recovery Refresh while their requests are pending, and distinguish stale job timing from missing readings.
