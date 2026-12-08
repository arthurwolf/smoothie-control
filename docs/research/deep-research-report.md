# Designing UI/UX for Small Screens, Embedded Touch Displays, and Industrial Machine HMIs

## Scope, evidence hierarchy, and the central design principle

A CNC mill or laser-cutter panel is not merely a “small tablet app.” It combines at least four disciplines: conventional interaction design, mobile/small-screen design, industrial HMI design, and machinery safety/human factors. The strongest design process therefore uses **mobile guidance for interaction mechanics**, **industrial-HMI guidance for situational awareness and abnormal conditions**, **ergonomics research for physical interaction**, and **machine-safety standards for anything whose failure could create hazardous motion, radiation, fire, crushing, cutting, or electrical hazards**. ISO 9241-210 explicitly applies human-centred design across computer-based interactive systems, including process-control systems and mobile devices; ISA-101 addresses manufacturing HMIs; ISO 12100 governs machinery risk assessment and risk reduction. citeturn696576search3turn696576search0turn988149search0

The most important distinction in this entire report is between **normative safety requirements** and **UI heuristics**. Standards such as ISO 12100, ISO 13849-1, ISO 13850, IEC 60204-1, IEC 62061, IEC 60825-1 and ISO 11553-1 are part of the machinery-safety engineering framework; ISA-101 and IEC 62682/ISA-18.2 cover HMI and alarm-management practices in their respective scopes. Apple, Material, NN/g, GOV.UK, Baymard and similar sources provide excellent design guidance but are not machinery-safety standards. citeturn988149search0turn988149search2turn988149search1turn988149search3turn582644search0turn775567search3turn775567search0turn696576search0turn696576search2

A touchscreen **must not be treated as a substitute for safety-rated emergency stopping, guarding, interlocking, safe motion or other required safety functions**. ISO 13850 defines requirements for machinery emergency-stop functions; IEC 60204-1 addresses electrical realization of machine controls including emergency-stop-related provisions; ISO 13849-1 and IEC 62061 provide methodologies for safety-related control systems. A graphical “STOP” button can be useful as an operational stop command, but whether any UI action forms part of a safety function is an engineering determination governed by the machine risk assessment and the required safety architecture. citeturn988149search1turn988149search3turn988149search2turn582644search0

A useful shorthand for the overall philosophy is:

> **The normal screen should be quiet. Important deviations should become visually obvious. Common actions should be immediately reachable. Dangerous or irreversible actions should require deliberate intent. The operator should always know what the machine is doing, why it is doing it, what mode it is in, what will happen next, and what they can safely do now.**

That philosophy is consistent with ISO 9241-110's principles of task suitability, self-descriptiveness, conformity with expectations, controllability and robustness to user error, as well as high-performance-HMI practice and Siemens' industrial HMI guidance. citeturn234635search0turn234635search1turn911955search3turn911955search6


## Extensive annotated bibliography

The citations in this section are direct links to the referenced resources. “Free” means the referenced guidance itself is openly readable; “paid” generally means the complete standard/book requires purchase even when an abstract or preview is free.

### Industrial HMI, alarm management, and human factors

| Source | Access / authority | Why it is useful |
|---|---|---|
| **ANSI/ISA-101.01-2015, Human Machine Interfaces for Process Automation Systems** | Paid standard; **very high authority** for industrial HMI | ISA describes it as a lifecycle framework for HMI design, implementation, operation and maintenance, covering display structure, interaction, navigation, graphics, alarming and related practices. Although created for process automation, much is transferable to CNC and other machinery HMIs. citeturn696576search0turn696576search4 |
| **ISA-TR101.01-2022, HMI Philosophy** | Paid technical report; high industrial authority | Practical companion to ISA-101 for creating an organization-wide HMI philosophy and consistency rules. citeturn696576search0 |
| **ANSI/ISA-18.2, Management of Alarm Systems for the Process Industries** | Paid standard; **very high authority** within alarm management | Defines lifecycle-based alarm management. Its exact scope is process industry, but alarm rationalization, prioritization and operator-response principles transfer well to machinery. citeturn696576search1turn696576search6 |
| **IEC 62682:2022, Management of alarm systems for the process industries** | Paid international standard; **very high authority** | International alarm-management standard covering alarms presented through control systems/HMIs, alarm/event logging, historian functions and performance management. citeturn696576search2 |
| **EEMUA 191, Alarm Systems — A Guide to Design, Management and Procurement, 4th ed.** | Paid guide; high industrial authority | Particularly useful because it goes beyond abstract lifecycle concepts into practical alarm design, human factors, alarm lists, filtering, suppression and alarm flooding. citeturn373768search0turn373768search1turn373768search8 |
| **NAMUR NA102 Alarm Management** | Restricted/organizational publication; high process-industry authority | Current NAMUR guidance explicitly concerns human-process communication and display of alarms on operator screens. citeturn373768search2turn373768search3 |
| **The High Performance HMI Handbook — Hollifield, Oliver, Nimmo, Habibi** | Paid book; influential practitioner reference | One of the most important practical books behind the “high-performance HMI” movement: subdued normal-state graphics, trends, hierarchy and selective use of attention-grabbing color. citeturn754893search0turn911955search4 |
| **Inductive Automation: High Performance HMI Techniques** | Free vendor documentation; medium/high practical authority | Clear examples of restrained color, embedded alarm indication, trends and abnormal-condition emphasis. citeturn911955search3 |
| **Inductive Automation: Design Like a Pro — Optimizing Your HMI** | Free practitioner guide | Good concise treatment of turning raw data into operator information, hierarchy and progressively detailed navigation. citeturn911955search4 |
| **Siemens Unified Design Practice** | Free vendor guidance; high practical industrial relevance | Covers HMI typography, hierarchy, color, navigation, consistency and structured design workflow. citeturn911955search2 |
| **Siemens HMI Template Suite / UX guidance** | Free PDF/application example; high practical relevance | Contains explicit industrial UI rules: speak the user's language, simplify, establish hierarchy, understand users, use familiar patterns, stay consistent, give feedback and provide undo where appropriate. citeturn911955search6 |
| **Rockwell Studio 5000 View Designer: HMI screen types** | Free vendor docs; high practical relevance | Provides a useful screen taxonomy: system overview, process area, equipment overview/detail, alarm summary, system status and login/access screens. citeturn911955search1 |
| **Rockwell alarm-screen guidance** | Free vendor docs | Useful implementation detail: alarm displays need enough row height and typography to remain readable and touchable. citeturn911955search0 |
| **ISO 9241-210:2019, Human-centred design for interactive systems** | Paid standard, free abstract; **very high authority** | Core process standard: understand users/context, specify user requirements, produce solutions, evaluate them and iterate. It explicitly includes process-control systems and mobile devices. citeturn696576search3 |
| **ISO 9241-110:2020, Interaction principles** | Paid standard; **very high authority** | Strong conceptual checklist: task suitability, self-descriptiveness, expectations, learnability, controllability, error robustness and engagement. citeturn234635search0turn234635search1 |
| **ISO 9241-112:2025, Presentation of information** | Paid standard; **very high authority** | Modern ISO guidance for how information should be perceptually and cognitively presented across visual, auditory and tactile modalities. citeturn234635search2 |
| **ISO 9241-143:2012, Forms** | Paid standard; high authority | Particularly relevant to parameters, offsets, calibration dialogs, tool data and machine settings. citeturn234635search5 |
| **ISO 9241-171:2025, Software accessibility** | Paid standard; high authority | Accessibility requirements and guidance applicable to interactive software, including mobile and embedded software contexts. citeturn234635search3 |
| **ISO 6385:2016, Ergonomics principles in work-system design** | Paid standard; high authority | Reminds designers that the HMI is part of a larger operator-machine-workplace system rather than an isolated display. citeturn622917search2 |
| **ISO/TR 22100-3:2016, ergonomic principles in machinery safety** | Paid technical report | Directly connects machinery risk reduction with ergonomics, including selection/location of controls and indicators. citeturn622917search9 |

### Machinery and laser safety

| Source | Access / authority | Relevance |
|---|---|---|
| **ISO 12100:2010** | Paid international standard; **foundational machinery-safety authority** | General machinery hazard identification, risk estimation/evaluation and risk reduction methodology. A new revision was under development as of late 2026, so compliance projects should check the applicable edition. citeturn988149search0 |
| **ISO 13849-1:2023** | Paid international standard; **very high authority** | Safety-related parts of machine control systems, including software-related aspects of safety functions. citeturn988149search2 |
| **IEC 62061:2021+A1:2024+A2:2026** | Paid international standard; **very high authority** | Functional safety of machinery safety-related control systems. citeturn582644search0 |
| **ISO 13850:2015** | Paid international standard; **very high authority** | Emergency-stop function principles; directly relevant to the distinction between a touchscreen command and a machine emergency-stop function. citeturn988149search1 |
| **IEC 60204-1:2016+A1:2021** | Paid international standard; **very high authority** | Electrical equipment and controls on machinery. citeturn988149search3 |
| **IEC 61310-1:2007** | Paid international standard; high authority | Safety-related visual, acoustic and tactile signals at machinery HMIs. citeturn622917search3 |
| **IEC 61310-2:2007** | Paid international standard | Machinery marking and identification. citeturn622917search6 |
| **IEC 61310-3:2007** | Paid international standard | Location, arrangement and operation of human-operated actuators. citeturn622917search8 |
| **IEC 60073:2002** | Paid international basic-safety publication | Coding principles for indicators and actuators. citeturn622917search4turn622917search5 |
| **ANSI B11.19-2019 (R2024)** | Paid US consensus standard | Performance requirements for safeguarding and other risk-reduction measures on machinery. citeturn582644search3turn582644search9 |
| **ANSI B11.21-2006 (R2020)** | Paid US consensus standard | Specific to machine tools using lasers for materials processing. citeturn775567search5turn775567search10 |
| **ISO 11553-1:2020** | Paid international standard | Laser-processing-machine safety requirements related to laser radiation hazards. citeturn775567search0 |
| **IEC 60825-1:2014** | Paid international standard | Laser-product classification and requirements. citeturn775567search3turn775567search9 |
| **ANSI Z136.1-2022** | Paid US consensus standard | Broad US laser-safety foundation used across industrial and other laser applications. citeturn775567search4 |
| **NFPA 79:2024** | Paid US standard; high authority in US machine electrical practice | Electrical standard for industrial machinery; machine tools are within its intended industrial scope. citeturn582644search7turn582644search8 |
| **OSHA Machine Guarding eTool** | Free government guidance | Useful plain-language examples of guards, interlocks, two-hand controls and safety trip controls, though it is not a replacement for an applicable engineering standard. citeturn582644search5 |

### Mobile, accessibility and general interaction design

| Source | Access / authority | Relevance / transferability |
|---|---|---|
| **Apple Human Interface Guidelines** | Free; primary platform guidance | Excellent for touch sizing, feedback, gestures, hierarchy and compact-screen interaction. Apple recommends a general 44 × 44 pt hit region for buttons. Transferability to industrial HMI: **high for interaction mechanics, moderate for visual styling**. citeturn508716search0turn508716search1 |
| **Android accessibility guidance** | Free; primary platform guidance | Recommends touch targets of at least 48 × 48 dp. Transferability: **high**, but industrial gloved/vibration environments often justify larger targets. citeturn765946search5 |
| **Material Design accessibility / spacing guidance** | Free design-system guidance | 48 × 48 dp targets, approximately 9 mm physically in Material's model, with spacing guidance. Good baseline but not an industrial safety rule. citeturn271452search0turn271452search2 |
| **WCAG 2.2** | Free W3C Recommendation; **high web-accessibility authority** | Useful even for embedded web HMIs: contrast, target size, error recovery, reflow and programmatic status. WCAG's AA target-size criterion is 24 CSS px with exceptions; AAA enhanced target size is 44 CSS px. citeturn508716search8turn508716search7turn233326search5 |
| **WCAG contrast guidance** | Free | 4.5:1 for ordinary text and 3:1 for sufficiently large text under SC 1.4.3; useful as a minimum software reference, though industrial glare may require substantially more practical margin. citeturn233326search0 |
| **WCAG reflow** | Free | Useful for adaptive layouts and maintenance/service views: content should reflow rather than requiring two-dimensional scrolling where possible. citeturn233326search1 |
| **WCAG status messages** | Free | Useful implementation guidance for asynchronous machine states such as “program loaded,” “saving,” “connection lost,” and progress indicators. citeturn233326search2 |
| **GOV.UK Design System — Text Input and Errors** | Free; extensively tested public-sector design system | Excellent source for labels, numeric keyboards, units/prefixes/suffixes, specific error messages and preservation of entered data. Transferability to industrial configuration forms: **very high**. citeturn508716search9turn508716search10 |
| **NN/g Mobile Navigation Patterns** | Free article; strong UX practitioner authority | Excellent analysis of discoverability versus screen-space tradeoffs. citeturn765946search0 |
| **NN/g Error-Message Guidelines** | Free | Error messages should explain what happened and what the user can do next, rather than exposing implementation jargon. citeturn765946search1 |
| **NN/g Form Error Guidelines** | Free | Strong guidance against hiding errors in transient tooltips and for keeping correction instructions visible while users fix fields. citeturn765946search2 |
| **NN/g Web Form Design** | Free | Supports visible requirements, preservation of user input and avoidance of destructive “reset” controls. citeturn765946search3 |
| **Baymard mobile form research** | Mixed free/research-commercial; strong empirical UX source | Particularly valuable for keyboard selection, persistent labels, field formatting and adaptive error messages. E-commerce context differs from machinery, but input ergonomics transfers strongly. citeturn765946search6turn765946search7turn765946search8 |

### Touchscreen ergonomics and physical interaction

| Source | Access / authority | Important finding |
|---|---|---|
| **Tao et al., Effects of button design characteristics on touchscreen use** | Academic paper; likely publisher access | Found button size, spacing and shape significantly affected performance; medium-to-large square buttons of 17.5 mm and above performed better in the studied tasks. This is experimental evidence, not a universal minimum. citeturn928847search4 |
| **Fitts' law and target size in vibration environments** | Academic research / PubMed abstract | Vibration increases pointing variability and supports enlarging touchscreen targets where vibration exists. citeturn928847search1 |
| **Touchscreen operation in vibration environments** | Academic research / PubMed | Vibration increased workload and degraded task performance; lowering precision demands improved performance. citeturn928847search2 |
| **Interface design features under vibration** | Academic research / PubMed | Increasing physical dimensions of visual stimuli and touch buttons helped mitigate vibration-related effects in the studied scenario. citeturn928847search3 |
| **Protective gloves and machine control panels** | Academic ergonomics research | Protective gloves materially enlarge effective finger dimensions and can increase unintended adjacent-button activation; panel design should therefore be tested with actual PPE. citeturn928847search8 |
| **Sun, Plocher & Qu — smallest comfortable touchscreen button/icon size** | Academic conference paper | Specifically studied button size, spacing and glove use, making it directly relevant to firefighter/industrial-style touch interaction. citeturn928847search0 |
| **NIST human-factors guidance on display/control design** | Free US government technical guidance | Emphasizes lighting, contrast, glare, information quantity, visual capability and inadvertent actuation when choosing screen/control size. citeturn928847search10 |

### CNC and laser interfaces worth studying

| Source | Access | What to study |
|---|---|---|
| **LinuxCNC user interfaces: AXIS, Touchy, GMOCCAPY** | Free open-source docs | Excellent examples of different interaction models for keyboard/mouse versus touch. LinuxCNC explicitly distinguishes Manual, Auto and MDI operating modes. citeturn761942search0 |
| **LinuxCNC GMOCCAPY** | Free | Designed for shop-floor use with little or no mouse/keyboard and supports physical hardware buttons mapped contextually to on-screen functions. citeturn761942search2 |
| **LinuxCNC Touchy** | Free | Designed around touchscreen plus minimal physical switches and an MPG wheel, which is an important hybrid interaction model. citeturn761942search1 |
| **Haas CNC control pendant and display documentation** | Free manufacturer docs | Valuable real-world example of dedicated Cycle Start, E-stop, jog handle, mode keys, numeric/alphanumeric keypad and a dense but structured display. citeturn761942search3turn761942search4 |
| **Haas alarm/history UI** | Free manufacturer docs | Good example of separating active alarms, history, detailed alarm descriptions, operator messages and keystroke history. citeturn761942search5 |
| **Tormach PathPilot** | Free manufacturer docs | Useful modern CNC example combining status, position readouts, offsets, conversational workflows, manual jogging and keyboard shortcuts. citeturn761942search6 |
| **LightBurn UI documentation** | Free commercial-product docs | Not an embedded panel, but useful for understanding laser-specific concepts: job workspace, cut layers, jog/move controls, console, macros and material libraries. citeturn761942search7 |

### General interaction-design books

**Designing with the Mind in Mind, 3rd ed., Jeff Johnson** is one of the best books for understanding the perceptual and cognitive science behind UI rules rather than simply memorizing conventions. citeturn754893search4

**About Face: The Essentials of Interaction Design, 4th ed.** is broad and especially strong on goal-directed interaction design, behavior, workflows and application structure. citeturn754893search6

**Designing Interfaces, 3rd ed.** is a useful pattern library covering information architecture, navigation, dashboards, direct manipulation, dialogs, command history, undo, complex data and multi-screen layouts. citeturn754893search7


## Practical reference architecture for an industrial small-screen UI

### Start with operator tasks, not screens

The first design artifact should not be a mock-up. It should be a **task inventory**: what operators must accomplish, under what machine conditions, how frequently, with what consequences if they make a mistake, and what information they require before acting. ISO 9241-210 explicitly makes context of use and user needs foundational to human-centred design, while ISO 9241-110 says interaction should suit the user's actual task rather than the implementation technology. citeturn696576search3turn234635search1

For a CNC mill or laser cutter, a useful task inventory normally includes machine power-up, login where applicable, safety-status inspection, homing/referencing, workpiece setup, fixture/material setup, tool/nozzle selection, offsets/focus/calibration, job loading, job preview, dry run or framing, job start, pause/feed-hold, resume, controlled stop, manual jogging, intervention, fault diagnosis, alarm acknowledgement, maintenance, parameter configuration, backups and shutdown. Real CNC systems such as LinuxCNC, Haas and PathPilot expose many of these as distinct operating modes or task areas. citeturn761942search0turn761942search4turn761942search6

Then classify tasks by **frequency × urgency × risk**:

| Task class | Examples | UI treatment |
|---|---|---|
| Frequent + low/moderate consequence | Jogging, selecting job, changing displayed coordinate system | One interaction away; persistent or mode-local controls |
| Frequent + high consequence | Cycle start, resume after interruption | Dedicated, visually unmistakable control; show prerequisites/state |
| Infrequent + low consequence | UI preferences | Deeper settings |
| Infrequent + high consequence | Servo tuning, machine geometry, laser calibration, safety-related configuration | Protected workflow, role restriction, explicit review, audit/history where appropriate |
| Emergency / hazard mitigation | Emergency stop, guard/interlock functions | **Do not rely on ordinary touchscreen UI unless specifically engineered as part of the safety-related control system**. citeturn988149search1turn988149search2turn582644search0 |

### Design a stable information hierarchy

A strong machine interface normally benefits from four conceptual levels, derived from industrial HMI hierarchy practice rather than from arbitrary page menus: **machine overview**, **task/work area**, **equipment/detail**, and **configuration/diagnostic depth**. Rockwell's screen taxonomy and high-performance-HMI guidance explicitly use progressively more detailed screens; ISA-101 similarly covers hierarchy and navigation conventions. citeturn911955search1turn911955search4turn696576search4

For a CNC/laser controller, this can become:

**Level A — persistent machine frame:** current machine state, operating mode, safety/interlock status, current job, alarm indicator, connection/controller health, user/permission state and a route home.

**Level B — primary workspaces:** Run, Setup, Jog, Jobs, Diagnostics.

**Level C — detail pages:** tool offsets, work offsets, probing, material parameters, laser focus, gas/air assist, spindle/coolant, axis diagnostics, alarm details.

**Level D — protected engineering:** machine parameters, servo configuration, network administration, firmware, calibration constants and service functions.

This matches the useful distinction seen in Haas between Setup/Edit/Operation and in LinuxCNC between Manual/Auto/MDI, although your exact mode model should match your machine semantics rather than copy those products. citeturn761942search4turn761942search0

### Keep global state visible across screens

For industrial equipment, several variables should normally survive navigation because they answer “what state is the machine in?” even while the user is configuring something else. A persistent strip or compact header can show:

`AUTO | RUNNING | Job: bracket_042.nc | Tool T6 | 36% | No active alarms`

or

`SETUP | SERVO READY | X +125.430  Y −42.010  Z +18.200 | Guard open`

The principle is not that every value must remain visible, but that the **machine's operational context must not disappear when the user changes pages**. Rockwell describes high-level status and alarm visibility as separate concerns from equipment-detail screens, and Haas uses persistent status panes and bars around changing central content. citeturn911955search1turn761942search4

### Navigation: persistent, shallow, predictable

Small screens tempt designers to hide everything in a hamburger menu. That is often counterproductive on a machine panel because frequent operators value direct spatial access and because machine state consumes attention. NN/g notes the tradeoff between exposed navigation and compact hidden menus; industrial HMIs benefit particularly from visible routes to common workspaces. citeturn765946search0turn911955search1

For a machine with five major areas, a visible tab or rail such as `RUN | SETUP | JOG | JOBS | STATUS` is usually preferable to burying them all. Secondary navigation can change inside the selected workspace.

Prefer **stable location** over clever adaptation. If “Jog” is bottom-left today, avoid moving it because a probe is connected. ISO 9241-110's conformity-with-expectations principle and Siemens' consistency guidance both support predictable interaction. citeturn234635search0turn911955search6

Contextual actions are fine, but preserve location whenever possible. GMOCCAPY demonstrates a useful hybrid model: a fixed set of physical/onscreen button positions can change functions according to mode, but the contextual mapping is explicitly represented on-screen. citeturn761942search2

### Avoid “screen maze” navigation

A useful upper bound for routine operation is not a standards-defined number of screens but a design objective: **a trained operator should reach any frequent operational function without mentally reconstructing a hierarchy**. This is a synthesis of mobile discoverability principles and industrial progressive-detail navigation, not a normative requirement. citeturn765946search0turn911955search4

Provide a clear way back to the current operational workspace. Avoid modal chains like:

`Run → Job → Properties → Tool → Tool Library → Edit → Calibration → Confirm`

for something the operator needs while a machine is waiting.

### Modes must be explicit

Mode errors are particularly dangerous around machinery because an identical input may mean different things depending on whether the machine is jogging, executing a program or accepting manual commands. LinuxCNC explicitly separates Manual, Auto and MDI because available commands differ between those modes; Haas similarly organizes functions around Setup, Edit and Operation. citeturn761942search0turn761942search4

Therefore:

- Display the current mode persistently.
- Prefer mode labels with words, not merely color.
- Show which actions are enabled in the mode.
- Disable unavailable actions rather than allowing them to fail later, when possible.
- If changing mode has consequences, explain them before the transition.
- Avoid implicit mode changes that produce surprising behavior.

ISO 9241-110's self-descriptiveness and controllability principles support this approach. citeturn234635search1


## Inputs, controls, layout, and visual presentation

### Touch target sizing: design in millimetres, not just pixels

Apple's general button guidance uses a 44 × 44 pt hit region, Android recommends 48 × 48 dp, and Material relates 48 dp to roughly 9 mm physical size. Those numbers are excellent **consumer-touch baselines**, but they are not machine-panel requirements. citeturn508716search1turn765946search5turn271452search0

Industrial circumstances justify greater margins. Experimental touchscreen research found better performance for medium-to-large square controls of 17.5 mm and above in one digit/letter-entry study; separate research shows vibration degrades pointing accuracy and that larger interface features can mitigate some of the effect; glove research confirms that PPE increases effective finger dimensions and raises adjacent-control risk. citeturn928847search4turn928847search1turn928847search3turn928847search8

A defensible **design starting point**, explicitly a heuristic rather than a standard, is therefore:

| Environment | Practical starting target |
|---|---:|
| Clean indoor panel, bare finger, stable mounting | about **10–12 mm minimum hit area** for secondary controls |
| Frequent operational controls | about **12–15 mm** |
| Gloves, vibration, awkward posture, poor visibility | about **15–20+ mm** |
| Critical operational action where wrong-target activation matters | use **large isolated target**, generous spacing and often a physical control |

These ranges are a synthesis of consumer guidelines and experimental evidence and should be validated with your actual screen, PPE, mounting angle, vibration and operators. citeturn271452search0turn928847search4turn928847search1turn928847search8

Measure the rendered UI with a ruler on real hardware. A 60-pixel button may be luxurious on one panel and tiny on another.

### Separate visual size from hit size

An icon can remain visually compact while having a larger invisible interaction region; Apple and Material explicitly recommend this strategy. It allows good information density without sacrificing touchability. citeturn508716search3turn271452search0

However, adjacent invisible hit regions must not overlap or create ambiguous touch behavior. Material specifically discusses spacing between targets as part of usability. citeturn271452search0turn271452search3

### Prefer large labelled controls to icon-only controls

Industrial users frequently encounter equipment only intermittently, under stress, while wearing PPE or while focused on the workpiece. Text labels reduce the need to remember icon semantics. High-performance-HMI practice also emphasizes descriptive text rather than relying solely on color or symbols. citeturn911955search3

Use familiar icons for universally recognized auxiliary actions such as search or settings, but for machine actions prefer:

`HOME AXES`

rather than an ambiguous house icon,

`TOOL CHANGE`

rather than an unlabeled wrench,

and

`FEED HOLD`

rather than an unlabeled pause glyph when terminology matters.

### Numeric input deserves its own component family

Machine interfaces contain unusually many numbers: X/Y/Z coordinates, offsets, feed, spindle speed, laser power, pierce delay, acceleration, tool diameter, focus offset, material thickness, temperature, pressure and calibration constants.

Do not treat all these as generic text fields.

A robust numeric editor should show:

`Feed rate`
`[ 1250 ] mm/min`
`Min 10     Max 5000`
`[-100] [-10] [-1] [+1] [+10] [+100]`

or, for compact layout:

`X work offset     +42.350 mm   [EDIT]`

GOV.UK recommends numeric or decimal input modes where appropriate and supports visible suffix/prefix treatment; ISO 9241-143 specifically addresses form fields and selection mechanisms. citeturn508716search9turn234635search5

Always display the **unit adjacent to the value**, not only in a page title. A unit should remain visible while the field is being edited. For mixed imperial/metric machines, distinguish the stored physical quantity from the chosen presentation unit and update both the displayed numeric value and suffix together. This is a design synthesis motivated by form clarity and machinery error robustness rather than a specific normative standard clause. citeturn234635search1turn508716search9

### Use task-specific numeric keyboards

For a dimension field, present digits, decimal separator, sign if allowed, backspace and explicit commit/cancel. Do not expose alphabetic keys unless the field actually supports expressions or G-code. Android/GOV.UK mobile input guidance similarly favors keyboards appropriate to input type. citeturn508716search9turn765946search5

For large industrial panels, a custom keypad can be better than the platform keyboard because it can maintain physically large targets, visible units and machine-specific affordances.

A good numeric keypad:

```text
┌───────────────────────────────┐
│ X offset                      │
│        +124.350 mm            │
│ Allowed: -500.000 … +500.000  │
├───────┬───────┬───────┬───────┤
│   7   │   8   │   9   │   ⌫   │
├───────┼───────┼───────┼───────┤
│   4   │   5   │   6   │   −   │
├───────┼───────┼───────┼───────┤
│   1   │   2   │   3   │   .   │
├───────┼───────┼───────┼───────┤
│ CANCEL│   0   │ ±     │ APPLY │
└───────┴───────┴───────┴───────┘
```

### Validation should prevent surprises, not punish typing

Do not reject intermediate states while a user is still typing, such as `-`, `.`, `12.` or an empty field during replacement. Validate syntax interactively but apply range/semantic rules in a way that does not fight natural editing.

When input is invalid, preserve it and explain the actual condition. GOV.UK specifically recommends keeping both valid and invalid answers in place and writing specific error messages; NN/g likewise recommends visible, actionable errors rather than generic “invalid value” messages. citeturn508716search10turn765946search1turn765946search2

Poor:

`INVALID VALUE`

Better:

`Feed must be between 10 and 5000 mm/min.`

Better still, when context allows:

`50000 mm/min exceeds this machine's configured maximum of 5000 mm/min. Enter 10–5000.`

### Distinguish impossible, dangerous and unusual

A parameter that is impossible should be rejected.

A parameter that is technically legal but unusual should usually generate a **warning**, not an arbitrary hard block.

A parameter that has safety implications belongs in the machine's risk-control design, potentially including engineering limits, protected configuration and safety functions beyond ordinary UI validation. ISO 12100 requires risk reduction based on hazards rather than superficial interface treatment. citeturn988149search0

### Knobs, MPGs and physical controls are often superior for continuous motion

A touchscreen is excellent for selection and setup but relatively poor for eyes-free or continuously modulated input. LinuxCNC Touchy was explicitly designed around a touchscreen plus minimal physical switches and an MPG wheel; Haas similarly uses a jog handle alongside the graphical display. citeturn761942search1turn761942search3

A strong hybrid panel might use:

- physical emergency stop,
- physical cycle start,
- physical feed-hold/controlled stop,
- MPG/jog wheel,
- axis-select or mode-select hardware where appropriate,
- touchscreen for job selection, offsets, diagnostics and settings.

Whether specific physical controls are required, and their safety classification, comes from the relevant machine standards and risk assessment rather than from UI preference. citeturn988149search0turn988149search1turn622917search8

### Jogging should require deliberate continuous intent

For touch jogging, prefer press-and-hold movement rather than a single tap that initiates indefinite motion. Make the selected axis, direction, increment/velocity and coordinate frame conspicuous. Use generous separation between `X+`, `X−`, `Y+`, `Y−`, `Z+` and `Z−`.

A good compact jog layout is:

```text
          Y+
          ▲
          │
     X− ◀ ● ▶ X+
          │
          ▼
          Y−

     Z+ [ ▲ ]   Z− [ ▼ ]

STEP    [0.001] [0.01] [0.1] [1.0] mm
SPEED   [──────●────────────]  25%
```

Where the risk assessment requires safe limited speed, enabling switches or other protected manual-motion behavior, those are safety-control issues rather than merely UI settings. ISO 13849-1 and IEC 62061 apply to safety-related control functions, while IEC 61310-3 addresses actuator arrangement and operation. citeturn988149search2turn582644search0turn622917search8

### Information density: optimize information, not whitespace

Consumer apps often maximize whitespace because content is leisurely consumed. Machine operators often need more simultaneous information. The right industrial response is **not indiscriminate density** but high information value per area.

High-performance-HMI practice recommends meaningful values, contextual analog representations and trends rather than decorative graphics. citeturn911955search3turn911955search4

Good density:

`Spindle  7,850 rpm  ↑`
`Load     43%         ▁▂▄▅▃`
`Feed     1,240 mm/min`
`Tool     T06 Ø8 carbide`
`Coolant  ON`

Poor density:

a giant photorealistic spindle illustration taking half the screen while hiding feed and load behind another tab.

### Typography

Use a plain, highly legible typeface with open shapes, strong differentiation of characters such as `0/O`, `1/I/l`, and tabular numerals for aligned telemetry. The exact typeface is less important than adequate physical size, contrast and consistent hierarchy. NIST emphasizes legibility, lighting, contrast and glare as interacting factors, while WCAG gives useful baseline contrast thresholds for text. citeturn928847search10turn233326search0

Avoid all-uppercase paragraphs. Uppercase is reasonable for short machine state labels such as `RUNNING`, `ALARM` or `READY`, but ordinary explanations should use normal case.

For numeric readouts, alignment matters:

```text
X   +128.452 mm
Y    -23.100 mm
Z     +4.875 mm
```

rather than proportional digits that visually jitter as values change.

### Contrast and ambient light

WCAG's 4.5:1 normal-text contrast threshold is a useful baseline for web-rendered interfaces, but a shop-floor panel may face overhead reflections, coolant film, dust, high ambient light and wide viewing angles, so meeting the mathematical minimum is not equivalent to industrial readability. NIST explicitly calls out lighting, contrast and glare as display-design variables. citeturn233326search0turn928847search10

Test the physical display under the worst realistic lighting and contamination conditions.

### Color: reserve saturation for meaning

High-performance-HMI guidance strongly favors subdued normal-state screens so abnormal or attention-requiring conditions can stand out. Inductive Automation and Schneider documentation both describe grayscale/neutral normal states with purposeful abnormal-state coloring. citeturn911955search3turn911955search5

Do not color everything green merely because it is healthy. If the whole screen is green, a new condition has nowhere visually distinctive to go.

Do not encode status by color alone. Combine color with text, symbol, shape or pattern, which helps color-deficient users and protects against degraded display conditions. citeturn911955search3turn233326search0

### Layout and responsive scaling

Do not simply scale a desktop HMI down uniformly. W3C reflow guidance captures the broader principle: content should reorganize as space changes rather than merely shrinking until it becomes unreadable. citeturn233326search1

Define **semantic breakpoints**:

- **very small panel:** one primary task at a time;
- **medium panel:** persistent status + task view;
- **large panel:** status + job visualization + controls simultaneously.

The actual breakpoint should be based on physical size, viewing distance and touch ergonomics, not only CSS pixels.


## Machine state, telemetry, alarms, workflows, and safety-sensitive interaction

### Represent machine state as a state machine

The UI should reflect the controller's actual state model rather than reconstructing state from scattered booleans.

For example:

`OFF → INITIALIZING → NOT_HOMED → READY → RUNNING → HOLD → READY`

with branches such as:

`ANY → FAULT`

and machine-specific substates such as door/interlock conditions.

The screen can then enforce a simple rule: **every page knows the current machine state and renders actions according to valid transitions**. This implementation pattern supports the ISO 9241-110 goals of predictability and error robustness. citeturn234635search1

Do not show a tappable `START` button when required prerequisites are false. Show it disabled plus the missing condition when useful:

`START`
`Unavailable: machine must be homed.`

### Make modes, permissions and safety state independent concepts

Do not overload one concept such as “Admin mode” to mean machine mode, authentication, safety bypass state and configuration status.

Model separately:

- operating mode,
- control ownership,
- operator role,
- maintenance/service role,
- safety/interlock state,
- machine readiness,
- job state.

This separation reduces hidden coupling and is consistent with ISA-101's concern with security methods and HMI configuration as distinct interface concerns. citeturn696576search4

### Telemetry should answer “what happens next?”

A bare value is often weak:

`Temperature: 78°C`

A more useful operator representation may be:

`Spindle bearing  78°C`
`Warning 85°C | Trip 95°C`
`↑ rising 4°C/min`

Embedded trends help operators understand direction and rate of change; high-performance-HMI guidance explicitly recommends trends and contextual analog information. citeturn911955search4turn911955search3

### Graphs and trends

For industrial mini-trends:

- show the actual current value in text;
- show the time span;
- show engineering units;
- keep scale stable where comparison matters;
- mark alarm/limit thresholds;
- avoid 3-D effects;
- avoid continuously auto-rescaling during an abnormal event unless clearly indicated;
- let the operator expand a sparkline to a full trend when investigation is needed.

The recommendation to use trends to support rapid decisions is central to high-performance-HMI guidance; the exact visual implementation should be validated for your context. citeturn911955search3turn911955search4

### Alarm is not a synonym for notification

ISA-18.2 describes an alarm as an indication of an abnormal condition requiring operator response, and EEMUA distinguishes alarms from alerts, events and prompts. If every state change becomes an alarm, the alarm system loses its meaning. citeturn696576search6turn373768search7

A machine UI should therefore distinguish:

**Alarm:** operator response required to prevent/mitigate consequence.

**Warning/alert:** significant condition worth attention but not necessarily requiring immediate response.

**Event:** something happened and was logged.

**Prompt:** the system needs input to continue.

**Status:** normal operating information.

### An alarm message should contain four things

A good machinery alarm presentation should ideally answer:

**What happened?**

**Where?**

**What does it mean / what consequence matters?**

**What should the operator do?**

This follows ISA/EEMUA alarm-management emphasis on meaningful operator response and NN/g/GOV.UK error guidance that messages should explain the problem and corrective action. citeturn696576search6turn373768search8turn765946search1turn508716search10

Poor:

`FAULT 431`

Better:

`X-axis servo following error`

Better operational message:

`X-axis following error`
`Motion stopped.`
`Check for mechanical obstruction, then reset servo fault.`
`Code 431   [DETAILS] [HISTORY]`

The internal code remains available for service personnel but does not become the primary explanation.

### Acknowledge is not reset

Treat these as separate concepts:

`ACKNOWLEDGE` = “I have seen this.”

`RESET` = “attempt to clear the underlying fault/reset the machine condition.”

`SHELVE` or equivalent = temporarily hide/suppress according to controlled alarm-management policy.

Alarm-management standards and EEMUA distinguish alarm states and management actions; conflating them encourages operators to reflexively clear alarms without understanding conditions. citeturn373768search8turn696576search2

### Alarm history needs context

Haas provides separate active alarms, alarm history and detailed alarm viewing; this is a good pattern. citeturn761942search5

A useful history row includes:

`14:32:08  HIGH  X-axis following error  ACTIVE`
`14:31:55  INFO  Guard closed             CLEARED`

and permits filtering by subsystem, severity, state and time.

### Startup/setup should be a guided readiness workflow

A CNC or laser should not require users to remember an invisible sequence.

A startup readiness page can be:

```text
MACHINE STARTUP

✓ Controller online
✓ E-stop circuit ready
✓ Guard closed
✓ Air pressure OK
! Axes not referenced
✓ Tool table loaded

[ HOME ALL AXES ]

Machine cannot run a job until axes are referenced.
```

The exact safety-related indications must reflect the real safety architecture, but the UI pattern itself applies ISO 9241 self-descriptiveness and error prevention. citeturn234635search1turn988149search0

### Job workflow should resemble a preflight

For a CNC mill:

`Select job → Inspect/preview → Verify work offset → Verify tools → Verify stock/setup → Optional dry run → Ready → Start`

For a laser:

`Select design → Select material → Verify thickness/process preset → Verify focus → Verify exhaust/air assist → Frame/boundary preview → Ready → Start`

The exact checklist depends on machine hazards and process. The principle is to move high-consequence verification **before** irreversible or hazardous operation. WCAG's error-prevention principle similarly favors review/confirmation before consequential actions, though machinery safety requires its own risk-based engineering. citeturn233326search3turn988149search0

### Destructive actions need consequence-proportional friction

Do **not** confirm every ordinary action. Too many dialogs condition users to approve them automatically.

Good candidates for stronger confirmation include:

- deleting all offsets;
- restoring factory parameters;
- overwriting a machine calibration;
- deleting a tool library;
- starting from a nonzero program line where machine state assumptions matter;
- applying large coordinate changes;
- actions with an identified hazard in the machine risk assessment.

Apple recommends confirmation for destructive or difficult-to-undo actions, while WCAG requires appropriate error-prevention mechanisms for consequential data operations in its scope. citeturn271452search0turn233326search3

Use **specific** confirmations:

`Delete all 36 tool offsets?`

rather than:

`Are you sure?`

For especially consequential configuration:

`Type RESET to restore machine calibration`

may be justified, but this should be rare.

### Undo is excellent where the action is genuinely reversible

Siemens' HMI guidance explicitly promotes undo where practical. citeturn911955search6

Good undo candidates:

- edited job metadata;
- tool-table edits;
- UI layout;
- non-running configuration changes.

Bad “undo” candidates are physical actions that already happened, such as machine motion or material removal. In those cases the system should accurately communicate that the action is irreversible.

### Feedback and latency

Every intentional action should have immediate perceptible acknowledgement even if the machine response is delayed. For example:

`START pressed → command accepted → waiting for spindle → spindle at speed → program running`

rather than freezing the button for two seconds and then moving.

W3C's status-message guidance explicitly covers informing users of busy states, progress and asynchronous results, and Siemens similarly emphasizes feedback. citeturn233326search2turn911955search6

Distinguish:

`Command sent`

from

`Command completed`.

For machinery, confusing those two states can be significant.

### Environmental design

Industrial panels should be tested with actual environmental conditions: glove type, coolant/oil contamination, dust, vibration, low/high ambient light, mounting angle, operator posture and typical viewing distance. Research shows glove and vibration effects are real, while NIST stresses glare, lighting and viewing conditions. citeturn928847search8turn928847search1turn928847search10

Design for wet or dirty screens by reducing reliance on delicate swipes or closely spaced controls.

Do not make long-press or multitouch gestures the **only** path to essential machine functions. W3C mobile guidance similarly promotes alternatives to difficult touch gestures. citeturn765946search9

### Localization and units

Avoid concatenating fragments such as:

`"Tool " + number + " is " + status`

because grammar changes across languages.

Allow labels to expand substantially rather than designing for English's exact string width. Material's guidance acknowledges that different languages can require wrapping or larger layouts. citeturn271452search4

Keep units localizable and distinguish decimal display conventions from machine-internal physical values. Numeric entry must recognize the locale policy you choose; GOV.UK specifically distinguishes whole-number and decimal input behavior. citeturn508716search9


## Worked CNC and laser layouts across screen sizes

### Four-to-five-inch control

At this size, treat the display as **one primary task plus persistent state**, not a miniature SCADA screen.

```text
┌────────────────────────────┐
│ READY • AUTO       🔔 0    │
│ Job: bracket.nc            │
├────────────────────────────┤
│ X  +124.350 mm             │
│ Y   -42.100 mm             │
│ Z   +18.220 mm             │
│                            │
│ Tool T06       7850 rpm    │
│ Feed             1240      │
│ Progress           36%     │
├────────────────────────────┤
│ [ HOLD ]       [ START ]   │
├────────────────────────────┤
│ RUN   JOG   JOB   STATUS   │
└────────────────────────────┘
```

Only the most important run information remains visible. Setup tables, trend views and job browsing become separate task screens. A physical MPG and physical cycle controls are especially valuable at this size, as illustrated by LinuxCNC's Touchy architecture. citeturn761942search1

A numeric field should open a nearly full-screen editor rather than squeezing a keyboard over existing content.

### Seven-inch panel

A 7-inch class display can support persistent status plus one dense work area:

```text
┌──────────────────────────────────────────┐
│ AUTO | READY | bracket.nc | 🔔 0 | OP  │
├───────────────────────┬──────────────────┤
│ TOOLPATH              │ POSITION         │
│                       │ X +124.350       │
│    preview            │ Y  -42.100       │
│                       │ Z  +18.220       │
│                       │                  │
│                       │ T06 Ø8 CARBIDE   │
│                       │ Feed 1240        │
│                       │ Spindle 7850     │
├───────────────────────┴──────────────────┤
│ [FEED HOLD] [STOP]          [CYCLE START]│
├──────────────────────────────────────────┤
│ RUN | SETUP | JOG | JOBS | DIAGNOSTICS  │
└──────────────────────────────────────────┘
```

The toolpath gives spatial context, but the main numeric state remains directly readable. This approach resembles the multi-pane information model found in mature CNC controls without copying their exact visual density. Haas, for example, keeps mode, program, position, spindle, tool, alarms and other machine status in distinct display regions. citeturn761942search4

### Ten-to-twelve-inch panel

At this size, you can keep the central operational context while adding secondary telemetry:

```text
┌───────────────────────────────────────────────────────────────┐
│ AUTO | RUNNING | JOB bracket_042.nc | Operator | 🔔 0       │
├─────────────┬───────────────────────────────┬─────────────────┤
│ NAV         │ TOOLPATH / PROCESS            │ LIVE DATA       │
│             │                               │ X +124.350 mm   │
│ Run         │                               │ Y  -42.100 mm   │
│ Setup       │        job preview            │ Z  +18.220 mm   │
│ Jog         │                               │                 │
│ Tools       │                               │ Feed 1240       │
│ Jobs        │                               │ Spindle 7850    │
│ Status      │                               │ Load 43% ▁▂▅▄  │
│             │                               │ Coolant ON      │
├─────────────┴───────────────────────────────┴─────────────────┤
│ Progress 36% ███████████░░░░░░░░░░                       │
│ [FEED HOLD] [STOP]                             [CYCLE START]  │
└───────────────────────────────────────────────────────────────┘
```

Do not use the additional area to add decorative chrome. Use it to reduce navigation, increase context or enlarge controls.

### CNC setup flow

A strong work-offset workflow might be:

```text
SET WORK ZERO — Z

Current machine Z:   -142.375 mm
Current G54 Z:        +18.220 mm
Probe:                Connected
Tool:                 T06 Ø8 mm

[ PROBE SURFACE ]

Expected operation:
1. Move probe toward material at reduced speed.
2. Stop when probe triggers.
3. Calculate G54 Z.

[ CANCEL ]
```

After measurement:

```text
PROBE COMPLETE

Measured surface:  -146.805 mm
New G54 Z:          +22.650 mm
Change:              +4.430 mm

[ DISCARD ]              [ APPLY OFFSET ]
```

This converts an opaque numeric edit into a task-oriented workflow, consistent with ISO 9241's suitability-for-task principle. citeturn234635search1

### Laser job workflow

```text
READY TO CUT

File         enclosure_v7.lbrn
Material     Birch plywood
Thickness    6.0 mm
Preset       Birch 6 mm / 60 W
Power        82%
Speed        18 mm/s
Passes       1

✓ Controller connected
✓ Exhaust active
✓ Air assist active
✓ Guard closed
✓ Focus complete
✓ Boundary frame completed

Estimated time  03:42

[ BACK ]                         [ START JOB ]
```

The exact interlocks and readiness conditions must reflect the laser machine's safety architecture; ISO 11553-1 and IEC 60825-1 govern laser-related safety requirements rather than this UI example. citeturn775567search0turn775567search3

### Alarm takeover

Do not automatically replace the entire interface for every warning. For a severe fault that stops operation, a large banner can appear while retaining useful context:

```text
┌─────────────────────────────────────────────┐
│ CRITICAL ALARM                             │
│ X-axis following error                     │
│ Motion stopped                             │
│                                             │
│ Possible obstruction or servo fault.       │
│ Inspect the X axis before resetting.       │
│                                             │
│ Code 431                                   │
│                                             │
│ [ DETAILS ] [ ACKNOWLEDGE ]                 │
└─────────────────────────────────────────────┘
```

Alarm communication should be conspicuous, specific and actionable without obscuring information needed for recovery; this follows ISA/EEMUA alarm-management principles and general error-message guidance. citeturn696576search6turn373768search8turn765946search1


## Decision rules, implementation architecture, and usability testing

### Pattern decision table

| Problem | Prefer | Avoid | Why |
|---|---|---|---|
| 3–5 top-level areas | Visible tabs/rail | Hamburger-only navigation | Frequent machine areas should be discoverable; screen-space tradeoff still matters. citeturn765946search0 |
| Editing one numeric parameter | Dedicated numeric editor | Generic full keyboard | Reduces irrelevant controls and errors. citeturn508716search9 |
| Selecting among 3–5 mutually exclusive modes | Large segmented buttons/radio-style controls | Tiny dropdown | Direct visibility beats hidden choices on touch screens. This is a synthesis of touch and self-descriptiveness guidance. citeturn234635search1turn765946search5 |
| Many infrequent settings | Categorized settings pages + search | Giant scrolling page | Progressive disclosure reduces overload. citeturn754893search7 |
| Important machine state | Persistent label + icon + state styling | Color alone | Supports color deficiency and degraded displays. citeturn911955search3 |
| Continuous fine positioning | MPG/knob where appropriate | Tiny touch slider | Physical controls support continuous eyes-free interaction; CNC controls commonly use them. citeturn761942search1turn761942search3 |
| Rare destructive action | Specific confirmation / review | Generic “Are you sure?” everywhere | Confirmation should convey consequence and not create habituation. citeturn271452search0turn233326search3 |
| Parameter outside normal range but technically allowed | Warning + explanation | Silent coercion | Preserves controllability while supporting error avoidance. citeturn234635search1 |
| Controller latency | Immediate acknowledgement + explicit state progression | Frozen UI | Feedback and status visibility reduce uncertainty. citeturn233326search2turn911955search6 |
| Alarm condition | Cause/location/consequence/response | Numeric fault code alone | Alarm systems exist to support operator response. citeturn696576search6turn373768search8 |
| Configuration requiring expertise | Role-restricted engineering page | Mixing it into operator screen | Reduces accidental interaction and keeps operational UI task-focused. citeturn696576search4turn911955search1 |

### Software architecture should expose semantic state

Avoid building UI screens directly against arbitrary PLC tags such as:

`M1024`
`B37`
`R402`

Create a semantic model:

`machine_state`
`active_job`
`axis_positions`
`feed_override`
`safety_status`
`spindle_state`
`active_alarms`

Then make all pages subscribe to that authoritative model.

This minimizes inconsistent interpretation and makes usability testing possible without live machinery.

### Commands should have explicit lifecycle states

Treat each command as:

`available → requested → accepted/rejected → executing → completed/failed`

This prevents a common embedded-HMI bug where a user taps twice because the first command appears to do nothing.

A button can transition:

`START`

to

`STARTING…`

to

`RUNNING`

rather than accepting repeated taps.

### Never silently lose edits

If the user has changed offsets or settings and navigates away, either auto-save with obvious semantics or prompt when unsaved changes would be discarded.

Do not clear fields after validation errors; GOV.UK explicitly advises retaining entered content. citeturn508716search10

### Log meaningful operator actions

A diagnostic log can record:

`14:31:54 Operator selected job bracket.nc`
`14:32:01 G54 Z changed 18.220 → 22.650 mm`
`14:32:07 Cycle start`
`14:32:14 Fault 431 X following error`

Haas' machine UI provides both alarm history and keystroke history, showing the practical value of traceability in real machine controls. citeturn761942search5

For regulated or safety-significant machines, audit requirements should come from applicable domain standards and risk analysis rather than merely imitating this example.

### Test on the actual hardware

A desktop browser is insufficient validation for an embedded HMI. Human factors vary with physical display size, viewing distance, vibration, glove use and environmental illumination. citeturn928847search1turn928847search8turn928847search10

Test:

- standing rather than seated;
- one-handed use;
- actual gloves;
- oily or dusty fingers where realistic;
- realistic machine noise;
- normal and worst-case lighting;
- experienced operators;
- novice operators;
- maintenance staff;
- fault/recovery scenarios;
- time pressure.

### Test abnormal operation, not only the happy path

Industrial interfaces are often easiest to use during normal running and weakest when multiple abnormal conditions occur simultaneously. ISA-18.2, IEC 62682 and EEMUA 191 emphasize lifecycle management and abnormal-condition alarm performance, which makes fault scenarios an essential part of HMI usability testing. citeturn696576search1turn696576search2turn373768search1

Create scripted tests such as:

1. job is running;
2. coolant pressure drops;
3. axis load rises;
4. controller connection temporarily degrades;
5. operator attempts resume;
6. secondary warning appears.

Observe whether the user can identify the primary condition, understand the machine state and select an appropriate response.

### Measure usability

Useful metrics include task completion rate, time on task, wrong-control activations, incorrect parameter entries, alarm-response accuracy, number of navigation steps, recovery time after errors, repeated taps caused by latency uncertainty and subjective workload.

ISO 9241-210 treats evaluation as part of an iterative human-centred process rather than a final cosmetic review. citeturn696576search3


## Comprehensive design-review checklist

### Architecture and workflow

- Every primary operator task has been identified from real machine usage, not from the controller's internal software architecture.
- Routine actions are available without traversing deep menus.
- Current machine state and operating mode remain visible while navigating.
- The user can always identify where they are and how to return to the primary operating view.
- Setup, operation, manual motion, diagnostics and engineering configuration are conceptually separated.
- Modes are explicit and do not silently change the meaning of controls.
- The system clearly communicates why an action is unavailable.
- Important job prerequisites are checked before execution.
- High-consequence workflows provide review opportunities appropriate to risk. These principles align with ISO 9241-110/210 and industrial HMI hierarchy practice. citeturn234635search0turn696576search3turn911955search1

### Touch and physical controls

- Touch targets have been measured in **physical millimetres on the actual panel**.
- Frequent controls are comfortably larger than consumer-touch minimums where screen area permits.
- PPE/gloved interaction has been tested with the actual glove type.
- Vibration has been considered.
- Adjacent dangerous commands have generous separation.
- Critical controls are not densely packed.
- A missed or adjacent touch cannot easily initiate hazardous or expensive operation.
- Fine continuous machine movement uses an appropriate interaction method; physical MPG/knob controls have been considered.
- Essential machine functions do not depend solely on hidden gestures or long-press behavior. citeturn765946search5turn271452search0turn928847search1turn928847search8

### Typography and presentation

- Text is readable at normal working distance.
- Important telemetry uses tabular/aligned numbers.
- Units are adjacent to values.
- Decimal precision matches the task rather than merely controller resolution.
- Text/background contrast has adequate margin under real lighting.
- Color is not the only status encoding.
- The normal screen is visually quiet enough that abnormal conditions stand out.
- Decorative machinery graphics do not displace useful operator information.
- Trends include units, time range and meaningful limits.
- Layout reorganizes rather than merely shrinking on smaller displays. citeturn233326search0turn911955search3turn928847search10turn233326search1

### Input and forms

- Numeric fields open an appropriate numeric input mechanism.
- Units remain visible during editing.
- Allowed range is visible when helpful.
- Sign and decimal behavior are explicit.
- Locale policy for decimal separators and units is defined.
- Existing input remains intact when validation fails.
- Error messages identify the exact problem.
- Error messages explain how to fix the problem.
- Validation permits natural intermediate typing states.
- Input requirements are shown before failure where possible.
- Dangerous engineering values are controlled by the risk architecture, not merely by a red error label. citeturn508716search9turn508716search10turn765946search2turn988149search0

### Jogging and manual operation

- Active axis is unmistakable.
- Direction is unmistakable.
- Increment/continuous mode is unmistakable.
- Jog speed is visible.
- Coordinate frame is visible.
- Touch jogging requires deliberate continued intent where appropriate.
- Opposite-direction controls are spatially distinct.
- Z-axis commands receive particular scrutiny because inadvertent motion may cause collision.
- Physical pendant/MPG interaction has been evaluated.
- Applicable safe-motion requirements come from the machinery safety design, not from ordinary UI conventions. citeturn761942search1turn761942search3turn988149search2turn582644search0

### Live operation

- Cycle state is always visible.
- Feed/spindle/laser state is visible when relevant.
- Pause/hold differs clearly from stop.
- Stop differs clearly from emergency stop.
- “Command requested” is differentiated from “command completed.”
- UI remains responsive during controller operations.
- Double activation is prevented where the first activation is pending.
- Progress is shown for operations that take perceptible time.
- Connection loss is immediately visible and has defined behavior. citeturn233326search2turn911955search6

### Alarms and errors

- Alarms are reserved for conditions requiring operator response.
- Warnings, events and prompts are not all mislabeled as alarms.
- Alarm priority has defined semantics.
- Alarm text says what happened and where.
- Recovery/action guidance is available.
- Technical codes are secondary rather than the primary message.
- Alarm acknowledgement is separate from reset.
- Active alarms remain visible while investigating another page.
- Alarm history is searchable/filterable.
- Nuisance and repeated alarms are measured.
- Alarm floods have been considered.
- Alarm state is not encoded by color alone. citeturn696576search6turn696576search2turn373768search8turn911955search3

### Permissions, setup and service

- Operator, setup and service capabilities are explicitly defined.
- Privilege changes are visible.
- Advanced parameters are not mixed into routine screens.
- Machine defaults can be reviewed before applying.
- Backups and restores clearly identify scope.
- Calibration changes show old and new values where possible.
- Firmware/update processes show progress and recovery state.
- A maintenance technician can access diagnostic detail without making the operator screen permanently dense.
- Relevant actions are logged where traceability is useful or required. ISA-101 explicitly includes security and configuration-interface concerns within HMI scope. citeturn696576search4

### Accessibility and localization

- Controls are usable without relying solely on color.
- Text and controls meet an appropriate contrast baseline.
- UI scaling does not destroy layout.
- Status changes can be surfaced to assistive technology if the platform supports it.
- Focus/order is logical for keyboard or alternative input where applicable.
- Labels remain visible rather than disappearing into placeholders.
- Important actions have text labels.
- Translated text has room to expand.
- Right-to-left support has been considered if required.
- Numeric and unit formatting are localization-aware. citeturn233326search0turn233326search2turn234635search3turn508716search9

### Environmental robustness

- Display has been tested under direct/oblique shop lighting.
- Glare has been evaluated at typical standing positions.
- Touch interaction remains usable with realistic contamination.
- Vibration does not make small controls impractical.
- Audible indications remain perceptible against machine noise where they are relied upon.
- Important warnings have a redundant visual channel.
- Viewing angles have been tested.
- The screen is readable from the expected working distance.
- Interaction remains feasible while the operator watches the tool/workpiece rather than staring continuously at the panel. citeturn928847search10turn928847search1turn622917search3

### Safety boundary

- A formal machinery risk assessment exists.
- The UI is not assumed to provide risk reduction merely because it displays a warning.
- Emergency-stop realization follows applicable machinery safety requirements.
- Required guarding/interlocking is outside dependence on ordinary non-safety UI software unless explicitly engineered as a safety-related control function.
- Safety-related control functions are designed/validated under the applicable ISO 13849-1 or IEC 62061 methodology where those standards apply.
- Electrical machine controls consider IEC 60204-1 or relevant national requirements.
- Laser machines consider applicable laser-specific requirements such as ISO 11553-1 and IEC 60825-1.
- Applicable machine-specific Type-C or ANSI B11 standards have been identified for the exact machine.
- Safety-related physical actuator arrangement and indication requirements have been checked against applicable standards such as IEC 61310. citeturn988149search0turn988149search1turn988149search2turn582644search0turn988149search3turn775567search0turn775567search3turn622917search3turn622917search8

The resulting design philosophy is therefore not “make a phone interface for a machine.” It is **build a human-centred machine-control system whose software interaction is as easy to learn as a good mobile interface, whose information hierarchy is as disciplined as a good industrial HMI, whose physical interaction is validated ergonomically on the actual panel, and whose hazard controls remain grounded in machinery-safety engineering rather than UI conventions**. That synthesis is supported collectively by ISO 9241 human-centred design, ISA industrial HMI practice, mobile platform guidance, empirical touchscreen research, mature CNC interfaces and machinery-safety standards. citeturn696576search3turn696576search0turn508716search1turn765946search5turn928847search4turn761942search0turn988149search0