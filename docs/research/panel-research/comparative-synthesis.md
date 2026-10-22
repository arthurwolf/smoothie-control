# Comparative synthesis of machine control-panel navigation

## Current corpus reconciliation — 2026-10-22

The current source corpus contains **83 mapped graphs, 2,102 screen records and 3,734 transitions**. The explorer generator now includes the previously omitted Brother PR1000e and WAZER graphs and refreshes five stale graph projections. This is a correction to the explorer's coverage, not evidence that the source panels have been fully documented or physically tested.

The coverage ledger contains **85 records: 1 complete, 80 partial, 2 blocked and 2 discovered**. The two discovered records are Brother and WAZER: their graphs exist, but their authored coverage reviews are missing. They have not been promoted to partial or complete. The two blocked records remain separate from mapped graphs.

Current imagery comprises 1,491 screenshots/crops, 557 labelled reconstructions and 54 photos. The mapped set contains 77 physical-panel references and 6 desktop interfaces. These are documentary records, not installed Smoothie interface packages.

The focused generator regression passes, and an independent isolated regeneration matches all 83 source graphs. All 3,153 named local thumbnail, source, extra-source and screen-image references exist. Explorer-only generation preserves the source inventory ledger. The I.C.T N6 identity-metadata correction has now refreshed its canonical projection: all 83 bundled graph objects and the index match current sources. Its 27 screen objects and 39 transitions are preserved. Full-corpus rendered acceptance remains unverified.

The dated third-round synthesis below is retained as a historical snapshot. Its 81-graph counts, quote audits and browser spot checks must not be read as qualification of the current 83-graph corpus. Task classifications, usage estimates and importance scores are separate consumers and are not validated merely by restoring explorer parity.

## Historical third-round snapshot — 2026-10-15

Status: third research round, still not exhaustive. Generated 2026-10-15 from the local corpus in this folder. 83 interface records exist: 81 mapped graphs and 2 coverage-only blocked records. Of these, 1 is `complete` (Klipper LCD menu config, which is code-defined), 80 are `partial` and 2 are `blocked`. Every number below is computed from `data/*.json`, `coverage.json`, `inventory.json` and `verification/*`. Findings about navigation describe only what the mapped screens and transitions show, not whole products. "Partial" means documented depth, labels or versions are still unmapped; nothing here claims 50 interfaces are fully mapped.

## 1. Method

- Shared evidence schema (`SCHEMA.md`): per interface a graph of screens (image, labels, evidence) and transitions (from, to, action label, input, type deeper/return/lateral/modal, conditions, evidence).
- Parallel workers with disjoint interface ownership, central merge and deduplication (`tools/merge.ts`, `dedup_key`), two independent spot checks by a read-only reviewer and an automated quote audit (`tools/audit-quotes.ts`).
- Rules: no Back or hidden route inferred because it is conventional; non-evidenced routes carry `INFERRED:` in their conditions; screens without real imagery use labelled reconstructions built only from documented labels, geometry and source code; reconstructions are never presented as observations.
- Network access respected robots.txt and per-host spacing. Blocked or anti-bot hosts were recorded, not bypassed (Haas site, Hypertherm site, Prusa handbook PDF via robots.txt, manualmachine.com, bitsavers). No downloaded code was executed.

## 2. Corpus and sampling

| Measure | Value |
|---|---|
| Records | 83 (81 mapped graphs, 2 blocked coverage-only) |
| Status | 1 complete, 80 partial, 2 blocked |
| Form (mapped) | 75 physical panels (92.6%), 6 desktop (7.4%); target ~90/10 met |
| Era (mapped, by dated interface/version) | pre-2000 12 (14.8%), 2000-2010 20 (24.7%), post-2010 46 (56.8%), unknown 3 (3.7%: Epilog Eclipse, Fanuc 0i-MC, Smoothieware GLCD); target 10/10/80: older eras remain over-represented, post-2010 under-represented |
| Machine types (mapped) | mills 25, FDM 21, lasers 9 (+1 laser engraver), lathes 7 (+1 lathe/machining center), other CNC 6, pick-and-place 3, resin 3, plasma 2, router 1, other 2 |
| Graph size | 2077 screens, 3704 transitions |
| Screen imagery | 1473 screenshots/crops (70.9%), 550 labelled reconstructions (26.5%), 54 photos (2.6%), 0 missing |
| Transition types | 1459 deeper, 1193 return, 762 lateral, 290 modal; 568 (15.3%) carry `INFERRED:` |
| Sources | 1241 inventory records, 1235 downloaded (1164 MB, sha256 checked), 3 link-only, 2 failed, 1 blocked |

Distinct interfaces: 83 records meet "at least 50 distinct" as mapped or documented interfaces, but not as 50 complete. Near-duplicates were kept separate only where their documented screens differ (Ruida RDC6445G vs RDC644XG, Epilog Zing/Mini-Helix/Legend/Eclipse/touch panel, three Sinumerik 840D HMI records for Advanced, ShopMill and Embedded, Flashforge Adventurer 5M Pro vs AD5X, Marlin/Klipper/Prusa/Bambu/Qidi/Elegoo firmware families). Reviewers should treat these clusters as one controller family each when counting independent designs.

Era sampling is by interface or version date and excludes one undated Epilog Eclipse panel. Three weak year bases remain (PDF CreationDate only): Ruida RDC6445G (2025), ICT N6 (2023), Epilog Zing (2016). Prusa MK3S has year null because its only dated evidence is a firmware build date (2021-05-06); its era stays post-2010. Prusa MK4's year is 2023 from the MK4-v4.5.4 GitHub release.

Blocked after a documented retry: Mazak Matrix/Nexus (the manual appears only on login-gated or robots-disallowed hosts) and the Haas 2000s control (its content is covered by the Haas VF classic 2005 record, so this id is an explained duplicate). Three formerly blocked controllers now have partial records built from substitutes: Siemens 802D (Chinese 2003 manual), Fanuc 0i-MC (record uses the Beijing-Fanuc 0i-MA manual, a stated substitution; year and era unknown) and Mitsubishi Meldas M64 (M60/60S family manual, screens are family-wide; the edition date 2004-02 appears on PDF p.488).

## 3. Identity and year gaps (closed or still open)

- Ruida: the earlier record mixed up two controllers. `laser-ruida-rdc6445g-panel` is now built from the genuine RDC6445G/S manual (firmware strings RDC-V15.01.00 / HMI-V10.00.00); `laser-ruida-rdc644xg-panel` is a separate RDC644XG record (manual V1.3, PDF metadata 2020-01-07). Both years are weak.
- ICT N6: the document is NeoDen 4 software re-badged, not a duplicate of NeoDen 7; recorded with dedup key `neoden4-software-ict-n6`; year weak.
- Epilog Zing: identified as Zing 16/24 (template text "Mini and Helix"); year weak.
- Prusa MK4: year 2023 from the GitHub release tag.
- Still open: the weak PDF-CreationDate years above, the Eclipse undated panel, and the Prusa MK3S year.

## 4. Verification status

- Merge: 0 integrity problems over 83 records. Viewer: 31/31 checks pass at 1440 px and 390 px.
- Quote audit (final, 81 ids, generated after the last data change): 9151 evidence entries, 8112 with a quote; 7204 found on the cited page/line/section (OCR-only matches included), 30 found on another page, 10 not found, 398 unverifiable (image-only or too short), 29 fuzzy. That is 40 mismatches (0.5% of quoted entries), 0 source or checksum issues. The label check was extended (OCR sidecars, softkey normalization, reason classes) and now flags 822 action labels instead of about 2190 (all 81 ids; 0 genuinely absent in the ids worked on, the rest being descriptions of events rather than printed labels, labels visible only in figures, code constants or labels found in uncited sources); for the 15 most-flagged ids the remaining flags are mostly descriptions rather than labels or labels visible only in figures (`verification/label-audit.md`).
- Second independent spot check (`verification/spot-check-2.md`): 18 interfaces, 144 screens and 146 transitions sampled, 45 defects. 2 reliable, 12 minor-defects, 4 unreliable (TNC640, Duet PanelDue, MillPlus 1998, Prusa MK3S). Fixes were applied by separate workers and each reported its checks, but those fixes were not re-reviewed by a third independent reviewer. BTT TFT35 was downgraded from complete to partial. Residual known issues: Roland GX-24 has many empty quote fields (the evidence is a figure description stored in `note`), Bambu X1C and A1 still carry 90 and 68 inferred transitions, and one Bambu back-arrow route is figure-only.
- Third independent spot check (`verification/spot-check-3.md`): 16 interfaces re-verified read-only (11 repaired after check 2, the extended Siemens 808D and four new ones). Result: 14 minor-defects, 2 unreliable (Duet PanelDue and MillPlus), 37 defects of which 3 major. All five round-2 majors held. The 3 new majors (Duet t070-t073 and MillPlus t64/t76 return or exit routes without an INFERRED flag or exact citation) were then fixed by a worker; those fixes, and the other minor defects of check 3, were not re-reviewed independently. Release pages for Duet, Marlin FGSC and BTT are now saved sources. A fourth read-only review (`verification/spot-check-4.md`) confirmed all 16 named fixes (Duet and MillPlus now minor-defects, Marlin FGSC and Meldas M64 reliable), sampled 25 changed labels (18 ok, 6 minor, 1 major) and found one major (LinuxCNC AXIS t015, now flagged INFERRED) plus minor slips; every item it listed was then fixed. A fifth read-only review (`verification/spot-check-5.md`) re-checked those fixes: 18 entries (11 ok, 7 minor, 0 major) plus a 10-edge random sample (8 ok, 2 minor); its 10 minor defects were fixed afterwards (LinuxCNC t015 edge removed, GLCD year set to null) and that last round is not re-reviewed.
- Sixth independent spot check (`verification/spot-check-6.md`): 9 of 10 fixes from check 5 hold, with 1 minor defect plus 3 minor leftovers and 0 major; the leftovers were fixed afterwards and not re-reviewed.
- Reconstructions: 550 screens (26.5%) use faithful but labelled reconstructions, concentrated in code-derived UIs (BTT TFT35 about 110, Duet PanelDue 28, FluidNC 8), Stratasys 36, Haas 6, Hurco 6, Centroid 6, Hypertherm 3, Prusa MK3S 9 and Mazak 9. They state what is evidenced and what is not and must not be read as observed pixels.

## 5. Navigation families observed (derived from the data)

Families come from how interfaces combine input, persistent structure and edge mix. Edge shares below are percentages of each interface's transitions (deeper/return/lateral/modal) computed from the data.

### A: mode keys plus soft-key rows (controller style)
Interfaces: Fanuc 20-TA and 30i, Siemens 810T/840C/802SC/802D sl/808D/840D (three records)/Sinumerik One/ShopTurn, Heidenhain TNC 426/iTNC530/TNC640/MillPlus, Mazak T32B, Okuma OSP-E100, Haas NGC and VF classic, Hurco WinMax, Bridgeport DX32/EZ-TRAK, ProtoTRAK, Centroid, Fagor 8025T, HP and Mutoh plotter panels, Roland CAMM-1, Epilog and Universal keypads, Ruida.
Observations: physical buttons only; depth 2-8 (Roland 13, Mutoh 13, Epilog Legend 11 are outliers driven by service or diagnostic trees); fixed mode/area keys move laterally (Roland 36%, Mutoh 49%, Epilog Legend 63%, System 3 51% lateral) and context soft keys change meaning per screen (deeper). Return behaviour is often generic (Fanuc: one "return menu key" rule; Siemens 810T has 0% returns and several others are below 20%). The Okuma/Siemens manuals show the same pattern across 1988-2012: mode selector or hardware keys select an area, soft keys select a function, one key (menu return/ESC) steps back. Highest share of reconstructed or crop-limited visuals because manuals show softkey strips rather than full windows.

### B: encoder/button list trees (printer LCD style)
Interfaces: Prusa MK3S and MK4, Marlin FGSC, Smoothieware GLCD, Creality Ender 3 V2, Ultimaker 2, MakerBot Replicator 2, Klipper LCD menu, Stratasys Dimension, Epilog Mini/Helix.
Observations: single encoder or a few buttons driving a scrolled list; near-pure trees (Prusa MK4 98% deeper, depth 5; MK3S 91%); explicit Back row is a large edge class (Smoothieware 67% returns, Klipper 63%, Marlin FGSC 52%). Conditional items (SD card, printing state) change the list. The older Stratasys 2006 panel and the 1993 HP DesignJet quick reference follow the same drill-and-return pattern with LCD softkeys, showing the family predates encoders.

### C: touch home with tabs or tiles
Interfaces: Bambu X1C/A1, Qidi Q1 Pro/Q2, KlipperScreen, Duet PanelDue, Prusa SL1, Anycubic Photon, Ultimaker S5, Snapmaker 2, Tormach PathPilot, MASSO G3, Epilog touch panel, Hypertherm Edge Connect, BTT TFT35, FluidNC pendant.
Observations: a persistent tab or home bar produces many lateral edges (Tormach 81%, MASSO 65%, Qidi Q2 76%) in flatter graphs (depth 2-3); drill-down designs return via back arrows (Bambu A1 reaches depth 8 but most of its edges are inferred). Modal share is high for Duet PanelDue (36%) and BTT TFT35 (15%) because confirmation, keyboard and popups are separate screens. KlipperScreen is the many-panel variant (53 screens, 226 transitions).

### D: desktop workspaces
Interfaces: Mach3, LinuxCNC AXIS, OpenPnP, ICT N6/NeoDen 4 software, NeoDen 7 (PC-style touch UI), Universal UCP.
Observations: input is mouse and keyboard and mostly unspecified in sources; navigation is tabs, panes and modal dialogs (NeoDen 7 48% modal, LinuxCNC 5 of 18, ~28%); shallow depth (2-4), wide screens, dense simultaneous controls.

## 6. Comparison

| Dimension | A: mode + soft keys | B: encoder list | C: touch tabs/tiles | D: desktop workspace |
|---|---|---|---|---|
| Depth (mapped) | 2-8, outliers 11-13 | 3-5 | 1-3 (8 inferred) | 2-4 |
| Information density per screen | High (many fields, status lines) | Low (one list, few rows) | Medium | Highest |
| Task organisation | By machine mode (edit, MDI, auto, offsets) | By action menu (Prepare, Control, Tune) | By task tiles/tabs | By panel/window |
| Input compatibility | Physical keys; touch absent or added later | Encoder/buttons; touch poor | Touch; encoder/button needs a focus model | Pointer + keyboard |
| Settings access | Deep, often protected tabs | Menu tree, shallow-ish | Settings tab with sub-lists | Dialogs/tabs |
| Return behaviour | Generic menu key / mode keys, often implicit | Explicit Back row, long press | Back arrow, tab switch | Close/Cancel dialogs |
| Era footprint in corpus | 1986-2025 (the dominant pre-2010 style) | 2005-2024 | 2012-2025 | 2000-2025 |

Limits: the table summarizes partial graphs with varying documentation depth. Pre-2000 graphs rely on scanned manuals whose figure coverage differs, and reconstructed visuals say nothing about real appearance. It does not measure usability or machine-state effects, which were not captured systematically.

## 7. What the extra pre-2010 data changes

- Family A is older and broader than the first round suggested: 31 of the 81 mapped graphs are pre-2010 and the vast majority are keys plus soft keys on CRT/LCD panels, from the 1986 HP 7570A LED panel and 1988 Sinumerik System 3 to 2009 Sinumerik 802D sl.
- Lateral mode switching is the norm in old controller panels (HP 7570A 48%, System 3 51%, Mutoh 49%, Okuma 49%) while newer printer menus are trees; touch panels re-introduce lateral switching through persistent tab bars.
- Long-lived structural conventions: a mode selector, a soft-key row whose meaning changes with screen, and a single menu-return key recur across vendors and decades, which supports a layout system with a persistent mode strip and per-screen context keys.
- Service/diagnostic menus produce the deepest outliers (Mutoh, Roland, Epilog Legend) and are usually hidden behind key combinations; a framework should allow depth beyond 5 for service areas without making it part of the main flow.

## 8. Limitations

- Only one record is `complete` and it is code-defined; no vendor-manual interface reached complete because of undocumented screens, unmapped pages (Siemens 808D now has 71 screens but about 40 cycle input screens have no figure in the manual), softkey-only nodes without full windows, or unestablished versions.
- Many sources are third-party or archived copies of vendor manuals; machine-specific installation is unverified where a manual is controller-generic.
- Year and era rest on document dates; the named records above use weak (PDF metadata) or null year bases.
- Visual coverage includes 550 reconstructions; screenshots with provenance are 71%. No real screenshot of BTT TFT35 exists in the pinned repository, so all its images are reconstructions.
- The corpus has more pre-2010 interfaces than the stated target mix (38% instead of 20%) and fewer post-2010 ones (58% instead of 80%); 8 candidate post-2010 interfaces were not added because their manuals sit behind login, anti-bot or robots.txt barriers, are image-free or duplicate existing records (Onefinity, NeoDen YY1, Genmitsu, Langmuir, Raise3D, Sovol, Artillery, Snapmaker J1, Dremel and others).
- Quote verification is text-based; figure-derived claims rest on reading images. Independent spot checks covered 18 interfaces (check 2) and 16 (check 3, 11 overlapping with check 2), so roughly 30 of 81 mapped graphs were sampled by an independent reviewer; sampling covers only a few screens and transitions per interface.
- Mazak Matrix/Nexus and the Haas 2000s control remain blocked; Fanuc 0i-MC, Meldas M64 and Siemens 802D rest on substitute or family-wide manuals. The Carvera controller manual is an image-only PDF, so its labels were read from figures without verbatim quotes.

## 9. Recommended selectable navigation structures (recommendations, not findings)

These follow from the families for an SD-YAML panel framework that must work across touch, encoder, buttons and joystick.

1. **Focus-ring tree (encoder-first).** Single list or card focus moved by encoder, joystick or touch; explicit Back item plus Home. Evidence: Family B has the most predictable depth and returns and works with the smallest input set. Trade-off: slow for wide settings sets.
2. **Mode strip with context keys (controller style).** A fixed row of mode areas plus per-screen soft actions bound to physical buttons or touch regions. Evidence: Family A across 1986-2025, which suits machines with distinct operating modes and shortcut-heavy users. Trade-off: needs a clear generic return rule, since the corpus shows ambiguity where this is left implicit; service trees need depth allowance.
3. **Task tiles with persistent tab bar (touch-first).** Home tiles plus a persistent bar for lateral switching and a back arrow for drills. Evidence: Family C, strongest for touch and for dense status such as temperatures, jobs and sheets. Trade-off: needs encoder focus support and becomes small on round or tiny panels.

Desktop workspaces (Family D) inform the browser runtime's large-screen layout but are not a recommended panel structure by themselves.

## 10. Next resumable steps

1. Map the remaining documented depth for the partial records (Siemens 808D cycle screens, Mazak, Hurco, Haas, Centroid, Hypertherm, BTT TFT35 other sizes), and replace remaining reconstructions where a permitted real screenshot can be found.
2. Independently re-review the check-4 fixes (applied after the fourth review and checked only by their author and the audit tool); the Smoothieware GLCD year 2014 stays an unverified estimate; convert the remaining 822 action-label flags into printed-label evidence where the figure allows.
3. Add more post-2010 small-panel interfaces (target share 80%; currently 58%) and reduce reliance on weak year bases.
4. Revisit Mazak Matrix/Nexus and find a true Fanuc 0i-MC and Meldas M64 manual via permitted sources.
5. Improve the viewer for graphs with 60-100 screens (small at Fit).
