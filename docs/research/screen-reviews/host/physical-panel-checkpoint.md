# Physical panel capture checkpoint

Physical custody is handled separately from the browser and firmware-emulator runs. These observations do not qualify the current source on hardware.

| Panel | Observed state | Coverage disposition |
| --- | --- | --- |
| Original round Waveshare 1.85 inch | Under verified exclusive custody, the USB JTAG/serial identity matched the known device. One framed, read-only hello timed out after three seconds. The supervised workload ended and the reservation was released. | No physical frame. The installed application did not answer the capture protocol in its observed mode. The [round emulator](../demo/round-emulated-navigation.md) has independent firmware evidence. |
| Long-bar Waveshare 3.49 inch | Under verified exclusive custody, the composite USB identity matched the known device. A framed hello timed out after three seconds. The supervised workload ended and the reservation was released. | No current physical frame. Native 172×640 software evidence remains available. Later read-only observation needs a responsive installed application. |
| Waveshare 2.41 inch | Known USB identity enumerated. The queued reservation was cancelled when the review moved to software-first coverage. | Native 600×450 capture is the primary review route. No current physical framebuffer. |
| CrowPanel 5 inch | No matching CH340 serial adapter was present in the host USB inventory. | Native 800×480 and browser captures remain separate. A connected serial path or verified capture route is needed. |
| Waveshare 1.85B | Board profile remains incomplete. No confirmed physical binding. | Geometry-only software evidence. |

Read-only probe: `python3 firmware/tools/debug_client.py --port <exact by-id device> --timeout 3 command hello` under Ilium resource supervision. No input, reset, flashing, SD handoff or machine command was issued.

On 2026-12-05, passive host enumeration again matched the original round panel's documented USB JTAG/serial identity and the long-bar panel's documented serial identity. The long bar still presents USB product `303a:0009`, the same descriptor observed during the earlier unsuccessful framed probe. The current composite application's descriptor is `303a:4002`. No matching 2.41-inch serial identity or CrowPanel CH340 adapter was visible in this scan. The separately enumerated Smoothieboard controller was left untouched. This check establishes host visibility only. The installed images, machine-disabled runtime state, physical input and display output remain unverified. No device handle was opened.
