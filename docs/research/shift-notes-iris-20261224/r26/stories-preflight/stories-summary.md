# R26 read-only utility navigation pilot

**5/5 distinct pilot stories passed, 34/34 semantic actions.** 39 actual UI frames plus 5 host setup images, 5 recordings fully decoded, 88 passive fixture queries, zero unexpected. 65.024s browser elapsed including setup and assertions. Nine additional cases staged but not run; Ethernet and Favorites editor remain unavailable in this host preview.

- R26-S1: The help page opens and its contextual-action example says hold 650 ms. The compact text and tiny scroll indicator deserve a readability pass; no gesture shortcut itself was executed.
- R26-S2: The actual viewer opens and says no favorites; it points to Setup → Favorites. This verifies the empty viewer, not the unavailable editor or a populated favorite.
- R26-S3: The console clearly says it is disabled, and Send command is unavailable. The large blank region and small status text could make the reason more prominent; no command was entered or sent.
- R26-S4: The input capability page distinguishes the detected mouse/trackpad from undetected keyboard, touchscreen and buttons. The lower row is only partially visible at this viewport; scrolling/controls themselves were not exercised.
- R26-S5: Denied console still lets the operator reach diagnostics. Host SD is Unknown; network and voltage say No reading, correctly not invented. Those status labels are noticeably small on this wide panel.

[Exact receipt facts](verification.json).
