### Added

- Configure the Raspberry Pi system hostname from device setup or Ethernet settings, with saved and active names shown separately and a readback action after an uncertain result.

### Fixed

- Disable automatic hostname changes by NetworkManager on Raspberry Pi images so the panel owns the system name.

- Reject legacy Raspberry Pi hostname preference writes that would not change the system hostname, and point to the hostname setup screen.
