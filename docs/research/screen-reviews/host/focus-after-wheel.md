# Explicit focus after wheel scroll

The browser qualifier found 18 clipped enabled-control results across the fine X movement aliases in Universal, Plotter, Smoothie GLCD, Universal Small and Universal Large, plus Laser Adjust speed and Marlin Hotend. See the [capture report](../inventory/printer-universal-browser.md) for the qualifier receipt and conditions. The underlying path is shared by every scroll container that accepts explicit focus.

Replayed Universal Fine X in the browser harness on a loopback synthetic controller. First walk the preceding buttons in paint order, scrolling each to the outer scroll container's edge and explicitly focusing it. Wheel just far enough to align Switch to coarse with that edge. Scroll-following assigns that button focus while six engine pixels remain clipped by the scroll-indicator gutter. An explicit focus request returned with the same clipped rectangle. Direct focus from the initial scene fully revealed the button. A larger wheel step also fully exposed it.

| Panel viewport | Full height | Clip after precise wheel | Clip after repeated explicit focus | Clip after more wheel |
| --- | ---: | ---: | ---: | ---: |
| 256×144 | 18 | 12 | 12 | 18 |
| 360×360 round | 48 | 42 | 42 | 48 |
| 1280×720 | 48 | 48 | 48 | 48 |

The input router already validates an explicitly requested node against the focus order. The runtime used to queue a reveal only when the focus identifier changed. The router now signals accepted explicit focus and the runtime queues a reveal on that signal. Scroll-following still lets a wheel leave the current control partly visible, so free scrolling does not fight focus. The test in `packages/core/src/test/093-focus-reveal.test.ts` covers wheel, retained focus and explicitly revealing the same control. The shared contract records the distinction. No machine action was exercised. Rebuilt native and WebAssembly acceptance and the qualification replay are pending.

The whole native and WebAssembly qualification command completed successfully on the explicit-focus candidate. The build dispatcher receipt `79286482c48940108445ccb4b59a1e79` contains the native suite, generated contract parity, cross-language trace, and 1,584 passing runtime tests with zero failures. The dispatcher exited 74 after the command because the qualification copied the generated module and source hash over two snapshotted inputs. It returned no artifacts. A separate export job builds the WebAssembly module without modifying input paths for exact-source browser replay.

The separate export passed and its generated source fingerprint matches the working tree. Two browser attempts from the shared checkout stopped before compilation because the dispatcher saw changes during its source inventory. The isolated retry passed all 6,722 representative browser qualification checks across 11 interface families, with zero browser errors and zero failures (build receipt `a495eafaec7741a6a8637071841e6ff6`). The 18 previously observed clipped-control failures did not recur.

The precise replay still permits partial visibility during the wheel step. Explicit focus then expands the clipped rectangle from 12 to 18 px on compact and from 42 to 48 px on round. Desktop remains fully visible at 48 px. The compact and round screenshots show the complete focus outline after the change. The round scene also includes the separately repaired title.

| Panel viewport | Explicit-focus PNG SHA-256 before | Explicit-focus PNG SHA-256 after |
| --- | --- | --- |
| 256×144 | `f7fbb4313aa0f9650b99cf871780d87372f5aa5a163c2f799096fdb71243aa8a` | `86319fc24648e4845579658ebf36ec5a159cd5ecb817f46ae18e69b7a51a1b1a` |
| 360×360 round | `123778de71d56b3589d979430531d357a9ebf6c7b03f882a0f161aa45b2f5ed8` | `c33f2ee804da54e54ed6a65e0e10e9f4aedf290be1464b4f61e55eacef8c1baf` |
| 1280×720 | `b22f64713e1edbc91d10842d1f4c1205247870fb9760c00261e1d4c673ac1f33` | `41279490694374fa159aafc4697241bd30f4a82950960d36b567cc4e2b060002` |

## Disabled actions under manual scrolling

The round 360×360 browser replay scrolled Start selected job fully into view on Printer, Plotter and Prusa. Each 48 px button went from an empty clip to a 48 px clip and remained disabled throughout. The replay did not activate it. The compact 256×144 baseline in the same three families also revealed all 18 px of each disabled Start selected job button with ordinary scrolling. The matched CNC wheel replay below checks a disabled action as the wheel target itself.

The same ordinary-scroll regression on the rebuilt round preview passed on all three job-review consumers. The revealed button remained disabled and measured the full 48 px on each. Repaired PNG SHA-256 values are `c82685b122fb5248bc491531e26f65e9e99c6fca859cf485f2965f7916a364cf` for Printer, `41cfe3aa791b358762968a80c7ab5a03c021a8ca8a1a12e5b5d81993a74b5678` for Plotter, and `302919274c06f7299be8c620808a3060302ba1d09486786810e8a2a8f12f5fe4` for Prusa. The browser session closed before the rebuilt compact job-review replay. The compact baseline remains valid.

### Wheel over a disabled control

The rebuilt Chromium preview also passed a compact overflow fixture at 256×144. A document capture listener confirmed the wheel hit the disabled button itself. One wheel event exposed the previously clipped final row. The fixture used the regular host and shared scroll router with a machine-disabled package.

In the rebuilt 360×360 CNC preview with a synthetic controller and no work-offset authorization, the X/Y and Z controls were fully visible, but the X/Z control had 38.734375 px visible out of 48 px. Twelve successive wheel steps over the disabled Z control left all three positions and clips unchanged. The browser wheel adapter dropped events from disabled hit targets. The shared input router also stopped at the disabled node before inspecting its scroll ancestor.

The candidate forwards wheel intent from the hit node and lets the shared engine find an enabled scroll ancestor. The child still cannot receive normal focus, activation or canvas adjustment. Hidden and fully clipped hits remain rejected. Added a browser input regression and a shared engine regression with every child disabled. The rebuilt browser passed 64 focused tests and 6,722 qualification checks across 11 interface families with zero browser errors (receipt `ee932ca49cf74902bf8fec31488c8f72`). Native and WebAssembly qualification passed 1,587 runtime tests, 676 native component fixtures and the cross-language trace (receipt `7ca731fc88a84188b075276c8009fef8`).

The matched browser replay at 360×360 used a document capture listener to verify that the pointer wheel hit the actual disabled Zero G54 X / Y button. In the baseline, 15 wheel events left the third button at 38.734375 of 48 px visible. With the repair, one event revealed the full 48 px. The third button remained disabled. The baseline image after the wheel sequence has SHA-256 `678d265ffc92b28c4d55e168c852459e21f26e62569cb846d0b61962014af661`. The repaired image has SHA-256 `6c6dcd906e3b0dfdefc71ca13e69c6babfd68b32f2742bef334d52fdc0ba4509`. The 256×144 replay did not exercise a clipped action. A fresh compact-only comparison confirmed all three disabled buttons start fully visible at 18 px in both builds. The baseline and repaired compact PNG hashes are `382a78293d2a7041ecefff0ce4684eb5f7afccf8a91241a846b07142ee2c4ea7` and `56b6f20f100aa17a83e15684654703025ebd53314facfcc08d3e6d51d33e6e3f`. Compact overflow on another consumer still needs a direct pointer check.
