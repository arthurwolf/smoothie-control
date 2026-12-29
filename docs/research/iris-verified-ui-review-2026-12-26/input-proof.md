# IN1 — Compact Input choice labels
2026-12-26 23:49 CET. **Isolated candidate visually verified for the narrow problem; ready for review, not deployed.**

On the tall 172×640 panel, the selected [Auto] label split across two lines,
leaving a lonely closing bracket. The repair retains the bracket and selected
state, the existing per-device status, disabled reason, accessibility label,
control dimensions and actions. Only the compact ≤319-width variant gets
21 explicit horizontal inset / font-size changes for its seven Auto/On/Off
rows. All other responsive variants remain unchanged.

## IN2 — Actual tall-panel before and after
Original baseline at
/media/arthur/tmp/iris-control-r5-input-wrap-paired-browser-20261226/out/evidence-before/laser-gesture-inputs-portrait-04.png
SHA 1f137cd560555a9c8f4b468386e546d9279351b12f2b516cff9125ea0a3074d2.
After out/evidence-after/laser-gesture-inputs-portrait-04.png
SHA b76a457b2006f98893f237ffc5027b475a5769481f98f0b0e3a0e6136d54cf51.

Actual screenshots manually visually inspected. Six on-screen Auto labels
went from two lines to one; the seventh offscreen DOM label also measured
one line, not claimed visible. Before keyboard label fragments 52.84+7.77px
exceeded actual button 55.96px width. After one 53.04px text rectangle in the
same exact 55.96×42.5px button. Other text and controls remain readable;
selected bracket remains explicit. No preference edits.

## IN3 — Actual 256×144 control geometry
Before /media/arthur/tmp/iris-control-r5-input-wrap-paired-browser-20261226/out/evidence-before/laser-inputs-144p-04.png
SHA 36a0f960d09d31f077058f54ae2f8aa2998ed4a27f43f8d2dfff54f4e7275d8d.
After out/evidence-after/laser-inputs-144p-04.png
SHA 0370d1f8193bdae8f11878ef6e6c5a793a1272b3dfacf5a9f664fb9ba7152052.
Already one line before; remains one line after, same 121.01×60px hit
rectangle. Keyboard choice text advance 85.57→74.88px (~12.5% smaller),
still readable in actual capture. This is a real tradeoff: fixed 14px reduces
label size even at compact widths where 16px already fits. The user can
prefer this consistent compact label scale or a separate narrower/adaptive
variant; no broad promotion without review. The 320-width control was
unchanged in pure Wasm. Other six 144p rows are offscreen; their measured
DOM text remains single-line, not claimed visible.

## IN4 — Failed approach retained, actual evidence
Padding-only candidate e6cfc24dd605a1e4782d1b7934be68033b18a60f25617b7217c63148b62c9f68
retained old bracket semantically. It passed 29 Wasm tests but the actual
four before/after browser journeys showed the tall wrap unchanged: both
fragments larger than whole button. Job 02d4e9bfc5114ae98b8b54d1b9ce9de4,
receipt c29821cb61261fb264b82337b4c07b5cacb407d9ae0860974b56676f47194c63,
123 inputs44 outputs exact, no live mutation. That visual candidate is
rejected, not counted as improvement. Full prior captures retained.

Earlier build job fef40bb4ac0146fa8b3f3e507cdfbd99 transport lost stdout;
exact remote receipt SHA5b1082cb6003c1ff2ddb4d11785011812fcf4227e961d3090c715a1df2e08fb1
reported error75 Broken pipe despite remote logs showing tests and Vite
completion. No qualified artifact, no manual copying/release. A fresh
identical guarded attempt was already admitted before defer instruction
arrived, completed exact job3e9d490d7a924db1949bb2903d64eca1 receipt
3fc637b2f69ffe27b057df3d23802d4f8be4ad4dd917d46393f33992fd684bb1 with
4393 inputs10 outputs exact, 29/29 tests. This exact transport comparison
was shared with the infrastructure owner. No third retry.

## IN5 — Final candidate verification
Original source SHA7c5b7d6ade0ce3dc99a390dc0636725e079fd9a1d2d1a37c193de7fc9b5b3,
final private source d6fd66bb71eb4be99e70a95cfca1827f60b036d24a16cdd391b50fa302cb9fdd.
Guarded build3741e65e995d408292351901110a9048 exit0 66.205s, receipt
46f66fb637dc602c784061d427f917ee9ba78ef12bbfd3193397f09fc7c5c702,
4393 exact source inputs10 exact artifacts, cleanup verified.
29/29 tests, 3016 assertions including 12 new viewport×mode comparisons
(172,256,319,320 × Auto/Forced on/Forced off). The pure renderer checks
all 21 choices per scene, labels and current selection, accessibility,
unchanged hit/clip geometry, no emitted machine_request/setting_write.
17 existing source fixture tests also pass, no physical device or settings
affected. Browser typecheck and Vite passed without rebuilding native modules.
Harness archive SHA451e3343806fc1558bf59abf11aa2c284e930856c0be98c68805641e8b1276b8.

Final actual after browser job351465ee67d349cd8e07db25d2664e90 exit0
38.0755s, receipt 8cbe19f96fa129f960aedbcd7e38eb255e40a5487fdf6394d586ed004c3400b2,
121 exact inputs22 outputs, cleanup verified. Both after journeys complete
back home, 16 real screenshots+2 videos, 37 allowlisted observation queries,
no external traffic or machine requests, no errors. Matched baseline actual
earlier two original runs (same runner, exact screen route, 37 queries).
No redundant original runs for final correction. All results and DOM geometry
in out/evidence-after/results.json SHA088557a5efbdb2e0c2e3324f6b69882db0add894d83c99b91fce3800df893f0a.
No live source, golden, equipment, preferences or shared workflow promotion.
