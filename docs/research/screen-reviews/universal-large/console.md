# Universal Large console

## Exact browser initial image match at 256×144

This initial frame matches the JPEG bytes of an [inspected frame](../laser/console.md). SHA-256 `54d9fe2b6a3cd05a714f386c6cda2357edb0926486c2ad663a454fc3cb2e441b`. Alternate states and interactions need separate evidence.

## Browser initial 1280×720 desktop

Both long command advisories lose their endings in the sidebar layout. The top stops after “automatic” and the bottom after “sending is not”. The empty field and disabled Send fit. Verify the shared console copy against the rebuilt wide layout. This is a historical browser frame. No action was invoked.

[Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `3cd69690639f93b32a9ca16d5120204bafda359d0ec7f27a4398a933c127c04d`.

## Rebuilt desktop reproduction

The browser qualification bundle from remote receipt `c5c5fb18aa344e68bcd85477892558b6` reproduces both missing endings at the 1280×720 preset. Select Universal Large, open `console.yaml` through the harness, and wait for that runtime path and zero pending work. Use the disconnected fixture and leave Send untouched. PNG SHA-256 `26a722e5924c1a5c0b70e84dfbb126abc5964602926956a740b9ddd46687c6e6`.

Both advisory nodes retain their complete text and declare word wrap in the authored definition. The final engine rectangles start at x=282 and measure 990×22.40625 each, the height of a single line. The sidebar reduces available width enough for the browser painter to wrap a second line, and the one-line rectangle clips it. Trace text measurement through the horizontal allocation for this layout before choosing where to fix it. Check an unrelated sidebar page with a similarly long advisory as a second consumer.

The historical desktop [Z offset](z-offset.md) and [Machine configuration](machine-settings.md) frames show the same advisory clipping beside the sidebar. A source scan found 17 Universal Large authored routes with word-wrapped strings of at least 110 characters under a row ancestor. That scan identifies candidates for replay. It does not measure fit.

The shared sizing path in `native/core/src/layout.cpp` initially measures the sidebar and main body at the row’s inherited width. Its early wrap-aware special case only handles text that is a direct row child. Final placement allocates the sidebar and main body narrower rectangles. Placement remeasures children marked for wrapping child flow, while the console body is a regular column containing word-wrapped text. The text therefore keeps its pre-allocation height. Verify the fix against both sibling width allocation and final scroll clipping so the corrected text height also updates scroll extent.

The shared regression test in `packages/core/src/test/089-flex-wrap.test.ts` reproduces the failure deterministically. The 100 px row gives its body 56 px after the sidebar and gap, but the old engine allocates only 16 px of height to a string that needs 32 px. The layout source now requests a fresh subtree measurement when final placement narrows a body that contains wrapped text. The console, Z offset, and Machine configuration require matched replays against the rebuilt engine before the issue can be closed.

The rebuilt WebAssembly module from remote receipt `0ad15ccd5c3144219d57596cfee089f5` matches the current engine source hash and the returned module digest. The complete flex-wrap suite passes all 15 cases, including the sidebar allocation and scroll regression. Matched pixels in the rebuilt browser remain pending.

## Verified desktop console repair

The rebuilt browser bundle from remote receipt `4b865775f65043e894230cffd163163e` matches its archive digest. Replaying the same disconnected Universal Large console at 1280×720 gives both advisories 44.796875 px of height at their original 990 px width. The screenshot shows both second lines with no clipping. The empty field, disabled Send and fixed footer are visible. No console command was sent. The first grouped headless replay closed before capturing a settled frame. The isolated Snap Chromium replay completed.

| State | PNG SHA-256 |
| --- | --- |
| Before | `26a722e5924c1a5c0b70e84dfbb126abc5964602926956a740b9ddd46687c6e6` |
| After | `9b78ee53b25969045b6cce9e62cd5beb951ee09382df0209322d5a25c94dfa9b` |

The research-led replay rendered 12 current Universal Large routes at 1280×720 in a disconnected Chromium fixture. It included Manual console, Z offset and Machine configuration plus all routes with an authored word-wrapped literal of at least 110 characters under a horizontal container. The nine additional routes were Fan, Discovery, Media setup, Laser material, Probe, Turning cycles, Heater presets, Spindle and Operation centre. No initially visible long word-wrapped text exceeded its allocated rectangle. The check leaves dynamically generated long text and text below the initial scroll boundary open.

### Historical Universal Large round initial viewport

Browser replay JPEG SHA-256 `b61e7cf96f843f0b2485ad702b9093dfd1e8aec648bb58d07c5cd13d5af3d6f9` for universal-large. The title truncates to “Manual…”. The authorization advisory and command placeholder fit. The next control falls below the scroll edge. No control was activated.
