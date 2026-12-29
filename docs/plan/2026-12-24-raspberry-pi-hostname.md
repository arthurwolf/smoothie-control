# Raspberry Pi hostname from the panel

The shared settings store validates `network.hostname`, but the Linux host does not apply it to the operating system. The image uses a read-only root and disables Avahi, so saving the shared preference does not establish a persistent system hostname or `.local` discovery. Do not describe the preference as an applied network address.

- [ ] Define a single persistent source under the writable data partition, validated against the shared hostname rules. Establish startup ordering so the applied system hostname and saved value are distinguishable when data is missing, invalid, read-only or unavailable.
- [ ] Add a bounded privileged adapter with explicit accepted, saved and applied outcomes. Preserve the previous working setting on validation or storage failure; reconcile an uncertain result without silently retrying an external change.
- [ ] Add a panel route available during controller recovery and normal use. Show the currently observed system hostname separately from the requested value and explain that name resolution depends on the network. Avoid promising multicast DNS unless the image explicitly enables and qualifies it.
- [ ] Exercise valid and invalid names, permission errors, storage failures, reboot persistence, a running controller connection and recovery without network access in the packaged emulator. Repeat on supported physical wired and wireless configurations, observing system hostname and DHCP/name resolution separately.

A root-side helper, host worker, panel screen, boot service and their tests are in progress. The helper keeps a saved name separate from the observed kernel hostname and preserves a saved-but-not-applied result on failure. An intermediate image assembled as recorded below, but the latest source and packaged emulator path need verification. Physical Pi qualification remains open. The existing shared preference and the helper record have not been reconciled.

The host worker sends changes only from the shipped, directly activated control; it does not block the drawing thread while the helper runs. The helper checks the data mount identity, writes through a root-owned directory, and reports uncertain outcomes for a lost reply or changed mount. The screen has a readback action rather than retrying a change. Boot restoration is ordered before NetworkManager and leaves networking able to start if restoration fails. These are implementation claims awaiting the integrated checks below.

The helper, network adapter and background worker passed 13 helper tests, 32 network-helper tests and a sanitizer-enabled worker test (receipt `b2c607129ebe47eab9555396033b8707`). The adapter now rejects a response missing the saved-name field, and the worker test now covers destruction while a request is stalled; those changes postdate the receipt. Screen, current-source host integration and boot testing remain open.

A later snapshot passed the same 13 helper and 32 network tests and the sanitizer-enabled worker test (receipt `388d3ae29873421c814122c662fa762f`). The malformed mount-identity case and stalled-worker destruction test changed after that snapshot and are covered by the later run below. A separate shared-screen snapshot passed 16 storage, hostname and interface-selection tests (receipt `ab257350eb914f51a0d1776f7abbdce3`); the expanded hostname layout tests also postdate that snapshot.

The expanded helper snapshot passed 13 hostname tests, 32 network-helper tests and the sanitizer-enabled worker test (receipt `33921dc73fe04d398db7ebc5fa311609`). All 29 recorded inputs matched the checkout. This covers malformed mount information and worker destruction during a stalled request, but not the packaged host, reboot or physical networking.

A later integrated Linux host build also passed those 13 helper tests, 32 network-helper tests and the worker test, alongside its transport and renderer checks (receipt `f5463946f53145b1a71fa204e548e169`). The helper, network adapter and host feedback have since changed; separate current-source checks are queued.

The expanded shared-screen run passed 20 tests and 123 assertions, including hostname state, five geometries, the Ethernet and recovery routes, and non-Pi visibility (receipt `e9e338caf79f4bfea8fc013cc0dc979c`). All 2,948 recorded inputs matched the checkout. This is shared-engine evidence, not the packaged Linux host.

An image containing the hostname helper, boot service and screen assembled successfully (receipt `6e90526234644d9ba42152bc87f9f815`, compressed SHA-256 `1116b7017b6b8bf3ff6f188ade4da392072cbbd6028c756c2b6bde4bb3aa7040`). Three of 2,253 recorded inputs changed afterward for hostname validation feedback. This intermediate image has not passed the hostname emulator scenario, reproducibility or physical checks.

That image reached the hostname screen in the emulator but did not obtain a hostname observation (receipt `fb7e14f098eb4727b5db519700312391`). The screen reported a network operation failure, and the guest log shows overlapping privileged network requests. Lock contention is a likely cause: hostname requests shared the nonblocking Wi-Fi profile lock. The network helper now routes hostname requests through their own hostname-storage lock; verify the new concurrency test and rerun the packaged scenario before treating this diagnosis as confirmed.

The host now gives a hostname-specific message when the entered name fails validation, while keeping the existing direct-input and packaged-source gate. This feedback and its boundary tests postdate the current image and host builds; verify an invalid name through the packaged panel and confirm that no hostname change occurs.

The hostname value and appliance authorization policy test passed with the updated validation (receipt `06e12eb78f614c76aebe7119bff5671c`); all 13 recorded inputs matched the checkout. The message and input path still require packaged verification.

The helper now reports that a hostname was saved if applying, verification or final readback fails after the change. Current helper tests and two image builds from the newer source snapshot are queued. Earlier image evidence does not cover these changes.

The first readback-error revision passed 14 hostname tests, 32 network-helper tests and the sanitizer-enabled worker test (receipt `12a6a7a59d3b4735a497023026aecaf9`). Four of 29 inputs changed afterward for the separate network lock and the additional system-call failure case; the current-source run remains pending.

Check whether NetworkManager or DHCP changes the kernel hostname after restoration on each supported wired and wireless setup. The current screen labels its values as the last checked observation; it does not assert that a name remains active indefinitely or that the network resolves it. Existing installations also need a safe migration that creates the root-owned hostname directory without overwriting operator data.

A literal search found no `network.hostname` reference in the current authored examples or demos, but the shared settings store still accepts and persists that key. Installed or custom content may use it. Define migration and feedback for that legacy preference before claiming a single authoritative hostname configuration; silently saving the legacy value does not apply the operating-system hostname.

The Pi host now rejects new writes to that legacy key without changing the existing settings record and directs the operator to Pi hostname setup. This feedback and its persistence replay need a current host build and packaged verification. Existing stored values still need an explicit migration decision; rejection does not migrate or apply them.

## 2026-12-26 verification

The Linux persistence replay rejected the legacy write and preserved its record (03b1824977204de78d4a67e62132d382). The exact feedback text remains unchecked. The revised helper passed 14 hostname and 33 network tests plus the worker test (f9dd06adba164fd3928949c7e436961d). Two builds produced the same compressed image (a0a78f505222477ebfa94a80cd643364, SHA-256 73bf5e4e94032d8b5bfad8b3457ad99f3992151ca6472a2d7aaef184e3c7d9d5).

A separate [patched guest](../proof-matrix/pi-hostname-lock-reboot.json) retained paneltest7 but showed raspberrypi as active after reset. The image now sets hostname-mode=none under NetworkManager. Repeat the invalid-name and reset tests on that image before accepting persistence. The cause remains unconfirmed.

The two builds with automatic network renaming disabled compared equal. Dispatcher receipt ea808fa64d954d64b44b583dd82827bf records an overall failure because the 708,504,096-byte archive exceeded the 512 MiB return limit after comparison. The separately retrieved [Lite test image](../../distribution/pi-image/dist/smoothie-control-pi-lite-test-7be2f025.img.xz) matched both remote SHA-256 values after copying to the project, `7be2f02546a5b961d893f7a8fe78021a40f3159d0ec2fd1f04a75ee812bcb131`. This is a local test artifact. The paired build neither qualifies it for machine operation nor proves hostname restoration.
