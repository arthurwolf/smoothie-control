# Smoothie Control component comparisons

Pilot captures from the browser renderer with a simulated idle machine and the light theme. The first image in each row is the baseline. Open either image for the original resolution. These views cover individual examples, not all states.

## Navigation · menu_link

**Special presses** · 800 × 480 · `examples/shared-screens/gestures-v1/settings.yaml`

Arrows distinguish destinations from the motion switch. On the 172 px portrait display, narrower margins leave room for Home beside Back and Stop.

| Before | After |
| --- | --- |
| ![Before Special presses](gallery/special-presses-before.png) | ![After Special presses](gallery/special-presses-after.png) |

## Input · segmented_control and heading

**Controller setup** · 800 × 480 · `examples/shared-screens/device-v1/responsive/controller-profile.yaml`

Both choices stay visible. The version and transport change a draft until Save. The preview selects the Raspberry Pi root directly. The integration test exercises capability selection.

| Before | After |
| --- | --- |
| ![Before Controller setup](gallery/controller-setup-before.png) | ![After Controller setup](gallery/controller-setup-after.png) |

## Data · definition_list and key_value

**Review a print** · 800 × 480 · `demos/3d-printer/file-details.yaml`

File and time stay attached to their values. The print actions appear before the material, layer height and nozzle diameter.

| Before | After |
| --- | --- |
| ![Before Review a print](gallery/review-a-print-before.png) | ![After Review a print](gallery/review-a-print-after.png) |

## Display · empty_state

**Wi-Fi scan · shared settings** · 800 × 480 · `examples/shared-screens/device-v1/responsive/wifi-networks.yaml`

An empty scan suggests a retry. A failed scan keeps its own error message.

| Before | After |
| --- | --- |
| ![Before Wi-Fi scan · shared settings](gallery/wi-fi-scan-shared-settings-before.png) | ![After Wi-Fi scan · shared settings](gallery/wi-fi-scan-shared-settings-after.png) |

## Display · empty_state

**Wi-Fi scan · printer demo** · 800 × 480 · `demos/3d-printer/wifi-networks.yaml`

The demo and shared settings use the same scan result conditions.

| Before | After |
| --- | --- |
| ![Before Wi-Fi scan · printer demo](gallery/wi-fi-scan-printer-demo-before.png) | ![After Wi-Fi scan · printer demo](gallery/wi-fi-scan-printer-demo-after.png) |

## Machine · network_status and key_value

**Host network** · 800 × 480 · `examples/shared-screens/machine-v1/information/live-network.yaml`

The link indicator reports the host network independently of the connection to the controller. Missing data stays unknown.

| Before | After |
| --- | --- |
| ![Before Host network](gallery/host-network-before.png) | ![After Host network](gallery/host-network-after.png) |

## Machine · network_status

**Host network · small workspace** · 360 × 360 · `examples/interface-sets/universal-small/live-network.yaml`

The lamp is paired with text so link state is readable without color.

| Before | After |
| --- | --- |
| ![Before Host network · small workspace](gallery/host-network-small-workspace-before.png) | ![After Host network · small workspace](gallery/host-network-small-workspace-after.png) |

## Display · alert

**Select a tool** · 800 × 480 · `examples/shared-screens/machine-v1/motion/tool-detail.yaml`

The movement warning stays above the request. The simulated controller has not granted tool selection.

| Before | After |
| --- | --- |
| ![Before Select a tool](gallery/select-a-tool-before.png) | ![After Select a tool](gallery/select-a-tool-after.png) |

## Display · alert

**Select a tool · small workspace** · 360 × 360 · `examples/interface-sets/universal-small/tool-detail.yaml`

The warning fits above the disabled request on the round panel.

| Before | After |
| --- | --- |
| ![Before Select a tool · small workspace](gallery/select-a-tool-small-workspace-before.png) | ![After Select a tool · small workspace](gallery/select-a-tool-small-workspace-after.png) |

## Layout · card

**Live inputs** · 800 × 480 · `examples/shared-screens/machine-v1/information/live-inputs.yaml`

The label and reported value share a boundary. The screenshot uses a fixture without input readings.

| Before | After |
| --- | --- |
| ![Before Live inputs](gallery/live-inputs-before.png) | ![After Live inputs](gallery/live-inputs-after.png) |

## Layout · card

**Job timing** · 800 × 480 · `examples/shared-screens/machine-v1/information/live-job-time.yaml`

The controller has not supplied valid timing data. The screen keeps that distinction from zero elapsed time.

| Before | After |
| --- | --- |
| ![Before Job timing](gallery/job-timing-before.png) | ![After Job timing](gallery/job-timing-after.png) |

## Layout · card

**Power** · 800 × 480 · `examples/shared-screens/machine-v1/information/live-power.yaml`

Voltage and current keep their units and validity checks.

| Before | After |
| --- | --- |
| ![Before Power](gallery/power-before.png) | ![After Power](gallery/power-after.png) |
