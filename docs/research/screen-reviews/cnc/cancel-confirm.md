# CNC Cancel Confirm

Browser default-theme start frame at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Reviewed the compact frame at target dimensions from the harness JPEG and the round and landscape frames in scaled contact sheets. Exact scene hashes and capture reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md).

The round title truncates to “Cancel…” although the advisory and both choices remain distinguishable. Compact and landscape show the full title and disabled cancel action. No command was sent.

See [shared findings](../shared-causes.md) for round titles and the scroll marker. Scrolled, focused, alternate theme and native states remain open where applicable.

## Current simulated cancellation

The matching WebAssembly runtime loaded the current reviewed-job guard at 360×360 round, 256×144 and 640×172. It displayed the captured path, emitted one cancellation intent to the fixture, and displayed the observed cancelling state. A repeated activation while pending emitted no second request. Changing the reported path disabled the control and showed the reopen instruction. Disconnect likewise disabled cancellation and prompted reconnection. These checks exercised button focus and synthetic snapshots. Real controller response and rendered fit remain open.
