### Fixed

- Panel build recipes now select the declared board or emulator and require an explicit scratch directory. The 1.85B remains unavailable until its own profile is confirmed.

### Changed

- The panel editor now owns the lifetime of generation, preview, save and reload operations. Plugin routing lives separately from application startup.
