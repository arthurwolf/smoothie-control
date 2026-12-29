### Changed
- The 3.49-inch panel's button diagnostics show touch presses, movement distances, ignored reports, cancellations and releases.
- The 3.49-inch panel has an explicit V2 wiring setting for boards marked Rev1.1. It selects the expander reset and backlight enable and moves brightness control to GPIO42.
- The 3.49-inch display now sends complete frames and clears the screen once through the pixel transfer path during startup.
- Remote screen tests share compiled engine objects within a single run.
- The ESP32 counts incoming binary WebSocket bytes without keeping a second copy of the message.
- ESP32 screen loading reuses read buffers and releases old pack data before decoding a restamped screen. Pending live reloads no longer copy dependency lists.
- Deep background verification now streams each source in chunks. It releases the compiled screen before reading the source and keeps the full comparison data only when updating a pack.

### Fixed
- On the 3.49-inch panel, an invalid finger count above 15 no longer cancels a tap before the release arrives.
- On the 3.49-inch panel, stale and out-of-range points no longer turn a tap into a drag. A multi-finger report cancels the tap even when the first finger lifts.
- The firmware validation monitor checks the submitted job identity before accepting a completed build receipt.
- Repeated worker shutdown requests no longer notify a retired task. The worker finishes reading its state before waking the owner.
- The settings reader rejects numbers with embedded zero bytes instead of accepting only the prefix.
- External-stack workers now release their stack and task record through the matching ESP-IDF cleanup function.
