### Added

- Raspberry Pi development images now let you review a new interface in **Screen storage** and install it alongside your current pack.
- Run `prepare_update.py --verify-only` to compare a prepared Raspberry Pi update with the original card copy and both factory images.
- Set `SC_PI_PLUGIN_RUNNER=1` when building a Raspberry Pi development image to include the display-only demo plugin. Leave the controller unconfigured for this test.
- Use `verify_image.py --readback` to compare a copy of a newly flashed Raspberry Pi card with the factory image before first boot.

### Changed

- Raspberry Pi panels now check the description and version again when you select an interface. If either changed, use **Recheck all screens** to refresh the list.

### Fixed

- If a Stop or Cancel request goes unanswered, the Raspberry Pi panel warns you when you return to that page in the same session.
- When every installed interface fails to load, the Pi shows **Storage unavailable** and leaves the controller connection closed.
