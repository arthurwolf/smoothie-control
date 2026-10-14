# Comparative synthesis of machine control-panel navigation (PROVISIONAL)

Status: provisional. Generated 2026-10-13 from the local corpus in this folder. The corpus is broad but shallow in places: 1 of 56 records is `complete`, 50 are `partial`, 5 are `blocked`. Every number below is computed from `data/*.json`, `coverage.json`, `inventory.json` and `verification/*`; findings about "navigation" describe only what the mapped screens and transitions show, not whole products.

## 1. Method

- Shared evidence schema (`SCHEMA.md`): per interface a graph of screens (with image, labels, evidence) and transitions (from, to, action label, input, type deeper/return/lateral/modal, conditions, evidence).
- Parallel workers with disjoint interface ownership; central merge (`tools/merge.ts`), deduplication by `dedup_key`, an independent opus spot check of 10 interfaces (`verification/spot-check-1.md`) and an automated quote audit (`tools/audit-quotes.ts`, `verification/quote-audit.*`).
- Rules: no Back or hidden route inferred because it is conventional; inferred edges carry `INFERRED:` in their conditions; screens without usable imagery are marked `missing` and the interface stays `partial`; reconstructions are labelled as such.
- Network access respected robots.txt and per-host spacing; blocked hosts were recorded, not bypassed. No downloaded code was executed.

## 2. Corpus and sampling

| Measure | Value |
|---|---|
| Records | 56 (51 mapped graphs + 5 blocked, coverage-only) |
| Status | 1 complete, 50 partial, 5 blocked |
| Form (mapped) | 46 physical panels, 5 desktop (target ~90/10: met) |
| Era (mapped, by interface/version date) | pre-2000: 6 (11.8%), 2000-2010: 7 (13.7%), post-2010: 35 (68.6%), unknown: 3 (target 10/10/80; post-2010 is under-represented and pre-2000 slightly over) |
| Machine types (mapped) | FDM 16, mills 15, lasers 6, lathes 5, pick-and-place 3, other CNC 3, resin 2, plasma 1 |
| Graph size | 1058 screens, 1948 transitions |
| Screen imagery | 583 screenshots, 283 labelled reconstructions, 24 photos, 168 missing (16%) |
| Transition types | 830 deeper, 669 return, 302 lateral, 147 modal |
| Sources | 580 inventory records: 576 downloaded (688 MB, checksummed), 3 link-only, 1 blocked |

Deviations: 51 mapped graphs meets "at least 50" only as partial maps; it does not meet 50 complete. Three interfaces have an unestablished year (Ruida panel, Epilog Zing keypad, ICT N6 software), so they sit outside the era buckets. The ICT N6 record may overlap the NeoDen 4 software (identity note in its record). The Ruida documents describe RDC644XG, not the RDC6445G in the id. Several interfaces share a firmware family (Marlin, Klipper, Prusa MK3/MK4, Bambu X1C/A1, Qidi Q1/Q2) but were kept separate because their documented screens differ.

Blocked (no permitted primary operation manual found): Fanuc 0i-MC, Haas 2000s control, Mazak Matrix/Nexus, Mitsubishi Meldas M64, Siemens 802D (substituted by the 802SC record).

## 3. Verification status

- Merge: 0 integrity problems (inventory files, bytes, sha256; evidence source ids and locators; images; dangling transitions).
- Viewer: 31/31 checks pass at 1440 px and 390 px (`verification/viewer-check.json`, screenshots alongside). Large graphs (40-60 screens) are small at Fit and need zoom.
- Quote audit after repairs: 3698 evidence entries with quotes; 3250 found on the cited page, 47 on another page, 134 not found, 267 unverifiable; 181 mismatches (4.9%), down from 318 of 2656 (12%) before the repair round. Remaining mismatches concentrate in code-derived quotes (Bambu X1C, Smoothieware GLCD, Marlin, Klipper LCD) and screenshot-annotation text (Qidi) that cannot appear in page text. Even the one `complete` record (Klipper LCD) has 18 flagged quotes that should be reviewed before relying on its status.
- Independent spot check: 7 of 10 sampled interfaces rated reliable; the defects found (off-by-one pages, invented returns, wrong Marlin order, Bambu labels) were repaired and re-checked only by the repair workers themselves, not by a second independent reviewer.
- Inference load: the Bambu X1C and A1 graphs carry 90 and 68 inferred transitions (of 105 and 82). Their navigation statistics below are therefore weak.

## 4. Navigation families observed (derived from the data)

The families come from how mapped interfaces combine input, persistent structure and edge mix; they were not fixed in advance.

### Family A: mode keys plus soft-key rows (controller-style)
Interfaces: Fanuc 20-TA and 30i, Siemens 810T/840C/802SC/808D/Sinumerik One, Heidenhain TNC 426/iTNC530/TNC640, Mazak T32B, Bridgeport DX32, ProtoTRAK SMX, Hurco WinMax, Haas NGC, Centroid Acorn, Universal VLS and Trotec keypads.
Observations: input is almost entirely physical buttons; depth up to 4-5; a fixed set of mode/area keys moves laterally and a row of context soft keys changes meaning per screen (deeper). Return behaviour is often generic (Fanuc: one "return menu key" rule cited for 44 returns) rather than per-screen. Highest share of missing imagery (older and Siemens/Haas/Hurco sources are text-heavy).

### Family B: encoder and list-menu trees (printer LCD style)
Interfaces: Prusa MK3S and MK4, Marlin RepRapDiscount FGSC, Smoothieware GLCD, Creality Ender 3 V2, Ultimaker 2, MakerBot Replicator 2, Klipper LCD menu.
Observations: single input (rotary encoder, sometimes plus buttons) driving a scrolled list; near-pure trees (Prusa MK4: 60 of 61 edges deeper, depth 5; MK3S 31 of 34); returns are an explicit Back row or long press (Smoothieware 40 of 60 edges are returns; Klipper 62 of 99). Strong status/info screen at the root with a click to open the menu. Conditional items (SD card, printing state) change the list.

### Family C: touch home with tabs or tiles
Interfaces: Bambu X1C/A1, Qidi Q1 Pro/Q2, KlipperScreen, Duet PanelDue, Prusa SL1, Anycubic Photon, Ultimaker S5, Snapmaker 2, Tormach PathPilot, MASSO G3, Epilog touch panel 2025, Hypertherm Edge Connect, BTT TFT35, FluidNC pendant.
Observations: touch input; persistent tab or home bar yields many lateral edges (Tormach 54 of 67, MASSO 30 of 46, Qidi Q2 13 of 17); deeper drills use back arrows (Bambu A1 reaches depth 8, though largely inferred). KlipperScreen shows the many-panel variant (53 screens, 226 transitions, 130 returns).

### Family D: desktop workspaces
Interfaces: Mach3, LinuxCNC AXIS, OpenPnP, ICT N6/NeoDen software, NeoDen 7 (PC-style touch UI).
Observations: input is mouse/keyboard and mostly "unspecified" in sources; navigation is tabs, panes and modal dialogs (modal edges 12 of 25 for NeoDen 7); shallow depth (2-4) but wide screens with many simultaneous controls.

## 5. Comparison

| Dimension | A: mode + soft keys | B: encoder list | C: touch tabs/tiles | D: desktop workspace |
|---|---|---|---|---|
| Depth (mapped) | 2-5 | 3-5 | 1-5 (8 inferred) | 2-4 |
| Information density per screen | High (many fields, status lines) | Low (one list, few rows) | Medium | Highest |
| Task organisation | By machine mode (edit, MDI, auto, offsets) | By action menu (Prepare, Control, Tune) | By task tiles/tabs | By panel/window |
| Input compatibility | Physical keys; touch absent or added later | Encoder/buttons; touch poor | Touch; encoder/button needs focus model | Pointer + keyboard |
| Settings access | Deep, often protected tabs | Menu tree, shallow-ish | Settings tab with sub-lists | Dialogs/tabs |
| Return behaviour | Generic menu key / mode keys | Explicit Back row, long press | Back arrow, tab switch | Close/Cancel dialogs |
| Machine-state effects | Recorded only as per-transition conditions; not systematically captured, so no family-level claim | same | same | same |

Limits of this table: it summarizes partial graphs with 16% missing visuals and heavy variance in how fully each source documents deeper levels. It does not measure usability.

## 6. Limitations

- Only one record is complete and it is code-defined; no vendor manual-defined interface reached complete because of undocumented screens, missing visuals or unestablished versions.
- Many sources are third-party or archived copies of vendor manuals; machine installation specifics are unverified where a manual is controller-generic.
- Era balance and several claims rest on year inference from document dates; three years are unknown.
- Visual coverage depends on 283 reconstructions that state their own uncertainty; they are not observations.
- Quote verification was automated and text-based; figure-based claims (soft-key names, icons) rest on reading images and remain a risk.
- The independent check covered 10 of 51 interfaces. Repair rounds were checked by the repair workers and the audit tool only.

## 7. Recommended selectable navigation structures (recommendations, not findings)

These follow from the families, for a SD-YAML panel framework that must work across touch, encoder, buttons and joystick.

1. **Focus-ring tree (encoder-first).** Single list or card focus moved by encoder, joystick or touch; explicit Back item plus Home. Evidence: Family B has the most predictable depth and returns and works with the smallest input set; touch can map to the same focus model. Trade-off: slow for wide settings sets.
2. **Mode strip with context keys (controller-style).** A fixed row of mode areas plus per-screen soft actions bound to physical buttons or touch regions. Evidence: Family A, which suits machines with distinct operating modes and shortcut-heavy users. Trade-off: needs a clear generic return rule; the corpus shows ambiguity where this is left implicit.
3. **Task tiles with persistent tab bar (touch-first).** Home tiles plus a persistent bar for lateral switching and a back arrow for drills. Evidence: Family C, strongest for touch and for dense status such as temperatures, jobs and sheets. Trade-off: needs encoder focus support and gets small on round or tiny panels.

Desktop workspaces (Family D) inform the browser runtime's large-screen layout but are not a recommended panel structure by themselves.

## 8. Next resumable steps

1. Replace missing and placeholder visuals (168 nodes) with permitted screenshots or code-derived reconstructions; priority: Haas, Hurco, Fanuc 20-TA, Siemens 808D, Centroid, Hypertherm, FluidNC.
2. Fetch the remaining pinned sources for Duet PanelDue and BTT TFT35 (menus, popups, keyboard) and re-assess for complete.
3. Run a second independent spot check across at least 15 interfaces including the repaired ones, and review the 181 remaining quote mismatches (start with Bambu X1C, Klipper LCD, Smoothieware GLCD, Marlin, Qidi).
4. Resolve identity and year gaps (Ruida RDC6445G vs RDC644XG, ICT N6 vs NeoDen 4, Epilog Zing, Prusa MK4 year).
5. Add pre-2000 and 2000-2010 interfaces with image-rich manuals to rebalance post-2010 share; revisit the five blocked controllers via permitted sources.
6. Review viewer readability for 40-60 screen graphs.
