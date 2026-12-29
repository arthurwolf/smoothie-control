### Fixed
- The browser and firmware reject file cancellation without a known active file. When a caller omits the path, the service records the active path and checks it again before sending the queued cancellation.
