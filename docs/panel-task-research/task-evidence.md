# Machine-task evidence handoff

148 practical task types in 10 categories, across commissioning, everyday work, fault recovery and maintenance. Nine normalized machine families: FDM, resin, laser, mill/router, lathe, pick-and-place, plasma, plotter/cutter, other researched CNC. Physical and off-machine steps remain visible: a UI-only taxonomy would systematically undervalue setup, handling and inspection.

## Evidence discipline

50 tasks have manually selected documentary references; 98 are explicitly analytical inferences. Documented screen interactions establish availability on the cited controller, not universal machine-family support, physical procedure, observed frequency or operator prevalence. Keyword-ranked related_screen_leads are explicitly UNVERIFIED discovery leads; do not display them as supporting citations or use them to establish task-to-screen correspondence.

Primary saved manuals actually inspected in this lane: Ruida RDC6445G/S PDF pp.40–42 (speed, power, layers and state-dependent keys); Siemens 802D sl Manual Machine Plus PDF pp.18–24 (JOG/reference prerequisites and tool measurement); Hypertherm EDGE Connect PDF pp.66–67 (station selection, start/stop, jog and torch height); OpenPnP saved User Manual sections Board Definition, Panels and Running a Job. Other task references select existing corpus screen evidence, whose full original manual was not re-audited here.

Supplemented with official Prusa CW1 washing and SL1 maintenance, Haas Compact Mill and Desktop Mill maintenance web manuals (retrieved 2026-10-18). Their exact URLs/section locators are in tasks.json. These support physical work omitted by panel-only sources.

## Frequency and duration anchors

Keep prescription separate from observation. Prusa specifies resin-vat inspection before and after each print and platform cleaning after each print; Haas Compact Mill specifies daily window/interlock checks, monthly specified drive/sensor/waycover duties; Desktop Mill lubrication is as required, not a fixed weekly event. CW1 washing defaults to 3 minutes; this is passive machine cycle duration, NOT complete postprocessing duration or operator interaction time.

## Coverage boundaries

The task list is a broad practical synthesis, not proof that every possible human action is included. Machine/controller capabilities vary. Waterjet, EDM, grinding and industrial robotics need dedicated primary evidence before complete-domain claims. No empirical user-population shares, observed action frequencies or task durations were found in the panel corpus. They must remain scenario assumptions with ranges, sensitivity analysis and explicit labeling.

Do not count passive job duration as screen attention. Do not give emergency-stop screens low prominence solely because emergencies are rare. Separate safety/recovery criticality, repeated interaction demand and routine navigation convenience. Machine physical safety is never replaced by the presence of a screen.
