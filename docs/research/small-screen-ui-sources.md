# Small-screen interfaces — research findings and sources

## Conversation coverage

- [Mobile UX Resources](https://chatgpt.com/share/6b0fa64f-10ec-83ea-ba7c-61a2f84652f4) contains a resource survey and an expanded principles guide. The survey covers mobile interaction design, forms and navigation, wearables, embedded human–machine interfaces and examples. The guide adds operating conditions, industrial human factors, design evaluation and framework ideas. The catalog below resolves the source links from both answers in that conversation and includes clearly named books and example collections.
- [Research small screen UI design](https://chatgpt.com/share/6b0fa66b-66f4-83e9-ae43-918eaa2efe2a) launched the industrial-panel research. The share contains the brief and launch notice. The completed [Deep Research export](deep-research-report.md) supplies the findings, bibliography, example layouts and review checklist for this conversation.

The [companion guidance](small-screen-ui-guidance.md) translates the findings into practical design decisions. This inventory records the sources cited or named in the available answers. Inclusion records how the conversation used a source, without implying a fresh review of every book, report or standard.

## Findings and applicability

| Area | Finding | Use on a Smoothie Control panel |
| --- | --- | --- |
| Information architecture | Familiar task groupings and visible destinations improve wayfinding. Depth, number of choices and screen space trade off. | Put routine jobs up front, keep stable destinations and restore browsing context after a detail view. |
| Screen composition | Hierarchy and proximity direct attention. Exact measurements, comparisons, trends and warnings call for different representations. | Design around the operator's next decision. Show units, actual and target values, and the conditions that make data meaningful. |
| Workflows and entry | Relevant questions, review before commitment, defaults and selection can reduce rework and typing. | Check prerequisites early, preserve drafts, show bounds and offer precise input where the task requires it. |
| Small displays | A short glance and a physical input sequence are different constraints from a narrow browser viewport. | Prioritize the primary task on round and short panels. Verify touch spacing, focus and reach by input method. |
| Feedback and recovery | Early acknowledgment and a distinct outcome make asynchronous work understandable. | Show pending and uncertain states, preserve relevant context on failure, and read back ambiguous outcomes. |
| Industrial human factors | State, authority, freshness and abnormal conditions matter under divided attention. | Preserve critical status while navigating, distinguish unknown from idle and keep alerts actionable. Industrial and aerospace material informs design review without establishing machine safety or compliance. |
| Accessibility | Keyboard or physical focus, contrast and redundant cues support interaction under varied conditions. | Use visible labels, focus and reduced-motion behavior. Compare web and mobile recommendations on their own terms and measure usability on the target panel. |
| Evaluation | Screenshots show composition. Completed tasks reveal navigation, errors, timing and recovery. | Compare end-to-end routes across display variants, input devices and real operating conditions. |

## Where the findings changed project guidance

| Authoring decision | Research basis | Project guidance |
| --- | --- | --- |
| Organize by operator task and restore context after a detour | Nielsen’s heuristics and navigation research, Android navigation patterns | [Screen rules](../screen-design-rules.md) and [navigation](../ui-manual/pages/navigation.md) |
| Use meaningful workflow steps and review consequential choices | GOV.UK form structure and Scottish Government review pattern | [Dialogs](../ui-manual/pages/dialogs.md) and [interface redesign](../implementation/interface-redesign.md) |
| Choose controls by precision and measure the actual touch area | Hoober and Berkman’s interaction patterns, Android target size and Qt’s conditions-of-use guidance | [Input](../ui-manual/pages/input.md), [accessibility](../ui-manual/pages/accessibility.md) and [adaptive display design](../implementation/07-display-design.md) |
| Keep state, authority, freshness and faults legible across routes | NASA crew and display references, ISA-101 and Qt’s embedded guidance | [Machine patterns](../ui-manual/pages/machine-patterns.md) and [status screens](../ui-manual/pages/status-screen.md) |
| Keep ordinary list overflow in one scrollable area | Existing Smoothie Control scroll policy, applied alongside the research on wayfinding and context preservation | [Screen rules](../screen-design-rules.md) and [layout](../ui-manual/pages/layout.md) |

## Books and long-form resources

| Source | What to consult it for |
| --- | --- |
| Steven Hoober and Eric Berkman, [Designing Mobile Interfaces](https://www.oreilly.com/library/view/designing-mobile-interfaces/9781449318451/) and [online companion](https://www.4ourthmobile.com/publications/designing-mobile-interfaces) | Pattern alternatives for display, input, selection, gestures and navigation |
| Jenifer Tidwell, Charles Brewer and Aynne Valencia, [Designing Interfaces, third edition](https://www.oreilly.com/library/view/designing-interfaces-3rd/9781492051954/) | Application structure, layouts, commands, forms and data patterns |
| Theresa Neil, [Mobile Design Pattern Gallery, second edition](https://www.oreilly.com/library/view/mobile-design-pattern/9781449368586/) | Screenshots and alternative approaches to common mobile problems |
| Jakob Nielsen and Raluca Budiu, [Mobile Usability](https://www.nngroup.com/books/mobile-usability/) | Observed mobile usability problems, space constraints and typing |
| Luke Wroblewski, [Mobile First](https://www.lukew.com/resources/mobile_first.asp) | Prioritization, mobile constraints and adaptive organization |
| Steven Hoober, *Touch Design for Mobile Interfaces* and [author's writing index](https://www.4ourthmobile.com/writing) | Reach, accuracy, grip, gesture and placement |
| Don Norman, *The Design of Everyday Things* | Mental models, signifiers, feedback, constraints and mapping |
| Steve Krug, *Don't Make Me Think, Revisited* | Scan-friendly composition and self-explanatory navigation |
| Bill Hollifield and colleagues, *The High Performance HMI Handbook* | Actionable operational overviews, trends and alarm emphasis |
| Nielsen Norman Group, [Mobile Applications and Websites Usability Report](https://www.nngroup.com/reports/mobile-website-and-application-usability/) | Larger research-based mobile guideline and example collection |

## Online guidance and examples

| Source | What to consult it for |
| --- | --- |
| Nielsen Norman Group [Mobile UX Study Guide](https://www.nngroup.com/articles/mobile-ux-study-guide/), [usability heuristics](https://www.nngroup.com/articles/ten-usability-heuristics/), [menu checklist](https://www.nngroup.com/articles/menu-design/) and [mobile navigation study](https://www.nngroup.com/articles/find-navigation-mobile-even-hamburger/) | Visibility, wayfinding, consistency and recovery |
| Jakob Nielsen, [response-time limits](https://www.nngroup.com/articles/response-times-3-important-limits/) | Perceived latency, visible progress and expected feedback |
| Ben Shneiderman, [Eight Golden Rules](https://www.cs.umd.edu/users/ben/goldenrules.html) | Consistency, feedback, closure, reversal and memory burden |
| GOV.UK [pattern catalog](https://design-system.service.gov.uk/patterns/), [form structure](https://www.gov.uk/service-manual/design/form-structure) and [question pages](https://design-system.service.gov.uk/patterns/question-pages/) | Asking only relevant questions, grouping input and sequencing tasks |
| Scottish Government, [Check your answers](https://designsystem.gov.scot/patterns/check-answers) | Review and correction before submitting |
| [UXmatters mobile UX](https://www.uxmatters.com/topics/design/mobile-ux-design/) and [Baymard articles](https://baymard.com/blog) | Mobile touch and display patterns, form entry, search and selection |
| [Laws of UX](https://lawsofux.com/) | Vocabulary for acquisition, choice, grouping, learning and attention |
| Apple [Human Interface Guidelines](https://developer.apple.com/design/human-interface-guidelines/), [layout](https://developer.apple.com/design/human-interface-guidelines/layout), [accessibility](https://developer.apple.com/design/human-interface-guidelines/accessibility) and [watchOS](https://developer.apple.com/design/human-interface-guidelines/designing-for-watchos) | Screen hierarchy, access, short interactions and mixed touch/rotary input |
| Google [Material 3](https://m3.material.io/), [Android layouts and navigation](https://developer.android.com/design/ui/mobile/guides/layout-and-content/layout-and-nav-patterns), [accessibility](https://developer.android.com/design/ui/mobile/guides/foundations/accessibility) and [touch target size](https://support.google.com/accessibility/android/answer/7101858?hl=en) | Adaptive architecture and the distinction between visible icon and hit area |
| Google [Wear OS design](https://developer.android.com/design/ui/wear) and [tile principles](https://developer.android.com/design/ui/wear/guides/m2-5/surfaces/tiles-principles) | Compact glanceable surfaces and short task routes |
| W3C [WCAG 2.2](https://www.w3.org/TR/wcag/) and [quick reference](https://www.w3.org/WAI/WCAG22/quickref/) | Web accessibility criteria and testing references |
| Qt, [Design for the Conditions of Use](https://www.qt.io/software-insights/embedded-ux-design-principles-design-for-the-conditions-of-use) | Physical conditions, reading distance, divided attention, physical inputs and real hardware tests |
| ISA, [ISA-101 standards series](https://www.isa.org/standards-and-publications/isa-standards/isa-101-standards) | Industrial display architecture, operator interaction and lifecycle considerations |
| NASA [Crew Interfaces](https://www.nasa.gov/reference/10-0-crew-interfaces-vol-2/), [Display Standard](https://www.nasa.gov/reference/appendix-f-vol-2/) and [Human Integration Design Handbook](https://www.nasa.gov/human-integration-design-handbook/) | Operational displays, alarm semantics, control mapping and human factors |
| [Mobbin](https://mobbin.com/), [Page Flows](https://pageflows.com/), [UI Patterns](https://ui-patterns.com/) and [Framebin](https://framebin.co/) | Examples to compare. Screenshots and recordings show what a product did, with limited evidence of how well it worked. |

For a pattern investigation, record the task, context, applicable displays and inputs, alternatives, trade-offs, example, implementation needs and usability check. Useful search terms include small-screen wayfinding, focus-based navigation, numeric entry, progressive disclosure, glanceability, mode errors, divided attention and situation awareness.


## Industrial small-screen research findings

| Subject | Findings and project implications |
| --- | --- |
| Evidence and safety | Mobile guidance addresses interaction, ergonomics research addresses actual physical use, and industrial guidance addresses machine awareness and abnormal events. Machine safety functions require their own applicable risk assessment and engineering. Treat panel Stop as an operational request and keep it distinguishable from the machine’s safety-rated emergency stop. |
| Information architecture | Keep a compact shared machine-status region, task-based workspaces, task-specific details and protected service settings. Reserve the smallest layout for current state, critical warnings and immediate work. Larger panels can keep a preview, data and tooling visible together. |
| Touch, legibility and input | Touchable area and separation depend on gloves, posture, vibration and viewing distance. Keep labels, units and digits legible and avoid saturation on normal operation. Bounded numeric editors benefit from exact entry, visible limits, existing/proposed values and validation that preserves drafts. Unusual values need explanation, while unsupported values remain unavailable. |
| Machine state and commands | Represent mode, controller connection, permissions, safety signals and job state independently. Report the lifecycle of the request and prevent duplicate activation while pending. Use a semantic, authoritative state model rather than decoding controller details separately on each screen. |
| Alarms and history | Reserve alarm treatment for conditions needing operator response. Display the condition, affected location, consequence and next action. Preserve active issues while navigating, and distinguish awareness, clearance, reset and restart. History should carry chronology and relevant context for diagnosis. |
| Readiness and job review | Surface prerequisite failures before the final action. Preview the selected job and relevant setup with a route back to fix individual issues. Separate job selection and review from machine operation. Review CNC and laser examples as screen patterns for the relevant machine and controller. |
| Qualification | Test under real operating conditions and with representative operators. Include adverse sequences involving concurrent faults, stale or lost communication, invalid settings and attempted recovery. Measure wrong-control activations, response accuracy, repeat taps and recovery time as well as overall completion. |

Primary entry points for the industrial findings include the [ISA alarm standards](https://www.isa.org/standards-and-publications/isa-standards/isa-18-series-of-standards), [IEC process alarm management](https://webstore.iec.ch/en/publication/65543), [ISO emergency-stop scope](https://www.iso.org/standard/59970.html) and [LinuxCNC interface documentation](https://linuxcnc.org/docs/2.8/html/user/user-intro.html). The process-industry alarm material informs operator presentation and response design. Its use here establishes no machinery compliance claim.

## Deep Research bibliography

The table below indexes every bibliography entry from the export. Editions are as cited in the report. The Markdown export retains citation tokens without their URLs for these entries. Use the complete [export bibliography](deep-research-report.md#extensive-annotated-bibliography) for the individual annotations and the publisher links above for the checked primary entry points.

### Industrial HMI, alarm management, and human factors

- ANSI/ISA-101.01-2015, Human Machine Interfaces for Process Automation Systems
- ISA-TR101.01-2022, HMI Philosophy
- ANSI/ISA-18.2, Management of Alarm Systems for the Process Industries
- IEC 62682:2022, Management of alarm systems for the process industries
- EEMUA 191, Alarm Systems — A Guide to Design, Management and Procurement, 4th ed.
- NAMUR NA102 Alarm Management
- The High Performance HMI Handbook — Hollifield, Oliver, Nimmo, Habibi
- Inductive Automation: High Performance HMI Techniques
- Inductive Automation: Design Like a Pro — Optimizing Your HMI
- Siemens Unified Design Practice
- Siemens HMI Template Suite / UX guidance
- Rockwell Studio 5000 View Designer: HMI screen types
- Rockwell alarm-screen guidance
- ISO 9241-210:2019, Human-centred design for interactive systems
- ISO 9241-110:2020, Interaction principles
- ISO 9241-112:2025, Presentation of information
- ISO 9241-143:2012, Forms
- ISO 9241-171:2025, Software accessibility
- ISO 6385:2016, Ergonomics principles in work-system design
- ISO/TR 22100-3:2016, ergonomic principles in machinery safety

### Machinery and laser safety

- ISO 12100:2010
- ISO 13849-1:2023
- IEC 62061:2021+A1:2024+A2:2026
- ISO 13850:2015
- IEC 60204-1:2016+A1:2021
- IEC 61310-1:2007
- IEC 61310-2:2007
- IEC 61310-3:2007
- IEC 60073:2002
- ANSI B11.19-2019 (R2024)
- ANSI B11.21-2006 (R2020)
- ISO 11553-1:2020
- IEC 60825-1:2014
- ANSI Z136.1-2022
- NFPA 79:2024
- OSHA Machine Guarding eTool

### Mobile, accessibility and general interaction design

- Apple Human Interface Guidelines
- Android accessibility guidance
- Material Design accessibility / spacing guidance
- WCAG 2.2
- WCAG contrast guidance
- WCAG reflow
- WCAG status messages
- GOV.UK Design System — Text Input and Errors
- NN/g Mobile Navigation Patterns
- NN/g Error-Message Guidelines
- NN/g Form Error Guidelines
- NN/g Web Form Design
- Baymard mobile form research

### Touchscreen ergonomics and physical interaction

- Tao et al., Effects of button design characteristics on touchscreen use
- Fitts' law and target size in vibration environments
- Touchscreen operation in vibration environments
- Interface design features under vibration
- Protective gloves and machine control panels
- Sun, Plocher & Qu — smallest comfortable touchscreen button/icon size
- NIST human-factors guidance on display/control design

### CNC and laser interfaces worth studying

- LinuxCNC user interfaces: AXIS, Touchy, GMOCCAPY
- LinuxCNC GMOCCAPY
- LinuxCNC Touchy
- Haas CNC control pendant and display documentation
- Haas alarm/history UI
- Tormach PathPilot
- LightBurn UI documentation

### General interaction-design books

- Designing with the Mind in Mind, 3rd ed., Jeff Johnson
- About Face: The Essentials of Interaction Design, 4th ed.
- Designing Interfaces, 3rd ed.
