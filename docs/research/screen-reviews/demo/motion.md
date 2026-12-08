# Printer demo — Motion

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/motion.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `c3bef6832cdfd5bba305d4690d2fd188001305a822bc443159d41ddff278f252`.

Both editable numeric values touch the upper-left borders. The captions, units and Move axes action are readable.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The first numeric field is partly visible below the labels. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `b102feb1d335bb2615f821064a45999368a735618fcad349bc6ac76baebb3d6a`.

## Small-round numeric clipping found

At 240 × 240 round, Chromium shows the 1000 mm/s² acceleration value as “100”. The number input has 68 px of client width while its scroll width is 78 px; the 150 mm/s field also overflows by 1 px in this font and theme. The source at this finding is SHA-256 `11376befdb161ee98832d69a3f9aa607eea028a5efa40e3e30589f4d31da05d4`. The focused geometry regression reproduced the 70 px field. An initial 86 px candidate still clipped the value because the browser reserved additional input space; The revised 94 px fields now show all four digits at 240 × 240: the browser reports 92 px client width and 92 px scroll width, and the painted frame reads 1000. At 160 × 160 both inputs also have no browser text overflow, although the second starts below the scroll edge. A button-focus Chromium replay at 160 × 160 scrolled the acceleration field into view and painted all four digits (PNG SHA-256 `9e0b2206a006905dea7cc0ff087a278bc690d795a8f6a438c3e6fd414adca00c`); both input scroll widths equal their 92 px client widths. The subsequent engine regression found 1.25 px of the focused control clipped at the 160-pixel round edge, despite the digits being visible; the row is being narrowed and must be retested. Other themes and physical acceptance remain open. The 240-pixel corrected PNG SHA-256 is `e69e29c46eb500aca64caf4dd24627940a8035abf047b2a04d739f9c68df1a9d`.

The earlier candidate source SHA-256 is `48b315c81eafe03ebf34489c0b2c07e3c0d1cfb31e44dd96227ed4b61f97d91c`. Fresh Chromium captures at 256 × 144 and 360 × 360 match the prior pixels for both menu and history return variants. The 240-pixel corrected frame and the 160-pixel initial frame have SHA-256 `e69e29c46eb500aca64caf4dd24627940a8035abf047b2a04d739f9c68df1a9d` and `5024d28b3586762d8d60ab1a5d83e6a2ee89199a36fd429de67df773a9a950a9`, respectively.

The subsequent narrowed row fixes the focused-edge clipping: the current source SHA-256 is `cae39499f0776e83ff0663a3cb955c67c3703c6be8476a456784b8ad915ede3f`. The 160 × 160 Chromium focus frame shows the full acceleration value and unit (PNG SHA-256 `c6b5504d3aacfbeb1b3de6464e7f8b5445e70281f1b622894d85fa41092a2802`). The focused geometry regression passed with 49 cases and 861 assertions; other themes and physical input remain unverified.

After that check, the source changed again: the compact acceleration field now uses the shorter accessible label “Accel mm/s²” with its expanded description. The earlier capture and test result remain evidence for the earlier source only. The geometry tests now accept the updated label and must pass against the current source before this check can be considered current.
