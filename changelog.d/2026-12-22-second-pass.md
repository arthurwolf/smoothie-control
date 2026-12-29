### Changed
- Screen loading now reads keys and inline collections directly from the source buffer until it needs to store a value.
- Moving focus in the browser reuses recently drawn key hints and avoids repainting plain buttons when a hint moves away.
- Regenerating interface sets leaves unchanged screens and assets in place, preserving their modification times.
- Generating review notes keeps only the screen information needed to build navigation routes and descriptions.
- Cancelling queued browser reads removes each request directly while preserving the order of the remaining reads.
- The browser checks ordinary frames for system dialogs without copying every node identifier.
- Wide Settings pages keep the panel links in a fixed group so the browser can recognize them as permanent destinations.
- The compressed demo on ESP32-S3 panels stores identical assets once. Each file keeps its original path and checksum.
- The fallback theme uses the same compression and bounded unpacking as embedded demo files.
- Plain browser frames skip measuring the display for canvas resolution. Geometry and drawing limits are checked in one pass.
- The interface map stops reading obsolete screens when files change during loading.

### Fixed
- The browser map now shows links inside repeated device cards, including the printer heater controls.
