# Printer and Universal browser corpus

The ni-build browser qualification receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4` returned 201 navigation entries each for Printer and Universal (181 authored routes and 20 shared routes per family) at each of the compact 256×144, round 360×360 and desktop 1280×720 presets. Verified 1,206 initial JPEGs returned. Direct reviews and exact matches are tallied below.

The compilation succeeded. The browser qualifier ran 13,006 checks and reported 18 failures, all in its subsequent representative control-reveal checks. Its other checks and the exhaustive initial capture finished. Affected controls are Switch to coarse on five families' fine-move route, Preset percentages on Laser's Adjust speed, and Off on Marlin's Hotend. Reported visibility leaves about 5–9 display pixels clipped at round, compact or narrow-host sizes. Desktop produced no reveal failure in that sweep. The qualifier exercises representative routes beyond the two families selected for exhaustive capture.

To reproduce the initial run in the documented remote browser qualification, set `INTERFACE_EXHAUSTIVE=1` and `INTERFACE_CORPUS_SKIP=cnc,laser,lathe,marlin,plotter,prusa,smoothie-glcd,universal-large,universal-small` when invoking `web/scripts/interface-redesign-remote.sh` via ni-build. Check the returned browser `report.json` and `visual-audits.json` separately from the dispatcher receipt.

Exact decoded-pixel deduplication by family and geometry gives these review groups.

| Family | Compact unique | Round unique | Desktop unique |
| --- | ---: | ---: | ---: |
| Printer | 159 | 164 | 153 |
| Universal | 199 | 200 | 188 |

Each family has direct visual inspection for the first 30 compact, 24 round and 28 desktop routes. Both home scenes also received compact and round inspection. The original compact JPEGs are 384×217 and the round JPEGs 540×541 because the browser harness scales its preview. These dimensions describe the capture, not the engine viewport.

See the [Printer route inventory](printer.md) and [Universal route inventory](universal.md) for per-screen review links. Compact and round review findings are recorded independently within the same route file.

Exact JPEG equality provided 70 additional route/geometry reviews in Printer and one in Universal from directly inspected frames. Each reuse links from the receiving route to its inspected image evidence. The links apply to the captured initial view only.
