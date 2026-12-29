# Four-shift pilots

## Demo guards

Remote Python baseline `1c65a1c4f1cb4bcd917dcb6f8718c519` found 48 authored actions without the expected session guard. Remote check `81c4d408f4ed455ba01a3a139390836e` regenerated 37 screens in isolation. [The authoring check](../../demos/3d-printer/source/check_session.py) found the expected conditions on 30 running controls, nine Resume, nine Start and nine Stop confirmations. It inspects authoring objects before narrow copies. Parsed comparison of the five applied files found 83 changed enable conditions and 20 filament status expressions. The four other generated differences (demo-move-axis, display-settings, fan, speed-flow) include independent control edits and were left untouched.

Remote authoring receipt `43357c0e97c545ddbff57a894e2f36fb` checked 57 guards after fixing the paused Back destination and session-dependent Stop return. The [runtime test](../../packages/core/src/test/241-demo-print-integration.test.ts) uses 480 × 480, a synthetic Bracket session at 0% and 50%, and the real WebAssembly engine with test measurements. Button focus and activation ran Pause → Stop… → Keep job → Back → Home's Paused tile → Resume. Home showed the original file and progress. Touching Finish on a loaded running page opened completion only in running state. In paused and idle states the same centre emitted no read request. Home retained paused identity and progress. Combined with the alarm checks, remote receipt `66cda36ad1fe41b9a1336b85c4a3a799` passed four tests and 544 assertions.

Still open are stale presentation, repeated Back, direct entry on all sizes, double activation, same-name replacement, reload and repeat. Check active file identity and progress after every action.

## Static route inventory

The screen reviewer found 982 documents with 455 aliases and 3,819 roots including defaults. Static paths start at each package entry, follow authored navigation and collapse aliases using the reviewer's graph. This does not evaluate conditions, activation, saved shortcuts or host-injected routes.

| Package | Documents | Reachable routes | Shared among reachable |
|---|---:|---:|---:|
| universal | 89 | 98 | 50 |
| printer | 71 | 84 | 68 |
| cnc | 69 | 80 | 60 |
| plotter | 70 | 80 | 58 |
| laser | 70 | 83 | 57 |
| lathe | 69 | 78 | 46 |
| marlin | 74 | 84 | 69 |
| smoothie-glcd | 74 | 84 | 68 |
| prusa | 73 | 83 | 69 |
| universal-small | 89 | 98 | 10 |
| universal-large | 89 | 98 | 11 |
| 3d-printer | 37 | 40 | 9 |

## Alarm reporting

The first remote transfer refused changing inputs. On a frozen copy the [family generator](../../examples/interface-sets/generate.py) completed under remote receipt `45e4a430037d41d097b9072d024332f4`. Of 1,086 generated files, 957 were YAML. Thirty differed semantically before the alarm edit, including 11 theme files and 19 motion, override, output, babystep and display files. None of these were copied over the working tree.

The [alarm expression](../../examples/interface-sets/design_system.py) previously interpreted an empty message array and valid timestamp as “No alarms reported” even in Alarm. Remote generation `511532f775874b7080ee7aa7a9ada8a9` changed 34 bindings in six files. Parsed comparison to the isolated baseline showed no other differences. Quick status has two separately authored roots. The original source notes remain intact.

Remote WebAssembly check `3c08df1d68214851bcbb7436fbab0c5e` passed three tests with 476 assertions. [Alarm tests](../../packages/core/src/test/206-operator-alarms-integration.test.ts) exercise empty messages in Hold, Alarm and Alarm:1 on shared diagnostics and quick status at 800 × 480, 320 × 240, 172 × 640 and round 360. The overlay appears without a machine request or all-clear text. The existing dialog test covers interruption and focus restoration on the shared diagnostics path using 11 interface identifiers. This does not verify each family entry, overlay contrast, stale telemetry, the underlying text while masked, native rendering or physical input.

## Cancellation

A synthetic controller received `abort` even with no active file on the original TypeScript service (remote receipt `df19a020b22c4252b9c79c997001d42e`). The [browser service](../../packages/machine/src/service.ts) and [native service](../../native/machine/src/machine_service.cpp) now retain a known active path for direct cancellation. Their serializers refuse missing identity and inactive jobs. They compare the path again when dispatching after a pending observation. In the replacement fixture, a queued request for reviewed.nc cannot send an abort after the controller reports replacement.nc, with or without an explicit request path.

Remote machine suite `aee14ff372cf4cf1851470eac752708f` ran `native/machine/tests/run.sh all` on an isolated snapshot. TypeScript passed 166 tests and 739 assertions. The sanitized native service passed 402 checks. Language comparison passed 15 turns and the shared parity suite passed 45 scenarios over 478 turns. This covers the portable service used by firmware, not a target build.

Remote WebAssembly suite `a395469e473e4640b7c993b789a30298` passed 48 tests with 852 assertions including the demo and alarm tests above. [Cancellation review](../../packages/core/src/test/208-operator-cancel-integration.test.ts) tested 11 family identifiers × four viewports, an exact reviewed path and a lost acknowledgement. The second activation emitted no duplicate cancellation. Direct fixtures include sizes outside picker eligibility. Open checks include same-path run replacement, externally reported file provenance, stale replies, elapsed time and connection epoch boundaries, browser and panel input.

## Additional pilots

- Playback and Stop. Remote WebAssembly receipt `251c46ea95bd4ecb83d7b3bef446cd70` passed 284 tests and 5,242 assertions. [Playback](../../packages/core/src/test/222-operator-playback-integration.test.ts) supplied 254 tests of completion freshness, pending, refused, uncertain and acknowledged playback requests and recovery. [Stop](../../packages/core/src/test/220-operator-stop-integration.test.ts) supplied 20 tests of the direct send, including late acknowledgement after denial. Three recovery tests, one toast test and six input tests also passed. This does not establish navigation labels, fixed geometry, physical stop or hold ordering.
- Demo and input. Authoring receipt `dd92bbc15e6343a0957883bd5dfdc4bb` regenerated the decline caption. Remote runtime receipt `91cdda847b564abca5af644316f17fb0` passed ten tests with 178 assertions, including the updated paused walk with “Stay paused” as caption and accessible name. The [input test](../../packages/core/src/test/229-input-capabilities-integration.test.ts) starts from Keyboard On at 480 × 480. Right then Down lands on Touchscreen Off. Two linear advances land on Touchscreen On. Only activation writes that setting. Browser adapter, hardware and small-screen focus remain open.
- File discovery. [Synthetic protocol tests](../../packages/machine/src/test/010-protocol-unit.test.ts) passed under remote receipt `cf895f9f168740f0ba5cb7bd0130920c` (41 tests, 1,152 assertions). A 200-name stream on both generations retained part 170.nc with fixture capacity 200. Capacity 128 dropped it and marked the result partial. A controller returning only 128 names with a normal terminator appeared complete. Production limits were unchanged. Bounded search beyond retained rows and detection of a prematurely terminated source remain open.

## Laser motion

The [laser movement test](../../packages/core/src/test/242-motion-stability-integration.test.ts) passed 16 assertions on remote WebAssembly receipt `08269b86b6244de588b1e56954e3768a`. At 800 × 480, a 277 px scroll on the wheel exposed Jog Y. Its visible rectangle stayed fixed over three position updates. A tap at (134, 152) opened the axis page with zero machine requests. This covers normalized scroll and synthetic observations. Raw swipe, status expiry and return still need replay.

## Pause feedback

[The shared generator](../../examples/interface-sets/design_system.py) now reserves 156 feedback rows across 30 files. The [touch test](../../packages/core/src/test/222-operator-playback-integration.test.ts) exposed duplicate Pause requests on both mill routes (8a2f04b3e06b49ae97d50083bfe9cb92). Added 418 pending guards. At 800 × 480, both routes held the target fixed and ignored a second tap. Remote WebAssembly log 614c4ea8bd1a46e89c68736de7c9f7ed passed 256 tests with 4,956 assertions. Translation fit and actual browser gestures remain open.

Regeneration 485a2c9580b74258ba9f7bdd33000aae produced the rows. The guard run 951f03ebe5894b47804126acac58902e lost its client and reported a broken pipe. Recovered 30 outputs using the dispatcher extractor after checking every input and the returned archive against the remote hashes. Applied only the guards, excluding unrelated layout differences. A clean final regeneration remains required.

The [before and after page](../shift-repairs.html) passed offline Chromium checks at 1280 and 390 px, including chapter toggling and network isolation (4bf267aa0d8c4b9c87c3ed6f49df73b6).
