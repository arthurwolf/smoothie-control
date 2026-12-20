### Changed
- The 3.49-inch display now sends complete frames and clears the screen once through the pixel transfer path during startup.
- Remote screen tests share compiled engine objects within a single run.
- The ESP32 counts incoming binary WebSocket bytes without keeping a second copy of the message.
- ESP32 screen loading reuses read buffers and releases old pack data before decoding a restamped screen. Pending live reloads no longer copy dependency lists.
- Deep background verification now streams each source in chunks. It releases the compiled screen before reading the source and keeps the full comparison data only when updating a pack.

### Fixed
- The firmware validation monitor checks the submitted job identity before accepting a completed build receipt.
- Repeated worker shutdown requests no longer notify a retired task. The worker finishes reading its state before waking the owner.
- The settings reader rejects numbers with embedded zero bytes instead of accepting only the prefix.
- External-stack workers now release their stack and task record through the matching ESP-IDF cleanup function.
