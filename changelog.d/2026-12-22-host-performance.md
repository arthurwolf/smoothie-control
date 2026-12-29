### Changed
- The virtual card serves each 96-byte page from one buffer, avoiding repeated copies during large reads.
- The display emulator reads up to 16 trace events at once and continues recording while checking each frame.
- The emulator stages only the interfaces it uses. Large secondary files can stay on the host card when flash fills up.
- The City review tool caches verdict totals and avoids repeated list searches after a vote.
- The browser and panel reuse validated startup themes. The host demo test builds in parallel.
- Reading screen files avoids temporary strings and builds source locations only when needed.
- Importing a selected folder avoids repeated path checks and an extra copy of files read in one chunk.
- Generating the firmware demo header reuses decimal byte strings.
- Built-in interfaces use the downloaded bytes directly, avoiding a temporary file and stream per asset.
- Firmware finds embedded files and screen packs by binary search without changing their listing order.
- Desktop settings skip disk writes when the saved values are unchanged. The browser avoids serializing the same theme inside two extra comparison keys per frame.
- Updating a nested setting copies the settings tree once, reducing temporary memory allocations.
- Long labels use less processor time when the browser shortens them to fit.
- Modern browsers decode bundled icons and binary engine replies without per-character conversion.
- Plugins reading a page of a stored asset no longer copy the entire file first.
- The browser machine service spends less processor time handling events and decoding controller replies.
- Embedded previews stop scheduling pictures while paused or unchanged and release the picture timer when closed.
- Building the emulated card image uses less peak memory. Serial card imports spend less host processor time checking commands and replies.
- Card preparation checks filename conflicts faster and avoids searching every interface folder for screen files.

### Fixed
- The emulator taps the centre of Settings and advances past Input capabilities to reach Wi-Fi.
- Resetting desktop settings informs the window of the actual previous scale and appearance.
- Card staging reports incomplete interface folders even when they are empty.
