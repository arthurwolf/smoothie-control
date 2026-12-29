# Raspberry Pi action candidates: shared-machine

Static source scan, 2026-12-24. Rows group authored requests by source, control, event, request kind and parameter names. Counts include repeated responsive variants. Source links and hashes identify the scanned snapshot; inspect the source for exact parameter values and conditions.

Guard variants count distinct literal ancestor `when`, `visible_when`, `enabled_when` and visible/enabled bindings, including empty sets. The scan does not resolve navigation, runtime values, generated or dynamic actions, package membership, plugin effects, host authorization, feedback or controller compatibility. A row is not a support claim.



## shared-motion

### [examples/shared-screens/machine-v1/motion/axis-info.yaml](../../examples/shared-screens/machine-v1/motion/axis-info.yaml)

Source SHA-256: `dfa5ea2fbd548a957baae2b160f1c46efa59f58917632e2422fc94b529c6312b`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n38; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n39; button; Refresh | activate | refresh_status | 1 | 1 | 6 |

### [examples/shared-screens/machine-v1/motion/coordinate-system.yaml](../../examples/shared-screens/machine-v1/motion/coordinate-system.yaml)

Source SHA-256: `0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Select G55 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |
| n10; button; Select G56 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n11; button; Select G56 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |
| n11; button; Select G57 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n12; button; Select G57 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |
| n12; button; Select G58 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n13; button; Select G58 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |
| n13; button; Select G59 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n14; button; Select G59 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |
| n8; button; Select G54 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n9; button; Select G54 | activate | set_work_offset (intent.index) | 1 | 1 | 6 |
| n9; button; Select G55 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/motion/jog-axis.yaml](../../examples/shared-screens/machine-v1/motion/jog-axis.yaml)

Source SHA-256: `e7ffe8eb94dd383be0c93957bb2e75d5d970132a9fafb3774256804827eea63c`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n22; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n23; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 3 |
| n29; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n30; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 3 |
| n36; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n37; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 3 |
| n44; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n45; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 3 |
| n52; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n53; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 3 |
| n60; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n61; button; Move | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 3 |

### [examples/shared-screens/machine-v1/motion/move-axis.yaml](../../examples/shared-screens/machine-v1/motion/move-axis.yaml)

Source SHA-256: `63c85ccf3506d6ab343eae09d084e1d09a1edda9e85767e6a74799d4d50c94e1`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Y 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n10; button; Z 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n11; button; A 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n11; button; Z 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n12; button; A 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n12; button; B 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n13; button; B 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n13; button; C 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n14; button; C 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n14; button; X 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n15; button; X 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n15; button; Y 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n16; button; Y 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n16; button; Z 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n17; button; A 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n17; button; Z 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n18; button; A 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n18; button; B 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n19; button; B 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n19; button; C 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n20; button; C 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n8; button; X 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |
| n9; button; X 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 4 |
| n9; button; Y 0.01 mm | activate | jog (intent.axis, intent.delta, intent.feed_rate) | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/motion/tool-detail.yaml](../../examples/shared-screens/machine-v1/motion/tool-detail.yaml)

Source SHA-256: `98987f346c72cd05587f14ed5b8f31c0b35eaa1d209bd7fe46e9a8b400f14b86`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Request tool 0 | activate | set_tool (intent.tool) | 1 | 1 | 1 |
| n11; button; Request tool 0 | activate | set_tool (intent.tool) | 1 | 1 | 7 |
| n11; button; Request tool 1 | activate | set_tool (intent.tool) | 1 | 1 | 1 |
| n12; button; Request tool 1 | activate | set_tool (intent.tool) | 1 | 1 | 7 |
| n12; button; Request tool 2 | activate | set_tool (intent.tool) | 1 | 1 | 1 |
| n13; button; Request tool 2 | activate | set_tool (intent.tool) | 1 | 1 | 7 |
| n13; button; Request tool 3 | activate | set_tool (intent.tool) | 1 | 1 | 1 |
| n14; button; Request tool 3 | activate | set_tool (intent.tool) | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/motion/tools.yaml](../../examples/shared-screens/machine-v1/motion/tools.yaml)

Source SHA-256: `82b0f885e03d5f641b9af899780ea096a63902fd4119a8c486a5569f3669f3e5`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| select_tool; button; Tool | activate | set_tool (intent.tool) | 1 | 1 | 8 |

### [examples/shared-screens/machine-v1/motion/work-offset.yaml](../../examples/shared-screens/machine-v1/motion/work-offset.yaml)

Source SHA-256: `df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n11; button; G55 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |
| n13; button; G56 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |
| n15; button; G57 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |
| n17; button; G58 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |
| n18; button; G54 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n19; button; G54 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n20; button; G55 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n20; button; G59 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |
| n21; button; G55 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n22; button; G56 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n22; button; G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |
| n23; button; G56 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n24; button; G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |
| n25; button; G57 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n26; button; G57 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n26; button; G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |
| n27; button; G58 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n28; button; G58 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n29; button; G59 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n30; button; G59 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n32; button; G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n33; button; G59.1 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n34; button; G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n35; button; G59.2 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n36; button; G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 1 |
| n37; button; G59.3 | activate | set_work_offset (intent.index) | 1 | 1 | 4 |
| n9; button; G54 | activate | set_work_offset (intent.index) | 1 | 1 | 2 |

### [examples/shared-screens/machine-v1/motion/zero-work-origin.yaml](../../examples/shared-screens/machine-v1/motion/zero-work-origin.yaml)

Source SHA-256: `03e3213e0af22fb0180604fe1f5d14514a35272651f74ac5c6609e8af1802b2a`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n10; button; Zero G54 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n11; button; Zero G54 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n11; button; Zero G55 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n12; button; Zero G55 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n12; button; Zero G56 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n13; button; Zero G56 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n13; button; Zero G57 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n14; button; Zero G57 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n14; button; Zero G58 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n15; button; Zero G58 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n15; button; Zero G59 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n16; button; Zero G54 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n16; button; Zero G59 X and Y | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n17; button; Zero G54 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n17; button; Zero G55 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n18; button; Zero G55 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n18; button; Zero G56 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n19; button; Zero G56 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n19; button; Zero G57 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n20; button; Zero G57 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n20; button; Zero G58 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n21; button; Zero G58 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n21; button; Zero G59 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n22; button; Zero G54 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n22; button; Zero G59 Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n23; button; Zero G54 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n23; button; Zero G55 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n24; button; Zero G55 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n24; button; Zero G56 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n25; button; Zero G56 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n25; button; Zero G57 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n26; button; Zero G57 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n26; button; Zero G58 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n27; button; Zero G58 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |
| n27; button; Zero G59 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 1 |
| n28; button; Zero G59 X and Z | activate | set_work_offset (intent.index, intent.zero_axes) | 1 | 1 | 5 |


## shared-outputs

### [examples/shared-screens/machine-v1/outputs/fan.yaml](../../examples/shared-screens/machine-v1/outputs/fan.yaml)

Source SHA-256: `9ea774f6a67be60626bb73208a92fd44ea95cf7ed5e17725e36032568f988ef9`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n13; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n14; button; 25 % | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n14; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n15; button; 25 % | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n15; button; 50 % | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n16; button; 50 % | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n16; button; 75 % | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n17; button; 100 % | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n17; button; 75 % | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n18; button; 100 % | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |

### [examples/shared-screens/machine-v1/outputs/with-extruder/heater-presets.yaml](../../examples/shared-screens/machine-v1/outputs/with-extruder/heater-presets.yaml)

Source SHA-256: `d5710a674aeb010c9c2405838ef797b4bd9fd840af3bda1d8b799f53667fd6fd`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n16; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n17; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 6 |
| n18; button; 170 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n18; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n19; button; 170 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n19; button; 40 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n20; button; 190 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n20; button; 40 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n21; button; 190 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n21; button; 50 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n22; button; 50 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n23; button; 200 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n24; button; 200 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n24; button; 60 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n25; button; 210 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n25; button; 60 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n26; button; 210 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n26; button; 80 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n27; button; 220 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n27; button; 80 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n28; button; 100 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n28; button; 220 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n29; button; 100 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |

### [examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml](../../examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml)

Source SHA-256: `e632b4484564dddb59a101dfb5239163f685b753de2b4328ca8075ac4582b651`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n52; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| n53; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n54; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n55; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n56; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n57; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n57; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| n58; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n59; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n60; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n61; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n62; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |

### [examples/shared-screens/machine-v1/outputs/without-extruder/heater-presets.yaml](../../examples/shared-screens/machine-v1/outputs/without-extruder/heater-presets.yaml)

Source SHA-256: `a37839502c351d5ef492f8e929737d7dcfa04ba39b2a728c22836d9180e12585`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n16; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n17; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 6 |
| n18; button; 170 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n18; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n19; button; 170 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n19; button; 40 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n20; button; 190 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n20; button; 40 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n21; button; 190 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n21; button; 50 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 1 |
| n22; button; 50 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 5 |
| n23; button; 200 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n24; button; 200 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n24; button; 60 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n25; button; 210 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n25; button; 60 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n26; button; 210 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n26; button; 80 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n27; button; 220 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n27; button; 80 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n28; button; 100 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n28; button; 220 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n29; button; 100 °C | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |

### [examples/shared-screens/machine-v1/outputs/without-extruder/output-setpoint.yaml](../../examples/shared-screens/machine-v1/outputs/without-extruder/output-setpoint.yaml)

Source SHA-256: `729285b95cfc0bca3faee191f98b7bd5efb915d3b6bf65ced15fe591fd093d4f`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n52; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| n53; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n54; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n55; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n56; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n57; button; Apply | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |
| n57; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 2 |
| n58; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n59; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n60; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n61; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 2 | 2 | 5 |
| n62; button; Off | activate | set_output (intent.output_id, intent.unit, intent.value) | 1 | 1 | 3 |


## shared-overrides

### [examples/shared-screens/machine-v1/overrides/with-extruder/override-adjust.yaml](../../examples/shared-screens/machine-v1/overrides/with-extruder/override-adjust.yaml)

Source SHA-256: `36ce9d1841884ce7a691a5a17ec3de2bf5a784cf07f304a193c575f11c3199e6`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n26; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n27; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n28; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/overrides/with-extruder/override-overview.yaml](../../examples/shared-screens/machine-v1/overrides/with-extruder/override-overview.yaml)

Source SHA-256: `897b43f9a0758030ae8f4b55528dd159a65e5c006555d7d23730bfb881ba4f67`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n11; button; 50% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n12; button; 75% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n13; button; 100% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n14; button; 110% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n15; button; 125% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n16; button; 50% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n17; button; 75% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n18; button; 100% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n19; button; 110% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n20; button; 125% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n21; button; 25% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n22; button; 50% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n23; button; 75% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n24; button; 100% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/overrides/without-extruder/override-adjust.yaml](../../examples/shared-screens/machine-v1/overrides/without-extruder/override-adjust.yaml)

Source SHA-256: `b8115dd35246302651d1697fdc0d47efab36c6165306a4722a9a386f7b0151b4`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n25; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n26; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n27; button; Apply | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |

### [examples/shared-screens/machine-v1/overrides/without-extruder/override-overview.yaml](../../examples/shared-screens/machine-v1/overrides/without-extruder/override-overview.yaml)

Source SHA-256: `a64e1bba4fdb1554f12d94dffbce78fd2c54ed30a801986e05b8a8ed23a28098`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n11; button; 50% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n12; button; 75% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n13; button; 100% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n14; button; 110% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n15; button; 125% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n16; button; 50% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n17; button; 75% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n18; button; 100% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n19; button; 110% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n20; button; 125% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n21; button; 25% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n22; button; 50% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n23; button; 75% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |
| n24; button; 100% | activate | set_override (intent.percent, intent.target) | 1 | 1 | 7 |


## shared-printing

### [examples/shared-screens/machine-v1/printing/playback.yaml](../../examples/shared-screens/machine-v1/printing/playback.yaml)

Source SHA-256: `df3946174c600ef23dc080ba0253ef51ed06ba0fde76e50cb68475ef08f87e6b`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| n21; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n22; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n31; button; Refresh | activate | refresh_status | 1 | 1 | 1 |
| n32; button; Refresh | activate | refresh_status | 1 | 1 | 6 |
| n55; button; Resume | activate | job_resume | 1 | 1 | 1 |
| n56; button; Resume | activate | job_resume | 1 | 1 | 6 |
| operator_pause; button; Pause | activate | job_pause | 1 | 1 | 7 |
| operator_pause_observed; button; Pause | activate | job_pause | 1 | 1 | 7 |


## shared-probing

### [examples/shared-screens/machine-v1/probing/fit_probe.yaml](../../examples/shared-screens/machine-v1/probing/fit_probe.yaml)

Source SHA-256: `ec4ad4391c02763d55e0666fa29694bb9e96bbbaf1eb0aae38626d8cacabfcc7`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| probe_discard; button; Close | activate | probe_cycle (intent.target) | 1 | 1 | 1 |
| probe_review; button; Check | activate | probe_cycle (intent.target) | 1 | 1 | 1 |
| probe_start; button; Start | activate | probe_cycle (intent.target) | 1 | 1 | 1 |
| probe_stop; button; Stop | activate | stop | 1 | 1 | 1 |

### [examples/shared-screens/machine-v1/probing/review.yaml](../../examples/shared-screens/machine-v1/probing/review.yaml)

Source SHA-256: `2d7e318cab43b47f0fbd420a78dcad50c61553f743a3fe59adfc3928b3507f4f`.

| Control (id; kind; label) | Event | Request and parameter names | Request variants | Guard variants | Occurrences |
| --- | --- | --- | ---: | ---: | ---: |
| probe_apply; button; Apply | activate | probe_cycle (intent.target) | 1 | 1 | 1 |
| probe_discard; button; Discard | activate | probe_cycle (intent.target) | 1 | 1 | 1 |
| probe_reconcile; button; Read offsets | activate | probe_cycle (intent.target) | 1 | 1 | 1 |
| probe_review; button; Check | activate | probe_cycle (intent.target) | 1 | 1 | 1 |
| probe_start; button; Start | activate | probe_cycle (intent.target) | 1 | 1 | 1 |
| probe_stop; button; Stop | activate | stop | 1 | 1 | 1 |

