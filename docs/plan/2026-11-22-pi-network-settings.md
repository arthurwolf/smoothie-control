# Raspberry Pi network settings

The Linux host owns network operations and publishes the existing `network` binding root. The shared Wi-Fi screens already send scan, connect and disconnect commands and use the selected network name and password from the settings flow. Use NetworkManager for scanning, association, saved profiles, DHCP and IPv4 connection sharing. Keep NetworkManager profiles on the writable data partition with root-only access. Run slow operations off the display thread, with bounded execution and structured results. Keep Wi-Fi commands limited to the wireless device and Ethernet commands limited to the wired device.

The Pi image identifies its runtime to authored screens using the existing `capabilities.target_pi` binding. The QEMU launcher also supplies an explicit emulator marker. Use that marker to supply deterministic open and secured example networks and remember a successful simulated selection. Report simulated Wi-Fi association independently of actual guest internet connectivity. QEMU's user-mode network backend supplies outbound connectivity through its virtual Ethernet adapter. The launcher also supports an offline boot for testing loss of connectivity.

Use one shared Ethernet screen. Inventory every shipped interface and breakpoint that exposes Settings and add a capability-gated link. Display the applied mode, carrier, address and error state. Ethernet client mode obtains its address and route over DHCP. Ethernet router mode uses NetworkManager's shared IPv4 profile on the wired port and the Pi's Wi-Fi connection for upstream access. Remember the applied mode only after successful configuration. Validate inputs and ensure a failed switch leaves a recoverable prior configuration.

## Verification

- Verify the emulator can scan, select, connect, reject an invalid password, disconnect and remember a selection across a persistent reboot.
- Verify the guest receives a lease and reaches a network endpoint. Verify offline mode and show the distinction between Wi-Fi association and real reachability.
- Verify the Ethernet entry in all Pi interfaces and its absence on non-Pi targets.
- On a physical Pi, verify Wi-Fi scan, association with an open and protected network, credential persistence, and recovery after a wrong password. Verify wired DHCP, then verify a directly connected client obtains a lease and routes traffic through the Pi's Wi-Fi in router mode. Switch back to client mode and verify sharing stops.

## Evidence through the image build

- QEMU reported a virtual Ethernet device with the online arguments and no network device with the offline arguments.
- The booted emulator obtained the wired DHCP address `10.0.2.15`, resolved public DNS, and fetched an HTTPS page. The networking helper reported that address when invoked as the panel account, and the CNC Settings → Ethernet screen displayed it as connected.
- The Wi-Fi screen scanned, joined the open Workshop Guest network, rejected a wrong Workshop Secure password, and joined Workshop Secure after entering the correct password on the touchscreen. An offline reboot retained the secure association and had no default route. These checks used an isolated disk copy with the rebuilt application and the image recipe's boot and account corrections applied.
- The packaged Raspberry Pi image and its matching emulator kernel and initramfs booted without image changes. The guest started the application under the dedicated panel account, acquired a wired DHCP lease, resolved public DNS, and reported the connected address through the network helper. The image build finished successfully with receipt `8a7fcf127a95411e8c3a1ffee61f5a52`.
- No Raspberry Pi was available for physical Wi-Fi association or forwarding to a wired client. NetworkManager accepted the generated profiles, and the physical router path still needs a hardware run.
- NetworkManager's offline parser accepted the protected Wi-Fi profile and both wired profiles. The scan parser test covered escaped colons, deduplication, signal ordering, open and protected networks, and an empty network name. The password test rejected an undersized WPA passphrase.
- The shared Ethernet screen passed the screen schema. Every root and responsive variant of the twelve shipped Settings screens includes a Pi-gated Ethernet entry, 42 layouts in total.
- The source content audit inspected 2,085 distinct YAML files across all twelve interfaces and found no broken literal screen or asset links.
- The Linux network adapter and settings host passed a focused remote C++ compile check. The subsequent image candidate includes the shared editor routing so Pi touchscreen users can enter a password. It still needs its full build and a live guest check.
- An earlier application candidate linked as an aarch64 Linux executable. Image staging exposed that the common card packer requires font tables. The Pi recipe now generates the nine validated tables before disk assembly.
